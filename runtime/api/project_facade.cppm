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
import recode.runtime.source_materialization.providers;
import recode.runtime.source_materialization.file_publisher;
import recode.observability.telemetry;

export namespace recode::runtime::api {

namespace task_queue = recode::runtime::task_queue;
namespace decompilation_index = recode::runtime::decompilation_index;
namespace telemetry = recode::observability::telemetry;

namespace source_materialization_detail {

[[nodiscard]] core::Result<decompilation_index::DependencyEntityKind>
dependency_kind(core::SourceDependencyEntityKind kind) {
    switch (kind) {
    case core::SourceDependencyEntityKind::function:
        return decompilation_index::DependencyEntityKind::function;
    case core::SourceDependencyEntityKind::global_symbol:
        return decompilation_index::DependencyEntityKind::global_symbol;
    case core::SourceDependencyEntityKind::data_type:
        return decompilation_index::DependencyEntityKind::data_type;
    case core::SourceDependencyEntityKind::structure_field:
        return decompilation_index::DependencyEntityKind::structure_field;
    case core::SourceDependencyEntityKind::enum_value:
        return decompilation_index::DependencyEntityKind::enum_value;
    case core::SourceDependencyEntityKind::function_parameter:
        return decompilation_index::DependencyEntityKind::function_parameter;
    case core::SourceDependencyEntityKind::function_return:
        return decompilation_index::DependencyEntityKind::function_return;
    case core::SourceDependencyEntityKind::memory_region:
        return decompilation_index::DependencyEntityKind::memory_region;
    case core::SourceDependencyEntityKind::call_target:
        return decompilation_index::DependencyEntityKind::call_target;
    case core::SourceDependencyEntityKind::other:
        return decompilation_index::DependencyEntityKind::other;
    case core::SourceDependencyEntityKind::namespace_id:
        return decompilation_index::DependencyEntityKind::namespace_id;
    default:
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Unsupported source dependency entity kind"));
    }
}

[[nodiscard]] core::SourceDependencyCoverage source_coverage(
    decompilation_index::DependencyCoverage coverage) noexcept {
    switch (coverage) {
    case decompilation_index::DependencyCoverage::complete:
        return core::SourceDependencyCoverage::complete;
    case decompilation_index::DependencyCoverage::partial:
        return core::SourceDependencyCoverage::partial;
    case decompilation_index::DependencyCoverage::unknown:
        return core::SourceDependencyCoverage::unknown;
    }
    return core::SourceDependencyCoverage::unknown;
}

} // namespace source_materialization_detail

/// Exposes a narrow native C++ project API without leaking runtime/service implementation types.
class ProjectFacade final : public core::contracts::ISourceMaterializationRuntimeAccess {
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

    /// Installs the RPC-owned request and progress callbacks used by recovered durable analyzer tasks.
    void set_analysis_task_callbacks(project::AnalysisTaskOptionsDecoder options_decoder,
                                     project::AnalysisTaskProgressPublisher progress_publisher,
                                     project::AnalysisTaskCompletionHandler completion_handler) {
        session_->set_analysis_task_callbacks(std::move(options_decoder), std::move(progress_publisher),
                                              std::move(completion_handler));
    }

    /// Enqueues one user-requested analyzer profile on the per-project serial analysis lane.
    [[nodiscard]] core::Result<task_queue::TaskRecord> enqueue_analysis_run(std::string request_json) {
        return session_->enqueue_analysis_run(std::move(request_json));
    }

    /// Enables recovered analyzer tasks after RPC callbacks are installed.
    [[nodiscard]] core::Result<void> enable_analysis_processing() const {
        return session_->enable_analysis_processing();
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

    /// Creates the runtime-owned generated-source index provider for this active project session.
    [[nodiscard]] recode::runtime::source_materialization::ProjectSourceMaterializationFileIndexProvider
    source_materialization_file_index_provider() const {
        return recode::runtime::source_materialization::ProjectSourceMaterializationFileIndexProvider{
            session_->dependency_index()};
    }

    /// Publishes one materialized source generation through the runtime file-index and filesystem providers.
    [[nodiscard]] core::Result<recode::runtime::source_materialization::ProjectSourceMaterializationPublicationResult>
    publish_materialized_source_file(const core::SourceMaterializedFile& file,
                                     const std::filesystem::path& output_root) const {
        return source_materialization_file_index_provider().publish_materialized_file(file, output_root);
    }

    /// Removes an unowned prior path and queues direct include users after a moved file publication commits.
    /// Call this only after optional companion outputs have had a chance to publish at the new path.
    [[nodiscard]] core::Result<void> complete_materialized_source_file_publication(
        const core::SourceMaterializedFile& file,
        const recode::runtime::source_materialization::ProjectSourceMaterializationPublicationResult& publication,
        const std::filesystem::path& output_root) const {
        telemetry::Span span{"source.runtime.publication.follow_up", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        if (publication.superseded || !publication.previous_relative_path ||
            *publication.previous_relative_path == file.relative_path) {
            span.result(publication.superseded ? "superseded" : "no_path_move");
            return {};
        }
        const std::filesystem::path old_relative_path{*publication.previous_relative_path};
        if (output_root.empty() || file.source_identity.id.empty() || old_relative_path.empty() ||
            old_relative_path.is_absolute() || old_relative_path.has_root_name() ||
            old_relative_path.has_root_directory() ||
            std::ranges::any_of(old_relative_path, [](const auto& component) {
                return component.empty() || component == "." || component == "..";
            })) {
            const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Moved generated source has an unsafe previous path");
            span.fail(error, "invalid_previous_path");
            return std::unexpected(error);
        }
        span.attribute("recode.source.runtime.publication.previous_path", *publication.previous_relative_path);
        const auto live_query = query();
        auto current_query = live_query ? live_query->pinned_snapshot() : nullptr;
        if (!current_query) {
            const auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "Unable to inspect current owners of a moved generated source file");
            span.fail(error, "current_query_unavailable");
            return std::unexpected(error);
        }
        const recode::runtime::source_materialization::ProjectSourceMaterializationQueryProvider
            current_provider{current_query};
        const auto current_layout = current_provider.generated_source_file_by_path(*publication.previous_relative_path);
        if (!current_layout) {
            span.fail(current_layout.error(), "previous_path_owner_lookup_failed");
            return std::unexpected(current_layout.error());
        }
        std::size_t removed_file_count{};
        if (!current_layout->has_value()) {
            const auto old_target = output_root / old_relative_path;
            const auto removed = recode::runtime::source_materialization::GeneratedSourceFilePublisher::remove(
                old_target);
            if (!removed) {
                span.fail(removed.error(), "previous_source_removal_failed");
                return std::unexpected(removed.error());
            }
            removed_file_count += *removed ? 1U : 0U;
            if (old_relative_path.extension() == ".cpp") {
                auto old_masm_relative_path = old_relative_path;
                old_masm_relative_path.replace_extension(".asm");
                const auto removed_masm =
                    recode::runtime::source_materialization::GeneratedSourceFilePublisher::remove(
                        output_root / old_masm_relative_path);
                if (!removed_masm) {
                    span.fail(removed_masm.error(), "previous_masm_removal_failed");
                    return std::unexpected(removed_masm.error());
                }
                removed_file_count += *removed_masm ? 1U : 0U;
            }
        }
        current_query.reset();
        const std::vector<core::SourceFileIdentity> include_file_seeds{file.source_identity};
        const auto queued = enqueue_decompilation_refresh({}, {}, false, 20, {}, false, 0U, include_file_seeds);
        if (!queued) {
            span.fail(queued.error(), "moved_file_include_refresh_enqueue_failed");
            return queued;
        }
        span.attribute("recode.source.runtime.publication.removed_file_count",
                       static_cast<std::int64_t>(removed_file_count));
        span.result("moved_file_follow_up_admitted");
        return {};
    }

    /// Creates a request-scoped source-input provider pinned to the supplied immutable project query.
    [[nodiscard]] recode::runtime::source_materialization::ProjectSourceMaterializationInputProvider
    source_materialization_input_provider(
        std::shared_ptr<const core::contracts::IProjectQuery> query) const {
        return recode::runtime::source_materialization::ProjectSourceMaterializationInputProvider{
            std::move(query), session_->dependency_index()};
    }

    /// Registers source-layer file regeneration for typed file-only fan-out work.
    void set_generated_source_file_task_publisher(project::GeneratedSourceFileTaskPublisher publisher) {
        session_->set_generated_source_file_task_publisher(std::move(publisher));
    }

    /// Registers the source-layer callback used after each C++ file publication to regenerate its MASM companion.
    void set_generated_masm_companion_task_publisher(project::GeneratedMasmCompanionTaskPublisher publisher) {
        session_->set_generated_masm_companion_task_publisher(std::move(publisher));
    }

    /// Registers streaming publication for standalone MASM data-section regeneration tasks.
    void set_generated_masm_data_section_task_publisher(
        project::GeneratedMasmDataSectionTaskPublisher publisher) {
        session_->set_generated_masm_data_section_task_publisher(std::move(publisher));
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

    /// Registers bounded setup and finalization callbacks for project-header source-refresh tasks.
    void set_generated_project_header_queue_callbacks(project::GeneratedProjectHeaderLayoutPreparer layout_preparer,
                                                       project::GeneratedProjectHeaderFinalizer finalizer) {
        session_->set_generated_project_header_queue_callbacks(std::move(layout_preparer), std::move(finalizer));
    }

    /// Enqueues shared-header work through the existing source-refresh coordinator and file-regeneration tasks.
    [[nodiscard]] core::Result<task_queue::EnqueueResult> enqueue_project_headers_generation() {
        return session_->enqueue_project_headers_generation();
    }

    /// Queues a constant-size request to refresh the initialized data-like section catalog in the background.
    [[nodiscard]] core::Result<std::size_t>
    enqueue_masm_data_section_generation(std::uint64_t source_overlay_revision = 0U) {
        return session_->enqueue_masm_data_section_inventory_refresh(source_overlay_revision);
    }

    /// Reads the stable project-header coordinator row for task queue and source-tree lifecycle decisions.
    [[nodiscard]] core::Result<std::optional<task_queue::TaskRecord>> runtime_project_headers_task() const {
        return session_->runtime_project_headers_task();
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

    /// Queries a bounded reverse-dependency page through materialization's backend-independent dependency key.
    /// @param dependency Stable materialized-source identity and optional facet.
    /// @param after_function_identity Exclusive identity cursor, or empty to begin the result page.
    /// @param limit Maximum returned functions, bounded to 500 by the runtime index.
    /// @return Function identities and materialized-source coverage evidence, or a query/storage error.
    [[nodiscard]] core::Result<core::SourceMaterializationDependentFunctionPage>
    source_dependent_functions(const core::SourceEntityDependency& dependency,
                               std::string_view after_function_identity, std::uint32_t limit) const override {
        if (dependency.entity_id.empty() || dependency.entity_id.size() > 4096U || dependency.facet.size() > 256U ||
            after_function_identity.size() > 512U || limit == 0U || limit > 500U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Source dependent-function query exceeds its indexed bounds"));
        const auto kind = source_materialization_detail::dependency_kind(dependency.entity_kind);
        if (!kind)
            return std::unexpected(kind.error());
        const auto selected = session_->dependent_functions(
            {*kind, dependency.entity_id, dependency.facet}, after_function_identity, limit);
        if (!selected)
            return std::unexpected(selected.error());
        return core::SourceMaterializationDependentFunctionPage{selected->function_identities,
                                                                selected->next_cursor,
                                                                selected->indexed_revision,
                                                                source_materialization_detail::source_coverage(
                                                                    selected->coverage)};
    }

    /// Reads one current serialized durable artifact for a runtime source-materialization provider.
    [[nodiscard]] core::Result<std::optional<std::string>>
    source_durable_artifact_json(std::string_view function_identity) const override {
        const auto artifact = session_->durable_artifact(function_identity);
        if (!artifact)
            return std::unexpected(artifact.error());
        if (!artifact->has_value())
            return std::optional<std::string>{};
        return std::optional<std::string>{artifact->value().artifact_json};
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

    /// Reads source-file records for a bounded set of exact output paths through one indexed query.
    [[nodiscard]] core::Result<std::vector<decompilation_index::SourceFileIndexRecord>>
    source_file_records_by_paths(std::span<const std::string> relative_paths) const {
        return session_->source_file_records_by_paths(relative_paths);
    }

    /// Resolves paths for one bounded source-file page through a set-oriented index query.
    [[nodiscard]] core::Result<std::vector<decompilation_index::SourceFileIndexRecord>>
    source_file_records(std::span<const core::SourceFileIdentity> identities) const {
        return session_->source_file_records(identities);
    }

    /// Resolves published source-file records for one bounded identity set, skipping identities with no snapshot.
    [[nodiscard]] core::Result<std::vector<decompilation_index::SourceFileIndexRecord>>
    source_file_records_if_present(std::span<const core::SourceFileIdentity> identities) const {
        return session_->source_file_records_if_present(identities);
    }

    /// Reads the durable generated-source revision watermark through the runtime source index.
    [[nodiscard]] core::Result<std::uint64_t> latest_source_file_project_revision() const override {
        return session_->latest_source_file_project_revision();
    }

    /// Reads the durable per-file source-generation watermark through the runtime source index.
    [[nodiscard]] core::Result<std::uint64_t> latest_source_file_generation() const override {
        return session_->latest_source_file_generation();
    }

    /// Reads typed ranges from the exact current generated-source file generation.
    [[nodiscard]] core::Result<std::optional<core::SourceMaterializationSourceMapSnapshot>>
    source_file_source_map(const core::SourceFileIdentity& identity) const override {
        return session_->source_file_source_map(identity);
    }

    [[nodiscard]] core::Result<std::optional<core::SourceMaterializationSourceMapPage>>
    source_file_source_map_page(const core::SourceFileIdentity& identity,
                                std::span<const core::SourceMaterializationSourceMapEntity> entity_filter,
                                std::optional<std::uint64_t> after_ordinal, std::size_t limit) const override {
        return session_->source_file_source_map_page(identity, entity_filter, after_ordinal, limit);
    }

    [[nodiscard]] core::Result<std::optional<core::SourceMaterializationFunctionMapPage>>
    source_function_map_page(std::string_view function_identity,
                             core::SourceMaterializationFunctionMapKind map_kind,
                             std::optional<std::uint64_t> after_ordinal, std::size_t limit) const override {
        return session_->source_function_map_page(function_identity, map_kind, after_ordinal, limit);
    }

    /// Reads only the indexed source-map candidates for one cursor in the current generation.
    [[nodiscard]] core::Result<std::optional<core::SourceMaterializationSourceMapSnapshot>>
    source_file_source_map_candidates(const core::SourceFileIdentity& identity, std::uint32_t line,
                                      std::uint32_t column) const override {
        return session_->source_file_source_map_candidates(identity, line, column);
    }

    [[nodiscard]] core::Result<std::optional<core::SourceMaterializationSourceMapSnapshot>>
    source_file_source_map_entries_for_lines(const core::SourceFileIdentity& identity,
                                             std::span<const std::uint32_t> lines,
                                             std::size_t limit) const override {
        return session_->source_file_source_map_entries_for_lines(identity, lines, limit);
    }

    /// Resolves a changed type and its generated declaration owner through the runtime's indexed query provider.
    [[nodiscard]] core::Result<core::SourceMaterializationTypeRefreshContext>
    source_data_type_refresh_context(std::string_view type_id) const override {
        const auto live_query = session_->query();
        const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
        if (!query)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Unable to pin the type refresh query snapshot"));
        auto context = recode::runtime::source_materialization::ProjectSourceMaterializationQueryProvider{query}
                           .data_type_refresh_context(type_id);
        if (!context)
            return std::unexpected(context.error());
        const auto coverage = session_->runtime_dependency_coverage_summary();
        if (coverage) {
            if (coverage->complete)
                context->dependency_coverage = core::SourceDependencyCoverage::complete;
            else if (coverage->incomplete_functions != 0U)
                context->dependency_coverage = core::SourceDependencyCoverage::partial;
        }
        return context;
    }

    /// Resolves one namespace subtree and dependency coverage through one revision-pinned indexed query.
    [[nodiscard]] core::Result<core::SourceMaterializationNamespaceRefreshContext>
    source_namespace_refresh_context(const core::NamespaceId& namespace_id, std::string_view current_path,
                                     std::size_t maximum_namespaces) const override {
        constexpr std::size_t hard_namespace_limit{4096U};
        telemetry::Span span{"source.runtime.namespace_refresh_context", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        span.attribute("recode.source.namespace.id_bytes",
                       static_cast<std::int64_t>(namespace_id.value().size()));
        span.attribute("recode.source.namespace.refresh_limit", static_cast<std::int64_t>(maximum_namespaces));
        const auto fail = [&span](const core::Error& error, std::string_view stage)
            -> core::Result<core::SourceMaterializationNamespaceRefreshContext> {
            span.fail(error, stage);
            return std::unexpected(error);
        };
        if (namespace_id.empty() || namespace_id.value().size() > 256U || current_path.empty() ||
            current_path.size() > 4096U || maximum_namespaces == 0U ||
            maximum_namespaces > hard_namespace_limit)
            return fail(core::Error::make(core::DiagnosticCode::invalid_argument,
                                          "Namespace refresh lookup exceeds its identity or result bounds"),
                        "invalid_request");
        const auto live_query = session_->query();
        const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
        if (!query)
            return fail(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                          "Unable to pin the namespace refresh query snapshot"),
                        "query_snapshot_unavailable");
        const recode::runtime::source_materialization::ProjectSourceMaterializationQueryProvider provider{query};
        core::SourceMaterializationNamespaceRefreshContext context;
        context.project_revision = provider.current_revision().value;
        const auto resolved_path = provider.namespace_path_by_identity_checked(namespace_id);
        if (!resolved_path)
            return fail(resolved_path.error(), "namespace_identity_read_failed");
        context.namespace_exists = resolved_path->has_value() && **resolved_path == current_path;
        if (!context.namespace_exists) {
            if (resolved_path->has_value())
                context.current_path = **resolved_path;
            span.attribute("recode.source.namespace.project_revision",
                           static_cast<std::int64_t>(context.project_revision));
            span.result("namespace_identity_or_path_changed");
            return context;
        }
        context.current_path = **resolved_path;
        auto affected = provider.namespace_ids_in_current_subtree_checked(current_path, maximum_namespaces);
        if (!affected)
            return fail(affected.error(), "namespace_subtree_read_failed");
        if (affected->size() > maximum_namespaces)
            return fail(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                          "Namespace refresh subtree exceeds its result bound"),
                        "namespace_subtree_out_of_bounds");
        context.affected_namespace_ids = std::move(*affected);
        const auto coverage = session_->runtime_dependency_coverage_summary();
        if (coverage) {
            if (coverage->complete)
                context.dependency_coverage = core::SourceDependencyCoverage::complete;
            else if (coverage->incomplete_functions != 0U)
                context.dependency_coverage = core::SourceDependencyCoverage::partial;
        }
        span.attribute("recode.source.namespace.project_revision", static_cast<std::int64_t>(context.project_revision));
        span.attribute("recode.source.namespace.subtree_count",
                       static_cast<std::int64_t>(context.affected_namespace_ids.size()));
        span.attribute("recode.source.namespace.dependency_coverage",
                       static_cast<std::int64_t>(context.dependency_coverage));
        span.result("namespace_context_loaded");
        return context;
    }

    /// Reads linker identities committed with one published generated-source generation.
    [[nodiscard]] core::Result<std::vector<core::SourceMaterializationFunctionLinkage>>
    source_file_function_linkages(const core::SourceFileIdentity& identity) const override {
        return session_->source_file_function_linkages(identity);
    }

    /// Resolves current generated linker identities for one bounded function batch.
    [[nodiscard]] core::Result<std::vector<core::SourceMaterializationFunctionLinkage>>
    source_function_linkages(std::span<const std::string> function_ids) const override {
        return session_->source_function_linkages(function_ids);
    }

    /// Resolves exact global linker identities committed with current source generations.
    [[nodiscard]] core::Result<std::vector<core::SourceMaterializationGlobalLinkage>>
    source_global_linkages(std::span<const std::string> global_ids) const override {
        return session_->source_global_linkages(global_ids);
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

    /// Starts full source regeneration from persisted analysis artifacts without scheduling decompilation.
    [[nodiscard]] core::Result<task_queue::EnqueueResult> regenerate_all_sources(bool masm_only = false) {
        return session_->start_full_source_regeneration(masm_only);
    }

    /// Queues project-wide function `.asm` companion generation from persisted native artifacts only.
    [[nodiscard]] core::Result<task_queue::EnqueueResult> regenerate_all_function_assembly() {
        return session_->start_full_source_regeneration(false, true);
    }

    /// Queues a bounded MASM-only refresh for selected generated `.asm`/`.inc` paths.
    [[nodiscard]] core::Result<task_queue::EnqueueResult>
    regenerate_masm_paths(std::span<const std::string> relative_paths) {
        return session_->start_targeted_masm_regeneration(relative_paths);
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
    /// @param regenerate_masm_companions Whether this refresh should also settle MASM companions for its source files.
    /// @return Success once the bounded task pages are durable, or a project/index/queue diagnostic.
    [[nodiscard]] core::Result<void>
    enqueue_decompilation_refresh(const std::vector<decompilation_index::DependencyKey>& refresh_keys,
                                  const std::vector<std::string>& direct_refresh_functions,
                                  bool force_native_decompilation, std::int32_t priority = 0,
                                  const std::function<void(std::span<const std::string>)>& on_functions_queued = {},
                                  bool restart_existing_tasks = false, std::uint64_t source_overlay_revision = 0U,
                                  const std::vector<core::SourceFileIdentity>& include_file_seeds = {},
                                  const std::vector<core::SourceFileIdentity>& source_file_regeneration_seeds = {},
                                  bool regenerate_masm_companions = true, bool parallel_masm_companions = true,
                                  bool retry_completed_missing_function_artifacts = false) const {
        return session_->enqueue_mutation_refresh(
            refresh_keys, direct_refresh_functions, force_native_decompilation, priority, on_functions_queued,
            restart_existing_tasks, source_overlay_revision, include_file_seeds, source_file_regeneration_seeds,
            regenerate_masm_companions, parallel_masm_companions, retry_completed_missing_function_artifacts);
    }

    /// Translates a materialization service refresh plan into bounded durable runtime queue work.
    /// @param plan Domain dependency, direct-function, and physical-file seeds selected by the materialization service.
    /// @param force_native_decompilation Whether selected functions must regenerate their native artifacts.
    /// @param priority Queue scheduling priority; smaller values run before background tasks.
    /// @param on_functions_queued Optional callback invoked after each bounded function page is durably admitted.
    /// @param restart_existing_tasks Whether matching queued work should be restarted at the new source overlay.
    /// @param source_overlay_revision Process-local source generation used to fence stale generated-source work.
    /// @param include_file_seeds Direct files whose dependents must be regenerated.
    /// @param retry_completed_missing_function_artifacts Whether a missing generated artifact may restart a completed
    ///        function task without superseding an active task.
    /// @return Success once the plan's bounded work is durably admitted, or a validation/index/queue diagnostic.
    [[nodiscard]] core::Result<void> enqueue_source_materialization_refresh_plan(
        const core::SourceMaterializationRefreshPlan& plan, bool force_native_decompilation = false,
        std::int32_t priority = 0,
        const std::function<void(std::span<const std::string>)>& on_functions_queued = {},
        bool restart_existing_tasks = false, std::uint64_t source_overlay_revision = 0U,
        const std::vector<core::SourceFileIdentity>& include_file_seeds = {},
        bool retry_completed_missing_function_artifacts = false) const {
        telemetry::Span span{"source.runtime.refresh_plan.enqueue", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        constexpr std::size_t maximum_refresh_plan_seeds{500U};
        if (plan.dependency_seeds.size() > maximum_refresh_plan_seeds ||
            plan.function_seeds.size() > maximum_refresh_plan_seeds ||
            plan.physical_file_seeds.size() > maximum_refresh_plan_seeds ||
            include_file_seeds.size() > maximum_refresh_plan_seeds) {
            const auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "Source refresh plan exceeds the 500-seed admission bound");
            span.fail(error, "refresh_plan_budget_exceeded");
            return std::unexpected(error);
        }
        std::vector<decompilation_index::DependencyKey> refresh_keys;
        refresh_keys.reserve(plan.dependency_seeds.size());
        for (const auto& seed : plan.dependency_seeds) {
            if (seed.entity_id.empty() || seed.entity_id.size() > 4096U || seed.facet.size() > 256U) {
                const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Source refresh plan contains an invalid dependency identity");
                span.fail(error, "invalid_dependency_seed");
                return std::unexpected(error);
            }
            const auto kind = source_materialization_detail::dependency_kind(seed.entity_kind);
            if (!kind) {
                span.fail(kind.error(), "unsupported_dependency_kind");
                return std::unexpected(kind.error());
            }
            refresh_keys.push_back({*kind, seed.entity_id, seed.facet});
        }
        for (const auto& function_id : plan.function_seeds)
            if (function_id.empty() || function_id.size() > 512U) {
                const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Source refresh plan contains an invalid function identity");
                span.fail(error, "invalid_function_seed");
                return std::unexpected(error);
            }
        for (const auto& identity : plan.physical_file_seeds)
            if (identity.id.empty() || identity.id.size() > 4096U) {
                const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Source refresh plan contains an invalid physical-file identity");
                span.fail(error, "invalid_file_seed");
                return std::unexpected(error);
            }
        for (const auto& identity : include_file_seeds)
            if (identity.id.empty() || identity.id.size() > 4096U) {
                const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Source refresh plan contains an invalid include-file identity");
                span.fail(error, "invalid_include_file_seed");
                return std::unexpected(error);
            }
        span.attribute("recode.source.runtime.refresh_plan.dependency_seed_count",
                       static_cast<std::int64_t>(refresh_keys.size()));
        span.attribute("recode.source.runtime.refresh_plan.function_seed_count",
                       static_cast<std::int64_t>(plan.function_seeds.size()));
        span.attribute("recode.source.runtime.refresh_plan.physical_file_seed_count",
                       static_cast<std::int64_t>(plan.physical_file_seeds.size()));
        span.attribute("recode.source.runtime.refresh_plan.coverage",
                       static_cast<std::int64_t>(plan.coverage));
        if (refresh_keys.empty() && plan.function_seeds.empty() && plan.physical_file_seeds.empty() &&
            include_file_seeds.empty()) {
            span.result("empty_plan_no_work");
            return {};
        }
        const auto admitted = enqueue_decompilation_refresh(
            refresh_keys, plan.function_seeds, force_native_decompilation, priority, on_functions_queued,
            restart_existing_tasks, source_overlay_revision, include_file_seeds, plan.physical_file_seeds,
            true, true, retry_completed_missing_function_artifacts);
        if (!admitted) {
            span.fail(admitted.error(), "durable_queue_admission_failed");
            return admitted;
        }
        span.result("durable_refresh_plan_admitted");
        return {};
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
                      std::optional<std::string_view> task_kind = std::nullopt,
                      std::string_view queue_name = "decompilation") const {
        return session_->runtime_task_page(after_task_id, limit, status, function_identity, search_text, task_kind,
                                           queue_name);
    }

    /// Reads a revision-matching durable decompilation artifact for one function identity.
    /// @param function_identity Stable function ID to resolve from the current project revision.
    /// @param prototype_revision Pinned revision, only for ABI-only reuse during a same-input forced refresh.
    /// @return Complete matching artifact, empty for a cold or removed function, or a storage diagnostic.
    [[nodiscard]] core::Result<std::optional<decompilation_index::FunctionArtifactEnvelope>>
    durable_artifact(std::string_view function_identity,
                     std::optional<core::Revision> prototype_revision = std::nullopt) const {
        return session_->durable_artifact(function_identity, prototype_revision);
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
    decode_instruction(const core::contracts::DecodeRequest& request) const override {
        return session_->decode_instruction(request);
    }

    /// Reads a bounded byte range from the immutable primary PE image through its lock-free read handle.
    /// @param address Starting preferred-image address requested by the Listing renderer.
    /// @param size Number of bytes to copy, bounded by the caller's page size.
    /// @return Exact primary-image bytes or a lifecycle/range diagnostic.
    [[nodiscard]] core::Result<core::Bytes> read_project_memory(core::Address address, std::size_t size) const override {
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

    /// Returns user-defined p-code operations declared by the active project's compiled SLEIGH language.
    [[nodiscard]] std::vector<std::string> user_operation_names() const {
        return session_->user_operation_names();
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
        const core::SourceMaterializationNamespaceRenameRefreshPlan& plan,
        std::optional<core::Revision> expected = std::nullopt) {
        return session_->rename_namespace(plan, expected);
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

    /// Appends unowned generated-source members using the current layout under the project session commit lock.
    [[nodiscard]] core::Result<core::Revision>
    append_generated_source_file_members(std::string relative_path, core::GeneratedSourceFileKind kind,
                                         std::vector<core::GeneratedSourceFileMember> members) {
        return session_->append_generated_source_file_members(std::move(relative_path), kind, std::move(members));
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
