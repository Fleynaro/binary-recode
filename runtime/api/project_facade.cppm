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

export namespace recode::runtime::api {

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

    /// Runs the project analysis lifecycle and returns committed revision evidence.
    [[nodiscard]] core::Result<project::AnalysisSummary> analyze() {
        return session_->analyze();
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

    /// Returns the read-only current query view.
    [[nodiscard]] std::shared_ptr<const core::contracts::IProjectQuery> query() const {
        return session_->query();
    }

    /// Returns body alternatives and their durable selection without exposing the artifact-scoped subject key.
    /// @param entry Space-aware function entry whose candidate bodies are requested.
    /// @return Complete candidate listing pinned to one project revision.
    [[nodiscard]] core::contracts::FunctionBodyCandidateListing
    function_body_candidates_at(const core::Address& entry) const {
        return session_->function_body_candidates_at(entry);
    }

    /// Publishes one ordered hypothesis batch through the durable project commit lane.
    /// @param events Typed hypothesis records, recipes, activations, and withdrawals in dependency order.
    /// @param expected Expected current project revision for optimistic concurrency.
    /// @return Revision committed for the complete batch, or an error without publishing a prefix.
    [[nodiscard]] core::Result<core::Revision>
    publish_hypothesis_events(std::span<const core::events::HypothesisEvent> events,
                              std::optional<core::Revision> expected = std::nullopt) {
        return session_->publish_hypothesis_events(events, expected);
    }

    /// Publishes compatibility facts and typed hypothesis output in one prevalidated analysis commit.
    /// @param ordinary_drafts Ordinary analysis events that must commit with the typed producer result.
    /// @param events Typed records, derivations, assertions, withdrawals, and completed producer sets.
    /// @param expected Expected revision used to validate the completed output against its pinned read view.
    /// @param correlation Operation identity shared by ordinary and typed event envelopes.
    /// @return Revision committed for the whole analysis result, or an error without appending any prefix.
    [[nodiscard]] core::Result<core::Revision>
    publish_analysis_batch(std::span<const core::events::EventDraft> ordinary_drafts,
                           std::span<const core::events::HypothesisEvent> events,
                           std::optional<core::Revision> expected, const core::CorrelationId& correlation) {
        return session_->publish_analysis_batch(ordinary_drafts, events, expected, correlation);
    }

    /// Transfers every supported unconditional field from one exact pointee subject to a stable nominated subject.
    /// @param source Exact source interpretation whose fields will be copied through equality evidence.
    /// @param nominated_subject Stable destination chosen by the caller, independent of component representatives.
    /// @param same_type_id Active exact unguarded relation connecting the source and destination pointee subjects.
    /// @param expected Expected project revision used to pin enumeration and publication.
    /// @return Revision containing the independent lift recipes, or the existing revision for an idempotent replay.
    /// @errors Returns a typed error when the binding is unsupported/incompatible or the pinned write cannot commit.
    [[nodiscard]] core::Result<core::Revision> derive_and_publish_struct_field_lifts(
        const core::TypeOccurrenceRef& source, const core::SubjectRef& nominated_subject,
        const core::HypothesisId& same_type_id, std::optional<core::Revision> expected = std::nullopt) {
        return session_->derive_and_publish_struct_field_lifts(source, nominated_subject, same_type_id, expected);
    }

    /// Collects a complete pinned field query into one supported partial aggregate candidate.
    /// @param root Stable nominated type subject used to begin the SameType-aware field query.
    /// @param scope Exact resource/history scope of the proposed aggregate and its members.
    /// @param expected Expected project revision for optimistic concurrency.
    /// @param selected_field_ids Optional exact alternative chosen from the revision-pinned field query; an empty
    /// span retains the default all-supported-fields behavior.
    /// @param explicit_union_member_groups Exact selected overlaps explicitly proposed as union alternatives.
    /// @return Aggregate identity, member count, stable proof alternatives, query fingerprint, and publication
    /// revision.
    /// @errors Rejects selected IDs that are stale, unsafe, duplicated, unsupported, or overlapping outside one
    /// explicit same-offset union group.
    [[nodiscard]] core::Result<project::StructAggregatePublication> derive_and_publish_partial_struct_aggregate(
        const core::SubjectRef& root, const core::ScopeRef& scope,
        std::optional<core::Revision> expected = std::nullopt,
        std::span<const core::HypothesisId> selected_field_ids = {},
        std::span<const core::TypeAggregateUnionMemberGroup> explicit_union_member_groups = {}) {
        return session_->derive_and_publish_partial_struct_aggregate(root, scope, expected, selected_field_ids,
                                                                     explicit_union_member_groups);
    }

    /// Publishes a complete-structure candidate tied to the exact bounded enumeration visible at one revision.
    /// @param root Stable nominated type subject used to enumerate and identify the layout.
    /// @param scope Exact resource/history scope of the candidate and every member field.
    /// @param expected Expected project revision used to pin enumeration and publication.
    /// @param explicit_union_member_groups Caller-declared overlaps; every member must occur in the complete query.
    /// @return Complete candidate identity, field count, proof alternatives, enumeration token, and committed revision.
    [[nodiscard]] core::Result<project::StructAggregatePublication> derive_and_publish_complete_struct_aggregate(
        const core::SubjectRef& root, const core::ScopeRef& scope,
        std::optional<core::Revision> expected = std::nullopt,
        std::span<const core::TypeAggregateUnionMemberGroup> explicit_union_member_groups = {}) {
        return session_->derive_and_publish_complete_struct_aggregate(root, scope, expected,
                                                                      explicit_union_member_groups);
    }

    /// Recomputes the membership-only fingerprint for a complete candidate against one pinned project revision.
    /// @param aggregate_id Immutable aggregate identity to inspect.
    /// @return Partial, current, stale, or unavailable status without changing project history.
    [[nodiscard]] core::Result<project::StructAggregateCurrentness>
    struct_aggregate_currentness(const core::HypothesisId& aggregate_id) const {
        return session_->struct_aggregate_currentness(aggregate_id);
    }

    /// Converts one supported aggregate into a durable canonical type/header snapshot after explicit user layout input.
    /// @param aggregate_id Exact immutable aggregate candidate selected by the caller.
    /// @param type_name Simple C++ identifier for the generated structure.
    /// @param size User-asserted complete object extent in bytes.
    /// @param alignment User-asserted power-of-two object alignment.
    /// @param preserve_unbound_fields_as_bytes Explicitly retain fields without selected canonical types as raw arrays.
    /// @param field_type_choices Exact field-to-project-type mappings selected by the user.
    /// @param expected Expected project revision for support/currentness validation and atomic descriptor commit.
    /// @return Materialized type ID, generated header, preserved-byte count, union count, and revision.
    [[nodiscard]] core::Result<project::StructAggregateMaterializationPublication> materialize_struct_aggregate(
        const core::HypothesisId& aggregate_id, std::string_view type_name, std::uint32_t size,
        std::uint32_t alignment, bool preserve_unbound_fields_as_bytes,
        std::span<const project::StructAggregateFieldTypeChoice> field_type_choices, core::Revision expected) {
        return session_->materialize_struct_aggregate(aggregate_id, type_name, size, alignment,
                                                      preserve_unbound_fields_as_bytes, field_type_choices, expected);
    }

    /// Records a user's stable type name, exact SameType declaration, and every eligible field lift atomically.
    /// @param source_field_id Currently supported field selected by the user as the source interpretation.
    /// @param type_name Explicit display name that determines the durable user type subject.
    /// @param operation_id Stable command identity used to make RPC retries idempotent.
    /// @param expected Expected hypothesis-list revision for optimistic concurrency.
    /// @return Bounded nomination summary with the committed revision and number of lifted fields.
    [[nodiscard]] core::Result<project::StructFieldNominationPublication>
    nominate_struct_fields(const core::HypothesisId& source_field_id, std::string_view type_name,
                           const core::OperationId& operation_id, std::optional<core::Revision> expected) {
        return session_->nominate_struct_fields(source_field_id, type_name, operation_id, expected);
    }

    /// Publishes one candidate's matching native High CFG and DFG with exact owners and support recipes.
    /// @param candidate_id Supported FunctionBodyHypothesis.v1 owning all graph-local identifiers.
    /// @param decompilation Complete candidate decompilation carrying native topology and SSA provenance.
    /// @param expected Expected project revision for optimistic concurrency.
    /// @return Graph hypothesis IDs, shared export fingerprint, and committed revision.
    [[nodiscard]] core::Result<project::FunctionGraphPublication>
    publish_candidate_graph_hypotheses(const core::HypothesisId& candidate_id, const core::Decompilation& decompilation,
                                       std::optional<core::Revision> expected = std::nullopt) {
        return session_->publish_candidate_graph_hypotheses(candidate_id, decompilation, expected);
    }

    /// Decodes one bounded instruction through the project-scoped Sleigh service.
    /// @param request Typed request containing the caller's inputs for this operation.
    [[nodiscard]] core::Result<core::DecodedInstruction>
    decode_instruction(const core::contracts::DecodeRequest& request) const {
        return session_->decode_instruction(request);
    }

    /// Returns the processor register name for one storage range using the project's Sleigh decoder.
    /// @param space_name Address-space name to register or resolve.
    /// @param offset Register storage offset within the named address space.
    /// @param size Register storage width in bytes.
    [[nodiscard]] std::string register_name(std::string_view space_name, std::uint64_t offset,
                                            std::uint32_t size) const {
        return session_->register_name(space_name, offset, size);
    }

    /// Commits one complete data-type descriptor and returns its revision.
    /// @param type Data type descriptor to validate, persist, or render.
    /// @param expected Expected current project revision for optimistic concurrency.
    [[nodiscard]] core::Result<core::Revision> upsert_data_type(core::DataTypeDescriptor type,
                                                                std::optional<core::Revision> expected = std::nullopt) {
        return session_->upsert_data_type(std::move(type), expected);
    }

    /// Commits a data type and optional generated-file binding as one atomic batch.
    /// @param type Data type descriptor to validate, persist, or render.
    /// @param file Generated data-type file binding to create, update, or remove.
    /// @param expected Expected current project revision for optimistic concurrency.
    [[nodiscard]] core::Result<core::Revision>
    upsert_data_type_with_file(core::DataTypeDescriptor type, std::optional<core::DataTypeFileBinding> file,
                               std::optional<core::Revision> expected = std::nullopt) {
        return session_->upsert_data_type_with_file(std::move(type), std::move(file), expected);
    }

    /// Commits one ordered generated type-file binding and returns its revision.
    /// @param file Generated data-type file binding to create, update, or remove.
    /// @param expected Expected current project revision for optimistic concurrency.
    [[nodiscard]] core::Result<core::Revision>
    upsert_data_type_file(core::DataTypeFileBinding file, std::optional<core::Revision> expected = std::nullopt) {
        return session_->upsert_data_type_file(std::move(file), expected);
    }

    /// Removes one data type after caller-side dependency validation.
    /// @param type_id Stable type identity to resolve.
    /// @param expected Expected current project revision for optimistic concurrency.
    [[nodiscard]] core::Result<core::Revision> remove_data_type(std::string type_id,
                                                                std::optional<core::Revision> expected = std::nullopt) {
        return session_->remove_data_type(std::move(type_id), expected);
    }

    /// Removes one generated type-file binding after caller-side emptiness validation.
    /// @param file_id Stable identity of the generated file to update or remove.
    /// @param expected Expected current project revision for optimistic concurrency.
    [[nodiscard]] core::Result<core::Revision>
    remove_data_type_file(std::string file_id, std::optional<core::Revision> expected = std::nullopt) {
        return session_->remove_data_type_file(std::move(file_id), expected);
    }

    /// Queues native decompilation for one current function snapshot at a selected background/interactive priority.
    /// @param function Function identity or snapshot to process.
    /// @param priority Scheduling class; background source materialization must not starve interactive requests.
    /// @param wait_for_capacity Whether submission waits for worker queue capacity before returning.
    /// @param local_variable_overrides Function-scoped local type selections applied only to this native request.
    /// @param signature_override Optional ABI snapshot to keep local type edits from changing an inferred function
    /// prototype.
    /// @return A queued decompilation task, or a failed task when the current function is unavailable.
    [[nodiscard]] core::contracts::Task<core::Result<core::Decompilation>>
    decompile(core::FunctionKey function,
              core::contracts::WorkPriority priority = core::contracts::WorkPriority::interactive,
              bool wait_for_capacity = false,
              std::vector<core::VariableDescription> local_variable_overrides = {},
              std::optional<core::FunctionSignature> signature_override = std::nullopt) {
        return session_->decompile(std::move(function), priority, wait_for_capacity,
                                   std::move(local_variable_overrides), std::move(signature_override));
    }

    /// Queues decompilation of one supported body hypothesis and keeps its stable ID on the result.
    /// @param candidate_id Durable identity of the body interpretation to decompile.
    /// @return Task tagged with the requested candidate, or an error if it is stale, unsupported, or foreign.
    [[nodiscard]] core::contracts::Task<core::Result<core::Decompilation>>
    decompile_candidate(core::HypothesisId candidate_id) {
        return session_->decompile_candidate(std::move(candidate_id));
    }

    /// Decompiles functions in bounded waves and consumes each result span before releasing its storage.
    ///
    /// `functions` retain input ordering; the consumer receives a non-retainable span and its first input index.
    /// It returns an error if a function fails or the consumer rejects a completed wave.
    /// @param functions Function identities or snapshots to decompile as one batch.
    /// @param consume_wave Callback that consumes one coalesced trigger wave.
    [[nodiscard]] core::Result<void> decompile_batch(std::span<const core::FunctionKey> functions,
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
