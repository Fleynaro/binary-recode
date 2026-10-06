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

    /// Returns a current lifecycle snapshot.
    [[nodiscard]] project::ProjectState state() const {
        return session_->state();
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
    [[nodiscard]] core::contracts::Task<core::Result<core::Decompilation>>
    decompile(core::FunctionKey function,
              core::contracts::WorkPriority priority = core::contracts::WorkPriority::interactive,
              bool wait_for_capacity = false) {
        return session_->decompile(std::move(function), priority, wait_for_capacity);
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
