// Module purpose: This module exposes project operations through a narrow facade, hiding session composition from RPC
// and command callers.
export module recode.runtime.api.project;

import std;
import recode.core;
import analyzer;
import recode.runtime.project.config;
import recode.runtime.project.runtime_core;
import recode.runtime.project.session;
import recode.runtime.project.state;
import recode.runtime.workers.task;
import recode.runtime.task_queue.sqlite_store;
import recode.runtime.decompilation_index.index;
import recode.runtime.program_analysis.source_provider;
import recode.runtime.program_analysis.analysis_catalog;
import recode.runtime.program_analysis.graph_page_codec;
import recode.runtime.program_analysis.graph_repository;
import recode.runtime.program_analysis.graph_page_store;

export namespace recode::runtime::api {

namespace task_queue = recode::runtime::task_queue;
namespace decompilation_index = recode::runtime::decompilation_index;
namespace program_analysis = recode::runtime::program_analysis;

/// Exposes a narrow native C++ project API without leaking runtime/service implementation types.
class ProjectFacade final {
public:
    /// Opens a project through a caller-owned runtime core.
    /// @param runtime Runtime core that supplies project services to the facade.
    /// @param config Durable project configuration used to open the session.
    static core::Result<std::shared_ptr<ProjectFacade>> open(std::shared_ptr<project::RuntimeCore> runtime,
                                                             project::ProjectConfig config) {
        auto session = runtime->open(std::move(config));
        if (!session)
            return std::unexpected(session.error());
        return std::shared_ptr<ProjectFacade>(new ProjectFacade(std::move(runtime), std::move(*session)));
    }

    /// Loads the configured primary executable through the event/projection commit path.
    [[nodiscard]] core::Result<project::LoadSummary> load() {
        return session_->load_primary_binary();
    }

    /// Initializes native decoding for migrated instruction snapshots without invoking a binary-format loader.
    [[nodiscard]] core::Result<void> initialize_project_language_runtime() {
        return session_->initialize_project_language_runtime();
    }

    /// Runs the project analysis lifecycle and returns committed revision evidence.
    [[nodiscard]] core::Result<project::AnalysisSummary> analyze() {
        return session_->analyze();
    }

    /// Starts deferred automatic native analysis after project-specific initialization writes are complete.
    /// @post Queues a full refresh so events committed while analysis was deferred are included.
    /// @return None; project lifecycle state changes and background analysis may begin after this call.
    void enable_automatic_analysis() {
        session_->enable_automatic_analysis();
    }

    /// Runs analysis using the caller's selected analyzer options.
    /// @param options Options that configure how this operation runs.
    [[nodiscard]] core::Result<project::AnalysisSummary> analyze(recode::analyzer::AnalysisOptions options) {
        return session_->analyze(std::move(options));
    }

    /// Runs selected analysis with progress snapshots forwarded from the native scheduler.
    /// @param options Analyzer settings selected by the caller.
    /// @param progress_handler Callback that receives bounded lifecycle snapshots without owning project state.
    [[nodiscard]] core::Result<project::AnalysisSummary>
    analyze(recode::analyzer::AnalysisOptions options,
            recode::analyzer::AnalysisProgressHandler progress_handler) {
        return session_->analyze(std::move(options), std::move(progress_handler));
    }

    /// Returns a current lifecycle snapshot.
    [[nodiscard]] project::ProjectState state() const {
        return session_->state();
    }

    /// Returns the primary artifact identity, including the SHA-256 completed during binary loading.
    /// @return Immutable project-owned metadata valid while this facade remains open.
    [[nodiscard]] const core::BinaryArtifact& primary_artifact() const noexcept {
        return session_->primary_artifact();
    }

    /// Reads one bounded project event-history page using backend-validated filters and a pinned sequence view.
    /// @param filter Exact query constraints, snapshot, cursor, and page size supplied by the RPC boundary.
    /// @return Newest-first readable metadata for the selected page, or a storage diagnostic.
    [[nodiscard]] core::Result<core::events::EventHistoryPage>
    event_history_page(const core::events::EventHistoryFilter& filter) const {
        return session_->event_history_page(filter);
    }

    /// Loads technical provenance and canonical payload only for one selected history event.
    /// @param event_id Stable identity of the selected list item.
    /// @param snapshot_sequence High-water mark that bounded the originating list view.
    /// @return Event detail when it belongs to that snapshot, or an empty optional for a stale selection.
    [[nodiscard]] core::Result<std::optional<core::events::EventHistoryDetail>>
    event_history_detail(std::string_view event_id, std::uint64_t snapshot_sequence) const {
        return session_->event_history_detail(event_id, snapshot_sequence);
    }

    /// Reads event-kind, source, and target filters from the complete durable history index.
    /// @return Sorted distinct filter choices, or a storage diagnostic.
    [[nodiscard]] core::Result<core::events::EventHistoryFacets> event_history_facets() const {
        return session_->event_history_facets();
    }

    /// Reads one bounded recent-first bookmark page from the durable SQLite projection.
    [[nodiscard]] core::Result<core::ListingBookmarkPage>
    listing_bookmarks_page(std::optional<std::uint64_t> cursor_last_modified, std::string_view cursor_id,
                           std::size_t limit) const {
        return session_->listing_bookmarks_page(cursor_last_modified, cursor_id, limit);
    }

    /// Resolves the newest bookmark for each address in a bounded listing page with one indexed batch query.
    [[nodiscard]] core::Result<std::vector<core::ListingBookmark>>
    listing_bookmarks_at_addresses(std::span<const core::Address> addresses) const {
        return session_->listing_bookmarks_at_addresses(addresses);
    }

    /// Resolves one project bookmark through the SQLite primary-key index.
    [[nodiscard]] core::Result<std::optional<core::ListingBookmark>>
    listing_bookmark(std::string_view bookmark_id) const {
        return session_->listing_bookmark(bookmark_id);
    }

    /// Searches bookmark state with a bounded SQLite page and exact category count.
    [[nodiscard]] core::Result<core::ListingBookmarkSearchPage>
    search_listing_bookmarks(std::string_view query, std::optional<std::uint64_t> cursor_last_modified,
                             std::string_view cursor_id, std::size_t limit) const {
        return session_->search_listing_bookmarks(query, cursor_last_modified, cursor_id, limit);
    }

    /// Appends a bookmark state event and waits for its SQLite reducer to commit.
    [[nodiscard]] core::Result<core::Revision>
    save_listing_bookmark(core::ListingBookmark bookmark, std::string source_service = "listing") {
        return session_->save_listing_bookmark(std::move(bookmark), std::move(source_service));
    }

    /// Appends a bookmark deletion event after indexed existence validation.
    [[nodiscard]] core::Result<core::Revision> remove_listing_bookmark(std::string_view bookmark_id) {
        return session_->remove_listing_bookmark(bookmark_id);
    }

    /// Returns the read-only current query view.
    [[nodiscard]] std::shared_ptr<const core::contracts::IProjectQuery> query() const {
        return session_->query();
    }

    /// Returns the durable task store for queue status, task listing, and runtime-owned dispatch.
    /// @return Shared task queue associated with the active project session.
    [[nodiscard]] std::shared_ptr<task_queue::SqliteTaskQueue> runtime_task_queue() const {
        return session_->runtime_task_queue();
    }

    /// Returns the durable artifact/dependency index for exact dependent-function lookups and cache reads.
    /// @return Shared dependency index associated with the active project session.
    [[nodiscard]] std::shared_ptr<decompilation_index::SqliteDependencyIndex> dependency_index() const {
        return session_->dependency_index();
    }

    /// Registers source-layer file regeneration for typed file-only fan-out work.
    void set_generated_source_file_task_publisher(project::GeneratedSourceFileTaskPublisher publisher) {
        session_->set_generated_source_file_task_publisher(std::move(publisher));
    }

    /// Registers bounded generated-file layout preparation before coordinator child tasks are admitted.
    void set_generated_source_function_layout_preparer(
        project::GeneratedSourceFunctionLayoutPreparer preparer) {
        session_->set_generated_source_function_layout_preparer(std::move(preparer));
    }

    /// Registers the backend cache invalidator used before background dependency fan-out admits function tasks.
    /// @param invalidator Callback that evicts generated source only for the supplied bounded function page.
    void set_generated_source_function_invalidator(project::GeneratedSourceFunctionInvalidator invalidator) {
        session_->set_generated_source_function_invalidator(std::move(invalidator));
    }

    /// Registers project-wide source headers as a prerequisite to releasing durable function work.
    /// @param publisher Callback that materializes current type and global headers from the active SQLite projection.
    /// @post Decompilation processing waits for successful completion of this callback.
    void set_generated_project_headers_publisher(project::GeneratedProjectHeadersPublisher publisher) {
        session_->set_generated_project_headers_publisher(std::move(publisher));
    }

    /// Starts deferred decompilation after the backend's callback and initial analysis setup are complete.
    /// @return Success when the request is retained, or a project lifecycle/output configuration diagnostic.
    [[nodiscard]] core::Result<void> enable_decompilation_processing() const {
        return session_->enable_decompilation_processing();
    }

    /// Queries stable reverse dependency edges through the durable project index.
    /// @param key Stable entity category, identity, and optional facet to resolve.
    /// @param after_function_identity Exclusive identity cursor, or empty to begin the result page.
    /// @param limit Maximum returned functions, bounded to 500 by the index.
    /// @return Function identities and index-coverage evidence, or a query/storage error.
    [[nodiscard]] core::Result<decompilation_index::DependentFunctionPage>
    dependent_functions(const decompilation_index::DependencyKey& key, std::string_view after_function_identity,
                        std::uint32_t limit) const {
        return session_->dependent_functions(key, after_function_identity, limit);
    }

    /// Queries a bounded set of source files whose indexed contents use a semantic entity.
    [[nodiscard]] core::Result<decompilation_index::DependentSourceFilePage>
    dependent_source_files(const decompilation_index::DependencyKey& key,
                           const core::SourceFileIdentity& after_source_file, std::uint32_t limit) const {
        return session_->dependent_source_files(key, after_source_file, limit);
    }

    /// Queries a bounded set of source files that directly include the selected generated file.
    [[nodiscard]] core::Result<decompilation_index::DependentSourceFilePage>
    dependent_source_includers(const core::SourceFileIdentity& included_file,
                               const core::SourceFileIdentity& after_source_file, std::uint32_t limit) const {
        return session_->dependent_source_includers(included_file, after_source_file, limit);
    }

    /// Queries source files that include one or more typed owners of an exact physical path.
    [[nodiscard]] core::Result<decompilation_index::DependentSourceFilePage>
    dependent_source_includers(std::span<const core::SourceFileIdentity> included_files,
                               const core::SourceFileIdentity& after_source_file, std::uint32_t limit) const {
        return session_->dependent_source_includers(included_files, after_source_file, limit);
    }

    /// Resolves all typed owners of one project-relative source path through the persistent index.
    [[nodiscard]] core::Result<std::vector<core::SourceFileIdentity>>
    source_file_identities_by_path(std::string_view relative_path) const {
        return session_->source_file_identities_by_path(relative_path);
    }

    /// Resolves paths for one bounded source-file page through a set-oriented index query.
    [[nodiscard]] core::Result<std::vector<decompilation_index::SourceFileIndexRecord>>
    source_file_records(std::span<const core::SourceFileIdentity> identities) const {
        return session_->source_file_records(identities);
    }

    /// Reads compact queue counts for status panels without loading individual task records.
    /// @return Current durable decompilation lane counts or a storage diagnostic.
    [[nodiscard]] core::Result<task_queue::QueueCounts> runtime_task_counts() const {
        return session_->runtime_task_counts();
    }

    /// Reads indexed function coverage totals used to offer manual project-wide decompilation.
    [[nodiscard]] core::Result<decompilation_index::DecompilationWorkSummary>
    runtime_decompilation_work_summary() const {
        return session_->runtime_decompilation_work_summary();
    }

    /// Reads O(1) dependency and published-source coverage used to validate selective source mutations.
    [[nodiscard]] core::Result<decompilation_index::DependencyCoverageSummary>
    runtime_dependency_coverage_summary() const {
        return session_->runtime_dependency_coverage_summary();
    }

    /// Resolves the stable logical project-wide decompilation task, if it has been created.
    [[nodiscard]] core::Result<std::optional<task_queue::TaskRecord>> runtime_decompile_all_task() const {
        return session_->runtime_decompile_all_task();
    }

    /// Starts or reuses the durable all-internal-functions task.
    [[nodiscard]] core::Result<task_queue::EnqueueResult> start_decompile_all_functions() {
        return session_->start_decompile_all_functions();
    }

    /// Applies pause/resume/stop/restart to one permanent task identity.
    [[nodiscard]] core::Result<task_queue::TaskRecord>
    control_runtime_task(std::int64_t task_id, task_queue::TaskControlAction action) {
        return session_->control_runtime_task(task_id, action);
    }

    /// Reads recent runs for one stable task identity.
    [[nodiscard]] core::Result<std::vector<task_queue::TaskRunRecord>>
    runtime_task_runs(std::int64_t task_id, std::uint32_t limit = 20U) const {
        return session_->runtime_task_runs(task_id, limit);
    }

    /// Reads dependency-backfill state so background observers do not mistake admission gaps for a drained queue.
    /// @return Durable cursor and enumeration completion evidence, or a project storage diagnostic.
    [[nodiscard]] core::Result<std::optional<decompilation_index::DependencyBackfillProgress>>
    runtime_dependency_backfill_progress() const {
        return session_->runtime_dependency_backfill_progress();
    }

    /// Queues the selected functions and reverse-indexed dependents as durable work without waiting for native output.
    /// @param refresh_keys Stable semantic dependencies whose indexed users need regenerated artifacts.
    /// @param direct_refresh_functions Function identities that need work even without a reverse edge.
    /// @param force_native_decompilation Whether matching durable native artifacts must be recomputed.
    /// @param priority Queue scheduling priority; smaller values run before background tasks.
    /// @param on_functions_queued Optional callback invoked after each function page is durably admitted.
    /// @param source_overlay_revision Process-local source generation used to fence stale generated-source work.
    /// @return Success once the bounded task pages are durable, or a project/index/queue diagnostic.
    [[nodiscard]] core::Result<void> enqueue_decompilation_refresh(
        const std::vector<decompilation_index::DependencyKey>& refresh_keys,
        const std::vector<std::string>& direct_refresh_functions, bool force_native_decompilation,
        std::int32_t priority = 0,
        const std::function<void(std::span<const std::string>)>& on_functions_queued = {},
        bool restart_existing_tasks = false, std::uint64_t source_overlay_revision = 0U,
        const std::vector<core::SourceFileIdentity>& include_file_seeds = {},
        const std::vector<core::SourceFileIdentity>& source_file_regeneration_seeds = {}) const {
        return session_->enqueue_mutation_refresh(refresh_keys, direct_refresh_functions, force_native_decompilation,
                                                  priority, on_functions_queued,
                                                  restart_existing_tasks, source_overlay_revision, include_file_seeds,
                                                  source_file_regeneration_seeds);
    }

    /// Reads the current decompilation lane concurrency and enabled state.
    /// @return Persisted queue policy, or a storage diagnostic.
    [[nodiscard]] core::Result<task_queue::QueueConfiguration> runtime_task_configuration() const {
        return session_->runtime_task_configuration();
    }

    /// Reads one bounded metadata page from the durable decompilation task history.
    /// @param after_task_id Exclusive stable task cursor; zero starts at the oldest retained task.
    /// @param limit Maximum page size, bounded to 500 by the queue.
    /// @param status Optional exact task lifecycle state.
    /// @param task_kind Optional exact handler kind.
    /// @param function_identity Optional literal function identity prefix.
    /// @param search_text Optional literal substring matched by the SQLite task-history index.
    /// @return Lifecycle metadata without task payload JSON, or a storage diagnostic.
    [[nodiscard]] core::Result<std::vector<task_queue::TaskPageRecord>>
    runtime_task_page(std::int64_t after_task_id, std::uint32_t limit,
                      std::optional<std::string_view> status = std::nullopt,
                      std::optional<std::string_view> function_identity = std::nullopt,
                      std::optional<std::string_view> search_text = std::nullopt,
                      std::optional<std::string_view> task_kind = std::nullopt) const {
        return session_->runtime_task_page(after_task_id, limit, status, function_identity, search_text, task_kind);
    }

    /// Reads a revision-matching durable decompilation artifact for one function identity.
    /// @param function_identity Stable function ID to resolve from the current project revision.
    /// @return Complete matching artifact, empty for a cold or removed function, or a storage diagnostic.
    [[nodiscard]] core::Result<std::optional<decompilation_index::FunctionArtifactEnvelope>>
    durable_artifact(std::string_view function_identity) const {
        return session_->durable_artifact(function_identity);
    }

    /// Returns terminal no-code identities so generated-source inventory can omit functions with no decodable body.
    /// @return Sorted identities from the durable decompilation index, or a storage diagnostic.
    [[nodiscard]] core::Result<std::vector<std::string>> no_code_function_identities() const {
        return session_->no_code_function_identities();
    }

    /// Ensures the current native result is produced by the durable queue and waits for required output publication.
    /// @param function_identity Stable function ID selected from the current project revision.
    /// @param timeout Maximum caller wait; queued work remains durable if this caller stops waiting.
    /// @param force_refresh Whether to enqueue a successor when a current artifact is present but lacks supported input.
    /// @param cancellation Caller-owned signal that ends this wait without cancelling durable queued work.
    /// @return Current native artifact or a queue/worker/timeout/cancellation/revision diagnostic.
    [[nodiscard]] core::Result<decompilation_index::FunctionArtifactEnvelope>
    materialize_durable_artifact(std::string_view function_identity,
                                 std::chrono::milliseconds timeout = std::chrono::minutes{10},
                                 bool force_refresh = false,
                                 std::stop_token cancellation = {}) const {
        return session_->materialize_durable_artifact(function_identity, timeout, force_refresh, cancellation);
    }

    /// Persists one RPC-ready function presentation beside the exact durable native artifact generation.
    /// @param function_identity Stable function ID whose generated source/graph projection is being cached.
    /// @param input_fingerprint Native artifact fingerprint that the presentation was built from.
    /// @param presentation_json Versioned JSON projection containing RPC source, graph, local, and mapping fields.
    /// @return Success or a stale-generation/storage diagnostic.
    [[nodiscard]] core::Result<void> cache_presentation_artifact(std::string_view function_identity,
                                                                  std::string_view input_fingerprint,
                                                                  std::string_view presentation_json) const {
        return session_->cache_presentation_artifact(function_identity, input_fingerprint, presentation_json);
    }

    /// Rebuilds the current type/field recent-page projection after migration source files are published.
    [[nodiscard]] core::Result<void> rebuild_type_search_page_projection() {
        return session_->rebuild_type_search_page_projection();
    }

    /// Commits a bounded provider stream through the project's immutable-object, event, and projection path.
    /// @param read_entity Pulls normalized provider-neutral entities until it returns an empty optional.
    /// @param format_id Stable source-format identity registered by a migration provider.
    /// @param source_name Display-safe source Program name.
    /// @param source_path Canonical source file or folder selected for migration.
    /// @param source_snapshot_id Provider identity or digest describing the exported source state.
    /// @param extraction_entities Exact normalized entity family totals from the provider's extraction plan.
    /// @param source_metadata_json Provider-neutral source metadata retained with the event.
    /// @return Durable revision and measured project storage totals, or a persistence diagnostic.
    [[nodiscard]] core::Result<project::ProjectMigrationCommitSummary> import_migration_stream(
        const core::contracts::MigrationEntityReader& read_entity, std::string format_id, std::string source_name,
        std::string source_path, std::string source_snapshot_id,
        std::string source_metadata_json,
        const std::vector<core::contracts::MigrationEntityProgress>& extraction_entities,
        const core::contracts::MigrationEntityProgressReader& extraction_progress,
        const core::contracts::MigrationProgressHandler& report) {
        return session_->import_migration_stream(read_entity, std::move(format_id), std::move(source_name),
                                                 std::move(source_path), std::move(source_snapshot_id),
                                                 std::move(source_metadata_json), extraction_entities,
                                                 extraction_progress, report);
    }

    /// Decodes one bounded instruction through the project-scoped Sleigh service.
    /// @param request Typed request containing the caller's inputs for this operation.
    [[nodiscard]] core::Result<core::DecodedInstruction>
    decode_instruction(const core::contracts::DecodeRequest& request) const {
        return session_->decode_instruction(request);
    }

    /// Builds one local Global DFG from revision-fenced project Low P-code and the active project ABI.
    /// @param function Function snapshot returned by this facade's project query.
    /// @param function_row_sequence Durable row sequence belonging to that exact snapshot.
    /// @param policy Per-function resource limits.
    /// @return Immutable graph stored under the session's bounded Global DFG residency policy.
    [[nodiscard]] core::Result<std::shared_ptr<const core::contracts::GlobalDfgLocalGraph>>
    build_global_dfg_function(const core::FunctionSnapshot& function, std::uint64_t function_row_sequence,
                              program_analysis::GlobalDfgFunctionSourcePolicy policy = {}) {
        return session_->build_global_dfg_function(function, function_row_sequence, policy);
    }

    /// Reads the active durable DFG-only generation summary without loading its function inventory.
    [[nodiscard]] core::Result<std::optional<program_analysis::ActiveDfgGeneration>>
    active_global_dfg_generation() const {
        return session_->active_global_dfg_generation();
    }

    /// Reads the active durable PSM snapshot and its freshness against the active DFG generation.
    [[nodiscard]] core::Result<std::optional<program_analysis::ActivePsmGeneration>>
    active_program_semantic_model_generation() const {
        return session_->active_program_semantic_model_generation();
    }

    /// Reads one bounded PSM group page for a function identity through the indexed projection.
    [[nodiscard]] core::Result<program_analysis::PsmFunctionGroupIndexPage>
    program_semantic_model_function_groups(std::string_view generation_id, std::string_view function_key,
                                          std::optional<std::uint32_t> after_group_id,
                                          std::uint32_t limit) const {
        return session_->program_semantic_model_function_groups(
            generation_id, function_key, after_group_id, limit);
    }

    /// Resolves one graph-local DFG node to the contextual PSM views that contain it.
    [[nodiscard]] core::Result<program_analysis::PsmNodeViewIndexPage> program_semantic_model_node_views(
        std::string_view generation_id, std::string_view function_key, std::string_view node_kind,
        std::uint64_t local_id, std::optional<std::uint32_t> after_group_id, std::uint32_t limit) const {
        return session_->program_semantic_model_node_views(
            generation_id, function_key, node_kind, local_id, after_group_id, limit);
    }

    /// Reads one bounded field-evidence page for a selected PSM object group.
    [[nodiscard]] core::Result<program_analysis::PsmFieldIndexPage>
    program_semantic_model_group_fields(std::string_view generation_id, std::uint32_t group_id,
                                        std::optional<std::uint32_t> after_field_index,
                                        std::uint32_t limit) const {
        return session_->program_semantic_model_group_fields(
            generation_id, group_id, after_field_index, limit);
    }

    /// Reads one bounded page of field observations located through a stable DFG provenance anchor.
    [[nodiscard]] core::Result<program_analysis::PsmFieldAnchorIndexPage>
    program_semantic_model_field_evidence(
        std::string_view generation_id, program_analysis::PsmFieldAnchorKind anchor_kind,
        std::string_view stable_anchor, std::optional<program_analysis::PsmFieldAnchorCursor> after_cursor,
        std::uint32_t limit) const {
        return session_->program_semantic_model_field_evidence(
            generation_id, anchor_kind, stable_anchor, after_cursor, limit);
    }

    /// Reads one bounded page of outgoing related object-group IDs through the project query surface.
    [[nodiscard]] core::Result<program_analysis::PsmGroupRelationIndexPage>
    program_semantic_model_group_relations(std::string_view generation_id, std::uint32_t group_id,
                                           std::optional<std::uint32_t> after_related_group_id,
                                           std::uint32_t limit) const {
        return session_->program_semantic_model_group_relations(
            generation_id, group_id, after_related_group_id, limit);
    }

    /// Reads one bounded, indexed PSM relation page for a stable DFG node in either direction.
    [[nodiscard]] core::Result<program_analysis::PsmSemanticRelationIndexPage>
    program_semantic_model_relations(
        std::string_view generation_id, std::string_view function_key, std::string_view node_kind,
        std::uint64_t local_id, std::string_view direction, std::optional<std::uint8_t> relation_kind,
        std::optional<program_analysis::PsmSemanticRelationCursor> after_cursor, std::uint32_t limit) const {
        return session_->program_semantic_model_relations(
            generation_id, function_key, node_kind, local_id, direction, relation_kind, after_cursor, limit);
    }

    /// Reads a keyset page of proof-DAG items for one relation without loading neighboring relations.
    [[nodiscard]] core::Result<program_analysis::PsmSemanticProofIndexPage>
    program_semantic_model_proofs(std::string_view generation_id, std::uint32_t relation_index,
                                  std::optional<program_analysis::PsmSemanticProofCursor> after_cursor,
                                  std::uint32_t limit) const {
        return session_->program_semantic_model_proofs(generation_id, relation_index, after_cursor, limit);
    }

    /// Reads one bounded group summary and its page of contributing functions from the persisted PSM index.
    [[nodiscard]] core::Result<program_analysis::PsmGroupSummaryPage>
    program_semantic_model_group_summary(std::string_view generation_id, std::uint32_t group_id,
                                         std::optional<std::string_view> after_function_key,
                                         std::uint32_t limit) const {
        return session_->program_semantic_model_group_summary(
            generation_id, group_id, after_function_key, limit);
    }

    /// Reads one generation-pinned typed PSM context payload by its deduplicated context ID.
    [[nodiscard]] core::Result<std::optional<std::string>> program_semantic_model_context(
        std::string_view generation_id, std::uint32_t context_id) const {
        return session_->program_semantic_model_context(generation_id, context_id);
    }

    /// Reads one bounded page of indexed PSM frontiers filtered by a function, group, or stable reason code.
    [[nodiscard]] core::Result<program_analysis::PsmFrontierIndexPage> program_semantic_model_frontiers(
        std::string_view generation_id, std::optional<std::string_view> function_key,
        std::optional<std::uint32_t> group_id, std::optional<std::string_view> reason,
        std::optional<std::uint32_t> after_frontier_index, std::uint32_t limit) const {
        return session_->program_semantic_model_frontiers(
            generation_id, function_key, group_id, reason, after_frontier_index, limit);
    }

    /// Reads one bounded page of indexed indirect-call target candidates and their machine provenance.
    [[nodiscard]] core::Result<program_analysis::PsmDispatchIndexPage> program_semantic_model_dispatch(
        std::string_view generation_id, std::string_view function_key,
        std::optional<std::string_view> callsite_anchor,
        std::optional<std::string_view> after_callsite_anchor, std::uint32_t limit) const {
        return session_->program_semantic_model_dispatch(
            generation_id, function_key, callsite_anchor, after_callsite_anchor, limit);
    }

    /// Reads one PSM CALLIND resolution fact by exact Global DFG operation identity.
    [[nodiscard]] core::Result<std::optional<program_analysis::PsmDispatchIndexRow>>
    program_semantic_model_dispatch_for_operation(std::string_view generation_id,
        std::string_view function_key, std::uint64_t operation_local_id) const {
        return session_->program_semantic_model_dispatch_for_operation(
            generation_id, function_key, operation_local_id);
    }

    /// Reads a keyset page of semantic-tag assignments from a sealed PSM generation.
    [[nodiscard]] core::Result<program_analysis::PsmTagAssignmentIndexPage> program_semantic_model_tags(
        std::string_view generation_id, std::optional<std::string_view> tag,
        std::optional<std::uint64_t> after_assignment_index, std::uint32_t limit) const {
        return session_->program_semantic_model_tags(generation_id, tag, after_assignment_index, limit);
    }

    /// Reads the atomically selected DFG/PSM generation manifest.
    [[nodiscard]] core::Result<std::optional<program_analysis::ActiveAnalysisBundle>>
    active_program_analysis_bundle() const {
        return session_->active_program_analysis_bundle();
    }

    /// Atomically pins the selected analysis bundle for a query that may continue across RPC pages.
    [[nodiscard]] core::Result<program_analysis::ProgramAnalysisBundleReadPin>
    pin_active_program_analysis_bundle(std::string_view owner_id,
                                       std::chrono::milliseconds lease_duration = std::chrono::minutes{5}) {
        return session_->pin_active_program_analysis_bundle(owner_id, lease_duration);
    }

    /// Renews a live continuation pin without reviving an expired lease.
    [[nodiscard]] core::Result<program_analysis::ProgramAnalysisBundleReadPin>
    renew_program_analysis_bundle_pin(std::uint64_t pin_id, std::string_view owner_id,
                                      std::chrono::milliseconds lease_duration = std::chrono::minutes{5}) {
        return session_->renew_program_analysis_bundle_pin(pin_id, owner_id, lease_duration);
    }

    /// Checks the durable cursor pin before the runtime releases its process-local value-flow worklist.
    [[nodiscard]] core::Result<void> validate_program_analysis_bundle_pin(
        std::uint64_t pin_id, std::string_view owner_id, std::string_view bundle_id) const {
        return session_->validate_program_analysis_bundle_pin(pin_id, owner_id, bundle_id);
    }

    /// Releases the bundle pin owned by one completed or abandoned continuation.
    [[nodiscard]] core::Result<void> release_program_analysis_bundle_pin(std::uint64_t pin_id,
                                                                         std::string_view owner_id) {
        return session_->release_program_analysis_bundle_pin(pin_id, owner_id);
    }

    /// Reads one bounded function-membership page from a sealed Global DFG generation.
    [[nodiscard]] core::Result<program_analysis::DfgGenerationFunctionPage>
    global_dfg_generation_function_page(std::string_view generation_id,
                                        std::optional<std::string_view> after_function_key,
                                        std::uint32_t limit) const {
        return session_->global_dfg_generation_function_page(generation_id, after_function_key, limit);
    }

    /// Reads one exact membership row from a sealed DFG generation without paging through its function inventory.
    [[nodiscard]] core::Result<program_analysis::DfgGenerationFunction>
    global_dfg_generation_function(std::string_view generation_id, std::string_view function_key) const {
        return session_->global_dfg_generation_function(generation_id, function_key);
    }

    /// Resolves body-backed members at one exact code address through SQLite's generation-local entry index.
    [[nodiscard]] core::Result<std::vector<program_analysis::DfgGenerationFunction>>
    global_dfg_generation_functions_at_entry(std::string_view generation_id, std::string_view address_space,
                                             std::uint64_t entry_offset, std::uint32_t limit) const {
        return session_->global_dfg_generation_functions_at_entry(
            generation_id, address_space, entry_offset, limit);
    }

    /// Acquires one exact local graph body from the active DFG generation, restoring it from durable Low P-code if cold.
    [[nodiscard]] core::Result<core::contracts::GlobalDfgLocalGraphLease>
    lease_global_dfg_generation_function(std::string_view generation_id, std::string_view function_key) const {
        return session_->lease_global_dfg_generation_function(generation_id, function_key);
    }

    /// Reads a generation-pinned local graph section page from its durable ObjectStore representation.
    [[nodiscard]] core::Result<program_analysis::DfgGraphSectionPage>
    global_dfg_generation_function_section_page(std::string_view generation_id, std::string_view function_key,
                                                program_analysis::DfgGraphSection section, std::uint64_t offset,
                                                std::uint32_t page_size) const {
        return session_->global_dfg_generation_function_section_page(
            generation_id, function_key, section, offset, page_size);
    }

    /// Reads one page from the Global DFG's canonical transparent bit-range value-flow traversal.
    [[nodiscard]] core::Result<core::contracts::GlobalDfgValueFlowPage> global_dfg_value_flow_page(
        const core::contracts::GlobalDfgValueFlowPageRequest& request) const {
        return session_->global_dfg_value_flow_page(request);
    }

    /// Reads the current Global DFG query revision without copying the function inventory or graph bodies.
    [[nodiscard]] core::Result<std::uint64_t> global_dfg_target_snapshot_version() const {
        return session_->global_dfg_target_snapshot_version();
    }

    /// Releases an abandoned cursor while keeping the service's process-wide byte/session budgets available.
    [[nodiscard]] core::Result<void> release_global_dfg_value_flow_cursor(
        const core::contracts::GlobalDfgValueFlowCursor& cursor) const {
        return session_->release_global_dfg_value_flow_cursor(cursor);
    }

    /// Reads the durable project semantic-analysis task, if this project has requested one.
    [[nodiscard]] core::Result<std::optional<task_queue::TaskRecord>>
    runtime_program_semantics_task(bool include_psm = false) const {
        return session_->runtime_program_semantics_task(include_psm);
    }

    /// Starts or coalesces the current project's explicit DFG-only analysis build.
    [[nodiscard]] core::Result<task_queue::EnqueueResult> start_program_semantics_dfg_build() {
        return session_->start_program_semantics_dfg_build();
    }

    /// Starts or coalesces DFG construction followed by the project-wide Program Semantic Model build.
    [[nodiscard]] core::Result<task_queue::EnqueueResult> start_program_semantic_model_build() {
        return session_->start_program_semantic_model_build();
    }

    /// Reads a bounded byte range from the immutable primary PE image through its lock-free read handle.
    /// @param address Starting preferred-image address requested by the Listing renderer.
    /// @param size Number of bytes to copy, bounded by the caller's page size.
    /// @return Exact primary-image bytes or a lifecycle/range diagnostic.
    [[nodiscard]] core::Result<core::Bytes> read_project_memory(core::Address address, std::size_t size) const {
        return session_->read_project_memory(std::move(address), size);
    }

    /// Returns the processor register name for one storage range using the project's Sleigh decoder.
    /// @param space_name Address-space name to register or resolve.
    /// @param offset Register storage offset within the named address space.
    /// @param size Register storage width in bytes.
    [[nodiscard]] std::string register_name(std::string_view space_name, std::uint64_t offset,
                                            std::uint32_t size) const {
        return session_->register_name(space_name, offset, size);
    }

    /// Resolves one named processor register to its exact address-space storage through the project decoder.
    /// @param name Processor register name declared by the active Sleigh specification.
    /// @return Exact register bank and byte range, or no value when the register is unknown.
    [[nodiscard]] std::optional<core::StorageLocation> register_storage(std::string_view name) const {
        return session_->register_storage(name);
    }

    /// Creates one namespace at an unused current spelling and returns its stable identity.
    [[nodiscard]] core::Result<core::NamespaceSnapshot> create_namespace(std::string path) {
        return session_->create_namespace(std::move(path));
    }

    /// Renames a namespace by stable identity instead of using its current spelling as an entity key.
    [[nodiscard]] core::Result<core::Revision> rename_namespace(
        const core::NamespaceId& namespace_id, std::string current_path, std::string new_path,
        std::optional<core::Revision> expected = std::nullopt,
        std::optional<core::SourceFileIdentity> source_file_seed = std::nullopt) {
        return session_->rename_namespace(namespace_id, std::move(current_path), std::move(new_path), expected,
                                           std::move(source_file_seed));
    }

    /// Commits one complete data-type descriptor and returns its revision.
    /// @param type Data type descriptor to validate, persist, or render.
    /// @param expected Expected current project revision for optimistic concurrency.
    [[nodiscard]] core::Result<core::Revision> upsert_data_type(core::DataTypeDescriptor type,
                                                                std::optional<core::Revision> expected = std::nullopt) {
        return session_->upsert_data_type(std::move(type), expected);
    }

    /// Commits related generated-source memberships and per-file layout settings in one synchronous event batch.
    [[nodiscard]] core::Result<core::Revision>
    mutate_generated_source_files(std::vector<core::GeneratedSourceFile> files, std::vector<std::string> removals,
                                  std::optional<core::Revision> expected = std::nullopt,
                                  bool refresh_includers = true) {
        return session_->mutate_generated_source_files(std::move(files), std::move(removals), expected,
                                                       refresh_includers);
    }

    /// Commits one generated-source layout and its file-local member sequence.
    [[nodiscard]] core::Result<core::Revision>
    upsert_generated_source_file(core::GeneratedSourceFile file,
                                 std::optional<core::Revision> expected = std::nullopt) {
        return session_->upsert_generated_source_file(std::move(file), expected);
    }

    /// Removes an empty generated-source layout.
    [[nodiscard]] core::Result<core::Revision>
    remove_generated_source_file(std::string file_id, std::optional<core::Revision> expected = std::nullopt) {
        return session_->remove_generated_source_file(std::move(file_id), expected);
    }

    /// Removes one data type after caller-side dependency validation.
    /// @param type_id Stable type identity to resolve.
    /// @param expected Expected current project revision for optimistic concurrency.
    [[nodiscard]] core::Result<core::Revision> remove_data_type(std::string type_id,
                                                                std::optional<core::Revision> expected = std::nullopt) {
        return session_->remove_data_type(std::move(type_id), expected);
    }

    /// Queues native decompilation for one current function snapshot at a selected background/interactive priority.
    /// @param function Function identity or snapshot to process.
    /// @param priority Scheduling class; background source materialization must not starve interactive requests.
    /// @param wait_for_capacity Whether submission waits for worker queue capacity before returning.
    /// @param local_variable_overrides Function-scoped local type selections applied only to this native request.
    /// @param signature_override Optional ABI snapshot to keep local type edits from changing an inferred function
    /// prototype.
    /// @return A runtime task, or a failed task when the current function is unavailable.
    [[nodiscard]] recode::runtime::workers::Task<core::Result<core::Decompilation>>
    decompile(core::FunctionKey function,
              recode::runtime::workers::WorkPriority priority = recode::runtime::workers::WorkPriority::interactive,
              bool wait_for_capacity = false,
              std::vector<core::VariableDescription> local_variable_overrides = {},
              std::optional<core::FunctionSignature> signature_override = std::nullopt) {
        return session_->decompile(std::move(function), priority, wait_for_capacity,
                                   std::move(local_variable_overrides), std::move(signature_override));
    }

    /// Queues native decompilation from an immutable project or migration function snapshot.
    /// @param function Function snapshot selected by the current project model.
    /// @param priority Scheduling class; interactive work can outrank source-tree generation.
    /// @param wait_for_capacity Whether submission waits for worker-queue capacity.
    /// @param local_variable_overrides Function-scoped local type selections applied only to this request.
    /// @param signature_override Optional ABI snapshot that preserves an inferred prototype during local type edits.
    /// @return A queued decompilation task, or a failed task when the native context is unavailable.
    [[nodiscard]] recode::runtime::workers::Task<core::Result<core::Decompilation>>
    decompile(core::FunctionSnapshot function,
              recode::runtime::workers::WorkPriority priority =
                  recode::runtime::workers::WorkPriority::interactive,
              bool wait_for_capacity = false,
              std::vector<core::VariableDescription> local_variable_overrides = {},
              std::optional<core::FunctionSignature> signature_override = std::nullopt) {
        return session_->decompile(std::move(function), priority, wait_for_capacity,
                                   std::move(local_variable_overrides), std::move(signature_override));
    }

    /// Decompiles function snapshots in bounded waves and consumes each result span before releasing its storage.
    ///
    /// `functions` retain input ordering; the consumer receives a non-retainable span and its first input index.
    /// It returns an error if a function fails or the consumer rejects a completed wave.
    /// @param functions Immutable function snapshots to decompile as one batch.
    /// @param consume_wave Callback that consumes one coalesced trigger wave.
    [[nodiscard]] core::Result<void> decompile_batch(std::span<const core::FunctionSnapshot> functions,
                                                     const core::contracts::DecompilationBatchConsumer& consume_wave) {
        return session_->decompile_batch(functions, consume_wave);
    }

    /// Executes one typed command through the project commit lane.
    /// @param request Typed request containing the caller's inputs for this operation.
    [[nodiscard]] core::Result<core::contracts::CommandResponse>
    execute(const core::contracts::CommandRequest& request) {
        return session_->handle(request);
    }

    /// Closes this project and releases its manager slot.
    void close() noexcept {
        if (session_) {
            const auto project = session_->id();
            runtime_->projects().close(project);
            session_.reset();
        }
    }

    /// Returns the stable project identity.
    [[nodiscard]] const core::ProjectId& id() const noexcept {
        return session_->id();
    }

private:
    /// Stores only native facade ownership and the opaque project session.
    /// @param runtime Runtime core that supplies project services to the facade.
    /// @param session Project or debugger session that owns the requested state.
    ProjectFacade(std::shared_ptr<project::RuntimeCore> runtime, std::shared_ptr<project::ProjectSession> session)
        : runtime_(std::move(runtime)), session_(std::move(session)) {}

    /// Shared runtime services used by the project session.
    std::shared_ptr<project::RuntimeCore> runtime_;
    /// Active project session receiving the facade's typed operations.
    std::shared_ptr<project::ProjectSession> session_;
};

} // namespace recode::runtime::api
