// Module Purpose: Adapts canonical project state and generated-source collaborators to source, mapping, and type RPCs.
// It owns the RPC-facing generation orchestration and editor DTO assembly while borrowing backend state, locks, the
// background worker, and lifecycle callbacks from the long-lived composition root.
export module recode.runtime.rpc.service.backend_source_rpc;

import recode.core;
import recode.observability.telemetry;
import recode.runtime.api.project;
import recode.runtime.decompilation_index.index;
import recode.runtime.decompilation_index.snapshot;
import recode.runtime.workers.task;
import recode.runtime.rpc.json;
import recode.runtime.rpc.protocol.error;
import recode.runtime.rpc.service.backend_state;
import recode.runtime.rpc.service.functions;
import recode.runtime.rpc.service.types;
import recode.runtime.rpc.service.source.artifact_change_set;
import recode.runtime.rpc.service.source.function_artifact_builder;
import recode.runtime.rpc.service.source.generated_function_artifact;
import recode.runtime.rpc.service.source.generated_global_symbol;
import recode.runtime.rpc.service.source.generated_source_repository;
import recode.runtime.rpc.service.source.mapping;
import recode.runtime.rpc.service.source.mutations;
import recode.runtime.rpc.service.source.resolution;
import recode.runtime.rpc.service.source.text_builder;
import recode.runtime.rpc.service.source.type_rendering;
import recode.runtime.rpc.service.source.tree;
import std;

export namespace recode::runtime::rpc::service {
namespace api = recode::runtime::api;
namespace core = recode::core;
namespace telemetry = recode::observability::telemetry;
namespace decompilation_index = recode::runtime::decompilation_index;
using recode::runtime::rpc::JsonValue;
using recode::runtime::rpc::object;
using recode::runtime::rpc::RpcError;
using recode::runtime::rpc::service::BackendListingState;
using recode::runtime::rpc::service::BackendProjectState;
using recode::runtime::rpc::service::BackendQueryState;
using recode::runtime::rpc::service::BackendSourceState;
using recode::runtime::rpc::service::TypeRpcContext;
using recode::runtime::rpc::service::TypeRpcService;
using recode::runtime::rpc::service::source::ArtifactChangeSet;
using recode::runtime::rpc::service::source::GeneratedFunctionArtifact;
using recode::runtime::rpc::service::source::GeneratedGlobalSymbol;
using recode::runtime::rpc::service::source::GeneratedSourceRepository;
using recode::runtime::rpc::service::source::SourceResolutionContext;
using recode::runtime::rpc::service::source::SourceResolutionService;
using recode::runtime::rpc::service::source::TypeRendering;

[[nodiscard]] bool global_name_override_matches(std::string_view current_name,
                                                 const std::pair<std::string, std::string>& override) noexcept {
    return !current_name.empty() && (current_name == override.first || current_name == override.second);
}

/// Identifies an unavailable durable decompilation artifact while rendering a generated source file.
/// The coordinator only schedules file publication after its decompilation phase has settled, so retrying this
/// specific condition cannot make the file publishable within the same input generation.
class MissingGeneratedFunctionArtifact final : public std::runtime_error {
public:
    /// Creates a source-publication diagnostic tied to the missing function and output kind.
    MissingGeneratedFunctionArtifact(std::string function_id, std::string output_kind)
        : std::runtime_error("Generated " + output_kind + " has no durable decompilation artifact for function " +
                             function_id),
          function_id_(std::move(function_id)), output_kind_(std::move(output_kind)) {}

    /// Returns the function whose durable artifact is missing.
    [[nodiscard]] const std::string& function_id() const noexcept {
        return function_id_;
    }

    /// Returns the generated output kind that required the missing artifact.
    [[nodiscard]] const std::string& output_kind() const noexcept {
        return output_kind_;
    }

private:
    std::string function_id_;
    std::string output_kind_;
};

/// Provides the source service with borrowed backend state and lifecycle callbacks.
/// These references remain valid while the owning BackendService is alive and its request/state locks are held.
struct BackendSourceRpcContext final {
    /// Current facade, descriptor, and analysis gate used by generated-source RPCs.
    BackendProjectState& project_state;
    /// Canonical function, instruction, and address indexes used to assemble source views.
    BackendQueryState& query_state;
    /// Listing marker sequence included in type-mutation invalidation responses.
    BackendListingState& listing_state;
    /// Source overlays, generation status, and generated-artifact repository owned by BackendService.
    BackendSourceState& source_state;
    /// Source-materialization implementation supplied by the BackendService composition root.
    std::shared_ptr<const core::contracts::ISourceMaterializationService> materialization_service;
    /// Backend-owned worker slot whose lifetime outlives this persistent service collaborator.
    std::jthread& generation_worker;
    /// State mutex shared with the worker and request router while generated artifacts are published.
    std::mutex& state_mutex;
    /// Indicates that a lock-held RPC is waiting for decompiler work whose source publisher needs the state lock.
    std::atomic_uint32_t& queued_task_waiters;
    /// Excludes source-tree mutations while allowing independent queued function files to publish concurrently.
    std::shared_mutex& source_publication_mutex;
    /// Callback that replaces one canonical function snapshot under the backend lifecycle lock.
    std::function<void(std::string_view)> refresh_function_snapshot;
    /// Callback that reads a durable revision timestamp from the active project facade.
    std::function<std::uint64_t(std::string_view)> entity_last_modified;
    /// Callback that invalidates generated artifacts for one edited function under the backend lock.
    std::function<void(std::string_view)> invalidate_function_source_artifacts;
    /// Callback that invalidates every function artifact affected by one canonical type edit.
    std::function<void(std::string_view)> invalidate_function_source_artifacts_for_type;
    /// Formatter preserving the backend's canonical wire spelling for a program address.
    std::function<std::string(const core::Address&)> address_string;
    /// Parser preserving the backend's RAM-space address and validation contract.
    std::function<core::Address(std::string_view)> parse_address;
};

/// Indexes global variable intervals in one address space for fast source and global-symbol resolution.
struct SourceGlobalSymbolIntervalIndex final {
    /// Indices into the immutable typed-global vector, ordered by address within one address space.
    std::vector<std::size_t> symbol_indices;
    /// Inclusive maximum covered address at every prefix, allowing backwards lookup to stop when no earlier interval
    /// fits.
    std::vector<std::uint64_t> prefix_last_addresses;
};

/// Hashes owned project IDs and borrowed string views identically so hot metadata lookups do not allocate key copies.
struct SourceMetadataStringHash final {
    /// Enables heterogeneous lookup in the type index for string views borrowed from project descriptors.
    using is_transparent = void;

    /// Computes the same hash for a borrowed spelling and its equivalent owned string key.
    /// @param value Project identifier or source spelling whose bytes are used as the hash input.
    /// @return Stable process-local hash used only by the in-memory revision snapshot.
    [[nodiscard]] std::size_t operator()(std::string_view value) const noexcept {
        return std::hash<std::string_view>{}(value);
    }
};

/// Holds source-generation metadata copied from one pinned project revision without retaining its SQLite reader.
/// The source RPC service keeps at most one snapshot within an estimated byte budget so publishers do not replay the
/// same type and symbol pages for every function in a project-wide generation pass.
struct SourceProjectMetadata final {
    /// Project identity used to prevent a same-path project replacement from reusing stale descriptors.
    std::string project_id;
    /// Project root used to distinguish metadata loaded from separate open workspaces.
    std::string project_root;
    /// Durable model revision represented by the copied descriptors and symbols.
    std::uint64_t revision{};
    /// Symbol-family watermark whose rows contribute names and address-backed global sources.
    std::uint64_t symbol_family_revision{};
    /// Type-family watermark whose rows contribute recursive source type rendering.
    std::uint64_t type_family_revision{};
    /// Project-session epoch preventing same-ID reopen from reusing a prior session's snapshot.
    std::uint64_t project_metadata_epoch{};
    /// Canonical descriptors used by source generation, retaining nested field layouts for field-token mappings.
    std::vector<core::DataTypeDescriptor> data_types;
    /// Address-backed typed data symbols; function, import, and untyped symbol rows are discarded during paging.
    std::vector<core::Symbol> global_data_symbols;
    /// Selected string-data roots used only to suppress string-as-variable declarations in generated headers.
    std::set<std::pair<std::string, std::uint64_t>> string_global_addresses;
    /// Generated header ownership for data types, cached to avoid a whole-project scan per function publication.
    std::vector<core::DataTypeFileBinding> data_type_files;
    /// Stable type identity to descriptor index, allowing nested field resolution without repeated linear scans.
    std::unordered_map<std::string, std::size_t, SourceMetadataStringHash, std::equal_to<>> type_indices;
    /// Sparse aliases for project-global type names reserved by the Windows/MSVC toolchain.
    std::unordered_map<std::string, std::string> host_safe_source_type_names_by_id;
    /// Per-space interval indices for resolving global p-code addresses without scanning every typed symbol.
    std::map<std::string, SourceGlobalSymbolIntervalIndex, std::less<>> global_symbol_intervals;
    /// Normalized source spelling to canonical type ID for recovering prototypes from native generated C text.
    std::map<std::string, core::DataTypeId> type_ids_by_source_spelling;
    /// Indicates which optional project-wide indices have been constructed for this snapshot.
    bool global_symbol_intervals_indexed{};
    /// Distinguishes a symbol-free function snapshot from one whose project symbol catalog was loaded.
    bool global_data_symbols_loaded{};
    /// Prevents retrying the bounded string-root lookup for a provider that reports it as unsupported.
    bool string_global_address_lookup_attempted{};
    /// Distinguishes a selected dependency closure from the complete catalog needed by type-tree generation.
    bool all_data_types_loaded{};
    bool source_type_spellings_indexed{};
    /// Approximate retained heap bytes used to enforce the process-local metadata cache budget.
    std::size_t estimated_bytes{};
};

/// Coordinates RPC-facing generated-source, source-map, mutation, and type operations over backend-owned state.
/// The persistent instance is required because its worker callbacks and asynchronous generation batch capture `this`.
class BackendSourceRpcService final {
public:
    /// Binds stable backend-owned state and callbacks for the lifetime of the composing BackendService.
    /// @param context Borrowed state references and lifecycle callbacks owned by BackendService.
    explicit BackendSourceRpcService(BackendSourceRpcContext context) : context_(std::move(context)) {
        if (!context_.materialization_service)
            throw std::invalid_argument("Backend source RPC requires the source-materialization contract");
    }

    /// Builds and writes one function's generated files before the durable task can become completed.
    /// @param function Immutable canonical snapshot associated with the queued input fingerprint.
    /// @param artifact Durable native artifact that the task published or reused from SQLite.
    /// @return Success only after both generated files are ready, or a retryable diagnostic for the queue handler.
    [[nodiscard]] core::Result<void>
    publish_queued_function_source(const core::FunctionSnapshot& function,
                                   const decompilation_index::FunctionArtifactEnvelope& artifact,
                                   const core::Decompilation* native_decompilation = nullptr) {
        telemetry::Span span{"source.function.task_publish", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        span.attribute("recode.task.id", static_cast<std::int64_t>(artifact.task_id));
        span.attribute("recode.function.id", function.key.entity.value());
        span.attribute("recode.artifact.input_revision", static_cast<std::int64_t>(artifact.project_revision));
        constexpr auto maximum_state_lock_wait = std::chrono::seconds{30};
        constexpr auto slow_mutex_wait_warning = std::chrono::seconds{1};
        const auto initial_lock_started_at = std::chrono::steady_clock::now();
        std::unique_lock state_lock{context_.state_mutex, std::defer_lock};
        bool initial_state_wait_warned{};
        while (!state_lock.try_lock()) {
            // A lock-held RPC may begin waiting after this publisher starts. Recheck the handoff signal so the task
            // does not occupy a worker while waiting for a mutex held by the RPC awaiting this same queue lane.
            if (context_.queued_task_waiters.load(std::memory_order_acquire) != 0U)
                break;
            const auto wait = std::chrono::steady_clock::now() - initial_lock_started_at;
            if (!initial_state_wait_warned && wait >= slow_mutex_wait_warning) {
                initial_state_wait_warned = true;
                telemetry::log(
                    telemetry::Severity::warning, "source",
                    "Queued function publication is waiting for the project state lock",
                    std::array{telemetry::Field{"recode.function.id", function.key.entity.value()},
                               telemetry::Field{"recode.source.task.wait_stage", std::string{"initial_state_mutex"}},
                               telemetry::Field{"recode.source.task.wait_ms",
                                                std::chrono::duration_cast<std::chrono::milliseconds>(wait).count()}});
            }
            if (wait >= maximum_state_lock_wait) {
                const auto error = core::Error::make(
                    core::DiagnosticCode::resource_unavailable,
                    "Timed out waiting for the project state lock before generated-source publication",
                    "The durable function artifact is retained; retry source publication after the active project "
                    "request completes.");
                span.attribute("recode.source.task.initial_state_lock_wait_ms",
                               std::chrono::duration_cast<std::chrono::milliseconds>(wait).count());
                span.fail(error, "initial_state_lock_timeout");
                return std::unexpected(error);
            }
            std::this_thread::sleep_for(std::chrono::milliseconds{1});
        }
        if (!context_.project_state.facade || artifact.function_identity != function.key.entity.value()) {
            const auto error = core::Error::make(core::DiagnosticCode::conflict,
                                                 "Generated-source task no longer matches the active project function");
            span.fail(error, "stale_project_snapshot");
            return std::unexpected(error);
        }
        const auto project_id = context_.project_state.descriptor.id;
        const auto project_root = context_.project_state.descriptor.rootPath;
        auto project_query = context_.project_state.facade->query();
        if (!project_query) {
            const auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "The active project query is unavailable during source publication");
            span.fail(error, "query_unavailable");
            return std::unexpected(error);
        }
        const auto project_revision_at_start = project_query->current_revision().value;
        const auto source_overlay_revision_at_start = context_.source_state.source_revision;
        const auto automatic_layout_revision_at_start =
            context_.source_state.generated_function_layout_revision.load(std::memory_order_acquire);
        const bool has_process_local_overlays = has_process_local_source_overlays(function.key.entity.value());
        span.attribute("recode.source.task.initial_state_lock_wait_ms",
                       std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() -
                                                                             initial_lock_started_at)
                           .count());
        if (state_lock.owns_lock())
            state_lock.unlock();
        project_query = project_query->pinned_snapshot();
        if (!project_query) {
            const auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "The active project query could not be pinned for source publication");
            span.fail(error, "query_snapshot_unavailable");
            return std::unexpected(error);
        }

        bool has_saved_source{};
        bool has_builder_input{};
        std::optional<JsonValue> task_envelope;
        const auto artifact_parse_started_at = std::chrono::steady_clock::now();
        try {
            task_envelope = JsonValue::parse(artifact.artifact_json);
            if (const auto* presentation = task_envelope->find("rpcArtifact");
                presentation && presentation->is_object()) {
                const auto* source_text = presentation->find("source");
                has_saved_source = source_text != nullptr && source_text->is_string() && !source_text->string().empty();
            }
            has_builder_input = task_envelope->find("rpcBuildInput") != nullptr;
        } catch (const std::exception&) {
            // A fresh native snapshot repairs malformed legacy envelopes in this same leased source task.
        }
        const auto artifact_parse_elapsed_us = std::chrono::duration_cast<std::chrono::microseconds>(
                                                   std::chrono::steady_clock::now() - artifact_parse_started_at)
                                                   .count();
        if (!has_saved_source && !has_builder_input) {
            const auto error = core::Error::make(
                core::DiagnosticCode::unsupported, "Durable function artifact lacks generated-source builder inputs",
                "Refresh the function through the source task so the current native artifact is stored first.");
            span.fail(error, "legacy_artifact_upgrade");
            return std::unexpected(error);
        }
        try {
            telemetry::Span preparation_span{"source.function.artifact.prepare", telemetry::current_operation_id(),
                                             telemetry::SpanKind::internal, "source"};
            preparation_span.attribute("recode.source.artifact.json_parse_elapsed_us", artifact_parse_elapsed_us);
            std::string generated_source;
            std::optional<core::FunctionSignature> generated_signature = function.signature;
            const JsonValue* presentation = task_envelope->find("rpcArtifact");
            const JsonValue* presented_source =
                presentation != nullptr && presentation->is_object() ? presentation->find("source") : nullptr;
            const JsonValue* schema_version =
                presentation != nullptr && presentation->is_object() ? presentation->find("schemaVersion") : nullptr;
            const bool has_current_presentation =
                schema_version != nullptr && schema_version->is_integer() &&
                schema_version->integer() == GeneratedFunctionArtifact::presentation_schema_version;
            const bool has_current_saved_source = presented_source != nullptr && presented_source->is_string() &&
                                                  !presented_source->string().empty() && has_current_presentation;
            preparation_span.attribute("recode.source.artifact.has_saved_source", has_saved_source);
            preparation_span.attribute("recode.source.artifact.has_builder_input", has_builder_input);
            preparation_span.attribute("recode.source.artifact.has_current_presentation", has_current_presentation);
            preparation_span.attribute("recode.source.artifact.has_process_local_overlays", has_process_local_overlays);

            if (has_current_saved_source && !has_process_local_overlays) {
                // Native decompilation already persisted the current source presentation beside its builder input.
                // Reuse only its source and ABI here; restoring the complete High-Pcode/map DTO duplicates work that
                // the RPC reader will perform lazily and serializes every file publisher behind unnecessary parsing.
                generated_source = presented_source->string();
                if (!generated_signature)
                    generated_signature = signature_from_durable_artifact(artifact, *task_envelope);
                preparation_span.attribute("recode.source.artifact.preparation_path", "durable_presentation");
                preparation_span.result("source_reused");
            } else if (has_builder_input) {
                // Session-only names/types must be layered over this lease's immutable native result. Passing the live
                // query avoids enqueueing a successor task while this worker still owns the current lease.
                const auto rebuild_started_at = std::chrono::steady_clock::now();
                auto source_function = function;
                if (!source_function.signature)
                    source_function.signature = signature_from_durable_artifact(artifact, *task_envelope);
                std::optional<core::Decompilation> restored_native;
                const core::Decompilation* builder_input = native_decompilation;
                if (builder_input == nullptr) {
                    restored_native.emplace(source::GeneratedFunctionArtifactBuilder::restore_from_durable(
                        source_function, *task_envelope, source::GeneratedFunctionArtifactBuildMode::source_text));
                    builder_input = std::addressof(*restored_native);
                }
                const auto generated =
                    generated_function_artifact(source_function, builder_input, nullptr, project_query, &*task_envelope,
                                                false, false, source::GeneratedFunctionArtifactBuildMode::source_text);
                if (!generated)
                    throw std::runtime_error("Generated function artifact could not be restored for disk publication");
                generated_source = generated->source;
                generated_signature = generated->signature;
                preparation_span.attribute("recode.source.artifact.preparation_path",
                                           native_decompilation != nullptr ? "rebuilt_from_live_decompilation"
                                           : has_process_local_overlays    ? "rebuilt_for_overlays"
                                                                           : "rebuilt_stale_source");
                preparation_span.result("source_rebuilt");
                preparation_span.attribute(
                    "recode.source.artifact.source_text_rebuild_elapsed_us",
                    std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() -
                                                                          rebuild_started_at)
                        .count());
            } else {
                if (presentation == nullptr || !presentation->is_object() || presented_source == nullptr ||
                    !presented_source->is_string())
                    throw std::runtime_error("Legacy task artifact has no generated-source presentation");
                generated_source = presented_source->string();
                if (!generated_signature)
                    generated_signature = signature_from_durable_artifact(artifact, *task_envelope);
                preparation_span.attribute("recode.source.artifact.preparation_path", "legacy_presentation");
                preparation_span.result("source_reused");
            }
            if (generated_source.empty())
                throw std::runtime_error("The generated function source is empty");

            const auto output_layout_started_at = std::chrono::steady_clock::now();
            auto source_relative = source::GeneratedSourceRepository::function_source_relative_path(
                function, ".cpp", context_.query_state.project_function_count);
            auto header_relative = source::GeneratedSourceRepository::function_source_relative_path(
                function, ".h", context_.query_state.project_function_count);
            auto file_layouts = existing_function_file_layouts(function, source_relative, header_relative, project_query);
            const bool shared_layout_fast_path = file_layouts.has_value();
            const auto output_layout_resolution_elapsed_us =
                std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() -
                                                                      output_layout_started_at)
                    .count();
            preparation_span.attribute(
                "recode.source.artifact.output_layout_resolution_elapsed_us", output_layout_resolution_elapsed_us);
            span.attribute("recode.source.task.file_layout_lookup_elapsed_us", output_layout_resolution_elapsed_us);
            const auto default_header =
                source::GeneratedSourceRepository::legacy_function_source_relative_path(function, ".h")
                    .generic_string();
            const auto assigned_header = header_relative.generic_string();
            if (default_header != assigned_header) {
                const auto default_include = "#include \"" + default_header + "\"";
                const auto assigned_include = "#include \"" + assigned_header + "\"";
                if (const auto include = generated_source.find(default_include); include != std::string::npos) {
                    if (assigned_header.empty()) {
                        const auto line_end = generated_source.find('\n', include);
                        generated_source.erase(include, line_end == std::string::npos
                                                            ? generated_source.size() - include
                                                            : line_end + 1U - include);
                    } else {
                        generated_source.replace(include, default_include.size(), assigned_include);
                    }
                }
            }
            const auto header_render_started_at = std::chrono::steady_clock::now();
            const auto generated_header =
                assigned_header.empty()
                    ? std::string{}
                    : generated_function_header(function, generated_source, generated_signature, project_query);
            preparation_span.attribute(
                "recode.source.artifact.header_render_elapsed_us",
                std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() -
                                                                      header_render_started_at)
                    .count());
            const auto final_lock_started_at = std::chrono::steady_clock::now();
            std::unique_lock final_state_lock{context_.state_mutex, std::defer_lock};
            bool final_state_wait_warned{};
            while (!final_state_lock.try_lock()) {
                // An RPC waiting on this queued task owns the state lock and cannot mutate the captured project until
                // this publisher returns. In that handoff case, serialize only the short pair of file writes.
                if (context_.queued_task_waiters.load(std::memory_order_acquire) != 0U)
                    break;
                const auto wait = std::chrono::steady_clock::now() - final_lock_started_at;
                if (!final_state_wait_warned && wait >= slow_mutex_wait_warning) {
                    final_state_wait_warned = true;
                    telemetry::log(
                        telemetry::Severity::warning, "source",
                        "Queued function publication is waiting for the project state lock",
                        std::array{
                            telemetry::Field{"recode.function.id", function.key.entity.value()},
                            telemetry::Field{"recode.source.task.wait_stage", std::string{"final_state_mutex"}},
                            telemetry::Field{"recode.source.task.wait_ms",
                                             std::chrono::duration_cast<std::chrono::milliseconds>(wait).count()}});
                }
                if (wait >= maximum_state_lock_wait) {
                    const auto error = core::Error::make(
                        core::DiagnosticCode::resource_unavailable,
                        "Timed out waiting for the project state lock during generated-source publication",
                        "The durable function artifact is retained; retry source publication after the active project "
                        "request completes.");
                    span.attribute("recode.source.task.final_state_lock_wait_ms",
                                   std::chrono::duration_cast<std::chrono::milliseconds>(wait).count());
                    span.fail(error, "final_state_lock_timeout");
                    return std::unexpected(error);
                }
                std::this_thread::sleep_for(std::chrono::milliseconds{1});
            }
            span.attribute("recode.source.task.final_state_lock_wait_ms",
                           std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() -
                                                                                 final_lock_started_at)
                               .count());
            const auto final_state_lock_acquired_at = std::chrono::steady_clock::now();
            const auto current_project_query =
                context_.project_state.facade ? context_.project_state.facade->query() : nullptr;
            const auto current_project_revision =
                current_project_query ? current_project_query->current_revision().value : std::uint64_t{};
            const auto automatic_layout_revision_now =
                context_.source_state.generated_function_layout_revision.load(std::memory_order_acquire);
            const bool revision_regressed = current_project_revision < project_revision_at_start ||
                                            automatic_layout_revision_now < automatic_layout_revision_at_start;
            const auto project_revision_delta =
                revision_regressed ? std::uint64_t{} : current_project_revision - project_revision_at_start;
            const auto automatic_layout_revision_delta =
                revision_regressed ? std::uint64_t{}
                                   : automatic_layout_revision_now - automatic_layout_revision_at_start;
            if (final_state_lock.owns_lock() &&
                (!context_.project_state.facade || context_.project_state.descriptor.id != project_id ||
                 context_.project_state.descriptor.rootPath != project_root || revision_regressed ||
                 project_revision_delta != automatic_layout_revision_delta ||
                 context_.source_state.source_revision != source_overlay_revision_at_start)) {
                const auto error = core::Error::make(
                    core::DiagnosticCode::conflict,
                    "Relevant project inputs changed while generated function files were being prepared");
                span.fail(error, "project_changed_during_source_preparation");
                return std::unexpected(error);
            }
            const auto final_state_lock_hold_us =
                final_state_lock.owns_lock()
                    ? std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() -
                                                                            final_state_lock_acquired_at)
                          .count()
                    : 0;
            span.attribute("recode.source.task.final_state_lock_hold_us", final_state_lock_hold_us);
            if (final_state_lock.owns_lock())
                final_state_lock.unlock();
            // Release the backend state lock immediately after its identity/revision fence. The shared source lock
            // excludes whole-tree mutations but allows independent prepared function files to publish concurrently.
            const auto publication_lock_started_at = std::chrono::steady_clock::now();
            std::shared_lock publication_read_lock{context_.source_publication_mutex, std::defer_lock};
            bool publication_lock_wait_warned{};
            std::optional<core::Error> publication_lock_error;
            const auto wait_for_publication_lock = [&](auto& lock) {
                while (!lock.try_lock()) {
                    const auto wait = std::chrono::steady_clock::now() - publication_lock_started_at;
                    if (!publication_lock_wait_warned && wait >= slow_mutex_wait_warning) {
                        publication_lock_wait_warned = true;
                        telemetry::log(
                            telemetry::Severity::warning, "source",
                            "Queued function publication is waiting for the source publication lock",
                            std::array{
                                telemetry::Field{"recode.function.id", function.key.entity.value()},
                                telemetry::Field{"recode.source.task.wait_stage",
                                                 std::string{"source_publication_mutex"}},
                                telemetry::Field{"recode.source.task.wait_ms",
                                                 std::chrono::duration_cast<std::chrono::milliseconds>(wait).count()}});
                    }
                    if (wait >= maximum_state_lock_wait) {
                        publication_lock_error = core::Error::make(
                            core::DiagnosticCode::resource_unavailable,
                            "Timed out waiting for the source publication lock",
                            "The durable function artifact is retained; retry generated-source publication after the "
                            "active publisher completes.");
                        span.attribute("recode.source.task.publication_lock_wait_ms",
                                       std::chrono::duration_cast<std::chrono::milliseconds>(wait).count());
                        span.fail(*publication_lock_error, "source_publication_lock_timeout");
                        return false;
                    }
                    std::this_thread::sleep_for(std::chrono::milliseconds{1});
                }
                return true;
            };
            if (!wait_for_publication_lock(publication_read_lock))
                return std::unexpected(std::move(*publication_lock_error));
            span.attribute("recode.source.task.publication_lock_wait_ms",
                           std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() -
                                                                                 publication_lock_started_at)
                               .count());
            const auto publication_lock_acquired_at = std::chrono::steady_clock::now();
            if (shared_layout_fast_path &&
                context_.source_state.generated_function_layout_revision.load(std::memory_order_acquire) !=
                    automatic_layout_revision_now) {
                const auto error = core::Error::make(
                    core::DiagnosticCode::conflict,
                    "Generated function file ownership changed before source publication");
                span.fail(error, "source_layout_changed_before_publication");
                return std::unexpected(error);
            }
            std::unique_lock<std::shared_mutex> publication_write_lock;
            if (!shared_layout_fast_path) {
                publication_read_lock.unlock();
                publication_write_lock = std::unique_lock<std::shared_mutex>{context_.source_publication_mutex,
                                                                             std::defer_lock};
                if (!wait_for_publication_lock(publication_write_lock))
                    return std::unexpected(std::move(*publication_lock_error));
                span.attribute("recode.source.task.publication_lock_wait_ms",
                               std::chrono::duration_cast<std::chrono::milliseconds>(
                                   std::chrono::steady_clock::now() - publication_lock_started_at)
                                   .count());
                file_layouts = ensure_function_file_layouts(function, source_relative, header_relative);
            }
            span.attribute("recode.source.task.layout_fast_path", shared_layout_fast_path);
            std::error_code error;
            telemetry::Span files_span{"source.function.files_write", telemetry::current_operation_id(),
                                       telemetry::SpanKind::internal, "source"};
            files_span.attribute("recode.source.materialization.file_count",
                                 static_cast<std::int64_t>(file_layouts->size()));
            files_span.attribute("recode.source.materialization.source_bytes",
                                 static_cast<std::int64_t>(generated_source.size()));
            std::vector<std::size_t> stripe_indices;
            std::vector<std::unique_lock<std::recursive_mutex>> stripe_locks;
            const auto stripe_lock_started_at = std::chrono::steady_clock::now();
            if (shared_layout_fast_path) {
                auto& stripes = source_file_publication_stripes();
                stripe_indices.reserve(file_layouts->size());
                for (const auto& file : *file_layouts)
                    stripe_indices.push_back(std::hash<std::string_view>{}(file.relative_path) % stripes.size());
                std::ranges::sort(stripe_indices);
                stripe_indices.erase(std::unique(stripe_indices.begin(), stripe_indices.end()), stripe_indices.end());
                stripe_locks.reserve(stripe_indices.size());
                for (const auto stripe : stripe_indices)
                    stripe_locks.emplace_back(stripes[stripe]);
            }
            files_span.attribute(
                "recode.source.function.files_write.publication_lock_wait_us",
                std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() -
                                                                       stripe_lock_started_at)
                    .count());
            files_span.attribute("recode.source.function.files_write.publication_lock_count",
                                 static_cast<std::int64_t>(stripe_indices.size()));
            const auto file_write_started_at = std::chrono::steady_clock::now();
            for (const auto& file : *file_layouts) {
                const auto member = core::GeneratedSourceFileMember{
                    core::GeneratedSourceEntityKind::function, function.key.entity.value(),
                    file.kind == core::GeneratedSourceFileKind::header ? core::GeneratedSourceEntityRole::declaration
                                                                       : core::GeneratedSourceEntityRole::definition};
                const auto& text =
                    file.kind == core::GeneratedSourceFileKind::header ? generated_header : generated_source;
                publish_function_file_layout(file, member, text);
            }
            span.attribute("recode.source.task.file_write_elapsed_us",
                           std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() -
                                                                                 file_write_started_at)
                               .count());
            files_span.result("written");
            context_.source_state.materialized_function_ids.insert(function.key.entity.value());
            span.attribute("recode.source.materialization.file_count", static_cast<std::int64_t>(file_layouts->size()));
            span.attribute("recode.source.task.publication_lock_hold_us",
                           std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() -
                                                                                 publication_lock_acquired_at)
                               .count());
            span.result("published_to_disk");
            telemetry::log(telemetry::Severity::info, "source",
                           "Generated function files were published before task completion",
                           std::array{telemetry::Field{"recode.function.id", function.key.entity.value()},
                                      telemetry::Field{"recode.task.id", static_cast<std::int64_t>(artifact.task_id)},
                                      telemetry::Field{"recode.source.materialization.file_count", std::int64_t{2}}});
            return {};
        } catch (const std::exception& error) {
            const auto diagnostic = core::Error::make(core::DiagnosticCode::io_failure,
                                                      "Unable to publish generated function files", error.what());
            span.fail(diagnostic, "disk_publication");
            return std::unexpected(diagnostic);
        }
    }

    /// Registers missing default source paths for one bounded coordinator batch before function tasks are admitted.
    /// The batch uses one set-oriented membership lookup, one path-index lookup, and at most one file hydration query.
    [[nodiscard]] core::Result<core::Revision>
    prepare_queued_function_layouts(std::span<const core::FunctionSnapshot> functions,
                                    core::Revision expected_revision) {
        telemetry::Span span{"source.function.layout_batch_prepare", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        span.attribute("recode.source.layout.function_count", static_cast<std::int64_t>(functions.size()));
        if (functions.empty()) {
            span.result("empty");
            return expected_revision;
        }
        constexpr auto maximum_batch_size = core::contracts::maximum_function_snapshot_identity_batch_size;
        if (functions.size() > maximum_batch_size)
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::invalid_argument,
                                  "Generated function layout preparation exceeds its 64-function working-set bound"));

        std::unique_lock state_lock{context_.state_mutex};
        const auto facade = context_.project_state.facade;
        if (!facade)
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::resource_unavailable,
                                  "A project must be open before preparing function source layouts"));
        std::unique_lock publication_lock{context_.source_publication_mutex};
        const auto live_query = facade->query();
        if (!live_query)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Unable to query function source ownership"));
        if (live_query->current_revision().value != expected_revision.value)
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::conflict,
                                  "The project changed before its bounded function source layouts could be prepared"));
        const auto query = live_query->pinned_snapshot();
        if (!query || query->current_revision().value != expected_revision.value)
            return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                     "The project changed while function source layouts were pinned"));

        std::vector<core::GeneratedSourceFileMember> members;
        members.reserve(functions.size() * 2U);
        for (const auto& function : functions) {
            members.push_back({core::GeneratedSourceEntityKind::function, function.key.entity.value(),
                               core::GeneratedSourceEntityRole::definition});
            members.push_back({core::GeneratedSourceEntityKind::function, function.key.entity.value(),
                               core::GeneratedSourceEntityRole::declaration});
        }
        const auto owners = query->generated_source_member_owners(members);
        if (!owners)
            return std::unexpected(owners.error());
        std::set<core::GeneratedSourceFileMember> owned_members;
        for (const auto& owner : *owners)
            owned_members.emplace(owner.member);

        struct PendingFile final {
            core::GeneratedSourceFileMember member;
            std::string path;
            core::GeneratedSourceFileKind kind{core::GeneratedSourceFileKind::implementation};
        };
        std::vector<PendingFile> pending_files;
        pending_files.reserve(functions.size() * 2U);
        for (const auto& function : functions) {
            const core::GeneratedSourceFileMember definition{core::GeneratedSourceEntityKind::function,
                                                             function.key.entity.value(),
                                                             core::GeneratedSourceEntityRole::definition};
            const core::GeneratedSourceFileMember declaration{core::GeneratedSourceEntityKind::function,
                                                              function.key.entity.value(),
                                                              core::GeneratedSourceEntityRole::declaration};
            const bool has_definition_owner = owned_members.contains(definition);
            if (!has_definition_owner) {
                pending_files.push_back({definition,
                                         source::GeneratedSourceRepository::function_source_relative_path(
                                             function, ".cpp", context_.query_state.project_function_count)
                                             .generic_string(),
                                         core::GeneratedSourceFileKind::implementation});
            }
            if (!owned_members.contains(declaration) && !has_definition_owner) {
                pending_files.push_back({declaration,
                                         source::GeneratedSourceRepository::function_source_relative_path(
                                             function, ".h", context_.query_state.project_function_count)
                                             .generic_string(),
                                         core::GeneratedSourceFileKind::header});
            }
        }

        if (pending_files.empty()) {
            span.attribute("recode.source.layout.changed_file_count", std::int64_t{});
            span.result("already_registered");
            return expected_revision;
        }
        std::vector<std::string> paths;
        paths.reserve(pending_files.size());
        for (const auto& pending : pending_files)
            paths.push_back(pending.path);
        std::ranges::sort(paths);
        paths.erase(std::unique(paths.begin(), paths.end()), paths.end());
        const auto summaries = query->generated_source_file_summaries_by_path(paths);
        if (!summaries)
            return std::unexpected(summaries.error());
        std::map<std::string, core::contracts::GeneratedSourceFileSummary, std::less<>> summaries_by_path;
        std::vector<std::string> file_ids;
        file_ids.reserve(summaries->size());
        for (const auto& summary : *summaries) {
            summaries_by_path.emplace(summary.relative_path, summary);
            file_ids.push_back(summary.id);
        }
        std::map<std::string, core::GeneratedSourceFile, std::less<>> files_by_id;
        if (!file_ids.empty()) {
            const auto existing_files = query->generated_source_files_by_identity(file_ids);
            if (!existing_files)
                return std::unexpected(existing_files.error());
            for (const auto& file : *existing_files)
                files_by_id.emplace(file.id, file);
            if (files_by_id.size() != file_ids.size())
                return std::unexpected(
                    core::Error::make(core::DiagnosticCode::projection_failure,
                                      "Generated-source path index points to a missing file snapshot"));
        }

        std::map<std::string, core::GeneratedSourceFile, std::less<>> files_to_upsert;
        for (const auto& pending : pending_files) {
            core::GeneratedSourceFile target;
            const auto summary = summaries_by_path.find(pending.path);
            if (summary != summaries_by_path.end()) {
                const auto pending_update = files_to_upsert.find(summary->second.id);
                if (pending_update != files_to_upsert.end())
                    target = pending_update->second;
                else {
                    const auto existing = files_by_id.find(summary->second.id);
                    if (existing == files_by_id.end())
                        return std::unexpected(
                            core::Error::make(core::DiagnosticCode::projection_failure,
                                              "Generated-source path index points to a missing file snapshot"));
                    target = existing->second;
                }
                if (target.kind != pending.kind)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::invalid_argument,
                        "A default generated function path is already owned by an incompatible file role"));
            } else {
                const auto pending_id = "generated-source:" + pending.path;
                const auto pending_update = files_to_upsert.find(pending_id);
                if (pending_update != files_to_upsert.end()) {
                    target = pending_update->second;
                } else {
                    const auto unmanaged_target = std::filesystem::path{context_.project_state.descriptor.rootPath} /
                                                  "recode" / std::filesystem::path{pending.path};
                    std::error_code status_error;
                    if (std::filesystem::exists(unmanaged_target, status_error))
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::invalid_argument,
                            "A default generated function path already contains an unmanaged file: " + pending.path));
                    if (status_error)
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::io_failure,
                            "Unable to inspect a default generated function path: " + status_error.message()));
                    target.id = pending_id;
                    target.relative_path = pending.path;
                    target.kind = pending.kind;
                }
            }
            if (!std::ranges::contains(target.members, pending.member))
                target.members.push_back(pending.member);
            if (const auto invalid = core::validate_generated_source_file(target))
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument, *invalid));
            files_to_upsert.insert_or_assign(target.id, std::move(target));
        }

        if (files_to_upsert.empty()) {
            span.attribute("recode.source.layout.changed_file_count", std::int64_t{});
            span.result("already_registered");
            return expected_revision;
        }
        if (files_to_upsert.size() > 256U)
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::invalid_argument,
                                  "Generated function layout preparation exceeds its 256-file mutation bound"));
        std::vector<core::GeneratedSourceFile> upserts;
        upserts.reserve(files_to_upsert.size());
        for (auto& [id, file] : files_to_upsert) {
            static_cast<void>(id);
            upserts.push_back(std::move(file));
        }
        const auto updated = facade->mutate_generated_source_files(std::move(upserts), {}, expected_revision, false);
        if (!updated)
            return std::unexpected(updated.error());
        if (updated->value > expected_revision.value)
            context_.source_state.generated_function_layout_revision.fetch_add(updated->value - expected_revision.value,
                                                                               std::memory_order_release);
        span.attribute("recode.source.layout.changed_file_count", static_cast<std::int64_t>(files_to_upsert.size()));
        span.attribute("recode.source.layout.revision_delta",
                       static_cast<std::int64_t>(updated->value - expected_revision.value));
        span.result("registered");
        return *updated;
    }

    /// Evicts cached source presentation for one dependency-index page before its generated files are regenerated.
    /// @param function_ids Stable dependent function identities returned by one bounded reverse-index page.
    void invalidate_queued_function_sources(std::span<const std::string> function_ids) {
        telemetry::Span span{"source.function.task_invalidate", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        std::unique_lock state_lock{context_.state_mutex, std::defer_lock};
        while (!state_lock.try_lock()) {
            // A request that awaits queue work cannot make progress until the queued publisher releases this lane.
            if (context_.queued_task_waiters.load(std::memory_order_acquire) != 0U)
                break;
            std::this_thread::sleep_for(std::chrono::milliseconds{1});
        }
        std::scoped_lock publication_lock{context_.source_publication_mutex};
        std::int64_t invalidated_count{};
        for (const auto& function_id : function_ids) {
            if (function_id.empty())
                continue;
            context_.invalidate_function_source_artifacts(function_id);
            ++invalidated_count;
        }
        span.attribute("recode.source.task_invalidated_function_count", invalidated_count);
        span.result("bounded_page_invalidated");
    }

    /// Rebuilds one current generated file from its indexed membership and updates its source dependency snapshot.
    /// @param identity Tagged source owner identity selected by the persistent reverse index.
    /// @param requested_revision Revision requested by the durable task run.
    /// @param input_fingerprint Queue generation fingerprint retained for traceability and stale-input fencing.
    /// @param stop Cooperative dispatcher shutdown signal.
    /// @return Success after one file and its index snapshot publish, or a retryable source/query diagnostic.
    [[nodiscard]] core::Result<void> regenerate_source_file(const core::SourceFileIdentity& identity,
                                                             std::uint64_t requested_revision,
                                                             std::string_view input_fingerprint,
                                                             std::uint64_t source_cache_generation_id,
                                                             std::stop_token stop) {
        telemetry::Span span{"source.file.task_regenerate", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        span.attribute("recode.source.file.identity_kind", static_cast<std::int64_t>(identity.kind));
        span.attribute("recode.source.file.identity_bytes", static_cast<std::int64_t>(identity.id.size()));
        span.attribute("recode.source.file.input_fingerprint_bytes", static_cast<std::int64_t>(input_fingerprint.size()));
        span.attribute("recode.source.file.cache_generation_id",
                       static_cast<std::int64_t>(source_cache_generation_id));
        if (stop.stop_requested())
            return std::unexpected(core::Error::make(core::DiagnosticCode::cancelled,
                                                     "Source-file regeneration was cancelled before input capture"));
        const auto facade = context_.project_state.facade;
        if (!facade || identity.id.empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Source-file regeneration has no active project owner"));
        std::shared_lock publication_lock{context_.source_publication_mutex};
        const auto live_query = facade->query();
        const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
        if (!query)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Source-file regeneration cannot pin the current project view"));
        if (query->current_revision().value < requested_revision)
            return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                     "Source-file task revision is not visible yet"));
        try {
            if (identity.kind == core::SourceFileIdentityKind::data_type_binding) {
                const auto binding = query->data_type_file(identity.id);
                if (!binding)
                    return std::unexpected(binding.error());
                if (binding->has_value()) {
                    const auto layout = query->generated_source_file_by_path(binding->value().relative_path);
                    if (!layout)
                        return std::unexpected(layout.error());
                    if (layout->has_value()) {
                        const core::SourceFileIdentity layout_identity{
                            core::SourceFileIdentityKind::generated_layout, layout->value().id};
                        std::unique_lock path_publication_lock{
                            source_file_publication_lock_for(layout->value().relative_path)};
                        if (source_cache_generation_id == 0U &&
                            source_file_index_covers(layout_identity, layout->value().relative_path,
                                                     requested_revision)) {
                            mark_function_file_members_materialized(layout->value());
                            span.result("already_current");
                            return {};
                        }
                        publish_current_generated_source_file(layout->value(), false);
                        span.result("layout_published");
                        return {};
                    }
                    std::unique_lock path_publication_lock{
                        source_file_publication_lock_for(binding->value().relative_path)};
                    if (source_cache_generation_id == 0U &&
                        source_file_index_covers(identity, binding->value().relative_path, requested_revision)) {
                        span.result("already_current");
                        return {};
                    }
                    auto types = load_data_types_for_source_file(binding->value().type_ids, query);
                    core::SourceMaterializedFile materialized;
                    static_cast<void>(generated_type_file(types, binding->value().relative_path, query,
                                                          std::addressof(binding->value()), {}, {}, nullptr,
                                                          std::addressof(materialized)));
                    if (stop.stop_requested())
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::cancelled,
                            "Source-file regeneration was cancelled before publishing its generated type header"));
                    publish_materialized_source_file(materialized);
                    span.result("type_binding_published");
                    return {};
                }
                return remove_obsolete_source_file(identity, span);
            }

            const auto selected = query->generated_source_file(identity.id);
            if (!selected)
                return std::unexpected(selected.error());
            if (!selected->has_value())
                return remove_obsolete_source_file(identity, span);
            if (stop.stop_requested())
                return std::unexpected(core::Error::make(core::DiagnosticCode::cancelled,
                                                         "Source-file regeneration was cancelled before rendering"));
            std::unique_lock path_publication_lock{
                source_file_publication_lock_for(selected->value().relative_path)};
            if (source_cache_generation_id == 0U &&
                source_file_index_covers(identity, selected->value().relative_path, requested_revision)) {
                mark_function_file_members_materialized(selected->value());
                span.result("already_current");
                return {};
            }
            const ScopedSourceArtifactCacheGeneration cache_generation_scope{source_cache_generation_id};
            publish_current_generated_source_file(selected->value(), false);
            // Publishing the file snapshot can refresh the project model and clear the bounded source-tree marker.
            // Re-mark function members after the file and its dependency snapshot are both current; this also covers
            // mixed headers, whose renderer does not set the standalone function-file marker itself.
            mark_function_file_members_materialized(selected->value());
            span.result("generated_layout_published");
            return {};
        } catch (const MissingGeneratedFunctionArtifact& error) {
            const auto diagnostic = core::Error::make(
                core::DiagnosticCode::unsupported,
                "Generated source file references a function without a durable decompilation artifact", error.what());
            span.attribute("recode.source.file.missing_function_id", error.function_id());
            span.attribute("recode.source.file.missing_artifact_output_kind", error.output_kind());
            span.fail(diagnostic, "missing_function_artifact");
            telemetry::log(
                telemetry::Severity::warning, "source",
                "Source-file regeneration cannot render a function without a durable decompilation artifact",
                std::array{telemetry::Field{"recode.source.file.identity", identity.id},
                           telemetry::Field{"recode.source.file.identity_kind",
                                            static_cast<std::int64_t>(identity.kind)},
                           telemetry::Field{"recode.source.file.missing_function_id", error.function_id()},
                           telemetry::Field{"recode.source.file.missing_artifact_output_kind", error.output_kind()}});
            return std::unexpected(diagnostic);
        } catch (const RpcError& error) {
            const auto diagnostic = core::Error::make(core::DiagnosticCode::io_failure,
                                                      "Unable to regenerate the selected generated source file",
                                                      error.what());
            span.fail(diagnostic, "source_file_regeneration");
            return std::unexpected(diagnostic);
        } catch (const std::exception& error) {
            const auto diagnostic = core::Error::make(core::DiagnosticCode::io_failure,
                                                      "Unable to regenerate the selected generated source file",
                                                      error.what());
            span.fail(diagnostic, "source_file_regeneration");
            return std::unexpected(diagnostic);
        }
    }

private:
    /// Generation attached to the current file-task call chain; source workers have independent thread-local state.
    inline static thread_local std::uint64_t active_source_artifact_cache_generation_id_{};

    /// Restores the previous cache generation after nested or consecutive source-file task execution.
    class ScopedSourceArtifactCacheGeneration final {
    public:
        explicit ScopedSourceArtifactCacheGeneration(std::uint64_t generation_id) noexcept
            : previous_(std::exchange(active_source_artifact_cache_generation_id_, generation_id)) {}
        ~ScopedSourceArtifactCacheGeneration() {
            active_source_artifact_cache_generation_id_ = previous_;
        }
        ScopedSourceArtifactCacheGeneration(const ScopedSourceArtifactCacheGeneration&) = delete;
        ScopedSourceArtifactCacheGeneration& operator=(const ScopedSourceArtifactCacheGeneration&) = delete;

    private:
        std::uint64_t previous_{};
    };

    /// Serializes source-text cache misses for one function so its header and implementation share one durable read.
    [[nodiscard]] static std::mutex& source_artifact_cache_generation_mutex(std::string_view function_id) {
        static std::array<std::mutex, 256U> stripes;
        return stripes[std::hash<std::string_view>{}(function_id) % stripes.size()];
    }

    /// Returns a fixed set of reentrant locks that serialize every publisher of the same physical source path.
    /// A collision only serializes unrelated files; it never weakens same-path write safety.
    [[nodiscard]] static std::array<std::recursive_mutex, 128>& source_file_publication_stripes() {
        static std::array<std::recursive_mutex, 128> stripes;
        return stripes;
    }

    /// Returns the fixed publication lock shared by every writer of one physical generated-source path.
    [[nodiscard]] static std::recursive_mutex& source_file_publication_lock_for(std::string_view relative_path) {
        auto& stripes = source_file_publication_stripes();
        return stripes[std::hash<std::string_view>{}(relative_path) % stripes.size()];
    }

    /// Checks whether a completed indexed publication already covers one queued file revision.
    /// The caller holds that file's publication lock so a newer writer cannot race the check and render.
    [[nodiscard]] bool source_file_index_covers(const core::SourceFileIdentity& identity,
                                                std::string_view relative_path,
                                                std::uint64_t requested_revision) const {
        const auto facade = context_.project_state.facade;
        const auto dependency_index = facade ? facade->dependency_index() : nullptr;
        if (!dependency_index)
            throw RpcError{-32001, "The source dependency index is unavailable while checking a queued file."};
        const auto record = dependency_index->source_file_record(identity);
        if (!record)
            throw RpcError{-32001, "Unable to inspect the current source-file publication: " + record.error().message};
        return record->has_value() && !record->value().pending && record->value().relative_path == relative_path &&
               record->value().project_revision >= requested_revision;
    }

    /// Loads only the type descriptors owned by one selected source file through bounded SQLite batches.
    /// @param type_ids Stable type IDs stored by the selected binding; duplicates are removed before querying.
    /// @param query Pinned project view that supplies the descriptors for this regeneration generation.
    /// @return Descriptors in binding order, excluding IDs no longer present in the current project view.
    [[nodiscard]] static std::vector<core::DataTypeDescriptor>
    load_data_types_for_source_file(std::span<const std::string> type_ids,
                                    const std::shared_ptr<const core::contracts::IProjectQuery>& query) {
        if (!query)
            throw RpcError{-32001, "Source-file type regeneration requires a pinned project query."};
        std::vector<std::string> unique_ids;
        unique_ids.reserve(type_ids.size());
        std::unordered_set<std::string> seen;
        seen.reserve(type_ids.size());
        for (const auto& id : type_ids)
            if (!id.empty() && seen.emplace(id).second)
                unique_ids.push_back(id);
        std::unordered_map<std::string, core::DataTypeDescriptor> descriptors_by_id;
        descriptors_by_id.reserve(unique_ids.size());
        constexpr std::size_t batch_size{core::contracts::maximum_project_model_type_descriptor_lookup_count};
        for (std::size_t offset{}; offset < unique_ids.size(); offset += batch_size) {
            const auto count = std::min(batch_size, unique_ids.size() - offset);
            const auto result = query->data_types_by_identity_checked(
                std::span<const std::string>{unique_ids}.subspan(offset, count));
            if (!result)
                throw RpcError{-32001, "Unable to load the selected source file's type members: " +
                                           result.error().message};
            for (const auto& descriptor : *result)
                descriptors_by_id.insert_or_assign(descriptor.id, descriptor);
        }
        std::vector<core::DataTypeDescriptor> descriptors;
        descriptors.reserve(descriptors_by_id.size());
        for (const auto& id : unique_ids)
            if (const auto found = descriptors_by_id.find(id); found != descriptors_by_id.end())
                descriptors.push_back(found->second);
        return descriptors;
    }

    /// Adds native function dependency snapshots to one file materialization using at most two queries per batch.
    /// @param input Mutable materialization input whose function members are already bounded by one file layout.
    /// @param query Pinned project query retained for the materialization generation.
    /// @throws RpcError if the durable dependency index is unavailable or cannot read a selected batch.
    void populate_function_dependency_snapshots(
        core::SourceMaterializationInput& input,
        const std::shared_ptr<const core::contracts::IProjectQuery>& query) const {
        static_cast<void>(query);
        // A generated header contains declarations only. Body references and local-variable types belong to its
        // implementation file and querying them here only adds index contention without affecting the header.
        if (input.file.kind != core::GeneratedSourceFileKind::implementation || input.functions.empty()) {
            input.function_dependencies.clear();
            return;
        }
        const auto facade = context_.project_state.facade;
        const auto dependency_index = facade ? facade->dependency_index() : nullptr;
        if (!dependency_index)
            throw RpcError{-32001, "Function source dependencies are unavailable for this generated file."};
        std::vector<std::string> function_ids;
        function_ids.reserve(input.functions.size());
        for (const auto& function : input.functions)
            function_ids.push_back(function.key.entity.value());
        constexpr std::size_t batch_size{500U};
        input.function_dependencies.clear();
        input.function_dependencies.reserve(function_ids.size());
        for (std::size_t offset{}; offset < function_ids.size(); offset += batch_size) {
            const auto count = std::min(batch_size, function_ids.size() - offset);
            const auto snapshots = dependency_index->query_source_function_dependencies(
                std::span<const std::string>{function_ids}.subspan(offset, count));
            if (!snapshots)
                throw RpcError{-32001, "Unable to read native dependencies for generated-file functions: " +
                                           snapshots.error().message};
            input.function_dependencies.insert(input.function_dependencies.end(), snapshots->begin(),
                                               snapshots->end());
        }
    }

    /// Persists a source dependency snapshot around the exact bytes written to the generated-source tree.
    /// The old snapshot remains queryable while the row is pending, and a failed write never publishes new edges.
    /// @param file Materializer output containing typed owner, exact digest, semantic edges, and direct includes.
    /// @throws RpcError when the owner, path, disk write, pending transition, or SQLite commit is invalid.
    void publish_materialized_source_file(const core::SourceMaterializedFile& file) const {
        telemetry::Span publication_span{"source.file.publish", telemetry::current_operation_id(),
                                         telemetry::SpanKind::internal, "source"};
        publication_span.attribute("recode.source.file.identity_kind",
                                   static_cast<std::int64_t>(file.source_identity.kind));
        publication_span.attribute("recode.source.file.content_bytes",
                                   static_cast<std::int64_t>(file.content.size()));
        publication_span.attribute("recode.source.file.dependency_count",
                                   static_cast<std::int64_t>(file.dependencies.size()));
        publication_span.attribute("recode.source.file.include_count",
                                   static_cast<std::int64_t>(file.included_source_files.size()));
        const auto facade = context_.project_state.facade;
        const auto dependency_index = facade ? facade->dependency_index() : nullptr;
        if (!dependency_index)
            throw RpcError{-32001, "The source dependency index is unavailable for file publication."};
        if (file.source_identity.id.empty() || file.relative_path.empty() || file.content_digest.empty())
            throw RpcError{-32001, "Materialized source-file output is missing its index identity or digest."};
        const std::filesystem::path relative_path{file.relative_path};
        if (relative_path.is_absolute() || relative_path.has_root_name() || relative_path.has_root_directory() ||
            std::ranges::any_of(relative_path, [](const auto& component) {
                return component == "." || component == "..";
            }) || (relative_path.extension() != ".h" && relative_path.extension() != ".cpp"))
            throw RpcError{-32001, "Materialized source-file output has an unsafe or unsupported relative path."};
        const auto path_lock_started_at = std::chrono::steady_clock::now();
        std::unique_lock<std::recursive_mutex> path_publication_lock{
            source_file_publication_lock_for(file.relative_path), std::defer_lock};
        path_publication_lock.lock();
        publication_span.attribute(
            "recode.source.file.path_lock_wait_us",
            std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() -
                                                                   path_lock_started_at)
                .count());

        telemetry::Span prepare_span{"source.file.index_prepare", telemetry::current_operation_id(),
                                     telemetry::SpanKind::internal, "source"};
        const auto preparation = dependency_index->prepare_source_file_publication(
            file.source_identity, file.relative_path, file.generation, file.project_revision);
        if (!preparation)
            throw RpcError{-32001, "Unable to prepare generated source-file publication: " +
                                       preparation.error().message};
        const auto previous_relative_path = preparation->previous_relative_path;
        const auto generation = preparation->generation;
        prepare_span.result("publication_pending");
        prepare_span.end();

        const auto target = std::filesystem::path{context_.project_state.descriptor.rootPath} / "recode" / relative_path;
        std::error_code error;
        telemetry::Span write_span{"source.file.disk_write", telemetry::current_operation_id(),
                                   telemetry::SpanKind::internal, "source"};
        source::GeneratedSourceRepository::write_generated(target, file.content, error, &write_span);
        if (error)
            throw RpcError{-32001, "Unable to publish generated source bytes: " + error.message()};
        write_span.result("written");
        write_span.end();

        auto committed_file = file;
        committed_file.generation = generation;
        telemetry::Span commit_span{"source.file.dependency_commit", telemetry::current_operation_id(),
                                    telemetry::SpanKind::internal, "source"};
        const auto committed = dependency_index->publish_source_file_snapshot(committed_file);
        if (!committed)
            throw RpcError{-32001, "Unable to commit generated source dependencies: " + committed.error().message};
        commit_span.result("committed");
        commit_span.end();

        telemetry::Span follow_up_span{"source.file.publish_follow_up", telemetry::current_operation_id(),
                                       telemetry::SpanKind::internal, "source"};
        if (previous_relative_path && *previous_relative_path != file.relative_path) {
            const std::filesystem::path old_relative_path{*previous_relative_path};
            if (old_relative_path.is_absolute() || old_relative_path.has_root_name() ||
                old_relative_path.has_root_directory() ||
                std::ranges::any_of(old_relative_path, [](const auto& component) {
                    return component == "." || component == "..";
                }))
                throw RpcError{-32001, "The previous generated source-file path is unsafe to remove."};
            const auto current_query = facade->query();
            if (!current_query)
                throw RpcError{-32001, "Unable to check current owners of a moved generated source file."};
            const auto current_layout = current_query->generated_source_file_by_path(*previous_relative_path);
            if (!current_layout)
                throw RpcError{-32001, "Unable to check the previous generated source-file layout: " +
                                           current_layout.error().message};
            const auto current_binding = current_query->data_type_file_by_path(*previous_relative_path);
            if (!current_binding)
                throw RpcError{-32001, "Unable to check the previous generated type-file binding: " +
                                           current_binding.error().message};
            if (!current_layout->has_value() && !current_binding->has_value()) {
                const auto old_target = std::filesystem::path{context_.project_state.descriptor.rootPath} / "recode" /
                                        old_relative_path;
                std::error_code remove_error;
                static_cast<void>(std::filesystem::remove(old_target, remove_error));
                if (remove_error)
                    throw RpcError{-32001, "Unable to remove the previous generated source file: " +
                                               remove_error.message()};
            }
            const std::vector<core::SourceFileIdentity> moved_file_seed{file.source_identity};
            const auto queued = facade->enqueue_decompilation_refresh({}, {}, false, 20, {}, false, 0U,
                                                                        moved_file_seed);
            if (!queued)
                throw RpcError{-32001, "Unable to refresh files including the moved source: " + queued.error().message};
        }

        // A generic generated layout supersedes the legacy type-binding owner when both project to the same header.
        // Preserve old include edges long enough to admit their bounded fan-out, then discard only the obsolete
        // binding's outgoing snapshot; incoming include rows remain available to that coordinator.
        if (file.source_identity.kind == core::SourceFileIdentityKind::generated_layout) {
            const auto query = facade->query();
            const auto binding = query ? query->data_type_file_by_path(file.relative_path)
                                       : core::Result<std::optional<core::DataTypeFileBinding>>{
                                             std::unexpected(core::Error::make(
                                                 core::DiagnosticCode::resource_unavailable,
                                                 "Current type-file ownership is unavailable"))};
            if (!binding)
                throw RpcError{-32001, "Unable to check legacy type-file ownership after publication: " +
                                           binding.error().message};
            if (binding->has_value()) {
                const core::SourceFileIdentity legacy_identity{core::SourceFileIdentityKind::data_type_binding,
                                                               binding->value().id};
                if (legacy_identity != file.source_identity) {
                    const auto legacy_state = dependency_index->source_file_record(legacy_identity);
                    if (!legacy_state)
                        throw RpcError{-32001, "Unable to inspect a superseded type-file index row: " +
                                                   legacy_state.error().message};
                    if (legacy_state->has_value()) {
                        const std::vector<core::SourceFileIdentity> include_seed{legacy_identity};
                        const auto queued = facade->enqueue_decompilation_refresh({}, {}, false, 20, {}, false,
                                                                                  0U, include_seed);
                        if (!queued)
                            throw RpcError{-32001, "Unable to refresh source files including the prior type owner: " +
                                                       queued.error().message};
                        if (const auto removed = dependency_index->remove_source_file(legacy_identity); !removed)
                            throw RpcError{-32001, "Unable to retire the superseded type-file index row: " +
                                                       removed.error().message};
                    }
                }
            }
        }
        follow_up_span.result("complete");
        publication_span.result("published");
    }

    /// Removes one stale file generation without deleting a path that still has a current owner.
    /// @param identity Typed owner whose projection row no longer exists.
    /// @param span Telemetry span receiving the terminal removal result.
    /// @return Success after stale edges are removed, or a diagnostic if indexed state cannot be reconciled.
    [[nodiscard]] core::Result<void> remove_obsolete_source_file(const core::SourceFileIdentity& identity,
                                                                  telemetry::Span& span) const {
        const auto facade = context_.project_state.facade;
        const auto dependency_index = facade ? facade->dependency_index() : nullptr;
        if (!dependency_index)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "The source dependency index is unavailable"));
        const auto previous = dependency_index->source_file_record(identity);
        if (!previous)
            return std::unexpected(previous.error());
        if (previous->has_value()) {
            const std::filesystem::path relative_path{previous->value().relative_path};
            if (relative_path.is_absolute() || relative_path.has_root_name() || relative_path.has_root_directory() ||
                std::ranges::any_of(relative_path, [](const auto& component) {
                    return component == "." || component == "..";
                }))
                return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                         "Stale source-file index contains an unsafe output path"));
            const auto query = facade->query();
            const auto layout = query ? query->generated_source_file_by_path(previous->value().relative_path)
                                      : core::Result<std::optional<core::GeneratedSourceFile>>{
                                            std::unexpected(core::Error::make(
                                                core::DiagnosticCode::resource_unavailable,
                                                "The current generated-source layout is unavailable"))};
            if (!layout)
                return std::unexpected(layout.error());
            const auto binding = query->data_type_file_by_path(previous->value().relative_path);
            if (!binding)
                return std::unexpected(binding.error());
            if (!layout->has_value() && !binding->has_value()) {
                std::error_code error;
                const auto target = std::filesystem::path{context_.project_state.descriptor.rootPath} / "recode" /
                                    relative_path;
                static_cast<void>(std::filesystem::remove(target, error));
                if (error)
                    return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                             "Unable to remove an obsolete generated source file",
                                                             error.message()));
            }
        }
        if (const auto removed = dependency_index->remove_source_file(identity); !removed)
            return std::unexpected(removed.error());
        span.result("obsolete_file_removed");
        return {};
    }

    /// Resolves semantic and direct-include dependencies for legacy function writers that produce a final string.
    /// Materializer-owned paths use the richer canonical snapshots; this compatibility path is limited to one
    /// current function file and fetches both function dependencies and include owners in set-oriented batches.
    /// @param layout Current generated-source layout that owns the bytes.
    /// @param content Exact rendered bytes written to that layout.
    /// @param query Pinned project view used to resolve direct generated include owners.
    /// @param types Structured type descriptors represented by or referenced from this file.
    /// @param globals Structured global descriptors represented by this file.
    /// @param identity Optional legacy owner identity when this path has no generic generated-file layout.
    /// @param metadata Optional bounded project snapshot used to expand the selected types' reference closure.
    /// @return Complete source snapshot when native dependencies are complete, otherwise conservative coverage.
    [[nodiscard]] core::SourceMaterializedFile
    raw_source_file_snapshot(const core::GeneratedSourceFile& layout, std::string_view content,
                             const std::shared_ptr<const core::contracts::IProjectQuery>& query,
                             std::span<const core::DataTypeDescriptor> types = {},
                             std::span<const GeneratedGlobalSymbol> globals = {},
                             std::optional<core::SourceFileIdentity> identity = std::nullopt,
                             std::shared_ptr<const SourceProjectMetadata> metadata = {}) const {
        core::SourceMaterializedFile file;
        file.file_id = layout.id;
        file.source_identity = identity.value_or(
            core::SourceFileIdentity{core::SourceFileIdentityKind::generated_layout, layout.id});
        file.relative_path = layout.relative_path;
        file.file_kind = layout.kind;
        file.generation = std::max<std::uint64_t>(1U, source_version());
        file.project_revision = source_version();
        file.content = std::string{content};
        file.content_digest = "sha256:" + core::sha256_digest_hex(content);
        file.dependency_coverage = core::SourceDependencyCoverage::complete;
        std::vector<std::string> function_ids;
        std::set<core::SourceEntityDependency> semantic_dependencies;
        const auto add_namespace_dependency = [&](const core::NamespaceId& namespace_id) {
            if (!namespace_id.empty())
                semantic_dependencies.emplace(core::SourceDependencyEntityKind::namespace_id,
                                              namespace_id.value(), "");
        };
        for (const auto& member : layout.members) {
            switch (member.entity_kind) {
            case core::GeneratedSourceEntityKind::function:
                semantic_dependencies.emplace(core::SourceDependencyEntityKind::function, member.entity_id,
                                              member.role == core::GeneratedSourceEntityRole::definition ? "definition"
                                                                                                         : "declaration");
                function_ids.push_back(member.entity_id);
                break;
            case core::GeneratedSourceEntityKind::global:
                semantic_dependencies.emplace(core::SourceDependencyEntityKind::global_symbol, member.entity_id,
                                              "declaration");
                break;
            case core::GeneratedSourceEntityKind::data_type:
                semantic_dependencies.emplace(core::SourceDependencyEntityKind::data_type, member.entity_id,
                                              "declaration");
                break;
            }
        }
        std::vector<core::DataTypeDescriptor> type_closure;
        bool type_closure_complete{true};
        if (!types.empty()) {
            constexpr std::size_t maximum_type_closure{50'000U};
            std::unordered_map<std::string, const core::DataTypeDescriptor*> root_types_by_id;
            root_types_by_id.reserve(types.size());
            std::vector<std::string> pending_type_ids;
            pending_type_ids.reserve(types.size() * 2U);
            for (const auto& type : types) {
                root_types_by_id.emplace(type.id, std::addressof(type));
                if (!type.id.empty())
                    pending_type_ids.push_back(type.id);
            }
            std::unordered_set<std::string> visited_type_ids;
            visited_type_ids.reserve(std::min(maximum_type_closure, types.size() * 2U));
            while (!pending_type_ids.empty()) {
                auto type_id = std::move(pending_type_ids.back());
                pending_type_ids.pop_back();
                if (type_id.empty() || !visited_type_ids.emplace(type_id).second)
                    continue;
                if (type_closure.size() >= maximum_type_closure) {
                    type_closure_complete = false;
                    break;
                }
                const core::DataTypeDescriptor* descriptor{};
                if (const auto root = root_types_by_id.find(type_id); root != root_types_by_id.end())
                    descriptor = root->second;
                else if (metadata) {
                    if (const auto found = metadata->type_indices.find(type_id); found != metadata->type_indices.end())
                        descriptor = std::addressof(metadata->data_types[found->second]);
                }
                if (descriptor == nullptr) {
                    type_closure_complete = false;
                    continue;
                }
                type_closure.push_back(*descriptor);
                const auto enqueue_type = [&](std::string_view referenced_type_id) {
                    if (!referenced_type_id.empty())
                        pending_type_ids.emplace_back(referenced_type_id);
                };
                enqueue_type(descriptor->element_type);
                for (const auto& field : descriptor->fields)
                    enqueue_type(field.type_id);
                if (descriptor->function_signature) {
                    enqueue_type(descriptor->function_signature->return_type);
                    for (const auto& parameter : descriptor->function_signature->parameters)
                        enqueue_type(parameter.type_id);
                }
            }
        }
        const auto& dependency_types = type_closure.empty() ? types : std::span<const core::DataTypeDescriptor>{type_closure};
        if (!type_closure_complete && file.dependency_coverage == core::SourceDependencyCoverage::complete)
            file.dependency_coverage = core::SourceDependencyCoverage::partial;
        const auto add_semantic_dependency = [&](core::SourceDependencyEntityKind kind, std::string_view entity_id) {
            if (!entity_id.empty())
                semantic_dependencies.emplace(kind, std::string{entity_id}, "");
        };
        for (const auto& type : dependency_types) {
            add_namespace_dependency(type.namespace_id);
            add_semantic_dependency(core::SourceDependencyEntityKind::data_type, type.id);
            add_semantic_dependency(core::SourceDependencyEntityKind::data_type, type.element_type);
            for (const auto& field : type.fields) {
                add_semantic_dependency(core::SourceDependencyEntityKind::structure_field, field.id);
                add_semantic_dependency(core::SourceDependencyEntityKind::data_type, field.type_id);
            }
            for (const auto& value : type.enum_values)
                add_semantic_dependency(core::SourceDependencyEntityKind::enum_value, value.id);
            if (type.function_signature) {
                add_semantic_dependency(core::SourceDependencyEntityKind::data_type,
                                        type.function_signature->return_type);
                for (const auto& parameter : type.function_signature->parameters) {
                    add_semantic_dependency(core::SourceDependencyEntityKind::function_parameter, parameter.id);
                    add_semantic_dependency(core::SourceDependencyEntityKind::data_type, parameter.type_id);
                }
            }
        }
        for (const auto& global : globals) {
            add_namespace_dependency(global.namespace_id);
            add_semantic_dependency(core::SourceDependencyEntityKind::global_symbol, global.id);
            add_semantic_dependency(core::SourceDependencyEntityKind::data_type, global.type_id);
        }
        std::ranges::sort(function_ids);
        function_ids.erase(std::unique(function_ids.begin(), function_ids.end()), function_ids.end());
        if (!function_ids.empty()) {
            const auto facade = context_.project_state.facade;
            const auto dependency_index = facade ? facade->dependency_index() : nullptr;
            if (!dependency_index)
                file.dependency_coverage = core::SourceDependencyCoverage::unknown;
            else {
                constexpr std::size_t batch_size{500U};
                std::size_t loaded_count{};
                for (std::size_t offset{}; offset < function_ids.size(); offset += batch_size) {
                    const auto count = std::min(batch_size, function_ids.size() - offset);
                    const auto snapshots = dependency_index->query_source_function_dependencies(
                        std::span<const std::string>{function_ids}.subspan(offset, count));
                    if (!snapshots)
                        throw RpcError{-32001, "Unable to read dependencies for a rendered function file: " +
                                                   snapshots.error().message};
                    loaded_count += snapshots->size();
                    for (const auto& snapshot : *snapshots) {
                        if (snapshot.coverage == core::SourceDependencyCoverage::unknown)
                            file.dependency_coverage = core::SourceDependencyCoverage::unknown;
                        else if (snapshot.coverage == core::SourceDependencyCoverage::partial &&
                                 file.dependency_coverage == core::SourceDependencyCoverage::complete)
                            file.dependency_coverage = core::SourceDependencyCoverage::partial;
                        for (const auto& dependency : snapshot.dependencies)
                            semantic_dependencies.emplace(
                                static_cast<core::SourceDependencyEntityKind>(dependency.entity_kind),
                                dependency.entity_id, dependency.facet);
                    }
                }
                if (loaded_count != function_ids.size() &&
                    file.dependency_coverage == core::SourceDependencyCoverage::complete)
                    file.dependency_coverage = core::SourceDependencyCoverage::partial;
            }
        }
        file.dependencies.assign(semantic_dependencies.begin(), semantic_dependencies.end());

        std::set<std::string, std::less<>> include_paths;
        std::istringstream lines{file.content};
        std::string line;
        while (std::getline(lines, line)) {
            const auto first = line.find_first_not_of(" \t");
            if (first == std::string::npos || !std::string_view{line}.substr(first).starts_with("#include"))
                continue;
            const auto include = std::string_view{line}.substr(first);
            const auto quote_start = include.find('"');
            const auto quote_end = quote_start == std::string_view::npos ? std::string_view::npos
                                                                          : include.find('"', quote_start + 1U);
            if (quote_start == std::string_view::npos || quote_end == std::string_view::npos)
                continue;
            const std::filesystem::path path{
                include.substr(quote_start + 1U, quote_end - quote_start - 1U)};
            if (path.is_absolute() || path.has_root_name() || path.has_root_directory() ||
                std::ranges::any_of(path, [](const auto& component) { return component == "." || component == ".."; }))
                continue;
            include_paths.emplace(path.lexically_normal().generic_string());
        }
        std::unordered_map<std::string, core::SourceFileIdentity> owners_by_path;
        if (!include_paths.empty() && query) {
            std::vector<std::string> paths(include_paths.begin(), include_paths.end());
            constexpr std::size_t path_batch_size{core::contracts::maximum_generated_source_file_path_lookup_count};
            for (std::size_t offset{}; offset < paths.size(); offset += path_batch_size) {
                const auto count = std::min(path_batch_size, paths.size() - offset);
                const auto summaries = query->generated_source_file_summaries_by_path(
                    std::span<const std::string>{paths}.subspan(offset, count));
                if (!summaries)
                    throw RpcError{-32001, "Unable to resolve generated include owners: " + summaries.error().message};
                for (const auto& summary : *summaries)
                    owners_by_path.insert_or_assign(
                        std::filesystem::path{summary.relative_path}.generic_string(),
                        core::SourceFileIdentity{core::SourceFileIdentityKind::generated_layout, summary.id});
            }
        }
        std::vector<std::string> referenced_type_ids;
        for (const auto& dependency : file.dependencies)
            if (dependency.entity_kind == core::SourceDependencyEntityKind::data_type &&
                !dependency.entity_id.empty())
                referenced_type_ids.push_back(dependency.entity_id);
        std::ranges::sort(referenced_type_ids);
        referenced_type_ids.erase(std::unique(referenced_type_ids.begin(), referenced_type_ids.end()),
                                  referenced_type_ids.end());
        constexpr std::size_t type_batch_size{core::contracts::maximum_project_model_type_descriptor_lookup_count};
        for (std::size_t offset{}; query && offset < referenced_type_ids.size(); offset += type_batch_size) {
            const auto count = std::min(type_batch_size, referenced_type_ids.size() - offset);
            const auto memberships = query->data_type_file_paths_for_types(
                std::span<const std::string>{referenced_type_ids}.subspan(offset, count));
            if (!memberships)
                throw RpcError{-32001, "Unable to resolve included type-file owners: " + memberships.error().message};
            for (const auto& membership : *memberships)
                owners_by_path.try_emplace(
                    std::filesystem::path{membership.relative_path}.generic_string(),
                    core::SourceFileIdentity{core::SourceFileIdentityKind::data_type_binding, membership.file_id});
        }
        for (const auto& path : include_paths) {
            if (const auto owner = owners_by_path.find(path); owner != owners_by_path.end()) {
                file.included_source_files.push_back(owner->second);
            } else if (path.starts_with("functions/") || path.starts_with("globals/") || path.starts_with("types/")) {
                if (file.dependency_coverage == core::SourceDependencyCoverage::complete)
                    file.dependency_coverage = core::SourceDependencyCoverage::partial;
            }
        }
        std::ranges::sort(file.included_source_files);
        file.included_source_files.erase(std::unique(file.included_source_files.begin(),
                                                     file.included_source_files.end()),
                                         file.included_source_files.end());
        return file;
    }

    /// Publishes one legacy-rendered file after rebuilding its reverse semantic and include edges from bounded inputs.
    void publish_raw_source_file(const core::GeneratedSourceFile& layout, std::string_view content) const {
        const auto facade = context_.project_state.facade;
        const auto live_query = facade ? facade->query() : nullptr;
        const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
        if (!query)
            throw RpcError{-32001, "Unable to pin the rendered source file's dependency inputs."};
        publish_materialized_source_file(raw_source_file_snapshot(layout, content, query));
    }

    /// Routes a durable file task to the existing canonical renderer selected by its current member mix.
    /// @param file Current projected file layout loaded by typed owner identity.
    /// @return Success after the complete current source file and dependency snapshot have been published.
    void publish_current_generated_source_file(const core::GeneratedSourceFile& file,
                                               bool queue_missing_function_artifacts = true) const {
        telemetry::Span span{"source.file.regenerate", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        span.attribute("recode.source.file.kind", static_cast<std::int64_t>(file.kind));
        span.attribute("recode.source.file.member_count", static_cast<std::int64_t>(file.members.size()));
        span.attribute("recode.source.file.extension",
                       std::filesystem::path{file.relative_path}.extension().string());
        std::scoped_lock path_publication_lock{source_file_publication_lock_for(file.relative_path)};
        const auto has_kind = [&](core::GeneratedSourceEntityKind kind) {
            return std::ranges::any_of(file.members, [kind](const auto& member) {
                return member.entity_kind == kind;
            });
        };
        const bool has_functions = has_kind(core::GeneratedSourceEntityKind::function);
        const bool has_globals = has_kind(core::GeneratedSourceEntityKind::global);
        const bool has_types = has_kind(core::GeneratedSourceEntityKind::data_type);
        if (file.kind == core::GeneratedSourceFileKind::implementation) {
            publish_function_file_layout(file, std::nullopt, {}, nullptr, queue_missing_function_artifacts);
            span.result("implementation_published");
            return;
        }
        if (has_functions || (has_globals && has_types)) {
            static_cast<void>(publish_mixed_header_file_layout(file, std::nullopt, {}, true, nullptr,
                                                               queue_missing_function_artifacts));
            span.result("mixed_header_published");
            return;
        }
        if (has_globals || file.members.empty()) {
            static_cast<void>(publish_global_file_layout(file));
            span.result("global_header_published");
            return;
        }
        if (has_types) {
            static_cast<void>(publish_type_header(file.members.front().entity_id,
                                                  file.members.front().entity_id));
            span.result("type_header_published");
            return;
        }
        throw RpcError{-32602, "The selected generated source file has no supported declaration members."};
    }

    /// Resolves one function's current output paths and complete file layouts with bounded batched ownership and
    /// identity reads. The caller pins the project query and fences layout revisions before publication.
    [[nodiscard]] std::optional<std::vector<core::GeneratedSourceFile>>
    existing_function_file_layouts(const core::FunctionSnapshot& function,
                                   std::filesystem::path& source_relative,
                                   std::filesystem::path& header_relative,
                                   const std::shared_ptr<const core::contracts::IProjectQuery>& query) const {
        const auto default_source = source::GeneratedSourceRepository::function_source_relative_path(
            function, ".cpp", context_.query_state.project_function_count);
        const auto default_header = source::GeneratedSourceRepository::function_source_relative_path(
            function, ".h", context_.query_state.project_function_count);
        source_relative = default_source;
        header_relative = default_header;
        if (!query)
            return std::nullopt;
        const std::array members{
            core::GeneratedSourceFileMember{core::GeneratedSourceEntityKind::function,
                                            function.key.entity.value(),
                                            core::GeneratedSourceEntityRole::definition},
            core::GeneratedSourceFileMember{core::GeneratedSourceEntityKind::function,
                                            function.key.entity.value(),
                                            core::GeneratedSourceEntityRole::declaration}};
        const auto owners = query->generated_source_member_owners(members);
        if (!owners)
            throw RpcError{-32001, "Unable to resolve prepared function file ownership: " + owners.error().message};

        const auto owner_for = [&](const core::GeneratedSourceFileMember& member)
            -> const core::contracts::GeneratedSourceMemberOwner* {
            const auto found = std::ranges::find(*owners, member, &core::contracts::GeneratedSourceMemberOwner::member);
            return found == owners->end() ? nullptr : std::addressof(*found);
        };
        const auto* source_owner = owner_for(members[0]);
        const auto* header_owner = owner_for(members[1]);
        std::vector<std::string> file_ids;
        file_ids.reserve(2U);
        for (const auto* owner : {source_owner, header_owner}) {
            if (owner == nullptr)
                continue;
            if (owner->file_id.empty() || owner->relative_path.empty())
                throw RpcError{-32001, "Prepared function file ownership is missing its stable identity or path."};
            if (std::ranges::find(file_ids, owner->file_id) == file_ids.end())
                file_ids.push_back(owner->file_id);
        }
        const auto selected_files = query->generated_source_files_by_identity(file_ids);
        if (!selected_files)
            throw RpcError{-32001, "Unable to load prepared function file layouts: " + selected_files.error().message};
        if (selected_files->size() != file_ids.size())
            throw RpcError{-32001, "Prepared function file ownership points to a missing generated file."};

        const auto selected_file_for = [&](const core::contracts::GeneratedSourceMemberOwner* owner,
                                           const core::GeneratedSourceFileMember& member,
                                           core::GeneratedSourceFileKind expected_kind)
            -> const core::GeneratedSourceFile* {
            if (owner == nullptr)
                return nullptr;
            const auto found = std::ranges::find(*selected_files, owner->file_id, &core::GeneratedSourceFile::id);
            if (found == selected_files->end() || found->relative_path != owner->relative_path ||
                found->kind != expected_kind || std::ranges::find(found->members, member) == found->members.end())
                throw RpcError{-32602, "Prepared function file ownership is incompatible with its generated role."};
            return std::addressof(*found);
        };
        const auto* source_file = selected_file_for(source_owner, members[0],
                                                    core::GeneratedSourceFileKind::implementation);
        const auto* header_file = selected_file_for(header_owner, members[1], core::GeneratedSourceFileKind::header);
        const auto is_legacy_automatic_singleton = [&](const core::contracts::GeneratedSourceMemberOwner* owner,
                                                       const core::GeneratedSourceFile* file,
                                                       const core::GeneratedSourceFileMember& member,
                                                       std::string_view extension) {
            if (owner == nullptr || file == nullptr || context_.query_state.project_function_count >
                                                           source::GeneratedSourceRepository::
                                                               default_function_directory_member_limit)
                return false;
            const auto legacy_path =
                source::GeneratedSourceRepository::legacy_function_source_relative_path(function, extension)
                    .generic_string();
            return owner->file_id == "generated-source:" + legacy_path && owner->relative_path == legacy_path &&
                   file->members.size() == 1U && file->members.front() == member;
        };
        const bool source_legacy =
            is_legacy_automatic_singleton(source_owner, source_file, members[0], ".cpp");
        const bool header_legacy = is_legacy_automatic_singleton(header_owner, header_file, members[1], ".h");
        if (source_owner != nullptr)
            source_relative = source_legacy ? default_source : std::filesystem::path{source_owner->relative_path};
        if (header_owner != nullptr)
            header_relative = header_legacy ? default_header : std::filesystem::path{header_owner->relative_path};
        else if (source_owner != nullptr)
            header_relative.clear();

        // A missing definition file or an automatic legacy singleton needs the bounded layout-registration path.
        if (source_file == nullptr || source_legacy || (header_owner != nullptr && header_legacy))
            return std::nullopt;
        std::vector<core::GeneratedSourceFile> files;
        files.reserve(2U);
        files.push_back(*source_file);
        if (!header_relative.empty()) {
            if (header_file == nullptr)
                return std::nullopt;
            files.push_back(*header_file);
        }
        return files;
    }

    /// Bumped whenever source type layout rendering changes in a way that requires existing headers to be rewritten.
    static constexpr std::int64_t current_type_header_renderer_version{12};

    /// Hashes the type model and lightweight metadata for every generated header without reading file contents.
    /// @param generated_root Root directory containing the generated type headers.
    /// @param project_id Stable project identity for which the header set is being checked.
    /// @param source_version Project/source revision represented by the generated tree.
    /// @param bindings Ordered type-file records and their ordered member identities.
    /// @param types Ordered canonical type descriptors whose revisions determine rendered content.
    /// @return Fingerprint only when every expected header exists, is readonly, and has readable metadata.
    [[nodiscard]] static std::optional<std::uint64_t>
    type_header_tree_fingerprint(const std::filesystem::path& generated_root, std::string_view project_id,
                                 std::uint64_t source_version, std::span<const core::DataTypeFileBinding> bindings,
                                 std::span<const core::DataTypeDescriptor> types) {
        std::uint64_t fingerprint{14695981039346656037ULL};
        const auto mix_byte = [&fingerprint](unsigned char value) {
            fingerprint ^= value;
            fingerprint *= 1099511628211ULL;
        };
        const auto mix_text = [&mix_byte](std::string_view value) {
            for (const unsigned char character : value)
                mix_byte(character);
            mix_byte(0U);
        };
        const auto mix_number = [&mix_byte](std::uint64_t value) {
            for (unsigned int shift = 0U; shift < 64U; shift += 8U)
                mix_byte(static_cast<unsigned char>((value >> shift) & 0xFFU));
        };

        mix_text(project_id);
        mix_text(generated_root.generic_string());
        mix_number(source_version);
        mix_number(static_cast<std::uint64_t>(types.size()));
        std::unordered_set<std::string_view> renderable_type_ids;
        renderable_type_ids.reserve(types.size());
        for (const auto& type : types) {
            mix_text(type.id);
            mix_number(type.revision);
            // Pointer and array wrappers have no standalone generated declaration. The writer skips a binding
            // that contains only these rows, so the completeness check must apply the same eligibility rule.
            if (type.kind != core::DataTypeKind::pointer && type.kind != core::DataTypeKind::array)
                renderable_type_ids.insert(type.id);
        }
        mix_number(static_cast<std::uint64_t>(bindings.size()));
        for (const auto& binding : bindings) {
            mix_text(binding.id);
            mix_text(binding.relative_path);
            mix_number(binding.revision);
            mix_number(static_cast<std::uint64_t>(binding.type_ids.size()));
            for (const auto& type_id : binding.type_ids)
                mix_text(type_id);
            const bool has_renderable_type = std::ranges::any_of(
                binding.type_ids, [&](const auto& type_id) { return renderable_type_ids.contains(type_id); });
            if (!has_renderable_type)
                continue;

            std::error_code error;
            const std::filesystem::directory_entry entry{generated_root / binding.relative_path, error};
            if (error)
                return std::nullopt;
            const auto file_status = entry.status(error);
            if (error || !std::filesystem::is_regular_file(file_status))
                return std::nullopt;
            constexpr auto writable_permissions = std::filesystem::perms::owner_write |
                                                  std::filesystem::perms::group_write |
                                                  std::filesystem::perms::others_write;
            const auto permissions = file_status.permissions();
            if ((permissions & writable_permissions) != std::filesystem::perms::none)
                return std::nullopt;
            const auto file_size = entry.file_size(error);
            if (error)
                return std::nullopt;
            const auto modified_time = entry.last_write_time(error);
            if (error)
                return std::nullopt;
            mix_number(static_cast<std::uint64_t>(file_size));
            mix_number(static_cast<std::uint64_t>(modified_time.time_since_epoch().count()));
            mix_number(static_cast<std::uint64_t>(permissions));
        }
        return fingerprint;
    }

    /// Describes the generated header files on disk without loading their contents into memory.
    struct TypeHeaderInventorySignature final {
        /// Stable rolling hash of generated type/global header paths and filesystem metadata.
        std::uint64_t fingerprint{};
        /// Number of generated type headers plus the shared global header.
        std::size_t file_count{};
    };

    /// Builds a bounded-memory inventory signature for previously published generated headers.
    /// @param generated_root Project `recode/` directory containing `types/` and `globals/default.h`.
    /// @return Signature when the existing inventory is complete and readonly; otherwise no reusable inventory.
    [[nodiscard]] static std::optional<TypeHeaderInventorySignature>
    generated_type_header_inventory_signature(const std::filesystem::path& generated_root) {
        TypeHeaderInventorySignature result;
        result.fingerprint = 14695981039346656037ULL;
        const auto mix_byte = [&result](unsigned char value) {
            result.fingerprint ^= value;
            result.fingerprint *= 1099511628211ULL;
        };
        const auto mix_text = [&mix_byte](std::string_view value) {
            for (const unsigned char character : value)
                mix_byte(character);
            mix_byte(0U);
        };
        const auto mix_number = [&mix_byte](std::uint64_t value) {
            for (unsigned int shift = 0U; shift < 64U; shift += 8U)
                mix_byte(static_cast<unsigned char>((value >> shift) & 0xFFU));
        };
        mix_text(generated_root.generic_string());

        constexpr auto writable_permissions = std::filesystem::perms::owner_write |
                                              std::filesystem::perms::group_write |
                                              std::filesystem::perms::others_write;
        const auto add_file = [&](const std::filesystem::path& path) -> bool {
            std::error_code error;
            const auto status = std::filesystem::symlink_status(path, error);
            if (error || std::filesystem::is_symlink(status) || !std::filesystem::is_regular_file(status) ||
                (status.permissions() & writable_permissions) != std::filesystem::perms::none)
                return false;
            const auto file_size = std::filesystem::file_size(path, error);
            if (error)
                return false;
            const auto modified_time = std::filesystem::last_write_time(path, error);
            if (error)
                return false;
            const auto relative_path = path.lexically_relative(generated_root);
            if (relative_path.empty())
                return false;
            mix_text(relative_path.generic_string());
            mix_number(static_cast<std::uint64_t>(file_size));
            mix_number(static_cast<std::uint64_t>(modified_time.time_since_epoch().count()));
            mix_number(static_cast<std::uint64_t>(status.permissions()));
            ++result.file_count;
            return true;
        };

        const auto types_root = generated_root / "types";
        std::error_code directory_error;
        const bool types_exist = std::filesystem::exists(types_root, directory_error);
        if (directory_error)
            return std::nullopt;
        if (types_exist) {
            if (!std::filesystem::is_directory(types_root, directory_error) || directory_error)
                return std::nullopt;
            std::filesystem::recursive_directory_iterator iterator{
                types_root, std::filesystem::directory_options::skip_permission_denied, directory_error};
            if (directory_error)
                return std::nullopt;
            const std::filesystem::recursive_directory_iterator end;
            while (iterator != end) {
                const auto path = iterator->path();
                std::error_code status_error;
                const auto status = iterator->symlink_status(status_error);
                if (status_error)
                    return std::nullopt;
                if (std::filesystem::is_symlink(status)) {
                    if (std::filesystem::is_directory(status))
                        iterator.disable_recursion_pending();
                } else if (std::filesystem::is_regular_file(status) && path.extension() == ".h" && !add_file(path)) {
                    return std::nullopt;
                }
                iterator.increment(directory_error);
                if (directory_error)
                    return std::nullopt;
            }
        }
        if (!add_file(generated_root / source::GeneratedSourceRepository::global_header_relative_path()))
            return std::nullopt;
        return result;
    }

    /// Reuses a durable header inventory only when the renderer version, source revision, and files still match.
    /// @param project_root Absolute root of the project being opened.
    /// @param project_id Stable identity of the project owning the generated sources.
    /// @param source_version Canonical/source-overlay revision represented by the headers.
    /// @return Persisted model fingerprint when the file inventory is complete and unchanged.
    [[nodiscard]] static std::optional<std::uint64_t>
    reusable_type_header_fingerprint(const std::filesystem::path& project_root, std::string_view project_id,
                                     std::uint64_t source_version, std::uint32_t target_pointer_size,
                                     std::uint32_t target_wchar_size) {
        const auto marker_path = project_root / ".recode" / "runtime" / "generated-type-headers.json";
        std::error_code error;
        const auto marker_size = std::filesystem::file_size(marker_path, error);
        if (error || marker_size > 4U * 1024U * 1024U)
            return std::nullopt;
        std::ifstream marker_input(marker_path, std::ios::binary);
        if (!marker_input)
            return std::nullopt;
        const std::string contents{std::istreambuf_iterator<char>{marker_input}, std::istreambuf_iterator<char>{}};
        try {
            const auto marker = JsonValue::parse(contents);
            if (!marker.is_object())
                return std::nullopt;
            const auto* schema = marker.find("schemaVersion");
            const auto* stored_project = marker.find("projectId");
            const auto* stored_root = marker.find("projectRoot");
            const auto* stored_source_version = marker.find("sourceVersion");
            const auto* stored_renderer_version = marker.find("rendererVersion");
            const auto* stored_pointer_size = marker.find("targetPointerSize");
            const auto* stored_wchar_size = marker.find("targetWcharSize");
            const auto* stored_type_fingerprint = marker.find("typeHeaderFingerprint");
            const auto* stored_inventory_fingerprint = marker.find("inventoryFingerprint");
            const auto* stored_file_count = marker.find("fileCount");
            if (schema == nullptr || !schema->is_integer() || schema->integer() != 3 || stored_project == nullptr ||
                !stored_project->is_string() || stored_project->string() != project_id || stored_root == nullptr ||
                !stored_root->is_string() || stored_root->string() != project_root.generic_string() ||
                stored_source_version == nullptr || !stored_source_version->is_string() ||
                stored_source_version->string() != std::to_string(source_version) ||
                stored_renderer_version == nullptr || !stored_renderer_version->is_integer() ||
                stored_renderer_version->integer() != current_type_header_renderer_version ||
                stored_pointer_size == nullptr || !stored_pointer_size->is_integer() ||
                stored_pointer_size->integer() != target_pointer_size || stored_wchar_size == nullptr ||
                !stored_wchar_size->is_integer() || stored_wchar_size->integer() != target_wchar_size ||
                stored_type_fingerprint == nullptr || !stored_type_fingerprint->is_string() ||
                stored_inventory_fingerprint == nullptr || !stored_inventory_fingerprint->is_string() ||
                stored_file_count == nullptr || !stored_file_count->is_integer() || stored_file_count->integer() < 1)
                return std::nullopt;
            std::uint64_t expected_inventory_fingerprint{};
            std::uint64_t type_fingerprint{};
            const auto [inventory_end, inventory_error] = std::from_chars(
                stored_inventory_fingerprint->string().data(),
                stored_inventory_fingerprint->string().data() + stored_inventory_fingerprint->string().size(),
                expected_inventory_fingerprint);
            const auto [type_end, type_error] = std::from_chars(
                stored_type_fingerprint->string().data(),
                stored_type_fingerprint->string().data() + stored_type_fingerprint->string().size(), type_fingerprint);
            if (inventory_error != std::errc{} ||
                inventory_end !=
                    stored_inventory_fingerprint->string().data() + stored_inventory_fingerprint->string().size() ||
                type_error != std::errc{} ||
                type_end != stored_type_fingerprint->string().data() + stored_type_fingerprint->string().size())
                return std::nullopt;
            const auto inventory = generated_type_header_inventory_signature(project_root / "recode");
            if (!inventory || inventory->fingerprint != expected_inventory_fingerprint ||
                inventory->file_count != static_cast<std::size_t>(stored_file_count->integer()))
                return std::nullopt;
            return type_fingerprint;
        } catch (...) {
            return std::nullopt;
        }
    }

    /// Persists the current generated-header inventory after a successful full publication.
    /// @return Success when the small private manifest was written, false when the optional cache could not be stored.
    [[nodiscard]] static bool persist_type_header_manifest(const std::filesystem::path& project_root,
                                                           std::string_view project_id, std::uint64_t source_version,
                                                           std::uint64_t type_header_fingerprint,
                                                           const TypeHeaderInventorySignature& inventory,
                                                           std::uint32_t target_pointer_size,
                                                           std::uint32_t target_wchar_size) {
        const auto marker_path = project_root / ".recode" / "runtime" / "generated-type-headers.json";
        const auto marker = object({{"schemaVersion", std::int64_t{3}},
                                    {"projectId", std::string{project_id}},
                                    {"projectRoot", project_root.generic_string()},
                                    {"sourceVersion", std::to_string(source_version)},
                                    {"rendererVersion", current_type_header_renderer_version},
                                    {"targetPointerSize", static_cast<std::int64_t>(target_pointer_size)},
                                    {"targetWcharSize", static_cast<std::int64_t>(target_wchar_size)},
                                    {"typeHeaderFingerprint", std::to_string(type_header_fingerprint)},
                                    {"inventoryFingerprint", std::to_string(inventory.fingerprint)},
                                    {"fileCount", static_cast<std::int64_t>(inventory.file_count)}});
        try {
            std::error_code write_error;
            source::GeneratedSourceRepository::write_generated(marker_path, marker.stringify(), write_error);
            return !write_error;
        } catch (...) {
            return false;
        }
    }

    /// Returns a deterministic identity for all currently materialized global header shards.
    /// The directory is intentionally small because default shards are capped at 1000 declarations each.
    [[nodiscard]] static std::optional<std::pair<std::uint64_t, std::size_t>>
    generated_global_header_inventory_signature(const std::filesystem::path& generated_root) {
        const auto globals_root = generated_root / "globals";
        std::error_code error;
        if (!std::filesystem::is_directory(globals_root, error) || error)
            return std::nullopt;
        std::vector<std::tuple<std::string, std::uintmax_t, std::int64_t>> headers;
        for (std::filesystem::recursive_directory_iterator iterator{globals_root, error}, end;
             !error && iterator != end; iterator.increment(error)) {
            if (!iterator->is_regular_file(error) || error || iterator->path().extension() != ".h")
                continue;
            const auto status = iterator->symlink_status(error);
            if (error || std::filesystem::is_symlink(status))
                return std::nullopt;
            const auto size = iterator->file_size(error);
            if (error)
                return std::nullopt;
            const auto modified = iterator->last_write_time(error);
            if (error)
                return std::nullopt;
            headers.emplace_back(std::filesystem::relative(iterator->path(), generated_root, error).generic_string(),
                                 size, modified.time_since_epoch().count());
            if (error)
                return std::nullopt;
        }
        if (error || headers.empty())
            return std::nullopt;
        std::ranges::sort(headers);
        std::uint64_t fingerprint{14695981039346656037ULL};
        const auto append = [&](std::string_view value) {
            for (const auto byte : value) {
                fingerprint ^= static_cast<unsigned char>(byte);
                fingerprint *= 1099511628211ULL;
            }
            fingerprint ^= 0xffU;
            fingerprint *= 1099511628211ULL;
        };
        for (const auto& [path, size, modified] : headers) {
            append(path);
            append(std::to_string(size));
            append(std::to_string(modified));
        }
        return std::pair{fingerprint, headers.size()};
    }

    /// Reuses the global header shards only when their project revision and on-disk identity match the manifest.
    /// Generator schema advances independently of project source revisions so semantic rendering changes republish it.
    /// @param project_root Absolute root of the project owning the generated sources.
    /// @param project_id Stable project identity.
    /// @param source_version Canonical/source-overlay revision represented by the header.
    /// @return The generated declaration count when the header is current; otherwise no value.
    [[nodiscard]] static std::optional<std::size_t>
    reusable_global_header_manifest(const std::filesystem::path& project_root, std::string_view project_id,
                                    std::uint64_t source_version) {
        const auto marker_path = project_root / ".recode" / "runtime" / "generated-global-header.json";
        const auto header_path =
            project_root / "recode" / source::GeneratedSourceRepository::global_header_relative_path();
        std::error_code error;
        const auto header_status = std::filesystem::symlink_status(header_path, error);
        if (error || std::filesystem::is_symlink(header_status) || !std::filesystem::is_regular_file(header_status))
            return std::nullopt;
        const auto header_size = std::filesystem::file_size(header_path, error);
        if (error)
            return std::nullopt;
        const auto header_modified = std::filesystem::last_write_time(header_path, error);
        if (error)
            return std::nullopt;
        const auto inventory = generated_global_header_inventory_signature(project_root / "recode");
        if (!inventory)
            return std::nullopt;

        const auto marker_size = std::filesystem::file_size(marker_path, error);
        if (error || marker_size > 64U * 1024U)
            return std::nullopt;
        std::ifstream marker_input(marker_path, std::ios::binary);
        if (!marker_input)
            return std::nullopt;
        const std::string contents{std::istreambuf_iterator<char>{marker_input}, std::istreambuf_iterator<char>{}};
        try {
            const auto marker = JsonValue::parse(contents);
            if (!marker.is_object())
                return std::nullopt;
            const auto* schema = marker.find("schemaVersion");
            const auto* stored_project = marker.find("projectId");
            const auto* stored_root = marker.find("projectRoot");
            const auto* stored_source_version = marker.find("sourceVersion");
            const auto* stored_header_size = marker.find("headerSize");
            const auto* stored_header_modified = marker.find("headerModified");
            const auto* stored_global_count = marker.find("globalCount");
            const auto* stored_inventory_fingerprint = marker.find("inventoryFingerprint");
            const auto* stored_file_count = marker.find("fileCount");
            if (schema == nullptr || !schema->is_integer() ||
                schema->integer() != generated_global_header_manifest_schema_version || stored_project == nullptr ||
                !stored_project->is_string() || stored_project->string() != project_id || stored_root == nullptr ||
                !stored_root->is_string() || stored_root->string() != project_root.generic_string() ||
                stored_source_version == nullptr || !stored_source_version->is_string() ||
                stored_source_version->string() != std::to_string(source_version) || stored_header_size == nullptr ||
                !stored_header_size->is_string() || stored_header_size->string() != std::to_string(header_size) ||
                stored_header_modified == nullptr || !stored_header_modified->is_string() ||
                stored_header_modified->string() != std::to_string(header_modified.time_since_epoch().count()) ||
                stored_global_count == nullptr || !stored_global_count->is_integer() ||
                stored_global_count->integer() < 0 || stored_inventory_fingerprint == nullptr ||
                !stored_inventory_fingerprint->is_string() ||
                stored_inventory_fingerprint->string() != std::to_string(inventory->first) ||
                stored_file_count == nullptr || !stored_file_count->is_integer() ||
                stored_file_count->integer() != static_cast<std::int64_t>(inventory->second))
                return std::nullopt;
            return static_cast<std::size_t>(stored_global_count->integer());
        } catch (...) {
            return std::nullopt;
        }
    }

    /// Reuses generated headers when the durable file index proves their per-file publications completed.
    /// A targeted source edit can advance the file watermark without invalidating unrelated shared headers, so the
    /// aggregate manifest may be older than the latest indexed file revision. Pending publications still force repair.
    [[nodiscard]] static std::optional<std::uint64_t>
    reusable_type_header_fingerprint_from_source_index(const std::filesystem::path& project_root,
                                                       std::string_view project_id,
                                                       std::uint64_t latest_source_file_revision,
                                                       std::uint32_t target_pointer_size,
                                                       std::uint32_t target_wchar_size) {
        const auto marker_path = project_root / ".recode" / "runtime" / "generated-type-headers.json";
        std::error_code error;
        const auto marker_size = std::filesystem::file_size(marker_path, error);
        if (error || marker_size > 4U * 1024U * 1024U)
            return std::nullopt;
        std::ifstream marker_input(marker_path, std::ios::binary);
        if (!marker_input)
            return std::nullopt;
        const std::string contents{std::istreambuf_iterator<char>{marker_input}, std::istreambuf_iterator<char>{}};
        try {
            const auto marker = JsonValue::parse(contents);
            if (!marker.is_object())
                return std::nullopt;
            const auto* schema = marker.find("schemaVersion");
            const auto* stored_project = marker.find("projectId");
            const auto* stored_root = marker.find("projectRoot");
            const auto* stored_source_version = marker.find("sourceVersion");
            const auto* stored_renderer_version = marker.find("rendererVersion");
            const auto* stored_pointer_size = marker.find("targetPointerSize");
            const auto* stored_wchar_size = marker.find("targetWcharSize");
            const auto* stored_type_fingerprint = marker.find("typeHeaderFingerprint");
            const auto* stored_file_count = marker.find("fileCount");
            std::uint64_t marker_source_revision{};
            if (stored_source_version == nullptr || !stored_source_version->is_string())
                return std::nullopt;
            const auto [revision_end, revision_error] = std::from_chars(
                stored_source_version->string().data(),
                stored_source_version->string().data() + stored_source_version->string().size(),
                marker_source_revision);
            if (revision_error != std::errc{} ||
                revision_end != stored_source_version->string().data() + stored_source_version->string().size() ||
                marker_source_revision > latest_source_file_revision || schema == nullptr || !schema->is_integer() ||
                schema->integer() != 3 || stored_project == nullptr || !stored_project->is_string() ||
                stored_project->string() != project_id || stored_root == nullptr || !stored_root->is_string() ||
                stored_root->string() != project_root.generic_string() || stored_renderer_version == nullptr ||
                !stored_renderer_version->is_integer() ||
                stored_renderer_version->integer() != current_type_header_renderer_version ||
                stored_pointer_size == nullptr || !stored_pointer_size->is_integer() ||
                stored_pointer_size->integer() != target_pointer_size || stored_wchar_size == nullptr ||
                !stored_wchar_size->is_integer() || stored_wchar_size->integer() != target_wchar_size ||
                stored_type_fingerprint == nullptr || !stored_type_fingerprint->is_string() ||
                stored_file_count == nullptr || !stored_file_count->is_integer() || stored_file_count->integer() < 1)
                return std::nullopt;
            std::uint64_t type_fingerprint{};
            const auto [fingerprint_end, fingerprint_error] = std::from_chars(
                stored_type_fingerprint->string().data(),
                stored_type_fingerprint->string().data() + stored_type_fingerprint->string().size(), type_fingerprint);
            if (fingerprint_error != std::errc{} ||
                fingerprint_end !=
                    stored_type_fingerprint->string().data() + stored_type_fingerprint->string().size())
                return std::nullopt;
            return type_fingerprint;
        } catch (...) {
            return std::nullopt;
        }
    }

    /// Reuses global headers from the durable source-file ledger without enumerating every shard on disk.
    /// The aggregate marker is a lower-bound publication watermark because later renames update only their own shard.
    [[nodiscard]] static std::optional<std::size_t>
    reusable_global_header_manifest_from_source_index(const std::filesystem::path& project_root,
                                                      std::string_view project_id,
                                                      std::uint64_t latest_source_file_revision) {
        const auto marker_path = project_root / ".recode" / "runtime" / "generated-global-header.json";
        const auto header_path =
            project_root / "recode" / source::GeneratedSourceRepository::global_header_relative_path();
        std::error_code error;
        const auto header_status = std::filesystem::symlink_status(header_path, error);
        if (error || std::filesystem::is_symlink(header_status) || !std::filesystem::is_regular_file(header_status))
            return std::nullopt;
        const auto marker_size = std::filesystem::file_size(marker_path, error);
        if (error || marker_size > 64U * 1024U)
            return std::nullopt;
        std::ifstream marker_input(marker_path, std::ios::binary);
        if (!marker_input)
            return std::nullopt;
        const std::string contents{std::istreambuf_iterator<char>{marker_input}, std::istreambuf_iterator<char>{}};
        try {
            const auto marker = JsonValue::parse(contents);
            if (!marker.is_object())
                return std::nullopt;
            const auto* schema = marker.find("schemaVersion");
            const auto* stored_project = marker.find("projectId");
            const auto* stored_root = marker.find("projectRoot");
            const auto* stored_source_version = marker.find("sourceVersion");
            const auto* stored_global_count = marker.find("globalCount");
            std::uint64_t marker_source_revision{};
            if (stored_source_version == nullptr || !stored_source_version->is_string())
                return std::nullopt;
            const auto [revision_end, revision_error] = std::from_chars(
                stored_source_version->string().data(),
                stored_source_version->string().data() + stored_source_version->string().size(),
                marker_source_revision);
            if (revision_error != std::errc{} ||
                revision_end != stored_source_version->string().data() + stored_source_version->string().size() ||
                marker_source_revision > latest_source_file_revision || schema == nullptr || !schema->is_integer() ||
                schema->integer() != generated_global_header_manifest_schema_version || stored_project == nullptr ||
                !stored_project->is_string() || stored_project->string() != project_id || stored_root == nullptr ||
                !stored_root->is_string() || stored_root->string() != project_root.generic_string() ||
                stored_global_count == nullptr || !stored_global_count->is_integer() ||
                stored_global_count->integer() < 0)
                return std::nullopt;
            return static_cast<std::size_t>(stored_global_count->integer());
        } catch (...) {
            return std::nullopt;
        }
    }

    /// Persists the source revision and filesystem identity for a successfully written global header.
    /// @return True when the optional manifest was stored successfully.
    [[nodiscard]] static bool persist_global_header_manifest(const std::filesystem::path& project_root,
                                                             std::string_view project_id, std::uint64_t source_version,
                                                             std::size_t global_count) {
        const auto marker_path = project_root / ".recode" / "runtime" / "generated-global-header.json";
        const auto header_path =
            project_root / "recode" / source::GeneratedSourceRepository::global_header_relative_path();
        std::error_code error;
        const auto header_size = std::filesystem::file_size(header_path, error);
        if (error)
            return false;
        const auto header_modified = std::filesystem::last_write_time(header_path, error);
        if (error)
            return false;
        const auto inventory = generated_global_header_inventory_signature(project_root / "recode");
        if (!inventory)
            return false;
        const auto marker = object({{"schemaVersion", generated_global_header_manifest_schema_version},
                                    {"projectId", std::string{project_id}},
                                    {"projectRoot", project_root.generic_string()},
                                    {"sourceVersion", std::to_string(source_version)},
                                    {"headerSize", std::to_string(header_size)},
                                    {"headerModified", std::to_string(header_modified.time_since_epoch().count())},
                                    {"inventoryFingerprint", std::to_string(inventory->first)},
                                    {"fileCount", static_cast<std::int64_t>(inventory->second)},
                                    {"globalCount", static_cast<std::int64_t>(global_count)}});
        try {
            std::error_code write_error;
            source::GeneratedSourceRepository::write_generated(marker_path, marker.stringify(), write_error);
            return !write_error;
        } catch (...) {
            return false;
        }
    }

    /// Converts a required JSON string member to a stable invalid-parameter diagnostic.
    /// @param value JSON object from which the required string field is read.
    /// @param key Required non-empty string member name.
    /// @return The validated string value owned by the input JSON object.
    /// @throws RpcError When the member is missing, not a string, or empty.
    [[nodiscard]] static std::string required_string(const JsonValue& value, std::string_view key) {
        const auto* member = value.find(key);
        if (member == nullptr || !member->is_string() || member->string().empty())
            throw RpcError{-32602, "Missing or invalid parameter: " + std::string(key)};
        return member->string();
    }

    /// Replaces one canonical function snapshot through the backend model owner.
    /// @param function_id Stable identity of the function whose canonical source facts changed.
    void invoke_refresh_function_snapshot(std::string_view function_id) {
        context_.refresh_function_snapshot(function_id);
    }

    /// Selects the newest canonical model query used by standalone source and type resolution operations.
    /// @return Current live facade query, or the backend's last query when no facade is available.
    /// Request handlers that need a stable multi-step view pass their local pin directly to nested helpers.
    [[nodiscard]] std::shared_ptr<const core::contracts::IProjectQuery> type_lookup_query() const {
        const auto& pinned_query = context_.query_state.project_query;
        if (pinned_query) {
            if (!context_.project_state.facade)
                return pinned_query;
            const auto live_query = context_.project_state.facade->query();
            if (!live_query || live_query->current_revision() != pinned_query->current_revision())
                return live_query;
            return pinned_query;
        }
        return context_.project_state.facade ? context_.project_state.facade->query() : nullptr;
    }

    /// Returns an empty legacy path map. Live namespace names are resolved from NamespaceId on bounded entity reads;
    /// paths are mutable labels and cannot safely serve as identity or rename keys.
    [[nodiscard]] core::Result<std::shared_ptr<const core::NamespacePathMappingIndex>>
    namespace_path_mapping_index(std::shared_ptr<const core::contracts::IProjectQuery> query) const {
        static_cast<void>(query);
        static const auto empty = std::make_shared<const core::NamespacePathMappingIndex>();
        return empty;
    }

    /// Resolves snapshot namespace names from their stable IDs before bounded source materialization.
    /// The renderer receives only per-file inputs, so it cannot query the namespace catalog on its own.
    void apply_current_namespace_paths(
        core::SourceMaterializationInput& input,
        const std::shared_ptr<const core::contracts::IProjectQuery>& query) const {
        if (!query)
            return;
        std::vector<core::NamespaceId> namespace_ids;
        namespace_ids.reserve(input.types.size() + input.functions.size() + input.globals.size());
        std::unordered_set<core::NamespaceId> seen;
        seen.reserve(namespace_ids.capacity());
        const auto collect = [&namespace_ids, &seen](const auto& rows) {
            for (const auto& row : rows)
                if (!row.namespace_id.empty() && seen.emplace(row.namespace_id).second)
                    namespace_ids.push_back(row.namespace_id);
        };
        collect(input.types);
        collect(input.functions);
        collect(input.globals);
        std::unordered_map<core::NamespaceId, std::string> current_paths;
        current_paths.reserve(namespace_ids.size());
        constexpr std::size_t batch_size{400U};
        for (std::size_t offset{}; offset < namespace_ids.size(); offset += batch_size) {
            const auto count = std::min(batch_size, namespace_ids.size() - offset);
            const auto mappings = query->namespace_paths_by_identity_checked(
                std::span<const core::NamespaceId>{namespace_ids}.subspan(offset, count));
            if (!mappings)
                throw RpcError{-32001, "Unable to resolve source namespace identities: " + mappings.error().message};
            for (const auto& mapping : *mappings)
                current_paths.insert_or_assign(mapping.namespace_id, mapping.current_path);
        }
        const auto apply = [&current_paths](auto& rows) {
            for (auto& row : rows)
                if (const auto path = current_paths.find(row.namespace_id); path != current_paths.end())
                    row.namespace_name = path->second;
        };
        apply(input.types);
        apply(input.functions);
        apply(input.globals);
    }

    /// Reads one durable entity timestamp while keeping project query ownership in BackendService.
    /// @param id Stable canonical entity identity whose last-modified timestamp is requested.
    /// @return Durable timestamp, or zero for legacy/non-projected entities as defined by the backend callback.
    [[nodiscard]] std::uint64_t invoke_entity_last_modified(std::string_view id) const {
        return context_.entity_last_modified(id);
    }

    /// Request-scoped backend state and callbacks; only the service object persists beyond an individual RPC call.
    BackendSourceRpcContext context_;
    /// Protects replacement and construction of the one revision-keyed source metadata snapshot.
    mutable std::mutex source_project_metadata_mutex_;
    /// Reuses immutable source metadata while its approximate heap estimate stays within the cache budget.
    mutable std::shared_ptr<const SourceProjectMetadata> source_project_metadata_cache_;
    /// Allows bounded report workers to recover different function signatures without racing this shared memo table.
    mutable std::mutex recovered_function_signatures_mutex_;

private:
    struct MaterializedTypeDeclarationCache final {
        std::string path;
        std::uintmax_t size{};
        std::filesystem::file_time_type modified;
        std::unordered_set<std::string> declared_type_ids;
    };

    /// Restores visibility for materialized type declarations and aligns a requested layout's members with its
    /// actual generated-source marker order. The scan is file-local, streamed, and capped; it never walks the project.
    /// One metadata-keyed file summary avoids rescanning a header for repeated type-declaration queries.
    void include_materialized_type_declarations(const std::filesystem::path& header_path,
                                                std::unordered_map<std::string, bool>& declarations,
                                                core::GeneratedSourceFile* layout = nullptr) const {
        constexpr std::uintmax_t maximum_header_bytes{16U * 1024U * 1024U};
        constexpr std::uintmax_t maximum_layout_order_scan_bytes{64U * 1024U * 1024U};
        constexpr std::size_t maximum_cached_declarations{50'000U};
        constexpr std::size_t maximum_layout_order_members{200'000U};
        const bool layout_order_requested = layout != nullptr && !layout->members.empty();
        if (layout_order_requested && layout->members.size() > maximum_layout_order_members)
            throw RpcError{-32001, "Generated source layout exceeds the 200,000-member ordering limit"};
        const bool needs_type_scan =
            std::ranges::any_of(declarations, [](const auto& entry) { return !entry.second; });
        const bool needs_layout_order = layout_order_requested;
        if (!needs_type_scan && !needs_layout_order)
            return;
        std::error_code error;
        const auto size = std::filesystem::file_size(header_path, error);
        if (error)
            return;
        if (needs_layout_order && size > maximum_layout_order_scan_bytes)
            throw RpcError{-32001, "Generated source file exceeds the 64 MiB layout ordering limit"};
        if (!needs_layout_order && size > maximum_header_bytes)
            return;
        const auto modified = std::filesystem::last_write_time(header_path, error);
        if (error)
            return;
        const auto normalized_path = std::filesystem::absolute(header_path, error).lexically_normal().generic_string();
        if (error)
            return;
        bool declarations_cached{};
        {
            std::scoped_lock lock{materialized_type_declaration_cache_mutex_};
            if (materialized_type_declaration_cache_ && materialized_type_declaration_cache_->path == normalized_path &&
                materialized_type_declaration_cache_->size == size &&
                materialized_type_declaration_cache_->modified == modified) {
                for (auto& [type_id, has_declaration] : declarations)
                    if (!has_declaration && materialized_type_declaration_cache_->declared_type_ids.contains(type_id))
                        has_declaration = true;
                declarations_cached = true;
            }
        }
        const bool needs_type_scan_after_cache =
            needs_type_scan && !declarations_cached && size <= maximum_header_bytes;
        const bool needs_order_scan = needs_layout_order;
        if (!needs_type_scan_after_cache && !needs_order_scan)
            return;
        std::ifstream input{header_path, std::ios::binary};
        if (!input)
            return;

        constexpr std::string_view start_marker{"// <recode-type id=\""};
        constexpr std::string_view end_marker{"// </recode-type>"};
        constexpr std::string_view global_marker{"// <recode-global id=\""};
        constexpr std::string_view function_marker{"// <recode-function id=\""};
        std::unordered_set<std::string> declared_type_ids;
        if (needs_type_scan_after_cache)
            declared_type_ids.reserve(std::min<std::size_t>(declarations.size(), 4096U));

        struct MemberIdentityView final {
            core::GeneratedSourceEntityKind entity_kind;
            core::GeneratedSourceEntityRole role;
            std::string_view entity_id;
        };
        const auto member_identity_hash = [](const MemberIdentityView& identity) {
            auto value = std::hash<std::string_view>{}(identity.entity_id);
            value ^= static_cast<std::size_t>(identity.entity_kind) + 0x9e3779b9U + (value << 6U) + (value >> 2U);
            value ^= static_cast<std::size_t>(identity.role) + 0x9e3779b9U + (value << 6U) + (value >> 2U);
            return value;
        };
        const auto member_identity_equal = [](const MemberIdentityView& left, const MemberIdentityView& right) {
            return left.entity_kind == right.entity_kind && left.role == right.role &&
                   left.entity_id == right.entity_id;
        };
        std::unordered_map<MemberIdentityView, std::size_t, decltype(member_identity_hash),
                           decltype(member_identity_equal)>
            member_indices{0U, member_identity_hash, member_identity_equal};
        std::vector<std::size_t> source_ordinals;
        if (needs_order_scan) {
            member_indices.reserve(layout->members.size());
            for (std::size_t index{}; index < layout->members.size(); ++index) {
                const auto& member = layout->members[index];
                member_indices.emplace(
                    MemberIdentityView{member.entity_kind, member.role, member.entity_id}, index);
            }
            source_ordinals.assign(layout->members.size(), std::numeric_limits<std::size_t>::max());
        }
        std::size_t source_marker_ordinal{};
        std::size_t matched_layout_members{};
        bool cacheable = true;
        std::string active_type_id;
        bool has_declaration{};
        const auto commit_active_type = [&] {
            if (needs_type_scan_after_cache && !active_type_id.empty() && has_declaration) {
                const auto found = declarations.find(active_type_id);
                if (found != declarations.end()) {
                    found->second = true;
                    if (declared_type_ids.size() < maximum_cached_declarations)
                        declared_type_ids.emplace(found->first);
                    else
                        cacheable = false;
                }
            }
            active_type_id.clear();
            has_declaration = false;
        };
        const auto record_layout_member_marker = [&](std::string_view line) {
            if (!needs_order_scan)
                return;
            const auto record_marker = [&](std::string_view prefix,
                                           core::GeneratedSourceEntityKind entity_kind,
                                           core::GeneratedSourceEntityRole role) {
                const auto marker = line.find(prefix);
                if (marker == std::string_view::npos)
                    return false;
                const auto id_start = marker + prefix.size();
                const auto id_end = line.find('"', id_start);
                if (id_end == std::string_view::npos || id_end - id_start > 4096U)
                    return true;
                const MemberIdentityView identity{entity_kind, role, line.substr(id_start, id_end - id_start)};
                if (const auto member = member_indices.find(identity); member != member_indices.end()) {
                    auto& source_ordinal = source_ordinals[member->second];
                    if (source_ordinal == std::numeric_limits<std::size_t>::max()) {
                        source_ordinal = source_marker_ordinal;
                        ++matched_layout_members;
                    }
                }
                ++source_marker_ordinal;
                return true;
            };
            if (record_marker(start_marker, core::GeneratedSourceEntityKind::data_type,
                              core::GeneratedSourceEntityRole::declaration) ||
                record_marker(global_marker, core::GeneratedSourceEntityKind::global,
                              core::GeneratedSourceEntityRole::declaration))
                return;
            static_cast<void>(record_marker(
                function_marker, core::GeneratedSourceEntityKind::function,
                layout->kind == core::GeneratedSourceFileKind::header ? core::GeneratedSourceEntityRole::declaration
                                                                      : core::GeneratedSourceEntityRole::definition));
        };
        std::string line;
        while (std::getline(input, line)) {
            record_layout_member_marker(line);
            if (needs_order_scan && !needs_type_scan_after_cache &&
                matched_layout_members == layout->members.size())
                break;
            if (!needs_type_scan_after_cache)
                continue;
            if (const auto marker = line.find(start_marker); marker != std::string::npos) {
                commit_active_type();
                const auto id_start = marker + start_marker.size();
                const auto id_end = line.find('\"', id_start);
                if (id_end != std::string::npos && id_end - id_start <= 4096U) {
                    const auto candidate = declarations.find(line.substr(id_start, id_end - id_start));
                    if (candidate != declarations.end() && !candidate->second)
                        active_type_id = candidate->first;
                }
                continue;
            }
            if (line.find(end_marker) != std::string::npos) {
                commit_active_type();
                continue;
            }
            if (active_type_id.empty())
                continue;
            const auto first = line.find_first_not_of(" \t\r");
            if (first == std::string::npos)
                continue;
            const std::string_view body{line.data() + first, line.size() - first};
            // Generated type marker blocks contain comments and preprocessor guards around one C++ declaration.
            // A non-comment, non-directive line proves that this ID is actually represented in the file.
            if (!body.starts_with("//") && !body.starts_with("#"))
                has_declaration = true;
        }
        if (needs_order_scan && input.bad())
            throw RpcError{-32001, "Unable to read generated source markers to order the file layout"};
        commit_active_type();
        if (needs_type_scan_after_cache && cacheable) {
            std::scoped_lock lock{materialized_type_declaration_cache_mutex_};
            materialized_type_declaration_cache_ =
                MaterializedTypeDeclarationCache{normalized_path, size, modified, std::move(declared_type_ids)};
        }
        if (needs_order_scan && matched_layout_members != 0U && !input.bad()) {
            std::vector<std::size_t> ordered_indices(layout->members.size());
            for (std::size_t index{}; index < ordered_indices.size(); ++index)
                ordered_indices[index] = index;
            std::ranges::stable_sort(ordered_indices, [&](std::size_t left, std::size_t right) {
                return source_ordinals[left] < source_ordinals[right];
            });
            std::vector<core::GeneratedSourceFileMember> ordered_members;
            ordered_members.reserve(layout->members.size());
            for (const auto index : ordered_indices)
                ordered_members.push_back(std::move(layout->members[index]));
            layout->members = std::move(ordered_members);
        }
    }

    /// Retains one exact header's declaration IDs, bounded by the 16 MiB scan and 50,000-member layout limits.
    mutable std::mutex materialized_type_declaration_cache_mutex_;
    mutable std::optional<MaterializedTypeDeclarationCache> materialized_type_declaration_cache_;

    /// Adds legacy type-file members that are still rendered at the same physical path as a generic layout file.
    /// Generic file records may own only the entities that were moved or edited after migration, while the legacy
    /// type binding still contributes additional declarations to the header. The layout must expose both sets.
    [[nodiscard]] static core::Result<void>
    merge_legacy_type_file_members(const std::shared_ptr<const core::contracts::IProjectQuery>& query,
                                   core::GeneratedSourceFile& file) {
        if (!query || file.kind != core::GeneratedSourceFileKind::header)
            return {};
        const auto legacy = query->data_type_file_by_path(file.relative_path);
        if (!legacy) {
            if (legacy.error().code == core::DiagnosticCode::unsupported)
                return {};
            return std::unexpected(legacy.error());
        }
        if (!*legacy)
            return {};

        constexpr std::size_t maximum_layout_member_count{50'000U};
        if (file.members.size() > maximum_layout_member_count)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Generated-source layout exceeds its member-count bound"));
        std::unordered_set<std::string> existing_type_ids;
        existing_type_ids.reserve(file.members.size());
        for (const auto& member : file.members)
            if (member.entity_kind == core::GeneratedSourceEntityKind::data_type &&
                member.role == core::GeneratedSourceEntityRole::declaration)
                existing_type_ids.emplace(member.entity_id);
        const auto& binding = legacy->value();
        const auto additional_capacity =
            std::min(maximum_layout_member_count - file.members.size(), binding.type_ids.size());
        file.members.reserve(file.members.size() + additional_capacity);
        for (const auto& type_id : binding.type_ids) {
            if (type_id.empty())
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Legacy type-file layout contains an empty type identity"));
            if (!existing_type_ids.emplace(type_id).second)
                continue;
            if (file.members.size() == maximum_layout_member_count)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Generated-source layout exceeds its member-count bound"));
            file.members.push_back(
                {core::GeneratedSourceEntityKind::data_type, type_id, core::GeneratedSourceEntityRole::declaration});
        }
        return {};
    }

    /// Invalidates cached default.h files when declaration or source dependency-index semantics change.
    static constexpr std::int64_t generated_global_header_manifest_schema_version = 12;

    /// Approximate maximum process-local heap estimate retained for the reusable source metadata snapshot.
    // One shared revision snapshot avoids repeating large, serialized source metadata preparation across queue
    // workers. The GTA5 catalog is estimated at about 196 MiB; the fixed 256 MiB ceiling admits that one snapshot
    // while keeping retained source metadata bounded independently from project size.
    static constexpr std::size_t source_project_metadata_cache_budget_bytes = 256U * 1024U * 1024U;

    /// Detects session-local source edits that make a stored generated-text presentation stale for this function.
    /// @param function_id Stable identity whose scoped overlays determine whether native builder inputs are needed.
    /// @return True when any function-local or global rename/type override must be applied before file publication.
    [[nodiscard]] bool has_process_local_source_overlays(std::string_view function_id) const {
        const std::string function_prefix = std::string{function_id} + ".";
        const auto has_scoped_overlay = [&](const auto& values, std::string_view prefix) {
            return std::ranges::any_of(values, [&](const auto& value) { return value.first.starts_with(prefix); });
        };
        return context_.source_state.function_renames.contains(std::string{function_id}) ||
               has_scoped_overlay(context_.source_state.variable_renames, function_prefix) ||
               // These name maps are populated while building ordinary artifacts and are caches of discovered
               // native names. User renames are recorded in variable_renames, so treating these caches as edits
               // needlessly rebuilds every durable presentation after the first source-tree publication.
               has_scoped_overlay(context_.source_state.local_type_overrides, function_prefix + "local.") ||
               has_scoped_overlay(context_.source_state.local_variable_type_bindings, function_prefix + "local.") ||
               context_.source_state.local_type_signature_overrides.contains(std::string{function_id}) ||
               !context_.source_state.global_renames.empty() || !context_.source_state.global_type_overrides.empty();
    }

    /// Adds estimated heap usage without allowing byte-counter wraparound to make an oversized snapshot cacheable.
    /// @param current Bytes already counted for this revision's copied metadata.
    /// @param additional Bytes attributed to the next stored value.
    /// @return Saturated total suitable for the cache-budget comparison.
    [[nodiscard]] static std::size_t add_estimated_bytes(std::size_t current, std::size_t additional) {
        const auto maximum = std::numeric_limits<std::size_t>::max();
        return additional > maximum - current ? maximum : current + additional;
    }

    /// Estimates descriptor-owned heap storage, including nested fields, enum members, and function parameters.
    /// @param type Descriptor copied from one pinned project revision.
    /// @return Conservative retained-byte estimate used only to enforce the metadata cache budget.
    [[nodiscard]] static std::size_t estimate_data_type_bytes(const core::DataTypeDescriptor& type) {
        std::size_t bytes = sizeof(type);
        const auto add_string = [&bytes](const std::string& value) {
            bytes = add_estimated_bytes(bytes, value.capacity() + 1U);
        };
        add_string(type.id);
        add_string(type.path);
        add_string(type.name);
        add_string(type.source_name);
        add_string(type.namespace_name);
        add_string(type.element_type);
        add_string(type.declaration);
        add_string(type.comment);
        add_string(type.file_id);
        bytes = add_estimated_bytes(bytes, type.fields.capacity() * sizeof(core::DataTypeField));
        for (const auto& field : type.fields) {
            add_string(field.id);
            add_string(field.name);
            add_string(field.type_id);
            add_string(field.comment);
        }
        bytes = add_estimated_bytes(bytes, type.enum_values.capacity() * sizeof(core::DataTypeEnumValue));
        for (const auto& value : type.enum_values) {
            add_string(value.id);
            add_string(value.name);
            add_string(value.comment);
        }
        if (type.function_signature) {
            const auto& signature = *type.function_signature;
            bytes = add_estimated_bytes(bytes, sizeof(signature));
            add_string(signature.return_type);
            add_string(signature.calling_convention);
            add_string(signature.return_storage);
            bytes = add_estimated_bytes(bytes, signature.parameters.capacity() * sizeof(core::DataTypeParameter));
            for (const auto& parameter : signature.parameters) {
                add_string(parameter.id);
                add_string(parameter.name);
                add_string(parameter.type_id);
                add_string(parameter.storage);
                add_string(parameter.comment);
            }
        }
        if (type.source_archive)
            add_string(*type.source_archive);
        return bytes;
    }

    /// Estimates the small set of strings and optional IDs retained for one typed global data symbol.
    /// @param symbol Address-backed typed data symbol selected from a bounded SQLite enumeration page.
    /// @return Conservative heap estimate for this cached symbol value.
    [[nodiscard]] static std::size_t estimate_symbol_bytes(const core::Symbol& symbol) {
        std::size_t bytes = sizeof(symbol);
        bytes = add_estimated_bytes(bytes, symbol.id.value().capacity() + 1U);
        bytes = add_estimated_bytes(bytes, symbol.external_identity.capacity() + 1U);
        bytes = add_estimated_bytes(bytes, symbol.name.capacity() + 1U);
        bytes = add_estimated_bytes(bytes, symbol.namespace_name.capacity() + 1U);
        if (symbol.data_type)
            bytes = add_estimated_bytes(bytes, symbol.data_type->value().capacity() + 1U);
        return bytes;
    }

    /// Estimates the copied strings and ordered type identities retained for one generated type-file binding.
    /// @param binding Revision-pinned file-to-type relationship copied from the project projection.
    /// @return Conservative heap charge used to keep the reusable source snapshot within its byte budget.
    [[nodiscard]] static std::size_t estimate_type_file_binding_bytes(const core::DataTypeFileBinding& binding) {
        std::size_t bytes = sizeof(binding);
        bytes = add_estimated_bytes(bytes, binding.id.capacity() + 1U);
        bytes = add_estimated_bytes(bytes, binding.relative_path.capacity() + 1U);
        bytes = add_estimated_bytes(bytes, binding.type_ids.capacity() * sizeof(std::string));
        for (const auto& type_id : binding.type_ids)
            bytes = add_estimated_bytes(bytes, type_id.capacity() + 1U);
        return bytes;
    }

    /// Removes whitespace from a source type spelling so native declarators match canonical project names.
    /// @param spelling C or C++ type spelling emitted by generated source.
    /// @return Compact spelling used as the prototype-recovery lookup key.
    [[nodiscard]] static std::string normalize_source_type_spelling(std::string_view spelling) {
        std::string normalized;
        normalized.reserve(spelling.size());
        for (const auto character : spelling)
            if (!std::isspace(static_cast<unsigned char>(character)))
                normalized.push_back(character);
        return normalized;
    }

    /// Returns source-generation descriptors only when the current revision is already retained in the bounded cache.
    /// @param query Pinned project query whose revision is compared to the cached snapshot.
    /// @return Matching immutable source metadata, or no value without triggering a catalog read.
    [[nodiscard]] std::shared_ptr<const SourceProjectMetadata>
    cached_source_project_metadata(const std::shared_ptr<const core::contracts::IProjectQuery>& query) const {
        if (!query)
            return {};
        const auto project_id = context_.project_state.descriptor.id;
        const auto project_root = context_.project_state.descriptor.rootPath;
        const auto symbol_family_revision =
            query->project_model_family_revision(core::contracts::ProjectModelFamily::symbols);
        const auto type_family_revision =
            query->project_model_family_revision(core::contracts::ProjectModelFamily::types);
        if (!symbol_family_revision || !type_family_revision)
            return {};
        const auto project_metadata_epoch =
            context_.source_state.project_metadata_epoch.load(std::memory_order_acquire);
        const std::scoped_lock cache_lock{source_project_metadata_mutex_};
        if (source_project_metadata_cache_ && source_project_metadata_cache_->project_id == project_id &&
            source_project_metadata_cache_->project_root == project_root &&
            source_project_metadata_cache_->symbol_family_revision == *symbol_family_revision &&
            source_project_metadata_cache_->type_family_revision == *type_family_revision &&
            source_project_metadata_cache_->project_metadata_epoch == project_metadata_epoch)
            return source_project_metadata_cache_;
        return {};
    }

    /// Loads source-generation descriptors once per pinned revision and reuses them within an estimated heap budget.
    /// @param query Pinned project query whose revision and event snapshot stay stable for this read.
    /// @param build_global_symbol_intervals Build the project-wide address interval index used by source maps.
    /// @param build_source_type_spellings Build the type-name index used by native prototype fallback.
    /// @return Immutable copied metadata, shared across builds only when its estimated heap fits the budget.
    /// @throws RpcError when any metadata page is incomplete, has the wrong row family, or cannot be read.
    [[nodiscard]] std::shared_ptr<const SourceProjectMetadata>
    source_project_metadata(const std::shared_ptr<const core::contracts::IProjectQuery>& query,
                            bool build_global_symbol_intervals = true, bool build_source_type_spellings = true,
                            std::string_view project_id_override = {}, std::string_view project_root_override = {},
                            bool load_global_data_symbols = true, bool load_all_data_types = true) const {
        telemetry::Span span{"source.project_metadata.snapshot", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        if (!query) {
            const auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "Project source metadata requires a pinned project query");
            span.fail(error, "missing_query");
            throw RpcError{-32001, error.message};
        }
        const auto project_id =
            project_id_override.empty() ? context_.project_state.descriptor.id : std::string{project_id_override};
        const auto project_root = project_root_override.empty() ? context_.project_state.descriptor.rootPath
                                                                : std::string{project_root_override};
        const bool include_global_data_symbols = load_global_data_symbols || build_global_symbol_intervals;
        const auto revision = query->current_revision().value;
        const auto project_metadata_epoch =
            context_.source_state.project_metadata_epoch.load(std::memory_order_acquire);
        const auto symbol_family_revision =
            query->project_model_family_revision(core::contracts::ProjectModelFamily::symbols);
        const auto type_family_revision =
            query->project_model_family_revision(core::contracts::ProjectModelFamily::types);
        if (!symbol_family_revision || !type_family_revision) {
            const auto& error = !symbol_family_revision ? symbol_family_revision.error() : type_family_revision.error();
            span.fail(error, "read_metadata_family_revision");
            throw RpcError{-32001, "Unable to read source metadata family watermarks: " + error.message};
        }
        span.attribute("recode.projection.revision", static_cast<std::int64_t>(revision));
        span.attribute("recode.source.metadata.build_global_symbol_intervals", build_global_symbol_intervals);
        span.attribute("recode.source.metadata.build_source_type_spellings", build_source_type_spellings);
        span.attribute("recode.source.metadata.load_global_data_symbols", include_global_data_symbols);
        // A single construction lock prevents the two source workers from replaying identical SQLite pages on a cold
        // cache. The pinned query itself is short-lived and is never stored in the process-local cache.
        const auto cache_lock_started = std::chrono::steady_clock::now();
        std::unique_lock cache_lock{source_project_metadata_mutex_};
        span.attribute(
            "recode.source.metadata.cache_lock_wait_us",
            std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - cache_lock_started)
                .count());
        if (source_project_metadata_cache_ && source_project_metadata_cache_->project_id == project_id &&
            source_project_metadata_cache_->project_root == project_root &&
            source_project_metadata_cache_->symbol_family_revision == *symbol_family_revision &&
            source_project_metadata_cache_->type_family_revision == *type_family_revision &&
            source_project_metadata_cache_->project_metadata_epoch == project_metadata_epoch &&
            (!build_global_symbol_intervals || source_project_metadata_cache_->global_symbol_intervals_indexed) &&
            (!include_global_data_symbols || source_project_metadata_cache_->global_data_symbols_loaded) &&
            (!include_global_data_symbols || source_project_metadata_cache_->string_global_address_lookup_attempted) &&
            (!load_all_data_types || source_project_metadata_cache_->all_data_types_loaded) &&
            (!build_source_type_spellings || source_project_metadata_cache_->source_type_spellings_indexed)) {
            span.attribute("recode.source.metadata.cache_hit", true);
            span.attribute("recode.source.metadata.type_count",
                           static_cast<std::int64_t>(source_project_metadata_cache_->data_types.size()));
            span.attribute("recode.source.metadata.global_data_count",
                           static_cast<std::int64_t>(source_project_metadata_cache_->global_data_symbols.size()));
            span.attribute("recode.source.metadata.type_file_count",
                           static_cast<std::int64_t>(source_project_metadata_cache_->data_type_files.size()));
            span.attribute("recode.source.metadata.string_global_address_count",
                           static_cast<std::int64_t>(source_project_metadata_cache_->string_global_addresses.size()));
            span.result("cache_hit");
            return source_project_metadata_cache_;
        }

        source_project_metadata_cache_.reset();
        auto metadata = std::make_shared<SourceProjectMetadata>();
        metadata->project_id = project_id;
        metadata->project_root = project_root;
        metadata->revision = revision;
        metadata->symbol_family_revision = *symbol_family_revision;
        metadata->type_family_revision = *type_family_revision;
        metadata->project_metadata_epoch = project_metadata_epoch;
        metadata->estimated_bytes = sizeof(SourceProjectMetadata) + project_id.capacity() + project_root.capacity();
        metadata->global_symbol_intervals_indexed = build_global_symbol_intervals && include_global_data_symbols;
        metadata->global_data_symbols_loaded = include_global_data_symbols;
        metadata->all_data_types_loaded = load_all_data_types;
        metadata->source_type_spellings_indexed = build_source_type_spellings;
        using EnumerationKind = core::contracts::ProjectModelEnumerationKind;
        constexpr auto page_size = core::contracts::maximum_project_model_enumeration_page_size;
        const auto append_pages = [&]<typename Row>(EnumerationKind kind, std::vector<Row>& destination,
                                                    auto&& include_row, auto&& estimate_row) -> core::Result<void> {
            std::size_t offset{};
            std::optional<std::size_t> expected_total;
            while (!expected_total || offset < *expected_total) {
                auto page = query->project_model_enumeration_page({kind}, offset, page_size);
                if (!page)
                    return std::unexpected(page.error());
                if (const auto valid = core::contracts::validate_project_model_enumeration_page(
                        *page, kind, offset, page_size, expected_total);
                    !valid)
                    return std::unexpected(valid.error());
                auto* rows = std::get_if<std::vector<Row>>(&page->rows);
                if (rows == nullptr)
                    return std::unexpected(
                        core::Error::make(core::DiagnosticCode::event_corrupt,
                                          "Source metadata page returned a different project-model row family"));
                expected_total = page->total_count;
                // Filter each short page before moving it into the snapshot so the complete symbol catalog is never
                // accumulated in memory by this cache loader.
                for (auto& row : *rows) {
                    if (!include_row(row))
                        continue;
                    metadata->estimated_bytes = add_estimated_bytes(metadata->estimated_bytes, estimate_row(row));
                    destination.push_back(std::move(row));
                }
                offset += rows->size();
            }
            return {};
        };
        const auto no_filter = [](const auto&) { return true; };
        const auto type_estimate = [](const auto& type) { return estimate_data_type_bytes(type); };
        auto stage_started = std::chrono::steady_clock::now();
        if (load_all_data_types) {
            if (const auto loaded =
                    append_pages(EnumerationKind::data_types, metadata->data_types, no_filter, type_estimate);
                !loaded) {
                span.fail(loaded.error(), "read_data_types");
                throw RpcError{-32001, "Unable to read source data types: " + loaded.error().message};
            }
        }
        span.attribute(
            "recode.source.metadata.types_load_elapsed_us",
            std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - stage_started)
                .count());
        const auto global_data_symbol = [](const core::Symbol& symbol) {
            // Keep address-backed data symbols even when analysis could not infer a type. They still need a stable
            // generated-file owner so Global Search, source navigation, and the global editor work for every global.
            return symbol.kind == core::SymbolKind::data && symbol.address.has_value() && !symbol.name.empty();
        };
        const auto symbol_estimate = [](const auto& symbol) { return estimate_symbol_bytes(symbol); };
        stage_started = std::chrono::steady_clock::now();
        constexpr auto classification_page_size =
            core::contracts::maximum_project_model_symbol_classification_page_size;
        std::size_t global_data_symbols_examined{};
        std::size_t global_data_symbol_pages{};
        bool classification_pages_supported = true;
        if (include_global_data_symbols) {
            // Read only the indexed `data` classifications. Enumerating the complete symbol catalog here would
            // also hydrate hundreds of thousands of function/import/label rows just to build default.h.
            constexpr std::array data_symbol_sources{core::SymbolSource::default_name, core::SymbolSource::import,
                                                     core::SymbolSource::pdb,          core::SymbolSource::analysis,
                                                     core::SymbolSource::user,         core::SymbolSource::fid};
            for (const auto source : data_symbol_sources) {
                std::size_t offset{};
                std::optional<std::size_t> expected_total;
                while (!expected_total || offset < *expected_total) {
                    auto page = query->project_symbol_classification_page(core::SymbolKind::data, source, offset,
                                                                          classification_page_size);
                    if (!page) {
                        if (page.error().code == core::DiagnosticCode::unsupported) {
                            classification_pages_supported = false;
                            break;
                        }
                        span.fail(page.error(), "read_global_data_symbol_classification_page");
                        throw RpcError{-32001, "Unable to read global data symbols: " + page.error().message};
                    }
                    if (const auto valid = core::contracts::validate_project_model_enumeration_page(
                            *page, EnumerationKind::symbols, offset, classification_page_size, expected_total,
                            classification_page_size);
                        !valid) {
                        span.fail(valid.error(), "validate_global_data_symbol_classification_page");
                        throw RpcError{-32001, "Invalid global data symbol page: " + valid.error().message};
                    }
                    auto* rows = std::get_if<std::vector<core::Symbol>>(&page->rows);
                    if (rows == nullptr) {
                        const auto error =
                            core::Error::make(core::DiagnosticCode::event_corrupt,
                                              "Global data symbol page returned a different project-model row family");
                        span.fail(error, "validate_global_data_symbol_row_family");
                        throw RpcError{-32001, error.message};
                    }
                    expected_total = page->total_count;
                    ++global_data_symbol_pages;
                    global_data_symbols_examined += rows->size();
                    for (auto& symbol : *rows) {
                        if (!global_data_symbol(symbol))
                            continue;
                        metadata->estimated_bytes =
                            add_estimated_bytes(metadata->estimated_bytes, symbol_estimate(symbol));
                        metadata->global_data_symbols.push_back(std::move(symbol));
                    }
                    offset += rows->size();
                }
                if (!classification_pages_supported)
                    break;
            }
            if (!classification_pages_supported) {
                // Preserve compatibility for non-SQLite query providers that have not implemented classification
                // paging. The production SQLite projection implements it and never takes this full-catalog path.
                metadata->global_data_symbols.clear();
                global_data_symbols_examined = 0U;
                global_data_symbol_pages = 0U;
                if (const auto loaded = append_pages(EnumerationKind::symbols, metadata->global_data_symbols,
                                                     global_data_symbol, symbol_estimate);
                    !loaded) {
                    span.fail(loaded.error(), "read_global_data_symbols");
                    throw RpcError{-32001, "Unable to read global data symbols: " + loaded.error().message};
                }
            }
        }
        span.attribute("recode.source.metadata.global_data_symbols_examined",
                       static_cast<std::int64_t>(global_data_symbols_examined));
        span.attribute("recode.source.metadata.global_data_symbol_page_count",
                       static_cast<std::int64_t>(global_data_symbol_pages));
        span.attribute("recode.source.metadata.global_data_symbol_query_mode",
                       !include_global_data_symbols     ? "skipped"
                       : classification_pages_supported ? "indexed_data_classification"
                                                        : "compatibility_full_symbol_enumeration");
        span.attribute(
            "recode.source.metadata.global_data_load_elapsed_us",
            std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - stage_started)
                .count());
        stage_started = std::chrono::steady_clock::now();
        std::size_t string_address_query_batches{};
        bool string_address_lookup_supported = true;
        if (include_global_data_symbols) {
            constexpr auto address_batch_size = core::contracts::maximum_listing_query_page_size;
            for (std::size_t offset{}; offset < metadata->global_data_symbols.size(); offset += address_batch_size) {
                std::vector<core::Address> addresses;
                addresses.reserve(std::min(address_batch_size, metadata->global_data_symbols.size() - offset));
                const auto page_end = std::min(metadata->global_data_symbols.size(), offset + address_batch_size);
                for (std::size_t index = offset; index < page_end; ++index)
                    if (metadata->global_data_symbols[index].address)
                        addresses.push_back(*metadata->global_data_symbols[index].address);
                if (addresses.empty())
                    continue;

                auto roots = query->data_objects_starting_at(addresses, true);
                if (!roots) {
                    if (roots.error().code == core::DiagnosticCode::unsupported) {
                        // Do not guess from a synthesized symbol name when a provider cannot expose string facts.
                        string_address_lookup_supported = false;
                        break;
                    }
                    span.fail(roots.error(), "read_string_global_data_roots");
                    throw RpcError{-32001, "Unable to read string global data objects: " + roots.error().message};
                }
                ++string_address_query_batches;
                for (const auto& data_object : *roots)
                    if (data_object.string_value)
                        metadata->string_global_addresses.emplace(data_object.range.start.space.name(),
                                                                  data_object.range.start.offset);
            }
        }
        metadata->string_global_address_lookup_attempted = include_global_data_symbols;
        span.attribute("recode.source.metadata.string_global_address_count",
                       static_cast<std::int64_t>(metadata->string_global_addresses.size()));
        span.attribute("recode.source.metadata.string_global_address_query_batches",
                       static_cast<std::int64_t>(string_address_query_batches));
        span.attribute("recode.source.metadata.string_global_address_query_mode",
                       !include_global_data_symbols      ? "skipped"
                       : string_address_lookup_supported ? "indexed_address_batches"
                                                         : "unsupported_unfiltered_fallback");
        span.attribute(
            "recode.source.metadata.string_global_address_lookup_elapsed_us",
            std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - stage_started)
                .count());
        const auto type_file_estimate = [](const auto& binding) { return estimate_type_file_binding_bytes(binding); };
        stage_started = std::chrono::steady_clock::now();
        if (load_all_data_types) {
            if (const auto loaded = append_pages(EnumerationKind::data_type_files, metadata->data_type_files, no_filter,
                                                 type_file_estimate);
                !loaded) {
                span.fail(loaded.error(), "read_type_file_bindings");
                throw RpcError{-32001, "Unable to read source type-file bindings: " + loaded.error().message};
            }
        } else {
            telemetry::Span closure_span{"source.project_metadata.global_type_dependencies",
                                         telemetry::current_operation_id(), telemetry::SpanKind::internal, "source"};
            std::vector<std::string> pending_type_ids;
            pending_type_ids.reserve(metadata->global_data_symbols.size());
            for (const auto& symbol : metadata->global_data_symbols)
                if (symbol.data_type)
                    pending_type_ids.push_back(symbol.data_type->value());

            std::unordered_set<std::string> visited_type_ids;
            visited_type_ids.reserve(std::min<std::size_t>(pending_type_ids.size() * 2U, 131072U));
            std::size_t descriptor_query_count{};
            constexpr std::size_t descriptor_batch_size{256U};
            while (!pending_type_ids.empty()) {
                std::vector<std::string> batch;
                batch.reserve(descriptor_batch_size);
                while (!pending_type_ids.empty() && batch.size() < descriptor_batch_size) {
                    auto type_id = std::move(pending_type_ids.back());
                    pending_type_ids.pop_back();
                    if (!type_id.empty() && visited_type_ids.emplace(type_id).second)
                        batch.push_back(std::move(type_id));
                }
                if (batch.empty())
                    continue;

                auto selected_types = query->data_types_by_identity_checked(batch);
                std::vector<core::DataTypeDescriptor> compatibility_types;
                if (!selected_types && selected_types.error().code == core::DiagnosticCode::unsupported) {
                    compatibility_types.reserve(batch.size());
                    for (const auto& type_id : batch)
                        if (auto type = query->data_type(type_id))
                            compatibility_types.push_back(std::move(*type));
                } else if (!selected_types) {
                    closure_span.fail(selected_types.error(), "read_global_dependency_types");
                    throw RpcError{-32001, "Unable to read global dependency types: " + selected_types.error().message};
                }
                ++descriptor_query_count;
                auto& descriptors = selected_types ? *selected_types : compatibility_types;
                std::unordered_set<std::string> requested_ids(batch.begin(), batch.end());
                for (auto& type : descriptors) {
                    if (!requested_ids.contains(type.id) ||
                        !metadata->type_indices.try_emplace(type.id, metadata->data_types.size()).second) {
                        const auto error = core::Error::make(
                            core::DiagnosticCode::event_corrupt,
                            "Batched global type lookup returned an unexpected or duplicate identity");
                        closure_span.fail(error, "validate_global_dependency_type_identity");
                        throw RpcError{-32001, error.message};
                    }
                    metadata->estimated_bytes = add_estimated_bytes(metadata->estimated_bytes, type_estimate(type));
                    metadata->estimated_bytes =
                        add_estimated_bytes(metadata->estimated_bytes, type.id.capacity() + 64U);
                    if (!type.element_type.empty())
                        pending_type_ids.push_back(type.element_type);
                    for (const auto& field : type.fields)
                        pending_type_ids.push_back(field.type_id);
                    if (type.function_signature) {
                        if (!type.function_signature->return_type.empty())
                            pending_type_ids.push_back(type.function_signature->return_type);
                        for (const auto& parameter : type.function_signature->parameters)
                            pending_type_ids.push_back(parameter.type_id);
                    }
                    metadata->data_types.push_back(std::move(type));
                }
            }

            // Resolve only the generated headers reachable from global declarations. The renderer needs the
            // primitive binding plus the selected type-to-header paths, not every type-file event in the project.
            std::map<std::string, core::DataTypeFileBinding> bindings_by_path;
            auto primitive_binding = query->data_type_file("type-file.primitives");
            if (primitive_binding && *primitive_binding) {
                auto binding = std::move(**primitive_binding);
                bindings_by_path.emplace(binding.relative_path, std::move(binding));
            } else if (!primitive_binding && primitive_binding.error().code == core::DiagnosticCode::unsupported) {
                for (auto& binding : query->data_type_files())
                    if (binding.id == "type-file.primitives") {
                        bindings_by_path.emplace(binding.relative_path, std::move(binding));
                        break;
                    }
            } else if (!primitive_binding) {
                closure_span.fail(primitive_binding.error(), "read_primitive_type_file_binding");
                throw RpcError{-32001,
                               "Unable to read the primitive type header: " + primitive_binding.error().message};
            }

            std::vector<std::string> emitted_dependency_ids;
            std::vector<std::string> dependency_stack;
            dependency_stack.reserve(metadata->global_data_symbols.size());
            for (const auto& symbol : metadata->global_data_symbols)
                if (symbol.data_type)
                    dependency_stack.push_back(symbol.data_type->value());
            std::unordered_set<std::string> emitted_type_ids;
            emitted_type_ids.reserve(metadata->type_indices.size());
            while (!dependency_stack.empty()) {
                auto type_id = std::move(dependency_stack.back());
                dependency_stack.pop_back();
                if (type_id.empty() || !emitted_type_ids.emplace(type_id).second)
                    continue;
                const auto found = metadata->type_indices.find(type_id);
                if (found == metadata->type_indices.end())
                    continue;
                const auto& type = metadata->data_types[found->second];
                if (type.kind == core::DataTypeKind::pointer || type.kind == core::DataTypeKind::array) {
                    if (!type.element_type.empty())
                        dependency_stack.push_back(type.element_type);
                    continue;
                }
                emitted_dependency_ids.push_back(type.id);
                if (!type.element_type.empty())
                    dependency_stack.push_back(type.element_type);
                for (const auto& field : type.fields)
                    dependency_stack.push_back(field.type_id);
                if (type.function_signature) {
                    if (!type.function_signature->return_type.empty())
                        dependency_stack.push_back(type.function_signature->return_type);
                    for (const auto& parameter : type.function_signature->parameters)
                        dependency_stack.push_back(parameter.type_id);
                }
            }

            for (std::size_t offset{}; offset < emitted_dependency_ids.size();
                 offset += core::contracts::maximum_project_model_type_file_path_lookup_count) {
                const auto count = std::min(core::contracts::maximum_project_model_type_file_path_lookup_count,
                                            emitted_dependency_ids.size() - offset);
                auto memberships = query->data_type_file_paths_for_types(
                    std::span<const std::string>{emitted_dependency_ids}.subspan(offset, count));
                if (!memberships) {
                    if (memberships.error().code == core::DiagnosticCode::unsupported) {
                        bindings_by_path.clear();
                        for (auto& binding : query->data_type_files())
                            bindings_by_path.emplace(binding.relative_path, std::move(binding));
                        break;
                    }
                    closure_span.fail(memberships.error(), "read_global_dependency_file_paths");
                    throw RpcError{-32001, "Unable to resolve global type headers: " + memberships.error().message};
                }
                for (const auto& membership : *memberships) {
                    auto& binding = bindings_by_path[membership.relative_path];
                    binding.id = membership.file_id;
                    if (binding.relative_path.empty())
                        binding.relative_path = membership.relative_path;
                    binding.type_ids.push_back(membership.type_id);
                }
            }
            metadata->data_type_files.reserve(bindings_by_path.size());
            for (auto& [unused_path, binding] : bindings_by_path) {
                static_cast<void>(unused_path);
                metadata->estimated_bytes = add_estimated_bytes(metadata->estimated_bytes, type_file_estimate(binding));
                metadata->data_type_files.push_back(std::move(binding));
            }
            closure_span.attribute("recode.source.metadata.global_type_descriptor_count",
                                   static_cast<std::int64_t>(metadata->data_types.size()));
            closure_span.attribute("recode.source.metadata.global_type_descriptor_query_count",
                                   static_cast<std::int64_t>(descriptor_query_count));
            closure_span.attribute("recode.source.metadata.global_type_file_binding_count",
                                   static_cast<std::int64_t>(metadata->data_type_files.size()));
            closure_span.attribute("recode.source.metadata.global_type_file_dependency_count",
                                   static_cast<std::int64_t>(emitted_dependency_ids.size()));
            closure_span.result("selected_global_type_closure_loaded");
        }
        span.attribute(
            "recode.source.metadata.type_file_load_elapsed_us",
            std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - stage_started)
                .count());
        stage_started = std::chrono::steady_clock::now();
        metadata->type_indices.reserve(metadata->data_types.size());
        for (std::size_t index = 0; index < metadata->data_types.size(); ++index)
            if (metadata->type_indices.try_emplace(metadata->data_types[index].id, index).second)
                metadata->estimated_bytes =
                    add_estimated_bytes(metadata->estimated_bytes, metadata->data_types[index].id.capacity() + 64U);
        metadata->host_safe_source_type_names_by_id = TypeRendering::index_source_type_names(metadata->data_types);
        for (const auto& [type_id, source_name] : metadata->host_safe_source_type_names_by_id)
            metadata->estimated_bytes =
                add_estimated_bytes(metadata->estimated_bytes, type_id.capacity() + source_name.capacity() + 64U);
        span.attribute(
            "recode.source.metadata.type_index_build_elapsed_us",
            std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - stage_started)
                .count());
        if (build_global_symbol_intervals) {
            stage_started = std::chrono::steady_clock::now();
            for (std::size_t symbol_index = 0; symbol_index < metadata->global_data_symbols.size(); ++symbol_index) {
                const auto& symbol = metadata->global_data_symbols[symbol_index];
                if (!symbol.address || !symbol.data_type)
                    continue;
                const auto type = metadata->type_indices.find(symbol.data_type->value());
                if (type == metadata->type_indices.end() || metadata->data_types[type->second].size == 0U)
                    continue;
                auto& intervals = metadata->global_symbol_intervals[symbol.address->space.name()];
                intervals.symbol_indices.push_back(symbol_index);
            }
            for (auto& [space, intervals] : metadata->global_symbol_intervals) {
                std::ranges::sort(intervals.symbol_indices, [&](std::size_t left, std::size_t right) {
                    const auto& left_symbol = metadata->global_data_symbols[left];
                    const auto& right_symbol = metadata->global_data_symbols[right];
                    return std::tie(left_symbol.address->offset, left_symbol.name, left_symbol.id.value()) <
                           std::tie(right_symbol.address->offset, right_symbol.name, right_symbol.id.value());
                });
                std::uint64_t prefix_maximum{};
                intervals.prefix_last_addresses.reserve(intervals.symbol_indices.size());
                for (const auto symbol_index : intervals.symbol_indices) {
                    const auto& symbol = metadata->global_data_symbols[symbol_index];
                    const auto type = metadata->type_indices.find(symbol.data_type->value());
                    const auto size = metadata->data_types[type->second].size;
                    const auto start = symbol.address->offset;
                    const auto delta = static_cast<std::uint64_t>(size) - 1U;
                    const auto last = delta > std::numeric_limits<std::uint64_t>::max() - start
                                          ? std::numeric_limits<std::uint64_t>::max()
                                          : start + delta;
                    prefix_maximum = std::max(prefix_maximum, last);
                    intervals.prefix_last_addresses.push_back(prefix_maximum);
                }
                metadata->estimated_bytes =
                    add_estimated_bytes(metadata->estimated_bytes,
                                        space.capacity() + intervals.symbol_indices.capacity() * sizeof(std::size_t) +
                                            intervals.prefix_last_addresses.capacity() * sizeof(std::uint64_t) + 96U);
            }
            span.attribute(
                "recode.source.metadata.global_intervals_build_elapsed_us",
                std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - stage_started)
                    .count());
        }
        metadata->estimated_bytes = add_estimated_bytes(
            metadata->estimated_bytes,
            (metadata->data_types.capacity() - metadata->data_types.size()) * sizeof(core::DataTypeDescriptor) +
                (metadata->global_data_symbols.capacity() - metadata->global_data_symbols.size()) *
                    sizeof(core::Symbol) +
                (metadata->data_type_files.capacity() - metadata->data_type_files.size()) *
                    sizeof(core::DataTypeFileBinding) +
                metadata->global_symbol_intervals.size() * 96U);
        for (const auto& [space, address] : metadata->string_global_addresses) {
            static_cast<void>(address);
            metadata->estimated_bytes =
                add_estimated_bytes(metadata->estimated_bytes, space.capacity() + sizeof(std::uint64_t) + 96U);
        }
        // Prototype fallback runs only when analysis has no signature. Precompute its canonical spelling map once
        // per revision so it does not enumerate all type pages for every signature-less function.
        const auto resolve_descriptor = [metadata](std::string_view id) -> std::optional<core::DataTypeDescriptor> {
            const auto found = metadata->type_indices.find(id);
            if (found == metadata->type_indices.end())
                return std::nullopt;
            return metadata->data_types[found->second];
        };
        if (build_source_type_spellings) {
            stage_started = std::chrono::steady_clock::now();
            std::map<std::string, std::string, std::less<>> resolved_spellings;
            for (const auto& type : metadata->data_types) {
                const auto spelling = TypeRendering::source_spelling(type.id, resolve_descriptor, resolved_spellings);
                const auto key = normalize_source_type_spelling(spelling);
                metadata->type_ids_by_source_spelling.try_emplace(key, core::DataTypeId{type.id});
                if (const auto alias = TypeRendering::project_source_type_alias("type.pdb.primitive.void_pointer");
                    alias && type.namespace_name == alias->name_space && type.name == alias->name &&
                    type.kind == core::DataTypeKind::typedef_type)
                    metadata->type_ids_by_source_spelling.try_emplace("type.pdb.primitive.void_pointer",
                                                                      core::DataTypeId{type.id});
                metadata->estimated_bytes =
                    add_estimated_bytes(metadata->estimated_bytes, key.capacity() + type.id.capacity() + 96U);
            }
            span.attribute(
                "recode.source.metadata.source_spellings_build_elapsed_us",
                std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - stage_started)
                    .count());
            span.attribute("recode.source.metadata.source_spelling_cache_entries",
                           static_cast<std::int64_t>(resolved_spellings.size()));
        }
        metadata->estimated_bytes =
            add_estimated_bytes(metadata->estimated_bytes, metadata->type_indices.bucket_count() * sizeof(void*) +
                                                               metadata->type_indices.size() * 96U +
                                                               metadata->type_ids_by_source_spelling.size() * 96U);
        const bool retained = metadata->estimated_bytes <= source_project_metadata_cache_budget_bytes;
        span.attribute("recode.source.metadata.cache_hit", false);
        span.attribute("recode.source.metadata.type_count", static_cast<std::int64_t>(metadata->data_types.size()));
        span.attribute("recode.source.metadata.global_data_count",
                       static_cast<std::int64_t>(metadata->global_data_symbols.size()));
        span.attribute("recode.source.metadata.type_file_count",
                       static_cast<std::int64_t>(metadata->data_type_files.size()));
        span.attribute("recode.source.metadata.global_symbol_intervals_indexed",
                       metadata->global_symbol_intervals_indexed);
        span.attribute("recode.source.metadata.source_type_spellings_indexed", metadata->source_type_spellings_indexed);
        span.attribute(
            "recode.source.metadata.estimated_bytes",
            static_cast<std::int64_t>(std::min<std::size_t>(
                metadata->estimated_bytes, static_cast<std::size_t>(std::numeric_limits<std::int64_t>::max()))));
        span.attribute("recode.source.metadata.retained", retained);
        if (retained)
            source_project_metadata_cache_ = metadata;
        span.result(retained ? "revision_snapshot_cached" : "request_scoped_budget_exceeded");
        return metadata;
    }

    /// Finds directly called project functions using bounded indexed lookups at the caller's flow targets.
    /// @param function Caller snapshot whose body ranges bound flow-target inspection.
    /// @return Owned callee snapshots ordered by their materialized source names.
    [[nodiscard]] std::vector<core::FunctionSnapshot>
    called_functions(const core::FunctionSnapshot& function,
                     std::span<const core::Instruction> instruction_snapshot = {},
                     std::shared_ptr<const core::contracts::IProjectQuery> query_override = {},
                     std::span<const core::Address> decompiler_call_targets = {}) const {
        telemetry::Span span{"rpc.backend.source.called_functions", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        span.attribute("recode.function.id", function.key.entity.value());
        const auto live_query = query_override ? std::move(query_override) : context_.query_state.project_query;
        const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
        if (query) {
            if (const auto indexed_identities = source_callee_identities_from_index(function)) {
                const auto result = source_callee_function_snapshots_from_identities(
                    function, query, *indexed_identities);
                span.attribute("recode.function.instruction_source", "decompilation_dependency_index");
                span.attribute("recode.function.indexed_callee_count",
                               static_cast<std::int64_t>(indexed_identities->size()));
                span.attribute("recode.function.called_function_count", static_cast<std::int64_t>(result.size()));
                span.attribute("recode.function.callee_lookup", "decompilation_dependency_index");
                span.result("decompilation_dependency_index");
                return result;
            }
        }
        // Collect distinct exact entries from this function's bounded body, then resolve them in indexed batches.
        constexpr std::size_t maximum_direct_targets{32'768U};
        std::map<std::string, std::map<std::uint64_t, core::Address>, std::less<>> targets_by_space;
        /// Adds a direct target from one instruction when its flow metadata identifies a call or branch.
        /// @param instruction Instruction already owned by the function body query or decompiler snapshot.
        const auto add_callee = [&](const core::Instruction& instruction) {
            const bool is_call = instruction.flow.kind == core::FlowKind::call ||
                                 instruction.flow.kind == core::FlowKind::conditional_call ||
                                 instruction.flow.kind == core::FlowKind::indirect_call ||
                                 instruction.flow.kind == core::FlowKind::branch ||
                                 instruction.flow.kind == core::FlowKind::conditional_branch;
            if (!is_call || !instruction.flow.target)
                return;
            const auto& target = *instruction.flow.target;
            if (target != function.key.entry)
                targets_by_space[target.space.name()].try_emplace(target.offset, target);
        };
        if (!instruction_snapshot.empty()) {
            // The decompiler already loaded this function's revision-pinned body for source-map generation. Resolve
            // includes from those exact rows so call targets cannot diverge from report/decompiler output, and avoid
            // a second SQLite listing query for the same function.
            span.attribute("recode.function.instruction_source", "decompiler_snapshot");
            span.attribute("recode.function.body_instruction_count",
                           static_cast<std::int64_t>(instruction_snapshot.size()));
            for (const auto& instruction : instruction_snapshot)
                add_callee(instruction);
        } else if (query) {
            const auto owned_instructions = query->instructions_in(function.body);
            span.attribute("recode.function.instruction_source", "indexed_body_range");
            span.attribute("recode.function.body_instruction_count",
                           static_cast<std::int64_t>(owned_instructions.size()));
            for (const auto& instruction : owned_instructions)
                add_callee(instruction);
        } else {
            const auto instruction_indices =
                core::instruction_indices_in_function(function, context_.query_state.instructions);
            span.attribute("recode.function.body_instruction_count",
                           static_cast<std::int64_t>(instruction_indices.size()));
            span.attribute("recode.function.instruction_lookup", "legacy_snapshot_scan");
            for (const auto instruction_index : instruction_indices)
                if (instruction_index < context_.query_state.instructions.size())
                    add_callee(context_.query_state.instructions[instruction_index]);
        }
        // Native call-target provenance supplements instruction flow metadata when restoring durable decompilation.
        for (const auto& target : decompiler_call_targets)
            if (target != function.key.entry)
                targets_by_space[target.space.name()].try_emplace(target.offset, target);

        std::size_t target_count{};
        for (const auto& [unused_space, targets] : targets_by_space) {
            static_cast<void>(unused_space);
            target_count += targets.size();
        }
        if (target_count > maximum_direct_targets)
            throw RpcError{-32000, "Function source has more than 32768 distinct direct call targets"};
        span.attribute("recode.function.direct_target_count", static_cast<std::int64_t>(target_count));

        std::vector<core::FunctionSnapshot> result;
        std::unordered_set<std::string> seen_identities;
        seen_identities.reserve(target_count);
        if (query) {
            constexpr auto batch_size = core::contracts::maximum_function_prototype_lookup_batch_size;
            for (const auto& [unused_space, targets] : targets_by_space) {
                static_cast<void>(unused_space);
                std::vector<core::Address> addresses;
                addresses.reserve(targets.size());
                for (const auto& [unused_offset, address] : targets) {
                    static_cast<void>(unused_offset);
                    addresses.push_back(address);
                }
                for (std::size_t offset{}; offset < addresses.size(); offset += batch_size) {
                    const auto count = std::min(batch_size, addresses.size() - offset);
                    const auto prototypes =
                        query->function_prototypes_at(std::span<const core::Address>{addresses}.subspan(offset, count));
                    if (!prototypes)
                        throw RpcError{-32000,
                                       "Unable to resolve direct callee prototypes: " + prototypes.error().message};
                    for (const auto& prototype : *prototypes) {
                        if (prototype.identity == function.key.entity ||
                            !seen_identities.emplace(prototype.identity.value()).second)
                            continue;
                        core::FunctionSnapshot callee;
                        callee.key = {prototype.identity, prototype.entry};
                        callee.name = prototype.name;
                        callee.namespace_name = prototype.namespace_name;
                        callee.external = prototype.external;
                        callee.no_return = prototype.no_return;
                        callee.signature = prototype.signature;
                        callee.thunk_target = prototype.thunk_target;
                        result.push_back(std::move(callee));
                    }
                }
            }
            span.attribute("recode.function.callee_lookup", "indexed_prototype_batches");
        } else {
            // Compatibility fallback for lightweight test contexts without a project query provider.
            for (const auto& [unused_space, targets] : targets_by_space) {
                static_cast<void>(unused_space);
                for (const auto& [unused_offset, target] : targets) {
                    static_cast<void>(unused_offset);
                    const auto index = find_function_index_by_entry(context_.query_state.functions, target);
                    if (index &&
                        seen_identities.emplace(context_.query_state.functions[*index].key.entity.value()).second)
                        result.push_back(context_.query_state.functions[*index]);
                }
            }
            span.attribute("recode.function.callee_lookup", "bounded_legacy_snapshot_fallback");
        }
        std::ranges::sort(result, [](const auto& left, const auto& right) {
            return GeneratedSourceRepository::function_source_name(left) <
                   GeneratedSourceRepository::function_source_name(right);
        });
        span.attribute("recode.function.called_function_count", static_cast<std::int64_t>(result.size()));
        span.result(!instruction_snapshot.empty() ? "decompiler_snapshot"
                    : query                       ? "indexed_body_range"
                                                  : "legacy_snapshot_scan");
        return result;
    }

    /// Loads the exact direct callee IDs captured with the caller's decompilation, if that snapshot is complete.
    /// A missing/partial marker means the caller must retain the bounded instruction-query fallback.
    [[nodiscard]] std::optional<std::vector<std::string>>
    source_callee_identities_from_index(const core::FunctionSnapshot& function) const {
        telemetry::Span span{"source.function.callee_index_lookup", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        const auto facade = context_.project_state.facade;
        const auto dependency_index = facade ? facade->dependency_index() : nullptr;
        if (!dependency_index) {
            span.result("dependency_index_unavailable");
            return std::nullopt;
        }
        const auto snapshot = dependency_index->query_direct_source_callee_snapshot(function.key.entity.value());
        if (!snapshot)
            throw RpcError{-32000, "Unable to read indexed source callees: " + snapshot.error().message};
        if (!snapshot->has_value()) {
            span.result("snapshot_missing");
            return std::nullopt;
        }
        span.attribute("recode.source.function.callee_index_cache_hit", snapshot->value().cache_hit);
        span.attribute("recode.source.function.callee_identity_count",
                       static_cast<std::int64_t>(snapshot->value().function_identities.size()));
        if (!snapshot->value().complete) {
            span.result("snapshot_partial");
            return std::nullopt;
        }
        span.result("snapshot_complete");
        return snapshot->value().function_identities;
    }

    /// Resolves a bounded list of indexed callee IDs with set-oriented identity batches.
    [[nodiscard]] std::vector<core::FunctionSnapshot>
    source_callee_function_snapshots_from_identities(
        const core::FunctionSnapshot& function,
        const std::shared_ptr<const core::contracts::IProjectQuery>& query,
        std::span<const std::string> callee_identities) const {
        telemetry::Span span{"source.function.callee_identity_refresh", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        span.attribute("recode.source.function.callee_lookup", "bounded_identity_batch");
        span.attribute("recode.source.function.callee_identity_count",
                       static_cast<std::int64_t>(callee_identities.size()));
        if (!query) {
            span.result("project_query_unavailable");
            return {};
        }

        std::vector<std::string> identities;
        identities.reserve(callee_identities.size());
        std::unordered_set<std::string> seen;
        seen.reserve(callee_identities.size());
        for (const auto& identity : callee_identities)
            if (!identity.empty() && identity != function.key.entity.value() && seen.emplace(identity).second)
                identities.push_back(identity);
        constexpr std::size_t maximum_direct_targets{32'768U};
        if (identities.size() > maximum_direct_targets)
            throw RpcError{-32000, "Function source has more than 32768 distinct direct callee identities"};

        std::vector<core::FunctionSnapshot> result;
        result.reserve(identities.size());
        constexpr auto batch_size = core::contracts::maximum_function_snapshot_identity_batch_size;
        std::size_t query_batches{};
        for (std::size_t offset{}; offset < identities.size(); offset += batch_size) {
            const auto count = std::min(batch_size, identities.size() - offset);
            const auto selected = query->function_snapshots_by_identity(
                std::span<const std::string>{identities}.subspan(offset, count));
            if (!selected)
                throw RpcError{-32000, "Unable to refresh indexed callee snapshots: " + selected.error().message};
            result.insert(result.end(), selected->begin(), selected->end());
            ++query_batches;
        }
        std::ranges::sort(result, [](const auto& left, const auto& right) {
            return std::tuple{GeneratedSourceRepository::function_source_name(left), left.key.entity.value()} <
                   std::tuple{GeneratedSourceRepository::function_source_name(right), right.key.entity.value()};
        });
        span.attribute("recode.source.function.callee_identity_count", static_cast<std::int64_t>(identities.size()));
        span.attribute("recode.source.function.callee_returned_count", static_cast<std::int64_t>(result.size()));
        span.attribute("recode.source.function.callee_snapshot_batches", static_cast<std::int64_t>(query_batches));
        span.result(result.size() == identities.size() ? "refreshed" : "missing_callee_identity");
        return result;
    }

    /// Reconstructs the bounded callee inputs that affect a durable function source presentation.
    /// @param function Current caller snapshot whose direct call targets are selected from its indexed body.
    /// @param project_query Query used to resolve current callee header ownership.
    /// @return Sorted, unique callee dependencies matching those recorded by the artifact builder.
    [[nodiscard]] std::vector<source::GeneratedFunctionCalleeDependency>
    current_callee_source_dependencies(const core::FunctionSnapshot& function,
                                       std::shared_ptr<const core::contracts::IProjectQuery> project_query,
                                       std::span<const core::Address> decompiler_call_targets = {}) const {
        if (!project_query && context_.project_state.facade)
            project_query = context_.project_state.facade->query();
        auto query = project_query ? project_query->pinned_snapshot() : nullptr;
        if (!query)
            return {};
        const auto callees = called_functions(function, {}, project_query, decompiler_call_targets);
        const auto header_paths = assigned_function_source_relative_paths(query, callees);
        std::vector<source::GeneratedFunctionCalleeDependency> result;
        result.reserve(callees.size());
        for (std::size_t index{}; index < callees.size(); ++index) {
            const auto& callee = callees[index];
            result.push_back({callee.key.entity.value(), callee.name, callee.namespace_name,
                              GeneratedSourceRepository::function_source_name(callee),
                              header_paths[index].generic_string()});
        }
        std::ranges::sort(result);
        result.erase(std::unique(result.begin(), result.end()), result.end());
        return result;
    }

    /// Refreshes callee names and header owners from the durable artifact's bounded identity list.
    /// The caller's function revision produced this list, so source regeneration need not reload its listing chunks.
    [[nodiscard]] std::vector<source::GeneratedFunctionCalleeDependency>
    current_callee_source_dependencies_from_identities(
        const core::FunctionSnapshot& function,
        std::shared_ptr<const core::contracts::IProjectQuery> project_query,
        std::span<const std::string> callee_identities) const {
        if (!project_query && context_.project_state.facade)
            project_query = context_.project_state.facade->query();
        auto query = project_query ? project_query->pinned_snapshot() : nullptr;
        if (!query)
            return {};
        auto callees = source_callee_function_snapshots_from_identities(function, query, callee_identities);
        const auto header_paths = assigned_function_source_relative_paths(query, callees);
        std::vector<source::GeneratedFunctionCalleeDependency> result;
        result.reserve(callees.size());
        for (std::size_t index{}; index < callees.size(); ++index) {
            const auto& callee = callees[index];
            result.push_back({callee.key.entity.value(), callee.name, callee.namespace_name,
                              GeneratedSourceRepository::function_source_name(callee),
                              header_paths[index].generic_string()});
        }
        std::ranges::sort(result);
        result.erase(std::unique(result.begin(), result.end()), result.end());
        return result;
    }

    /// Loads the exact source-call set captured by the decompilation dependency extractor, if available.
    /// Older or partial snapshots fall back to the bounded instruction-based resolver.
    [[nodiscard]] std::optional<std::vector<source::GeneratedFunctionCalleeDependency>>
    current_callee_source_dependencies_from_index(
        const core::FunctionSnapshot& function,
        std::shared_ptr<const core::contracts::IProjectQuery> project_query) const {
        const auto indexed_identities = source_callee_identities_from_index(function);
        if (!indexed_identities)
            return std::nullopt;
        return current_callee_source_dependencies_from_identities(
            function, std::move(project_query), *indexed_identities);
    }

    /// Extracts only stable direct call addresses from a durable native build-input envelope.
    /// @param envelope Parsed artifact object that may contain `rpcBuildInput.pcodeOperations`.
    /// @return Deduplicated bounded targets that can be matched to current in-project function entries.
    [[nodiscard]] static std::vector<core::Address> durable_pcode_call_targets(const JsonValue& envelope) {
        const auto* input = envelope.find("rpcBuildInput");
        const auto* operations = input != nullptr && input->is_object() ? input->find("pcodeOperations") : nullptr;
        if (operations == nullptr || !operations->is_array())
            return {};
        constexpr std::size_t maximum_targets{32'768U};
        std::set<core::Address> unique_targets;
        for (const auto& operation : operations->array()) {
            if (unique_targets.size() >= maximum_targets)
                break;
            if (!operation.is_object())
                continue;
            const auto* opcode = operation.find("opcode");
            if (opcode == nullptr || !opcode->is_string() ||
                (opcode->string() != "CALL" && opcode->string() != "CALLIND"))
                continue;
            const auto* space = operation.find("callTargetSpace");
            const auto* address = operation.find("callTargetAddress");
            if (space == nullptr || !space->is_string() || space->string().empty() || address == nullptr ||
                !address->is_string())
                continue;
            std::uint64_t offset{};
            const auto& text = address->string();
            const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), offset);
            if (error == std::errc{} && end == text.data() + text.size())
                unique_targets.emplace(core::Address{core::AddressSpaceId{space->string()}, offset});
        }
        return {unique_targets.begin(), unique_targets.end()};
    }

    /// Reads the small source-dependency list without restoring the much larger debugger presentation graph.
    /// @param presentation Durable generated-function presentation object.
    /// @return Stored direct callee dependencies, or no value for an older presentation without this field.
    [[nodiscard]] static std::optional<std::vector<source::GeneratedFunctionCalleeDependency>>
    durable_callee_source_dependencies(const JsonValue& presentation) {
        const auto* dependencies = presentation.find("calleeDependencies");
        if (dependencies == nullptr)
            return std::nullopt;
        if (!dependencies->is_array())
            throw std::runtime_error("Generated artifact callee dependencies must be an array");
        std::vector<source::GeneratedFunctionCalleeDependency> result;
        result.reserve(dependencies->array().size());
        for (const auto& dependency : dependencies->array()) {
            if (!dependency.is_object())
                throw std::runtime_error("Generated artifact callee dependency must be an object");
            result.push_back({dependency.at("functionId").string(), dependency.at("name").string(),
                              dependency.at("namespaceName").string(), dependency.at("sourceName").string(),
                              dependency.at("headerPath").string()});
        }
        return result;
    }

public:
    /// Writes project-wide type and global headers from one stable SQLite view before function workers are released.
    /// @return Success after every current project header is on disk, or a diagnostic for a failed query or write.
    [[nodiscard]] core::Result<void> publish_project_headers() {
        telemetry::Span span{"source.project_headers.publish", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        std::unique_lock state_lock{context_.state_mutex, std::defer_lock};
        while (!state_lock.try_lock()) {
            // A source read can hold the backend lock while it waits for this startup gate; let the publisher use
            // the stable open-project snapshot instead of waiting on the RPC that is waiting on the task queue.
            if (context_.queued_task_waiters.load(std::memory_order_acquire) != 0U)
                break;
            std::this_thread::sleep_for(std::chrono::milliseconds{1});
        }
        const bool owns_state_lock = state_lock.owns_lock();
        if (!context_.project_state.facade) {
            const auto error = core::Error::make(core::DiagnosticCode::project_closed,
                                                 "No project is open for initial source-header publication");
            span.fail(error, "project_unavailable");
            return std::unexpected(error);
        }
        try {
            const auto project_query = context_.project_state.facade->query();
            if (!project_query) {
                const auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "The current project query is unavailable");
                span.fail(error, "query_unavailable");
                return std::unexpected(error);
            }
            auto query = project_query->pinned_snapshot();
            if (!query) {
                const auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "The current project snapshot is unavailable");
                span.fail(error, "snapshot_unavailable");
                return std::unexpected(error);
            }
            const auto project_id = context_.project_state.descriptor.id;
            const auto project_root = context_.project_state.descriptor.rootPath;
            auto source_revision = source_version();
            // Metadata construction walks the full imported type/symbol catalog. Pin all project identity first,
            // then let interactive workspace/search RPCs acquire the backend state lock during that indexed scan.
            if (owns_state_lock)
                state_lock.unlock();
            const auto dependency_index = context_.project_state.facade->dependency_index();
            if (dependency_index) {
                const auto file_index_summary = dependency_index->source_file_index_summary();
                const auto latest_file_revision = dependency_index->latest_source_file_project_revision();
                if (file_index_summary && latest_file_revision && file_index_summary->pending_files == 0U) {
                    const auto indexed_type_headers = reusable_type_header_fingerprint_from_source_index(
                        std::filesystem::path{project_root}, project_id, *latest_file_revision,
                        target_pointer_size(), target_wchar_size());
                    const auto indexed_global_count = reusable_global_header_manifest_from_source_index(
                        std::filesystem::path{project_root}, project_id, *latest_file_revision);
                    if (indexed_type_headers && indexed_global_count) {
                        if (owns_state_lock) {
                            state_lock.lock();
                            if (context_.project_state.descriptor.id != project_id ||
                                context_.project_state.descriptor.rootPath != project_root ||
                                source_version() != source_revision) {
                                const auto diagnostic = core::Error::make(
                                    core::DiagnosticCode::conflict,
                                    "The active project changed while its source-file ledger was checked");
                                span.fail(diagnostic, "project_changed_during_source_index_reuse_check");
                                return std::unexpected(diagnostic);
                            }
                        }
                        {
                            const std::scoped_lock fingerprint_lock{
                                context_.source_state.type_header_fingerprint_mutex};
                            context_.source_state.type_header_fingerprint = *indexed_type_headers;
                        }
                        span.attribute("recode.source.headers.reused_existing", true);
                        span.attribute("recode.source.headers.reused_from_source_index", true);
                        span.attribute("recode.source.headers.source_index_latest_revision",
                                       static_cast<std::int64_t>(*latest_file_revision));
                        span.attribute("recode.source.headers.type_header_fingerprint",
                                       static_cast<std::int64_t>(*indexed_type_headers & 0x7fffffffffffffffULL));
                        span.attribute("recode.source.headers.global_count",
                                       static_cast<std::int64_t>(*indexed_global_count));
                        span.result("reused_existing_headers_from_source_index");
                        return {};
                    }
                }
            }
            const auto reusable_type_headers =
                reusable_type_header_fingerprint(std::filesystem::path{project_root}, project_id, source_revision,
                                                 target_pointer_size(), target_wchar_size());
            const auto reusable_global_count =
                reusable_global_header_manifest(std::filesystem::path{project_root}, project_id, source_revision);
            if (reusable_type_headers && reusable_global_count) {
                if (owns_state_lock) {
                    state_lock.lock();
                    if (context_.project_state.descriptor.id != project_id ||
                        context_.project_state.descriptor.rootPath != project_root ||
                        source_version() != source_revision) {
                        const auto diagnostic = core::Error::make(
                            core::DiagnosticCode::conflict,
                            "The active project changed while its generated-header inventory was being checked");
                        span.fail(diagnostic, "project_changed_during_header_reuse_check");
                        return std::unexpected(diagnostic);
                    }
                }
                {
                    const std::scoped_lock fingerprint_lock{context_.source_state.type_header_fingerprint_mutex};
                    context_.source_state.type_header_fingerprint = *reusable_type_headers;
                }
                span.attribute("recode.source.headers.reused_existing", true);
                span.attribute("recode.source.headers.type_header_fingerprint",
                               static_cast<std::int64_t>(*reusable_type_headers & 0x7fffffffffffffffULL));
                span.attribute("recode.source.headers.global_count", static_cast<std::int64_t>(*reusable_global_count));
                span.result("reused_existing_headers");
                return {};
            }
            span.attribute("recode.source.headers.reused_existing", false);
            span.attribute("recode.source.headers.type_headers_reused", reusable_type_headers.has_value());
            span.attribute("recode.source.headers.global_header_reused", reusable_global_count.has_value());
            const bool selective_global_repair = reusable_type_headers.has_value() && !reusable_global_count;
            const auto metadata =
                source_project_metadata(query, false, false, project_id, project_root, true, !selective_global_repair);
            const auto root = std::filesystem::path{project_root} / "recode";

            // Reuse only a manifest produced by this renderer version and target ABI. If a previous process completed
            // file writes but did not persist that manifest, regenerate once because the existing bytes' layout policy
            // cannot be verified without reading every large generated header.
            const auto existing_tree_fingerprint = reusable_type_headers;

            // The type tree can remain current while `default.h` is absent, stale, or was generated by an older
            // publisher that skipped imported data symbols. Repair only the global file in that case; do not touch
            // the already-current type headers or walk unrelated functions/symbols.
            if (existing_tree_fingerprint && !reusable_global_count) {
                if (owns_state_lock) {
                    state_lock.lock();
                    if (context_.project_state.descriptor.id != project_id ||
                        context_.project_state.descriptor.rootPath != project_root ||
                        source_version() != source_revision) {
                        const auto diagnostic = core::Error::make(
                            core::DiagnosticCode::conflict,
                            "The active project changed while its generated global header was being repaired");
                        span.fail(diagnostic, "project_changed_during_global_header_repair");
                        return std::unexpected(diagnostic);
                    }
                }
                std::unique_lock publication_lock{context_.source_publication_mutex};
                if (owns_state_lock)
                    state_lock.unlock();
                auto globals = collect_generated_global_symbols();
                const auto global_aliases = merge_project_global_symbols(globals, *metadata);
                context_.source_state.repository.set_generated_global_symbols(globals);
                // Shared-cache in-memory SQLite cannot commit while this startup read snapshot is open. The
                // metadata above owns the bounded type/symbol rows needed by the renderer, so release the snapshot
                // and let each subsequent live-query lookup use its own short-lived reader.
                query.reset();
                const auto global_files =
                    prepare_default_global_sources(globals, project_query, metadata, global_aliases);
                source_revision = source_version();
                std::set<std::string> active_global_paths;
                std::uint64_t global_file_bytes{};
                for (const auto& file : global_files) {
                    active_global_paths.emplace(file.relative_path);
                    global_file_bytes += file.source.size();
                }
                constexpr std::array<std::string_view, 1> global_extensions{".h"};
                static_cast<void>(source::GeneratedSourceRepository::remove_stale_files(
                    root, root / "globals", global_extensions, active_global_paths, true));
                std::error_code global_error;
                for (const auto& file : global_files) {
                    const auto global_path = root / file.relative_path;
                    std::filesystem::create_directories(global_path.parent_path(), global_error);
                    if (!global_error) {
                        if (!file.materialized)
                            throw RpcError{-32001, "Global header repair omitted source dependencies for " +
                                                       file.relative_path};
                        publish_materialized_source_file(*file.materialized);
                    }
                    if (global_error)
                        break;
                }
                if (global_error) {
                    const auto diagnostic =
                        core::Error::make(core::DiagnosticCode::io_failure,
                                          "Unable to repair the generated global header", global_error.message());
                    span.fail(diagnostic, "global_header_repair_write");
                    return std::unexpected(diagnostic);
                }
                const bool global_manifest_persisted =
                    persist_global_header_manifest(std::filesystem::path{project_root}, project_id, source_revision,
                                                   globals.size() - global_aliases.size());
                const auto repaired_inventory = generated_type_header_inventory_signature(root);
                const bool type_manifest_persisted =
                    repaired_inventory &&
                    persist_type_header_manifest(std::filesystem::path{project_root}, project_id, source_revision,
                                                 *existing_tree_fingerprint, *repaired_inventory, target_pointer_size(),
                                                 target_wchar_size());
                publication_lock.unlock();
                if (owns_state_lock) {
                    state_lock.lock();
                    if (context_.project_state.descriptor.id != project_id ||
                        context_.project_state.descriptor.rootPath != project_root ||
                        source_version() != source_revision) {
                        const auto diagnostic = core::Error::make(
                            core::DiagnosticCode::conflict,
                            "The active project changed while its generated global header was being published");
                        span.fail(diagnostic, "project_changed_during_global_header_repair_publish");
                        return std::unexpected(diagnostic);
                    }
                }
                {
                    const std::scoped_lock fingerprint_lock{context_.source_state.type_header_fingerprint_mutex};
                    context_.source_state.type_header_fingerprint = *existing_tree_fingerprint;
                }
                span.attribute("recode.source.headers.global_count", static_cast<std::int64_t>(globals.size()));
                span.attribute("recode.source.headers.global_file_count",
                               static_cast<std::int64_t>(global_files.size()));
                span.attribute("recode.source.headers.global_file_bytes", static_cast<std::int64_t>(global_file_bytes));
                span.attribute("recode.source.headers.global_manifest_persisted", global_manifest_persisted);
                span.attribute("recode.source.headers.manifest_persisted", type_manifest_persisted);
                span.result("repaired_global_header_only");
                return {};
            }

            if (owns_state_lock) {
                state_lock.lock();
                if (context_.project_state.descriptor.id != project_id ||
                    context_.project_state.descriptor.rootPath != project_root || source_version() != source_revision) {
                    const auto diagnostic = core::Error::make(
                        core::DiagnosticCode::conflict,
                        "The active project changed while source metadata was being prepared for header publication");
                    span.fail(diagnostic, "project_changed_during_metadata_snapshot");
                    return std::unexpected(diagnostic);
                }
            }
            // Preserve the normal state-lock -> publication-lock order for user mutations. A task publisher that
            // bypassed the state lock to satisfy an RPC waiting on its task still takes only the publication lock.
            std::unique_lock publication_lock{context_.source_publication_mutex};
            auto globals = collect_generated_global_symbols();
            const auto global_aliases = merge_project_global_symbols(globals, *metadata);
            context_.source_state.repository.set_generated_global_symbols(globals);
            // The new file assignments are SQLite writes. A pinned snapshot would retain shared-cache read locks,
            // so render through short-lived readers from the live query, then pin the committed layout below.
            query.reset();
            const auto global_files = prepare_default_global_sources(globals, project_query, metadata, global_aliases);
            source_revision = source_version();
            query = project_query->pinned_snapshot();
            if (!query)
                throw RpcError{-32001, "Unable to pin generated source layouts after global-shard assignment."};
            const auto current_type_revision =
                query->project_model_family_revision(core::contracts::ProjectModelFamily::types);
            const auto current_symbol_revision =
                query->project_model_family_revision(core::contracts::ProjectModelFamily::symbols);
            if (!current_type_revision || !current_symbol_revision ||
                *current_type_revision != metadata->type_family_revision ||
                *current_symbol_revision != metadata->symbol_family_revision)
                throw RpcError{-32001,
                               "Project type or symbol data changed while initial generated headers were being prepared."};
            auto text_context = generated_source_text_context(query, metadata, true, true);
            const auto type_file_dependency_plan =
                source::GeneratedSourceTextBuilder::index_cyclic_type_file_dependencies(
                    metadata->data_type_files, metadata->data_types, text_context.type_file_paths_by_id);
            text_context.omitted_type_file_dependencies = type_file_dependency_plan.omitted_dependencies;

            // The immutable query and metadata snapshot now contain every input needed for publication. Release the
            // backend state lock before rendering/writing tens of thousands of imported headers, so workspace and
            // search RPCs can continue while startup decompilation waits behind this publication barrier.
            if (owns_state_lock)
                state_lock.unlock();
            telemetry::Span type_render_span{"source.project_headers.render_type_files",
                                             telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                             "source"};
            type_render_span.attribute("recode.source.headers.input_binding_count",
                                       static_cast<std::int64_t>(metadata->data_type_files.size()));
            const auto type_render_started_at = std::chrono::steady_clock::now();
            std::size_t rendered_type_count{};
            std::size_t written_type_file_count{};
            std::size_t scanned_binding_count{};
            std::size_t layout_lookup_batch_count{};
            std::uint64_t type_file_bytes{};
            std::chrono::microseconds type_membership_selection_elapsed{};
            std::chrono::microseconds layout_lookup_elapsed{};
            std::chrono::microseconds directory_prepare_elapsed{};
            std::chrono::microseconds type_render_elapsed{};
            std::chrono::microseconds type_write_elapsed{};
            constexpr std::size_t binding_progress_interval{8'192U};
            constexpr std::size_t layout_batch_size =
                core::contracts::maximum_generated_source_file_identity_batch_size;
            for (std::size_t batch_offset{}; batch_offset < metadata->data_type_files.size();
                 batch_offset += layout_batch_size) {
                const auto batch_count = std::min(layout_batch_size, metadata->data_type_files.size() - batch_offset);
                std::vector<std::string> file_ids;
                file_ids.reserve(batch_count);
                for (std::size_t index{}; index < batch_count; ++index)
                    file_ids.push_back(metadata->data_type_files[batch_offset + index].id);

                const auto layout_lookup_started_at = std::chrono::steady_clock::now();
                auto layouts_result = query->generated_source_files_by_identity(file_ids);
                if (!layouts_result)
                    return std::unexpected(layouts_result.error());
                std::unordered_map<std::string, core::GeneratedSourceFile> layouts_by_id;
                layouts_by_id.reserve(layouts_result->size());
                for (auto& layout : *layouts_result)
                    layouts_by_id.emplace(layout.id, std::move(layout));
                layout_lookup_elapsed += std::chrono::duration_cast<std::chrono::microseconds>(
                    std::chrono::steady_clock::now() - layout_lookup_started_at);
                ++layout_lookup_batch_count;

                // Batch size is capped by the query API at 250 files and 50,000 total members. Drop this bounded
                // layout working set before loading the next batch; do not retain project-wide layout payloads.
                for (std::size_t index{}; index < batch_count; ++index) {
                    const auto& binding = metadata->data_type_files[batch_offset + index];
                    ++scanned_binding_count;
                    const auto membership_selection_started_at = std::chrono::steady_clock::now();
                    std::vector<core::DataTypeDescriptor> bound_types;
                    bound_types.reserve(binding.type_ids.size());
                    std::unordered_set<std::string_view> inserted_type_ids;
                    inserted_type_ids.reserve(binding.type_ids.size());
                    for (const auto& type_id : binding.type_ids) {
                        const auto found = metadata->type_indices.find(type_id);
                        if (found == metadata->type_indices.end() || !inserted_type_ids.emplace(type_id).second)
                            continue;
                        const auto& descriptor = metadata->data_types[found->second];
                        if (descriptor.kind == core::DataTypeKind::pointer ||
                            descriptor.kind == core::DataTypeKind::array)
                            continue;
                        bound_types.push_back(descriptor);
                    }
                    type_membership_selection_elapsed += std::chrono::duration_cast<std::chrono::microseconds>(
                        std::chrono::steady_clock::now() - membership_selection_started_at);
                    const auto layout = layouts_by_id.find(binding.id);
                    const auto* generic_layout =
                        layout == layouts_by_id.end() ? nullptr : std::addressof(layout->second);
                    const bool has_non_type_members = generic_layout != nullptr &&
                        std::ranges::any_of(generic_layout->members, [](const auto& member) {
                            return member.entity_kind != core::GeneratedSourceEntityKind::data_type;
                        });
                    if (bound_types.empty() && !has_non_type_members)
                        continue;
                    const auto target = root / binding.relative_path;
                    std::error_code error;
                    const auto directory_started_at = std::chrono::steady_clock::now();
                    std::filesystem::create_directories(target.parent_path(), error);
                    directory_prepare_elapsed += std::chrono::duration_cast<std::chrono::microseconds>(
                        std::chrono::steady_clock::now() - directory_started_at);
                    if (error) {
                        const auto diagnostic =
                            core::Error::make(core::DiagnosticCode::io_failure,
                                              "Unable to create a generated type-header directory", error.message());
                        span.fail(diagnostic, "type_directory");
                        return std::unexpected(diagnostic);
                    }
                    const auto type_render_started_at = std::chrono::steady_clock::now();
                    core::SourceMaterializedFile materialized;
                    if (has_non_type_members) {
                        static_cast<void>(publish_mixed_header_file_layout(*generic_layout, std::nullopt, {}, false,
                                                                          std::addressof(materialized)));
                    } else {
                        const auto source_text = source::GeneratedSourceTextBuilder::render_type_file(
                            bound_types, binding.relative_path, text_context, generic_layout);
                        const auto snapshot_layout = generic_layout != nullptr
                                                         ? *generic_layout
                                                         : source::GeneratedSourceTextBuilder::
                                                               manual_layout_from_type_file_binding(binding);
                        const auto identity = generic_layout != nullptr
                                                  ? core::SourceFileIdentity{
                                                        core::SourceFileIdentityKind::generated_layout,
                                                        generic_layout->id}
                                                  : core::SourceFileIdentity{
                                                        core::SourceFileIdentityKind::data_type_binding, binding.id};
                        materialized = raw_source_file_snapshot(snapshot_layout, source_text, query, bound_types, {},
                                                                identity, metadata);
                    }
                    const auto& source_text = materialized.content;
                    type_render_elapsed += std::chrono::duration_cast<std::chrono::microseconds>(
                        std::chrono::steady_clock::now() - type_render_started_at);
                    const auto type_write_started_at = std::chrono::steady_clock::now();
                    publish_materialized_source_file(materialized);
                    type_write_elapsed += std::chrono::duration_cast<std::chrono::microseconds>(
                        std::chrono::steady_clock::now() - type_write_started_at);
                    if (error) {
                        const auto diagnostic =
                            core::Error::make(core::DiagnosticCode::io_failure,
                                              "Unable to publish an initial generated type header", error.message());
                        span.fail(diagnostic, "type_write");
                        return std::unexpected(diagnostic);
                    }
                    rendered_type_count += bound_types.size();
                    ++written_type_file_count;
                    type_file_bytes += source_text.size();
                    if (scanned_binding_count % binding_progress_interval == 0U) {
                        const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                                                 std::chrono::steady_clock::now() - type_render_started_at)
                                                 .count();
                        telemetry::log(
                            telemetry::Severity::info, "source", "Generated type-header publication is progressing",
                            std::array{telemetry::Field{"recode.source.headers.scanned_binding_count",
                                                        static_cast<std::int64_t>(scanned_binding_count)},
                                       telemetry::Field{"recode.source.headers.input_binding_count",
                                                        static_cast<std::int64_t>(metadata->data_type_files.size())},
                                       telemetry::Field{"recode.source.headers.written_file_count",
                                                        static_cast<std::int64_t>(written_type_file_count)},
                                       telemetry::Field{"recode.source.headers.elapsed_ms", elapsed}});
                    }
                }
            }
            type_render_span.attribute("recode.source.headers.layout_lookup_batch_count",
                                       static_cast<std::int64_t>(layout_lookup_batch_count));
            type_render_span.attribute("recode.source.headers.layout_lookup_elapsed_us", layout_lookup_elapsed.count());
            type_render_span.attribute("recode.source.headers.type_membership_selection_elapsed_us",
                                       type_membership_selection_elapsed.count());
            type_render_span.attribute("recode.source.headers.directory_prepare_elapsed_us",
                                       directory_prepare_elapsed.count());
            type_render_span.attribute("recode.source.headers.type_render_elapsed_us", type_render_elapsed.count());
            type_render_span.attribute("recode.source.headers.type_write_elapsed_us", type_write_elapsed.count());
            type_render_span.attribute("recode.source.headers.scanned_binding_count",
                                       static_cast<std::int64_t>(scanned_binding_count));
            type_render_span.attribute("recode.source.headers.written_file_count",
                                       static_cast<std::int64_t>(written_type_file_count));
            type_render_span.attribute("recode.source.headers.rendered_type_count",
                                       static_cast<std::int64_t>(rendered_type_count));
            type_render_span.attribute("recode.source.headers.output_bytes",
                                       static_cast<std::int64_t>(type_file_bytes));
            type_render_span.result("published");

            std::set<std::string> active_global_paths;
            std::uint64_t global_file_bytes{};
            for (const auto& file : global_files) {
                active_global_paths.emplace(file.relative_path);
                global_file_bytes += file.source.size();
            }
            constexpr std::array<std::string_view, 1> global_extensions{".h"};
            static_cast<void>(source::GeneratedSourceRepository::remove_stale_files(
                root, root / "globals", global_extensions, active_global_paths, true));
            std::error_code error;
            for (const auto& file : global_files) {
                const auto global_path = root / file.relative_path;
                std::filesystem::create_directories(global_path.parent_path(), error);
                if (!error) {
                    if (!file.materialized)
                        throw RpcError{-32001, "Initial global-header publication omitted source dependencies for " +
                                                   file.relative_path};
                    publish_materialized_source_file(*file.materialized);
                }
                if (error)
                    break;
            }
            if (error) {
                const auto diagnostic =
                    core::Error::make(core::DiagnosticCode::io_failure,
                                      "Unable to publish the initial generated global shard", error.message());
                span.fail(diagnostic, "global_write");
                return std::unexpected(diagnostic);
            }
            const bool global_manifest_persisted =
                persist_global_header_manifest(std::filesystem::path{project_root}, project_id, source_revision,
                                               globals.size() - global_aliases.size());
            span.attribute("recode.source.headers.global_manifest_persisted", global_manifest_persisted);
            if (!global_manifest_persisted)
                telemetry::log(telemetry::Severity::warning, "source",
                               "Generated global-header currentness marker could not be persisted",
                               std::array{telemetry::Field{"recode.project.id", project_id}});
            const auto header_fingerprint = type_header_tree_fingerprint(
                root, project_id, source_revision, metadata->data_type_files, metadata->data_types);
            const auto header_inventory =
                header_fingerprint ? generated_type_header_inventory_signature(root) : std::nullopt;
            publication_lock.unlock();
            if (owns_state_lock) {
                state_lock.lock();
                if (context_.project_state.descriptor.id != project_id ||
                    context_.project_state.descriptor.rootPath != project_root || source_version() != source_revision) {
                    const auto diagnostic = core::Error::make(
                        core::DiagnosticCode::conflict,
                        "The active project changed while initial generated headers were being published");
                    span.fail(diagnostic, "project_changed_during_publication");
                    return std::unexpected(diagnostic);
                }
            }
            if (header_fingerprint && header_inventory) {
                const std::scoped_lock fingerprint_lock{context_.source_state.type_header_fingerprint_mutex};
                context_.source_state.type_header_fingerprint = header_fingerprint;
                const bool persisted = persist_type_header_manifest(
                    std::filesystem::path{project_root}, project_id, source_revision, *header_fingerprint,
                    *header_inventory, target_pointer_size(), target_wchar_size());
                span.attribute("recode.source.headers.manifest_persisted", persisted);
                if (!persisted)
                    telemetry::log(telemetry::Severity::warning, "source",
                                   "Generated project-header inventory cache could not be persisted",
                                   std::array{telemetry::Field{"recode.project.id", project_id}});
            } else {
                span.attribute("recode.source.headers.manifest_persisted", false);
            }
            span.attribute("recode.source.headers.type_count", static_cast<std::int64_t>(rendered_type_count));
            span.attribute("recode.source.headers.type_file_count", static_cast<std::int64_t>(written_type_file_count));
            span.attribute("recode.source.headers.global_count", static_cast<std::int64_t>(globals.size()));
            span.attribute("recode.source.headers.global_file_count", static_cast<std::int64_t>(global_files.size()));
            span.attribute("recode.source.headers.type_file_bytes", static_cast<std::int64_t>(type_file_bytes));
            span.attribute("recode.source.headers.global_file_bytes", static_cast<std::int64_t>(global_file_bytes));
            span.result("published_before_decompilation");
            return {};
        } catch (const std::exception& exception) {
            const auto error =
                core::Error::make(core::DiagnosticCode::io_failure,
                                  "Unable to publish initial generated project headers", exception.what());
            span.fail(error, "exception");
            return std::unexpected(error);
        } catch (...) {
            const auto error = core::Error::make(core::DiagnosticCode::io_failure,
                                                 "Unable to publish initial generated project headers",
                                                 "The source-header publisher raised an unknown exception.");
            span.fail(error, "unknown_exception");
            return std::unexpected(error);
        }
    }

    /// Returns a bounded source-tree summary without enumerating model entities for large projects.
    /// @param type_file_count Exact count of generated type-file bindings from the indexed projection.
    /// @param function_count Exact function count from the indexed projection.
    /// @return A summary containing the generated root and source-generation status.
    [[nodiscard]] JsonValue deferred_source_tree(std::size_t type_file_count, std::size_t function_count) {
        telemetry::Span span{"source.workspace_tree.defer_large_project", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        const auto project_id = context_.project_state.descriptor.id;
        const auto project_root = std::filesystem::path{context_.project_state.descriptor.rootPath};
        const auto generated_root = project_root / "recode";
        for (const auto& directory :
             {generated_root, generated_root / "types", generated_root / "functions", generated_root / "globals"}) {
            std::error_code error;
            std::filesystem::create_directories(directory, error);
            if (error) {
                const auto diagnostic =
                    core::Error::make(core::DiagnosticCode::io_failure,
                                      "Unable to create generated source root during workspace open", error.message());
                span.fail(diagnostic, "directory_creation");
                throw RpcError{-32001, diagnostic.message};
            }
        }

        const auto current_source_version = source_version();
        if (context_.source_state.generation_project_id != project_id) {
            context_.source_state.generation_project_id = project_id;
            context_.source_state.generation_pending = false;
            context_.source_state.generation_complete = false;
            context_.source_state.generation_source_version = current_source_version;
            context_.source_state.generation_completed_functions = 0U;
            context_.source_state.generation_total_functions = function_count;
            context_.source_state.generation_errors.clear();
            context_.source_state.generation_repair_attempts = 0U;
        }
        span.attribute("recode.source.workspace_tree.deferred", true);
        span.attribute("recode.source.workspace_tree.type_file_count", static_cast<std::int64_t>(type_file_count));
        span.attribute("recode.source.workspace_tree.function_count", static_cast<std::int64_t>(function_count));
        span.attribute("recode.source.workspace_tree.inventory_entity_rows_read", std::int64_t{0});
        span.result("large_project_inventory_deferred");
        telemetry::log(telemetry::Severity::info, "source",
                       "Deferred large source-tree inventory to keep project initialization bounded",
                       std::array{telemetry::Field{"recode.source.workspace_tree.type_file_count",
                                                   static_cast<std::int64_t>(type_file_count)},
                                  telemetry::Field{"recode.source.workspace_tree.function_count",
                                                   static_cast<std::int64_t>(function_count)}});
        return object({{"rootRelativePath", "recode"},
                       {"rootPath", generated_root.generic_string()},
                       {"sourceVersion", static_cast<std::int64_t>(current_source_version)},
                       {"generationPending", context_.source_state.generation_pending},
                       {"generation", source_tree_status()},
                       {"removedFiles", JsonValue::Array{}},
                       {"files", JsonValue::Array{}}});
    }

    /// Returns a bounded initial workspace tree for projects whose source catalog would require a model-wide read.
    /// @return The ordinary generated tree for small projects, or a bounded summary for large projects.
    [[nodiscard]] JsonValue workspace_initial_source_tree() {
        if (!context_.project_state.facade)
            return source_tree(true);
        const auto query = context_.project_state.facade->query();
        if (!query)
            return source_tree(true);

        using EnumerationKind = core::contracts::ProjectModelEnumerationKind;
        constexpr std::size_t synchronous_type_file_limit{4'096U};
        auto page = query->project_model_enumeration_page({EnumerationKind::data_type_files}, 0U, 1U);
        if (!page) {
            if (page.error().code == core::DiagnosticCode::unsupported ||
                page.error().code == core::DiagnosticCode::resource_unavailable)
                return source_tree(true);
            throw RpcError{-32001, "Unable to inspect type-file inventory: " + page.error().message};
        }
        if (const auto valid = core::contracts::validate_project_model_enumeration_page(
                *page, EnumerationKind::data_type_files, 0U, 1U);
            !valid)
            throw RpcError{-32001, "Invalid type-file inventory: " + valid.error().message};
        if (page->total_count <= synchronous_type_file_limit) {
            auto functions = query->project_model_enumeration_page({EnumerationKind::functions}, 0U, 1U);
            if (!functions) {
                if (functions.error().code == core::DiagnosticCode::unsupported ||
                    functions.error().code == core::DiagnosticCode::resource_unavailable) {
                    if (!source::should_defer_workspace_function_inventory(context_.query_state.functions.size()))
                        return source_tree(true);
                    functions = std::unexpected(functions.error());
                } else {
                    throw RpcError{-32001, "Unable to inspect function inventory: " + functions.error().message};
                }
            } else if (const auto valid = core::contracts::validate_project_model_enumeration_page(
                           *functions, EnumerationKind::functions, 0U, 1U);
                       !valid) {
                throw RpcError{-32001, "Invalid function inventory: " + valid.error().message};
            } else if (!source::should_defer_workspace_function_inventory(functions->total_count)) {
                return source_tree(true);
            }

            telemetry::Span function_inventory_span{"source.workspace_tree.defer_function_inventory",
                                                    telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                                    "source"};
            function_inventory_span.attribute(
                "recode.source.workspace_tree.function_row_count",
                static_cast<std::int64_t>(functions ? functions->total_count : context_.query_state.functions.size()));
            function_inventory_span.attribute(
                "recode.source.workspace_tree.function_inventory_sync_limit",
                static_cast<std::int64_t>(source::synchronous_workspace_function_inventory_limit));
            function_inventory_span.result("function_inventory_omitted");
            const auto function_count =
                functions ? functions->total_count : context_.query_state.project_function_count;
            return deferred_source_tree(page->total_count, function_count);
        }

        return deferred_source_tree(page->total_count, context_.query_state.project_function_count);
    }

    /// Returns an indexed path-prefix page for the generated-file selector.
    /// Expected work is one SQLite path-index range seek plus at most 101 summary rows; unrelated analysis records are
    /// not read or hydrated.
    [[nodiscard]] JsonValue generated_source_file_search(const JsonValue& params) const {
        if (!context_.project_state.facade)
            throw RpcError{-32001, "No project is open"};
        core::contracts::GeneratedSourceFilePageRequest request;
        if (const auto* prefix = params.find("pathPrefix"); prefix != nullptr) {
            if (!prefix->is_string() || prefix->string().size() > 4096U)
                throw RpcError{-32602, "pathPrefix must be a string no longer than 4096 bytes"};
            request.path_prefix = prefix->string();
        }
        if (const auto* cursor = params.find("afterPath"); cursor != nullptr) {
            if (!cursor->is_string() || cursor->string().size() > 4096U)
                throw RpcError{-32602, "afterPath must be a string no longer than 4096 bytes"};
            request.after_path = cursor->string();
        }
        request.limit = 30U;
        if (const auto* limit = params.find("limit"); limit != nullptr) {
            if (!limit->is_number() || limit->integer() < 1 || limit->integer() > 100)
                throw RpcError{-32602, "limit must be between 1 and 100"};
            request.limit = static_cast<std::size_t>(limit->integer());
        }
        if (const auto* kind = params.find("kind"); kind != nullptr) {
            if (!kind->is_string() || (kind->string() != "header" && kind->string() != "implementation"))
                throw RpcError{-32602, "kind must be header or implementation"};
            request.kind = kind->string() == "header" ? core::GeneratedSourceFileKind::header
                                                      : core::GeneratedSourceFileKind::implementation;
        }
        const auto page = context_.project_state.facade->query()->generated_source_file_page(request);
        if (!page)
            throw RpcError{-32001, "Unable to search generated source files: " + page.error().message};
        JsonValue::Array files;
        files.reserve(page->files.size());
        for (const auto& file : page->files)
            files.push_back(
                object({{"fileId", file.id},
                        {"relativePath", file.relative_path},
                        {"kind", file.kind == core::GeneratedSourceFileKind::header ? "header" : "implementation"}}));
        return object({{"files", std::move(files)},
                       {"hasMore", page->has_more},
                       {"nextAfterPath", page->next_after_path ? JsonValue{*page->next_after_path} : JsonValue{}}});
    }

    /// Reads one generated file layout through its indexed ID or exact path and hydrates only its members.
    /// Type/global/function display labels use bounded batches of indexed primary-key lookups for selected members;
    /// actual emitted marker order is read from this file alone, and unrelated project entities are never enumerated.
    [[nodiscard]] JsonValue generated_source_file_get(const JsonValue& params) const {
        if (!context_.project_state.facade)
            throw RpcError{-32001, "No project is open"};
        const auto query = context_.project_state.facade->query();
        std::optional<core::GeneratedSourceFile> resolved;
        if (const auto* id = params.find("fileId"); id != nullptr) {
            if (!id->is_string() || id->string().empty())
                throw RpcError{-32602, "fileId must be a nonempty string"};
            const auto file = query->generated_source_file(id->string());
            if (!file)
                throw RpcError{-32001, "Unable to read generated source layout: " + file.error().message};
            resolved = *file;
            if (!resolved) {
                const auto type_file = query->data_type_file(id->string());
                if (!type_file)
                    throw RpcError{-32001,
                                   "Unable to resolve the legacy type-file layout: " + type_file.error().message};
                if (type_file->has_value()) {
                    const auto& binding = type_file->value();
                    const auto generic = query->generated_source_file_by_path(binding.relative_path);
                    if (!generic)
                        throw RpcError{-32001, "Unable to resolve the generic layout sharing the legacy type header: " +
                                                   generic.error().message};
                    if (generic->has_value()) {
                        resolved = std::move(**generic);
                    } else {
                        core::GeneratedSourceFile migrated;
                        migrated.id = binding.id;
                        migrated.relative_path = binding.relative_path;
                        migrated.kind = core::GeneratedSourceFileKind::header;
                        migrated.order_mode = core::GeneratedSourceOrderMode::manual;
                        migrated.revision = binding.revision;
                        for (const auto& type_id : binding.type_ids)
                            migrated.members.push_back({core::GeneratedSourceEntityKind::data_type, type_id,
                                                        core::GeneratedSourceEntityRole::declaration});
                        resolved = std::move(migrated);
                    }
                }
            }
        } else if (const auto* path = params.find("relativePath"); path != nullptr) {
            if (!path->is_string() || path->string().empty())
                throw RpcError{-32602, "relativePath must be a nonempty string"};
            const auto file = query->generated_source_file_by_path(path->string());
            if (!file)
                throw RpcError{-32001, "Unable to read generated source layout: " + file.error().message};
            resolved = *file;
            if (!resolved) {
                const auto type_file = query->data_type_file_by_path(path->string());
                if (!type_file)
                    throw RpcError{-32001,
                                   "Unable to resolve the legacy type-file layout: " + type_file.error().message};
                if (type_file->has_value()) {
                    const auto& binding = type_file->value();
                    core::GeneratedSourceFile migrated;
                    migrated.id = binding.id;
                    migrated.relative_path = binding.relative_path;
                    migrated.kind = core::GeneratedSourceFileKind::header;
                    migrated.order_mode = core::GeneratedSourceOrderMode::manual;
                    migrated.revision = binding.revision;
                    for (const auto& type_id : binding.type_ids)
                        migrated.members.push_back({core::GeneratedSourceEntityKind::data_type, type_id,
                                                    core::GeneratedSourceEntityRole::declaration});
                    resolved = std::move(migrated);
                }
            }
        } else {
            throw RpcError{-32602, "fileId or relativePath is required"};
        }
        if (!resolved) {
            const auto* path = params.find("relativePath");
            if (path == nullptr || !path->is_string())
                throw RpcError{-32602, "Unknown generated source file"};
            core::GeneratedSourceFile draft;
            draft.id = "generated-source:" + path->string();
            draft.relative_path = path->string();
            if (draft.relative_path.ends_with(".h"))
                draft.kind = core::GeneratedSourceFileKind::header;
            else if (draft.relative_path.ends_with(".cpp"))
                draft.kind = core::GeneratedSourceFileKind::implementation;
            else
                throw RpcError{-32602, "Generated source layout paths must end in .h or .cpp"};
            if (const auto invalid = core::validate_generated_source_file(draft))
                throw RpcError{-32602, *invalid};
            resolved = std::move(draft);
        }
        if (const auto merged = merge_legacy_type_file_members(query, *resolved); !merged)
            throw RpcError{-32001,
                           "Unable to merge type members into generated source layout: " + merged.error().message};
        const auto source_path = std::filesystem::path{context_.project_state.descriptor.rootPath} / "recode" /
                                 resolved->relative_path;
        auto type_has_source_declaration = std::unordered_map<std::string, bool>{};
        const auto& value = *resolved;
        std::unordered_map<std::string, std::string> type_display_names;
        std::unordered_map<std::string, std::string> global_display_names;
        std::vector<std::string> type_ids;
        std::vector<std::string> global_ids;
        std::vector<std::string> function_ids;
        for (const auto& member : value.members)
            if (member.entity_kind == core::GeneratedSourceEntityKind::data_type)
                type_ids.push_back(member.entity_id);
            else if (member.entity_kind == core::GeneratedSourceEntityKind::global)
                global_ids.push_back(member.entity_id);
            else if (member.entity_kind == core::GeneratedSourceEntityKind::function)
                function_ids.push_back(member.entity_id);
        constexpr std::size_t type_name_batch_size{core::contracts::maximum_project_model_type_size_lookup_count};
        for (std::size_t offset{}; offset < type_ids.size(); offset += type_name_batch_size) {
            const auto count = std::min(type_name_batch_size, type_ids.size() - offset);
            const auto selected_type_ids = std::span<const std::string>{type_ids}.subspan(offset, count);
            if (const auto names = query->data_type_names_checked(selected_type_ids); names)
                for (const auto& name : *names)
                    if (!name.name.empty()) {
                        type_display_names.try_emplace(name.type_id, name.name);
                        // Pointer and array descriptors are represented in C++ as declarators, so their generated
                        // marker has comments only. Zero-sized function-signature and aggregate descriptors can
                        // still produce real aliases/declarations and must remain navigable in the layout editor.
                        const bool has_declaration =
                            name.kind != "pointer" && name.kind != "array" &&
                            !(name.kind == "boolean" || name.name == "float" || name.name == "double" ||
                              name.name == "wchar_t" || name.name == "char8_t" || name.name == "char16_t" ||
                              name.name == "char32_t");
                        type_has_source_declaration.try_emplace(name.type_id, has_declaration);
                    }
        }
        constexpr std::size_t global_name_batch_size{core::contracts::maximum_project_model_symbol_name_lookup_count};
        for (std::size_t offset{}; offset < global_ids.size(); offset += global_name_batch_size) {
            const auto count = std::min(global_name_batch_size, global_ids.size() - offset);
            const auto selected_global_ids = std::span<const std::string>{global_ids}.subspan(offset, count);
            if (const auto names = query->symbol_names_checked(selected_global_ids); names)
                for (const auto& name : *names)
                    if (!name.name.empty())
                        global_display_names.try_emplace(name.symbol_id, name.name);
        }
        // User renames are source presentation overrides; apply them only to the file's bounded global member set.
        for (const auto& global_id : global_ids)
            if (const auto renamed = context_.source_state.global_renames.find(global_id);
                renamed != context_.source_state.global_renames.end())
                if (const auto current_name = global_display_names.find(global_id);
                    current_name != global_display_names.end() &&
                    global_name_override_matches(current_name->second, renamed->second))
                    current_name->second = renamed->second.second;
        std::unordered_map<std::string, std::string> function_display_names;
        if (!function_ids.empty()) {
            const auto source_text_context = generated_source_text_context(query, {}, false, false);
            constexpr std::size_t function_name_batch_size{
                core::contracts::maximum_function_identity_metadata_batch_size};
            for (std::size_t offset{}; offset < function_ids.size(); offset += function_name_batch_size) {
                const auto count = std::min(function_name_batch_size, function_ids.size() - offset);
                const auto selected_function_ids = std::span<const std::string>{function_ids}.subspan(offset, count);
                const auto names = query->function_metadata_by_identity(selected_function_ids);
                if (!names)
                    throw RpcError{-32001, "Unable to read generated function display names: " + names.error().message};
                for (const auto& name : *names) {
                    const auto function_id = name.identity.value();
                    const auto rename = context_.source_state.function_renames.find(function_id);
                    const auto& effective_name = rename == context_.source_state.function_renames.end()
                                                     ? name.name
                                                     : rename->second.second;
                    function_display_names.insert_or_assign(
                        function_id,
                        TypeRendering::source_qualified_function_name(
                            effective_name, name.namespace_name, source_text_context.source_namespace_name));
                }
            }
        }
        include_materialized_type_declarations(source_path, type_has_source_declaration, std::addressof(*resolved));
        JsonValue::Array members;
        members.reserve(value.members.size());
        for (std::size_t ordinal = 0U; ordinal < value.members.size(); ++ordinal) {
            const auto& member = value.members[ordinal];
            auto serialized =
                object({{"entityKind", std::string{core::generated_source_entity_kind_name(member.entity_kind)}},
                        {"entityId", member.entity_id},
                        {"role", std::string{core::generated_source_entity_role_name(member.role)}},
                        {"ordinal", static_cast<std::int64_t>(ordinal)}});
            if (const auto display_name = type_display_names.find(member.entity_id);
                member.entity_kind == core::GeneratedSourceEntityKind::data_type &&
                display_name != type_display_names.end())
                serialized.object().emplace("displayName", display_name->second);
            if (const auto display_name = global_display_names.find(member.entity_id);
                member.entity_kind == core::GeneratedSourceEntityKind::global &&
                display_name != global_display_names.end())
                serialized.object().emplace("displayName", display_name->second);
            if (const auto display_name = function_display_names.find(member.entity_id);
                member.entity_kind == core::GeneratedSourceEntityKind::function &&
                display_name != function_display_names.end())
                serialized.object().emplace("displayName", display_name->second);
            if (const auto has_declaration = type_has_source_declaration.find(member.entity_id);
                member.entity_kind == core::GeneratedSourceEntityKind::data_type &&
                has_declaration != type_has_source_declaration.end())
                serialized.object().emplace("hasSourceDeclaration", has_declaration->second);
            members.push_back(std::move(serialized));
        }
        const auto path = std::filesystem::path{value.relative_path};
        return object(
            {{"fileId", value.id},
             {"relativePath", value.relative_path},
             {"absolutePath",
              (std::filesystem::path{context_.project_state.descriptor.rootPath} / "recode" / path).generic_string()},
             {"kind", value.kind == core::GeneratedSourceFileKind::header ? "header" : "implementation"},
             {"orderMode", value.order_mode == core::GeneratedSourceOrderMode::automatic ? "automatic" : "manual"},
             {"sortKey", value.sort_key},
             {"groupByNamespace", value.group_by_namespace},
             {"namespaceOrder",
              [&] {
                  JsonValue::Array order;
                  for (const auto& item : value.namespace_order)
                      order.emplace_back(item);
                  return JsonValue{std::move(order)};
              }()},
             {"members", std::move(members)},
             {"readonly", true},
             {"revision", static_cast<std::int64_t>(value.revision)}});
    }

    /// Reads one global's editable presentation and indexed generated-file assignment.
    /// Expected work is one stable symbol identity lookup, one member-owner lookup, and bounded type metadata.
    [[nodiscard]] JsonValue global_get(const JsonValue& params) const {
        if (!context_.project_state.facade)
            throw RpcError{-32001, "No project is open"};
        const auto entity_id = required_string(params, "globalId");
        const auto query = context_.project_state.facade->query();
        const auto declaration_id = canonical_global_symbol_id(query, entity_id);
        auto selected = query->symbol_by_identity(entity_id);
        const auto is_global = [](const std::optional<core::Symbol>& symbol) {
            return symbol && (symbol->kind == core::SymbolKind::data || symbol->kind == core::SymbolKind::label);
        };
        if (!is_global(selected))
            selected = query->symbol_by_identity(declaration_id);
        auto cached_symbol = known_generated_global_symbol(query, entity_id);
        if (!cached_symbol && declaration_id != entity_id)
            cached_symbol = known_generated_global_symbol(query, declaration_id);
        if (!is_global(selected) && !cached_symbol)
            throw RpcError{-32602, "Unknown global identity: " + entity_id};
        std::string name = is_global(selected) ? selected->name : cached_symbol->name;
        const std::string namespace_name =
            is_global(selected) ? selected->namespace_name : cached_symbol->namespace_name;
        if (const auto renamed = context_.source_state.global_renames.find(entity_id);
            renamed != context_.source_state.global_renames.end() && global_name_override_matches(name, renamed->second))
            name = renamed->second.second;
        else if (const auto renamed = context_.source_state.global_renames.find(declaration_id);
                 renamed != context_.source_state.global_renames.end() &&
                 global_name_override_matches(name, renamed->second))
            name = renamed->second.second;
        std::string type_id = is_global(selected) && selected->data_type ? selected->data_type->value() : std::string{};
        if (type_id.empty() && cached_symbol)
            type_id = cached_symbol->type_id;
        if (const auto override = context_.source_state.global_type_overrides.find(entity_id);
            override != context_.source_state.global_type_overrides.end())
            type_id = override->second;
        else if (const auto override = context_.source_state.global_type_overrides.find(declaration_id);
                 override != context_.source_state.global_type_overrides.end())
            type_id = override->second;
        std::string relative_path;
        std::string owner_member_id;
        if (const auto owner = generated_global_file_owner(query, entity_id, declaration_id, owner_member_id))
            relative_path = owner->relative_path;
        return object({{"id", declaration_id},
                       {"name", std::move(name)},
                       {"namespaceName", namespace_name},
                       {"typeId", std::move(type_id)},
                       {"relativePath", std::move(relative_path)}});
    }

    /// Persists layout settings on the selected physical file and its manual member order.
    /// The event delta is bounded by one file and its members; it never walks other project entities.
    [[nodiscard]] JsonValue generated_source_file_layout_set(const JsonValue& params) {
        if (!context_.project_state.facade)
            throw RpcError{-32001, "No project is open"};
        std::scoped_lock publication_lock{context_.source_publication_mutex};
        const auto id = required_string(params, "fileId");
        const auto query = context_.project_state.facade->query();
        const auto selected = query->generated_source_file(id);
        if (!selected)
            throw RpcError{-32001, "Unable to read generated source layout: " + selected.error().message};
        core::GeneratedSourceFile file;
        if (selected->has_value()) {
            file = selected->value();
        } else {
            const auto legacy = query->data_type_file(id);
            if (!legacy)
                throw RpcError{-32001, "Unable to resolve the legacy type-file layout: " + legacy.error().message};
            if (legacy->has_value()) {
                const auto& binding = legacy->value();
                const auto generic = query->generated_source_file_by_path(binding.relative_path);
                if (!generic)
                    throw RpcError{-32001, "Unable to resolve the generic layout sharing the legacy type header: " +
                                               generic.error().message};
                if (generic->has_value()) {
                    file = std::move(**generic);
                } else {
                    file.id = binding.id;
                    file.relative_path = binding.relative_path;
                    file.kind = core::GeneratedSourceFileKind::header;
                    file.order_mode = core::GeneratedSourceOrderMode::manual;
                    file.revision = binding.revision;
                    for (const auto& type_id : binding.type_ids)
                        file.members.push_back({core::GeneratedSourceEntityKind::data_type, type_id,
                                                core::GeneratedSourceEntityRole::declaration});
                }
            } else if (id.starts_with("generated-source:user:")) {
                constexpr std::string_view user_file_prefix{"generated-source:user:"};
                file.id = id;
                file.relative_path = id.substr(user_file_prefix.size());
                if (file.relative_path.ends_with(".h"))
                    file.kind = core::GeneratedSourceFileKind::header;
                else if (file.relative_path.ends_with(".cpp"))
                    file.kind = core::GeneratedSourceFileKind::implementation;
                else
                    throw RpcError{-32602, "Generated source layout paths must end in .h or .cpp"};
                if (const auto invalid = core::validate_generated_source_file(file))
                    throw RpcError{-32602, *invalid};
            } else if (id.starts_with("generated-source:")) {
                file.id = id;
                file.relative_path = id.substr(std::string_view{"generated-source:"}.size());
                if (file.relative_path.ends_with(".h"))
                    file.kind = core::GeneratedSourceFileKind::header;
                else if (file.relative_path.ends_with(".cpp"))
                    file.kind = core::GeneratedSourceFileKind::implementation;
                else
                    throw RpcError{-32602, "Generated source layout paths must end in .h or .cpp"};
                if (const auto invalid = core::validate_generated_source_file(file))
                    throw RpcError{-32602, *invalid};
            } else {
                throw RpcError{-32602, "Unknown generated source file: " + id};
            }
        }
        if (const auto merged = merge_legacy_type_file_members(query, file); !merged)
            throw RpcError{-32001,
                           "Unable to merge type members into generated source layout: " + merged.error().message};
        if (const auto* expected = params.find("expectedRevision"); expected != nullptr) {
            if (!expected->is_number() || expected->integer() < 0 ||
                static_cast<std::uint64_t>(expected->integer()) != file.revision)
                throw RpcError{-32602, "Stale generated source layout revision for " + id};
        }
        if (const auto* order_mode = params.find("orderMode"); order_mode != nullptr) {
            if (!order_mode->is_string() || (order_mode->string() != "automatic" && order_mode->string() != "manual"))
                throw RpcError{-32602, "orderMode must be automatic or manual"};
            file.order_mode = order_mode->string() == "automatic" ? core::GeneratedSourceOrderMode::automatic
                                                                  : core::GeneratedSourceOrderMode::manual;
        }
        if (const auto* sort_key = params.find("sortKey"); sort_key != nullptr) {
            if (!sort_key->is_string() || sort_key->string() != "name")
                throw RpcError{-32602, "sortKey currently supports only name"};
            file.sort_key = sort_key->string();
        }
        if (const auto* grouped = params.find("groupByNamespace"); grouped != nullptr) {
            if (!grouped->is_boolean())
                throw RpcError{-32602, "groupByNamespace must be a boolean"};
            file.group_by_namespace = grouped->boolean();
        }
        if (const auto* namespaces = params.find("namespaceOrder"); namespaces != nullptr) {
            if (!namespaces->is_array() || namespaces->array().size() > 4096U)
                throw RpcError{-32602, "namespaceOrder must be an array of at most 4096 strings"};
            file.namespace_order.clear();
            for (const auto& item : namespaces->array()) {
                if (!item.is_string())
                    throw RpcError{-32602, "namespaceOrder entries must be strings"};
                file.namespace_order.push_back(item.string());
            }
        }
        if (file.order_mode == core::GeneratedSourceOrderMode::manual) {
            // Namespace grouping is an automatic-sort option. Ignore stale grouping settings from older clients.
            file.group_by_namespace = false;
            file.namespace_order.clear();
        }
        if (const auto* ordering = params.find("memberOrder"); ordering != nullptr) {
            if (!ordering->is_array() || ordering->array().size() != file.members.size())
                throw RpcError{-32602, "memberOrder must contain every current member exactly once"};
            std::vector<core::GeneratedSourceFileMember> next_members;
            next_members.reserve(ordering->array().size());
            for (const auto& item : ordering->array()) {
                const auto* kind = item.find("entityKind");
                const auto* entity_id = item.find("entityId");
                const auto* role = item.find("role");
                if (!item.is_object() || kind == nullptr || !kind->is_string() || entity_id == nullptr ||
                    !entity_id->is_string() || role == nullptr || !role->is_string())
                    throw RpcError{-32602, "memberOrder entries require entityKind, entityId, and role"};
                const auto parsed_kind = core::generated_source_entity_kind_from_name(kind->string());
                const auto parsed_role = core::generated_source_entity_role_from_name(role->string());
                if (!parsed_kind || !parsed_role)
                    throw RpcError{-32602, "memberOrder contains an unknown entity kind or role"};
                next_members.push_back({*parsed_kind, entity_id->string(), *parsed_role});
            }
            auto expected_members = file.members;
            auto actual_members = next_members;
            std::ranges::sort(expected_members);
            std::ranges::sort(actual_members);
            if (expected_members != actual_members)
                throw RpcError{-32602, "memberOrder must contain every current member exactly once"};
            file.members = std::move(next_members);
            file.order_mode = core::GeneratedSourceOrderMode::manual;
        }
        if (file.order_mode == core::GeneratedSourceOrderMode::manual) {
            file.group_by_namespace = false;
            file.namespace_order.clear();
        }

        // A legacy type-file binding may have been reassigned while its migrated source-layout row still owns the
        // same declarations. Moving those members into this physical header must update every old owner in the same
        // event batch; otherwise the unique member-owner index correctly rejects the target snapshot. Bound the
        // extra work by the old file/member totals so a layout edit cannot turn into a project-wide rewrite.
        std::set<core::GeneratedSourceFileMember> target_members(file.members.begin(), file.members.end());
        std::set<std::string, std::less<>> old_owner_ids;
        std::vector<core::GeneratedSourceFileMember> target_member_page(target_members.begin(), target_members.end());
        constexpr auto owner_batch_size = core::contracts::maximum_generated_source_member_owner_batch_size;
        for (std::size_t offset{}; offset < target_member_page.size(); offset += owner_batch_size) {
            const auto count = std::min(owner_batch_size, target_member_page.size() - offset);
            const auto owners = query->generated_source_member_owners(
                std::span<const core::GeneratedSourceFileMember>{target_member_page}.subspan(offset, count));
            if (!owners)
                throw RpcError{-32001,
                               "Unable to resolve current generated-source layout owners: " + owners.error().message};
            for (const auto& owner : *owners)
                if (owner.file_id != file.id)
                    old_owner_ids.emplace(owner.file_id);
        }
        constexpr std::size_t maximum_relocated_owner_files{256U};
        constexpr std::size_t maximum_relocated_owner_members{50'000U};
        if (old_owner_ids.size() > maximum_relocated_owner_files)
            throw RpcError{-32602, "Moving these generated-source members would update more than 256 owner files."};
        std::vector<std::string> old_owner_page(old_owner_ids.begin(), old_owner_ids.end());
        std::vector<core::GeneratedSourceFile> files_to_upsert;
        std::vector<core::GeneratedSourceFile> changed_owner_files;
        std::vector<std::string> files_to_remove;
        std::vector<std::pair<std::string, std::string>> removed_owner_paths;
        std::size_t relocated_owner_member_count{};
        constexpr auto file_batch_size = core::contracts::maximum_generated_source_file_identity_batch_size;
        for (std::size_t offset{}; offset < old_owner_page.size(); offset += file_batch_size) {
            const auto count = std::min(file_batch_size, old_owner_page.size() - offset);
            const auto owners = query->generated_source_files_by_identity(
                std::span<const std::string>{old_owner_page}.subspan(offset, count));
            if (!owners)
                throw RpcError{-32001,
                               "Unable to load current generated-source owner files: " + owners.error().message};
            for (auto owner_file : *owners) {
                if (owner_file.members.size() > maximum_relocated_owner_members - relocated_owner_member_count)
                    throw RpcError{-32602,
                                   "Moving these generated-source members would rewrite more than 50000 old-owner "
                                   "members; no layout was changed."};
                relocated_owner_member_count += owner_file.members.size();
                std::erase_if(owner_file.members, [&](const auto& member) { return target_members.contains(member); });
                if (owner_file.members.empty()) {
                    files_to_remove.push_back(owner_file.id);
                    removed_owner_paths.emplace_back(owner_file.id, owner_file.relative_path);
                } else {
                    changed_owner_files.push_back(owner_file);
                    files_to_upsert.push_back(std::move(owner_file));
                }
            }
        }
        files_to_upsert.push_back(file);
        if (files_to_upsert.size() + files_to_remove.size() > maximum_relocated_owner_files + 1U)
            throw RpcError{-32602, "Generated-source layout mutation exceeds the 257-file synchronous limit."};
        const auto committed = context_.project_state.facade->mutate_generated_source_files(
            std::move(files_to_upsert), std::move(files_to_remove), query->current_revision());
        if (!committed)
            throw RpcError{-32001, "Unable to save generated source layout: " + committed.error().message};
        std::vector<std::string> changed_files;
        std::vector<std::string> removed_files;
        std::vector<std::string> invalidated_files;
        const auto updated_query = context_.project_state.facade->query();
        const auto updated_file = updated_query->generated_source_file(id);
        if (!updated_file)
            throw RpcError{-32001,
                           "Unable to reload the updated generated source layout: " + updated_file.error().message};
        const auto publish_layout = [this](const core::GeneratedSourceFile& layout) {
            const bool owns_globals = std::ranges::any_of(layout.members, [](const auto& member) {
                return member.entity_kind == core::GeneratedSourceEntityKind::global &&
                       member.role == core::GeneratedSourceEntityRole::declaration;
            });
            const bool owns_types = std::ranges::any_of(layout.members, [](const auto& member) {
                return member.entity_kind == core::GeneratedSourceEntityKind::data_type &&
                       member.role == core::GeneratedSourceEntityRole::declaration;
            });
            const bool owns_functions = std::ranges::any_of(layout.members, [](const auto& member) {
                return member.entity_kind == core::GeneratedSourceEntityKind::function;
            });
            ArtifactChangeSet changes;
            const auto kind_count = static_cast<unsigned>(owns_globals) + static_cast<unsigned>(owns_types) +
                                    static_cast<unsigned>(owns_functions);
            if (layout.kind == core::GeneratedSourceFileKind::header && kind_count > 1U)
                changes = publish_mixed_header_file_layout(layout);
            else if (owns_globals)
                changes = publish_global_file_layout(layout);
            else if (owns_types)
                changes = publish_type_header(layout.id, {});
            else if (owns_functions) {
                publish_function_file_layout(layout);
                changes.changed_files.push_back(layout.relative_path);
                changes.invalidated_files.push_back(layout.relative_path);
                changes.source_version = source_version();
                changes.revision = changes.source_version;
            }
            return changes;
        };
        if (updated_file->has_value()) {
            auto published = publish_layout(updated_file->value());
            changed_files = std::move(published.changed_files);
            removed_files = std::move(published.removed_files);
            invalidated_files = std::move(published.invalidated_files);
        }
        for (const auto& owner_file : changed_owner_files) {
            const auto published = publish_layout(owner_file);
            const auto append_paths = [](std::vector<std::string>& destination, const std::vector<std::string>& paths) {
                for (const auto& path : paths)
                    if (std::ranges::find(destination, path) == destination.end())
                        destination.push_back(path);
            };
            append_paths(changed_files, published.changed_files);
            append_paths(removed_files, published.removed_files);
            append_paths(invalidated_files, published.invalidated_files);
        }
        for (const auto& [owner_id, relative_path] : removed_owner_paths) {
            static_cast<void>(owner_id);
            const auto path = std::filesystem::path{context_.project_state.descriptor.rootPath} / "recode" /
                              std::filesystem::path{relative_path};
            if (source::GeneratedSourceRepository::remove_generated_file(path)) {
                if (std::ranges::find(removed_files, relative_path) == removed_files.end())
                    removed_files.push_back(relative_path);
                if (std::ranges::find(invalidated_files, relative_path) == invalidated_files.end())
                    invalidated_files.push_back(relative_path);
            }
        }
        return object({{"fileId", id},
                       {"revision", static_cast<std::int64_t>(committed->value)},
                       {"sourceVersion", static_cast<std::int64_t>(source_version())},
                       {"entityId", id},
                       {"changedFiles",
                        [&] {
                            JsonValue::Array values;
                            for (auto& path : changed_files)
                                values.emplace_back(std::move(path));
                            return JsonValue{std::move(values)};
                        }()},
                       {"removedFiles",
                        [&] {
                            JsonValue::Array values;
                            for (auto& path : removed_files)
                                values.emplace_back(std::move(path));
                            return JsonValue{std::move(values)};
                        }()},
                       {"invalidatedFiles", [&] {
                            JsonValue::Array values;
                            for (auto& path : invalidated_files)
                                values.emplace_back(std::move(path));
                            return JsonValue{std::move(values)};
                        }()}});
    }

    /// Moves one function declaration or definition to a managed file and synchronously republishes affected files.
    /// Ownership reads and writes are indexed by exact function role; work is bounded by the two affected files.
    /// Finds directly affected function bodies from exact indexed references, including users omitted by older or
    /// incomplete durable dependency records. Work is bounded by target references and affected source addresses; no
    /// function or instruction catalog is scanned.
    [[nodiscard]] std::set<std::string, std::less<>>
    function_users_from_reference_targets(const std::shared_ptr<const core::contracts::IProjectQuery>& query,
                                          std::span<const core::Address> target_addresses,
                                          std::size_t maximum_reference_count = 50'000U) const {
        if (!query)
            throw RpcError{-32001, "Unable to resolve direct reference users without a pinned project query."};
        constexpr std::size_t maximum_target_batch{512U};
        constexpr std::size_t reference_page_size{64U};
        std::vector<core::Address> unique_targets{target_addresses.begin(), target_addresses.end()};
        std::ranges::sort(unique_targets);
        unique_targets.erase(std::unique(unique_targets.begin(), unique_targets.end()), unique_targets.end());

        std::vector<core::Address> source_addresses;
        for (std::size_t target_offset{}; target_offset < unique_targets.size();
             target_offset += maximum_target_batch) {
            const auto target_count = std::min(maximum_target_batch, unique_targets.size() - target_offset);
            const auto targets = std::span<const core::Address>{unique_targets}.subspan(target_offset, target_count);
            std::vector<std::optional<std::size_t>> expected_totals(target_count);
            for (std::size_t reference_offset{};; reference_offset += reference_page_size) {
                const auto pages = query->references_to_pages(targets, reference_offset, reference_page_size);
                if (!pages)
                    throw RpcError{-32001,
                                   "Unable to read indexed references to a moved entity: " + pages.error().message};
                if (pages->size() != target_count)
                    throw RpcError{-32001, "Indexed target-reference batch returned an incomplete address set."};
                bool has_more{};
                for (std::size_t index{}; index < pages->size(); ++index) {
                    const auto& page = (*pages)[index];
                    if (page.offset != reference_offset || !page.total_count_is_exact ||
                        reference_offset > page.total_count ||
                        (expected_totals[index] && *expected_totals[index] != page.total_count) ||
                        page.references.size() != std::min(reference_page_size, page.total_count - reference_offset))
                        throw RpcError{-32001,
                                       "Indexed target-reference pages are incomplete or changed during the move."};
                    expected_totals[index] = page.total_count;
                    if (page.references.size() > maximum_reference_count - source_addresses.size())
                        throw RpcError{-32001, "The affected reference set exceeds the synchronous 50000-row limit; "
                                               "no file locations were changed."};
                    for (const auto& reference : page.references)
                        source_addresses.push_back(reference.source);
                    has_more = has_more || reference_offset + page.references.size() < page.total_count;
                }
                if (!has_more)
                    break;
            }
        }

        std::ranges::sort(source_addresses);
        source_addresses.erase(std::unique(source_addresses.begin(), source_addresses.end()), source_addresses.end());
        std::set<std::string, std::less<>> function_ids;
        for (std::size_t offset{}; offset < source_addresses.size(); offset += maximum_target_batch) {
            const auto count = std::min(maximum_target_batch, source_addresses.size() - offset);
            const auto owners = query->function_candidates_containing_batch(
                std::span<const core::Address>{source_addresses}.subspan(offset, count));
            if (!owners)
                throw RpcError{-32001, "Unable to resolve function owners for moved-entity references: " +
                                           owners.error().message};
            for (const auto& owner : *owners) {
                if (owner.address_index >= count)
                    throw RpcError{-32001, "Function-owner lookup returned an invalid reference-source index."};
                function_ids.emplace(owner.function.key.entity.value());
            }
        }
        return function_ids;
    }

    /// Changes one entity role's assigned generated file and republishes only that file and direct dependents.
    [[nodiscard]] JsonValue generated_source_entity_location_set(const JsonValue& params,
                                                                 bool allow_partial_dependency_coverage = false) {
        if (!context_.project_state.facade)
            throw RpcError{-32001, "No project is open"};
        const auto entity_kind = required_string(params, "entityKind");
        if (entity_kind == "global")
            return generated_global_entity_location_set(params);
        if (entity_kind == "type") {
            const auto* role = params.find("role");
            if (role == nullptr || !role->is_string() || role->string() != "declaration")
                throw RpcError{-32602, "Data types only support the declaration role."};
            const auto entity_id = required_string(params, "entityId");
            const auto relative_path = required_string(params, "relativePath");
            const auto query = context_.project_state.facade->query();
            const auto snapshot = query ? query->pinned_snapshot() : nullptr;
            if (!snapshot)
                throw RpcError{-32001, "Unable to pin the project query for data-type file reassignment."};
            const auto selected_type = snapshot->data_type(entity_id);
            if (!selected_type)
                throw RpcError{-32602, "Unknown data type identity: " + entity_id};
            std::string current_type_path;
            const auto current_type_owner = snapshot->generated_source_file_for_member(
                core::GeneratedSourceEntityKind::data_type, entity_id, core::GeneratedSourceEntityRole::declaration);
            if (!current_type_owner)
                throw RpcError{-32001,
                               "Unable to resolve the current type header: " + current_type_owner.error().message};
            if (current_type_owner->has_value()) {
                current_type_path = current_type_owner->value().relative_path;
            } else if (!selected_type->file_id.empty()) {
                const auto legacy_owner = snapshot->data_type_file(selected_type->file_id);
                if (!legacy_owner)
                    throw RpcError{-32001,
                                   "Unable to resolve the current legacy type header: " + legacy_owner.error().message};
                if (legacy_owner->has_value())
                    current_type_path = legacy_owner->value().relative_path;
            }
            if (current_type_path == relative_path) {
                auto unchanged = ArtifactChangeSet{};
                unchanged.source_version = source_version();
                unchanged.revision = unchanged.source_version;
                auto result = unchanged.to_json().object();
                result.emplace("entityId", entity_id);
                result.emplace("fileId", current_type_owner->has_value() ? current_type_owner->value().id
                                                                         : selected_type->file_id);
                return JsonValue{std::move(result)};
            }

            // A type-path change updates includes in function declarations that use the type. Discover only those
            // owners through the persistent reverse dependency index, and complete all bounds checks before moving
            // any file membership. Semantic type edits still use their normal dependency invalidation path.
            std::set<std::string> dependent_file_ids;
            std::optional<std::string> after_function_id;
            std::size_t candidate_count{};
            constexpr std::size_t maximum_candidates{10'000U};
            constexpr std::size_t maximum_files{256U};
            constexpr std::uint32_t dependency_page_size{500U};
            constexpr auto function_batch_size = core::contracts::maximum_function_snapshot_identity_batch_size;
            constexpr auto owner_batch_size = core::contracts::maximum_generated_source_member_owner_batch_size;
            const auto dependency_coverage = context_.project_state.facade->runtime_dependency_coverage_summary();
            if (!dependency_coverage)
                throw RpcError{-32001,
                               "Unable to verify source dependency coverage: " + dependency_coverage.error().message};
            if (dependency_coverage->indexed_revision != snapshot->current_revision().value)
                throw RpcError{-32001, "The dependency index is stale for the current project revision; "
                                       "the data-type location was not changed."};
            if (!allow_partial_dependency_coverage &&
                dependency_coverage->artifact_ready_functions > dependency_coverage->complete_functions)
                throw RpcError{-32001, "Published function sources are not fully represented in the current dependency "
                                       "index; the data-type location was not changed."};
            do {
                const auto page = context_.project_state.facade->dependent_functions(
                    {decompilation_index::DependencyEntityKind::data_type, entity_id, {}},
                    after_function_id.value_or(std::string{}), dependency_page_size);
                if (!page)
                    throw RpcError{-32001, "Unable to resolve dependent function headers: " + page.error().message};
                if (page->indexed_revision != snapshot->current_revision().value)
                    throw RpcError{-32001, "Function type-use indexing is stale for the current project revision; "
                                           "the data-type location was not changed."};
                if (page->function_identities.size() > maximum_candidates - candidate_count)
                    throw RpcError{-32001, "Moving this type would synchronously update more than 10000 function-use "
                                           "candidates; no file locations were changed."};
                candidate_count += page->function_identities.size();
                for (std::size_t offset{}; offset < page->function_identities.size(); offset += function_batch_size) {
                    const auto count = std::min(function_batch_size, page->function_identities.size() - offset);
                    const auto functions = snapshot->function_snapshots_by_identity(
                        std::span<const std::string>{page->function_identities}.subspan(offset, count));
                    if (!functions)
                        throw RpcError{-32001, "Unable to inspect dependent functions: " + functions.error().message};
                    std::vector<core::GeneratedSourceFileMember> members;
                    members.reserve(functions->size());
                    for (const auto& function : *functions)
                        members.push_back({core::GeneratedSourceEntityKind::function, function.key.entity.value(),
                                           core::GeneratedSourceEntityRole::declaration});
                    for (std::size_t owner_offset{}; owner_offset < members.size(); owner_offset += owner_batch_size) {
                        const auto owner_count = std::min(owner_batch_size, members.size() - owner_offset);
                        const auto owners = snapshot->generated_source_member_owners(
                            std::span<const core::GeneratedSourceFileMember>{members}.subspan(owner_offset,
                                                                                              owner_count));
                        if (!owners)
                            throw RpcError{-32001, "Unable to resolve dependent function header owners: " +
                                                       owners.error().message};
                        for (const auto& owner : *owners) {
                            dependent_file_ids.emplace(owner.file_id);
                            if (dependent_file_ids.size() > maximum_files)
                                throw RpcError{-32001, "Moving this type would synchronously update more than 256 "
                                                       "function header files; no file locations were changed."};
                        }
                    }
                }
                after_function_id = page->next_cursor;
            } while (after_function_id.has_value());

            std::vector<std::string> dependent_file_id_list(dependent_file_ids.begin(), dependent_file_ids.end());
            std::vector<core::GeneratedSourceFile> dependent_files;
            dependent_files.reserve(dependent_file_id_list.size());
            for (std::size_t offset{}; offset < dependent_file_id_list.size();
                 offset += core::contracts::maximum_generated_source_file_identity_batch_size) {
                const auto count = std::min(core::contracts::maximum_generated_source_file_identity_batch_size,
                                            dependent_file_id_list.size() - offset);
                const auto files = snapshot->generated_source_files_by_identity(
                    std::span<const std::string>{dependent_file_id_list}.subspan(offset, count));
                if (!files)
                    throw RpcError{-32001,
                                   "Unable to load dependent generated header layouts: " + files.error().message};
                dependent_files.insert(dependent_files.end(), files->begin(), files->end());
            }
            std::size_t affected_member_count{};
            for (const auto& file : dependent_files) {
                if (file.kind != core::GeneratedSourceFileKind::header ||
                    std::ranges::none_of(file.members, [](const auto& member) {
                        return member.entity_kind == core::GeneratedSourceEntityKind::function &&
                               member.role == core::GeneratedSourceEntityRole::declaration;
                    }))
                    throw RpcError{-32001, "A dependent function has no registered declaration header."};
                affected_member_count += file.members.size();
                if (affected_member_count > maximum_candidates)
                    throw RpcError{-32001,
                                   "Dependent headers contain more than 10000 members; the type location was not "
                                   "changed."};
            }

            std::scoped_lock publication_lock{context_.source_publication_mutex};
            auto result = type_rpc_service().type_update(
                object({{"typeId", entity_id},
                        {"relativePath", relative_path},
                        {"expectedRevision", static_cast<std::int64_t>(selected_type->revision)}}),
                false, false, true, false);
            const auto append_paths = [&result](std::string_view key, const std::vector<std::string>& paths) {
                auto& destination = result.object().at(std::string{key}).array();
                for (const auto& path : paths)
                    if (std::ranges::none_of(destination, [&](const auto& entry) {
                            return entry.is_string() && entry.string() == path;
                        }))
                        destination.emplace_back(path);
            };
            const auto updated_query = context_.project_state.facade->query();
            for (const auto& stale_file : dependent_files) {
                const auto current_file = updated_query->generated_source_file(stale_file.id);
                if (!current_file)
                    throw RpcError{-32001,
                                   "Unable to reload a dependent generated header: " + current_file.error().message};
                if (!current_file->has_value())
                    continue;
                const auto& file = current_file->value();
                const auto owns_kind = [&](core::GeneratedSourceEntityKind kind) {
                    return std::ranges::any_of(file.members, [&](const auto& member) {
                        return member.entity_kind == kind &&
                               member.role == core::GeneratedSourceEntityRole::declaration;
                    });
                };
                const auto kind_count = static_cast<unsigned>(owns_kind(core::GeneratedSourceEntityKind::data_type)) +
                                        static_cast<unsigned>(owns_kind(core::GeneratedSourceEntityKind::global)) +
                                        static_cast<unsigned>(owns_kind(core::GeneratedSourceEntityKind::function));
                ArtifactChangeSet changes;
                if (kind_count > 1)
                    changes = publish_mixed_header_file_layout(file);
                else {
                    publish_function_file_layout(file);
                    changes.changed_files.push_back(file.relative_path);
                    changes.invalidated_files.push_back(file.relative_path);
                }
                append_paths("changedFiles", changes.changed_files);
                append_paths("removedFiles", changes.removed_files);
                append_paths("invalidatedFiles", changes.invalidated_files);
            }
            if (!current_type_path.empty()) {
                const auto publish_previous_path = [&](std::string_view file_id) {
                    const auto changes = publish_type_header(file_id, {});
                    append_paths("changedFiles", changes.changed_files);
                    append_paths("removedFiles", changes.removed_files);
                    append_paths("invalidatedFiles", changes.invalidated_files);
                };
                bool previous_owner_found{};
                if (current_type_owner->has_value()) {
                    const auto previous = updated_query->generated_source_file(current_type_owner->value().id);
                    if (!previous)
                        throw RpcError{-32001, "Unable to reload the old type header: " + previous.error().message};
                    if (previous->has_value()) {
                        publish_previous_path(current_type_owner->value().id);
                        previous_owner_found = true;
                    }
                }
                if (!previous_owner_found) {
                    const auto legacy = updated_query->data_type_file_by_path(current_type_path);
                    if (!legacy)
                        throw RpcError{-32001,
                                       "Unable to reload the old legacy type header: " + legacy.error().message};
                    if (legacy->has_value()) {
                        publish_previous_path(legacy->value().id);
                        previous_owner_found = true;
                    }
                }
                if (!previous_owner_found) {
                    const auto old_path = std::filesystem::path{context_.project_state.descriptor.rootPath} / "recode" /
                                          current_type_path;
                    if (source::GeneratedSourceRepository::remove_generated_file(old_path)) {
                        append_paths("removedFiles", {current_type_path});
                        append_paths("invalidatedFiles", {current_type_path});
                    }
                }
            }
            result.object()["sourceVersion"] = static_cast<std::int64_t>(source_version());
            result.object()["revision"] = static_cast<std::int64_t>(source_version());
            return result;
        }
        if (entity_kind != "function")
            throw RpcError{-32602, "source/entity/location/set currently accepts function and global entities."};
        const auto entity_id = required_string(params, "entityId");
        const auto* role_value = params.find("role");
        if (role_value == nullptr || !role_value->is_string() ||
            (role_value->string() != "declaration" && role_value->string() != "definition"))
            throw RpcError{-32602, "role must be declaration or definition"};
        const auto role = role_value->string() == "declaration" ? core::GeneratedSourceEntityRole::declaration
                                                                : core::GeneratedSourceEntityRole::definition;
        const auto* path_value = params.find("relativePath");
        if (path_value == nullptr || !path_value->is_string())
            throw RpcError{-32602, "Missing or invalid parameter: relativePath"};
        const auto relative_path = path_value->string();
        const bool remove_declaration = role == core::GeneratedSourceEntityRole::declaration && relative_path.empty();
        if (relative_path.empty() && !remove_declaration)
            throw RpcError{-32602, "A function definition path must not be empty."};
        const auto file_kind = role == core::GeneratedSourceEntityRole::declaration
                                   ? core::GeneratedSourceFileKind::header
                                   : core::GeneratedSourceFileKind::implementation;
        if (!remove_declaration) {
            core::GeneratedSourceFile validator;
            validator.id = "generated-source:path-validation";
            validator.relative_path = relative_path;
            validator.kind = file_kind;
            if (const auto invalid = core::validate_generated_source_file(validator))
                throw RpcError{-32602, *invalid};
        }

        const auto query = context_.project_state.facade->query();
        const auto snapshot = query ? query->pinned_snapshot() : nullptr;
        if (!snapshot)
            throw RpcError{-32001, "Unable to pin the project query for function file reassignment."};
        const auto selected = snapshot->function_by_identity(entity_id);
        if (!selected)
            throw RpcError{-32001, "Unable to resolve function identity: " + selected.error().message};
        if (!selected->has_value())
            throw RpcError{-32602, "Unknown function identity: " + entity_id};
        const auto function = selected->value();
        const core::GeneratedSourceFileMember member{core::GeneratedSourceEntityKind::function, entity_id, role};
        const auto current_owner =
            snapshot->generated_source_file_for_member(member.entity_kind, member.entity_id, member.role);
        if (!current_owner)
            throw RpcError{-32001, "Unable to resolve the current function file: " + current_owner.error().message};
        auto current_relative =
            current_owner->has_value()
                ? std::filesystem::path{current_owner->value().relative_path}
                : source::GeneratedSourceRepository::function_source_relative_path(
                      function, role == core::GeneratedSourceEntityRole::declaration ? ".h" : ".cpp",
                      context_.query_state.project_function_count);
        if (role == core::GeneratedSourceEntityRole::declaration && !current_owner->has_value()) {
            const core::GeneratedSourceFileMember definition_member{
                core::GeneratedSourceEntityKind::function, entity_id, core::GeneratedSourceEntityRole::definition};
            const auto definition_owner = snapshot->generated_source_file_for_member(
                definition_member.entity_kind, definition_member.entity_id, definition_member.role);
            if (!definition_owner)
                throw RpcError{-32001,
                               "Unable to resolve the function definition file: " + definition_owner.error().message};
            // An implementation owner without a declaration owner records an intentional definition-only function.
            if (definition_owner->has_value())
                current_relative.clear();
        }
        if (current_relative.generic_string() == relative_path) {
            ArtifactChangeSet unchanged;
            unchanged.source_version = source_version();
            unchanged.revision = unchanged.source_version;
            auto result = unchanged.to_json().object();
            result.emplace("entityId", entity_id);
            result.emplace("fileId", current_owner->has_value() ? current_owner->value().id : std::string{});
            return JsonValue{std::move(result)};
        }
        const auto artifact_before_move =
            generated_function_artifact(function, nullptr, nullptr, snapshot, nullptr, false);
        if (!artifact_before_move && current_relative.generic_string() != relative_path) {
            const auto old_path =
                std::filesystem::path{context_.project_state.descriptor.rootPath} / "recode" / current_relative;
            std::error_code old_status_error;
            const bool old_exists = std::filesystem::is_regular_file(old_path, old_status_error);
            if (old_status_error == std::errc::no_such_file_or_directory)
                old_status_error.clear();
            if (old_status_error)
                throw RpcError{-32001,
                               "Unable to inspect the old generated function file: " + old_status_error.message()};
            if (old_exists)
                throw RpcError{
                    -32001, "The function source is materialized but its decompilation-index artifact is unavailable."};
        }
        std::map<std::string, std::string, std::less<>> dependent_implementation_by_function;
        std::vector<core::GeneratedSourceFile> dependent_implementation_files;
        if (role == core::GeneratedSourceEntityRole::declaration &&
            current_relative.generic_string() != relative_path) {
            constexpr std::size_t maximum_dependent_functions{10'000U};
            constexpr std::size_t maximum_dependent_files{256U};
            constexpr std::size_t maximum_dependent_file_members{10'000U};
            constexpr std::uint32_t dependency_page_size{500U};
            constexpr auto owner_batch_size = core::contracts::maximum_generated_source_member_owner_batch_size;
            const auto coverage = context_.project_state.facade->runtime_dependency_coverage_summary();
            if (!coverage)
                throw RpcError{-32001, "Unable to verify caller dependency coverage: " + coverage.error().message};
            std::set<std::string, std::less<>> caller_file_ids;
            std::set<std::string, std::less<>> caller_function_ids;
            const bool dependency_index_complete = coverage->indexed_revision == snapshot->current_revision().value &&
                                                   coverage->artifact_ready_functions <= coverage->complete_functions;
            if (dependency_index_complete) {
                std::optional<std::string> after_function_id;
                do {
                    const auto page = context_.project_state.facade->dependent_functions(
                        {decompilation_index::DependencyEntityKind::function, entity_id, {}},
                        after_function_id.value_or(std::string{}), dependency_page_size);
                    if (!page)
                        throw RpcError{-32001, "Unable to find callers of the moved function: " + page.error().message};
                    if (page->indexed_revision != snapshot->current_revision().value)
                        throw RpcError{
                            -32001,
                            "Function-caller indexing changed during the move; no file locations were changed."};
                    for (const auto& candidate : page->function_identities)
                        if (candidate != entity_id)
                            caller_function_ids.emplace(candidate);
                    after_function_id = page->next_cursor;
                } while (after_function_id.has_value());
            } else {
                // Direct call references provide an indexed, target-scoped fallback while background dependency
                // extraction is incomplete. This touches only the moved entry's references and their source bodies.
                const std::array targets{function.key.entry};
                caller_function_ids = function_users_from_reference_targets(snapshot, targets);
                caller_function_ids.erase(entity_id);
            }
            if (caller_function_ids.size() > maximum_dependent_functions)
                throw RpcError{-32001, "Moving this declaration would synchronously update more than 10000 callers; "
                                       "no file locations were changed."};
            std::vector<core::GeneratedSourceFileMember> members;
            members.reserve(caller_function_ids.size());
            for (const auto& candidate : caller_function_ids)
                members.push_back({core::GeneratedSourceEntityKind::function, candidate,
                                   core::GeneratedSourceEntityRole::definition});
            for (std::size_t offset{}; offset < members.size(); offset += owner_batch_size) {
                const auto count = std::min(owner_batch_size, members.size() - offset);
                const auto owners = snapshot->generated_source_member_owners(
                    std::span<const core::GeneratedSourceFileMember>{members}.subspan(offset, count));
                if (!owners)
                    throw RpcError{-32001, "Unable to resolve caller implementation files: " + owners.error().message};
                for (const auto& owner : *owners) {
                    dependent_implementation_by_function.emplace(owner.member.entity_id, owner.file_id);
                    caller_file_ids.emplace(owner.file_id);
                    if (caller_file_ids.size() > maximum_dependent_files)
                        throw RpcError{-32001,
                                       "Moving this declaration would synchronously update more than 256 caller "
                                       "files; no file locations were changed."};
                }
            }

            const std::vector<std::string> file_ids{caller_file_ids.begin(), caller_file_ids.end()};
            std::size_t total_members{};
            for (std::size_t offset{}; offset < file_ids.size();
                 offset += core::contracts::maximum_generated_source_file_identity_batch_size) {
                const auto count = std::min(core::contracts::maximum_generated_source_file_identity_batch_size,
                                            file_ids.size() - offset);
                const auto files = snapshot->generated_source_files_by_identity(
                    std::span<const std::string>{file_ids}.subspan(offset, count));
                if (!files)
                    throw RpcError{-32001, "Unable to inspect caller implementation layouts: " + files.error().message};
                for (const auto& file : *files) {
                    if (file.kind != core::GeneratedSourceFileKind::implementation ||
                        std::ranges::any_of(file.members, [](const auto& member) {
                            return member.entity_kind != core::GeneratedSourceEntityKind::function ||
                                   member.role != core::GeneratedSourceEntityRole::definition;
                        }))
                        throw RpcError{-32001, "A caller has an incompatible implementation layout."};
                    if (file.members.size() > maximum_dependent_file_members - total_members)
                        throw RpcError{-32001,
                                       "Caller implementation layouts exceed the 10000-member synchronous limit; "
                                       "the declaration location was not changed."};
                    total_members += file.members.size();
                    dependent_implementation_files.push_back(file);
                }
            }
        }
        core::GeneratedSourceFile target;
        if (!remove_declaration) {
            const auto target_existing = snapshot->generated_source_file_by_path(relative_path);
            if (!target_existing)
                throw RpcError{-32001, "Unable to resolve target generated file: " + target_existing.error().message};
            if (target_existing->has_value()) {
                target = target_existing->value();
                if (target.kind != file_kind)
                    throw RpcError{-32602, "The selected path is owned by a file with an incompatible role."};
                for (const auto& existing_member : target.members)
                    if (role == core::GeneratedSourceEntityRole::definition
                            ? existing_member.entity_kind != core::GeneratedSourceEntityKind::function ||
                                  existing_member.role != role
                            : existing_member.role != core::GeneratedSourceEntityRole::declaration)
                        throw RpcError{-32602,
                                       "The selected function file contains members with an incompatible role."};
            } else {
                const auto target_path = std::filesystem::path{context_.project_state.descriptor.rootPath} / "recode" /
                                         std::filesystem::path{relative_path};
                std::error_code status_error;
                const bool exists = std::filesystem::is_regular_file(target_path, status_error);
                if (status_error == std::errc::no_such_file_or_directory)
                    status_error.clear();
                if (status_error)
                    throw RpcError{-32001, "Unable to inspect target generated file: " + status_error.message()};
                if (exists && current_relative.generic_string() != relative_path)
                    throw RpcError{-32602,
                                   "The selected path exists but is not registered as a managed generated file."};
                // Keep explicit user paths distinguishable from automatically-derived default paths.
                target.id = "generated-source:user:" + relative_path;
                target.relative_path = relative_path;
                target.kind = file_kind;
            }
            if (std::ranges::find(target.members, member) == target.members.end())
                target.members.push_back(member);
        }

        std::vector<core::GeneratedSourceFile> upserts;
        std::vector<std::string> removals;
        std::optional<core::GeneratedSourceFile> updated_old_file;
        if (remove_declaration) {
            if (current_owner->has_value()) {
                auto old_file = current_owner->value();
                std::erase(old_file.members, member);
                if (old_file.members.empty())
                    removals.push_back(old_file.id);
                else {
                    updated_old_file = old_file;
                    upserts.push_back(std::move(old_file));
                }
            }
            // Keep a definition owner as the durable marker that declaration absence is intentional. A function
            // opened before its first materialization gets its stable default .cpp binding here.
            const core::GeneratedSourceFileMember definition_member{
                core::GeneratedSourceEntityKind::function, entity_id, core::GeneratedSourceEntityRole::definition};
            const auto definition_owner = snapshot->generated_source_file_for_member(
                definition_member.entity_kind, definition_member.entity_id, definition_member.role);
            if (!definition_owner)
                throw RpcError{-32001,
                               "Unable to resolve the function definition file: " + definition_owner.error().message};
            if (!definition_owner->has_value()) {
                const auto definition_relative = source::GeneratedSourceRepository::function_source_relative_path(
                                                     function, ".cpp", context_.query_state.project_function_count)
                                                     .generic_string();
                const auto existing = snapshot->generated_source_file_by_path(definition_relative);
                if (!existing)
                    throw RpcError{-32001, "Unable to resolve the default function definition file: " +
                                               existing.error().message};
                core::GeneratedSourceFile definition_file;
                if (existing->has_value()) {
                    definition_file = existing->value();
                    if (definition_file.kind != core::GeneratedSourceFileKind::implementation)
                        throw RpcError{-32602, "The default function definition path has an incompatible file role."};
                } else {
                    const auto target_path = std::filesystem::path{context_.project_state.descriptor.rootPath} /
                                             "recode" / definition_relative;
                    std::error_code status_error;
                    const bool exists_on_disk = std::filesystem::is_regular_file(target_path, status_error);
                    if (status_error == std::errc::no_such_file_or_directory)
                        status_error.clear();
                    if (status_error)
                        throw RpcError{-32001, "Unable to inspect the default function definition file: " +
                                                   status_error.message()};
                    if (exists_on_disk)
                        throw RpcError{-32602, "The default function definition path contains an unmanaged file."};
                    definition_file.id = "generated-source:" + definition_relative;
                    definition_file.relative_path = definition_relative;
                    definition_file.kind = core::GeneratedSourceFileKind::implementation;
                }
                if (std::ranges::find(definition_file.members, definition_member) == definition_file.members.end())
                    definition_file.members.push_back(definition_member);
                if (const auto invalid = core::validate_generated_source_file(definition_file))
                    throw RpcError{-32602, *invalid};
                upserts.push_back(std::move(definition_file));
            }
        } else {
            if (current_owner->has_value() && current_owner->value().id != target.id) {
                auto old_file = current_owner->value();
                std::erase(old_file.members, member);
                if (old_file.members.empty())
                    removals.push_back(old_file.id);
                else {
                    updated_old_file = old_file;
                    upserts.push_back(std::move(old_file));
                }
            }
            if (!current_owner->has_value() || current_owner->value().id != target.id)
                upserts.push_back(target);
        }
        std::unique_lock publication_lock{context_.source_publication_mutex, std::defer_lock};
        publication_lock.lock();
        const auto current_query = context_.project_state.facade->query();
        if (!current_query || current_query->current_revision().value != snapshot->current_revision().value)
            throw RpcError{-32001, "The function file layout changed during reassignment; retry the operation."};
        if (!upserts.empty() || !removals.empty()) {
            const auto committed = context_.project_state.facade->mutate_generated_source_files(
                std::move(upserts), std::move(removals), snapshot->current_revision());
            if (!committed)
                throw RpcError{-32001, "Unable to move function file ownership: " + committed.error().message};
        }

        context_.invalidate_function_source_artifacts(entity_id);
        const auto updated_query = context_.project_state.facade->query();
        const auto artifact =
            current_relative.generic_string() != relative_path
                ? generated_function_artifact(function, nullptr, nullptr, updated_query, nullptr, false, true)
                : artifact_before_move;
        ArtifactChangeSet changes;
        if (artifact) {
            const auto& source_text = artifact->source;
            const auto source_relative = assigned_function_source_relative_path(
                updated_query, function, core::GeneratedSourceEntityRole::definition);
            const auto header_relative = assigned_function_source_relative_path(
                updated_query, function, core::GeneratedSourceEntityRole::declaration);
            const auto header_text =
                header_relative.empty()
                    ? std::string{}
                    : generated_function_header(function, source_text, artifact->signature, updated_query);
            const auto function_files = ensure_function_file_layouts(function, source_relative, header_relative);
            for (const auto& file : function_files) {
                const auto function_member = core::GeneratedSourceFileMember{
                    core::GeneratedSourceEntityKind::function, entity_id,
                    file.kind == core::GeneratedSourceFileKind::header ? core::GeneratedSourceEntityRole::declaration
                                                                       : core::GeneratedSourceEntityRole::definition};
                publish_function_file_layout(file, function_member,
                                             file.kind == core::GeneratedSourceFileKind::header ? header_text
                                                                                                : source_text);
                changes.changed_files.push_back(file.relative_path);
                changes.invalidated_files.push_back(file.relative_path);
            }
            if (updated_old_file) {
                publish_function_file_layout(*updated_old_file);
                changes.changed_files.push_back(updated_old_file->relative_path);
                changes.invalidated_files.push_back(updated_old_file->relative_path);
            }
        }

        if (!dependent_implementation_by_function.empty()) {
            const auto updated_snapshot = updated_query->pinned_snapshot();
            if (!updated_snapshot)
                throw RpcError{-32001, "Unable to pin the updated function declaration layout."};
            std::vector<std::string> function_ids;
            function_ids.reserve(dependent_implementation_by_function.size());
            for (const auto& [function_id, file_id] : dependent_implementation_by_function) {
                static_cast<void>(file_id);
                function_ids.push_back(function_id);
            }
            std::map<std::string, std::map<std::string, source::GeneratedArtifactHandle, std::less<>>, std::less<>>
                prepared_artifacts_by_file;
            constexpr auto function_batch_size = core::contracts::maximum_function_snapshot_identity_batch_size;
            for (std::size_t offset{}; offset < function_ids.size(); offset += function_batch_size) {
                const auto count = std::min(function_batch_size, function_ids.size() - offset);
                const auto functions = updated_snapshot->function_snapshots_by_identity(
                    std::span<const std::string>{function_ids}.subspan(offset, count));
                if (!functions)
                    throw RpcError{-32001,
                                   "Unable to reload callers of the moved declaration: " + functions.error().message};
                for (const auto& caller : *functions) {
                    const auto caller_file = dependent_implementation_by_function.find(caller.key.entity.value());
                    if (caller_file == dependent_implementation_by_function.end())
                        continue;
                    const auto caller_artifact =
                        generated_function_artifact(caller, nullptr, nullptr, updated_query, nullptr, false, true);
                    if (!caller_artifact)
                        throw RpcError{-32001,
                                       "Unable to rebuild the durable source for caller " + caller.key.entity.value()};
                    prepared_artifacts_by_file[caller_file->second].emplace(caller.key.entity.value(), caller_artifact);
                }
            }
            for (const auto& file : dependent_implementation_files) {
                const auto prepared = prepared_artifacts_by_file.find(file.id);
                if (prepared == prepared_artifacts_by_file.end())
                    continue;
                publish_function_file_layout(file, std::nullopt, {}, std::addressof(prepared->second));
                changes.changed_files.push_back(file.relative_path);
                changes.invalidated_files.push_back(file.relative_path);
            }
        }

        // Leave an empty old declaration file in place until the moved function and its callers use the new header.
        if (artifact && !current_relative.empty() && current_relative.generic_string() != relative_path &&
            !updated_old_file) {
            const auto old_path =
                std::filesystem::path{context_.project_state.descriptor.rootPath} / "recode" / current_relative;
            if (source::GeneratedSourceRepository::remove_generated_file(old_path)) {
                changes.removed_files.push_back(current_relative.generic_string());
                changes.invalidated_files.push_back(current_relative.generic_string());
            }
        }
        changes.source_version = source_version();
        changes.revision = changes.source_version;
        auto result = changes.to_json().object();
        result.emplace("entityId", entity_id);
        result.emplace("fileId", remove_declaration ? std::string{} : target.id);
        return JsonValue{std::move(result)};
    }

    /// Moves one global declaration between indexed generated headers and republishes only those headers.
    /// The operation cost is bounded by the selected global and the two affected file memberships.
    [[nodiscard]] JsonValue generated_global_entity_location_set(const JsonValue& params) {
        const auto entity_id = required_string(params, "entityId");
        const auto relative_path = required_string(params, "relativePath");
        const auto* role_value = params.find("role");
        if (role_value == nullptr || !role_value->is_string() || role_value->string() != "declaration")
            throw RpcError{-32602, "Global variables only support the declaration role."};
        core::GeneratedSourceFile validator;
        validator.id = "generated-source:path-validation";
        validator.relative_path = relative_path;
        validator.kind = core::GeneratedSourceFileKind::header;
        if (const auto invalid = core::validate_generated_source_file(validator))
            throw RpcError{-32602, *invalid};

        const auto query = context_.project_state.facade->query();
        const auto snapshot = query ? query->pinned_snapshot() : nullptr;
        if (!snapshot)
            throw RpcError{-32001, "Unable to pin the project query for global file reassignment."};
        const auto declaration_id = canonical_global_symbol_id(snapshot, entity_id);
        auto selected = snapshot->symbol_by_identity(declaration_id);
        if (!selected && declaration_id != entity_id)
            selected = snapshot->symbol_by_identity(entity_id);
        auto cached_symbol = known_generated_global_symbol(query, entity_id);
        if (!cached_symbol && declaration_id != entity_id)
            cached_symbol = known_generated_global_symbol(query, declaration_id);
        const bool selected_is_global =
            selected && (selected->kind == core::SymbolKind::data || selected->kind == core::SymbolKind::label);
        if (!selected_is_global && !cached_symbol)
            throw RpcError{-32602, "Unknown global symbol identity: " + entity_id};

        std::string owner_member_id;
        const auto current_owner = generated_global_file_owner(snapshot, entity_id, declaration_id, owner_member_id);
        if (!current_owner)
            throw RpcError{-32602, "The selected global does not have a generated-file assignment yet."};
        const core::GeneratedSourceFileMember member{core::GeneratedSourceEntityKind::global, owner_member_id,
                                                     core::GeneratedSourceEntityRole::declaration};
        const auto& current = *current_owner;
        if (current.relative_path == relative_path) {
            ArtifactChangeSet unchanged;
            unchanged.source_version = source_version();
            unchanged.revision = unchanged.source_version;
            auto result = unchanged.to_json().object();
            result.emplace("entityId", entity_id);
            result.emplace("fileId", current.id);
            return JsonValue{std::move(result)};
        }

        // The durable decompilation index is the reverse edge source for generated global includes. Capture all
        // affected implementation owners and enforce the synchronous work bounds before changing any ownership.
        constexpr std::size_t maximum_dependent_functions{10'000U};
        constexpr std::size_t maximum_dependent_files{256U};
        constexpr std::size_t maximum_dependent_file_members{10'000U};
        constexpr std::uint32_t dependency_page_size{500U};
        constexpr auto owner_batch_size = core::contracts::maximum_generated_source_member_owner_batch_size;
        std::set<std::string, std::less<>> dependent_function_ids;
        std::set<std::string, std::less<>> dependent_file_ids;
        std::map<std::string, std::string, std::less<>> implementation_file_by_function;
        std::string global_space;
        std::uint64_t global_address{};
        bool has_global_address{};
        if (selected_is_global && selected->address) {
            global_space = selected->address->space.name();
            global_address = selected->address->offset;
            has_global_address = true;
        } else if (cached_symbol) {
            global_space = cached_symbol->space;
            global_address = cached_symbol->address;
            has_global_address = true;
        }
        if (has_global_address && global_space == "ram") {
            const auto dependency_coverage = context_.project_state.facade->runtime_dependency_coverage_summary();
            if (!dependency_coverage)
                throw RpcError{-32001, "Unable to verify global-use coverage: " + dependency_coverage.error().message};
            const bool dependency_index_complete =
                dependency_coverage->indexed_revision == snapshot->current_revision().value &&
                dependency_coverage->artifact_ready_functions <= dependency_coverage->complete_functions;
            if (dependency_coverage->indexed_revision != snapshot->current_revision().value)
                throw RpcError{-32001, "Global-use indexing is stale for the current project revision; "
                                       "no file locations were changed."};
            // Even incomplete current coverage contains useful exact users. Keep those indexed candidates and union
            // the bounded XREF lookup below; requiring complete coverage here would silently skip known users.
            const auto dependency_identity = std::format("global.{}.0x{:X}", global_space, global_address);
            std::optional<std::string> after_function_id;
            do {
                const auto page = context_.project_state.facade->dependent_functions(
                    {decompilation_index::DependencyEntityKind::global_symbol, dependency_identity, {}},
                    after_function_id.value_or(std::string{}), dependency_page_size);
                if (!page)
                    throw RpcError{-32001, "Unable to resolve dependent global users: " + page.error().message};
                if (page->indexed_revision != snapshot->current_revision().value)
                    throw RpcError{-32001,
                                   "Global-use indexing changed during the move; no file locations were changed."};
                if (page->function_identities.size() > maximum_dependent_functions - dependent_function_ids.size())
                    throw RpcError{-32001,
                                   "Moving this global would synchronously update more than 10000 function users; "
                                   "no file locations were changed."};
                for (const auto& function_id : page->function_identities)
                    dependent_function_ids.emplace(function_id);
                after_function_id = page->next_cursor;
            } while (after_function_id.has_value());
            // Union in the exact target-reference index even when dependency extraction reports complete coverage.
            // Older or untyped artifacts can omit a global identity edge while still retaining canonical XREF rows.
            std::uint32_t global_size{};
            if (cached_symbol)
                global_size = cached_symbol->size;
            else if (selected_is_global && selected->data_type) {
                if (const auto type = snapshot->data_type(selected->data_type->value()))
                    global_size = type->size;
            }
            if (global_size <= 4096U) {
                const auto target_count = std::max<std::uint32_t>(global_size, 1U);
                if (target_count - 1U > std::numeric_limits<std::uint64_t>::max() - global_address)
                    throw RpcError{-32001, "The global address range overflows; the global location was not changed."};
                std::vector<core::Address> targets;
                targets.reserve(target_count);
                for (std::uint32_t offset{}; offset < target_count; ++offset)
                    targets.emplace_back(core::AddressSpaceId{global_space}, global_address + offset);
                const auto reference_users = function_users_from_reference_targets(snapshot, targets);
                dependent_function_ids.insert(reference_users.begin(), reference_users.end());
            } else if (!dependency_index_complete) {
                throw RpcError{-32001, "The global extent exceeds the bounded direct-reference fallback; "
                                       "the global location was not changed."};
            }
            if (dependent_function_ids.size() > maximum_dependent_functions)
                throw RpcError{-32001, "Moving this global would synchronously update more than 10000 function users; "
                                       "no file locations were changed."};
            std::vector<core::GeneratedSourceFileMember> members;
            members.reserve(dependent_function_ids.size());
            for (const auto& function_id : dependent_function_ids)
                members.push_back({core::GeneratedSourceEntityKind::function, function_id,
                                   core::GeneratedSourceEntityRole::definition});
            for (std::size_t offset{}; offset < members.size(); offset += owner_batch_size) {
                const auto count = std::min(owner_batch_size, members.size() - offset);
                const auto owners = snapshot->generated_source_member_owners(
                    std::span<const core::GeneratedSourceFileMember>{members}.subspan(offset, count));
                if (!owners)
                    throw RpcError{-32001,
                                   "Unable to resolve dependent function implementations: " + owners.error().message};
                for (const auto& function_owner : *owners) {
                    implementation_file_by_function.emplace(function_owner.member.entity_id, function_owner.file_id);
                    dependent_file_ids.emplace(function_owner.file_id);
                    if (dependent_file_ids.size() > maximum_dependent_files)
                        throw RpcError{-32001, "Moving this global would synchronously update more than 256 "
                                               "implementation files; no file locations were changed."};
                }
            }
        }
        std::vector<std::string> dependent_file_id_list(dependent_file_ids.begin(), dependent_file_ids.end());
        std::vector<core::GeneratedSourceFile> dependent_implementation_files;
        dependent_implementation_files.reserve(dependent_file_id_list.size());
        std::size_t dependent_file_member_count{};
        for (std::size_t offset{}; offset < dependent_file_id_list.size();
             offset += core::contracts::maximum_generated_source_file_identity_batch_size) {
            const auto count = std::min(core::contracts::maximum_generated_source_file_identity_batch_size,
                                        dependent_file_id_list.size() - offset);
            const auto files = snapshot->generated_source_files_by_identity(
                std::span<const std::string>{dependent_file_id_list}.subspan(offset, count));
            if (!files)
                throw RpcError{-32001, "Unable to inspect dependent implementation layouts: " + files.error().message};
            for (const auto& file : *files) {
                if (file.kind != core::GeneratedSourceFileKind::implementation ||
                    std::ranges::any_of(file.members, [](const auto& member) {
                        return member.entity_kind != core::GeneratedSourceEntityKind::function ||
                               member.role != core::GeneratedSourceEntityRole::definition;
                    }))
                    throw RpcError{-32001, "A dependent function has an incompatible implementation layout."};
                if (file.members.size() > maximum_dependent_file_members - dependent_file_member_count)
                    throw RpcError{-32001,
                                   "Dependent implementation layouts exceed the 10000-member synchronous limit; "
                                   "the global location was not changed."};
                dependent_file_member_count += file.members.size();
                dependent_implementation_files.push_back(file);
            }
        }

        // The reverse index can identify valid callers whose generated definitions have not been materialized yet.
        // There is no source artifact to republish for those owners; their next materialization will resolve the
        // global's new header from the updated ownership projection. Restrict synchronous regeneration to existing
        // implementation files so a location move does not demand unavailable durable builder input for untouched
        // source files.
        const auto generated_root = std::filesystem::path{context_.project_state.descriptor.rootPath} / "recode";
        std::set<std::string, std::less<>> materialized_implementation_file_ids;
        for (const auto& file : dependent_implementation_files) {
            std::error_code file_status_error;
            const bool file_exists = std::filesystem::is_regular_file(
                generated_root / std::filesystem::path{file.relative_path}, file_status_error);
            if (file_status_error == std::errc::no_such_file_or_directory)
                file_status_error.clear();
            if (file_status_error)
                throw RpcError{-32001, "Unable to inspect a dependent generated implementation: " +
                                           file_status_error.message()};
            if (file_exists)
                materialized_implementation_file_ids.emplace(file.id);
        }
        std::erase_if(dependent_implementation_files,
                      [&](const auto& file) { return !materialized_implementation_file_ids.contains(file.id); });
        std::erase_if(implementation_file_by_function, [&](const auto& assignment) {
            return !materialized_implementation_file_ids.contains(assignment.second);
        });

        const auto target_result = snapshot->generated_source_file_by_path(relative_path);
        if (!target_result)
            throw RpcError{-32001, "Unable to resolve target generated file: " + target_result.error().message};
        core::GeneratedSourceFile target;
        if (target_result->has_value()) {
            target = target_result->value();
            if (target.kind != core::GeneratedSourceFileKind::header)
                throw RpcError{-32602, "The selected path is not a generated header."};
            if (std::ranges::any_of(target.members, [](const auto& existing) {
                    return existing.role != core::GeneratedSourceEntityRole::declaration;
                }))
                throw RpcError{-32602, "The selected header currently contains a non-declaration member."};
        } else {
            const auto path = std::filesystem::path{context_.project_state.descriptor.rootPath} / "recode" /
                              std::filesystem::path{relative_path};
            std::error_code status_error;
            const bool exists = std::filesystem::is_regular_file(path, status_error);
            if (status_error == std::errc::no_such_file_or_directory)
                status_error.clear();
            if (status_error)
                throw RpcError{-32001, "Unable to inspect target generated header: " + status_error.message()};
            if (exists && current.relative_path != relative_path)
                throw RpcError{-32602, "The selected path exists but is not registered as a managed generated file."};
            target.id = "generated-source:" + relative_path;
            target.relative_path = relative_path;
            target.kind = core::GeneratedSourceFileKind::header;
        }
        if (std::ranges::find(target.members, member) == target.members.end())
            target.members.push_back(member);

        std::vector<core::GeneratedSourceFile> upserts;
        std::vector<std::string> removals;
        std::optional<core::GeneratedSourceFile> updated_old_file;
        std::unique_lock publication_lock{context_.source_publication_mutex, std::defer_lock};
        const bool moving = current.id != target.id;
        if (moving) {
            // Serialize ownership changes with worker/tree publishers so an old readonly header cannot be replaced
            // concurrently while this move synchronously republishes its new and remaining file layouts.
            publication_lock.lock();
            auto old_file = current;
            std::erase(old_file.members, member);
            if (old_file.members.empty() &&
                old_file.relative_path !=
                    source::GeneratedSourceRepository::global_header_relative_path().generic_string()) {
                removals.push_back(old_file.id);
            } else {
                updated_old_file = old_file;
                upserts.push_back(std::move(old_file));
            }
            upserts.push_back(target);
            const auto committed = context_.project_state.facade->mutate_generated_source_files(
                std::move(upserts), std::move(removals), snapshot->current_revision());
            if (!committed)
                throw RpcError{-32001, "Unable to move global file ownership: " + committed.error().message};
        }

        const auto updated_query = context_.project_state.facade->query();
        const auto updated_target = updated_query->generated_source_file(target.id);
        if (!updated_target || !updated_target->has_value())
            throw RpcError{-32001, "The target global file assignment was not projected."};
        auto changes = publish_global_file_layout(updated_target->value());
        if (updated_old_file) {
            auto old_changes = publish_global_file_layout(*updated_old_file);
            changes.changed_files.insert(changes.changed_files.end(), old_changes.changed_files.begin(),
                                         old_changes.changed_files.end());
            changes.invalidated_files.insert(changes.invalidated_files.end(), old_changes.invalidated_files.begin(),
                                             old_changes.invalidated_files.end());
        }

        // Rebuild only published function users from their durable decompilation-index inputs. The renderer receives
        // these prepared artifacts so grouped files can update their shared include set without another native pass.
        if (!implementation_file_by_function.empty()) {
            const auto updated_snapshot = updated_query->pinned_snapshot();
            if (!updated_snapshot)
                throw RpcError{-32001, "Unable to pin the updated source layout for dependent functions."};
            std::vector<std::string> implementation_function_ids;
            implementation_function_ids.reserve(implementation_file_by_function.size());
            for (const auto& [function_id, file_id] : implementation_file_by_function) {
                static_cast<void>(file_id);
                implementation_function_ids.push_back(function_id);
            }
            std::map<std::string, std::map<std::string, source::GeneratedArtifactHandle, std::less<>>, std::less<>>
                prepared_artifacts_by_file;
            constexpr auto function_batch_size = core::contracts::maximum_function_snapshot_identity_batch_size;
            for (std::size_t offset{}; offset < implementation_function_ids.size(); offset += function_batch_size) {
                const auto count = std::min(function_batch_size, implementation_function_ids.size() - offset);
                const auto functions = updated_snapshot->function_snapshots_by_identity(
                    std::span<const std::string>{implementation_function_ids}.subspan(offset, count));
                if (!functions)
                    throw RpcError{-32001, "Unable to reload dependent global users: " + functions.error().message};
                for (const auto& function : *functions) {
                    const auto owner_file = implementation_file_by_function.find(function.key.entity.value());
                    if (owner_file == implementation_file_by_function.end())
                        continue;
                    const auto artifact =
                        generated_function_artifact(function, nullptr, nullptr, updated_query, nullptr, false, true);
                    if (!artifact)
                        throw RpcError{-32001, "Unable to rebuild the durable source for dependent function " +
                                                   function.key.entity.value()};
                    prepared_artifacts_by_file[owner_file->second].emplace(function.key.entity.value(), artifact);
                }
            }
            for (const auto& file : dependent_implementation_files) {
                const auto prepared = prepared_artifacts_by_file.find(file.id);
                if (prepared == prepared_artifacts_by_file.end())
                    continue;
                publish_function_file_layout(file, std::nullopt, {}, std::addressof(prepared->second));
                changes.changed_files.push_back(file.relative_path);
                changes.invalidated_files.push_back(file.relative_path);
            }
        }

        // Keep the old file available until every dependent implementation has switched to its new include path.
        if (moving && !updated_old_file) {
            const auto old_path =
                std::filesystem::path{context_.project_state.descriptor.rootPath} / "recode" / current.relative_path;
            if (source::GeneratedSourceRepository::remove_generated_file(old_path)) {
                changes.removed_files.push_back(current.relative_path);
                changes.invalidated_files.push_back(current.relative_path);
            }
        }
        changes.source_version = source_version();
        changes.revision = changes.source_version;
        auto result = changes.to_json().object();
        result.emplace("entityId", entity_id);
        result.emplace("fileId", target.id);
        return JsonValue{std::move(result)};
    }

    /// Collects indexed functions whose first parameter is a pointer to one structure into a selected source pair.
    /// Candidate discovery uses the decompilation reverse index; only candidate snapshots and affected file owners
    /// are read. The file/member mutation is committed once before synchronous publication of the changed files.
    /// @param params Request with a required structure `typeId` and optional `.h` path relative to generated `recode/`.
    /// @return Mutation metadata, the number of grouped functions, and dependency-index coverage.
    /// @throws RpcError When the structure, destination path, dependency index, or bounded ownership update is invalid.
    [[nodiscard]] JsonValue collect_structure_methods(const JsonValue& params) {
        telemetry::Span grouping_span{"source.structure_methods.collect", telemetry::current_operation_id(),
                                      telemetry::SpanKind::internal, "source"};
        std::string failure_stage{"request_validation"};
        auto stage_started_at = std::chrono::steady_clock::now();
        std::string type_id;
        if (const auto* value = params.find("typeId"); value != nullptr && value->is_string())
            type_id = value->string().substr(0, 256U);
        grouping_span.attribute("recode.source.structure_methods.type_id", type_id);
        grouping_span.attribute("recode.source.structure_methods.destination_override",
                                 params.find("relativePath") != nullptr);

        const auto safe_diagnostic = [](std::string_view message) {
            constexpr std::size_t maximum_bytes{512U};
            const auto bounded = message.substr(0U, maximum_bytes);
            std::string safe;
            safe.reserve(bounded.size());
            for (std::size_t offset{}; offset < bounded.size();) {
                if (std::isspace(static_cast<unsigned char>(bounded[offset])) != 0) {
                    safe.push_back(bounded[offset++]);
                    continue;
                }
                auto end = offset;
                while (end < bounded.size() && std::isspace(static_cast<unsigned char>(bounded[end])) == 0)
                    ++end;
                const auto token = bounded.substr(offset, end - offset);
                const bool path_token = token.find('/') != std::string_view::npos ||
                                        token.find('\\') != std::string_view::npos ||
                                        token.ends_with(".h") || token.ends_with(".cpp");
                safe.append(path_token ? "<generated-path>" : token);
                offset = end;
            }
            if (message.size() > maximum_bytes)
                safe.append("...");
            return safe;
        };

        try {
            auto result = collect_structure_methods_impl(params, grouping_span, failure_stage, stage_started_at);
            const auto grouped_count = result.at("functionCount").integer();
            const auto candidate_count = result.at("candidateFunctionCount").integer();
            const auto skipped_count = result.at("skippedFunctionCount").integer();
            const auto coverage = result.at("indexCoverage").string();
            const auto elapsed_us = std::chrono::duration_cast<std::chrono::microseconds>(
                                        std::chrono::steady_clock::now() - stage_started_at)
                                        .count();
            const std::array completion_fields{
                telemetry::Field{"recode.source.structure_methods.phase", failure_stage},
                telemetry::Field{"recode.source.structure_methods.elapsed_us", static_cast<std::int64_t>(elapsed_us)}};
            grouping_span.event("phase_completed", completion_fields);
            grouping_span.attribute("recode.source.structure_methods.phase", "complete");
            grouping_span.attribute("recode.source.structure_methods.function_count", grouped_count);
            grouping_span.attribute("recode.source.structure_methods.candidate_function_count", candidate_count);
            grouping_span.attribute("recode.source.structure_methods.skipped_function_count", skipped_count);
            grouping_span.attribute("recode.source.structure_methods.index_coverage", coverage);
            grouping_span.result("ok");
            telemetry::log(telemetry::Severity::info, "source", "Structure methods grouped",
                           std::array{telemetry::Field{"recode.source.structure_methods.function_count", grouped_count},
                                      telemetry::Field{"recode.source.structure_methods.candidate_function_count",
                                                       candidate_count},
                                      telemetry::Field{"recode.source.structure_methods.skipped_function_count",
                                                       skipped_count},
                                      telemetry::Field{"recode.source.structure_methods.index_coverage", coverage}});
            return result;
        } catch (const RpcError& error) {
            const auto diagnostic = safe_diagnostic(error.what());
            const auto elapsed_us = std::chrono::duration_cast<std::chrono::microseconds>(
                                        std::chrono::steady_clock::now() - stage_started_at)
                                        .count();
            grouping_span.attribute("rpc.error.code", error.code());
            grouping_span.attribute("recode.error.category", "rpc_error");
            grouping_span.attribute("recode.source.structure_methods.failure_stage", failure_stage);
            grouping_span.event("phase_failed", std::array{telemetry::Field{"recode.source.structure_methods.phase",
                                                                              failure_stage},
                                                             telemetry::Field{
                                                                 "recode.source.structure_methods.elapsed_us",
                                                                 static_cast<std::int64_t>(elapsed_us)},
                                                             telemetry::Field{"rpc.error.code", error.code()}});
            grouping_span.fail(diagnostic);
            const bool expected_rejection = error.code() == -32602 ||
                                            diagnostic.find("Retry after the current dependency-index update") !=
                                                std::string::npos ||
                                            diagnostic.find("coverage changed during collection") !=
                                                std::string::npos ||
                                            diagnostic.find("layout changed during collection") != std::string::npos;
            telemetry::log_required(
                expected_rejection ? telemetry::Severity::warning : telemetry::Severity::error, "source",
                "Structure method grouping failed",
                std::array{telemetry::Field{"rpc.method", std::string{"source/collectStructureMethods"}},
                           telemetry::Field{"rpc.error.code", error.code()},
                           telemetry::Field{"recode.error.category", std::string{"rpc_error"}},
                           telemetry::Field{"recode.error.stage", failure_stage},
                           telemetry::Field{"recode.error.message", diagnostic},
                           telemetry::Field{"recode.source.structure_methods.type_id", type_id}});
            throw;
        } catch (const std::exception& error) {
            const auto diagnostic = safe_diagnostic(error.what());
            const auto elapsed_us = std::chrono::duration_cast<std::chrono::microseconds>(
                                        std::chrono::steady_clock::now() - stage_started_at)
                                        .count();
            grouping_span.attribute("rpc.error.code", std::int64_t{-32001});
            grouping_span.attribute("recode.error.category", "std_exception");
            grouping_span.attribute("recode.source.structure_methods.failure_stage", failure_stage);
            grouping_span.event("phase_failed", std::array{telemetry::Field{"recode.source.structure_methods.phase",
                                                                              failure_stage},
                                                             telemetry::Field{
                                                                 "recode.source.structure_methods.elapsed_us",
                                                                 static_cast<std::int64_t>(elapsed_us)},
                                                             telemetry::Field{"recode.error.category",
                                                                              std::string{"std_exception"}}});
            grouping_span.exception("std.exception", diagnostic);
            telemetry::log_required(
                telemetry::Severity::error, "source", "Structure method grouping threw an exception",
                std::array{telemetry::Field{"rpc.method", std::string{"source/collectStructureMethods"}},
                           telemetry::Field{"rpc.error.code", std::int64_t{-32001}},
                           telemetry::Field{"recode.error.category", std::string{"std_exception"}},
                           telemetry::Field{"recode.error.stage", failure_stage},
                           telemetry::Field{"recode.error.message", diagnostic},
                           telemetry::Field{"recode.source.structure_methods.type_id", type_id}});
            throw;
        } catch (...) {
            const auto elapsed_us = std::chrono::duration_cast<std::chrono::microseconds>(
                                        std::chrono::steady_clock::now() - stage_started_at)
                                        .count();
            grouping_span.attribute("rpc.error.code", std::int64_t{-32001});
            grouping_span.attribute("recode.error.category", "unknown_exception");
            grouping_span.attribute("recode.source.structure_methods.failure_stage", failure_stage);
            grouping_span.event("phase_failed", std::array{telemetry::Field{"recode.source.structure_methods.phase",
                                                                              failure_stage},
                                                             telemetry::Field{
                                                                 "recode.source.structure_methods.elapsed_us",
                                                                 static_cast<std::int64_t>(elapsed_us)},
                                                             telemetry::Field{"recode.error.category",
                                                                              std::string{"unknown_exception"}}});
            grouping_span.exception("unknown", "Structure method grouping raised a non-standard exception.");
            telemetry::log_required(
                telemetry::Severity::error, "source", "Structure method grouping raised a non-standard exception",
                std::array{telemetry::Field{"rpc.method", std::string{"source/collectStructureMethods"}},
                           telemetry::Field{"rpc.error.code", std::int64_t{-32001}},
                           telemetry::Field{"recode.error.category", std::string{"unknown_exception"}},
                           telemetry::Field{"recode.error.stage", failure_stage},
                           telemetry::Field{"recode.source.structure_methods.type_id", type_id}});
            throw;
        }
    }

    [[nodiscard]] JsonValue collect_structure_methods_impl(
        const JsonValue& params, telemetry::Span& grouping_span, std::string& failure_stage,
        std::chrono::steady_clock::time_point& stage_started_at) {
        const auto mark_stage = [&](std::string_view stage) {
            const auto elapsed_us = std::chrono::duration_cast<std::chrono::microseconds>(
                                        std::chrono::steady_clock::now() - stage_started_at)
                                        .count();
            if (failure_stage != "request_validation") {
                grouping_span.event("phase_completed",
                                    std::array{telemetry::Field{"recode.source.structure_methods.phase", failure_stage},
                                               telemetry::Field{"recode.source.structure_methods.elapsed_us",
                                                                static_cast<std::int64_t>(elapsed_us)}});
            }
            failure_stage.assign(stage);
            stage_started_at = std::chrono::steady_clock::now();
            grouping_span.attribute("recode.source.structure_methods.phase", stage);
            grouping_span.event("phase_started",
                                std::array{telemetry::Field{"recode.source.structure_methods.phase",
                                                            std::string{stage}}});
        };

        mark_stage("pin_project_snapshot");
        if (!context_.project_state.facade)
            throw RpcError{-32001, "No project is open"};
        const auto type_id = required_string(params, "typeId");
        const auto query = context_.project_state.facade->query();
        auto snapshot = query ? query->pinned_snapshot() : nullptr;
        if (!snapshot)
            throw RpcError{-32001, "Unable to pin the project query for structure-method collection."};
        const auto selected_type = snapshot->data_type(type_id);
        if (!selected_type || selected_type->kind != core::DataTypeKind::structure)
            throw RpcError{-32602, "The selected type is not a structure."};

        mark_stage("validate_destination");
        std::optional<std::filesystem::path> requested_header_relative;
        if (const auto* requested_path = params.find("relativePath"); requested_path != nullptr) {
            if (!requested_path->is_string())
                throw RpcError{-32602, "The structure-method destination must be a generated header path."};
            auto path_text = requested_path->string();
            // Reject rooted and parent-relative paths before any index traversal so the write stays under recode/.
            if (path_text.empty() || path_text.size() > 4096U || path_text.find('\0') != std::string::npos ||
                path_text.find(':') != std::string::npos)
                throw RpcError{-32602, "The structure-method destination must be a relative path under recode/."};
            for (auto& character : path_text)
                if (character == '\\')
                    character = '/';
            const std::filesystem::path candidate{path_text};
            if (candidate.is_absolute() || candidate.has_root_name() || candidate.has_root_directory() ||
                candidate.extension() != ".h")
                throw RpcError{-32602, "The structure-method destination must be a relative `.h` header path."};
            std::size_t component_count{};
            for (const auto& component : candidate) {
                if (++component_count > 128U)
                    throw RpcError{-32602, "The structure-method destination cannot exceed 128 path components."};
                if (component == "." || component == "..")
                    throw RpcError{-32602, "The structure-method destination cannot traverse outside recode/."};
            }
            // Lexical checks alone do not stop an existing symlink below recode/ from redirecting publication
            // outside the generated tree. Resolve the existing path prefix before any ownership mutation.
            const auto generated_root_path = std::filesystem::path{context_.project_state.descriptor.rootPath} / "recode";
            std::error_code canonical_error;
            const auto canonical_generated_root = std::filesystem::weakly_canonical(generated_root_path, canonical_error);
            if (canonical_error)
                throw RpcError{-32602, "Unable to verify the generated recode/ destination root."};
            canonical_error.clear();
            const auto canonical_candidate =
                std::filesystem::weakly_canonical(generated_root_path / candidate, canonical_error);
            if (canonical_error)
                throw RpcError{-32602, "Unable to verify the structure-method destination under recode/."};
            const auto canonical_relative = canonical_candidate.lexically_relative(canonical_generated_root);
            if (canonical_relative.empty() || canonical_relative.is_absolute() ||
                canonical_relative.begin() == canonical_relative.end() || *canonical_relative.begin() == "..")
                throw RpcError{-32602, "The structure-method destination must remain inside recode/."};
            requested_header_relative = candidate.lexically_normal();
            grouping_span.attribute("recode.source.structure_methods.destination_path_bytes",
                                    static_cast<std::int64_t>(path_text.size()));
        }

        std::vector<std::string> function_ids;
        std::optional<std::string> after_function_id;
        std::optional<decompilation_index::DependencyCoverage> observed_type_use_coverage;
        const auto coverage_name = [](decompilation_index::DependencyCoverage coverage) -> std::string_view {
            switch (coverage) {
                case decompilation_index::DependencyCoverage::complete:
                    return "complete";
                case decompilation_index::DependencyCoverage::partial:
                    return "partial";
                case decompilation_index::DependencyCoverage::unknown:
                    return "unknown";
            }
            return "unknown";
        };
        constexpr std::uint32_t dependency_page_size{500U};
        constexpr std::size_t maximum_type_use_candidate_count{10'000U};
        mark_stage("discover_type_use_candidates");
        do {
            const auto page = context_.project_state.facade->dependent_functions(
                {decompilation_index::DependencyEntityKind::data_type, type_id, {}},
                after_function_id.value_or(std::string{}), dependency_page_size);
            if (!page)
                throw RpcError{-32001, "Unable to search the decompilation type-use index: " + page.error().message};
            if (page->indexed_revision != snapshot->current_revision().value)
                throw RpcError{
                    -32001, std::format("Function type-use index is at revision {} but the project is at revision {}. "
                                        "Retry after the current dependency-index update completes.",
                                        page->indexed_revision, snapshot->current_revision().value)};
            if (observed_type_use_coverage && *observed_type_use_coverage != page->coverage)
                throw RpcError{-32001,
                               "Function type-use index coverage changed during collection; retry the operation."};
            observed_type_use_coverage = page->coverage;
            grouping_span.attribute("recode.source.structure_methods.indexed_revision",
                                    static_cast<std::int64_t>(page->indexed_revision));
            grouping_span.attribute("recode.source.structure_methods.project_revision",
                                    static_cast<std::int64_t>(snapshot->current_revision().value));
            grouping_span.attribute("recode.source.structure_methods.index_coverage", coverage_name(page->coverage));
            if (page->function_identities.size() > maximum_type_use_candidate_count - function_ids.size())
                throw RpcError{-32001, "Structure-method collection exceeds its 10000 type-use candidate limit; "
                                       "no ownership changes were made."};
            function_ids.insert(function_ids.end(), page->function_identities.begin(), page->function_identities.end());
            after_function_id = page->next_cursor;
        } while (after_function_id.has_value());
        grouping_span.attribute("recode.source.structure_methods.type_use_candidate_count",
                                static_cast<std::int64_t>(function_ids.size()));

        std::unordered_map<std::string, std::string> first_parameter_types_by_function;
        first_parameter_types_by_function.reserve(function_ids.size());
        std::unordered_set<std::string> unique_first_parameter_type_ids;
        unique_first_parameter_type_ids.reserve(function_ids.size());
        constexpr auto function_batch_size = core::contracts::maximum_function_snapshot_identity_batch_size;
        mark_stage("load_candidate_signatures");
        for (std::size_t offset{}; offset < function_ids.size(); offset += function_batch_size) {
            const auto count = std::min(function_batch_size, function_ids.size() - offset);
            const auto functions = snapshot->function_snapshots_by_identity(
                std::span<const std::string>{function_ids}.subspan(offset, count));
            if (!functions)
                throw RpcError{-32001, "Unable to inspect indexed functions: " + functions.error().message};
            for (const auto& function : *functions) {
                if (!function.signature || function.signature->parameters.empty())
                    continue;
                const auto& first_parameter_type = function.signature->parameters.front().type.value();
                first_parameter_types_by_function.emplace(function.key.entity.value(), first_parameter_type);
                unique_first_parameter_type_ids.emplace(first_parameter_type);
            }
        }
        std::unordered_set<std::string> matching_pointer_type_ids;
        matching_pointer_type_ids.reserve(unique_first_parameter_type_ids.size());
        std::vector<std::string> unique_type_id_batch;
        unique_type_id_batch.reserve(unique_first_parameter_type_ids.size());
        for (const auto& id : unique_first_parameter_type_ids)
            unique_type_id_batch.push_back(id);
        constexpr auto type_descriptor_batch_size = core::contracts::maximum_project_model_type_descriptor_lookup_count;
        mark_stage("resolve_pointer_parameter_types");
        for (std::size_t offset{}; offset < unique_type_id_batch.size(); offset += type_descriptor_batch_size) {
            const auto count = std::min(type_descriptor_batch_size, unique_type_id_batch.size() - offset);
            const auto types = snapshot->data_types_by_identity_checked(
                std::span<const std::string>{unique_type_id_batch}.subspan(offset, count));
            if (!types)
                throw RpcError{-32001, "Unable to inspect indexed first-parameter types: " + types.error().message};
            for (const auto& type : *types)
                if (type.kind == core::DataTypeKind::pointer && type.element_type == type_id)
                    matching_pointer_type_ids.emplace(type.id);
        }
        std::vector<std::string> matching_function_ids;
        matching_function_ids.reserve(std::min(function_ids.size(), std::size_t{9'000U}));
        for (const auto& [function_id, parameter_type_id] : first_parameter_types_by_function)
            if (matching_pointer_type_ids.contains(parameter_type_id))
                matching_function_ids.push_back(function_id);
        if (matching_function_ids.size() > 9'000U)
            throw RpcError{-32602,
                           "Collecting more than 9000 functions in one synchronous source update is not supported."};
        std::ranges::sort(matching_function_ids);
        std::vector<core::FunctionSnapshot> matching_functions;
        matching_functions.reserve(matching_function_ids.size());
        mark_stage("load_matching_function_sources");
        for (std::size_t offset{}; offset < matching_function_ids.size(); offset += function_batch_size) {
            const auto count = std::min(function_batch_size, matching_function_ids.size() - offset);
            const auto functions = snapshot->function_snapshots_by_identity(
                std::span<const std::string>{matching_function_ids}.subspan(offset, count));
            if (!functions)
                throw RpcError{-32001, "Unable to load structure method snapshots: " + functions.error().message};
            matching_functions.insert(matching_functions.end(), functions->begin(), functions->end());
        }
        std::ranges::sort(matching_functions, {}, [](const auto& function) { return function.key.entity.value(); });
        const auto candidate_function_count = matching_functions.size();
        std::size_t skipped_function_count{};
        std::vector<core::FunctionSnapshot> source_ready_functions;
        source_ready_functions.reserve(matching_functions.size());
        // The operation already caps selected methods at 9,000. Retain only shared handles here; source bytes are
        // not copied until the bounded grouped materialization builds its output.
        std::map<std::string, source::GeneratedArtifactHandle, std::less<>> prepared_function_artifacts;
        mark_stage("filter_native_source_candidates");
        for (const auto& function : matching_functions) {
            // A grouped header must contain compilable declarations. Do not let one not-yet-decompiled candidate
            // abort the whole operation after some of its ownership metadata has already moved.
            const auto artifact = generated_function_artifact(function, nullptr, nullptr, snapshot, nullptr, false);
            if (artifact && !artifact->source.empty()) {
                source_ready_functions.push_back(function);
                // Keep the already validated immutable artifact through type relocation. Relocating the type can
                // invalidate its durable source row before the grouped implementation is published.
                prepared_function_artifacts.emplace(function.key.entity.value(), artifact);
            } else {
                ++skipped_function_count;
            }
        }
        matching_functions = std::move(source_ready_functions);
        grouping_span.attribute("recode.source.structure_methods.candidate_function_count",
                                static_cast<std::int64_t>(candidate_function_count));
        grouping_span.attribute("recode.source.structure_methods.source_ready_function_count",
                                static_cast<std::int64_t>(matching_functions.size()));
        grouping_span.attribute("recode.source.structure_methods.skipped_function_count",
                                static_cast<std::int64_t>(skipped_function_count));
        std::filesystem::path header_relative;
        if (requested_header_relative) {
            header_relative = *requested_header_relative;
        } else {
            // Preserve the historical destination for RPC clients that do not supply an explicit path.
            std::filesystem::path structure_path{"functions/structures"};
            const auto type_namespace = TypeRendering::source_namespace_name(selected_type->namespace_name);
            std::size_t namespace_begin{};
            while (namespace_begin < type_namespace.size()) {
                const auto separator = type_namespace.find("::", namespace_begin);
                const auto end = separator == std::string::npos ? type_namespace.size() : separator;
                structure_path /= TypeRendering::source_identifier(
                    std::string_view{type_namespace}.substr(namespace_begin, end - namespace_begin));
                if (separator == std::string::npos)
                    break;
                namespace_begin = separator + 2U;
            }
            structure_path /= TypeRendering::source_name(*selected_type);
            header_relative = structure_path;
            header_relative.replace_extension(".h");
        }
        auto implementation_relative = header_relative;
        implementation_relative.replace_extension(".cpp");
        const auto header_path = header_relative.generic_string();
        const auto implementation_path = implementation_relative.generic_string();

        mark_stage("resolve_destination_layouts");
        const auto current_type_owner = snapshot->generated_source_file_for_member(
            core::GeneratedSourceEntityKind::data_type, type_id, core::GeneratedSourceEntityRole::declaration);
        if (!current_type_owner)
            throw RpcError{-32001,
                           "Unable to resolve the current structure header: " + current_type_owner.error().message};
        std::string current_type_path;
        if (current_type_owner->has_value()) {
            current_type_path = current_type_owner->value().relative_path;
        } else if (!selected_type->file_id.empty()) {
            const auto legacy_owner = snapshot->data_type_file(selected_type->file_id);
            if (!legacy_owner)
                throw RpcError{-32001, "Unable to resolve the current legacy structure header: " +
                                           legacy_owner.error().message};
            if (legacy_owner->has_value())
                current_type_path = legacy_owner->value().relative_path;
        }

        const auto load_or_create_target = [&](std::string_view relative_path, core::GeneratedSourceFileKind kind,
                                               bool* was_present) {
            const auto existing = snapshot->generated_source_file_by_path(relative_path);
            if (!existing)
                throw RpcError{-32001, "Unable to resolve structure-method target file: " + existing.error().message};
            if (existing->has_value()) {
                if (was_present != nullptr)
                    *was_present = true;
                auto file = existing->value();
                if (file.kind != kind)
                    throw RpcError{-32602, "A structure-method target path is already owned by another file role."};
                if (std::ranges::any_of(file.members, [&](const auto& member) {
                        return member.role != (kind == core::GeneratedSourceFileKind::header
                                                   ? core::GeneratedSourceEntityRole::declaration
                                                   : core::GeneratedSourceEntityRole::definition);
                    }))
                    throw RpcError{-32602, "A structure-method target contains an incompatible entity role."};
                return file;
            }
            const auto absolute = std::filesystem::path{context_.project_state.descriptor.rootPath} / "recode" /
                                  std::filesystem::path{relative_path};
            std::error_code status_error;
            const bool exists = std::filesystem::is_regular_file(absolute, status_error);
            if (status_error == std::errc::no_such_file_or_directory)
                status_error.clear();
            if (status_error)
                throw RpcError{-32001, "Unable to inspect structure-method target path: " + status_error.message()};
            if (exists && !(kind == core::GeneratedSourceFileKind::header && relative_path == current_type_path))
                throw RpcError{-32602, "The structure-method target path exists but is not a managed generated file."};
            core::GeneratedSourceFile file;
            file.id = "generated-source:" + std::string{relative_path};
            file.relative_path = relative_path;
            file.kind = kind;
            file.group_by_namespace = true;
            return file;
        };
        auto target_header = load_or_create_target(header_path, core::GeneratedSourceFileKind::header, nullptr);
        bool target_implementation_existed{};
        auto target_implementation = load_or_create_target(
            implementation_path, core::GeneratedSourceFileKind::implementation, &target_implementation_existed);
        target_header.order_mode = core::GeneratedSourceOrderMode::automatic;
        target_header.group_by_namespace = true;
        target_implementation.order_mode = core::GeneratedSourceOrderMode::automatic;
        target_implementation.group_by_namespace = true;

        std::vector<core::GeneratedSourceFileMember> selected_members;
        selected_members.reserve(matching_functions.size() * 2U + 1U);
        selected_members.push_back(
            {core::GeneratedSourceEntityKind::data_type, type_id, core::GeneratedSourceEntityRole::declaration});
        for (const auto& function : matching_functions) {
            const auto& id = function.key.entity.value();
            selected_members.push_back(
                {core::GeneratedSourceEntityKind::function, id, core::GeneratedSourceEntityRole::declaration});
            selected_members.push_back(
                {core::GeneratedSourceEntityKind::function, id, core::GeneratedSourceEntityRole::definition});
        }
        // Artifacts are prepared before ownership moves so they survive type-cache invalidation. Capture the old
        // declaration owners now; the grouped implementation will emit the new shared header as its dependency.
        std::unordered_set<std::string> superseded_function_header_paths;
        if (!current_type_path.empty())
            superseded_function_header_paths.emplace(std::filesystem::path{current_type_path}.generic_string());
        const auto append_member = [](core::GeneratedSourceFile& file, const core::GeneratedSourceFileMember& member) {
            if (std::ranges::find(file.members, member) == file.members.end())
                file.members.push_back(member);
        };
        // Verify all declarations can be rendered before moving the type or changing any generated-file ownership.
        // Otherwise an unavailable native artifact could leave a half-applied grouping operation behind.
        auto preflight_header = target_header;
        for (const auto& member : selected_members)
            if (member.role == core::GeneratedSourceEntityRole::declaration)
                append_member(preflight_header, member);
        mark_stage("preflight_shared_header");
        static_cast<void>(publish_mixed_header_file_layout(preflight_header, std::nullopt, {}, false));

        // Move the structure through the common type-location path first so old ownership is removed and dependent
        // headers switch to the new include. Legacy type-file bindings at this same path are promoted directly into
        // the generic file-membership projection before the shared header is reloaded below.
        mark_stage("move_structure_header");
        JsonValue type_location_changes{ArtifactChangeSet{}.to_json()};
        if (current_type_path != header_path) {
            type_location_changes = generated_source_entity_location_set(object({{"entityKind", "type"},
                                                                                 {"entityId", type_id},
                                                                                 {"role", "declaration"},
                                                                                 {"relativePath", header_path}}),
                                                                         true);
        } else if (!current_type_owner->has_value()) {
            type_location_changes = type_rpc_service().type_update(
                object({{"typeId", type_id},
                        {"relativePath", header_path},
                        {"expectedRevision", static_cast<std::int64_t>(selected_type->revision)}}),
                false, false);
        }
        const auto relocated_query = context_.project_state.facade->query();
        mark_stage("reload_after_structure_move");
        snapshot = relocated_query ? relocated_query->pinned_snapshot() : nullptr;
        if (!snapshot)
            throw RpcError{-32001, "Unable to reload project records after moving the structure header."};
        const auto relocated_header = snapshot->generated_source_file_by_path(header_path);
        if (!relocated_header || !relocated_header->has_value())
            throw RpcError{-32001, "The structure was not assigned to its shared generated header."};
        target_header = relocated_header->value();
        target_header.order_mode = core::GeneratedSourceOrderMode::automatic;
        target_header.group_by_namespace = true;
        const auto relocated_implementation = snapshot->generated_source_file_by_path(implementation_path);
        if (!relocated_implementation)
            throw RpcError{-32001, "Unable to reload the structure-method implementation file."};
        if (relocated_implementation->has_value()) {
            target_implementation = relocated_implementation->value();
            target_implementation.order_mode = core::GeneratedSourceOrderMode::automatic;
            target_implementation.group_by_namespace = true;
        }

        std::map<core::GeneratedSourceFileMember, std::string> owners_by_member;
        constexpr auto owner_batch_size = core::contracts::maximum_generated_source_member_owner_batch_size;
        mark_stage("resolve_member_owners");
        for (std::size_t offset{}; offset < selected_members.size(); offset += owner_batch_size) {
            const auto count = std::min(owner_batch_size, selected_members.size() - offset);
            const auto owners = snapshot->generated_source_member_owners(
                std::span<const core::GeneratedSourceFileMember>{selected_members}.subspan(offset, count));
            if (!owners)
                throw RpcError{-32001, "Unable to resolve current structure-method owners: " + owners.error().message};
            for (const auto& owner : *owners)
                owners_by_member.emplace(owner.member, owner.file_id);
        }
        std::set<std::string, std::less<>> old_file_ids;
        for (const auto& [member, file_id] : owners_by_member) {
            static_cast<void>(member);
            if (file_id != target_header.id && file_id != target_implementation.id)
                old_file_ids.emplace(file_id);
        }

        std::vector<std::string> old_file_id_batch;
        old_file_id_batch.reserve(old_file_ids.size());
        for (const auto& id : old_file_ids)
            old_file_id_batch.push_back(id);
        std::map<std::string, core::GeneratedSourceFile, std::less<>> old_files_by_id;
        mark_stage("load_affected_file_layouts");
        for (std::size_t offset{}; offset < old_file_id_batch.size();
             offset += core::contracts::maximum_generated_source_file_identity_batch_size) {
            const auto count = std::min(core::contracts::maximum_generated_source_file_identity_batch_size,
                                        old_file_id_batch.size() - offset);
            const auto files = snapshot->generated_source_files_by_identity(
                std::span<const std::string>{old_file_id_batch}.subspan(offset, count));
            if (!files)
                throw RpcError{-32001, "Unable to load current structure-method files: " + files.error().message};
            for (const auto& file : *files)
                old_files_by_id.emplace(file.id, file);
        }
        for (const auto& [member, file_id] : owners_by_member) {
            if (member.entity_kind != core::GeneratedSourceEntityKind::function ||
                member.role != core::GeneratedSourceEntityRole::declaration)
                continue;
            if (const auto old_file = old_files_by_id.find(file_id); old_file != old_files_by_id.end())
                superseded_function_header_paths.emplace(
                    std::filesystem::path{old_file->second.relative_path}.generic_string());
            else if (file_id == target_header.id)
                superseded_function_header_paths.emplace(std::filesystem::path{target_header.relative_path}.generic_string());
        }

        for (const auto& member : selected_members)
            append_member(member.role == core::GeneratedSourceEntityRole::definition ? target_implementation
                                                                                     : target_header,
                          member);
        const bool publish_implementation = !target_implementation.members.empty();

        std::set<core::GeneratedSourceFileMember> moved_members(selected_members.begin(), selected_members.end());
        std::vector<core::GeneratedSourceFile> files_to_upsert;
        std::vector<std::string> files_to_remove;
        for (auto& [id, file] : old_files_by_id) {
            static_cast<void>(id);
            std::erase_if(file.members, [&](const auto& member) { return moved_members.contains(member); });
            if (file.members.empty())
                files_to_remove.push_back(file.id);
            else
                files_to_upsert.push_back(file);
        }
        files_to_upsert.push_back(target_header);
        if (publish_implementation) {
            files_to_upsert.push_back(target_implementation);
        } else if (target_implementation_existed) {
            // Recover cleanly from older attempts that committed an empty implementation layout before publishing.
            files_to_remove.push_back(target_implementation.id);
        }
        if (files_to_upsert.size() + files_to_remove.size() > 256U)
            throw RpcError{
                -32602, "Collecting these methods would update more than 256 generated files; no changes were made."};
        if (matching_functions.size() > 9'000U)
            throw RpcError{-32602,
                           "Collecting more than 9000 functions in one synchronous source update is not supported."};
        std::unique_lock publication_lock{context_.source_publication_mutex, std::defer_lock};
        mark_stage("commit_file_ownership");
        publication_lock.lock();
        const auto current_query = context_.project_state.facade->query();
        if (!current_query || current_query->current_revision().value != snapshot->current_revision().value)
            throw RpcError{-32001, "The structure-method file layout changed during collection; retry the operation."};
        const auto committed = context_.project_state.facade->mutate_generated_source_files(
            std::move(files_to_upsert), files_to_remove, snapshot->current_revision());
        if (!committed)
            throw RpcError{-32001, "Unable to assign the collected structure methods: " + committed.error().message};

        const auto updated_query = context_.project_state.facade->query();
        mark_stage("verify_committed_layouts");
        const auto updated_header = updated_query->generated_source_file(target_header.id);
        const auto updated_implementation = updated_query->generated_source_file(target_implementation.id);
        if (!updated_header || !updated_header->has_value() || !updated_implementation ||
            updated_implementation->has_value() != publish_implementation)
            throw RpcError{-32001, "The collected structure-method file assignments were not projected."};

        ArtifactChangeSet changes;
        const auto append_unique = [](std::vector<std::string>& destination, std::string_view path) {
            if (std::ranges::find(destination, path) == destination.end())
                destination.emplace_back(path);
        };
        const auto merge_type_paths = [&](std::string_view key, std::vector<std::string>& destination) {
            const auto* paths = type_location_changes.find(key);
            if (paths == nullptr || !paths->is_array())
                return;
            for (const auto& path : paths->array())
                if (path.is_string())
                    append_unique(destination, path.string());
        };
        merge_type_paths("changedFiles", changes.changed_files);
        merge_type_paths("removedFiles", changes.removed_files);
        merge_type_paths("invalidatedFiles", changes.invalidated_files);
        mark_stage("publish_grouped_files");
        publish_function_file_layout(updated_header->value());
        append_unique(changes.changed_files, header_path);
        append_unique(changes.invalidated_files, header_path);
        if (publish_implementation) {
            publish_function_file_layout(updated_implementation->value(), std::nullopt, {},
                                         &prepared_function_artifacts, true,
                                         &superseded_function_header_paths);
            append_unique(changes.changed_files, implementation_path);
            append_unique(changes.invalidated_files, implementation_path);
        } else if (target_implementation_existed) {
            const auto stale_implementation_path =
                std::filesystem::path{context_.project_state.descriptor.rootPath} / "recode" / implementation_path;
            append_unique(changes.invalidated_files, implementation_path);
            if (source::GeneratedSourceRepository::remove_generated_file(stale_implementation_path))
                append_unique(changes.removed_files, implementation_path);
        }
        for (const auto& [id, file] : old_files_by_id) {
            static_cast<void>(id);
            if (file.members.empty())
                continue;
            publish_function_file_layout(file);
            append_unique(changes.changed_files, file.relative_path);
            append_unique(changes.invalidated_files, file.relative_path);
        }
        for (const auto& id : files_to_remove) {
            const auto retired =
                std::ranges::find_if(old_files_by_id, [&](const auto& entry) { return entry.second.id == id; });
            if (retired == old_files_by_id.end())
                continue;
            const auto old_path = std::filesystem::path{context_.project_state.descriptor.rootPath} / "recode" /
                                  std::filesystem::path{retired->second.relative_path};
            if (source::GeneratedSourceRepository::remove_generated_file(old_path)) {
                append_unique(changes.removed_files, retired->second.relative_path);
                append_unique(changes.invalidated_files, retired->second.relative_path);
            }
        }
        changes.source_version = source_version();
        changes.revision = changes.source_version;
        auto result = changes.to_json().object();
        result.emplace("entityId", type_id);
        result.emplace("functionCount", static_cast<std::int64_t>(matching_functions.size()));
        result.emplace("candidateFunctionCount", static_cast<std::int64_t>(candidate_function_count));
        result.emplace("skippedFunctionCount", static_cast<std::int64_t>(skipped_function_count));
        result.emplace("indexCoverage", std::string{coverage_name(*observed_type_use_coverage)});
        return JsonValue{std::move(result)};
    }

    /// Publishes generated source metadata; function decompilation is controlled only through the durable task queue.
    /// @param background_generation Requests nonblocking queueing for an eligible generated-source pass.
    /// @param omit_function_inventory Publishes shared headers and observes queued work without building a
    /// project-wide function-file list.
    /// @param generation_finalizer Allows the background observer to publish the final manifest before reporting
    /// generation complete.
    /// @return Canonical generated file inventory and current function-generation progress.
    [[nodiscard]] JsonValue source_tree(bool background_generation = false, bool omit_function_inventory = false,
                                        bool generation_finalizer = false) {
        telemetry::Span span{"source.tree", telemetry::current_operation_id(), telemetry::SpanKind::internal, "source"};
        const auto source_tree_started_at = std::chrono::steady_clock::now();
        if (!context_.project_state.facade) {
            span.result("no_project");
            return object({{"rootRelativePath", "recode"},
                           {"rootPath", ""},
                           {"sourceVersion", std::int64_t{0}},
                           {"generationPending", false},
                           {"generation", object({{"state", "idle"},
                                                  {"completedFunctions", std::int64_t{0}},
                                                  {"totalFunctions", std::int64_t{0}},
                                                  {"errors", JsonValue::Array{}}})},
                           {"removedFiles", JsonValue::Array{}},
                           {"files", JsonValue::Array{}}});
        }

        // Function source files are materialized only by explicit task-queue admission or an interactive request.
        const bool function_generation_allowed = context_.project_state.analyzed;
        span.attribute("recode.source.tree.analysis_complete", function_generation_allowed);
        span.attribute("recode.source.tree.function_inventory_omitted", omit_function_inventory);
        auto query = context_.project_state.facade->query()->pinned_snapshot();
        const auto namespace_index_result = namespace_path_mapping_index(query);
        if (!namespace_index_result)
            throw RpcError{-32001, "Unable to load namespace rename mappings: " + namespace_index_result.error().message};
        const auto namespace_index = *namespace_index_result;
        constexpr std::size_t synchronous_catalog_limit{4'096U};
        constexpr std::size_t bounded_complete_inventory_limit{512U};
        if (!generation_finalizer && query && context_.query_state.project_function_count > synchronous_catalog_limit) {
            const auto file_page = query->project_model_enumeration_page(
                {core::contracts::ProjectModelEnumerationKind::data_type_files}, 0U, 1U);
            if (file_page && core::contracts::validate_project_model_enumeration_page(
                                 *file_page, core::contracts::ProjectModelEnumerationKind::data_type_files, 0U, 1U)) {
                span.attribute("recode.source.tree.defer_reason", "large_function_catalog");
                return deferred_source_tree(file_page->total_count, context_.query_state.project_function_count);
            }
        }
        if (!generation_finalizer && (background_generation || omit_function_inventory) && query &&
            context_.query_state.project_function_count <= synchronous_catalog_limit) {
            const auto types = query->project_model_enumeration_page(
                {core::contracts::ProjectModelEnumerationKind::data_types}, 0U, 1U);
            if (types &&
                core::contracts::validate_project_model_enumeration_page(
                    *types, core::contracts::ProjectModelEnumerationKind::data_types, 0U, 1U) &&
                types->total_count > synchronous_catalog_limit) {
                const auto files = query->project_model_enumeration_page(
                    {core::contracts::ProjectModelEnumerationKind::data_type_files}, 0U, 1U);
                const auto file_count = files ? files->total_count : 0U;
                span.attribute("recode.source.tree.defer_reason", "large_type_catalog");
                auto source_function_count = context_.query_state.project_function_count;
                if (function_generation_allowed) {
                    // The type catalog may be too large for a synchronous tree response while the function catalog
                    // is still small enough to count safely. Keep progress restricted to local body-backed functions.
                    source_function_count = 0U;
                    constexpr auto page_size = core::contracts::maximum_project_model_enumeration_page_size;
                    std::size_t offset{};
                    std::optional<std::size_t> expected_total;
                    while (!expected_total || offset < *expected_total) {
                        const auto page = query->project_model_enumeration_page(
                            {core::contracts::ProjectModelEnumerationKind::functions}, offset, page_size);
                        if (!page)
                            throw RpcError{-32000, page.error().message};
                        if (const auto valid = core::contracts::validate_project_model_enumeration_page(
                                *page, core::contracts::ProjectModelEnumerationKind::functions, offset, page_size,
                                expected_total);
                            !valid)
                            throw RpcError{-32000, valid.error().message};
                        const auto* functions = std::get_if<std::vector<core::FunctionSnapshot>>(&page->rows);
                        if (functions == nullptr)
                            throw RpcError{-32000, "Project function page returned a different row family"};
                        expected_total = page->total_count;
                        for (const auto& function : *functions)
                            if (source::is_function_source_candidate(function))
                                ++source_function_count;
                        if (functions->empty())
                            break;
                        offset += functions->size();
                    }
                }
                return deferred_source_tree(file_count, source_function_count);
            }
        }
        std::vector<std::string> no_code_function_ids;
        if (function_generation_allowed) {
            const auto no_code = context_.project_state.facade->no_code_function_identities();
            if (!no_code)
                throw RpcError{-32000, no_code.error().message};
            no_code_function_ids = std::move(*no_code);
        }
        span.attribute("recode.source.tree.no_code_function_count",
                       static_cast<std::int64_t>(no_code_function_ids.size()));
        std::vector<core::FunctionSnapshot> source_functions;
        std::size_t source_function_count{};
        bool function_inventory_complete =
            context_.query_state.functions.size() >= context_.query_state.project_function_count;
        if (function_generation_allowed) {
            if (omit_function_inventory) {
                // Keep large-project source inventory reads bounded and avoid retaining the full function catalog.
                // retain the count needed for progress. This path must not enqueue or materialize function artifacts.
                source_function_count = static_cast<std::size_t>(
                    std::ranges::count_if(context_.query_state.functions, [&](const auto& function) {
                        return source::is_function_source_candidate(function) &&
                               !std::ranges::binary_search(no_code_function_ids, function.key.entity.value());
                    }));
                if (context_.query_state.functions.size() < context_.query_state.project_function_count) {
                    // The interactive model is only a prefix. Count all local body-backed functions in bounded pages
                    // without retaining a project-wide source inventory or treating imported externals as candidates.
                    source_function_count = 0U;
                    constexpr auto page_size = core::contracts::maximum_project_model_enumeration_page_size;
                    std::size_t offset{};
                    std::optional<std::size_t> expected_total;
                    while (!expected_total || offset < *expected_total) {
                        auto page = query->project_model_enumeration_page(
                            {core::contracts::ProjectModelEnumerationKind::functions}, offset, page_size);
                        if (!page)
                            throw RpcError{-32000, page.error().message};
                        if (const auto valid = core::contracts::validate_project_model_enumeration_page(
                                *page, core::contracts::ProjectModelEnumerationKind::functions, offset, page_size,
                                expected_total);
                            !valid)
                            throw RpcError{-32000, valid.error().message};
                        const auto* functions = std::get_if<std::vector<core::FunctionSnapshot>>(&page->rows);
                        if (functions == nullptr)
                            throw RpcError{-32000, "Project function page returned a different row family"};
                        expected_total = page->total_count;
                        for (const auto& function : *functions)
                            if (source::is_function_source_candidate(function) &&
                                !std::ranges::binary_search(no_code_function_ids, function.key.entity.value()))
                                ++source_function_count;
                        if (functions->empty())
                            break;
                        offset += functions->size();
                    }
                }
            } else {
                // The interactive model keeps at most 256 functions. Small projects can still publish a complete,
                // reusable source manifest by reading a strictly bounded inventory; large projects stay page-backed.
                if (!function_inventory_complete &&
                    context_.query_state.project_function_count <= bounded_complete_inventory_limit) {
                    constexpr auto page_size = core::contracts::maximum_project_model_enumeration_page_size;
                    std::size_t offset{};
                    std::optional<std::size_t> expected_total;
                    while (!expected_total || offset < *expected_total) {
                        auto page = query->project_model_enumeration_page(
                            {core::contracts::ProjectModelEnumerationKind::functions}, offset, page_size);
                        if (!page)
                            throw RpcError{-32000, page.error().message};
                        if (const auto valid = core::contracts::validate_project_model_enumeration_page(
                                *page, core::contracts::ProjectModelEnumerationKind::functions, offset, page_size,
                                expected_total);
                            !valid)
                            throw RpcError{-32000, valid.error().message};
                        auto* functions = std::get_if<std::vector<core::FunctionSnapshot>>(&page->rows);
                        if (functions == nullptr)
                            throw RpcError{-32000, "Project function page returned a different row family"};
                        expected_total = page->total_count;
                        for (const auto& function : *functions)
                            if (source::is_function_source_candidate(function) &&
                                !std::ranges::binary_search(no_code_function_ids, function.key.entity.value()))
                                source_functions.push_back(function);
                        if (functions->empty())
                            break;
                        offset += functions->size();
                    }
                    function_inventory_complete =
                        expected_total.has_value() && *expected_total == context_.query_state.project_function_count;
                } else {
                    source_functions.reserve(context_.query_state.functions.size());
                    for (const auto& function : context_.query_state.functions)
                        // A terminal no-code task is searchable but has no source artifact to publish.
                        if (source::is_function_source_candidate(function) &&
                            !std::ranges::binary_search(no_code_function_ids, function.key.entity.value()))
                            source_functions.push_back(function);
                }
                source_function_count = source_functions.size();
            }
        }
        // The interactive model intentionally retains only its first bounded function page. Preserve files recently
        // emitted by queued requests by resolving their names/entries in set-oriented SQLite batches. The 512-ID
        // window and 64-ID batches bound both memory and SQL work independently of project size.
        if (function_generation_allowed && !omit_function_inventory) {
            // A durable single-function task can publish files before the first source/tree request initializes the
            // generation project ID. Preserve those fresh markers on that first request; refresh_model and project
            // close already clear them at lifecycle boundaries. Clear only when replacing a previously known project.
            if (!context_.source_state.generation_project_id.empty() &&
                context_.source_state.generation_project_id != context_.project_state.descriptor.id)
                context_.source_state.materialized_function_ids.clear();
            std::unordered_set<std::string> represented_ids;
            represented_ids.reserve(source_functions.size() + MaterializedFunctionIds::maximum_size);
            for (const auto& function : source_functions)
                represented_ids.insert(function.key.entity.value());
            const auto materialized_ids = context_.source_state.materialized_function_ids.snapshot();
            constexpr auto identity_batch_size = core::contracts::function_identity_metadata_read_batch_size;
            for (std::size_t offset{}; offset < materialized_ids.size(); offset += identity_batch_size) {
                const auto count = std::min(identity_batch_size, materialized_ids.size() - offset);
                const auto batch = std::span<const std::string>{materialized_ids}.subspan(offset, count);
                const auto metadata = query->function_metadata_by_identity(batch);
                if (!metadata)
                    throw RpcError{-32000,
                                   "Unable to resolve materialized function files: " + metadata.error().message};
                for (const auto& item : *metadata) {
                    // A previously attempted function can be terminally classified as no-code by the durable
                    // decompilation index. Do not reintroduce it through the bounded materialized-ID overlay after
                    // the main catalog correctly omitted it.
                    if (represented_ids.contains(item.identity.value()) ||
                        std::ranges::binary_search(no_code_function_ids, item.identity.value()))
                        continue;
                    // The queue only publishes source pairs for local, body-backed functions. For file inventory,
                    // their canonical identity, name, and entry are sufficient; no function body is hydrated here.
                    core::FunctionSnapshot function;
                    function.key = core::FunctionKey{item.identity, item.entry};
                    function.name = item.name;
                    source_functions.push_back(std::move(function));
                    represented_ids.insert(item.identity.value());
                    ++source_function_count;
                }
            }
            std::ranges::sort(source_functions, [](const auto& left, const auto& right) {
                if (left.key.entry != right.key.entry)
                    return left.key.entry < right.key.entry;
                return left.key.entity < right.key.entity;
            });
        }
        const std::span<const core::FunctionSnapshot> functions_to_publish =
            omit_function_inventory ? std::span<const core::FunctionSnapshot>{}
                                    : std::span<const core::FunctionSnapshot>{source_functions};

        // Shared-header publication does not need source-map address intervals or the prototype-fallback spelling
        // catalog. Build those project-wide indices only when this pass can materialize function artifacts or a later
        // source-map/prototype request explicitly asks for them.
        const auto generation_population =
            function_inventory_complete ? source_function_count
                                        : std::max(source_function_count, context_.query_state.project_function_count);
        // source/tree only publishes canonical shared files and inventories. The task queue owns all function work.
        const bool full_function_generation_allowed = false;
        const auto project_metadata = source_project_metadata(
            query, false, function_generation_allowed && full_function_generation_allowed && !omit_function_inventory,
            {}, {}, true);
        const auto& types = project_metadata->data_types;
        const auto current_source_version = source_version();
        const auto project_id = context_.project_state.descriptor.id;
        const auto generated_root = std::filesystem::path(context_.project_state.descriptor.rootPath) / "recode";
        const bool global_files_are_current =
            reusable_global_header_manifest(std::filesystem::path(context_.project_state.descriptor.rootPath),
                                            project_id, current_source_version)
                .has_value();
        /// Confirms a function file-pair marker still corresponds to two regular files on disk.
        const auto function_files_exist = [this, &generated_root, query](const auto& function) {
            std::error_code source_error;
            std::error_code header_error;
            const auto source_relative =
                assigned_function_source_relative_path(query, function, core::GeneratedSourceEntityRole::definition);
            const auto header_relative =
                assigned_function_source_relative_path(query, function, core::GeneratedSourceEntityRole::declaration);
            const bool source_exists = std::filesystem::is_regular_file(generated_root / source_relative, source_error);
            const bool header_exists = header_relative.empty() ||
                                       std::filesystem::is_regular_file(generated_root / header_relative, header_error);
            return source_exists && header_exists && !source_error && !header_error;
        };
        // Function work is intentionally started through taskQueue/startDecompileAll or a selected-function request.
        const bool function_generation_requested = false;
        span.attribute("recode.source.tree.full_generation_allowed", full_function_generation_allowed);
        const bool manifest_current =
            function_generation_allowed && !omit_function_inventory && function_inventory_complete &&
            source::GeneratedSourceRepository::has_current_function_manifest(
                generated_root, current_source_version, functions_to_publish,
                context_.query_state.project_function_count) &&
            std::ranges::all_of(functions_to_publish,
                                [this, query](const auto& function) {
                                    return assigned_function_source_relative_path(
                                               query, function, core::GeneratedSourceEntityRole::definition) ==
                                               source::GeneratedSourceRepository::function_source_relative_path(
                                                   function, ".cpp", context_.query_state.project_function_count) &&
                                           assigned_function_source_relative_path(
                                               query, function, core::GeneratedSourceEntityRole::declaration) ==
                                               source::GeneratedSourceRepository::function_source_relative_path(
                                                   function, ".h", context_.query_state.project_function_count);
                                }) &&
            std::ranges::all_of(functions_to_publish, function_files_exist);
        if (context_.source_state.generation_project_id != project_id) {
            // A durable single-function task can publish source files before the first source/tree request records
            // this project ID. refresh_model and project close clear markers at lifecycle boundaries, so only a
            // change from one non-empty project identity means the recent marker window belongs to another project.
            if (!context_.source_state.generation_project_id.empty())
                context_.source_state.materialized_function_ids.clear();
            if (context_.source_state.generation_worker_running) {
                ++context_.source_state.generation_epoch;
                if (context_.generation_worker.joinable())
                    context_.generation_worker.request_stop();
                context_.source_state.generation_project_id = project_id;
                context_.source_state.generation_pending = true;
                context_.source_state.generation_complete = false;
                context_.source_state.generation_source_version = current_source_version;
                context_.source_state.generation_completed_functions = 0U;
                context_.source_state.generation_total_functions = source_function_count;
                context_.source_state.generation_errors.clear();
                context_.source_state.generation_repair_attempts = 0U;
            } else {
                context_.source_state.generation_project_id = project_id;
                context_.source_state.generation_pending = false;
                context_.source_state.generation_complete = false;
                context_.source_state.generation_source_version = 0U;
                context_.source_state.generation_completed_functions = 0U;
                // Keep the progress endpoint useful when automatic generation is deferred by policy. The imported
                // candidate count is known, but completed stays zero and no decompilation task is admitted.
                context_.source_state.generation_total_functions = source_function_count;
                context_.source_state.generation_errors.clear();
                context_.source_state.generation_repair_attempts = 0U;
            }
        }
        // Reuse the canonical type-file inventory already loaded for metadata and header rendering.
        const auto& bindings = project_metadata->data_type_files;
        // One header per imported datatype can mean thousands of bindings, so resolve memberships through one shared
        // ID index instead of rescanning the complete descriptor vector for every file.
        std::unordered_map<std::string_view, const core::DataTypeDescriptor*> source_tree_types_by_id;
        source_tree_types_by_id.reserve(types.size());
        for (const auto& type : types)
            source_tree_types_by_id.emplace(type.id, &type);
        std::unordered_map<std::string, core::GeneratedSourceFile> source_tree_layouts_by_id;
        source_tree_layouts_by_id.reserve(bindings.size());
        std::vector<std::string> source_tree_file_ids;
        source_tree_file_ids.reserve(bindings.size());
        for (const auto& binding : bindings)
            source_tree_file_ids.push_back(binding.id);
        constexpr auto source_tree_layout_batch_size =
            core::contracts::maximum_generated_source_file_identity_batch_size;
        for (std::size_t offset{}; offset < source_tree_file_ids.size(); offset += source_tree_layout_batch_size) {
            const auto count = std::min(source_tree_layout_batch_size, source_tree_file_ids.size() - offset);
            const auto layouts = query->generated_source_files_by_identity(
                std::span<const std::string>{source_tree_file_ids}.subspan(offset, count));
            if (!layouts)
                throw RpcError{-32001, "Unable to resolve generated source layouts for type headers: " +
                                           layouts.error().message};
            for (const auto& layout : *layouts)
                source_tree_layouts_by_id.emplace(layout.id, layout);
        }
        std::vector<source::SourceTreeTypeFile> type_files;
        type_files.reserve(bindings.size());
        for (const auto& binding : bindings) {
            std::vector<core::DataTypeDescriptor> bound_types;
            for (const auto& type_id : binding.type_ids) {
                const auto iterator = source_tree_types_by_id.find(type_id);
                if (iterator != source_tree_types_by_id.end())
                    bound_types.push_back(*iterator->second);
            }
            std::optional<core::GeneratedSourceFile> layout;
            if (const auto found = source_tree_layouts_by_id.find(binding.id); found != source_tree_layouts_by_id.end())
                layout = found->second;
            type_files.push_back(source::SourceTreeTypeFile{binding, std::move(bound_types), std::move(layout)});
        }
        bool missing_mixed_header{};
        for (const auto& file : type_files) {
            if (!file.generated_layout || !std::ranges::any_of(file.generated_layout->members, [](const auto& member) {
                    return member.entity_kind != core::GeneratedSourceEntityKind::data_type;
                }))
                continue;
            std::error_code status_error;
            const bool exists =
                std::filesystem::is_regular_file(generated_root / file.binding.relative_path, status_error);
            if (status_error == std::errc::no_such_file_or_directory)
                status_error.clear();
            if (status_error)
                throw RpcError{-32001, "Unable to inspect mixed generated header " + file.binding.relative_path + ": " +
                                           status_error.message()};
            missing_mixed_header = missing_mixed_header || !exists;
        }
        const auto current_type_header_fingerprint =
            missing_mixed_header
                ? std::optional<std::uint64_t>{}
                : type_header_tree_fingerprint(generated_root, project_id, current_source_version, bindings, types);
        bool type_files_are_current{};
        {
            const std::scoped_lock fingerprint_lock{context_.source_state.type_header_fingerprint_mutex};
            type_files_are_current = current_type_header_fingerprint.has_value() &&
                                     context_.source_state.type_header_fingerprint == current_type_header_fingerprint;
        }
        span.attribute("recode.source.tree.type_headers_reused", type_files_are_current);

        // Type headers render from this immutable inventory; borrowed pointers keep each referenced-type lookup local.
        const auto find_source_tree_type = [&source_tree_types_by_id](std::string_view id) {
            const auto found = source_tree_types_by_id.find(id);
            return found == source_tree_types_by_id.end() ? nullptr : found->second;
        };
        const auto render_source_tree_namespace = [namespace_index](std::string_view name_space) {
            return TypeRendering::source_namespace_name(core::current_namespace_path(*namespace_index, name_space));
        };
        const TypeRendering::SourceTypeNameRenderer render_source_tree_type_name =
            [](const core::DataTypeDescriptor& type) { return TypeRendering::source_name(type); };
        const source::GeneratedSourceTextContext source_tree_text_context{
            .data_type_files = bindings,
            .type_file_paths_by_id = source::GeneratedSourceTextBuilder::index_type_file_paths(bindings),
            .source_namespace_name = render_source_tree_namespace,
            .source_type_name = render_source_tree_type_name,
            .find_type = find_source_tree_type,
            .source_type_spelling =
                [find_source_tree_type, render_source_tree_namespace,
                 render_source_tree_type_name](std::string_view id) {
                    return TypeRendering::source_spelling(id, find_source_tree_type, render_source_tree_namespace,
                                                          render_source_tree_type_name);
                },
            .source_type_declaration =
                [find_source_tree_type, render_source_tree_namespace,
                 render_source_tree_type_name](std::string_view id, std::string declarator) {
                    return TypeRendering::source_declaration(id, std::move(declarator), find_source_tree_type,
                                                             render_source_tree_namespace,
                                                             render_source_tree_type_name);
                }};

        if (manifest_current && !context_.source_state.generation_worker_running) {
            context_.source_state.generation_pending = false;
            context_.source_state.generation_complete = true;
            context_.source_state.generation_source_version = current_source_version;
            context_.source_state.generation_completed_functions = source_function_count;
            context_.source_state.generation_total_functions = source_function_count;
            context_.source_state.generation_errors.clear();
            context_.source_state.generation_repair_attempts = 0U;
            for (const auto& function : source_functions)
                context_.source_state.materialized_function_ids.insert(function.key.entity.value());
        }

        // Queue only bounded identity pages; durable tasks identify functions by stable ID and carry native provenance.
        constexpr std::size_t source_generation_page_size{500U};
        std::vector<std::string> pending_function_page;
        pending_function_page.reserve(source_generation_page_size);
        std::size_t pending_function_count{};
        std::size_t queued_function_count{};
        std::size_t cached_function_artifact_count{};
        std::size_t materialized_function_file_count{};
        const bool should_queue_missing_functions =
            function_generation_requested && !omit_function_inventory && !context_.source_state.generation_pending;
        const auto enqueue_pending_page = [&] {
            if (pending_function_page.empty())
                return;
            const auto queued = context_.project_state.facade->enqueue_decompilation_refresh({}, pending_function_page,
                                                                                             false, 20);
            if (!queued)
                throw RpcError{-32001,
                               "Missing generated function files could not be queued: " + queued.error().message};
            queued_function_count += pending_function_page.size();
            pending_function_page.clear();
        };
        if (omit_function_inventory) {
            // A deferred inventory may already have durable tasks queued. Count candidates and observe that task lane
            // without copying snapshots or building a page of every imported function identity here.
            pending_function_count = source_function_count;
        } else {
            for (const auto& function : source_functions) {
                const auto& function_id = function.key.entity.value();
                const bool file_pair_exists = function_files_exist(function);
                if (function_generation_allowed && file_pair_exists &&
                    (manifest_current || context_.source_state.materialized_function_ids.contains(function_id))) {
                    ++materialized_function_file_count;
                    continue;
                }
                // A stale in-memory marker must not make a deleted or partially written pair look complete.
                if (!file_pair_exists)
                    context_.source_state.materialized_function_ids.erase(function_id);
                if (function_generation_allowed && has_cached_function_source_artifact(function)) {
                    ++cached_function_artifact_count;
                }
                // Cached presentation data still needs a durable task when either generated file is absent.
                ++pending_function_count;
                if (should_queue_missing_functions) {
                    pending_function_page.push_back(function_id);
                    if (pending_function_page.size() == source_generation_page_size)
                        enqueue_pending_page();
                }
            }
        }
        enqueue_pending_page();

        if (function_generation_allowed && pending_function_count == 0U &&
            !context_.source_state.generation_worker_running) {
            context_.source_state.generation_complete = true;
            context_.source_state.generation_source_version = current_source_version;
            context_.source_state.generation_completed_functions = source_function_count;
            context_.source_state.generation_total_functions = source_function_count;
        }
        const bool generation_revision_matches =
            context_.source_state.generation_complete &&
            context_.source_state.generation_source_version == current_source_version &&
            context_.source_state.generation_errors.empty();
        const bool observe_existing_function_generation = omit_function_inventory && pending_function_count != 0U;
        if (function_generation_allowed && function_generation_requested && !manifest_current &&
            !context_.source_state.generation_worker_running && !generation_revision_matches &&
            (queued_function_count != 0U || observe_existing_function_generation)) {
            if (context_.generation_worker.joinable() &&
                context_.generation_worker.get_id() != std::this_thread::get_id())
                context_.generation_worker.join();
            if (!context_.source_state.generation_pending ||
                context_.source_state.generation_source_version != current_source_version)
                ++context_.source_state.generation_epoch;
            context_.source_state.generation_project_id = context_.project_state.descriptor.id;
            context_.source_state.generation_pending = true;
            context_.source_state.generation_complete = false;
            if (context_.source_state.generation_source_version != current_source_version)
                context_.source_state.generation_repair_attempts = 0U;
            context_.source_state.generation_source_version = current_source_version;
            context_.source_state.generation_completed_functions = source_function_count - pending_function_count;
            context_.source_state.generation_total_functions = source_function_count;
            context_.source_state.generation_errors.clear();
            context_.source_state.generation_worker_running = true;
            try {
                const auto observed_function_count =
                    omit_function_inventory ? pending_function_count : queued_function_count;
                start_function_source_generation(context_.project_state.facade, observed_function_count,
                                                 context_.source_state.generation_epoch,
                                                 telemetry::capture_context(telemetry::current_operation_id()));
            } catch (const std::exception& error) {
                context_.source_state.generation_pending = false;
                context_.source_state.generation_complete = true;
                context_.source_state.generation_worker_running = false;
                context_.source_state.generation_errors.push_back(
                    source::SourceTreeGenerationError{"background-worker", error.what()});
            }
        }

        const bool defer_function_materialization =
            omit_function_inventory || !function_generation_allowed || pending_function_count != 0U ||
            context_.source_state.generation_pending ||
            (context_.source_state.generation_worker_running && !generation_finalizer) ||
            !context_.source_state.generation_errors.empty();
        const auto generation_state = !function_generation_allowed                       ? std::string{"idle"}
                                      : context_.source_state.generation_worker_running  ? std::string{"running"}
                                      : context_.source_state.generation_pending         ? std::string{"queued"}
                                      : !context_.source_state.generation_errors.empty() ? std::string{"partial"}
                                      : generation_revision_matches || manifest_current || pending_function_count == 0U
                                          ? std::string{"complete"}
                                          : std::string{"idle"};
        const source::SourceTreeGenerationStatus generation{
            generation_state,
            !function_generation_allowed   ? 0U
            : pending_function_count == 0U ? source_function_count
                                           : context_.source_state.generation_completed_functions,
            !function_generation_allowed                             ? 0U
            : context_.source_state.generation_total_functions == 0U ? source_function_count
                                                                     : context_.source_state.generation_total_functions,
            context_.source_state.generation_errors};
        // These bounded counts make cache misses visible without attaching function IDs or source contents to
        // telemetry.
        span.attribute("recode.source.tree.function_count", static_cast<std::int64_t>(source_function_count));
        span.attribute("recode.source.tree.pending_function_count", static_cast<std::int64_t>(pending_function_count));
        span.attribute("recode.source.tree.reusable_function_count",
                       static_cast<std::int64_t>(source_function_count - pending_function_count));
        span.attribute("recode.source.tree.generation_mode",
                       !function_generation_allowed                                     ? "deferred_until_analysis"
                       : !full_function_generation_allowed                              ? "manual_task_queue_only"
                       : context_.source_state.generation_pending                       ? "queued"
                       : pending_function_count != 0U && !function_generation_requested ? "deferred"
                       : pending_function_count != 0U                                   ? "queued"
                                                                                        : "cached");
        const source::SourceTreeContext context{
            .project_root = std::filesystem::path(context_.project_state.descriptor.rootPath),
            .source_version = current_source_version,
            .type_files_are_current = type_files_are_current,
            .global_files_are_current = global_files_are_current,
            .type_files = std::span<const source::SourceTreeTypeFile>{type_files},
            .functions = functions_to_publish,
            .function_layout_count = context_.query_state.project_function_count,
            .function_source_paths =
                [this, query](const auto& function) {
                    return std::pair{assigned_function_source_relative_path(query, function,
                                                                            core::GeneratedSourceEntityRole::definition)
                                         .generic_string(),
                                     assigned_function_source_relative_path(
                                         query, function, core::GeneratedSourceEntityRole::declaration)
                                         .generic_string()};
                },
            .function_materialization_pending = defer_function_materialization,
            .function_files_are_current = function_generation_allowed && manifest_current,
            .function_inventory_complete = function_inventory_complete,
            .managed_function_file_paths = [query]() -> std::optional<std::vector<std::string>> {
                constexpr std::size_t maximum_cleanup_inventory{10'000U};
                std::vector<std::string> paths;
                std::optional<std::string> after_path;
                do {
                    const auto page = query->generated_source_file_page(
                        {.path_prefix = "functions/", .after_path = after_path, .limit = 100U});
                    if (!page)
                        throw RpcError{-32001, "Unable to read managed function-file paths: " + page.error().message};
                    if (page->files.size() > maximum_cleanup_inventory - paths.size())
                        return std::nullopt;
                    for (const auto& file : page->files)
                        paths.push_back(file.relative_path);
                    after_path = page->next_after_path;
                } while (after_path.has_value());
                return paths;
            },
            .cached_function_artifact_count = cached_function_artifact_count,
            .materialized_function_file_count = materialized_function_file_count,
            .generation_candidate_count = pending_function_count,
            .function_generation = generation,
            .render_type_file =
                [this, query, project_metadata, &source_tree_text_context](
                    const source::SourceTreeTypeFile& file) {
                    const auto& generic_layout = file.generated_layout;
                    if (generic_layout && std::ranges::any_of(generic_layout->members, [](const auto& member) {
                            return member.entity_kind != core::GeneratedSourceEntityKind::data_type;
                        })) {
                        core::SourceMaterializedFile materialized;
                        static_cast<void>(publish_mixed_header_file_layout(*generic_layout, std::nullopt, {}, false,
                                                                          std::addressof(materialized)));
                        return materialized;
                    }
                    const auto source_text = source::GeneratedSourceTextBuilder::render_type_file(
                        file.types, file.binding.relative_path, source_tree_text_context,
                        generic_layout ? std::addressof(*generic_layout) : nullptr);
                    const auto snapshot_layout = generic_layout
                                                     ? *generic_layout
                                                     : source::GeneratedSourceTextBuilder::
                                                           manual_layout_from_type_file_binding(file.binding);
                    const auto identity = generic_layout
                                              ? core::SourceFileIdentity{
                                                    core::SourceFileIdentityKind::generated_layout,
                                                    generic_layout->id}
                                              : core::SourceFileIdentity{
                                                    core::SourceFileIdentityKind::data_type_binding,
                                                    file.binding.id};
                    return raw_source_file_snapshot(snapshot_layout, source_text, query, file.types, {}, identity,
                                                    project_metadata);
                },
            .publish_source_file = [this](const core::SourceMaterializedFile& file) {
                publish_materialized_source_file(file);
            },
            .function_artifact_available =
                [this, function_generation_allowed](const auto& function) {
                    return function_generation_allowed && has_cached_function_source_artifact(function);
                },
            .function_files_materialized =
                [this, function_generation_allowed](const auto& function) {
                    return function_generation_allowed &&
                           context_.source_state.materialized_function_ids.contains(function.key.entity.value());
                },
            .prepare_global_sources =
                [this, query, project_metadata, global_files_are_current, generated_root, &span] {
                    if (global_files_are_current) {
                        std::vector<source::SourceTreeGlobalFile> files;
                        bool all_files_exist = true;
                        std::optional<std::string> after_path;
                        do {
                            const auto page =
                                query->generated_source_file_page({.path_prefix = "globals/default",
                                                                   .after_path = after_path,
                                                                   .limit = 100U,
                                                                   .kind = core::GeneratedSourceFileKind::header});
                            if (!page)
                                throw RpcError{-32001, "Unable to read current global shard inventory: " +
                                                           page.error().message};
                            for (const auto& summary : page->files)
                                if (source::GeneratedSourceRepository::global_shard_index_from_path(
                                        summary.relative_path, context_.project_state.descriptor.rootPath)) {
                                    files.push_back({summary.id, summary.relative_path, {}});
                                    std::error_code status_error;
                                    if (!std::filesystem::is_regular_file(generated_root / summary.relative_path,
                                                                          status_error) ||
                                        status_error)
                                        all_files_exist = false;
                                }
                            after_path = page->next_after_path;
                        } while (after_path.has_value());
                        if (all_files_exist && !files.empty() &&
                            files.front().relative_path ==
                                source::GeneratedSourceRepository::global_header_relative_path().generic_string()) {
                            span.attribute("recode.source.global_header.reused", true);
                            return files;
                        }
                        // A valid on-disk manifest can outlive an incomplete legacy ownership index. Fall through to
                        // the bounded default-shard assignment path, which restores `globals/default.h` and keeps
                        // any existing append-only shard memberships intact.
                    }
                    // The source-tree request only renders cached analysis facts; missing functions belong to the
                    // queue.
                    auto symbols = collect_generated_global_symbols();
                    const auto global_aliases = merge_project_global_symbols(symbols, *project_metadata);
                    context_.source_state.repository.set_generated_global_symbols(symbols);
                    telemetry::Span global_header_span{"source.global_header.render", telemetry::current_operation_id(),
                                                       telemetry::SpanKind::internal, "source"};
                    global_header_span.attribute("recode.source.global_header.symbol_count",
                                                 static_cast<std::int64_t>(symbols.size()));
                    global_header_span.attribute("recode.source.global_header.type_count",
                                                 static_cast<std::int64_t>(project_metadata->data_types.size()));
                    global_header_span.attribute("recode.source.global_header.type_file_count",
                                                 static_cast<std::int64_t>(project_metadata->data_type_files.size()));
                    const auto render_started_at = std::chrono::steady_clock::now();
                    telemetry::log(
                        telemetry::Severity::info, "source", "Started imported project global-header rendering",
                        std::array{
                            telemetry::Field{"recode.source.global_header.symbol_count",
                                             static_cast<std::int64_t>(symbols.size())},
                            telemetry::Field{"recode.source.global_header.type_count",
                                             static_cast<std::int64_t>(project_metadata->data_types.size())},
                            telemetry::Field{"recode.source.global_header.type_file_count",
                                             static_cast<std::int64_t>(project_metadata->data_type_files.size())}});
                    auto files = prepare_default_global_sources(symbols, query, project_metadata, global_aliases);
                    std::int64_t total_bytes{};
                    for (const auto& file : files)
                        total_bytes += static_cast<std::int64_t>(file.source.size());
                    const auto render_elapsed_us = std::chrono::duration_cast<std::chrono::microseconds>(
                                                       std::chrono::steady_clock::now() - render_started_at)
                                                       .count();
                    global_header_span.attribute("recode.source.global_header.render_elapsed_us", render_elapsed_us);
                    global_header_span.attribute("recode.source.global_header.shard_count",
                                                 static_cast<std::int64_t>(files.size()));
                    global_header_span.attribute("recode.source.global_header.byte_count", total_bytes);
                    global_header_span.result("rendered");
                    span.attribute("recode.source.global_header_render_elapsed_us", render_elapsed_us);
                    return files;
                }};
        const auto inventory_prepare_elapsed_us = std::chrono::duration_cast<std::chrono::microseconds>(
                                                      std::chrono::steady_clock::now() - source_tree_started_at)
                                                      .count();
        const auto publish_started_at = std::chrono::steady_clock::now();
        const auto tree = source::GeneratedSourceTreeService::publish(context);
        const auto publish_elapsed_us =
            std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - publish_started_at)
                .count();
        const auto published_type_header_fingerprint =
            type_header_tree_fingerprint(generated_root, project_id, current_source_version, bindings, types);
        {
            const std::scoped_lock fingerprint_lock{context_.source_state.type_header_fingerprint_mutex};
            context_.source_state.type_header_fingerprint = published_type_header_fingerprint;
        }
        const auto finalize_started_at = std::chrono::steady_clock::now();
        if (!omit_function_inventory && function_generation_allowed && manifest_current) {
            for (const auto& function : source_functions)
                context_.source_state.materialized_function_ids.insert(function.key.entity.value());
        } else if (!omit_function_inventory && function_generation_allowed) {
            // The publisher writes every cached artifact it reports as materialized, including artifacts queried before
            // startup generation; record that fact so later projection refreshes cannot lose file inventory state.
            for (const auto& function : source_functions)
                if (has_cached_function_source_artifact(function))
                    context_.source_state.materialized_function_ids.insert(function.key.entity.value());
        }
        if (!omit_function_inventory && function_generation_allowed && !defer_function_materialization &&
            !manifest_current && context_.source_state.generation_errors.empty()) {
            context_.source_state.generation_pending = false;
            context_.source_state.generation_complete = true;
            context_.source_state.generation_source_version = current_source_version;
            context_.source_state.generation_completed_functions = source_function_count;
            context_.source_state.generation_total_functions = source_function_count;
            for (const auto& function : source_functions)
                context_.source_state.materialized_function_ids.insert(function.key.entity.value());
        }
        const auto finalize_elapsed_us = std::chrono::duration_cast<std::chrono::microseconds>(
                                             std::chrono::steady_clock::now() - finalize_started_at)
                                             .count();
        const auto total_elapsed_us = std::chrono::duration_cast<std::chrono::microseconds>(
                                          std::chrono::steady_clock::now() - source_tree_started_at)
                                          .count();
        const auto output_file_count = static_cast<std::int64_t>(tree.at("files").array().size());
        span.attribute("recode.source.tree.inventory_prepare_elapsed_us", inventory_prepare_elapsed_us);
        span.attribute("recode.source.tree.publish_elapsed_us", publish_elapsed_us);
        span.attribute("recode.source.tree.finalize_elapsed_us", finalize_elapsed_us);
        span.attribute("recode.source.tree.total_elapsed_us", total_elapsed_us);
        span.attribute("recode.source.tree.output_file_count", output_file_count);
        span.result(generation_state);
        // Preserve aggregate phase timings in logs because a source-tree trace can exceed the collector's span budget.
        telemetry::log(
            telemetry::Severity::debug, "source", "Generated source tree request completed",
            std::array{
                telemetry::Field{"recode.source.tree.inventory_prepare_elapsed_us", inventory_prepare_elapsed_us},
                telemetry::Field{"recode.source.tree.publish_elapsed_us", publish_elapsed_us},
                telemetry::Field{"recode.source.tree.finalize_elapsed_us", finalize_elapsed_us},
                telemetry::Field{"recode.source.tree.total_elapsed_us", total_elapsed_us},
                telemetry::Field{"recode.source.tree.function_count", static_cast<std::int64_t>(source_function_count)},
                telemetry::Field{"recode.source.tree.type_count", static_cast<std::int64_t>(types.size())},
                telemetry::Field{"recode.source.tree.type_file_count", static_cast<std::int64_t>(type_files.size())},
                telemetry::Field{"recode.source.tree.output_file_count", output_file_count},
                telemetry::Field{"recode.source.tree.generation_state", generation_state}});
        return tree;
    }

    /// Returns lightweight asynchronous generated-source progress without rendering or scanning the source tree.
    /// @return Current queue state, attempted function count, and bounded per-function failures.
    [[nodiscard]] JsonValue source_tree_status() {
        JsonValue::Array errors;
        for (const auto& error : context_.source_state.generation_errors)
            errors.push_back(object({{"functionId", error.function_id}, {"message", error.message}}));
        const auto state = context_.source_state.generation_worker_running    ? "running"
                           : context_.source_state.generation_pending         ? "queued"
                           : !context_.source_state.generation_errors.empty() ? "partial"
                           : context_.source_state.generation_complete        ? "complete"
                                                                              : "idle";
        return object(
            {{"state", state},
             {"completedFunctions", static_cast<std::int64_t>(context_.source_state.generation_completed_functions)},
             {"totalFunctions", static_cast<std::int64_t>(context_.source_state.generation_total_functions)},
             {"errors", std::move(errors)}});
    }

    /// Observes the durable decompilation lane and finalizes source-tree inventory after its work is published.
    /// @param facade Stable project facade retained for the lifetime of this generation pass.
    /// @param function_count Number of functions whose source files are missing from the initial inventory.
    /// @param generation_epoch Token used to discard late work after a project replacement.
    /// @param parent_context Captured RPC trace context propagated into the background worker.
    void start_function_source_generation(std::shared_ptr<api::ProjectFacade> facade, std::size_t function_count,
                                          std::uint64_t generation_epoch, telemetry::ContextSnapshot parent_context) {
        context_.generation_worker = std::jthread([this, facade = std::move(facade), function_count, generation_epoch,
                                                   parent_context =
                                                       std::move(parent_context)](std::stop_token stop) mutable {
            telemetry::ContextScope context_scope{parent_context};
            telemetry::Span span{"source.functions.queue_observer", telemetry::current_operation_id(),
                                 telemetry::SpanKind::internal, "source", &parent_context};
            std::uint64_t active_task_count{};
            bool backfill_complete{};
            bool observer_failed{};
            while (!stop.stop_requested()) {
                const auto progress = facade->runtime_dependency_backfill_progress();
                const auto counts = facade->runtime_task_counts();
                if (!progress || !counts) {
                    const auto& error = !progress ? progress.error() : counts.error();
                    telemetry::log_diagnostic(telemetry::Severity::warning, "source",
                                              "Unable to observe decompilation queue completion", error);
                    std::scoped_lock lock{context_.state_mutex};
                    if (context_.source_state.generation_epoch != generation_epoch)
                        return;
                    if (context_.source_state.generation_errors.size() < 100U)
                        context_.source_state.generation_errors.push_back(
                            source::SourceTreeGenerationError{"decompilation-queue", error.message});
                    observer_failed = true;
                    break;
                }
                active_task_count = counts->pending + counts->running + counts->retry_wait;
                backfill_complete = progress->has_value() && progress->value().registry_initialized &&
                                    progress->value().enumeration_complete;
                {
                    std::scoped_lock lock{context_.state_mutex};
                    if (context_.source_state.generation_epoch != generation_epoch)
                        return;
                    const auto total = context_.source_state.generation_total_functions;
                    context_.source_state.generation_completed_functions =
                        backfill_complete && active_task_count < total
                            ? total - static_cast<std::size_t>(active_task_count)
                            : 0U;
                }
                // The first empty queue page is not completion evidence: dependency backfill may still be admitting
                // later keyset pages. Wait for its durable cursor and the task lane to agree on a finished pass.
                if (backfill_complete && active_task_count == 0U)
                    break;
                std::this_thread::sleep_for(std::chrono::milliseconds{250});
            }
            if (stop.stop_requested()) {
                std::unique_lock lock{context_.state_mutex};
                context_.source_state.generation_worker_running = false;
                if (context_.source_state.generation_epoch == generation_epoch) {
                    context_.source_state.generation_pending = false;
                    context_.source_state.generation_complete = false;
                }
                return;
            }
            std::size_t failures{};
            {
                std::unique_lock lock{context_.state_mutex};
                if (context_.source_state.generation_epoch != generation_epoch) {
                    context_.source_state.generation_worker_running = false;
                    return;
                }
                context_.source_state.generation_completed_functions =
                    backfill_complete && !observer_failed ? context_.source_state.generation_total_functions
                                                          : context_.source_state.generation_completed_functions;
                context_.source_state.generation_pending = false;
                context_.source_state.generation_complete = false;
                context_.source_state.generation_source_version = source_version();
            }
            bool finalization_failed{};
            try {
                // Keep status as running until the final inventory and manifest are durable. Ordinary concurrent
                // source/tree requests defer publication while the worker owns this finalization pass.
                static_cast<void>(source_tree(true, false, true));
            } catch (const std::exception& error) {
                std::scoped_lock lock{context_.state_mutex};
                context_.source_state.generation_errors.push_back(
                    source::SourceTreeGenerationError{"source-tree-finalize", error.what()});
                finalization_failed = true;
            }
            {
                std::scoped_lock lock{context_.state_mutex};
                if (context_.source_state.generation_epoch != generation_epoch)
                    return;
                context_.source_state.generation_complete = true;
                context_.source_state.generation_worker_running = false;
                failures = context_.source_state.generation_errors.size();
            }
            span.attribute("recode.source.generation.function_count", static_cast<std::int64_t>(function_count));
            span.attribute("recode.source.generation.active_task_count", static_cast<std::int64_t>(active_task_count));
            span.attribute("recode.source.generation.failure_count", static_cast<std::int64_t>(failures));
            const auto outcome = failures == 0U ? "complete" : "partial";
            span.result(outcome);
            if (finalization_failed)
                span.fail("Background source-tree finalization failed");
            telemetry::log(failures == 0U ? telemetry::Severity::info : telemetry::Severity::warning, "source",
                           "Background source-tree observer finished",
                           std::array{telemetry::Field{"recode.source.generation.outcome", outcome},
                                      telemetry::Field{"recode.source.generation.function_count",
                                                       static_cast<std::int64_t>(function_count)},
                                      telemetry::Field{"recode.source.generation.failure_count",
                                                       static_cast<std::int64_t>(failures)}});
        });
    }
    /// Resolves the target pointer width from the Ghidra language/architecture identifier retained by the project.
    /// Unknown architecture spellings stay unknown so the renderer keeps its conservative storage overlay.
    [[nodiscard]] std::uint32_t target_pointer_size() const noexcept {
        const auto& architecture = context_.project_state.descriptor.architecture;
        if (architecture.find("64") != std::string::npos)
            return 8U;
        if (architecture.find("32") != std::string::npos)
            return 4U;
        if (architecture.find("16") != std::string::npos)
            return 2U;
        if (architecture.find("x86") != std::string::npos)
            return 4U;
        return 0U;
    }

    /// Resolves the native wchar_t width from the target compiler family, not the host C++ compiler.
    /// Windows ABIs use a two-byte wchar_t; unknown compiler metadata keeps imported size mismatches conservative.
    [[nodiscard]] std::uint32_t target_wchar_size() const {
        std::string compiler = context_.project_state.descriptor.compiler;
        for (auto& character : compiler)
            if (character >= 'A' && character <= 'Z')
                character = static_cast<char>(character - 'A' + 'a');
        if (compiler.find("windows") != std::string::npos || compiler.find("msvc") != std::string::npos ||
            compiler.find("mingw") != std::string::npos)
            return 2U;
        return 0U;
    }

    /// Builds synchronous type lookups for generated-source rendering from one canonical query view.
    /// @param project_query Optional caller query shared by nested rendering lookups.
    /// @param metadata Optional descriptor snapshot already loaded for one source-generation revision.
    /// @param include_type_files Whether to enumerate generated header bindings for renderers that need them.
    /// @return Rendering callbacks backed by the supplied revision snapshot or a bounded per-render type cache.
    [[nodiscard]] source::GeneratedSourceTextContext
    generated_source_text_context(std::shared_ptr<const core::contracts::IProjectQuery> project_query = {},
                                  std::shared_ptr<const SourceProjectMetadata> metadata = {},
                                  bool include_type_files = true, bool index_type_file_paths = false) const {
        const auto live_query = project_query                   ? std::move(project_query)
                                : context_.project_state.facade ? context_.project_state.facade->query()
                                                                : nullptr;
        const auto query = metadata ? nullptr : (live_query ? live_query->pinned_snapshot() : nullptr);
        auto namespace_query = query;
        if (!namespace_query && live_query) {
            namespace_query = live_query->pinned_snapshot();
            // A caller may already own a revision-pinned query implementation that cannot create a nested pin.
            // Preserve its indexed name lookups for unresolved source spellings instead of silently dropping the
            // generated-header dependency callback.
            if (!namespace_query)
                namespace_query = live_query;
        }
        const auto namespace_index_result = namespace_path_mapping_index(live_query);
        if (!namespace_index_result)
            throw RpcError{-32001, "Unable to load namespace rename mappings: " + namespace_index_result.error().message};
        const auto namespace_index = *namespace_index_result;
        std::shared_ptr<std::unordered_map<std::string, std::optional<core::DataTypeDescriptor>>> type_cache;
        if (!metadata) {
            type_cache = std::make_shared<std::unordered_map<std::string, std::optional<core::DataTypeDescriptor>>>();
            type_cache->reserve(64U);
        }
        const auto find_type = [query, type_cache, metadata](std::string_view id) -> const core::DataTypeDescriptor* {
            if (metadata) {
                const auto found = metadata->type_indices.find(id);
                return found == metadata->type_indices.end() ? nullptr
                                                             : std::addressof(metadata->data_types[found->second]);
            }
            const auto key = std::string{id};
            if (const auto found = type_cache->find(key); found != type_cache->end())
                return found->second ? std::addressof(*found->second) : nullptr;
            auto descriptor = query ? query->data_type(id) : std::optional<core::DataTypeDescriptor>{};
            const auto [inserted, unused] = type_cache->emplace(key, std::move(descriptor));
            static_cast<void>(unused);
            return inserted->second ? std::addressof(*inserted->second) : nullptr;
        };
        const auto render_namespace = [namespace_index](std::string_view name_space) {
            return TypeRendering::source_namespace_name(core::current_namespace_path(*namespace_index, name_space));
        };
        const TypeRendering::SourceTypeNameRenderer render_type_name =
            [metadata](const core::DataTypeDescriptor& type) {
                if (metadata) {
                    const auto found = metadata->host_safe_source_type_names_by_id.find(type.id);
                    if (found != metadata->host_safe_source_type_names_by_id.end())
                        return found->second;
                }
                return TypeRendering::source_name(type);
            };
        auto spelling_cache = std::make_shared<std::map<std::string, std::string, std::less<>>>();
        auto data_type_files = include_type_files ? metadata ? metadata->data_type_files
                                                    : query  ? query->data_type_files()
                                                             : std::vector<core::DataTypeFileBinding>{}
                                                  : std::vector<core::DataTypeFileBinding>{};
        auto type_file_paths_by_id = index_type_file_paths
                                         ? source::GeneratedSourceTextBuilder::index_type_file_paths(data_type_files)
                                         : std::unordered_map<std::string, std::string>{};
        return source::GeneratedSourceTextContext{
            .data_type_files = std::move(data_type_files),
            .target_pointer_size = target_pointer_size(),
            .target_wchar_size = target_wchar_size(),
            .type_file_paths_by_id = std::move(type_file_paths_by_id),
            .namespace_path_mappings = namespace_index,
            .source_namespace_name = render_namespace,
            .source_type_name = render_type_name,
            .find_type = find_type,
            .source_type_spelling =
                [find_type, render_namespace, render_type_name, spelling_cache](std::string_view id) {
                    return TypeRendering::source_spelling(id, find_type, *spelling_cache, render_namespace,
                                                          render_type_name);
                },
            .source_type_declaration =
                [find_type, render_namespace, render_type_name](std::string_view id, std::string declarator) {
                    return TypeRendering::source_declaration(id, std::move(declarator), find_type, render_namespace,
                                                             render_type_name);
                },
            .find_type_file_path = [query, find_type](std::string_view id) -> std::optional<std::string> {
                if (!query)
                    return std::nullopt;
                const auto* type = find_type(id);
                if (type == nullptr || type->file_id.empty())
                    return std::nullopt;
                const auto binding = query->data_type_file(type->file_id);
                if (!binding)
                    throw RpcError{-32001,
                                   "Unable to resolve generated type-header membership: " + binding.error().message};
                if (!binding->has_value())
                    return std::nullopt;
                return binding->value().relative_path;
            },
            .find_type_file_path_by_source_name = [namespace_query](std::string_view spelling)
                -> std::optional<std::string> {
                if (!namespace_query || spelling.empty())
                    return std::nullopt;
                const auto namespace_separator = spelling.rfind("::");
                const auto name_space = namespace_separator == std::string_view::npos
                                            ? std::string_view{}
                                            : spelling.substr(0U, namespace_separator);
                const auto name = namespace_separator == std::string_view::npos
                                      ? spelling
                                      : spelling.substr(namespace_separator + 2U);
                auto descriptor = namespace_query->data_type_by_name(name_space, name);
                if (!descriptor) {
                    if (descriptor.error().code == core::DiagnosticCode::unsupported)
                        return std::nullopt;
                    throw RpcError{-32001,
                                   "Unable to resolve a generated type header by source spelling: " +
                                       descriptor.error().message};
                }
                if (!descriptor->has_value() && name_space.empty()) {
                    descriptor = namespace_query->data_type_by_unqualified_name(name);
                    if (!descriptor) {
                        if (descriptor.error().code == core::DiagnosticCode::unsupported)
                            return std::nullopt;
                        throw RpcError{-32001,
                                       "Unable to resolve a generated type header by unqualified source spelling: " +
                                           descriptor.error().message};
                    }
                }
                if (!descriptor->has_value())
                    return std::nullopt;
                const std::array type_ids{(**descriptor).id};
                const auto memberships = namespace_query->data_type_file_paths_for_types(type_ids);
                if (!memberships) {
                    if (memberships.error().code == core::DiagnosticCode::unsupported)
                        return std::nullopt;
                    throw RpcError{-32001,
                                   "Unable to resolve generated type-header membership for source spelling: " +
                                       memberships.error().message};
                }
                const auto membership = std::ranges::find(*memberships, (**descriptor).id,
                                                          &core::contracts::ProjectModelTypeFilePath::type_id);
                return membership == memberships->end() ? std::nullopt
                                                        : std::optional<std::string>{membership->relative_path};
            },
            .is_string_data_at_address =
                [metadata](std::string_view space, std::uint64_t address) {
                    return metadata &&
                           metadata->string_global_addresses.contains(std::pair{std::string{space}, address});
                }};
    }

    /// Renders all types bound to one readonly header in stable binding order.
    /// @param types Data type descriptors to validate or render.
    /// @param relative_path Project-relative path to use for the generated file.
    [[nodiscard]] std::string generated_type_file(const std::vector<core::DataTypeDescriptor>& types,
                                                  std::string_view relative_path) const {
        return source::GeneratedSourceTextBuilder::render_type_file(types, relative_path,
                                                                    generated_source_text_context());
    }

    /// Loads one selected type-declaration dependency closure through bounded indexed batches.
    /// @param query Pinned project query used to resolve only the supplied type identities.
    /// @param owner_type_ids IDs owned by the selected file; their direct declarations seed further dependencies.
    /// @param pending_type_ids Initial owner IDs or direct dependency IDs to resolve.
    /// @param cache Request-scoped descriptor cache shared by rendering and source-map range construction.
    /// @param span Telemetry span receiving failures from the bounded batch lookups.
    /// @param batch_count Receives the number of batch API calls.
    /// @param requested_count Receives the total number of requested descriptors.
    /// @param result_count Receives the number of found descriptors.
    /// @param fallback_lookup_count Receives compatibility single-lookups for providers without batch support.
    /// @throws RpcError when SQLite or event history cannot resolve a requested batch reliably.
    static void
    prefetch_type_descriptor_closure(const std::shared_ptr<const core::contracts::IProjectQuery>& query,
                                     const std::unordered_set<std::string>& owner_type_ids,
                                     std::vector<std::string> pending_type_ids,
                                     std::unordered_map<std::string, std::optional<core::DataTypeDescriptor>>& cache,
                                     telemetry::Span& span, std::size_t& batch_count, std::size_t& requested_count,
                                     std::size_t& result_count, std::size_t& fallback_lookup_count) {
        if (!query || pending_type_ids.empty())
            return;

        std::unordered_set<std::string> scheduled_type_ids;
        scheduled_type_ids.reserve(pending_type_ids.size() + owner_type_ids.size() + 32U);
        constexpr std::size_t maximum_type_dependency_closure{50'000U};
        for (const auto& type_id : pending_type_ids)
            if (!type_id.empty() && scheduled_type_ids.emplace(type_id).second &&
                scheduled_type_ids.size() > maximum_type_dependency_closure)
                throw RpcError{-32602, "Selected source type dependency closure exceeds the 50,000-type limit."};
        const auto enqueue_type = [&](std::string_view type_id) {
            if (!type_id.empty() && scheduled_type_ids.emplace(type_id).second) {
                if (scheduled_type_ids.size() > maximum_type_dependency_closure)
                    throw RpcError{-32602,
                                   "Selected source type dependency closure exceeds the 50,000-type limit."};
                pending_type_ids.emplace_back(type_id);
            }
        };
        cache.reserve(cache.size() + pending_type_ids.size() + 32U);

        const auto enqueue_declarations = [&](std::string_view type_id, const core::DataTypeDescriptor& descriptor) {
            if (owner_type_ids.contains(std::string{type_id})) {
                if (!descriptor.element_type.empty())
                    enqueue_type(descriptor.element_type);
                for (const auto& field : descriptor.fields)
                    enqueue_type(field.type_id);
                if (descriptor.function_signature) {
                    if (!descriptor.function_signature->return_type.empty())
                        enqueue_type(descriptor.function_signature->return_type);
                    for (const auto& parameter : descriptor.function_signature->parameters)
                        enqueue_type(parameter.type_id);
                }
            } else if (descriptor.kind == core::DataTypeKind::pointer || descriptor.kind == core::DataTypeKind::array ||
                       descriptor.kind == core::DataTypeKind::typedef_type) {
                if (!descriptor.element_type.empty())
                    enqueue_type(descriptor.element_type);
            }
        };

        constexpr std::size_t batch_size{core::contracts::maximum_project_model_type_descriptor_lookup_count};
        while (!pending_type_ids.empty()) {
            std::vector<std::string> batch;
            batch.reserve(batch_size);
            while (!pending_type_ids.empty() && batch.size() < batch_size) {
                auto type_id = std::move(pending_type_ids.back());
                pending_type_ids.pop_back();
                if (const auto cached = cache.find(type_id); cached != cache.end()) {
                    if (cached->second)
                        enqueue_declarations(type_id, *cached->second);
                    continue;
                }
                batch.push_back(std::move(type_id));
            }
            if (batch.empty())
                continue;

            auto selected_types = query->data_types_by_identity_checked(batch);
            std::vector<core::DataTypeDescriptor> descriptors;
            if (!selected_types) {
                if (selected_types.error().code != core::DiagnosticCode::unsupported) {
                    span.fail(selected_types.error(), "batch_type_descriptor_lookup");
                    throw RpcError{-32001, "Unable to read selected type-header descriptors: " +
                                               selected_types.error().message};
                }
                // Preserve older query providers while keeping SQLite on its bounded batch implementation.
                descriptors.reserve(batch.size());
                for (const auto& type_id : batch) {
                    ++fallback_lookup_count;
                    if (auto descriptor = query->data_type(type_id))
                        descriptors.push_back(std::move(*descriptor));
                }
            } else {
                descriptors = std::move(*selected_types);
            }
            ++batch_count;
            requested_count += batch.size();
            result_count += descriptors.size();

            std::unordered_set<std::string> requested_ids(batch.begin(), batch.end());
            std::unordered_map<std::string, core::DataTypeDescriptor> descriptors_by_id;
            descriptors_by_id.reserve(descriptors.size());
            for (auto& descriptor : descriptors)
                if (!requested_ids.contains(descriptor.id) ||
                    !descriptors_by_id.emplace(descriptor.id, std::move(descriptor)).second) {
                    const auto error = core::Error::make(
                        core::DiagnosticCode::event_corrupt,
                        "Batched source-map type lookup returned an unexpected or duplicate identity");
                    span.fail(error, "validate_type_descriptor_batch");
                    throw RpcError{-32001, error.message};
                }

            for (const auto& type_id : batch) {
                const auto selected = descriptors_by_id.find(type_id);
                if (selected == descriptors_by_id.end()) {
                    cache.try_emplace(type_id, std::nullopt);
                    continue;
                }
                const auto [cached, inserted] =
                    cache.try_emplace(type_id, std::optional<core::DataTypeDescriptor>{std::move(selected->second)});
                static_cast<void>(inserted);
                if (cached->second)
                    enqueue_declarations(type_id, *cached->second);
            }
        }
    }

    /// Renders one selected type header using its pinned binding and indexed dependency paths only.
    /// @param types Canonical descriptors already selected for this generated header.
    /// @param relative_path Exact project-relative path whose source map is being built.
    /// @param query Immutable project query pinned by the parent Global Search request.
    /// @param known_binding Optional binding already resolved by the source-map request and borrowed until rendering
    /// ends.
    /// @return Generated header text with the same dependency includes as the canonical renderer.
    /// @throws RpcError when the binding, dependency index, or referenced descriptors cannot be read.
    [[nodiscard]] std::string
    generated_type_file(const std::vector<core::DataTypeDescriptor>& types, std::string_view relative_path,
                        std::shared_ptr<const core::contracts::IProjectQuery> query,
                        const core::DataTypeFileBinding* known_binding = nullptr,
                        std::shared_ptr<const SourceProjectMetadata> metadata = {},
                        std::shared_ptr<std::unordered_map<std::string, std::optional<core::DataTypeDescriptor>>>
                            shared_type_cache = {},
                        const core::GeneratedSourceFile* file_layout = nullptr,
                        core::SourceMaterializedFile* materialized_output = nullptr) const {
        if (!query)
            throw RpcError{-32001, "Global Search type rendering requires its pinned project query."};
        std::optional<core::DataTypeFileBinding> queried_binding;
        if (known_binding == nullptr) {
            auto selected_binding = query->data_type_file_by_path(relative_path);
            if (!selected_binding)
                throw RpcError{-32001, "Unable to resolve the selected generated type file: " +
                                           selected_binding.error().message};
            if (!*selected_binding)
                throw RpcError{-32001, "The selected generated type file is no longer present in the pinned query."};
            queried_binding = std::move(**selected_binding);
            known_binding = std::addressof(*queried_binding);
        } else if (known_binding->relative_path != relative_path) {
            throw RpcError{-32001, "The selected generated type-file binding does not match its source-map path."};
        }

        // A small per-render cache shares selected parent descriptors and each referenced type across dependency
        // discovery and C++ spelling, avoiding both whole-catalog copies and repeated hydration of the same event.
        auto type_cache =
            shared_type_cache
                ? std::move(shared_type_cache)
                : std::make_shared<std::unordered_map<std::string, std::optional<core::DataTypeDescriptor>>>();
        type_cache->reserve(type_cache->size() + types.size() + 32U);
        for (const auto& type : types)
            type_cache->try_emplace(type.id, type);
        const auto find_type = [query, type_cache, metadata](std::string_view id) -> const core::DataTypeDescriptor* {
            const std::string key{id};
            if (const auto found = type_cache->find(key); found != type_cache->end())
                return found->second ? std::addressof(*found->second) : nullptr;
            if (metadata) {
                const auto indexed = metadata->type_indices.find(id);
                if (indexed != metadata->type_indices.end())
                    return std::addressof(metadata->data_types[indexed->second]);
            }
            auto selected = query->data_type(id);
            const auto [inserted, unused] = type_cache->emplace(key, std::move(selected));
            static_cast<void>(unused);
            return inserted->second ? std::addressof(*inserted->second) : nullptr;
        };

        std::vector<std::string> pending_type_ids;
        for (const auto& type : types) {
            if (!type.element_type.empty())
                pending_type_ids.push_back(type.element_type);
            for (const auto& field : type.fields)
                pending_type_ids.push_back(field.type_id);
            if (type.function_signature) {
                if (!type.function_signature->return_type.empty())
                    pending_type_ids.push_back(type.function_signature->return_type);
                for (const auto& parameter : type.function_signature->parameters)
                    pending_type_ids.push_back(parameter.type_id);
            }
        }
        if (!metadata) {
            telemetry::Span dependency_span{"source.type_file.dependency_prefetch", telemetry::current_operation_id(),
                                            telemetry::SpanKind::internal, "source"};
            const std::unordered_set<std::string> owner_type_ids;
            std::size_t batch_count{};
            std::size_t requested_count{};
            std::size_t result_count{};
            std::size_t fallback_lookup_count{};
            prefetch_type_descriptor_closure(query, owner_type_ids, pending_type_ids, *type_cache, dependency_span,
                                             batch_count, requested_count, result_count, fallback_lookup_count);
            dependency_span.attribute("recode.source.type_file.dependency.requested_count",
                                      static_cast<std::int64_t>(requested_count));
            dependency_span.attribute("recode.source.type_file.dependency.result_count",
                                      static_cast<std::int64_t>(result_count));
            dependency_span.attribute("recode.source.type_file.dependency.batch_count",
                                      static_cast<std::int64_t>(batch_count));
            dependency_span.attribute("recode.source.type_file.dependency.fallback_lookup_count",
                                      static_cast<std::int64_t>(fallback_lookup_count));
            dependency_span.result("type_dependencies_loaded");
        }
        std::unordered_set<std::string> visited_type_ids;
        std::vector<std::string> emitted_dependency_ids;
        for (std::size_t next = 0U; next < pending_type_ids.size(); ++next) {
            const auto& type_id = pending_type_ids[next];
            if (type_id.empty() || !visited_type_ids.emplace(type_id).second)
                continue;
            const auto type = find_type(type_id);
            if (!type)
                continue;
            // Pointer and array wrappers emit no declaration in the header, so follow their element chain before
            // asking SQLite which file contributes an include, matching GeneratedSourceTextBuilder's rule.
            if (type->kind == core::DataTypeKind::pointer || type->kind == core::DataTypeKind::array) {
                if (!type->element_type.empty())
                    pending_type_ids.push_back(type->element_type);
            } else {
                emitted_dependency_ids.push_back(type->id);
            }
        }

        auto memberships = query->data_type_file_paths_for_types(emitted_dependency_ids);
        if (!memberships)
            throw RpcError{-32001,
                           "Unable to resolve generated type-header dependencies: " + memberships.error().message};
        std::map<std::string, core::DataTypeFileBinding> bindings_by_path;
        const auto& own_binding = *known_binding;
        bindings_by_path.emplace(own_binding.relative_path, own_binding);
        for (const auto& membership : *memberships) {
            if (membership.relative_path == relative_path)
                continue;
            auto& binding = bindings_by_path[membership.relative_path];
            binding.id = membership.file_id;
            binding.relative_path = membership.relative_path;
            binding.type_ids.push_back(membership.type_id);
        }
        std::vector<core::DataTypeFileBinding> bounded_bindings;
        bounded_bindings.reserve(bindings_by_path.size());
        for (auto& [path, binding] : bindings_by_path) {
            static_cast<void>(path);
            bounded_bindings.push_back(std::move(binding));
        }
        // The runtime owns the indexed reads above, then hands the selected file closure to the materialization
        // service. Keep the RPC path bounded: no project-wide catalog is copied, and write-only publication skips
        // source-map construction while using the same canonical file renderer as navigation requests.
        core::SourceMaterializationInput input;
        input.project_id = context_.project_state.descriptor.id;
        input.project_revision = source_version();
        input.target_pointer_size = target_pointer_size();
        input.target_wchar_size = target_wchar_size();
        input.file_generation = std::max<std::uint64_t>(1U, input.project_revision);
        input.source_identity = file_layout != nullptr
                                    ? core::SourceFileIdentity{core::SourceFileIdentityKind::generated_layout,
                                                               file_layout->id}
                                    : core::SourceFileIdentity{core::SourceFileIdentityKind::data_type_binding,
                                                               known_binding->id};
        std::optional<core::GeneratedSourceFile> legacy_layout;
        if (file_layout != nullptr) {
            input.file = *file_layout;
        } else {
            // A missing generic layout means this imported file still uses its legacy ordered binding. Preserve that
            // order explicitly; the default GeneratedSourceFile mode is automatic and would otherwise sort every
            // declaration by name after any local type mutation.
            legacy_layout = source::GeneratedSourceTextBuilder::manual_layout_from_type_file_binding(*known_binding);
            input.file = *legacy_layout;
        }
        if (input.file.id.empty())
            input.file.id = known_binding->id;
        input.file.relative_path = std::string{relative_path};
        input.file.kind = core::GeneratedSourceFileKind::header;
        std::unordered_set<std::string> selected_type_ids;
        selected_type_ids.reserve(types.size());
        for (const auto& type : types)
            selected_type_ids.emplace(type.id);
        std::erase_if(input.file.members, [&](const auto& member) {
            return member.entity_kind != core::GeneratedSourceEntityKind::data_type ||
                   !selected_type_ids.contains(member.entity_id);
        });
        if (input.file.members.empty() && !legacy_layout)
            for (const auto& type : types)
                input.file.members.push_back(core::GeneratedSourceFileMember{
                    core::GeneratedSourceEntityKind::data_type, type.id, core::GeneratedSourceEntityRole::declaration});
        input.file.revision = known_binding->revision;
        input.type_files = std::move(bounded_bindings);
        input.types.reserve(type_cache->size());
        for (const auto& [type_id, type] : *type_cache) {
            static_cast<void>(type_id);
            if (type)
                input.types.push_back(*type);
        }
        apply_current_namespace_paths(input, query);
        input.include_source_map = false;

        const auto& materializer = *context_.materialization_service;
        const auto output = materializer.materialize(input, {});
        if (!output)
            throw RpcError{-32001, "Unable to materialize the selected type header: " + output.error().message};
        if (output->files.size() != 1U)
            throw RpcError{-32001, "Source materialization did not return exactly one type header."};
        if (materialized_output != nullptr)
            *materialized_output = output->files.front();
        return output->files.front().content;
    }

    /// Assigns unbound globals to append-only 1000-member shards and renders those indexed default files.
    /// Existing explicit members retain their current shard, so discovering a new global never renumbers old ones.
    [[nodiscard]] std::vector<source::SourceTreeGlobalFile>
    prepare_default_global_sources(const std::map<std::string, GeneratedGlobalSymbol>& symbols,
                                   const std::shared_ptr<const core::contracts::IProjectQuery>& pinned_query,
                                   const std::shared_ptr<const SourceProjectMetadata>& metadata,
                                   const std::map<std::string, std::string>& global_aliases = {}) const {
        if (!context_.project_state.facade)
            throw RpcError{-32001, "A project must be open before assigning generated global shards."};
        const auto query = pinned_query ? pinned_query : context_.project_state.facade->query();
        if (!query)
            throw RpcError{-32001, "Unable to query current generated global ownership."};

        std::map<std::size_t, core::GeneratedSourceFile> files_by_shard;
        std::optional<std::string> after_path;
        do {
            const auto page = query->generated_source_file_page({.path_prefix = "globals/default",
                                                                 .after_path = after_path,
                                                                 .limit = 100U,
                                                                 .kind = core::GeneratedSourceFileKind::header});
            if (!page)
                throw RpcError{-32001, "Unable to page generated global shards: " + page.error().message};
            for (const auto& summary : page->files) {
                const auto file = query->generated_source_file(summary.id);
                if (!file)
                    throw RpcError{-32001, "Unable to read generated global shard: " + file.error().message};
                if (!file->has_value())
                    throw RpcError{-32001, "Generated global shard disappeared during source publication."};
                const auto shard = GeneratedSourceRepository::global_shard_index_from_path(
                    file->value().relative_path, context_.project_state.descriptor.rootPath);
                if (shard)
                    files_by_shard.insert_or_assign(*shard, file->value());
            }
            after_path = page->next_after_path;
        } while (after_path.has_value());

        std::set<std::size_t> changed_shards;
        struct ExistingGlobalOwner final {
            std::size_t shard{};
            bool is_canonical{};
        };
        std::map<std::string, ExistingGlobalOwner> existing_global_owners;
        for (const auto& [index, file] : files_by_shard) {
            for (const auto& member : file.members) {
                if (member.entity_kind != core::GeneratedSourceEntityKind::global ||
                    member.role != core::GeneratedSourceEntityRole::declaration)
                    continue;
                const auto alias = global_aliases.find(member.entity_id);
                const auto& canonical_id = alias == global_aliases.end() ? member.entity_id : alias->second;
                const bool is_canonical = member.entity_id == canonical_id;
                auto [owner, inserted] =
                    existing_global_owners.try_emplace(canonical_id, ExistingGlobalOwner{index, is_canonical});
                if (!inserted && ((is_canonical && !owner->second.is_canonical) ||
                                  (is_canonical == owner->second.is_canonical && index < owner->second.shard)))
                    owner->second = ExistingGlobalOwner{index, is_canonical};
            }
        }
        for (auto& [index, file] : files_by_shard) {
            std::vector<core::GeneratedSourceFileMember> normalized_members;
            normalized_members.reserve(file.members.size());
            std::set<core::GeneratedSourceFileMember> seen_members;
            for (auto member : file.members) {
                if (member.entity_kind == core::GeneratedSourceEntityKind::global &&
                    member.role == core::GeneratedSourceEntityRole::declaration) {
                    if (const auto alias = global_aliases.find(member.entity_id); alias != global_aliases.end()) {
                        if (const auto canonical_owner = existing_global_owners.find(alias->second);
                            canonical_owner != existing_global_owners.end() && canonical_owner->second.is_canonical &&
                            canonical_owner->second.shard == index)
                            continue;
                        member.entity_id = alias->second;
                    }
                    if (const auto owner = existing_global_owners.find(member.entity_id);
                        owner != existing_global_owners.end() && owner->second.shard != index)
                        continue;
                }
                if (seen_members.emplace(member).second)
                    normalized_members.push_back(std::move(member));
            }
            if (normalized_members != file.members) {
                file.members = std::move(normalized_members);
                changed_shards.emplace(index);
            }
        }

        // Imported default headers can outlive an artifact-only descriptor after its owner artifact is evicted or
        // refreshed. Rehydrate only the missing members from indexed project symbols/artifacts; prune a membership
        // only when neither durable source can resolve it, so one orphan cannot make every source-tree request fail.
        std::map<std::string, GeneratedGlobalSymbol, std::less<>> recovered_global_symbols;
        for (auto& [index, file] : files_by_shard) {
            std::vector<std::string> missing_member_ids;
            std::unordered_set<std::string> seen_missing_member_ids;
            for (const auto& member : file.members) {
                if (member.entity_kind != core::GeneratedSourceEntityKind::global ||
                    member.role != core::GeneratedSourceEntityRole::declaration || symbols.contains(member.entity_id) ||
                    recovered_global_symbols.contains(member.entity_id))
                    continue;
                if (seen_missing_member_ids.emplace(member.entity_id).second)
                    missing_member_ids.push_back(member.entity_id);
            }
            constexpr auto recovery_batch_size = core::contracts::maximum_project_model_symbol_descriptor_lookup_count;
            for (std::size_t offset{}; offset < missing_member_ids.size(); offset += recovery_batch_size) {
                const auto count = std::min(recovery_batch_size, missing_member_ids.size() - offset);
                const auto recovered = project_global_symbols_by_identity(
                    query, std::span<const std::string>{missing_member_ids}.subspan(offset, count));
                recovered_global_symbols.insert(recovered.begin(), recovered.end());
            }
            std::vector<std::string> artifact_missing_ids;
            artifact_missing_ids.reserve(missing_member_ids.size());
            for (const auto& id : missing_member_ids)
                if (!recovered_global_symbols.contains(id))
                    artifact_missing_ids.push_back(id);
            if (!artifact_missing_ids.empty()) {
                const auto recovered = recover_global_symbols_from_durable_artifacts(query, artifact_missing_ids);
                recovered_global_symbols.insert(recovered.begin(), recovered.end());
            }
            const auto previous_member_count = file.members.size();
            std::erase_if(file.members, [&](const auto& member) {
                return member.entity_kind == core::GeneratedSourceEntityKind::global &&
                       member.role == core::GeneratedSourceEntityRole::declaration &&
                       !symbols.contains(member.entity_id) && !recovered_global_symbols.contains(member.entity_id);
            });
            if (file.members.size() != previous_member_count)
                changed_shards.emplace(index);
        }

        std::vector<core::GeneratedSourceFileMember> global_members;
        global_members.reserve(symbols.size());
        for (const auto& [id, symbol] : symbols) {
            static_cast<void>(symbol);
            if (global_aliases.contains(id))
                continue;
            global_members.push_back(
                {core::GeneratedSourceEntityKind::global, id, core::GeneratedSourceEntityRole::declaration});
        }
        std::map<core::GeneratedSourceFileMember, std::string> current_owners;
        constexpr auto owner_page_size = core::contracts::maximum_generated_source_member_owner_batch_size;
        for (std::size_t offset = 0U; offset < global_members.size(); offset += owner_page_size) {
            const auto count = std::min(owner_page_size, global_members.size() - offset);
            const auto owners = query->generated_source_member_owners(
                std::span<const core::GeneratedSourceFileMember>{global_members}.subspan(offset, count));
            if (!owners)
                throw RpcError{-32001, "Unable to resolve generated global owners: " + owners.error().message};
            for (const auto& owner : *owners)
                current_owners.emplace(owner.member, owner.file_id);
        }
        // Imported generated-file snapshots can predate the reverse member-owner projection. Re-emit only the
        // affected bounded shard so the durable file-membership event repairs that projection before editor RPCs
        // query the selected global by identity.
        for (const auto& [index, file] : files_by_shard)
            if (std::ranges::any_of(file.members, [&](const auto& member) {
                    return member.entity_kind == core::GeneratedSourceEntityKind::global &&
                           member.role == core::GeneratedSourceEntityRole::declaration &&
                           symbols.contains(member.entity_id) && !current_owners.contains(member);
                }))
                changed_shards.emplace(index);

        bool has_default_file{};
        for (const auto& [index, file] : files_by_shard) {
            has_default_file = has_default_file || index == 0U;
            const auto global_count = std::ranges::count_if(file.members, [](const auto& member) {
                return member.entity_kind == core::GeneratedSourceEntityKind::global &&
                       member.role == core::GeneratedSourceEntityRole::declaration;
            });
            if (global_count > GeneratedSourceRepository::default_global_file_member_limit)
                throw RpcError{-32001, "A default global shard already exceeds its 1000-member capacity."};
        }
        if (!has_default_file) {
            core::GeneratedSourceFile file;
            file.id = "global-shard.default";
            file.relative_path = GeneratedSourceRepository::global_header_relative_path().generic_string();
            file.kind = core::GeneratedSourceFileKind::header;
            files_by_shard.emplace(0U, std::move(file));
            changed_shards.emplace(0U);
        }

        std::vector<const GeneratedGlobalSymbol*> unassigned;
        unassigned.reserve(symbols.size());
        for (const auto& [id, symbol] : symbols) {
            if (global_aliases.contains(id))
                continue;
            const core::GeneratedSourceFileMember member{core::GeneratedSourceEntityKind::global, id,
                                                         core::GeneratedSourceEntityRole::declaration};
            // Legacy imported file snapshots can retain their members before the reverse SQLite owner index was
            // introduced. The file-owned layout is still authoritative in that case; do not append the same global
            // again merely because the optional lookup index has no row yet.
            if (!current_owners.contains(member) && !existing_global_owners.contains(id))
                unassigned.push_back(std::addressof(symbol));
        }
        std::ranges::sort(unassigned, [](const auto* left, const auto* right) {
            return std::tie(left->space, left->address, left->name, left->id) <
                   std::tie(right->space, right->address, right->name, right->id);
        });
        std::map<std::size_t, std::size_t> global_counts;
        for (const auto& [index, file] : files_by_shard)
            global_counts.emplace(index,
                                  static_cast<std::size_t>(std::ranges::count_if(file.members, [](const auto& member) {
                                      return member.entity_kind == core::GeneratedSourceEntityKind::global &&
                                             member.role == core::GeneratedSourceEntityRole::declaration;
                                  })));
        const auto append_indices =
            GeneratedSourceRepository::append_default_global_shard_indices(std::move(global_counts), unassigned.size());
        for (std::size_t index{}; index < unassigned.size(); ++index) {
            const auto append_shard = append_indices[index];
            auto file = files_by_shard.find(append_shard);
            if (file == files_by_shard.end()) {
                core::GeneratedSourceFile next;
                next.id = "global-shard." +
                          GeneratedSourceRepository::global_shard_relative_path(append_shard).stem().string();
                next.relative_path =
                    GeneratedSourceRepository::global_shard_relative_path(append_shard).generic_string();
                next.kind = core::GeneratedSourceFileKind::header;
                files_by_shard.insert_or_assign(append_shard, std::move(next));
                changed_shards.emplace(append_shard);
                file = files_by_shard.find(append_shard);
            }
            file->second.members.push_back({core::GeneratedSourceEntityKind::global, unassigned[index]->id,
                                            core::GeneratedSourceEntityRole::declaration});
            changed_shards.emplace(append_shard);
        }

        std::vector<core::GeneratedSourceFile> changed_files;
        changed_files.reserve(changed_shards.size());
        for (const auto index : changed_shards)
            changed_files.push_back(files_by_shard.at(index));
        for (std::size_t offset = 0U; offset < changed_files.size(); offset += 256U) {
            const auto end = std::min(changed_files.size(), offset + 256U);
            std::vector<core::GeneratedSourceFile> batch;
            batch.reserve(end - offset);
            for (auto index = offset; index < end; ++index)
                batch.push_back(changed_files[index]);
            const auto committed =
                context_.project_state.facade->mutate_generated_source_files(std::move(batch), {}, std::nullopt);
            if (!committed)
                throw RpcError{-32001,
                               "Unable to persist append-only global shard assignments: " + committed.error().message};
        }

        std::vector<source::SourceTreeGlobalFile> result;
        result.reserve(files_by_shard.size());
        std::vector<std::string> shard_paths;
        shard_paths.reserve(files_by_shard.size());
        for (const auto& [index, file] : files_by_shard) {
            static_cast<void>(index);
            shard_paths.push_back(file.relative_path);
        }
        for (const auto& [index, file] : files_by_shard) {
            std::map<std::string, GeneratedGlobalSymbol> shard_symbols;
            for (const auto& member : file.members) {
                if (member.entity_kind != core::GeneratedSourceEntityKind::global ||
                    member.role != core::GeneratedSourceEntityRole::declaration)
                    continue;
                const auto symbol = symbols.find(member.entity_id);
                if (symbol != symbols.end())
                    shard_symbols.emplace(symbol->first, symbol->second);
                else if (const auto recovered = recovered_global_symbols.find(member.entity_id);
                         recovered != recovered_global_symbols.end())
                    shard_symbols.emplace(recovered->first, recovered->second);
            }
            std::string text;
            std::optional<core::SourceMaterializedFile> materialized;
            const bool mixed_file = std::ranges::any_of(file.members, [](const auto& member) {
                return member.entity_kind != core::GeneratedSourceEntityKind::global;
            });
            if (mixed_file) {
                core::SourceMaterializedFile output;
                static_cast<void>(publish_mixed_header_file_layout(file, std::nullopt, {}, false,
                                                                  std::addressof(output)));
                text = output.content;
                materialized = std::move(output);
            } else {
                core::SourceMaterializedFile output;
                text = generated_global_file(shard_symbols, pinned_query, metadata, {}, {}, std::addressof(file),
                                             std::addressof(output));
                if (index == 0U && shard_paths.size() > 1U) {
                    std::vector<std::string> later_shards(shard_paths.begin() + 1, shard_paths.end());
                    text += "\n" + source::GeneratedSourceTextBuilder::render_global_index_file(later_shards);
                }
                output.content = text;
                output.content_digest = "sha256:" + core::sha256_digest_hex(output.content);
                materialized = std::move(output);
            }
            result.push_back({file.id, file.relative_path, std::move(text), std::move(materialized)});
        }
        return result;
    }

    /// Renders all discovered globals and imports headers for their effective, possibly overlaid types.
    /// @param symbols Symbols to resolve, index, or include in the result.
    /// @param project_query Optional pinned project query reused by nested type rendering lookups.
    /// @param metadata Optional bounded project metadata snapshot already loaded for this render.
    [[nodiscard]] std::string
    generated_global_file(const std::map<std::string, GeneratedGlobalSymbol>& symbols,
                          std::shared_ptr<const core::contracts::IProjectQuery> project_query = {},
                          std::shared_ptr<const SourceProjectMetadata> metadata = {},
                          std::string_view renamed_symbol_id = {}, std::string_view renamed_symbol_name = {},
                          const core::GeneratedSourceFile* file_layout = nullptr,
                          core::SourceMaterializedFile* materialized_output = nullptr) const {
        if (!context_.project_state.facade)
            throw RpcError{-32001, "A project must be open before materializing a generated global header."};
        const auto selected_query = project_query ? project_query : context_.project_state.facade->query();
        const auto query = selected_query ? selected_query->pinned_snapshot() : nullptr;
        if (!query)
            throw RpcError{-32001, "Unable to pin the generated global header's project query."};
        if (!metadata)
            metadata = cached_source_project_metadata(query);
        const auto global_source_text_context = generated_source_text_context(query, metadata, false);

        std::map<std::string, GeneratedGlobalSymbol> effective_symbols = symbols;
        if (file_layout != nullptr) {
            std::vector<std::string> member_ids;
            member_ids.reserve(file_layout->members.size());
            for (const auto& member : file_layout->members)
                if (member.entity_kind == core::GeneratedSourceEntityKind::global &&
                    member.role == core::GeneratedSourceEntityRole::declaration &&
                    effective_symbols.contains(member.entity_id))
                    member_ids.push_back(member.entity_id);
            // Cached artifact metadata can lag behind namespace moves. Refresh the durable snapshots for only this
            // file's members in one bounded set query before rendering their current names and namespace paths.
            constexpr auto symbol_batch_size = core::contracts::maximum_project_model_symbol_descriptor_lookup_count;
            for (std::size_t offset{}; offset < member_ids.size(); offset += symbol_batch_size) {
                const auto count = std::min(symbol_batch_size, member_ids.size() - offset);
                const auto current_symbols = query->symbols_by_identity_checked(
                    std::span<const std::string>{member_ids}.subspan(offset, count));
                if (!current_symbols)
                    throw RpcError{-32001, "Unable to resolve current generated global symbols: " +
                                               current_symbols.error().message};
                for (const auto& current : *current_symbols) {
                    if (auto symbol = effective_symbols.find(current.id.value()); symbol != effective_symbols.end()) {
                        symbol->second.name = current.name;
                        symbol->second.namespace_name = current.namespace_name;
                        symbol->second.namespace_id = current.namespace_id;
                    }
                }
            }
        }
        apply_global_symbol_overlays(effective_symbols);
        if (!renamed_symbol_id.empty() && !renamed_symbol_name.empty())
            if (const auto symbol = effective_symbols.find(std::string{renamed_symbol_id});
                symbol != effective_symbols.end())
                symbol->second.name = std::string{renamed_symbol_name};

        core::GeneratedSourceFile effective_file;
        if (file_layout != nullptr) {
            effective_file = *file_layout;
        } else {
            effective_file.id = "generated-source:globals/default.h";
            effective_file.relative_path = "globals/default.h";
            effective_file.kind = core::GeneratedSourceFileKind::header;
            effective_file.order_mode = core::GeneratedSourceOrderMode::manual;
            std::vector<const GeneratedGlobalSymbol*> ordered_symbols;
            ordered_symbols.reserve(effective_symbols.size());
            for (const auto& [id, symbol] : effective_symbols) {
                static_cast<void>(id);
                ordered_symbols.push_back(std::addressof(symbol));
            }
            std::ranges::sort(ordered_symbols, [](const auto* left, const auto* right) {
                return std::tie(left->space, left->address, left->name, left->id) <
                       std::tie(right->space, right->address, right->name, right->id);
            });
            for (const auto* symbol : ordered_symbols)
                effective_file.members.push_back({core::GeneratedSourceEntityKind::global, symbol->id,
                                                  core::GeneratedSourceEntityRole::declaration});
        }
        if (effective_file.kind != core::GeneratedSourceFileKind::header)
            throw RpcError{-32602, "Generated global declarations require a header file."};

        // File membership is durable, while artifact-only global descriptors are kept in a bounded runtime cache.
        // Recover only members missing from that cache, by stable symbol identity first and by their synthetic
        // address identity second. The indexed batch keeps a cache miss proportional to this file, not the project.
        std::vector<std::string> missing_symbol_ids;
        std::unordered_set<std::string> seen_missing_symbol_ids;
        for (const auto& member : effective_file.members) {
            if (member.entity_kind != core::GeneratedSourceEntityKind::global ||
                member.role != core::GeneratedSourceEntityRole::declaration ||
                effective_symbols.contains(member.entity_id))
                continue;
            if (seen_missing_symbol_ids.emplace(member.entity_id).second)
                missing_symbol_ids.push_back(member.entity_id);
        }
        constexpr auto symbol_lookup_batch_size = core::contracts::maximum_project_model_symbol_descriptor_lookup_count;
        for (std::size_t offset{}; offset < missing_symbol_ids.size(); offset += symbol_lookup_batch_size) {
            const auto count = std::min(symbol_lookup_batch_size, missing_symbol_ids.size() - offset);
            const auto recovered = project_global_symbols_by_identity(
                query, std::span<const std::string>{missing_symbol_ids}.subspan(offset, count));
            for (const auto& [id, symbol] : recovered)
                effective_symbols.try_emplace(id, symbol);
        }
        std::vector<std::string> artifact_missing_ids;
        artifact_missing_ids.reserve(missing_symbol_ids.size());
        for (const auto& id : missing_symbol_ids)
            if (!effective_symbols.contains(id))
                artifact_missing_ids.push_back(id);
        if (!artifact_missing_ids.empty()) {
            // Imported headers can retain address-backed members whose descriptor exists only in durable
            // decompilation artifacts. Resolve those exact IDs through the bounded reverse dependency index rather
            // than making an empty global map look like a project-wide source-tree failure.
            const auto recovered = recover_global_symbols_from_durable_artifacts(query, artifact_missing_ids);
            for (const auto& [id, symbol] : recovered)
                effective_symbols.try_emplace(id, symbol);
        }
        apply_global_symbol_overlays(effective_symbols);

        core::SourceMaterializationInput input;
        input.project_id = context_.project_state.descriptor.id;
        input.project_revision = source_version();
        input.target_pointer_size = target_pointer_size();
        input.target_wchar_size = target_wchar_size();
        input.file_generation = std::max<std::uint64_t>(1U, input.project_revision);
        input.source_identity = {core::SourceFileIdentityKind::generated_layout, effective_file.id};
        input.overlay_revision = input.project_revision;
        input.file = effective_file;
        input.include_source_map = false;
        std::unordered_set<std::string> owner_type_ids;
        std::vector<std::string> pending_type_ids;
        std::unordered_set<std::string> rendered_global_ids;
        std::vector<core::GeneratedSourceFileMember> rendered_global_members;
        rendered_global_members.reserve(input.file.members.size());
        owner_type_ids.reserve(effective_symbols.size());
        pending_type_ids.reserve(effective_symbols.size());
        // A recovered data symbol whose address is also an exact code entry is an overlapping data/code
        // interpretation, not storage that can be declared alongside the function. Resolve the bounded file's
        // distinct addresses through the function-entry index before rendering declarations.
        std::map<std::string, std::map<std::uint64_t, core::Address>, std::less<>> global_addresses_by_space;
        for (const auto& member : input.file.members) {
            if (member.entity_kind != core::GeneratedSourceEntityKind::global ||
                member.role != core::GeneratedSourceEntityRole::declaration)
                continue;
            const auto symbol = effective_symbols.find(member.entity_id);
            if (symbol == effective_symbols.end())
                continue;
            const auto& global = symbol->second;
            global_addresses_by_space[global.space].try_emplace(
                global.address, core::Address{core::AddressSpaceId{global.space}, global.address});
        }
        std::set<std::pair<std::string, std::uint64_t>> function_entry_addresses;
        constexpr auto function_entry_lookup_batch_size =
            core::contracts::maximum_function_prototype_lookup_batch_size;
        for (const auto& [space, address_index] : global_addresses_by_space) {
            std::vector<core::Address> addresses;
            addresses.reserve(address_index.size());
            for (const auto& [offset, address] : address_index) {
                static_cast<void>(offset);
                addresses.push_back(address);
            }
            for (std::size_t offset{}; offset < addresses.size(); offset += function_entry_lookup_batch_size) {
                const auto count = std::min(function_entry_lookup_batch_size, addresses.size() - offset);
                const auto prototypes = query->function_prototypes_at(
                    std::span<const core::Address>{addresses}.subspan(offset, count));
                if (!prototypes)
                    throw RpcError{-32001, "Unable to resolve global/function address overlaps: " +
                                               prototypes.error().message};
                for (const auto& prototype : *prototypes)
                    function_entry_addresses.emplace(prototype.entry.space.name(), prototype.entry.offset);
            }
            static_cast<void>(space);
        }
        const auto enqueue_global_type = [&](std::string_view type_id) {
            if (!type_id.empty() && owner_type_ids.emplace(type_id).second)
                pending_type_ids.emplace_back(type_id);
        };
        for (auto& member : input.file.members) {
            if (member.entity_kind != core::GeneratedSourceEntityKind::global ||
                member.role != core::GeneratedSourceEntityRole::declaration)
                throw RpcError{-32602, "Generated global headers accept global declarations only."};
            const auto symbol = effective_symbols.find(member.entity_id);
            if (symbol == effective_symbols.end())
                throw RpcError{-32001,
                               "A global assigned to the generated header is missing from its bounded inventory: " +
                                   member.entity_id};
            if (function_entry_addresses.contains({symbol->second.space, symbol->second.address}))
                continue;
            auto rendered_symbol = symbol->second;
            rendered_symbol.id = member.entity_id;
            rendered_symbol.namespace_name =
                global_source_text_context.source_namespace_name(rendered_symbol.namespace_name);
            member.entity_id = rendered_symbol.id;
            if (!rendered_global_ids.emplace(member.entity_id).second)
                continue;
            rendered_global_members.push_back(member);
            input.globals.push_back(std::move(rendered_symbol));
            enqueue_global_type(symbol->second.type_id);
        }
        input.file.members = std::move(rendered_global_members);

        std::unordered_map<std::string, std::optional<core::DataTypeDescriptor>> type_cache;
        telemetry::Span dependency_span{"source.global_header.type_dependency_prefetch",
                                        telemetry::current_operation_id(), telemetry::SpanKind::internal, "source"};
        std::size_t batch_count{};
        std::size_t requested_count{};
        std::size_t result_count{};
        std::size_t fallback_lookup_count{};
        prefetch_type_descriptor_closure(query, owner_type_ids, pending_type_ids, type_cache, dependency_span,
                                         batch_count, requested_count, result_count, fallback_lookup_count);
        dependency_span.attribute("recode.source.type_dependency.requested_count",
                                  static_cast<std::int64_t>(requested_count));
        dependency_span.attribute("recode.source.type_dependency.result_count",
                                  static_cast<std::int64_t>(result_count));
        dependency_span.attribute("recode.source.type_dependency.batch_count", static_cast<std::int64_t>(batch_count));
        dependency_span.attribute("recode.source.type_dependency.fallback_lookup_count",
                                  static_cast<std::int64_t>(fallback_lookup_count));
        dependency_span.result("bounded_type_closure_loaded");
        std::vector<std::string> emitted_type_ids;
        input.types.reserve(type_cache.size());
        emitted_type_ids.reserve(type_cache.size());
        for (const auto& [id, descriptor] : type_cache) {
            static_cast<void>(id);
            if (!descriptor)
                continue;
            input.types.push_back(*descriptor);
            if (descriptor->kind != core::DataTypeKind::pointer && descriptor->kind != core::DataTypeKind::array)
                emitted_type_ids.push_back(descriptor->id);
        }
        std::ranges::sort(input.types, {}, &core::DataTypeDescriptor::id);
        std::ranges::sort(emitted_type_ids);
        emitted_type_ids.erase(std::unique(emitted_type_ids.begin(), emitted_type_ids.end()), emitted_type_ids.end());

        constexpr auto membership_batch_size = core::contracts::maximum_project_model_type_descriptor_lookup_count;
        std::map<std::string, core::DataTypeFileBinding, std::less<>> bindings_by_path;
        for (std::size_t offset{}; offset < emitted_type_ids.size(); offset += membership_batch_size) {
            const auto count = std::min(membership_batch_size, emitted_type_ids.size() - offset);
            const auto memberships = query->data_type_file_paths_for_types(
                std::span<const std::string>{emitted_type_ids}.subspan(offset, count));
            if (!memberships)
                throw RpcError{-32001, "Unable to resolve generated type dependencies for the global header: " +
                                           memberships.error().message};
            for (const auto& membership : *memberships) {
                auto& binding = bindings_by_path[membership.relative_path];
                binding.id = membership.file_id;
                binding.relative_path = membership.relative_path;
                binding.type_ids.push_back(membership.type_id);
            }
        }
        const auto primitive = query->data_type_file("type-file.primitives");
        if (!primitive)
            throw RpcError{-32001, "Unable to resolve the primitive type header: " + primitive.error().message};
        if (primitive->has_value()) {
            const auto& selected = **primitive;
            auto& binding = bindings_by_path[selected.relative_path];
            if (binding.id.empty()) {
                binding.id = selected.id;
                binding.relative_path = selected.relative_path;
                binding.revision = selected.revision;
            }
            binding.type_ids.insert(binding.type_ids.end(), selected.type_ids.begin(), selected.type_ids.end());
            std::ranges::sort(binding.type_ids);
            binding.type_ids.erase(std::unique(binding.type_ids.begin(), binding.type_ids.end()),
                                   binding.type_ids.end());
        }
        input.type_files.reserve(bindings_by_path.size());
        for (auto& [path, binding] : bindings_by_path) {
            static_cast<void>(path);
            input.type_files.push_back(std::move(binding));
        }
        if (metadata)
            for (const auto& global : input.globals)
                if (metadata->string_global_addresses.contains(std::pair{global.space, global.address}))
                    input.string_data_addresses.push_back({global.space, global.address});

        apply_current_namespace_paths(input, query);
        const auto& materializer = *context_.materialization_service;
        const auto output = materializer.materialize(input, {});
        if (!output)
            throw RpcError{-32001, "Unable to materialize the generated global header: " + output.error().message};
        if (output->files.size() != 1U)
            throw RpcError{-32001, "Source materialization did not return exactly one global header."};
        if (materialized_output != nullptr)
            *materialized_output = output->files.front();
        return output->files.front().content;
    }

    /// Renders one mixed generated header from the file's indexed members and file-owned ordering settings.
    /// Types, globals, and function declarations share one namespace-aware member stream. Descriptor and function
    /// reads are limited to the members and dependency closures of this file.
    /// Captures bounded inputs, delegates mixed-header composition, then publishes the returned bytes.
    /// Database access and filesystem effects stay here; source spelling, grouping, and source-map rules live in the
    /// service.
    [[nodiscard]] ArtifactChangeSet
    publish_mixed_header_file_layout(const core::GeneratedSourceFile& file,
                                     std::optional<core::GeneratedSourceFileMember> replacement_member = std::nullopt,
                                     std::string_view replacement_text = {}, bool write_file = true,
                                     core::SourceMaterializedFile* materialized_output = nullptr,
                                     bool queue_missing_function_artifacts = true) const {
        telemetry::Span prepare_span{"source.mixed_header.prepare", telemetry::current_operation_id(),
                                     telemetry::SpanKind::internal, "source"};
        prepare_span.attribute("recode.source.file.member_count", static_cast<std::int64_t>(file.members.size()));
        if (file.kind != core::GeneratedSourceFileKind::header)
            throw RpcError{-32602, "Mixed generated entity layouts are supported only in headers."};
        if (!context_.project_state.facade)
            throw RpcError{-32001, "A project must be open before publishing a generated header."};
        const auto live_query = context_.project_state.facade->query();
        const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
        if (!query)
            throw RpcError{-32001, "Unable to pin the generated header's project query."};

        std::vector<std::string> type_ids;
        std::vector<std::string> function_ids;
        for (const auto& member : file.members) {
            if (member.role != core::GeneratedSourceEntityRole::declaration)
                throw RpcError{-32602, "Generated headers may contain declarations only."};
            if (member.entity_kind == core::GeneratedSourceEntityKind::data_type)
                type_ids.push_back(member.entity_id);
            else if (member.entity_kind == core::GeneratedSourceEntityKind::function)
                function_ids.push_back(member.entity_id);
            else if (member.entity_kind != core::GeneratedSourceEntityKind::global)
                throw RpcError{-32602, "The generated header contains an unsupported entity kind."};
        }
        prepare_span.attribute("recode.source.file.function_count", static_cast<std::int64_t>(function_ids.size()));
        prepare_span.attribute("recode.source.file.type_count", static_cast<std::int64_t>(type_ids.size()));

        core::SourceMaterializationInput input;
        input.project_id = context_.project_state.descriptor.id;
        input.project_revision = source_version();
        input.target_pointer_size = target_pointer_size();
        input.target_wchar_size = target_wchar_size();
        input.file_generation = std::max<std::uint64_t>(1U, input.project_revision);
        input.file = file;
        input.source_identity = {core::SourceFileIdentityKind::generated_layout, file.id};
        input.overlay_revision = input.project_revision;
        input.include_source_map =
            false; // Publication is write-only; navigation builds a generation-pinned map on demand.
        input.replacement_member = replacement_member;
        input.replacement_source = std::string{replacement_text};

        constexpr auto descriptor_batch_size = core::contracts::maximum_project_model_type_descriptor_lookup_count;
        std::unordered_map<std::string, std::optional<core::DataTypeDescriptor>> type_cache;
        type_cache.reserve(type_ids.size() + function_ids.size() * 3U + 32U);
        for (std::size_t offset{}; offset < type_ids.size(); offset += descriptor_batch_size) {
            const auto count = std::min(descriptor_batch_size, type_ids.size() - offset);
            const auto descriptors =
                query->data_types_by_identity_checked(std::span<const std::string>{type_ids}.subspan(offset, count));
            if (!descriptors)
                throw RpcError{-32001,
                               "Unable to read types owned by the generated header: " + descriptors.error().message};
            for (const auto& descriptor : *descriptors)
                type_cache.insert_or_assign(descriptor.id, descriptor);
        }
        if (type_cache.size() < type_ids.size())
            throw RpcError{-32001, "A type assigned to the generated header no longer exists."};

        std::map<std::string, GeneratedGlobalSymbol> globals;
        const auto retained_globals = context_.source_state.repository.generated_global_symbols();
        for (const auto& member : file.members) {
            if (member.entity_kind != core::GeneratedSourceEntityKind::global)
                continue;
            std::optional<GeneratedGlobalSymbol> symbol;
            if (retained_globals) {
                if (const auto found = retained_globals->symbols.find(member.entity_id);
                    found != retained_globals->symbols.end())
                    symbol = found->second;
            }
            if (!symbol)
                symbol = project_global_symbol(query, member.entity_id);
            if (!symbol)
                throw RpcError{-32001,
                               "Unable to read global member " + member.entity_id + " for the generated header."};
            globals.emplace(member.entity_id, std::move(*symbol));
        }
        apply_global_symbol_overlays(globals);
        input.globals.reserve(globals.size());
        std::unordered_set<std::string> owner_type_ids;
        std::unordered_set<std::string> scheduled_type_ids;
        std::vector<std::string> pending_type_ids;
        owner_type_ids.reserve(type_ids.size());
        scheduled_type_ids.reserve(type_ids.size() + globals.size() + function_ids.size() * 4U);
        pending_type_ids.reserve(type_ids.size() + globals.size() + function_ids.size() * 4U);
        const auto enqueue_type = [&](std::string_view id) {
            if (!id.empty() && scheduled_type_ids.emplace(id).second)
                pending_type_ids.emplace_back(id);
        };
        for (const auto& id : type_ids) {
            owner_type_ids.emplace(id);
            enqueue_type(id);
        }
        for (const auto& [id, symbol] : globals) {
            static_cast<void>(id);
            input.globals.push_back(symbol);
            enqueue_type(symbol.type_id);
        }

        std::vector<core::FunctionSnapshot> functions;
        std::vector<core::SourceMaterializationFunctionArtifact> function_artifacts;
        constexpr auto function_batch_size = core::contracts::maximum_function_snapshot_identity_batch_size;
        telemetry::Span function_snapshot_span{"source.mixed_header.function_snapshot_read",
                                               telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                               "source"};
        for (std::size_t offset{}; offset < function_ids.size(); offset += function_batch_size) {
            const auto count = std::min(function_batch_size, function_ids.size() - offset);
            const auto selected = query->function_snapshots_by_identity(
                std::span<const std::string>{function_ids}.subspan(offset, count));
            if (!selected)
                throw RpcError{-32001,
                               "Unable to read function members of the generated header: " + selected.error().message};
            functions.insert(functions.end(), selected->begin(), selected->end());
        }
        function_snapshot_span.attribute("recode.source.file.function_count",
                                         static_cast<std::int64_t>(functions.size()));
        function_snapshot_span.result("function_snapshots_loaded");
        function_snapshot_span.end();
        if (functions.size() != function_ids.size())
            throw RpcError{-32001, "A function assigned to the generated header no longer exists."};
        std::ranges::sort(functions, {}, [](const auto& function) { return function.key.entity.value(); });
        function_artifacts.reserve(functions.size());
        telemetry::Span function_artifact_span{"source.mixed_header.function_artifacts",
                                               telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                               "source"};
        function_artifact_span.attribute("recode.source.function.artifact_build_mode", "source_text");
        std::size_t function_artifact_source_bytes{};
        for (const auto& function : functions) {
            if (function.signature) {
                enqueue_type(function.signature->return_type.value());
                for (const auto& parameter : function.signature->parameters)
                    enqueue_type(parameter.type.value());
            }
            const auto artifact = generated_function_artifact(function, nullptr, nullptr, query, nullptr,
                                                              queue_missing_function_artifacts, false,
                                                              source::GeneratedFunctionArtifactBuildMode::source_text);
            if (!artifact)
                throw MissingGeneratedFunctionArtifact{function.key.entity.value(), "header"};
            if (artifact->signature) {
                enqueue_type(artifact->signature->return_type.value());
                for (const auto& parameter : artifact->signature->parameters)
                    enqueue_type(parameter.type.value());
            }
            function_artifact_source_bytes += artifact->source.size();
            input.function_artifacts.push_back({function.key.entity.value(), artifact->source, artifact->signature});
        }
        function_artifact_span.attribute("recode.source.file.artifact_count",
                                         static_cast<std::int64_t>(input.function_artifacts.size()));
        function_artifact_span.attribute("recode.source.file.artifact_source_bytes",
                                         static_cast<std::int64_t>(function_artifact_source_bytes));
        function_artifact_span.result("source_text_artifacts_loaded");
        function_artifact_span.end();
        input.functions = std::move(functions);
        telemetry::Span function_dependency_span{"source.mixed_header.function_dependencies",
                                                 telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                                 "source"};
        populate_function_dependency_snapshots(input, query);
        function_dependency_span.attribute("recode.source.file.function_count",
                                           static_cast<std::int64_t>(input.function_dependencies.size()));
        function_dependency_span.result("skipped_declaration_file");
        function_dependency_span.end();

        telemetry::Span dependency_span{"source.mixed_header.type_dependency_prefetch",
                                        telemetry::current_operation_id(), telemetry::SpanKind::internal, "source"};
        std::size_t batch_count{};
        std::size_t requested_count{};
        std::size_t result_count{};
        std::size_t fallback_lookup_count{};
        prefetch_type_descriptor_closure(query, owner_type_ids, pending_type_ids, type_cache, dependency_span,
                                         batch_count, requested_count, result_count, fallback_lookup_count);
        dependency_span.attribute("recode.source.type_dependency.requested_count",
                                  static_cast<std::int64_t>(requested_count));
        dependency_span.attribute("recode.source.type_dependency.result_count",
                                  static_cast<std::int64_t>(result_count));
        dependency_span.attribute("recode.source.type_dependency.batch_count", static_cast<std::int64_t>(batch_count));
        dependency_span.attribute("recode.source.type_dependency.fallback_lookup_count",
                                  static_cast<std::int64_t>(fallback_lookup_count));
        dependency_span.result("bounded_type_closure_loaded");
        dependency_span.end();
        input.types.reserve(type_cache.size());
        std::vector<std::string> emitted_type_ids;
        emitted_type_ids.reserve(type_cache.size());
        for (const auto& [type_id, descriptor] : type_cache) {
            static_cast<void>(type_id);
            if (!descriptor)
                continue;
            input.types.push_back(*descriptor);
            if (descriptor->kind != core::DataTypeKind::pointer && descriptor->kind != core::DataTypeKind::array)
                emitted_type_ids.push_back(descriptor->id);
        }
        std::ranges::sort(input.types, {}, &core::DataTypeDescriptor::id);
        std::ranges::sort(emitted_type_ids);
        emitted_type_ids.erase(std::unique(emitted_type_ids.begin(), emitted_type_ids.end()), emitted_type_ids.end());

        std::map<std::string, core::DataTypeFileBinding, std::less<>> bindings_by_path;
        if (!type_ids.empty()) {
            core::DataTypeFileBinding selected_binding;
            selected_binding.id = file.id;
            selected_binding.relative_path = file.relative_path;
            selected_binding.revision = file.revision;
            selected_binding.type_ids = type_ids;
            bindings_by_path.emplace(selected_binding.relative_path, std::move(selected_binding));
        }
        for (std::size_t offset{}; offset < emitted_type_ids.size(); offset += descriptor_batch_size) {
            const auto count = std::min(descriptor_batch_size, emitted_type_ids.size() - offset);
            const auto memberships = query->data_type_file_paths_for_types(
                std::span<const std::string>{emitted_type_ids}.subspan(offset, count));
            if (!memberships)
                throw RpcError{-32001, "Unable to resolve generated type dependencies for the mixed header: " +
                                           memberships.error().message};
            for (const auto& membership : *memberships) {
                if (membership.relative_path == file.relative_path)
                    continue;
                auto& binding = bindings_by_path[membership.relative_path];
                binding.id = membership.file_id;
                binding.relative_path = membership.relative_path;
                binding.type_ids.push_back(membership.type_id);
            }
        }
        const auto primitive = query->data_type_file("type-file.primitives");
        if (!primitive)
            throw RpcError{-32001, "Unable to resolve the primitive type header: " + primitive.error().message};
        if (primitive->has_value()) {
            const auto& binding = **primitive;
            auto& selected = bindings_by_path[binding.relative_path];
            if (selected.id.empty()) {
                selected.id = binding.id;
                selected.relative_path = binding.relative_path;
                selected.revision = binding.revision;
                selected.type_ids = binding.type_ids;
            }
        }
        input.type_files.reserve(bindings_by_path.size());
        for (auto& [path, binding] : bindings_by_path) {
            static_cast<void>(path);
            input.type_files.push_back(std::move(binding));
        }

        const auto metadata = cached_source_project_metadata(query);
        if (metadata) {
            for (const auto& [id, symbol] : globals) {
                static_cast<void>(id);
                if (metadata->string_global_addresses.contains(std::pair{symbol.space, symbol.address}))
                    input.string_data_addresses.push_back({symbol.space, symbol.address});
            }
        } else {
            // A one-file rewrite must test only its bounded global shard for string roots. Building the full source
            // metadata snapshot here walks every type and address-backed global after each rename.
            constexpr auto string_address_batch_size = core::contracts::maximum_listing_query_page_size;
            for (std::size_t offset{}; offset < input.globals.size(); offset += string_address_batch_size) {
                const auto count = std::min(string_address_batch_size, input.globals.size() - offset);
                std::vector<core::Address> addresses;
                addresses.reserve(count);
                for (std::size_t index{}; index < count; ++index) {
                    const auto& global = input.globals[offset + index];
                    addresses.emplace_back(core::AddressSpaceId{global.space}, global.address);
                }
                const auto roots = query->data_objects_starting_at(addresses, true);
                if (!roots) {
                    if (roots.error().code == core::DiagnosticCode::unsupported)
                        break;
                    throw RpcError{-32001, "Unable to resolve string roots for the selected global header: " +
                                               roots.error().message};
                }
                for (const auto& data_object : *roots)
                    if (data_object.string_value)
                        input.string_data_addresses.push_back({data_object.range.start.space.name(),
                                                               data_object.range.start.offset});
            }
        }

        if (file.relative_path == GeneratedSourceRepository::global_header_relative_path().generic_string()) {
            std::optional<std::string> after_path;
            do {
                const auto page = query->generated_source_file_page({.path_prefix = "globals/default_",
                                                                     .after_path = after_path,
                                                                     .limit = 100U,
                                                                     .kind = core::GeneratedSourceFileKind::header});
                if (!page)
                    throw RpcError{-32001, "Unable to resolve later global shards: " + page.error().message};
                for (const auto& summary : page->files) {
                    if (!GeneratedSourceRepository::global_shard_index_from_path(
                            summary.relative_path, context_.project_state.descriptor.rootPath))
                        continue;
                    if (summary.relative_path == file.relative_path)
                        continue;
                    core::GeneratedSourceFile dependency;
                    dependency.id = summary.id;
                    dependency.relative_path = summary.relative_path;
                    dependency.kind = core::GeneratedSourceFileKind::header;
                    input.additional_include_file_ids.push_back(dependency.id);
                    input.dependency_files.push_back(std::move(dependency));
                }
                after_path = page->next_after_path;
            } while (after_path.has_value());
        }

        apply_current_namespace_paths(input, query);
        prepare_span.attribute("recode.source.file.dependency_file_count",
                               static_cast<std::int64_t>(input.dependency_files.size()));
        prepare_span.attribute("recode.source.file.type_descriptor_count",
                               static_cast<std::int64_t>(input.types.size()));
        prepare_span.result("inputs_ready");
        prepare_span.end();
        const auto& materializer = *context_.materialization_service;
        telemetry::Span materialize_span{"source.mixed_header.materialize", telemetry::current_operation_id(),
                                         telemetry::SpanKind::internal, "source"};
        const auto output = materializer.materialize(input, {});
        materialize_span.attribute("recode.source.file.member_count", static_cast<std::int64_t>(file.members.size()));
        materialize_span.attribute("recode.source.file.type_descriptor_count",
                                   static_cast<std::int64_t>(input.types.size()));
        materialize_span.result(output ? "materialized" : "failed");
        materialize_span.end();
        if (!output)
            throw RpcError{-32001, "Unable to materialize the mixed generated header: " + output.error().message};
        if (output->readiness == core::SourceMaterializationReadiness::native_refresh_required) {
            std::string message{"A function assigned to the generated header needs a current native source artifact."};
            if (!output->native_refresh_entities.empty()) {
                message += " Missing: ";
                constexpr std::size_t maximum_reported_entities{3U};
                const auto count = std::min(output->native_refresh_entities.size(), maximum_reported_entities);
                for (std::size_t index{}; index < count; ++index) {
                    if (index != 0U)
                        message += ", ";
                    message += output->native_refresh_entities[index];
                }
                if (output->native_refresh_entities.size() > count)
                    message += ", ...";
            }
            throw RpcError{-32001, std::move(message)};
        }
        if (output->files.size() != 1U)
            throw RpcError{-32001, "Source materialization did not return exactly one mixed header."};
        const auto& materialized = output->files.front();
        if (materialized_output != nullptr)
            *materialized_output = materialized;
        if (!write_file)
            return {};
        publish_materialized_source_file(materialized);
        ArtifactChangeSet changes;
        changes.changed_files.push_back(materialized.relative_path);
        changes.invalidated_files.push_back(materialized.relative_path);
        changes.source_version = source_version();
        changes.revision = changes.source_version;
        return changes;
    }

    /// Re-renders one generic global-header layout from its indexed members and bounded type dependencies.
    [[nodiscard]] ArtifactChangeSet publish_global_file_layout(const core::GeneratedSourceFile& file) const {
        if (std::ranges::any_of(file.members, [](const auto& member) {
                return member.entity_kind != core::GeneratedSourceEntityKind::global;
            }))
            return publish_mixed_header_file_layout(file);
        if (!context_.project_state.facade)
            throw RpcError{-32001, "A project must be open before publishing a generated global header."};
        const auto live_query = context_.project_state.facade->query();
        const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
        if (!query)
            throw RpcError{-32001, "Unable to pin the generated global header's project query."};
        const auto cached_symbols = context_.source_state.repository.generated_global_symbols();
        if (!cached_symbols)
            throw RpcError{-32001, "The selected global shard inventory is not available in the bounded source cache."};

        std::map<std::string, GeneratedGlobalSymbol> symbols;
        for (const auto& member : file.members) {
            if (member.entity_kind != core::GeneratedSourceEntityKind::global ||
                member.role != core::GeneratedSourceEntityRole::declaration)
                continue;
            const auto symbol = cached_symbols->symbols.find(member.entity_id);
            if (symbol != cached_symbols->symbols.end())
                symbols.emplace(symbol->first, symbol->second);
        }

        core::SourceMaterializedFile materialized;
        auto generated_source = generated_global_file(symbols, query, cached_source_project_metadata(query), {}, {},
                                                      std::addressof(file), std::addressof(materialized));
        if (file.relative_path == source::GeneratedSourceRepository::global_header_relative_path().generic_string()) {
            std::vector<std::string> later_shards;
            std::optional<std::string> after_path;
            do {
                const auto page = query->generated_source_file_page({.path_prefix = "globals/default_",
                                                                     .after_path = after_path,
                                                                     .limit = 100U,
                                                                     .kind = core::GeneratedSourceFileKind::header});
                if (!page)
                    throw RpcError{-32001, "Unable to enumerate later global shards: " + page.error().message};
                for (const auto& summary : page->files)
                    if (source::GeneratedSourceRepository::global_shard_index_from_path(
                            summary.relative_path, context_.project_state.descriptor.rootPath))
                        later_shards.push_back(summary.relative_path);
                after_path = page->next_after_path;
            } while (after_path.has_value());
            if (!later_shards.empty())
                generated_source += "\n" + source::GeneratedSourceTextBuilder::render_global_index_file(later_shards);
        }

        materialized.content = std::move(generated_source);
        materialized.content_digest = core::sha256_digest_hex(materialized.content);
        publish_materialized_source_file(materialized);
        ArtifactChangeSet changes;
        changes.changed_files.push_back(file.relative_path);
        changes.invalidated_files.push_back(file.relative_path);
        const auto version = source_version();
        changes.revision = version;
        changes.source_version = version;
        return changes;
    }

    /// Publishes one session-overlaid global declaration without constructing the project-wide source tree.
    /// The cached global inventory is shared immutably, so the renderer applies the one overlay while streaming the
    /// already-known symbol map instead of copying it or walking every function artifact again.
    /// @param symbol_id Stable global symbol identity whose effective name or type changed.
    /// @return Source change set naming the single rewritten global header.
    /// @throws RpcError when the project, cached symbol, output directory, or generated file cannot be resolved.
    [[nodiscard]] JsonValue publish_global_type_header(std::string_view symbol_id) const {
        telemetry::Span span{"source.global_type_header.publish", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        span.attribute("recode.source.global_header.file_count", std::int64_t{1});
        if (!context_.project_state.facade)
            throw RpcError{-32001, "A project must be open before publishing a global type change."};
        const auto live_query = context_.project_state.facade->query();
        const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
        if (!query)
            throw RpcError{-32001, "Unable to pin project metadata for the global type change."};
        // Global-header rendering already resolves the selected shard's symbols and type closure with bounded
        // indexed queries. A full project snapshot here made one rename load all 82K types and 44K globals again.
        const auto metadata = cached_source_project_metadata(query);
        auto symbols = context_.source_state.repository.generated_global_symbols();
        span.attribute("recode.source.global_header.inventory_mode",
                       symbols && !symbols->symbols.empty() ? "cached_inventory" : "selected_shard_recovery");
        const auto declaration_id = canonical_global_symbol_id(query, symbol_id);
        if (!symbols || !symbols->symbols.contains(std::string{symbol_id})) {
            // A nonempty snapshot can predate a symbol first discovered in a later source artifact. Repair only that
            // entry from its exact project identity, bounded cache, or related durable artifact.
            auto recovered = known_generated_global_symbol(query, symbol_id);
            if (!recovered && declaration_id != symbol_id)
                recovered = known_generated_global_symbol(query, declaration_id);
            if (recovered) {
                auto expanded = symbols ? symbols->symbols : std::map<std::string, GeneratedGlobalSymbol>{};
                apply_global_symbol_overlays(expanded);
                expanded.insert_or_assign(std::string{symbol_id}, *recovered);
                const auto recovered_id = recovered->id;
                if (recovered_id != symbol_id)
                    expanded.insert_or_assign(recovered_id, std::move(*recovered));
                apply_global_symbol_overlays(expanded);
                symbols.reset();
                context_.source_state.repository.set_generated_global_symbols(std::move(expanded));
                symbols = context_.source_state.repository.generated_global_symbols();
                span.attribute("recode.source.global_header.inventory_repaired", true);
            }
        }
        if (!symbols || !symbols->symbols.contains(std::string{symbol_id}))
            throw RpcError{-32001, "The selected global is not present in the generated symbol inventory."};

        std::string declaration_member_id;
        const auto assigned_file = generated_global_file_owner(query, symbol_id, declaration_id, declaration_member_id);
        if (assigned_file && std::ranges::any_of(assigned_file->members, [](const auto& member) {
                return member.entity_kind != core::GeneratedSourceEntityKind::global;
            })) {
            const auto changes = publish_mixed_header_file_layout(*assigned_file);
            auto result = changes.to_json().object();
            result.emplace("entityId", std::string{symbol_id});
            span.result("published_mixed_header");
            return JsonValue{std::move(result)};
        }
        std::map<std::string, GeneratedGlobalSymbol> shard_symbols;
        std::filesystem::path shard_path;
        std::optional<std::size_t> default_shard_index;
        const core::GeneratedSourceFile* file_layout{};
        if (assigned_file) {
            const auto& file = *assigned_file;
            file_layout = std::addressof(file);
            shard_path = file.relative_path;
            default_shard_index = source::GeneratedSourceRepository::global_shard_index_from_path(
                file.relative_path, context_.project_state.descriptor.rootPath);
            for (const auto& member : file.members) {
                if (member.entity_kind != core::GeneratedSourceEntityKind::global ||
                    member.role != core::GeneratedSourceEntityRole::declaration)
                    continue;
                if (const auto symbol = symbols->symbols.find(member.entity_id); symbol != symbols->symbols.end())
                    shard_symbols.emplace(symbol->first, symbol->second);
            }
        } else {
            std::vector<const GeneratedGlobalSymbol*> ordered_symbols;
            ordered_symbols.reserve(symbols->symbols.size());
            for (const auto& [id, symbol] : symbols->symbols) {
                static_cast<void>(id);
                ordered_symbols.push_back(std::addressof(symbol));
            }
            std::ranges::sort(ordered_symbols, [](const auto* left, const auto* right) {
                return std::tie(left->space, left->address, left->name, left->id) <
                       std::tie(right->space, right->address, right->name, right->id);
            });
            const auto selected =
                std::ranges::find(ordered_symbols, symbol_id, [](const auto* candidate) { return candidate->id; });
            if (selected == ordered_symbols.end())
                throw RpcError{-32001, "The selected global is missing from its stable address ordering."};
            *default_shard_index = static_cast<std::size_t>(selected - ordered_symbols.begin()) /
                                   source::GeneratedSourceRepository::default_global_file_member_limit;
            shard_path = source::GeneratedSourceRepository::global_shard_relative_path(*default_shard_index);
            shard_symbols = generated_global_symbols_for_shard(symbols->symbols, *default_shard_index);
        }
        std::vector<std::string> shard_global_ids;
        shard_global_ids.reserve(shard_symbols.size());
        for (const auto& [id, symbol] : shard_symbols) {
            static_cast<void>(symbol);
            shard_global_ids.push_back(id);
        }
        constexpr std::size_t shard_name_batch_size{core::contracts::maximum_project_model_symbol_name_lookup_count};
        for (std::size_t offset{}; offset < shard_global_ids.size(); offset += shard_name_batch_size) {
            const auto count = std::min(shard_name_batch_size, shard_global_ids.size() - offset);
            const auto names = query->symbol_names_checked(
                std::span<const std::string>{shard_global_ids}.subspan(offset, count));
            if (!names)
                throw RpcError{-32001, "Unable to refresh generated global names: " + names.error().message};
            for (const auto& name : *names)
                if (auto symbol = shard_symbols.find(name.symbol_id); symbol != shard_symbols.end())
                    symbol->second.name = name.name;
        }
        const auto generated_root = std::filesystem::path{context_.project_state.descriptor.rootPath} / "recode";
        const auto global_path = generated_root / shard_path;
        std::error_code error;
        std::filesystem::create_directories(global_path.parent_path(), error);
        if (error)
            throw RpcError{-32001, "Unable to create the generated global-header directory: " + error.message()};
        const auto rename = context_.source_state.global_renames.find(std::string{symbol_id});
        const auto canonical_rename = context_.source_state.global_renames.find(declaration_id);
        auto effective_rename = rename != context_.source_state.global_renames.end() ? rename : canonical_rename;
        auto current_symbol = shard_symbols.find(declaration_member_id.empty() ? declaration_id : declaration_member_id);
        if (current_symbol == shard_symbols.end())
            current_symbol = shard_symbols.find(std::string{symbol_id});
        if (effective_rename != context_.source_state.global_renames.end() &&
            (current_symbol == shard_symbols.end() ||
             !global_name_override_matches(current_symbol->second.name, effective_rename->second)))
            effective_rename = context_.source_state.global_renames.end();
        const auto renamed_symbol_id =
            effective_rename == context_.source_state.global_renames.end()
                ? std::string_view{}
                : std::string_view{declaration_member_id.empty() ? declaration_id : declaration_member_id};
        const auto effective_name = effective_rename == context_.source_state.global_renames.end()
                                        ? std::string_view{}
                                        : std::string_view{effective_rename->second.second};
        if (const auto type_override = context_.source_state.global_type_overrides.find(std::string{symbol_id});
            type_override != context_.source_state.global_type_overrides.end()) {
            const auto selected_member = declaration_member_id.empty() ? declaration_id : declaration_member_id;
            if (const auto selected = shard_symbols.find(selected_member); selected != shard_symbols.end())
                selected->second.type_id = type_override->second;
            else if (const auto canonical = shard_symbols.find(declaration_id); canonical != shard_symbols.end())
                canonical->second.type_id = type_override->second;
        } else if (const auto type_override = context_.source_state.global_type_overrides.find(declaration_id);
                   type_override != context_.source_state.global_type_overrides.end()) {
            if (const auto canonical = shard_symbols.find(declaration_id); canonical != shard_symbols.end())
                canonical->second.type_id = type_override->second;
        }
        core::SourceMaterializedFile materialized;
        auto generated_source = generated_global_file(shard_symbols, query, metadata, renamed_symbol_id, effective_name,
                                                      file_layout, std::addressof(materialized));
        if (default_shard_index == std::optional<std::size_t>{0U}) {
            std::vector<std::string> later_shards;
            std::optional<std::string> after_path;
            do {
                auto later_page = query->generated_source_file_page({.path_prefix = "globals/default_",
                                                                     .after_path = after_path,
                                                                     .limit = 100U,
                                                                     .kind = core::GeneratedSourceFileKind::header});
                if (!later_page)
                    throw RpcError{-32001, "Unable to resolve later global shards: " + later_page.error().message};
                for (const auto& file : later_page->files)
                    if (source::GeneratedSourceRepository::global_shard_index_from_path(
                            file.relative_path, context_.project_state.descriptor.rootPath))
                        later_shards.push_back(file.relative_path);
                after_path = later_page->next_after_path;
            } while (after_path.has_value());
            if (!later_shards.empty())
                generated_source += "\n" + source::GeneratedSourceTextBuilder::render_global_index_file(later_shards);
        }
        materialized.content = generated_source;
        materialized.content_digest = core::sha256_digest_hex(materialized.content);
        publish_materialized_source_file(materialized);

        ArtifactChangeSet changes;
        changes.changed_files.emplace_back(shard_path.generic_string());
        changes.invalidated_files = changes.changed_files;
        changes.source_version = source_version();
        changes.revision = changes.source_version;
        auto result = changes.to_json().object();
        result.emplace("entityId", std::string{symbol_id});
        span.attribute("recode.source.global_header.symbol_count", static_cast<std::int64_t>(shard_symbols.size()));
        span.attribute("recode.source.global_header.byte_count", static_cast<std::int64_t>(generated_source.size()));
        span.result("published");
        return JsonValue{std::move(result)};
    }

    /// Publishes one canonical generated type header after a type or generated-file mutation.
    /// Function bodies remain the responsibility of the durable dependency-indexed decompilation queue; this narrow
    /// path keeps type declarations current without rebuilding the source tree or touching unrelated headers.
    /// @param entity_id Stable identity of the changed type or generated type-file binding.
    /// @param affected_type_id Type identity whose current binding should be preferred when the entity is a child edit.
    /// @return A bounded change set for the single written or removed header; empty when no generated binding exists.
    /// @throws RpcError when the project query, selected binding, output directory, or generated file cannot be read.
    [[nodiscard]] ArtifactChangeSet publish_type_header(std::string_view entity_id,
                                                        std::string_view affected_type_id) const {
        telemetry::Span span{"source.type_header.publish", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        span.attribute("recode.source.type_header.scope", "single_binding");
        if (!context_.project_state.facade)
            throw RpcError{-32001, "A project must be open before publishing a generated type header."};
        const auto live_query = context_.project_state.facade->query();
        const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
        if (!query)
            throw RpcError{-32001, "Unable to pin project metadata for the generated type header."};

        const auto find_binding = [&](std::string_view file_id) -> std::optional<core::DataTypeFileBinding> {
            if (file_id.empty())
                return std::nullopt;
            const auto result = query->data_type_file(file_id);
            if (!result)
                throw RpcError{-32001, "Unable to resolve generated type-file binding: " + result.error().message};
            return result->has_value() ? std::optional<core::DataTypeFileBinding>{std::move(**result)} : std::nullopt;
        };

        auto binding = find_binding(entity_id);
        const auto type_id = affected_type_id.empty() ? entity_id : affected_type_id;
        if (!binding) {
            const auto type = query->data_type(type_id);
            if (type && !type->file_id.empty())
                binding = find_binding(type->file_id);
        }
        if (!binding) {
            std::string generic_file_id{entity_id};
            if (const auto type = query->data_type(type_id); type && !type->file_id.empty())
                generic_file_id = type->file_id;
            auto generic = query->generated_source_file(generic_file_id);
            if (!generic)
                throw RpcError{-32001, "Unable to resolve generated source file: " + generic.error().message};
            if (!generic->has_value()) {
                const auto owner = query->generated_source_file_for_member(
                    core::GeneratedSourceEntityKind::data_type, type_id, core::GeneratedSourceEntityRole::declaration);
                if (!owner)
                    throw RpcError{-32001, "Unable to resolve generated type owner: " + owner.error().message};
                if (owner->has_value())
                    generic = query->generated_source_file(owner->value().id);
            }
            if (!generic)
                throw RpcError{-32001, "Unable to resolve generated source file: " + generic.error().message};
            if (generic->has_value()) {
                core::DataTypeFileBinding synthesized;
                synthesized.id = generic->value().id;
                synthesized.relative_path = generic->value().relative_path;
                for (const auto& member : generic->value().members) {
                    if (member.role != core::GeneratedSourceEntityRole::declaration)
                        continue;
                    if (member.entity_kind != core::GeneratedSourceEntityKind::data_type)
                        return publish_mixed_header_file_layout(generic->value());
                    synthesized.type_ids.push_back(member.entity_id);
                }
                binding = std::move(synthesized);
            }
        }
        if (!binding) {
            span.result("no_generated_binding");
            return {};
        }

        const auto assigned_layout = query->generated_source_file_by_path(binding->relative_path);
        if (!assigned_layout)
            throw RpcError{-32001, "Unable to resolve the selected generated type-file layout: " +
                                       assigned_layout.error().message};
        if (assigned_layout->has_value() &&
            std::ranges::any_of(assigned_layout->value().members, [](const auto& member) {
                return member.entity_kind != core::GeneratedSourceEntityKind::data_type;
            }))
            return publish_mixed_header_file_layout(assigned_layout->value());

        // Resolve only IDs owned by this file; neither the full type catalog nor other generated headers are copied.
        std::vector<core::DataTypeDescriptor> bound_types;
        bound_types.reserve(binding->type_ids.size());
        constexpr auto type_lookup_batch_size = core::contracts::maximum_project_model_type_descriptor_lookup_count;
        for (std::size_t offset{}; offset < binding->type_ids.size(); offset += type_lookup_batch_size) {
            const auto count = std::min(type_lookup_batch_size, binding->type_ids.size() - offset);
            const auto ids = std::span<const std::string>{binding->type_ids}.subspan(offset, count);
            const auto types = query->data_types_by_identity_checked(ids);
            if (!types)
                throw RpcError{-32001, "Unable to resolve generated types owned by the selected header: " +
                                           types.error().message};
            for (const auto& type : *types)
                if (type.kind != core::DataTypeKind::pointer && type.kind != core::DataTypeKind::array)
                    bound_types.push_back(type);
        }

        ArtifactChangeSet changes;
        const auto relative_path = binding->relative_path;
        const auto generated_root = std::filesystem::path{context_.project_state.descriptor.rootPath} / "recode";
        const auto target = generated_root / relative_path;
        std::error_code error;
        if (bound_types.empty()) {
            const bool removed = source::GeneratedSourceRepository::remove_generated_file(target);
            if (removed) {
                changes.removed_files.push_back(relative_path);
                changes.invalidated_files.push_back(relative_path);
                span.result("removed_empty_header");
            } else {
                span.result("empty_binding");
            }
        } else {
            std::filesystem::create_directories(target.parent_path(), error);
            if (error)
                throw RpcError{-32001, "Unable to create the generated type-header directory: " + error.message()};
            const auto generic_file_result = query->generated_source_file_by_path(relative_path);
            if (!generic_file_result)
                throw RpcError{-32001, "Unable to resolve generic layout for the generated type header: " +
                                           generic_file_result.error().message};
            const auto generic_file = std::move(*generic_file_result);
            core::SourceMaterializedFile materialized;
            static_cast<void>(generated_type_file(bound_types, relative_path, query, std::addressof(*binding), {}, {},
                                                  generic_file ? std::addressof(*generic_file) : nullptr,
                                                  std::addressof(materialized)));
            publish_materialized_source_file(materialized);
            changes.changed_files.push_back(relative_path);
            changes.invalidated_files.push_back(relative_path);
            span.attribute("recode.source.type_header.type_count", static_cast<std::int64_t>(bound_types.size()));
            span.attribute("recode.source.type_header.byte_count", static_cast<std::int64_t>(materialized.content.size()));
            span.result("published");
        }
        changes.source_version = source_version();
        changes.revision = changes.source_version;
        return changes;
    }

    /// Maps the storage width of an untyped global to its generated unsigned primitive type.
    /// @param size Width of the global value in bytes.
    [[nodiscard]] static std::string primitive_global_type_id(std::uint32_t size) {
        switch (size) {
            case 1:
                return "type.uint1";
            case 2:
                return "type.uint2";
            case 4:
                return "type.uint4";
            case 8:
                return "type.uint8";
            default:
                return {};
        }
    }

    /// Maps each global name and declared type separately while preserving the global's editable type range.
    /// @param symbols Symbols to resolve, index, or include in the result.
    [[nodiscard]] JsonValue::Array
    generated_global_source_entries(const std::map<std::string, GeneratedGlobalSymbol>& symbols,
                                    std::shared_ptr<const core::contracts::IProjectQuery> query,
                                    std::shared_ptr<const SourceProjectMetadata> metadata,
                                    const core::GeneratedSourceFile* file_layout = nullptr,
                                    std::string_view source_override = {}) const {
        telemetry::Span span{"source.global_header.entry_map", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        span.attribute("recode.source.global_header.entry_map.symbol_count", static_cast<std::int64_t>(symbols.size()));
        JsonValue::Array entries;
        const auto source = source_override.empty()
                                ? generated_global_file(symbols, query, metadata, {}, {}, file_layout)
                                : std::string{source_override};
        span.attribute("recode.source.global_header.entry_map.source_bytes", static_cast<std::int64_t>(source.size()));

        // Walk the rendered header once and resolve each marker directly to its symbol identity. Copying the tiny
        // marker ID for std::map lookup is bounded per row; retaining a second project-sized ID index would cost RAM.
        constexpr std::string_view marker_prefix{"// <recode-global id=\""};
        constexpr std::string_view marker_suffix{"\">"};
        std::size_t marker_count{};
        std::size_t metadata_type_lookup_count{};
        std::size_t fallback_type_lookup_count{};
        std::optional<core::DataTypeDescriptor> fallback_type;
        const auto find_type = [&](std::string_view id) -> const core::DataTypeDescriptor* {
            ++metadata_type_lookup_count;
            if (metadata) {
                const auto indexed = metadata->type_indices.find(id);
                if (indexed != metadata->type_indices.end())
                    return std::addressof(metadata->data_types[indexed->second]);
            }
            if (!query)
                return nullptr;
            // Compatibility fallback for providers whose source metadata omitted the selected descriptor. Reuse the
            // request's query object; never create a new facade query (and SQLite snapshot) for each global.
            ++fallback_type_lookup_count;
            fallback_type = query->data_type(id);
            return fallback_type ? std::addressof(*fallback_type) : nullptr;
        };
        std::size_t line_index{};
        std::size_t line_start = 0;
        while (line_start <= source.size()) {
            const auto line_end = source.find('\n', line_start);
            const auto line = std::string_view{source}.substr(
                line_start, line_end == std::string::npos ? std::string::npos : line_end - line_start);
            const auto marker_start = line.find(marker_prefix);
            if (marker_start != std::string_view::npos) {
                const auto id_start = marker_start + marker_prefix.size();
                const auto id_end = line.find(marker_suffix, id_start);
                if (id_end != std::string_view::npos && id_end > id_start) {
                    const auto marker_id = line.substr(id_start, id_end - id_start);
                    ++marker_count;
                    const auto canonical_marker_id = canonical_global_symbol_id(marker_id);
                    const auto symbol_iterator = symbols.find(canonical_marker_id);
                    if (symbol_iterator != symbols.end() && line_index < std::numeric_limits<std::uint32_t>::max() &&
                        line_end != std::string::npos) {
                        const auto& [id, symbol] = *symbol_iterator;
                        std::vector<std::string> alias_ids;
                        {
                            std::shared_lock symbol_names_lock{context_.source_state.symbol_names_mutex};
                            if (const auto aliases = context_.source_state.global_symbol_aliases_by_canonical.find(id);
                                aliases != context_.source_state.global_symbol_aliases_by_canonical.end())
                                alias_ids = aliases->second;
                        }
                        auto declaration_start = line_end + 1U;
                        auto declaration_end = source.find('\n', declaration_start);
                        auto declaration_line = line_index + 1U;
                        auto declaration = std::string_view{source}.substr(declaration_start,
                                                                           declaration_end == std::string::npos
                                                                               ? std::string::npos
                                                                               : declaration_end - declaration_start);
                        // Namespaced declarations are wrapped in a short namespace block after their marker.
                        while (declaration.starts_with("namespace ") || declaration.starts_with("} // namespace ")) {
                            if (declaration_end == std::string::npos)
                                break;
                            declaration_start = declaration_end + 1U;
                            declaration_end = source.find('\n', declaration_start);
                            ++declaration_line;
                            declaration = std::string_view{source}.substr(declaration_start,
                                                                          declaration_end == std::string::npos
                                                                              ? std::string::npos
                                                                              : declaration_end - declaration_start);
                        }
                        const auto override = context_.source_state.global_type_overrides.find(id);
                        auto type_id = override == context_.source_state.global_type_overrides.end() ? symbol.type_id
                                                                                                     : override->second;
                        if (override == context_.source_state.global_type_overrides.end())
                            for (const auto& alias_id : alias_ids)
                                if (const auto alias_override =
                                        context_.source_state.global_type_overrides.find(alias_id);
                                    alias_override != context_.source_state.global_type_overrides.end()) {
                                    type_id = alias_override->second;
                                    break;
                                }
                        const auto qualified_name =
                            TypeRendering::source_global_qualified_name(symbol.name, symbol.namespace_name, symbol.id);
                        const auto qualified_separator = qualified_name.rfind("::");
                        const auto emitted_name = qualified_separator == std::string::npos
                                                      ? qualified_name
                                                      : qualified_name.substr(qualified_separator + 2U);
                        const auto name_position = find_identifier(declaration, emitted_name);
                        if (name_position) {
                            const auto line = static_cast<std::uint32_t>(declaration_line);
                            entries.push_back(object(
                                {{"range",
                                  source_range(line, static_cast<std::uint32_t>(*name_position), line,
                                               static_cast<std::uint32_t>(*name_position + emitted_name.size()))},
                                 {"entityType", "global"},
                                 {"entityId", id},
                                 {"name", symbol.name},
                                 {"editTarget", "name"}}));
                            if (type_id.empty())
                                type_id = primitive_global_type_id(symbol.size);
                            if (type_id.empty())
                                type_id = "type.uint1";
                            const auto* type = find_type(type_id);
                            if (type) {
                                const auto outer_type_kind = type->kind;
                                std::set<std::string> visited;
                                while ((type->kind == core::DataTypeKind::pointer ||
                                        type->kind == core::DataTypeKind::array) &&
                                       visited.insert(type->id).second) {
                                    const auto element_type_id = type->element_type;
                                    type = find_type(element_type_id);
                                    if (!type && TypeRendering::is_ghidra_null_type_identity(element_type_id))
                                        type = find_type("type.void");
                                    if (!type)
                                        break;
                                }
                                if (type) {
                                    const auto emitted_type_name = TypeRendering::source_name(*type);
                                    const auto type_position =
                                        find_identifier(declaration.substr(0, *name_position), emitted_type_name);
                                    if (type_position) {
                                        const auto qualified_type_start =
                                            TypeRendering::qualified_source_name_start(declaration, *type_position);
                                        const auto qualified_type_end = *type_position + emitted_type_name.size();
                                        entries.push_back(object(
                                            {{"range",
                                              source_range(line, static_cast<std::uint32_t>(qualified_type_start), line,
                                                           static_cast<std::uint32_t>(qualified_type_end))},
                                             {"entityType", "global"},
                                             {"entityId", id},
                                             {"name", symbol.name},
                                             {"typeId", type_id},
                                             {"typeKind", type_wire_kind(outer_type_kind)},
                                             {"editTarget", "type"}}));
                                        // Keep the referenced type identity separate from the global's editable type
                                        // token for navigation.
                                        entries.push_back(object(
                                            {{"range",
                                              source_range(line, static_cast<std::uint32_t>(qualified_type_start), line,
                                                           static_cast<std::uint32_t>(qualified_type_end))},
                                             {"entityType", "type"},
                                             {"entityId", type->id},
                                             {"name", type->name},
                                             {"typeId", type_id}}));
                                    }
                                }
                            }
                        }
                    }
                }
            }
            if (line_end == std::string::npos)
                break;
            line_start = line_end + 1U;
            ++line_index;
        }
        append_generated_file_namespace_source_map_entries(entries, source, symbols, query, file_layout);
        span.attribute("recode.source.global_header.entry_map.marker_count", static_cast<std::int64_t>(marker_count));
        span.attribute("recode.source.global_header.entry_map.type_lookup_count",
                       static_cast<std::int64_t>(metadata_type_lookup_count));
        span.attribute("recode.source.global_header.entry_map.fallback_type_lookup_count",
                       static_cast<std::int64_t>(fallback_type_lookup_count));
        span.attribute("recode.source.global_header.entry_map.entry_count", static_cast<std::int64_t>(entries.size()));
        span.result("mapped_global_header");
        return entries;
    }

    /// Maps namespace prefixes represented by one bounded generated header in a single source pass.
    void append_generated_file_namespace_source_map_entries(
        JsonValue::Array& entries, std::string_view source,
        const std::map<std::string, GeneratedGlobalSymbol>& symbols,
        const std::shared_ptr<const core::contracts::IProjectQuery>& query,
        const core::GeneratedSourceFile* file_layout) const {
        if (!query || !file_layout || symbols.empty())
            return;

        constexpr std::size_t maximum_namespace_prefixes{4096U};
        std::vector<std::string> namespace_paths;
        namespace_paths.reserve(std::min(symbols.size() * 2U, maximum_namespace_prefixes));
        std::unordered_set<std::string> seen_namespace_paths;
        seen_namespace_paths.reserve(namespace_paths.capacity());
        std::unordered_set<std::string_view> seen_member_namespace_paths;
        seen_member_namespace_paths.reserve(symbols.size());
        bool namespace_prefix_limit_reached{};
        for (const auto& [id, symbol] : symbols) {
            static_cast<void>(id);
            const std::string_view path{symbol.namespace_name};
            if (path.empty() || !seen_member_namespace_paths.emplace(path).second)
                continue;
            std::string prefix;
            for (std::size_t component_start{}; component_start < path.size();) {
                const auto separator = path.find("::", component_start);
                const auto component_end = separator == std::string_view::npos ? path.size() : separator;
                if (component_end == component_start)
                    break;
                if (!prefix.empty())
                    prefix += "::";
                prefix.append(path.substr(component_start, component_end - component_start));
                if (!seen_namespace_paths.contains(prefix)) {
                    if (namespace_paths.size() >= maximum_namespace_prefixes) {
                        namespace_prefix_limit_reached = true;
                        break;
                    }
                    seen_namespace_paths.emplace(prefix);
                    namespace_paths.push_back(prefix);
                }
                if (separator == std::string_view::npos)
                    break;
                component_start = separator + 2U;
            }
            if (namespace_prefix_limit_reached)
                break;
        }
        if (namespace_paths.empty())
            return;

        const auto namespace_mappings = query->namespace_ids_by_current_paths_checked(namespace_paths);
        if (!namespace_mappings)
            throw RpcError{-32001, "Unable to resolve generated global namespace identities: " +
                                       namespace_mappings.error().message};
        std::unordered_map<std::string, core::NamespaceId> namespace_ids_by_path;
        namespace_ids_by_path.reserve(namespace_mappings->size());
        for (const auto& mapping : *namespace_mappings)
            namespace_ids_by_path.insert_or_assign(mapping.current_path, mapping.namespace_id);
        if (namespace_ids_by_path.empty())
            return;

        const auto text_context = generated_source_text_context(query, {}, false, false);
        std::vector<core::SourceMaterializationNamespaceMapTarget> targets;
        targets.reserve(namespace_ids_by_path.size());
        for (const auto& path : namespace_paths) {
            const auto namespace_id = namespace_ids_by_path.find(path);
            if (namespace_id == namespace_ids_by_path.end())
                continue;
            auto emitted_path = text_context.source_namespace_name
                                    ? text_context.source_namespace_name(path)
                                    : TypeRendering::source_namespace_name(path);
            if (!emitted_path.empty())
                targets.push_back({path, std::move(emitted_path), namespace_id->second});
        }
        if (targets.empty())
            return;

        const core::SourceMaterializationNamespaceBatchMapRequest request{
            .source = source,
            .targets = targets,
            .context = core::SourceMaterializationSourceMapContext{
                .file_id = file_layout->id,
                .relative_path = file_layout->relative_path,
                .file_generation = source_version(),
            },
        };
        const auto mapped = context_.materialization_service->map_namespace_declarations_batch(request);
        if (!mapped)
            throw RpcError{-32001, "Generated global namespace source mapping failed: " + mapped.error().message};
        entries.reserve(entries.size() + mapped->size());
        for (const auto& entry : *mapped)
            entries.push_back(object({
                {"range", source_range(entry.start_line, entry.start_column, entry.end_line, entry.end_column)},
                {"entityType", "namespace"},
                {"entityId", entry.namespace_id.value()},
                {"namespaceId", entry.namespace_id.value()},
                {"name", entry.name},
                {"editTarget", entry.edit_target},
                {"namespacePath", entry.namespace_path},
            }));
    }

    /// Selects the same stable address-ordered, 1000-member window used by default global-shard publication.
    [[nodiscard]] static std::map<std::string, GeneratedGlobalSymbol>
    generated_global_symbols_for_shard(const std::map<std::string, GeneratedGlobalSymbol>& symbols,
                                       std::size_t shard_index) {
        std::vector<const GeneratedGlobalSymbol*> ordered;
        ordered.reserve(symbols.size());
        for (const auto& [id, symbol] : symbols) {
            static_cast<void>(id);
            ordered.push_back(std::addressof(symbol));
        }
        std::ranges::sort(ordered, [](const auto* left, const auto* right) {
            return std::tie(left->space, left->address, left->name, left->id) <
                   std::tie(right->space, right->address, right->name, right->id);
        });
        constexpr auto shard_limit = source::GeneratedSourceRepository::default_global_file_member_limit;
        if (shard_index > std::numeric_limits<std::size_t>::max() / shard_limit)
            return {};
        const auto begin = shard_index * shard_limit;
        if (begin >= ordered.size())
            return {};
        const auto end = std::min(ordered.size(), begin + shard_limit);
        std::map<std::string, GeneratedGlobalSymbol> result;
        for (auto index = begin; index < end; ++index)
            result.emplace(ordered[index]->id, *ordered[index]);
        return result;
    }

    /// Adds project data symbols and identifies IDs that refer to the same address-backed global declaration.
    /// The global-header renderer filters string-backed addresses without removing identities needed by source maps.
    /// @param symbols Map being assembled for the generated global header and editor source maps.
    /// @param metadata Bounded revision snapshot containing canonical data symbols and their type descriptors.
    [[nodiscard]] std::map<std::string, std::string>
    merge_project_global_symbols(std::map<std::string, GeneratedGlobalSymbol>& symbols,
                                 const SourceProjectMetadata& metadata) const {
        for (const auto& symbol : metadata.global_data_symbols) {
            if (symbol.kind != core::SymbolKind::data || !symbol.address || symbol.name.empty())
                continue;
            std::uint32_t size{};
            std::string type_id;
            if (symbol.data_type) {
                type_id = symbol.data_type->value();
                if (const auto type = metadata.type_indices.find(type_id); type != metadata.type_indices.end())
                    size = metadata.data_types[type->second].size;
            }
            auto canonical = GeneratedGlobalSymbol{
                symbol.id.value(),      symbol.name, std::move(type_id),   symbol.address->space.name(),
                symbol.address->offset, size,        symbol.namespace_name};
            // The project symbol is authoritative for its identity; artifact-only discoveries still fill absent IDs.
            symbols.insert_or_assign(canonical.id, std::move(canonical));
        }
        // One address denotes one global storage location even when the archive preserves both a demangled primary
        // symbol and its decorated non-primary alias. Keep the durable identities in the project model, but publish
        // one source declaration for the address. This is source-neutral and does not infer globals from PE exports.
        struct GlobalDeclarationKey final {
            std::string_view space;
            std::uint64_t address{};
            bool operator==(const GlobalDeclarationKey&) const = default;
        };
        struct DuplicateGlobalGroup final {
            GlobalDeclarationKey key;
            std::string_view fallback_id;
            std::uint32_t fallback_size{};
            const core::Symbol* preferred_project_symbol{};
            std::string_view canonical_id;
        };
        const auto key_for = [](const GeneratedGlobalSymbol& symbol) {
            return GlobalDeclarationKey{symbol.space, symbol.address};
        };
        const auto key_less = [](const GlobalDeclarationKey& left, const GlobalDeclarationKey& right) {
            return std::tie(left.space, left.address) < std::tie(right.space, right.address);
        };
        std::vector<const GeneratedGlobalSymbol*> ordered_symbols;
        ordered_symbols.reserve(symbols.size());
        for (const auto& [id, symbol] : symbols) {
            static_cast<void>(id);
            ordered_symbols.push_back(std::addressof(symbol));
        }
        std::ranges::sort(ordered_symbols, [&](const auto* left, const auto* right) {
            const auto left_key = key_for(*left);
            const auto right_key = key_for(*right);
            if (key_less(left_key, right_key))
                return true;
            if (key_less(right_key, left_key))
                return false;
            return left->id < right->id;
        });

        std::vector<DuplicateGlobalGroup> groups;
        groups.reserve(std::min(ordered_symbols.size() / 2U, std::size_t{4096U}));
        for (std::size_t begin{}; begin < ordered_symbols.size();) {
            const auto key = key_for(*ordered_symbols[begin]);
            auto end = begin + 1U;
            while (end < ordered_symbols.size() && key_for(*ordered_symbols[end]) == key)
                ++end;
            if (end - begin > 1U) {
                const auto* fallback = ordered_symbols[begin];
                for (auto index = begin + 1U; index < end; ++index)
                    if (ordered_symbols[index]->size > fallback->size ||
                        (ordered_symbols[index]->size == fallback->size && ordered_symbols[index]->id < fallback->id))
                        fallback = ordered_symbols[index];
                groups.push_back(DuplicateGlobalGroup{key, fallback->id, fallback->size, nullptr, {}});
            }
            begin = end;
        }
        for (const auto& symbol : metadata.global_data_symbols) {
            if (symbol.kind != core::SymbolKind::data || !symbol.address || symbol.name.empty())
                continue;
            const GlobalDeclarationKey key{symbol.address->space.name(), symbol.address->offset};
            const auto group =
                std::lower_bound(groups.begin(), groups.end(), key, [&](const auto& candidate, const auto& requested) {
                    return key_less(candidate.key, requested);
                });
            if (group == groups.end() || !(group->key == key))
                continue;
            const auto* current = group->preferred_project_symbol;
            const auto candidate_rank =
                std::tuple{symbol.data_type.has_value(), symbol.primary, symbol.source_priority};
            const auto current_rank =
                current == nullptr
                    ? std::tuple{false, false, std::numeric_limits<std::int32_t>::min()}
                    : std::tuple{current->data_type.has_value(), current->primary, current->source_priority};
            if (current == nullptr || candidate_rank > current_rank ||
                (candidate_rank == current_rank && symbol.id.value() < current->id.value()))
                group->preferred_project_symbol = std::addressof(symbol);
        }
        for (auto& group : groups) {
            group.canonical_id = group.preferred_project_symbol == nullptr
                                     ? group.fallback_id
                                     : std::string_view{group.preferred_project_symbol->id.value()};
        }
        std::map<std::string, std::string> aliases;
        std::size_t group_index{};
        for (const auto* symbol : ordered_symbols) {
            const auto key = key_for(*symbol);
            while (group_index < groups.size() && key_less(groups[group_index].key, key))
                ++group_index;
            if (group_index < groups.size() && groups[group_index].key == key &&
                symbol->id != groups[group_index].canonical_id)
                aliases.emplace(symbol->id, groups[group_index].canonical_id);
        }
        {
            std::unique_lock symbol_names_lock{context_.source_state.symbol_names_mutex};
            for (const auto& [alias, canonical] : aliases) {
                if (const auto current = context_.source_state.global_symbol_aliases.find(alias);
                    current != context_.source_state.global_symbol_aliases.end() && current->second != canonical) {
                    if (const auto reverse =
                            context_.source_state.global_symbol_aliases_by_canonical.find(current->second);
                        reverse != context_.source_state.global_symbol_aliases_by_canonical.end()) {
                        std::erase(reverse->second, alias);
                        if (reverse->second.empty())
                            context_.source_state.global_symbol_aliases_by_canonical.erase(reverse);
                    }
                }
                context_.source_state.global_symbol_aliases.insert_or_assign(alias, canonical);
                auto& reverse = context_.source_state.global_symbol_aliases_by_canonical[canonical];
                if (std::ranges::find(reverse, alias) == reverse.end())
                    reverse.push_back(alias);
            }
        }
        apply_global_symbol_overlays(symbols);
        return aliases;
    }

    /// Applies process-local global name and type choices to one detached declaration map.
    /// @param symbols Mutable inventory whose overlays must match the files published for the current source version.
    void apply_global_symbol_overlays(std::map<std::string, GeneratedGlobalSymbol>& symbols) const {
        for (auto& [symbol_id, symbol] : symbols) {
            std::optional<std::string> renamed_symbol;
            if (const auto rename = context_.source_state.global_renames.find(symbol_id);
                rename != context_.source_state.global_renames.end() &&
                global_name_override_matches(symbol.name, rename->second))
                renamed_symbol = rename->second.second;
            if (!renamed_symbol) {
                std::shared_lock symbol_names_lock{context_.source_state.symbol_names_mutex};
                if (const auto aliases = context_.source_state.global_symbol_aliases_by_canonical.find(symbol_id);
                    aliases != context_.source_state.global_symbol_aliases_by_canonical.end())
                    for (const auto& alias : aliases->second)
                        if (const auto rename = context_.source_state.global_renames.find(alias);
                            rename != context_.source_state.global_renames.end() &&
                            global_name_override_matches(symbol.name, rename->second)) {
                            renamed_symbol = rename->second.second;
                            break;
                        }
            }
            if (renamed_symbol)
                symbol.name = std::move(*renamed_symbol);
            std::optional<std::string> overridden_type;
            if (const auto type = context_.source_state.global_type_overrides.find(symbol_id);
                type != context_.source_state.global_type_overrides.end())
                overridden_type = type->second;
            if (!overridden_type) {
                std::shared_lock symbol_names_lock{context_.source_state.symbol_names_mutex};
                if (const auto aliases = context_.source_state.global_symbol_aliases_by_canonical.find(symbol_id);
                    aliases != context_.source_state.global_symbol_aliases_by_canonical.end())
                    for (const auto& alias : aliases->second)
                        if (const auto type = context_.source_state.global_type_overrides.find(alias);
                            type != context_.source_state.global_type_overrides.end()) {
                            overridden_type = type->second;
                            break;
                        }
            }
            if (overridden_type)
                symbol.type_id = std::move(*overridden_type);
            else if (symbol.type_id.empty())
                symbol.type_id = primitive_global_type_id(symbol.size);
        }
    }

    /// Collects stable global declarations already present in bounded artifacts and retains the merged inventory.
    /// @return Global declarations from process-local artifact handles and previously retained entries.
    [[nodiscard]] std::map<std::string, GeneratedGlobalSymbol> collect_generated_global_symbols() const {
        // The repository's artifact LRU is capped at 128 entries and 64 MiB, so source inventory recovery is
        // independent of the project's potentially much larger function list.
        return context_.source_state.repository.collect_cached_global_symbols();
    }

    /// Resolves a canonical typed global by its exact indexed project identity.
    /// @param query Pinned current query used for symbol and type lookup.
    /// @param symbol_id Stable ID selected by the source editor.
    /// @return Typed project declaration when present, or no value for artifact-only globals.
    [[nodiscard]] std::optional<GeneratedGlobalSymbol>
    project_global_symbol(const std::shared_ptr<const core::contracts::IProjectQuery>& query,
                          std::string_view symbol_id) const {
        const auto symbol = query ? query->symbol_by_identity(symbol_id) : std::nullopt;
        if (!symbol || (symbol->kind != core::SymbolKind::data && symbol->kind != core::SymbolKind::label) ||
            !symbol->address || symbol->name.empty())
            return std::nullopt;
        std::uint32_t size{};
        std::string type_id;
        if (symbol->data_type) {
            type_id = symbol->data_type->value();
            if (const auto type = query->data_type(type_id); type)
                size = type->size;
        }
        return GeneratedGlobalSymbol{
            symbol->id.value(),      symbol->name, std::move(type_id),    symbol->address->space.name(),
            symbol->address->offset, size,         symbol->namespace_name};
    }

    /// Maps an artifact identity to the canonical declaration identity selected for generated headers.
    /// @param symbol_id Exact project or artifact identity received by the RPC.
    /// @return Canonical project identity when this duplicate address/name was merged; otherwise the input ID.
    [[nodiscard]] std::string canonical_global_symbol_id(std::string_view symbol_id) const {
        std::shared_lock symbol_names_lock{context_.source_state.symbol_names_mutex};
        auto current = std::string{symbol_id};
        // The alias table is built from one pass over IDs and is normally one hop; the small cap also protects against
        // malformed cycles if an imported identity is reused by a later project revision.
        for (std::size_t depth{}; depth < 4U; ++depth) {
            const auto alias = context_.source_state.global_symbol_aliases.find(current);
            if (alias == context_.source_state.global_symbol_aliases.end() || alias->second == current)
                break;
            current = alias->second;
        }
        return current;
    }

    /// Resolves an address-backed artifact identity to the project symbol that owns its generated declaration.
    /// The fallback performs one indexed exact-address lookup when the imported file inventory was reused before the
    /// process-local alias table was populated; it never scans the symbol or function catalog.
    [[nodiscard]] std::string
    canonical_global_symbol_id(const std::shared_ptr<const core::contracts::IProjectQuery>& query,
                               std::string_view symbol_id) const {
        const auto known_alias = canonical_global_symbol_id(symbol_id);
        if (!query)
            return known_alias;
        if (known_alias != symbol_id) {
            const auto canonical_symbol = query->symbol_by_identity(known_alias);
            if (canonical_symbol &&
                (canonical_symbol->kind == core::SymbolKind::data || canonical_symbol->kind == core::SymbolKind::label))
                return known_alias;
        }
        const auto artifact_symbol = known_generated_global_symbol(query, symbol_id);
        std::string address_space;
        std::uint64_t address_offset{};
        if (artifact_symbol && !artifact_symbol->space.empty() && !artifact_symbol->name.empty()) {
            address_space = artifact_symbol->space;
            address_offset = artifact_symbol->address;
        } else {
            // Generated address identities can outlive the bounded artifact cache. Recover their canonical symbol
            // from the exact SQLite address index so moving a global file does not make its editor identity stale.
            constexpr std::string_view identity_prefix{"global."};
            const auto address_marker = symbol_id.rfind(".0x");
            if (!symbol_id.starts_with(identity_prefix) || address_marker == std::string_view::npos ||
                address_marker <= identity_prefix.size() || address_marker + 3U >= symbol_id.size())
                return known_alias;
            address_space =
                std::string{symbol_id.substr(identity_prefix.size(), address_marker - identity_prefix.size())};
            const auto hexadecimal = symbol_id.substr(address_marker + 3U);
            const auto [end, error] =
                std::from_chars(hexadecimal.data(), hexadecimal.data() + hexadecimal.size(), address_offset, 16);
            if (address_space.empty() || error != std::errc{} || end != hexadecimal.data() + hexadecimal.size())
                return known_alias;
        }
        const core::Address address{core::AddressSpaceId{address_space}, address_offset};
        const std::array<core::AddressRange, 1U> range{core::AddressRange{address, address}};
        std::optional<core::Symbol> selected;
        for (const auto kind : {core::SymbolKind::data, core::SymbolKind::label}) {
            const auto related = query->symbols_of_kind_in_address_ranges(kind, range);
            if (!related)
                throw RpcError{-32001, "Unable to resolve address-backed global identity: " + related.error().message};
            for (const auto& candidate : *related) {
                if (!candidate.address || candidate.address->space.name() != address_space ||
                    candidate.address->offset != address_offset ||
                    (artifact_symbol && (candidate.name != artifact_symbol->name ||
                                         candidate.namespace_name != artifact_symbol->namespace_name)) ||
                    candidate.id.value() == symbol_id)
                    continue;
                const auto better = [&] {
                    if (!selected)
                        return true;
                    const auto candidate_rank =
                        std::tuple{candidate.data_type.has_value(), candidate.primary, candidate.source_priority};
                    const auto selected_rank =
                        std::tuple{selected->data_type.has_value(), selected->primary, selected->source_priority};
                    return candidate_rank > selected_rank ||
                           (candidate_rank == selected_rank && candidate.id.value() < selected->id.value());
                };
                if (better())
                    selected = candidate;
            }
        }
        if (!selected || selected->address->space.name() != address_space)
            return known_alias;

        const auto selected_owner =
            query->generated_source_file_for_member(core::GeneratedSourceEntityKind::global, selected->id.value(),
                                                    core::GeneratedSourceEntityRole::declaration);
        if (!selected_owner)
            throw RpcError{-32001,
                           "Unable to resolve the project global's generated file: " + selected_owner.error().message};
        if (!selected_owner->has_value())
            return known_alias;

        const auto canonical = selected->id.value();
        {
            std::unique_lock symbol_names_lock{context_.source_state.symbol_names_mutex};
            context_.source_state.global_symbol_aliases.insert_or_assign(std::string{symbol_id}, canonical);
            auto& aliases = context_.source_state.global_symbol_aliases_by_canonical[canonical];
            if (std::ranges::find(aliases, symbol_id) == aliases.end())
                aliases.emplace_back(symbol_id);
        }
        return canonical;
    }

    /// Finds the member identity that actually owns one generated global declaration.
    /// Older imported layouts can retain an address identity while newer symbol resolution prefers a canonical
    /// project ID, so check the requested identity before following its alias.
    [[nodiscard]] std::optional<core::GeneratedSourceFile>
    generated_global_file_owner(const std::shared_ptr<const core::contracts::IProjectQuery>& query,
                                std::string_view requested_id, std::string_view canonical_id,
                                std::string& owner_member_id) const {
        owner_member_id = std::string{requested_id};
        if (!query)
            return std::nullopt;
        const auto requested = query->generated_source_file_for_member(
            core::GeneratedSourceEntityKind::global, requested_id, core::GeneratedSourceEntityRole::declaration);
        if (!requested)
            throw RpcError{-32001, "Unable to resolve global file assignment: " + requested.error().message};
        if (requested->has_value())
            return requested->value();
        if (canonical_id == requested_id)
            return std::nullopt;
        const auto canonical = query->generated_source_file_for_member(
            core::GeneratedSourceEntityKind::global, canonical_id, core::GeneratedSourceEntityRole::declaration);
        if (!canonical)
            throw RpcError{-32001, "Unable to resolve canonical global file assignment: " + canonical.error().message};
        if (!canonical->has_value())
            return std::nullopt;
        owner_member_id = std::string{canonical_id};
        return canonical->value();
    }

    /// Resolves a generated global's header from its function-local name/address provenance.
    /// This avoids recovering the same synthetic global by reading up to 32 durable owner artifacts per identity.
    [[nodiscard]] std::optional<std::string>
    generated_global_file_path(const std::shared_ptr<const core::contracts::IProjectQuery>& query,
                               const GeneratedGlobalSymbol& global) const {
        if (!query)
            return std::nullopt;
        const auto lookup_owner = [&](std::string_view identity) -> std::optional<std::string> {
            const auto owner = query->generated_source_file_for_member(
                core::GeneratedSourceEntityKind::global, identity, core::GeneratedSourceEntityRole::declaration);
            if (!owner)
                throw RpcError{-32001, "Unable to resolve generated global file assignment: " + owner.error().message};
            return owner->has_value() ? std::optional<std::string>{owner->value().relative_path} : std::nullopt;
        };
        if (const auto requested_owner = lookup_owner(global.id); requested_owner)
            return requested_owner;

        const auto known_alias = canonical_global_symbol_id(global.id);
        if (known_alias != global.id) {
            const auto canonical_symbol = query->symbol_by_identity(known_alias);
            if (canonical_symbol &&
                (canonical_symbol->kind == core::SymbolKind::data || canonical_symbol->kind == core::SymbolKind::label))
                if (const auto canonical_owner = lookup_owner(known_alias); canonical_owner)
                    return canonical_owner;
        }
        if (global.space.empty() || global.name.empty())
            return std::nullopt;

        const core::Address address{core::AddressSpaceId{global.space}, global.address};
        const std::array<core::AddressRange, 1U> range{core::AddressRange{address, address}};
        std::optional<core::Symbol> selected;
        for (const auto kind : {core::SymbolKind::data, core::SymbolKind::label}) {
            const auto related = query->symbols_of_kind_in_address_ranges(kind, range);
            if (!related)
                throw RpcError{-32001, "Unable to resolve generated global address aliases: " + related.error().message};
            for (const auto& candidate : *related) {
                if (!candidate.address || candidate.address->space.name() != global.space ||
                    candidate.address->offset != global.address || candidate.name != global.name ||
                    candidate.namespace_name != global.namespace_name || candidate.id.value() == global.id)
                    continue;
                const auto better = [&] {
                    if (!selected)
                        return true;
                    const auto candidate_rank =
                        std::tuple{candidate.data_type.has_value(), candidate.primary, candidate.source_priority};
                    const auto selected_rank =
                        std::tuple{selected->data_type.has_value(), selected->primary, selected->source_priority};
                    return candidate_rank > selected_rank ||
                           (candidate_rank == selected_rank && candidate.id.value() < selected->id.value());
                };
                if (better())
                    selected = candidate;
            }
        }
        if (!selected)
            return std::nullopt;
        const auto canonical_owner = lookup_owner(selected->id.value());
        if (!canonical_owner)
            return std::nullopt;

        {
            std::unique_lock symbol_names_lock{context_.source_state.symbol_names_mutex};
            if (const auto current = context_.source_state.global_symbol_aliases.find(global.id);
                current != context_.source_state.global_symbol_aliases.end() && current->second != selected->id.value()) {
                if (const auto reverse = context_.source_state.global_symbol_aliases_by_canonical.find(current->second);
                    reverse != context_.source_state.global_symbol_aliases_by_canonical.end()) {
                    std::erase(reverse->second, global.id);
                    if (reverse->second.empty())
                        context_.source_state.global_symbol_aliases_by_canonical.erase(reverse);
                }
            }
            context_.source_state.global_symbol_aliases.insert_or_assign(global.id, selected->id.value());
            auto& aliases = context_.source_state.global_symbol_aliases_by_canonical[selected->id.value()];
            if (std::ranges::find(aliases, global.id) == aliases.end())
                aliases.emplace_back(global.id);
        }
        return canonical_owner;
    }

    /// Resolves one global from its direct project identity, bounded inventories, or a related durable artifact.
    /// @param query Pinned project view used for exact symbol identity lookup.
    /// @param symbol_id Selected global identity, including artifact-only address IDs.
    /// @return The selected global descriptor when available.
    [[nodiscard]] std::optional<GeneratedGlobalSymbol>
    known_generated_global_symbol(const std::shared_ptr<const core::contracts::IProjectQuery>& query,
                                  std::string_view symbol_id) const {
        if (auto symbol = project_global_symbol(query, symbol_id))
            return symbol;
        if (const auto retained = context_.source_state.repository.generated_global_symbols())
            if (const auto found = retained->symbols.find(std::string{symbol_id}); found != retained->symbols.end())
                return found->second;
        if (auto cached = context_.source_state.repository.find_cached_global_symbol(symbol_id))
            return cached;
        const std::array<std::string, 1U> selected_ids{std::string{symbol_id}};
        const auto recovered = recover_global_symbols_from_durable_artifacts(query, selected_ids);
        if (const auto found = recovered.find(std::string{symbol_id}); found != recovered.end())
            return found->second;
        return std::nullopt;
    }

    /// Recovers artifact-only global descriptors from the indexed functions that reference them.
    /// The function artifact LRU is intentionally bounded and may evict a descriptor while its file membership is
    /// durable. This fallback uses the reverse global-dependency index and reads only a small bounded number of
    /// directly related durable artifacts; it never walks the project function inventory.
    [[nodiscard]] std::map<std::string, GeneratedGlobalSymbol>
    recover_global_symbols_from_durable_artifacts(const std::shared_ptr<const core::contracts::IProjectQuery>& query,
                                                  std::span<const std::string> symbol_ids) const {
        std::map<std::string, GeneratedGlobalSymbol> recovered;
        if (!query || !context_.project_state.facade || symbol_ids.empty())
            return recovered;

        constexpr std::uint32_t dependency_page_size{16U};
        constexpr std::size_t maximum_owner_artifact_reads{32U};
        std::size_t owner_artifact_reads{};

        const auto parse_global = [](const JsonValue& value) -> std::optional<GeneratedGlobalSymbol> {
            if (!value.is_object())
                return std::nullopt;
            const auto* id = value.find("id");
            const auto* name = value.find("name");
            const auto* type_id = value.find("typeId");
            const auto* space = value.find("space");
            const auto* address_value = value.find("address");
            const auto* size_value = value.find("size");
            if (id == nullptr || !id->is_string() || id->string().empty() || name == nullptr || !name->is_string() ||
                name->string().empty() || type_id == nullptr || !type_id->is_string() || space == nullptr ||
                !space->is_string() || space->string().empty() || address_value == nullptr ||
                !address_value->is_string() || size_value == nullptr || !size_value->is_integer() ||
                size_value->integer() < 0 ||
                static_cast<std::uint64_t>(size_value->integer()) > std::numeric_limits<std::uint32_t>::max())
                return std::nullopt;
            std::uint64_t address{};
            const auto& address_text = address_value->string();
            const auto [end, error] =
                std::from_chars(address_text.data(), address_text.data() + address_text.size(), address);
            if (error != std::errc{} || end != address_text.data() + address_text.size())
                return std::nullopt;
            std::string namespace_name;
            if (const auto* namespace_value = value.find("namespaceName");
                namespace_value != nullptr && namespace_value->is_string())
                namespace_name = namespace_value->string();
            return GeneratedGlobalSymbol{id->string(),
                                         name->string(),
                                         type_id->string(),
                                         space->string(),
                                         address,
                                         static_cast<std::uint32_t>(size_value->integer()),
                                         std::move(namespace_name)};
        };

        for (const auto& symbol_id : symbol_ids) {
            if (recovered.contains(symbol_id) || !symbol_id.starts_with("global."))
                continue;
            const auto address_marker = symbol_id.rfind(".0x");
            if (address_marker == std::string::npos || address_marker <= std::string_view{"global."}.size())
                continue;
            auto after_function_id = std::optional<std::string>{};
            do {
                const auto page = context_.project_state.facade->dependent_functions(
                    {decompilation_index::DependencyEntityKind::global_symbol, symbol_id, {}},
                    after_function_id.value_or(std::string{}), dependency_page_size);
                if (!page)
                    throw RpcError{-32001, "Unable to recover an evicted generated global from indexed users: " +
                                               page.error().message};
                // The reverse index is a candidate locator here, not the authority for the declaration. An older
                // page may still name a function whose durable artifact has the current input fingerprint; verify
                // the exact global identity in that artifact below before accepting its descriptor.
                for (const auto& function_id : page->function_identities) {
                    if (owner_artifact_reads >= maximum_owner_artifact_reads)
                        return recovered;
                    ++owner_artifact_reads;
                    const auto durable = context_.project_state.facade->durable_artifact(function_id);
                    if (!durable)
                        throw RpcError{-32001, "Unable to read a durable generated-global owner artifact: " +
                                                   durable.error().message};
                    if (!durable->has_value())
                        continue;
                    JsonValue envelope;
                    try {
                        envelope = JsonValue::parse(durable->value().artifact_json);
                    } catch (const std::exception&) {
                        throw RpcError{-32001, "A durable generated-global owner artifact is malformed."};
                    }
                    const auto* presentation = envelope.find("rpcArtifact");
                    const auto* globals =
                        presentation != nullptr && presentation->is_object() ? presentation->find("globals") : nullptr;
                    if (globals == nullptr || !globals->is_array())
                        continue;
                    for (const auto& value : globals->array())
                        if (const auto global = parse_global(value); global)
                            recovered.try_emplace(global->id, *global);
                    if (recovered.contains(symbol_id))
                        break;
                }
                if (recovered.contains(symbol_id))
                    break;
                after_function_id = page->next_cursor;
            } while (after_function_id.has_value());
        }
        return recovered;
    }

    /// Resolves a bounded set of generated-global IDs from current project symbols.
    /// Synthetic `global.<space>.0x<address>` identities are matched through the indexed address lookup when the
    /// canonical project symbol has a different ID. Only selected members and their type sizes are hydrated.
    /// @param query Pinned current query used for identity, address, and type-size lookups.
    /// @param symbol_ids IDs missing from the process-local generated-global cache.
    /// @return Resolvable source declarations keyed by the requested generated-global identity.
    [[nodiscard]] std::map<std::string, GeneratedGlobalSymbol>
    project_global_symbols_by_identity(const std::shared_ptr<const core::contracts::IProjectQuery>& query,
                                       std::span<const std::string> symbol_ids) const {
        if (!query)
            throw RpcError{-32001, "Unable to resolve generated globals without a pinned project query."};
        if (symbol_ids.size() > core::contracts::maximum_project_model_symbol_descriptor_lookup_count)
            throw RpcError{-32602, "Generated-global identity recovery exceeds its bounded lookup size."};

        std::map<std::string, core::Symbol, std::less<>> selected_symbols;
        if (!symbol_ids.empty()) {
            const auto direct = query->symbols_by_identity_checked(symbol_ids);
            if (!direct)
                throw RpcError{-32001,
                               "Unable to resolve generated globals by stable identity: " + direct.error().message};
            for (const auto& symbol : *direct)
                if ((symbol.kind == core::SymbolKind::data || symbol.kind == core::SymbolKind::label) &&
                    symbol.address && !symbol.name.empty())
                    selected_symbols.insert_or_assign(symbol.id.value(), symbol);
        }

        struct SyntheticAddress final {
            std::string space;
            std::uint64_t offset{};
        };
        std::map<std::pair<std::string, std::uint64_t>, std::vector<std::string>> synthetic_ids_by_address;
        for (const auto& symbol_id : symbol_ids) {
            if (selected_symbols.contains(symbol_id) || !symbol_id.starts_with("global."))
                continue;
            const auto address_marker = symbol_id.rfind(".0x");
            if (address_marker == std::string::npos || address_marker <= std::string_view{"global."}.size() ||
                address_marker + 3U >= symbol_id.size())
                continue;
            const auto address_text = std::string_view{symbol_id}.substr(address_marker + 3U);
            std::uint64_t address{};
            const auto [end, error] =
                std::from_chars(address_text.data(), address_text.data() + address_text.size(), address, 16);
            if (error != std::errc{} || end != address_text.data() + address_text.size())
                continue;
            auto space = symbol_id.substr(std::string_view{"global."}.size(),
                                          address_marker - std::string_view{"global."}.size());
            if (space.empty())
                continue;
            synthetic_ids_by_address[{std::move(space), address}].push_back(symbol_id);
        }

        if (!synthetic_ids_by_address.empty()) {
            std::vector<core::AddressRange> ranges;
            ranges.reserve(synthetic_ids_by_address.size());
            for (const auto& [key, ids] : synthetic_ids_by_address) {
                static_cast<void>(ids);
                const core::Address address{core::AddressSpaceId{key.first}, key.second};
                ranges.emplace_back(address, address);
            }
            constexpr std::size_t address_lookup_batch_size =
                core::contracts::maximum_project_model_symbol_address_ranges;
            for (const auto kind : {core::SymbolKind::data, core::SymbolKind::label}) {
                for (std::size_t offset{}; offset < ranges.size(); offset += address_lookup_batch_size) {
                    const auto count = std::min(address_lookup_batch_size, ranges.size() - offset);
                    const auto by_address = query->symbols_of_kind_in_address_ranges(
                        kind, std::span<const core::AddressRange>{ranges}.subspan(offset, count));
                    if (!by_address)
                        throw RpcError{-32001,
                                       "Unable to resolve generated globals by address: " + by_address.error().message};
                    for (const auto& symbol : *by_address) {
                        if ((symbol.kind != core::SymbolKind::data && symbol.kind != core::SymbolKind::label) ||
                            !symbol.address || symbol.name.empty())
                            continue;
                        const auto ids =
                            synthetic_ids_by_address.find({symbol.address->space.name(), symbol.address->offset});
                        if (ids == synthetic_ids_by_address.end())
                            continue;
                        for (const auto& synthetic_id : ids->second) {
                            auto [current, inserted] = selected_symbols.try_emplace(synthetic_id, symbol);
                            const bool prefer_data =
                                symbol.kind == core::SymbolKind::data && current->second.kind != core::SymbolKind::data;
                            const bool prefer_primary_same_kind =
                                symbol.kind == current->second.kind && symbol.primary && !current->second.primary;
                            if (!inserted && (prefer_data || prefer_primary_same_kind))
                                current->second = symbol;
                        }
                    }
                }
            }
        }

        std::vector<std::string> type_ids;
        std::unordered_set<std::string> unique_type_ids;
        for (const auto& [id, symbol] : selected_symbols) {
            static_cast<void>(id);
            if (symbol.data_type && unique_type_ids.emplace(symbol.data_type->value()).second)
                type_ids.push_back(symbol.data_type->value());
        }
        std::unordered_map<std::string, std::uint64_t> type_sizes;
        constexpr auto type_size_batch_size = core::contracts::maximum_project_model_type_size_lookup_count;
        for (std::size_t offset{}; offset < type_ids.size(); offset += type_size_batch_size) {
            const auto count = std::min(type_size_batch_size, type_ids.size() - offset);
            const auto sizes =
                query->data_type_sizes_checked(std::span<const std::string>{type_ids}.subspan(offset, count));
            if (!sizes)
                throw RpcError{-32001, "Unable to resolve generated-global type sizes: " + sizes.error().message};
            for (const auto& size : *sizes)
                type_sizes.insert_or_assign(size.type_id, size.size);
        }

        std::map<std::string, GeneratedGlobalSymbol> result;
        for (const auto& [requested_id, symbol] : selected_symbols) {
            std::string type_id;
            std::uint32_t size{};
            if (symbol.data_type) {
                type_id = symbol.data_type->value();
                if (const auto found = type_sizes.find(type_id); found != type_sizes.end())
                    size = static_cast<std::uint32_t>(
                        std::min<std::uint64_t>(found->second, std::numeric_limits<std::uint32_t>::max()));
            }
            result.emplace(requested_id, GeneratedGlobalSymbol{requested_id, symbol.name, std::move(type_id),
                                                               symbol.address->space.name(), symbol.address->offset,
                                                               size, symbol.namespace_name});
        }
        std::vector<std::string> unresolved_synthetic_ids;
        unresolved_synthetic_ids.reserve(symbol_ids.size());
        for (const auto& symbol_id : symbol_ids)
            if (!result.contains(symbol_id) && symbol_id.starts_with("global."))
                unresolved_synthetic_ids.push_back(symbol_id);
        const auto artifact_globals = recover_global_symbols_from_durable_artifacts(query, unresolved_synthetic_ids);
        for (const auto& [id, symbol] : artifact_globals)
            result.try_emplace(id, symbol);
        return result;
    }

    /// Converts a half-open source range into the wire representation shared by
    /// the extension host and WebView.
    /// @param start_line Zero-based starting line of the source range.
    /// @param start_character Zero-based starting character within the source line.
    /// @param end_line Zero-based ending line of the source range.
    /// @param end_character Zero-based ending character within the source line.
    [[nodiscard]] static JsonValue source_range(std::uint32_t start_line, std::uint32_t start_character,
                                                std::uint32_t end_line, std::uint32_t end_character) {
        return object({{"startLine", static_cast<std::int64_t>(start_line)},
                       {"startCharacter", static_cast<std::int64_t>(start_character)},
                       {"endLine", static_cast<std::int64_t>(end_line)},
                       {"endCharacter", static_cast<std::int64_t>(end_character)}});
    }

    /// Renders editable function and parameter documentation as stable single-line C++ comments.
    /// @param signature Function signature to assign or inspect.
    [[nodiscard]] static std::string function_comment_text(const core::FunctionSignature& signature) {
        /// Replaces source line breaks so one model comment always occupies one generated line.
        const auto single_line = [](std::string_view value) {
            std::string result{value};
            for (auto& character : result)
                if (character == '\r' || character == '\n')
                    character = ' ';
            return result;
        };
        std::string result;
        if (!signature.comment.empty())
            result += "// Function comment: " + single_line(signature.comment) + "\n";
        for (const auto& parameter : signature.parameters)
            if (!parameter.comment.empty())
                result += "// Parameter comment (" + parameter.name + "): " + single_line(parameter.comment) + "\n";
        return result;
    }

    /// Delegates function declaration ranges to the materialization service and adapts its typed entries to the
    /// established RPC map JSON. The only project records gathered here are the signature's distinct types and the
    /// pointer/array element chain needed to render those exact tokens.
    void append_function_declaration_source_map_entries(
        JsonValue::Array& entries, const core::FunctionSnapshot& function,
        const std::optional<core::FunctionSignature>& signature, std::string_view source_text, std::size_t search_start,
        std::shared_ptr<const core::contracts::IProjectQuery> query, std::string relative_path,
        const core::FunctionSignature* comment_signature = nullptr, bool include_prototype = true,
        bool include_comments = true,
        const source::GeneratedSourceTextContext* source_text_context = nullptr) const {
        std::vector<core::DataTypeDescriptor> types;
        constexpr std::size_t maximum_signature_type_closure{4096U};
        constexpr std::size_t query_batch_size{400U};
        if (signature && query) {
            std::vector<std::string> pending_type_ids;
            std::unordered_set<std::string> requested_type_ids;
            const auto enqueue_type = [&](std::string_view type_id) {
                if (type_id.empty() || !requested_type_ids.emplace(type_id).second)
                    return;
                if (requested_type_ids.size() > maximum_signature_type_closure)
                    throw RpcError{-32001, "Function signature type closure exceeds the source-map budget"};
                pending_type_ids.emplace_back(type_id);
            };
            enqueue_type(signature->return_type.value());
            for (const auto& parameter : signature->parameters)
                enqueue_type(parameter.type.value());

            types.reserve(std::min(pending_type_ids.size() * 2U, maximum_signature_type_closure));
            for (std::size_t cursor{}; cursor < pending_type_ids.size();) {
                const auto count = std::min(query_batch_size, pending_type_ids.size() - cursor);
                const auto batch = std::span<const std::string>{pending_type_ids}.subspan(cursor, count);
                auto selected = query->data_types_by_identity_checked(batch);
                if (!selected)
                    throw RpcError{-32001,
                                   "Unable to load function signature source-map types: " + selected.error().message};
                for (auto& type : *selected) {
                    if ((type.kind == core::DataTypeKind::pointer || type.kind == core::DataTypeKind::array) &&
                        !type.element_type.empty())
                        enqueue_type(type.element_type);
                    types.push_back(std::move(type));
                }
                cursor += count;
            }
        }

        std::ranges::replace(relative_path, '\\', '/');
        if (relative_path.starts_with("recode/"))
            relative_path.erase(0U, std::string_view{"recode/"}.size());
        const std::filesystem::path source_path{relative_path};
        if (source_path.is_absolute()) {
            std::error_code relative_error;
            const auto generated_root = std::filesystem::path{context_.project_state.descriptor.rootPath} / "recode";
            relative_path = std::filesystem::relative(source_path, generated_root, relative_error).generic_string();
            if (relative_error)
                relative_path.clear();
        }
        if (relative_path.empty() || relative_path.front() == '/' || relative_path.find(':') != std::string::npos ||
            relative_path.find("../") != std::string::npos || relative_path == "..")
            relative_path = "functions/recovered_source.cpp";

        auto file_id = function.key.entity.value() + ".source-map";
        if (query) {
            const auto selected_file = query->generated_source_file_by_path(relative_path);
            if (!selected_file)
                throw RpcError{-32001, "Unable to resolve generated source-map file identity: " +
                                           selected_file.error().message};
            if (selected_file->has_value())
                file_id = selected_file->value().id;
        }
        core::SourceMaterializationSourceMapContext map_context{
            .file_id = std::move(file_id),
            .relative_path = std::move(relative_path),
            .file_generation = source_version(),
        };
        if (source_text_context != nullptr) {
            map_context.source_type_name = source_text_context->source_type_name;
            map_context.source_namespace_name = source_text_context->source_namespace_name;
        }
        const auto typed_entries = context_.materialization_service->map_function_declaration(
            core::SourceMaterializationFunctionDeclarationMapRequest{
                .source = source_text,
                .function = std::addressof(function),
                .signature = std::addressof(signature),
                .types = types,
                .context = std::move(map_context),
                .search_start = search_start,
                .comment_signature = comment_signature,
                .include_prototype = include_prototype,
                .include_comments = include_comments,
            });
        if (!typed_entries)
            throw RpcError{-32001, "Source-map service failed: " + typed_entries.error().message};

        for (const auto& entry : *typed_entries) {
            std::string entity_type;
            switch (entry.entity_kind) {
                case core::SourceMaterializationEntityKind::function:
                    entity_type = "function";
                    break;
                case core::SourceMaterializationEntityKind::function_parameter:
                    entity_type = "parameter";
                    break;
                case core::SourceMaterializationEntityKind::local:
                    entity_type = "local";
                    break;
                case core::SourceMaterializationEntityKind::data_type:
                    entity_type = "type";
                    break;
                case core::SourceMaterializationEntityKind::field:
                    entity_type = "field";
                    break;
                case core::SourceMaterializationEntityKind::enum_value:
                    entity_type = "enum-value";
                    break;
                case core::SourceMaterializationEntityKind::type_parameter:
                    entity_type = "type-parameter";
                    break;
                case core::SourceMaterializationEntityKind::global:
                    entity_type = "global";
                    break;
                case core::SourceMaterializationEntityKind::name_space:
                    entity_type = "namespace";
                    break;
            }
            JsonValue::Object mapped{
                {"range", source_range(entry.start_line, entry.start_column, entry.end_line, entry.end_column)},
                {"entityType", std::move(entity_type)},
                {"entityId", entry.entity_id},
                {"name", entry.name}};
            if (!entry.referenced_type_id.empty())
                mapped.emplace("typeId", entry.referenced_type_id);
            if (!entry.owner_id.empty() && entry.entity_kind != core::SourceMaterializationEntityKind::function)
                mapped.emplace("ownerTypeId", entry.owner_id);
            if (!entry.related_entity_id.empty())
                mapped.emplace("fieldId", entry.related_entity_id);
            if (!entry.edit_target.empty())
                mapped.emplace("editTarget", entry.edit_target);
            if (entry.numeric_value && entry.edit_target == "value")
                mapped.emplace("value", std::to_string(*entry.numeric_value));
            if (entry.numeric_value && entry.edit_target == "bit-size")
                mapped.emplace("bitSize", *entry.numeric_value);
            if (!entry.comment_value.empty() || entry.edit_target == "comment")
                mapped.emplace("comment", entry.comment_value);
            entries.emplace_back(std::move(mapped));
        }
    }

    /// Replaces identifier tokens without changing strings or longer names.
    /// @param source Source text to inspect or transform.
    /// @param old_name Current name to replace.
    /// @param new_name Replacement name to assign.
    [[nodiscard]] static std::string replace_identifier(std::string source, std::string_view old_name,
                                                        std::string_view new_name) {
        if (old_name.empty() || old_name == new_name)
            return source;
        std::size_t cursor = 0;
        while ((cursor = source.find(old_name, cursor)) != std::string::npos) {
            const auto is_identifier = [](char character) {
                return std::isalnum(static_cast<unsigned char>(character)) || character == '_';
            };
            const bool left_boundary = cursor == 0 || !is_identifier(source[cursor - 1]);
            const auto end = cursor + old_name.size();
            const bool right_boundary = end == source.size() || !is_identifier(source[end]);
            if (left_boundary && right_boundary) {
                source.replace(cursor, old_name.size(), new_name);
                cursor += new_name.size();
            } else {
                cursor = end;
            }
        }
        return source;
    }

    /// Returns the cache key for a complete debugger and navigation presentation.
    /// @param function Function identity or snapshot to process.
    [[nodiscard]] std::string source_artifact_cache_key(const core::FunctionSnapshot& function) const {
        return function.key.entity.value() + ":source:complete";
    }

    /// Returns the lightweight cache key for generated C source and ABI data without debugger-only graph DTOs.
    /// @param function Function identity or snapshot to process.
    [[nodiscard]] std::string source_text_artifact_cache_key(const core::FunctionSnapshot& function) const {
        return function.key.entity.value() + ":source";
    }

    /// Reports whether either source-only text or a complete source presentation is cached for one function.
    /// @param function Function identity or snapshot to process.
    [[nodiscard]] bool has_cached_function_source_artifact(const core::FunctionSnapshot& function) const {
        return context_.source_state.repository.contains_artifact(source_text_artifact_cache_key(function)) ||
               context_.source_state.repository.contains_artifact(source_artifact_cache_key(function));
    }

    /// Finds the closest earlier comparison instruction for a conditional branch at one address.
    /// The lookup borrows query indexes protected by the backend request lock and returns a wire-formatted address.
    /// @param function Function identity or snapshot to process.
    /// @param address Address of the instruction whose preceding branch is inspected.
    [[nodiscard]] std::optional<std::string>
    preceding_branch_condition_address(const core::FunctionSnapshot& function, std::uint64_t address,
                                       std::span<const core::Instruction> function_instructions) const {
        const core::Address branch_address{function.key.entry.space, address};
        const auto current = std::ranges::lower_bound(
            function_instructions, branch_address, std::ranges::less{},
            [](const core::Instruction& instruction) -> const core::Address& { return instruction.key.address; });
        if (current == function_instructions.end() || current->key.address != branch_address)
            return std::nullopt;
        const auto& branch = *current;
        if (!branch.mnemonic.starts_with("J") && !branch.mnemonic.starts_with("B"))
            return std::nullopt;
        std::optional<std::size_t> previous;
        const auto instruction_indices = core::instruction_indices_in_function(function, function_instructions);
        for (const auto instruction_index : instruction_indices) {
            const auto& candidate = function_instructions[instruction_index];
            if (candidate.key.address.offset < address &&
                (candidate.mnemonic == "CMP" || candidate.mnemonic == "TEST" || candidate.mnemonic == "TST") &&
                (!previous || candidate.key.address.offset > function_instructions[*previous].key.address.offset))
                previous = instruction_index;
        }
        if (!previous)
            return std::nullopt;
        return context_.address_string(function_instructions[*previous].key.address);
    }

    /// Resolves one function artifact against its durable native generation before applying the process-local cache.
    /// Clean reads treat SQLite as authoritative so another backend process cannot make an LRU hit override a newer
    /// task generation; process-local overlays still use their explicitly scoped presentation cache.
    /// @param cache_hit Optionally receives whether this lookup returned an existing artifact.
    /// @param function Function identity or snapshot to process.
    /// @param supplied_decompilation Optional precomputed decompilation to reuse for source generation.
    /// @param project_query Optional caller query reused by nested source metadata reads.
    /// @param supplied_function_instructions Optional bounded function-body rows already owned by report generation.
    /// @param supplied_durable_envelope Optional envelope owned by the current queue lease; using it avoids waiting
    /// for the same task to finish before its publisher can write the source output.
    /// @param queue_missing_when_unavailable Whether a cache/durable miss should admit asynchronous native work.
    /// @return Cached or rebuilt presentation for an existing native result; throws a pending RPC diagnostic after
    /// queueing required native work, or returns an empty handle when queueing is disabled and no artifact exists.
    [[nodiscard]] source::GeneratedArtifactHandle
    generated_function_artifact(const core::FunctionSnapshot& function,
                                const core::Decompilation* supplied_decompilation = nullptr,
                                bool* cache_hit = nullptr,
                                std::shared_ptr<const core::contracts::IProjectQuery> project_query = {},
                                const JsonValue* supplied_durable_envelope = nullptr,
                                bool queue_missing_when_unavailable = true,
                                bool force_rebuild_from_durable_input = false,
                                source::GeneratedFunctionArtifactBuildMode build_mode =
                                    source::GeneratedFunctionArtifactBuildMode::complete,
                                std::span<const core::Instruction> supplied_function_instructions = {}) const {
        if (cache_hit != nullptr)
            *cache_hit = false;
        auto cache_key = build_mode == source::GeneratedFunctionArtifactBuildMode::source_text
                             ? source_text_artifact_cache_key(function)
                             : source_artifact_cache_key(function);
        if (!context_.project_state.facade)
            throw RpcError{-32001, "No project is open"};
        const auto function_id = function.key.entity.value();
        telemetry::Span artifact_span{"source.function.artifact", telemetry::current_operation_id(),
                                      telemetry::SpanKind::internal, "source"};
        artifact_span.attribute("recode.source.function.artifact_build_mode",
                                build_mode == source::GeneratedFunctionArtifactBuildMode::source_text ? "source_text"
                                                                                                      : "complete");
        // Process-local edits can change the presentation without changing the durable native generation. They must
        // be applied while reconstructing a missing file pair from saved builder provenance.
        const bool has_process_local_overlays = has_process_local_source_overlays(function_id);
        // Durable RPC presentations do not include session-only symbol spelling. Scope these checks to the requested
        // function so one edit does not force unrelated functions to rebuild from native decompilation.
        if (has_process_local_overlays && supplied_durable_envelope == nullptr && !force_rebuild_from_durable_input) {
            // The overlay map is process-local input and the canonical sidecar cannot validate this presentation.
            if (const auto cached = context_.source_state.repository.find_artifact(cache_key)) {
                if (cache_hit != nullptr)
                    *cache_hit = true;
                return cached;
            }
        }
        const auto source_generation_id = active_source_artifact_cache_generation_id_;
        const bool generation_scoped_source_text_cache =
            build_mode == source::GeneratedFunctionArtifactBuildMode::source_text && source_generation_id != 0U &&
            !has_process_local_overlays && supplied_durable_envelope == nullptr && !force_rebuild_from_durable_input;
        std::unique_lock<std::mutex> source_generation_cache_lock;
        if (generation_scoped_source_text_cache) {
            source_generation_cache_lock =
                std::unique_lock<std::mutex>{source_artifact_cache_generation_mutex(function_id)};
            cache_key += ":source-run:" + std::to_string(source_generation_id);
            if (const auto cached = context_.source_state.repository.find_artifact(cache_key)) {
                artifact_span.attribute("recode.source.function.artifact_cache_generation_id",
                                        static_cast<std::int64_t>(source_generation_id));
                artifact_span.attribute("recode.source.function.source_run_cache_hit", true);
                artifact_span.attribute("recode.source.function.artifact_source_bytes",
                                        static_cast<std::int64_t>(cached->source.size()));
                artifact_span.result("source_run_cache_hit");
                if (cache_hit != nullptr)
                    *cache_hit = true;
                return cached;
            }
            artifact_span.attribute("recode.source.function.artifact_cache_generation_id",
                                    static_cast<std::int64_t>(source_generation_id));
            artifact_span.attribute("recode.source.function.source_run_cache_hit", false);
        }
        std::optional<JsonValue> durable_envelope;
        std::optional<core::FunctionSignature> durable_inferred_signature;
        bool existing_artifact_needs_upgrade{};
        if (supplied_durable_envelope != nullptr) {
            // A queue publisher already owns the generation-fenced artifact even if SQLite has not exposed its row yet.
            durable_envelope = *supplied_durable_envelope;
        } else {
            // Rebuildable presentation data is part of the durable artifact envelope. Load it even when session
            // overlays are active so they can be rendered over native provenance without a second decompiler run.
            telemetry::Span durable_read_span{"source.function.durable_artifact_read", telemetry::current_operation_id(),
                                              telemetry::SpanKind::internal, "source"};
            const auto durable = context_.project_state.facade->durable_artifact(function.key.entity.value());
            if (!durable)
                throw RpcError{-32000, durable.error().message};
            durable_read_span.attribute("recode.source.function.durable_artifact_found",
                                        durable->has_value());
            if (durable->has_value()) {
                durable_read_span.attribute("recode.source.function.durable_artifact_bytes",
                                            static_cast<std::int64_t>(durable->value().artifact_json.size()));
            }
            durable_read_span.result(durable->has_value() ? "durable_artifact_loaded" : "no_durable_artifact");
            durable_read_span.end();
            // Source-only file rendering uses the durable native generation as its cache generation. Headers and
            // implementations for the same function can then reuse one bounded immutable artifact without an extra
            // durable SQLite write. A changed generation selects a different key and removes the prior entry below.
            if (build_mode == source::GeneratedFunctionArtifactBuildMode::source_text && !has_process_local_overlays &&
                !force_rebuild_from_durable_input && durable->has_value()) {
                if (!generation_scoped_source_text_cache) {
                    cache_key += ":" + durable->value().input_fingerprint;
                    if (const auto cached = context_.source_state.repository.find_artifact(cache_key)) {
                        artifact_span.attribute("recode.source.function.artifact_path", "process_source_text_cache");
                        artifact_span.attribute("recode.source.function.artifact_source_bytes",
                                                static_cast<std::int64_t>(cached->source.size()));
                        artifact_span.result("process_source_text_cache_hit");
                        if (cache_hit != nullptr)
                            *cache_hit = true;
                        return cached;
                    }
                }
            }
            // Another process can publish a different function generation while this service stays alive. A
            // fingerprint-keyed source-text hit above is safe to retain; otherwise discard older local presentations
            // only after the authoritative durable read succeeded.
            context_.source_state.repository.invalidate_function(function.key.entity.value());
            if (durable->has_value()) {
                existing_artifact_needs_upgrade = true;
                try {
                    telemetry::Span envelope_parse_span{"source.function.durable_envelope_parse",
                                                        telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                                        "source"};
                    const auto envelope = JsonValue::parse(durable->value().artifact_json);
                    envelope_parse_span.attribute("recode.source.function.durable_artifact_bytes",
                                                  static_cast<std::int64_t>(durable->value().artifact_json.size()));
                    envelope_parse_span.result("durable_envelope_parsed");
                    envelope_parse_span.end();
                    if (!function.signature)
                        durable_inferred_signature = signature_from_durable_artifact(durable->value(), envelope);
                    const auto* presentation = envelope.find("rpcArtifact");
                    if (presentation != nullptr) {
                        if (!presentation->is_object())
                            throw RpcError{-32000, "Durable generated-function presentation is malformed"};
                        const auto* presented_source = presentation->find("source");
                        if (presented_source == nullptr || !presented_source->is_string())
                            throw RpcError{-32000, "Durable generated-function presentation has no source text"};
                        const auto* schema_version = presentation->find("schemaVersion");
                        const bool has_current_presentation =
                            schema_version != nullptr && schema_version->is_integer() &&
                            schema_version->integer() == GeneratedFunctionArtifact::presentation_schema_version;
                        if (!force_rebuild_from_durable_input && !presented_source->string().empty() &&
                            has_current_presentation && !has_process_local_overlays) {
                            auto signature = function.signature;
                            if (!signature)
                                signature = durable_inferred_signature;
                            const auto durable_call_targets = durable_pcode_call_targets(envelope);
                            auto dependency_query = project_query ? project_query
                                                                  : context_.project_state.facade->query();
                            const auto stored_dependencies = durable_callee_source_dependencies(*presentation);
                            // Decompilation already captured the exact flow and P-Code callee set. Refresh those
                            // identities from the current query instead of reopening large listing chunks. The
                            // presentation list supports generations from before that indexed snapshot existed.
                            const auto indexed_dependencies =
                                current_callee_source_dependencies_from_index(function, dependency_query);
                            std::vector<std::string> stored_callee_identities;
                            if (stored_dependencies) {
                                stored_callee_identities.reserve(stored_dependencies->size());
                                for (const auto& dependency : *stored_dependencies)
                                    stored_callee_identities.push_back(dependency.function_id);
                            }
                            const auto current_dependencies = indexed_dependencies
                                ? *indexed_dependencies
                                : stored_dependencies
                                      ? current_callee_source_dependencies_from_identities(
                                            function, dependency_query, stored_callee_identities)
                                      : current_callee_source_dependencies(function, dependency_query,
                                                                           durable_call_targets);
                            if (build_mode == source::GeneratedFunctionArtifactBuildMode::source_text) {
                                // Compare only the compact callee dependency list before taking the source-only fast
                                // path. A changed/missing dependency forces a rebuild from durable native input while
                                // avoiding restoration of debugger-only graph DTOs on the common cache hit.
                                if (stored_dependencies && *stored_dependencies == current_dependencies) {
                                    source::GeneratedFunctionArtifact artifact;
                                    artifact.source = presented_source->string();
                                    artifact.signature = std::move(signature);
                                    artifact.callee_dependencies = *stored_dependencies;
                                    artifact.high_pcode_complete = false;
                                    artifact_span.attribute("recode.source.function.artifact_path",
                                                            "durable_source_text_fast_path");
                                    artifact_span.attribute("recode.source.function.artifact_source_bytes",
                                                            static_cast<std::int64_t>(artifact.source.size()));
                                    artifact_span.result("durable_source_text_fast_path");
                                    return context_.source_state.repository.get_or_create_artifact(
                                        cache_key, [&] { return std::move(artifact); });
                                }
                            } else {
                                auto artifact =
                                    source::GeneratedFunctionArtifact::from_json(*presentation, std::move(signature));
                                const auto* build_input = envelope.find("rpcBuildInput");
                                const auto has_recoverable_source_map_input = [&] {
                                    if (build_input == nullptr || !build_input->is_object())
                                        return false;
                                    for (const auto key :
                                         {"instructionProvenance", "debugMappings", "pcodeOperations"}) {
                                        const auto* values = build_input->find(key);
                                        if (values != nullptr && values->is_array() && !values->array().empty())
                                            return true;
                                    }
                                    return false;
                                }();
                                const bool navigation_data_missing = artifact.instruction_mappings.empty() &&
                                                                     artifact.instruction_coverage_mappings.empty() &&
                                                                     has_recoverable_source_map_input;
                                if (artifact.callee_dependencies == current_dependencies &&
                                    artifact.high_pcode_complete && !navigation_data_missing)
                                    return context_.source_state.repository.get_or_create_artifact(
                                        cache_key, [&] { return std::move(artifact); });
                            }
                            // Source-only presentations are valid for source requests; graph requests rebuild the
                            // retained native input when dependencies changed or debugger DTOs are incomplete.
                        }
                        // Empty or older presentation text is rebuilt from durable native provenance so builder fixes
                        // take effect without repeating expensive native decompilation when rpcBuildInput is present.
                    }
                    // The durable task retains native provenance as well as display-only graph summaries. Defer RPC
                    // artifact construction until the project lookups below are captured, then rebuild from this copy.
                    if (envelope.find("rpcBuildInput") != nullptr) {
                        durable_envelope = envelope;
                    }
                } catch (const RpcError&) {
                    throw;
                } catch (const std::exception&) {
                    throw RpcError{-32000, "Durable generated-function artifact is malformed"};
                }
            }
            if (!durable_envelope) {
                if (force_rebuild_from_durable_input)
                    throw RpcError{
                        -32001,
                        "The durable function artifact has no builder input for synchronous source regeneration: " +
                            function_id};
                if (!queue_missing_when_unavailable)
                    return {};
                // Reads may request native work, but only the durable queue owns execution and publication. Returning
                // a pending result keeps the RPC thread free while preserving queue retries and generation fencing.
                if (!context_.project_state.analyzed)
                    throw RpcError{-32001, "Analyze the project before generating function source."};
                const std::vector<std::string> function_ids{function_id};
                const auto queued = context_.project_state.facade->enqueue_decompilation_refresh(
                    {}, function_ids, existing_artifact_needs_upgrade, 0);
                if (!queued)
                    throw RpcError{-32001, "Function source could not be queued for " + function_id + ": " +
                                               queued.error().message};
                throw RpcError{-32001, "Function source is queued for asynchronous generation: " + function_id};
            }
        }
        const core::Decompilation* result = supplied_decompilation;
        std::optional<core::Decompilation> restored_durable_decompilation;
        if (result == nullptr) {
            if (!durable_envelope)
                throw RpcError{-32001, "Durable generated-function input is unavailable for " + function_id};
            // Restore the requested evidence subset once so source publication avoids copying debugger-only graph
            // provenance while retaining varnodes needed for local overlays and global-name resolution.
            restored_durable_decompilation =
                source::GeneratedFunctionArtifactBuilder::restore_from_durable(function, *durable_envelope, build_mode);
            result = std::addressof(*restored_durable_decompilation);
        }

        // Pin only after native decompilation has returned: a long-lived request reader must not block the commit
        // that the decompiler itself may be waiting to observe.
        const auto live_query = project_query ? std::move(project_query) : context_.project_state.facade->query();
        const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
        if (!query)
            throw RpcError{-32001, "Unable to pin project metadata for generated function source."};
        // Function publication needs the types and globals referenced by this function only. Loading the complete
        // project type catalog here turns one queued function into an 82k-type walk on large imports and blocks
        // unrelated RPCs behind the backend request gate. Keep project-wide source metadata on explicit inventory
        // paths; this publisher resolves type IDs lazily from its pinned query and retains only this function's set.
        auto metadata = std::make_shared<SourceProjectMetadata>();
        metadata->project_id = context_.project_state.descriptor.id;
        metadata->project_root = context_.project_state.descriptor.rootPath;
        metadata->revision = query->current_revision().value;
        struct FunctionTypeCache final {
            std::unordered_map<std::string, std::optional<core::DataTypeDescriptor>> descriptors;
            std::unordered_map<std::string, std::optional<std::string>> type_file_paths;
            std::size_t estimated_bytes{};
            bool budget_exceeded{};
        };
        constexpr std::size_t maximum_function_type_cache_entries{1'024U};
        constexpr std::size_t maximum_function_type_cache_bytes{8U * 1024U * 1024U};
        auto function_type_cache = std::make_shared<FunctionTypeCache>();
        function_type_cache->descriptors.reserve(64U);
        const auto find_function_type =
            [query, function_type_cache](std::string_view type_id) -> const core::DataTypeDescriptor* {
            if (type_id.empty())
                return nullptr;
            const std::string key{type_id};
            if (const auto found = function_type_cache->descriptors.find(key);
                found != function_type_cache->descriptors.end())
                return found->second ? std::addressof(*found->second) : nullptr;
            if (function_type_cache->descriptors.size() >= maximum_function_type_cache_entries) {
                function_type_cache->budget_exceeded = true;
                return nullptr;
            }
            auto descriptor = query->data_type(type_id);
            if (descriptor) {
                // Bound concurrent queue workers to at most 64 MiB of retained type descriptors. The estimate
                // includes nested fields, enum members, and function parameters, not only the outer vector slots.
                std::size_t estimate = sizeof(core::DataTypeDescriptor) + descriptor->id.capacity() +
                                       descriptor->name.capacity() + descriptor->namespace_name.capacity() +
                                       descriptor->fields.capacity() * sizeof(core::DataTypeField) +
                                       descriptor->enum_values.capacity() * sizeof(core::DataTypeEnumValue);
                for (const auto& field : descriptor->fields)
                    estimate += field.id.capacity() + field.name.capacity() + field.comment.capacity() +
                                field.type_id.capacity() + 64U;
                for (const auto& member : descriptor->enum_values)
                    estimate += member.name.capacity() + member.comment.capacity() + 48U;
                if (descriptor->function_signature) {
                    estimate += sizeof(core::FunctionSignature) +
                                descriptor->function_signature->parameters.capacity() * sizeof(core::DataTypeParameter);
                    for (const auto& parameter : descriptor->function_signature->parameters)
                        estimate += parameter.name.capacity() + parameter.comment.capacity() + parameter.id.capacity() +
                                    parameter.type_id.capacity() + 48U;
                }
                if (estimate > maximum_function_type_cache_bytes - function_type_cache->estimated_bytes) {
                    function_type_cache->budget_exceeded = true;
                    return nullptr;
                }
                function_type_cache->estimated_bytes += estimate;
            }
            const auto [inserted, unused] = function_type_cache->descriptors.emplace(key, std::move(descriptor));
            static_cast<void>(unused);
            return inserted->second ? std::addressof(*inserted->second) : nullptr;
        };
        const auto find_function_type_file_path =
            [query, function_type_cache, find_function_type](std::string_view type_id) -> std::optional<std::string> {
            const std::string key{type_id};
            if (const auto found = function_type_cache->type_file_paths.find(key);
                found != function_type_cache->type_file_paths.end())
                return found->second;
            const auto* type = find_function_type(type_id);
            if (type == nullptr) {
                function_type_cache->type_file_paths.emplace(key, std::nullopt);
                return std::nullopt;
            }
            const auto generic_owner = query->generated_source_file_for_member(
                core::GeneratedSourceEntityKind::data_type, type->id, core::GeneratedSourceEntityRole::declaration);
            if (!generic_owner)
                throw RpcError{-32001,
                               "Unable to resolve generated type-header ownership: " + generic_owner.error().message};
            if (generic_owner->has_value()) {
                const auto path = std::optional<std::string>{generic_owner->value().relative_path};
                function_type_cache->type_file_paths.emplace(key, path);
                return path;
            }
            if (type->file_id.empty()) {
                function_type_cache->type_file_paths.emplace(key, std::nullopt);
                return std::nullopt;
            }
            const auto binding = query->data_type_file(type->file_id);
            if (!binding)
                throw RpcError{-32001,
                               "Unable to resolve generated type-header membership: " + binding.error().message};
            const auto path =
                binding->has_value() ? std::optional<std::string>{binding->value().relative_path} : std::nullopt;
            function_type_cache->type_file_paths.emplace(key, path);
            return path;
        };
        telemetry::Span global_context_span{"source.function.global_context", telemetry::current_operation_id(),
                                            telemetry::SpanKind::internal, "source"};
        const auto global_address_index_started = std::chrono::steady_clock::now();
        std::vector<std::uint64_t> global_address_offsets;
        std::vector<std::uint64_t> constant_address_candidates;
        global_address_offsets.reserve(result->varnode_provenance.size());
        constant_address_candidates.reserve(std::min<std::size_t>(result->varnode_provenance.size(), 128U));
        for (const auto& varnode : result->varnode_provenance) {
            if (varnode.space == "ram" && !varnode.high_variable_name.empty())
                global_address_offsets.push_back(varnode.offset);
            else if (varnode.space == "const" && varnode.size >= sizeof(std::uint32_t))
                constant_address_candidates.push_back(varnode.offset);
        }
        std::ranges::sort(global_address_offsets);
        global_address_offsets.erase(std::unique(global_address_offsets.begin(), global_address_offsets.end()),
                                     global_address_offsets.end());
        std::ranges::sort(constant_address_candidates);
        constant_address_candidates.erase(
            std::unique(constant_address_candidates.begin(), constant_address_candidates.end()),
            constant_address_candidates.end());
        constexpr auto maximum_global_symbol_ranges = core::contracts::maximum_project_model_symbol_address_ranges;
        if (!constant_address_candidates.empty() && global_address_offsets.size() < maximum_global_symbol_ranges) {
            // Only address constants that fall in mapped program memory can denote a global. One indexed range
            // query returns at most 512 memory regions, then binary search filters this function's candidate values.
            const core::AddressSpaceId ram_space{"ram"};
            const core::AddressRange candidate_extent{
                core::Address{ram_space, constant_address_candidates.front()},
                core::Address{ram_space, constant_address_candidates.back()}};
            auto mapped_regions = query->memory_regions_in_range(candidate_extent, 512U);
            if (mapped_regions) {
                const auto is_mapped_address = [&](std::uint64_t offset) {
                    auto region = std::ranges::upper_bound(*mapped_regions, offset, {}, [](const auto& candidate) {
                        return candidate.range.start.offset;
                    });
                    if (region == mapped_regions->begin())
                        return false;
                    --region;
                    return region->range.contains(core::Address{ram_space, offset});
                };
                const auto remaining_symbol_ranges = maximum_global_symbol_ranges - global_address_offsets.size();
                std::set<std::uint64_t> selected_offsets(global_address_offsets.begin(), global_address_offsets.end());
                std::size_t added_constant_ranges{};
                for (const auto offset : constant_address_candidates) {
                    if (!is_mapped_address(offset) || !selected_offsets.emplace(offset).second)
                        continue;
                    global_address_offsets.push_back(offset);
                    if (++added_constant_ranges >= remaining_symbol_ranges)
                        break;
                }
            }
        }
        std::ranges::sort(global_address_offsets);
        global_address_offsets.erase(std::unique(global_address_offsets.begin(), global_address_offsets.end()),
                                     global_address_offsets.end());
        std::vector<core::Address> global_addresses;
        std::vector<core::AddressRange> global_address_ranges;
        global_addresses.reserve(global_address_offsets.size());
        global_address_ranges.reserve(global_address_offsets.size());
        const core::AddressSpaceId ram_space{"ram"};
        for (const auto offset : global_address_offsets) {
            core::Address address{ram_space, offset};
            global_address_ranges.push_back(core::AddressRange{address, address});
            global_addresses.push_back(std::move(address));
        }
        const auto global_address_candidate_count =
            static_cast<std::int64_t>(std::min<std::size_t>(result->varnode_provenance.size(),
                                                            static_cast<std::size_t>(std::numeric_limits<std::int64_t>::max())));
        std::vector<std::uint64_t>{}.swap(global_address_offsets);
        global_context_span.attribute("recode.source.function.varnode_provenance_count", global_address_candidate_count);
        global_context_span.attribute(
            "recode.source.function.global_address_index_elapsed_us",
            std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() -
                                                                  global_address_index_started)
                .count());
        const auto global_lookup_started = std::chrono::steady_clock::now();
        auto selected_data_objects = query->data_objects_starting_at(global_addresses);
        if (!selected_data_objects) {
            global_context_span.fail(selected_data_objects.error(), "load_function_data_objects");
            throw RpcError{-32001,
                           "Unable to read function global data objects: " + selected_data_objects.error().message};
        }
        std::vector<core::Symbol> function_global_symbols;
        for (const auto kind : {core::SymbolKind::data, core::SymbolKind::label}) {
            auto selected_symbols = query->symbols_of_kind_in_address_ranges(kind, global_address_ranges);
            if (!selected_symbols) {
                global_context_span.fail(selected_symbols.error(), "load_function_global_symbols");
                throw RpcError{-32001, "Unable to read function global symbols: " + selected_symbols.error().message};
            }
            for (auto& symbol : *selected_symbols)
                function_global_symbols.push_back(std::move(symbol));
        }
        std::map<std::pair<std::string, std::uint64_t>, std::vector<std::size_t>> symbols_by_address;
        for (std::size_t index{}; index < function_global_symbols.size(); ++index) {
            const auto& symbol = function_global_symbols[index];
            if (symbol.address)
                symbols_by_address[{symbol.address->space.name(), symbol.address->offset}].push_back(index);
        }
        std::map<std::pair<std::string, std::uint64_t>, std::size_t> data_objects_by_address;
        for (std::size_t index{}; index < selected_data_objects->size(); ++index) {
            const auto& data_object = (*selected_data_objects)[index];
            data_objects_by_address.try_emplace({data_object.range.start.space.name(), data_object.range.start.offset},
                                                index);
        }
        global_context_span.attribute("recode.source.function.global_address_count",
                                      static_cast<std::int64_t>(global_addresses.size()));
        global_context_span.attribute("recode.source.function.global_data_object_count",
                                      static_cast<std::int64_t>(selected_data_objects->size()));
        global_context_span.attribute("recode.source.function.global_symbol_count",
                                      static_cast<std::int64_t>(function_global_symbols.size()));
        global_context_span.attribute("recode.source.function.global_lookup_elapsed_us",
                                      std::chrono::duration_cast<std::chrono::microseconds>(
                                          std::chrono::steady_clock::now() - global_lookup_started)
                                          .count());
        global_context_span.result("function_scoped_global_context_loaded");
        global_context_span.end();
        // Native decompilation already carries the exact revision-pinned function instructions. Reuse that bounded
        // snapshot for source-map neighbor facts instead of reading and deserializing the same body chunks again.
        std::vector<core::Instruction> source_map_owned_instructions;
        std::span<const core::Instruction> source_map_instructions;
        {
            telemetry::Span source_map_span{"source.function.instruction_snapshot", telemetry::current_operation_id(),
                                            telemetry::SpanKind::internal, "source"};
            if (build_mode == source::GeneratedFunctionArtifactBuildMode::source_text) {
                source_map_span.attribute("recode.source.function.instructions_required", false);
                source_map_span.attribute("recode.source.function.instruction_count", std::int64_t{0});
                source_map_span.result("not_required_for_source_text");
                source_map_span.end();
            } else {
            const bool reused_decompiler_snapshot = result != nullptr && !result->raw_instructions.empty();
            const bool reused_report_snapshot = !reused_decompiler_snapshot &&
                                                !supplied_function_instructions.empty();
            if (reused_decompiler_snapshot) {
                source_map_instructions = result->raw_instructions;
            } else if (reused_report_snapshot) {
                source_map_instructions = supplied_function_instructions;
            } else {
                source_map_owned_instructions = query->instructions_in(function.body);
                source_map_instructions = source_map_owned_instructions;
            }
            source_map_span.attribute("recode.source.function.instruction_count",
                                      static_cast<std::int64_t>(source_map_instructions.size()));
            source_map_span.attribute("recode.source.function.instructions_reused_from_decompiler",
                                      reused_decompiler_snapshot);
            source_map_span.attribute("recode.source.function.instructions_reused_from_report",
                                      reused_report_snapshot);
            source_map_span.result("function_instruction_snapshot_ready");
            source_map_span.end();
            }
        }
        std::vector<core::Address> pcode_call_targets;
        constexpr std::size_t maximum_pcode_call_targets{32'768U};
        std::set<core::Address> unique_pcode_call_targets;
        for (const auto& operation : result->pcode_provenance) {
            if (unique_pcode_call_targets.size() >= maximum_pcode_call_targets)
                break;
            if ((operation.opcode != "CALL" && operation.opcode != "CALLIND") || !operation.call_target_address ||
                !operation.call_target_space)
                continue;
            unique_pcode_call_targets.emplace(
                core::Address{core::AddressSpaceId{*operation.call_target_space}, *operation.call_target_address});
        }
        pcode_call_targets.assign(unique_pcode_call_targets.begin(), unique_pcode_call_targets.end());
        // Keep the artifact builder's mutable name maps local to this function. A bounded prefix snapshot is enough
        // for local-name fallback; the shared maps are merged below under their mutex so parallel source tasks do not
        // mutate std::map internals concurrently.
        std::map<std::string, std::string> generated_global_symbol_names;
        std::map<std::string, std::string> generated_parameter_symbol_names;
        std::map<std::string, std::string> generated_local_symbol_names;
        const auto local_symbol_prefix = function.key.entity.value() + ".local.";
        {
            std::scoped_lock symbol_names_lock{context_.source_state.symbol_names_mutex};
            auto local_symbol = context_.source_state.local_symbol_names.lower_bound(local_symbol_prefix);
            while (local_symbol != context_.source_state.local_symbol_names.end() &&
                   local_symbol->first.starts_with(local_symbol_prefix)) {
                generated_local_symbol_names.emplace(local_symbol->first, local_symbol->second);
                ++local_symbol;
            }
        }
        const auto& function_materializer = *context_.materialization_service;
        const auto function_source_text_context = generated_source_text_context(query, {}, false);
        std::size_t global_file_path_lookup_count{};
        std::int64_t global_file_path_lookup_elapsed_us{};
        source::GeneratedFunctionArtifactBuildTimings function_artifact_timings;
        const source::GeneratedFunctionArtifactBuildContext context{
            .materialization_service = std::addressof(function_materializer),
            .data_types = std::span<const core::DataTypeDescriptor>{metadata->data_types},
            .namespace_path_mappings = function_source_text_context.namespace_path_mappings,
            .data_objects = std::span<const core::DataObject>{*selected_data_objects},
            .symbols = std::span<const core::Symbol>{function_global_symbols},
            .find_data_type = find_function_type,
            .find_typed_global_symbol = [find_function_type, &function_global_symbols, &symbols_by_address](
                                            std::string_view space, std::uint64_t offset) -> const core::Symbol* {
                const auto indexed_address = symbols_by_address.find({std::string{space}, offset});
                if (indexed_address == symbols_by_address.end())
                    return nullptr;
                const core::Symbol* selected{};
                std::uint32_t selected_size = std::numeric_limits<std::uint32_t>::max();
                for (const auto symbol_index : indexed_address->second) {
                    const auto& symbol = function_global_symbols[symbol_index];
                    if (symbol.kind != core::SymbolKind::data || !symbol.data_type)
                        continue;
                    const auto* type = find_function_type(symbol.data_type->value());
                    if (type == nullptr)
                        continue;
                    const auto size = type->size;
                    if (size == 0U)
                        continue;
                    const bool more_specific = selected == nullptr || size < selected_size;
                    const bool stronger_alias = selected != nullptr && size == selected_size &&
                                                std::tie(symbol.primary, symbol.source_priority) >
                                                    std::tie(selected->primary, selected->source_priority);
                    const bool stable_tie_break =
                        selected != nullptr && size == selected_size &&
                        std::tie(symbol.primary, symbol.source_priority) ==
                            std::tie(selected->primary, selected->source_priority) &&
                        std::tie(symbol.name, symbol.id) < std::tie(selected->name, selected->id);
                    if (more_specific || stronger_alias || stable_tie_break) {
                        selected = std::addressof(symbol);
                        selected_size = size;
                    }
                }
                return selected;
            },
            .find_data_object = [&selected_data_objects, &data_objects_by_address](
                                    std::string_view space, std::uint64_t offset) -> const core::DataObject* {
                const auto found = data_objects_by_address.find({std::string{space}, offset});
                return found == data_objects_by_address.end() ? nullptr
                                                              : std::addressof((*selected_data_objects)[found->second]);
            },
            .find_named_global_symbol = [&function_global_symbols, &symbols_by_address](
                                            std::string_view space, std::uint64_t offset) -> const core::Symbol* {
                const auto found = symbols_by_address.find({std::string{space}, offset});
                if (found == symbols_by_address.end())
                    return nullptr;
                const core::Symbol* selected{};
                for (const auto symbol_index : found->second) {
                    const auto& symbol = function_global_symbols[symbol_index];
                    if (symbol.name.empty() ||
                        (symbol.kind != core::SymbolKind::data && symbol.kind != core::SymbolKind::label))
                        continue;
                    const auto is_better = [&] {
                        if (selected == nullptr)
                            return true;
                        const bool candidate_is_data = symbol.kind == core::SymbolKind::data;
                        const bool selected_is_data = selected->kind == core::SymbolKind::data;
                        if (candidate_is_data != selected_is_data)
                            return candidate_is_data;
                        if (symbol.primary != selected->primary)
                            return symbol.primary;
                        if (symbol.source_priority != selected->source_priority)
                            return symbol.source_priority > selected->source_priority;
                        return std::tie(symbol.name, symbol.id) < std::tie(selected->name, selected->id);
                    };
                    if (is_better())
                        selected = std::addressof(symbol);
                }
                return selected;
            },
            .function_instructions = source_map_instructions,
            .variable_renames = context_.source_state.variable_renames,
            .global_renames = context_.source_state.global_renames,
            .function_renames = context_.source_state.function_renames,
            .global_type_overrides = context_.source_state.global_type_overrides,
            .local_type_overrides = context_.source_state.local_type_overrides,
            .local_variable_type_bindings = context_.source_state.local_variable_type_bindings,
            .global_symbol_names = generated_global_symbol_names,
            .parameter_symbol_names = generated_parameter_symbol_names,
            .local_symbol_names = generated_local_symbol_names,
            .signature_for_source =
                [this, query, metadata](const auto& target, std::string_view source_text) {
                    return function_signature_for_source(target, source_text, query, metadata.get());
                },
            .render_function_declaration =
                [this, query](const auto& target, std::string_view source_text, const auto& signature) {
                    return source::GeneratedSourceTextBuilder::render_function_declaration(
                        target, source_text, signature, generated_source_text_context(query, {}, false));
                },
            .type_name =
                [find_function_type](std::string_view type_id) {
                    const auto resolver =
                        [find_function_type](std::string_view requested_id) -> std::optional<core::DataTypeDescriptor> {
                        const auto* descriptor = find_function_type(requested_id);
                        return descriptor == nullptr ? std::nullopt
                                                     : std::optional<core::DataTypeDescriptor>{*descriptor};
                    };
                    return TypeRendering::display_name(type_id, resolver);
                },
            .type_file_path = find_function_type_file_path,
            .source_namespace_name = function_source_text_context.source_namespace_name,
            .global_file_path = [this, query, &global_file_path_lookup_count,
                                 &global_file_path_lookup_elapsed_us](const GeneratedGlobalSymbol& global) {
                const auto started = std::chrono::steady_clock::now();
                auto path = generated_global_file_path(query, global);
                ++global_file_path_lookup_count;
                global_file_path_lookup_elapsed_us += std::chrono::duration_cast<std::chrono::microseconds>(
                                                          std::chrono::steady_clock::now() - started)
                                                          .count();
                return path;
            },
            .register_name = [this](std::string_view space, std::uint64_t offset, std::uint32_t size) {
                // A missing project context can only occur while a stale artifact is being assembled; leave the
                // optional name absent so the client can retain the raw storage coordinates for diagnostics.
                if (!context_.project_state.facade)
                    return std::string{};
                return context_.project_state.facade->register_name(space, offset, size);
            },
            .called_functions = [this, query, source_map_instructions, pcode_call_targets](const auto& target) {
                return called_functions(target, source_map_instructions, query, pcode_call_targets);
            },
            .function_source_relative_path =
                [this, query](const auto& target, std::string_view extension) {
                    const auto role = extension == ".h" ? core::GeneratedSourceEntityRole::declaration
                                                        : core::GeneratedSourceEntityRole::definition;
                    return assigned_function_source_relative_path(query, target, role);
                },
            .function_source_relative_paths = [this, query](std::span<const core::FunctionSnapshot> targets) {
                return assigned_function_source_relative_paths(query, targets);
            },
            .function_type_header_paths =
                [this, query, metadata](const auto& target, std::string_view source_text, const auto& signature) {
                    const auto header = generated_function_header(target, source_text, signature, query, metadata);
                    std::vector<std::string> paths;
                    std::istringstream lines{header};
                    std::string line;
                    while (std::getline(lines, line)) {
                        const auto first = line.find_first_not_of(" \t");
                        if (first == std::string::npos ||
                            !std::string_view{line}.substr(first).starts_with("#include \""))
                            continue;
                        const auto path_start = line.find('"', first);
                        const auto path_end =
                            path_start == std::string::npos ? std::string::npos : line.find('"', path_start + 1U);
                        if (path_start != std::string::npos && path_end != std::string::npos &&
                            path_end > path_start + 1U)
                            paths.emplace_back(line.substr(path_start + 1U, path_end - path_start - 1U));
                    }
                    return paths;
                },
            .function_source_name =
                [](const auto& target) { return GeneratedSourceRepository::function_source_name(target); },
            .source_qualified_function_name = [&function_source_text_context](const auto& target) {
                return TypeRendering::source_qualified_function_name(
                    target.name, target.namespace_name, function_source_text_context.source_namespace_name);
            },
            .append_declaration_entries =
                [this, query, &function_source_text_context](auto& entries, const auto& target,
                                                             const auto& signature, std::string_view source_text,
                                                             std::size_t search_start) {
                    const auto relative_path = assigned_function_source_relative_path(
                        query, target, core::GeneratedSourceEntityRole::definition);
                    append_function_declaration_source_map_entries(entries, target, signature, source_text,
                                                                   search_start, query, relative_path.generic_string(),
                                                                   nullptr, true, true, &function_source_text_context);
                },
            .timings = build_mode == source::GeneratedFunctionArtifactBuildMode::source_text
                           ? std::addressof(function_artifact_timings)
                           : nullptr};
        auto build_function = function;
        if (!build_function.namespace_id.empty()) {
            // The backend's startup function inventory may retain an older display path after a namespace rename.
            // Source presentation uses the pinned current namespace catalog by identity so the generated function
            // declaration cannot mix that cached spelling with types resolved from this current query.
            const std::array namespace_identity{build_function.namespace_id};
            const auto current_names = query->namespace_paths_by_identity_checked(namespace_identity);
            if (!current_names)
                throw RpcError{-32001,
                               "Unable to resolve the current function namespace: " + current_names.error().message};
            const auto current_name = std::ranges::find(*current_names, build_function.namespace_id,
                                                        &core::NamespacePathMapping::namespace_id);
            if (current_name == current_names->end())
                throw RpcError{-32001, "The function namespace identity is missing from the current project catalog"};
            build_function.namespace_name = current_name->current_path;
        }
        if (!build_function.signature && !context_.source_state.local_type_signature_overrides.contains(function_id))
            build_function.signature = durable_inferred_signature;
        telemetry::Span artifact_build_span{"source.function.artifact_build", telemetry::current_operation_id(),
                                            telemetry::SpanKind::internal, "source"};
        artifact_build_span.attribute("recode.source.function.artifact_build_mode",
                                      build_mode == source::GeneratedFunctionArtifactBuildMode::source_text
                                          ? "source_text"
                                          : "complete");
        auto artifact = source::GeneratedFunctionArtifactBuilder::build(build_function, *result, context, build_mode);
        artifact_build_span.attribute("recode.source.function.artifact_source_bytes",
                                      static_cast<std::int64_t>(artifact.source.size()));
        artifact_build_span.attribute("recode.source.function.global_file_path_lookup_count",
                                      static_cast<std::int64_t>(global_file_path_lookup_count));
        artifact_build_span.attribute("recode.source.function.global_file_path_lookup_elapsed_us",
                                      global_file_path_lookup_elapsed_us);
        artifact_build_span.attribute("recode.source.function.global_symbol_count",
                                      static_cast<std::int64_t>(artifact.globals.size()));
        const auto artifact_builder_elapsed_us =
            function_artifact_timings.setup_elapsed_us + function_artifact_timings.varnode_reconciliation_elapsed_us +
            function_artifact_timings.recovered_variable_reconciliation_elapsed_us +
            function_artifact_timings.initial_source_rewrite_elapsed_us +
            function_artifact_timings.global_markup_resolution_elapsed_us +
            function_artifact_timings.source_composition_elapsed_us;
        if (artifact_builder_elapsed_us >= 10'000) {
            artifact_build_span.attribute("recode.source.function.builder.total_elapsed_us",
                                          artifact_builder_elapsed_us);
            artifact_build_span.attribute("recode.source.function.builder.setup_elapsed_us",
                                          function_artifact_timings.setup_elapsed_us);
            artifact_build_span.attribute("recode.source.function.builder.varnode_reconciliation_elapsed_us",
                                          function_artifact_timings.varnode_reconciliation_elapsed_us);
            artifact_build_span.attribute(
                "recode.source.function.builder.recovered_variable_reconciliation_elapsed_us",
                function_artifact_timings.recovered_variable_reconciliation_elapsed_us);
            artifact_build_span.attribute("recode.source.function.builder.initial_source_rewrite_elapsed_us",
                                          function_artifact_timings.initial_source_rewrite_elapsed_us);
            artifact_build_span.attribute("recode.source.function.builder.global_markup_resolution_elapsed_us",
                                          function_artifact_timings.global_markup_resolution_elapsed_us);
            artifact_build_span.attribute("recode.source.function.builder.source_composition_elapsed_us",
                                          function_artifact_timings.source_composition_elapsed_us);
            artifact_build_span.attribute("recode.source.function.builder.final_source_edits_elapsed_us",
                                          function_artifact_timings.final_source_edits_elapsed_us);
            artifact_build_span.attribute("recode.source.function.builder.called_functions_lookup_elapsed_us",
                                          function_artifact_timings.called_functions_lookup_elapsed_us);
            artifact_build_span.attribute("recode.source.function.builder.function_include_resolution_elapsed_us",
                                          function_artifact_timings.function_include_resolution_elapsed_us);
            artifact_build_span.attribute("recode.source.function.builder.function_namespace_resolution_elapsed_us",
                                          function_artifact_timings.function_namespace_resolution_elapsed_us);
            artifact_build_span.attribute("recode.source.function.builder.current_function_header_path_elapsed_us",
                                          function_artifact_timings.current_function_header_path_elapsed_us);
            artifact_build_span.attribute("recode.source.function.builder.function_type_header_paths_elapsed_us",
                                          function_artifact_timings.function_type_header_paths_elapsed_us);
            artifact_build_span.attribute("recode.source.function.builder.callee_header_owner_lookup_elapsed_us",
                                          function_artifact_timings.callee_header_owner_lookup_elapsed_us);
            artifact_build_span.attribute("recode.source.function.builder.callee_dependency_assembly_elapsed_us",
                                          function_artifact_timings.callee_dependency_assembly_elapsed_us);
            artifact_build_span.attribute("recode.source.function.builder.callee_dependency_sort_elapsed_us",
                                          function_artifact_timings.callee_dependency_sort_elapsed_us);
            artifact_build_span.attribute("recode.source.function.builder.global_include_resolution_elapsed_us",
                                          function_artifact_timings.global_include_resolution_elapsed_us);
            artifact_build_span.attribute("recode.source.function.builder.compose_function_source_elapsed_us",
                                          function_artifact_timings.compose_function_source_elapsed_us);
            artifact_build_span.attribute("recode.source.function.builder.post_composition_adjustments_elapsed_us",
                                          function_artifact_timings.post_composition_adjustments_elapsed_us);
        }
        artifact_build_span.result("function_artifact_built");
        artifact_build_span.end();
        {
            std::scoped_lock symbol_names_lock{context_.source_state.symbol_names_mutex};
            for (const auto& [symbol_id, symbol_name] : generated_global_symbol_names)
                context_.source_state.global_symbol_names.try_emplace(symbol_id, symbol_name);
            for (const auto& [symbol_id, symbol_name] : generated_parameter_symbol_names)
                context_.source_state.parameter_symbol_names.try_emplace(symbol_id, symbol_name);
            for (const auto& [symbol_id, symbol_name] : generated_local_symbol_names)
                context_.source_state.local_symbol_names.try_emplace(symbol_id, symbol_name);
        }
        artifact_span.attribute("recode.source.function.type_cache_entries",
                                static_cast<std::int64_t>(function_type_cache->descriptors.size()));
        artifact_span.attribute("recode.source.function.type_cache_estimated_bytes",
                                static_cast<std::int64_t>(function_type_cache->estimated_bytes));
        artifact_span.attribute("recode.source.function.type_cache_budget_exceeded",
                                function_type_cache->budget_exceeded);
        artifact_span.attribute(
            "recode.source.function.artifact_build_mode",
            build_mode == source::GeneratedFunctionArtifactBuildMode::source_text ? "source_text" : "complete");
        if (build_mode == source::GeneratedFunctionArtifactBuildMode::source_text) {
            artifact_span.attribute("recode.source.function.artifact_path", "source_text_build");
            artifact_span.attribute("recode.source.function.artifact_source_bytes",
                                    static_cast<std::int64_t>(artifact.source.size()));
            artifact_span.result("source_text_artifact_built");
            return context_.source_state.repository.get_or_create_artifact(cache_key, [&] { return std::move(artifact); });
        }
        if (!has_process_local_overlays) {
            // Presentation caching is opportunistic: source generation remains available if the sidecar is read-only,
            // while a successful update makes later clean-session source/High-Pcode reads independent of native work.
            const auto durable = context_.project_state.facade->durable_artifact(function.key.entity.value());
            if (durable && durable->has_value()) {
                const auto cached_presentation = context_.project_state.facade->cache_presentation_artifact(
                    function.key.entity.value(), durable->value().input_fingerprint, artifact.to_json().stringify());
                if (!cached_presentation)
                    telemetry::log(
                        telemetry::Severity::warning, "source",
                        "Generated function presentation could not be cached durably",
                        std::array{telemetry::Field{"recode.function.id", function.key.entity.value()},
                                   telemetry::Field{"recode.error.code", std::string{"presentation_cache_failed"}}});
            }
        }
        artifact_span.attribute("recode.source.function.artifact_path", "complete_build");
        artifact_span.attribute("recode.source.function.artifact_source_bytes",
                                static_cast<std::int64_t>(artifact.source.size()));
        artifact_span.result("complete_artifact_built");
        return context_.source_state.repository.get_or_create_artifact(cache_key, [&] { return std::move(artifact); });
    }

    /// Reconstructs a minimal core signature from recovered decompiler parameter entries for service mapping.
    /// This keeps legacy signature-less artifacts navigable without retaining a second runtime range algorithm.
    [[nodiscard]] static std::optional<core::FunctionSignature>
    recovered_parameter_signature(const JsonValue::Array& source_entries, std::string_view function_id) {
        const auto prefix = std::string{function_id} + ".parameter.";
        std::map<std::size_t, core::FunctionParameter> recovered;
        for (const auto& candidate : source_entries) {
            if (!candidate.is_object())
                continue;
            const auto* entity_type = candidate.find("entityType");
            const auto* entity_id = candidate.find("entityId");
            const auto* name = candidate.find("name");
            const auto* edit_target = candidate.find("editTarget");
            if (entity_type == nullptr || !entity_type->is_string() || entity_type->string() != "parameter" ||
                entity_id == nullptr || !entity_id->is_string() || !entity_id->string().starts_with(prefix) ||
                name == nullptr || !name->is_string() || name->string().empty() ||
                (edit_target != nullptr && edit_target->is_string() && !edit_target->string().empty()))
                continue;
            const auto ordinal_text = std::string_view{entity_id->string()}.substr(prefix.size());
            std::size_t ordinal{};
            const auto [ordinal_end, ordinal_error] =
                std::from_chars(ordinal_text.data(), ordinal_text.data() + ordinal_text.size(), ordinal);
            if (ordinal_error != std::errc{} || ordinal_end != ordinal_text.data() + ordinal_text.size() ||
                ordinal > std::numeric_limits<std::uint32_t>::max())
                continue;
            std::string type_id;
            if (const auto* type = candidate.find("typeId"); type != nullptr && type->is_string())
                type_id = type->string();
            auto parameter_id = entity_id->string();
            recovered.try_emplace(ordinal, core::FunctionParameter{.name = name->string(),
                                                                   .type = core::DataTypeId{type_id},
                                                                   .ordinal = static_cast<std::uint32_t>(ordinal),
                                                                   .id = std::move(parameter_id)});
        }
        if (recovered.empty())
            return std::nullopt;
        core::FunctionSignature signature;
        signature.parameters.reserve(recovered.size());
        for (auto& [ordinal, parameter] : recovered) {
            static_cast<void>(ordinal);
            signature.parameters.push_back(std::move(parameter));
        }
        return signature;
    }
    /// Resolves callee header paths through bounded set-oriented ownership queries.
    /// Declaration and definition roles are resolved together so the builder never issues one owner RPC per callee.
    [[nodiscard]] std::vector<std::filesystem::path>
    assigned_function_source_relative_paths(const std::shared_ptr<const core::contracts::IProjectQuery>& query,
                                            std::span<const core::FunctionSnapshot> functions) const {
        std::vector<std::filesystem::path> paths(functions.size());
        const auto default_path = [&](const core::FunctionSnapshot& function) {
            return source::GeneratedSourceRepository::function_source_relative_path(
                function, ".h", context_.query_state.project_function_count);
        };
        if (!query) {
            std::ranges::transform(functions, paths.begin(), default_path);
            return paths;
        }

        constexpr std::size_t maximum_functions_per_batch =
            core::contracts::maximum_generated_source_member_owner_batch_size / 2U;
        static_assert(maximum_functions_per_batch > 0U);
        for (std::size_t offset{}; offset < functions.size(); offset += maximum_functions_per_batch) {
            const auto count = std::min(maximum_functions_per_batch, functions.size() - offset);
            const auto batch = functions.subspan(offset, count);
            std::vector<core::GeneratedSourceFileMember> members;
            members.reserve(count * 2U);
            for (const auto& function : batch) {
                members.push_back({core::GeneratedSourceEntityKind::function, function.key.entity.value(),
                                   core::GeneratedSourceEntityRole::declaration});
                members.push_back({core::GeneratedSourceEntityKind::function, function.key.entity.value(),
                                   core::GeneratedSourceEntityRole::definition});
            }
            std::ranges::sort(members);
            members.erase(std::unique(members.begin(), members.end()), members.end());
            const auto resolved = query->generated_source_member_owners(members);
            if (!resolved)
                throw RpcError{-32001, "Unable to resolve callee source owners: " + resolved.error().message};
            std::map<core::GeneratedSourceFileMember, const core::contracts::GeneratedSourceMemberOwner*>
                owners_by_member;
            for (const auto& owner : *resolved)
                owners_by_member.emplace(owner.member, std::addressof(owner));

            for (std::size_t index{}; index < batch.size(); ++index) {
                const auto& function = batch[index];
                const core::GeneratedSourceFileMember declaration{
                    core::GeneratedSourceEntityKind::function, function.key.entity.value(),
                    core::GeneratedSourceEntityRole::declaration};
                const core::GeneratedSourceFileMember definition{
                    core::GeneratedSourceEntityKind::function, function.key.entity.value(),
                    core::GeneratedSourceEntityRole::definition};
                const auto declaration_owner = owners_by_member.find(declaration);
                if (declaration_owner != owners_by_member.end()) {
                    const auto& owner = *declaration_owner->second;
                    auto selected_path = std::filesystem::path{owner.relative_path};
                    if (context_.query_state.project_function_count <=
                            source::GeneratedSourceRepository::default_function_directory_member_limit) {
                        const auto legacy_path = source::GeneratedSourceRepository::legacy_function_source_relative_path(
                                                     function, ".h")
                                                     .generic_string();
                        if (owner.file_id == "generated-source:" + legacy_path && owner.relative_path == legacy_path) {
                            const auto file = query->generated_source_file(owner.file_id);
                            if (!file)
                                throw RpcError{-32001, "Unable to resolve legacy callee header: " + file.error().message};
                            if (!file->has_value())
                                throw RpcError{-32001, "Legacy callee header ownership disappeared during lookup."};
                            if (file->value().members.size() == 1U && file->value().members.front() == declaration)
                                selected_path = default_path(function);
                        }
                    }
                    paths[offset + index] = std::move(selected_path);
                    continue;
                }
                if (owners_by_member.contains(definition))
                    paths[offset + index].clear();
                else
                    paths[offset + index] = default_path(function);
            }
        }
        return paths;
    }

    /// Resolves an assigned function file path, falling back to the stable default address tree.
    [[nodiscard]] std::filesystem::path
    assigned_function_source_relative_path(const std::shared_ptr<const core::contracts::IProjectQuery>& query,
                                           const core::FunctionSnapshot& function,
                                           core::GeneratedSourceEntityRole role) const {
        const auto extension = role == core::GeneratedSourceEntityRole::declaration ? ".h" : ".cpp";
        const auto default_path = source::GeneratedSourceRepository::function_source_relative_path(
            function, extension, context_.query_state.project_function_count);
        if (query) {
            const core::GeneratedSourceFileMember member{core::GeneratedSourceEntityKind::function,
                                                         function.key.entity.value(), role};
            const auto owner =
                query->generated_source_file_for_member(member.entity_kind, member.entity_id, member.role);
            if (!owner)
                throw RpcError{-32001, "Unable to resolve assigned function source path: " + owner.error().message};
            if (owner->has_value()) {
                const auto& assigned = owner->value();
                const auto legacy_path =
                    source::GeneratedSourceRepository::legacy_function_source_relative_path(function, extension)
                        .generic_string();
                const bool is_legacy_automatic_singleton =
                    context_.query_state.project_function_count <=
                        source::GeneratedSourceRepository::default_function_directory_member_limit &&
                    assigned.id == "generated-source:" + legacy_path && assigned.relative_path == legacy_path &&
                    assigned.members.size() == 1U && assigned.members.front() == member;
                if (is_legacy_automatic_singleton)
                    return default_path;
                return std::filesystem::path{owner->value().relative_path};
            }
            if (role == core::GeneratedSourceEntityRole::declaration) {
                const core::GeneratedSourceFileMember definition_member{core::GeneratedSourceEntityKind::function,
                                                                        function.key.entity.value(),
                                                                        core::GeneratedSourceEntityRole::definition};
                const auto definition_owner = query->generated_source_file_for_member(
                    definition_member.entity_kind, definition_member.entity_id, definition_member.role);
                if (!definition_owner)
                    throw RpcError{-32001, "Unable to resolve assigned function definition path: " +
                                               definition_owner.error().message};
                if (definition_owner->has_value())
                    return {};
            }
        }
        return default_path;
    }

    /// Registers only this function's missing default declaration/definition ownership rows.
    /// The operation writes at most two file snapshots and uses exact member/path indexes.
    [[nodiscard]] std::vector<core::GeneratedSourceFile>
    ensure_function_file_layouts(const core::FunctionSnapshot& function, const std::filesystem::path& source_relative,
                                 const std::filesystem::path& header_relative) const {
        if (!context_.project_state.facade)
            throw RpcError{-32001, "A project must be open before assigning function files."};
        const auto query = context_.project_state.facade->query();
        if (!query)
            throw RpcError{-32001, "Unable to query function source ownership."};
        const auto expected_revision = query->current_revision();
        const std::array members{
            core::GeneratedSourceFileMember{core::GeneratedSourceEntityKind::function, function.key.entity.value(),
                                            core::GeneratedSourceEntityRole::definition},
            core::GeneratedSourceFileMember{core::GeneratedSourceEntityKind::function, function.key.entity.value(),
                                            core::GeneratedSourceEntityRole::declaration}};
        const std::array paths{source_relative.generic_string(), header_relative.generic_string()};
        std::vector<core::GeneratedSourceFile> changed;
        std::vector<std::string> removed_file_ids;
        std::vector<std::filesystem::path> retired_file_paths;
        for (std::size_t index{}; index < members.size(); ++index) {
            if (index == 1U && header_relative.empty())
                continue;
            const auto owner = query->generated_source_file_for_member(members[index].entity_kind,
                                                                       members[index].entity_id, members[index].role);
            if (!owner)
                throw RpcError{-32001, "Unable to resolve function file membership: " + owner.error().message};
            const auto extension = index == 0U ? ".cpp" : ".h";
            const auto legacy_path =
                source::GeneratedSourceRepository::legacy_function_source_relative_path(function, extension)
                    .generic_string();
            const bool migrate_legacy_singleton =
                owner->has_value() && owner->value().relative_path != paths[index] &&
                context_.query_state.project_function_count <=
                    source::GeneratedSourceRepository::default_function_directory_member_limit &&
                owner->value().id == "generated-source:" + legacy_path && owner->value().relative_path == legacy_path &&
                owner->value().members.size() == 1U && owner->value().members.front() == members[index];
            if (owner->has_value() && !migrate_legacy_singleton)
                continue;
            const auto by_path = query->generated_source_file_by_path(paths[index]);
            if (!by_path)
                throw RpcError{-32001, "Unable to resolve function file path: " + by_path.error().message};
            core::GeneratedSourceFile file;
            if (by_path->has_value()) {
                file = by_path->value();
                const auto compatible_kind =
                    index == 0U ? core::GeneratedSourceFileKind::implementation : core::GeneratedSourceFileKind::header;
                if (file.kind != compatible_kind)
                    throw RpcError{-32602, "Function source path is owned by a file with an incompatible role."};
                if (std::ranges::find(file.members, members[index]) == file.members.end())
                    file.members.push_back(members[index]);
            } else {
                const auto unmanaged_target =
                    std::filesystem::path{context_.project_state.descriptor.rootPath} / "recode" / paths[index];
                std::error_code target_status_error;
                if (std::filesystem::exists(unmanaged_target, target_status_error))
                    throw RpcError{-32602, "The default generated function path already contains an unmanaged file: " +
                                               paths[index]};
                if (target_status_error)
                    throw RpcError{-32001, "Unable to inspect the default generated function path: " +
                                               target_status_error.message()};
                file.id = "generated-source:" + paths[index];
                file.relative_path = paths[index];
                file.kind =
                    index == 0U ? core::GeneratedSourceFileKind::implementation : core::GeneratedSourceFileKind::header;
                if (migrate_legacy_singleton) {
                    file.order_mode = owner->value().order_mode;
                    file.sort_key = owner->value().sort_key;
                    file.group_by_namespace = owner->value().group_by_namespace;
                    file.namespace_order = owner->value().namespace_order;
                }
                file.members.push_back(members[index]);
            }
            if (const auto invalid = core::validate_generated_source_file(file))
                throw RpcError{-32602, *invalid};
            changed.push_back(std::move(file));
            if (migrate_legacy_singleton) {
                removed_file_ids.push_back(owner->value().id);
                retired_file_paths.emplace_back(owner->value().relative_path);
            }
        }
        if (!changed.empty() || !removed_file_ids.empty()) {
            const auto committed = context_.project_state.facade->mutate_generated_source_files(
                std::move(changed), std::move(removed_file_ids), expected_revision);
            if (!committed)
                throw RpcError{-32001, "Unable to persist function file ownership: " + committed.error().message};
            if (committed->value > expected_revision.value)
                context_.source_state.generated_function_layout_revision.fetch_add(
                    committed->value - expected_revision.value, std::memory_order_release);
            const auto generated_root = std::filesystem::path{context_.project_state.descriptor.rootPath} / "recode";
            for (const auto& relative_path : retired_file_paths) {
                static_cast<void>(
                    source::GeneratedSourceRepository::remove_generated_file(generated_root / relative_path));
                const auto function_root = generated_root / "functions";
                auto directory = (generated_root / relative_path).parent_path();
                std::error_code remove_error;
                while (directory != function_root &&
                       directory.lexically_normal().string().starts_with(function_root.lexically_normal().string())) {
                    if (!std::filesystem::remove(directory, remove_error) || remove_error)
                        break;
                    directory = directory.parent_path();
                }
            }
        }
        const auto updated_query = context_.project_state.facade->query();
        std::vector<core::GeneratedSourceFile> result;
        result.reserve(2U);
        for (std::size_t index{}; index < members.size(); ++index) {
            if (index == 1U && header_relative.empty())
                continue;
            const auto& member = members[index];
            const auto owner =
                updated_query->generated_source_file_for_member(member.entity_kind, member.entity_id, member.role);
            if (!owner)
                throw RpcError{-32001, "Unable to reload function file ownership: " + owner.error().message};
            if (!owner->has_value())
                throw RpcError{-32001, "Function file ownership was not persisted."};
            result.push_back(owner->value());
        }
        return result;
    }

    /// Captures the selected functions and their current generated artifacts, then delegates grouped composition to the
    /// source-materialization service. Runtime retains only bounded query reads and filesystem publication.
    void publish_grouped_function_implementation_file(
        const core::GeneratedSourceFile& file,
        std::optional<core::GeneratedSourceFileMember> replacement_member = std::nullopt,
        std::string_view replacement_text = {},
        const std::map<std::string, source::GeneratedArtifactHandle, std::less<>>* replacement_sources =
            nullptr,
        bool queue_missing_function_artifacts = true,
        const std::unordered_set<std::string>* superseded_function_header_paths = nullptr) const {
        telemetry::Span prepare_span{"source.function.implementation.prepare", telemetry::current_operation_id(),
                                     telemetry::SpanKind::internal, "source"};
        prepare_span.attribute("recode.source.file.member_count", static_cast<std::int64_t>(file.members.size()));
        if (file.kind != core::GeneratedSourceFileKind::implementation)
            throw RpcError{-32602, "Grouped function definitions require a generated .cpp file."};
        std::vector<std::string> function_ids;
        function_ids.reserve(file.members.size());
        for (const auto& member : file.members) {
            if (member.entity_kind != core::GeneratedSourceEntityKind::function ||
                member.role != core::GeneratedSourceEntityRole::definition)
                throw RpcError{-32602, "Implementation files may contain function definitions only."};
            function_ids.push_back(member.entity_id);
        }
        if (!context_.project_state.facade)
            throw RpcError{-32001, "A project must be open before publishing a generated implementation."};
        const auto live_query = context_.project_state.facade->query();
        const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
        if (!query)
            throw RpcError{-32001, "Unable to pin the generated implementation's project query."};

        core::SourceMaterializationInput input;
        input.project_id = context_.project_state.descriptor.id;
        input.project_revision = source_version();
        input.target_pointer_size = target_pointer_size();
        input.target_wchar_size = target_wchar_size();
        input.file_generation = std::max<std::uint64_t>(1U, input.project_revision);
        input.overlay_revision = input.project_revision;
        input.file = file;
        input.source_identity = {core::SourceFileIdentityKind::generated_layout, file.id};
        input.include_paired_header = false; // Prepared artifacts already contain the exact per-function headers.
        input.include_source_map =
            false; // The editor uses the detailed function artifact maps for implementation cursors.
        input.functions.reserve(function_ids.size());
        constexpr auto batch_size = core::contracts::maximum_function_snapshot_identity_batch_size;
        telemetry::Span function_snapshot_span{"source.function.implementation.function_snapshot_read",
                                               telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                               "source"};
        for (std::size_t offset{}; offset < function_ids.size(); offset += batch_size) {
            const auto count = std::min(batch_size, function_ids.size() - offset);
            const auto selected = query->function_snapshots_by_identity(
                std::span<const std::string>{function_ids}.subspan(offset, count));
            if (!selected)
                throw RpcError{-32001, "Unable to read functions owned by the generated implementation: " +
                                           selected.error().message};
            input.functions.insert(input.functions.end(), selected->begin(), selected->end());
        }
        function_snapshot_span.attribute("recode.source.file.function_count",
                                         static_cast<std::int64_t>(input.functions.size()));
        function_snapshot_span.result("function_snapshots_loaded");
        function_snapshot_span.end();
        telemetry::Span function_dependency_span{"source.function.implementation.function_dependencies",
                                                 telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                                 "source"};
        populate_function_dependency_snapshots(input, query);
        function_dependency_span.attribute("recode.source.file.function_count",
                                           static_cast<std::int64_t>(input.function_dependencies.size()));
        function_dependency_span.result("function_dependencies_loaded");
        function_dependency_span.end();
        if (input.functions.size() != function_ids.size())
            throw RpcError{-32001, "A function assigned to the generated implementation no longer exists."};
        const auto function_source_text_context = generated_source_text_context(query, {}, false);
        const auto resolved_function_namespace = [&function_source_text_context](
                                                     const core::FunctionSnapshot& function) {
            const auto qualified_name = TypeRendering::source_qualified_function_name(
                function.name, function.namespace_name, function_source_text_context.source_namespace_name);
            const auto separator = qualified_name.rfind("::");
            return separator == std::string::npos ? std::string{} : qualified_name.substr(0U, separator);
        };

        std::vector<core::GeneratedSourceFileMember> declaration_members;
        declaration_members.reserve(function_ids.size());
        for (const auto& function_id : function_ids)
            declaration_members.push_back(
                {core::GeneratedSourceEntityKind::function, function_id, core::GeneratedSourceEntityRole::declaration});
        std::unordered_map<std::string, std::string> current_header_paths_by_id;
        constexpr auto owner_batch_size = core::contracts::maximum_generated_source_member_owner_batch_size;
        for (std::size_t offset{}; offset < declaration_members.size(); offset += owner_batch_size) {
            const auto count = std::min(owner_batch_size, declaration_members.size() - offset);
            const auto owners = query->generated_source_member_owners(
                std::span<const core::GeneratedSourceFileMember>{declaration_members}.subspan(offset, count));
            if (!owners)
                throw RpcError{-32001, "Unable to resolve current function declaration headers for the generated "
                                       "implementation: " +
                                           owners.error().message};
            for (const auto& owner : *owners) {
                if (owner.file_id.empty() || owner.relative_path.empty())
                    throw RpcError{-32001, "A function declaration owner has no stable generated-header identity."};
                const auto [path, inserted] = current_header_paths_by_id.emplace(owner.file_id, owner.relative_path);
                if (!inserted && path->second != owner.relative_path)
                    throw RpcError{-32001, "A generated-header identity resolves to conflicting paths."};
            }
        }
        std::unordered_set<std::string> added_header_ids;
        added_header_ids.reserve(current_header_paths_by_id.size());
        input.dependency_files.reserve(current_header_paths_by_id.size());
        std::set<std::string, std::less<>> dependency_header_paths;
        for (const auto& [file_id, relative_path] : current_header_paths_by_id) {
            if (!added_header_ids.emplace(file_id).second)
                continue;
            core::GeneratedSourceFile dependency;
            dependency.id = file_id;
            dependency.relative_path = relative_path;
            dependency.kind = core::GeneratedSourceFileKind::header;
            dependency_header_paths.emplace(std::filesystem::path{relative_path}.generic_string());
            input.dependency_files.push_back(std::move(dependency));
        }

        std::unordered_map<std::string, const core::FunctionSnapshot*> functions_by_id;
        functions_by_id.reserve(input.functions.size());
        for (const auto& function : input.functions)
            functions_by_id.emplace(function.key.entity.value(), std::addressof(function));
        input.function_artifacts.reserve(file.members.size());
        // When a structure and its methods move to one shared header, an immutable native artifact may still
        // contain a call include for a callee's former header. The current declaration owner is already in this
        // implementation's paired header, so suppress those intra-file includes while retaining external callees.
        const auto omit_intra_file_callee_includes = [&](std::string_view source_text, const auto& callees) {
            std::unordered_set<std::string> omitted_paths;
            if (superseded_function_header_paths != nullptr)
                omitted_paths.insert(superseded_function_header_paths->begin(),
                                     superseded_function_header_paths->end());
            for (const auto& callee : callees)
                if (functions_by_id.contains(callee.function_id) && !callee.header_path.empty())
                    omitted_paths.emplace(std::filesystem::path{callee.header_path}.generic_string());
            if (omitted_paths.empty())
                return std::string{source_text};

            std::string filtered;
            filtered.reserve(source_text.size());
            for (std::size_t line_begin{}; line_begin < source_text.size();) {
                const auto newline = source_text.find('\n', line_begin);
                const auto line_end = newline == std::string_view::npos ? source_text.size() : newline;
                const auto line = source_text.substr(line_begin, line_end - line_begin);
                const auto first = line.find_first_not_of(" \t\r");
                bool omit_line{};
                if (first != std::string_view::npos && line.substr(first).starts_with("#include")) {
                    const auto directive = line.substr(first);
                    const auto quote_begin = directive.find('"');
                    const auto quote_end = quote_begin == std::string_view::npos
                                               ? std::string_view::npos
                                               : directive.find('"', quote_begin + 1U);
                    if (quote_begin != std::string_view::npos && quote_end != std::string_view::npos) {
                        const auto include_path = std::filesystem::path{
                            directive.substr(quote_begin + 1U, quote_end - quote_begin - 1U)}.generic_string();
                        omit_line = omitted_paths.contains(include_path);
                    }
                }
                if (!omit_line) {
                    filtered.append(line);
                    if (newline != std::string_view::npos)
                        filtered.push_back('\n');
                }
                line_begin = newline == std::string_view::npos ? source_text.size() : newline + 1U;
            }
            return filtered;
        };
        telemetry::Span function_artifact_span{"source.function.implementation.function_artifacts",
                                               telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                               "source"};
        function_artifact_span.attribute("recode.source.function.artifact_build_mode", "source_text");
        std::size_t function_artifact_source_bytes{};
        for (const auto& member : file.members) {
            const auto function = functions_by_id.find(member.entity_id);
            if (function == functions_by_id.end())
                throw RpcError{-32001, "A function assigned to the generated implementation could not be loaded."};
            if (replacement_sources != nullptr) {
                if (const auto prepared = replacement_sources->find(member.entity_id);
                    prepared != replacement_sources->end()) {
                    if (!prepared->second)
                        throw RpcError{-32001,
                                       "A prepared function artifact is unavailable for implementation output."};
                    const auto& artifact = *prepared->second;
                    input.function_artifacts.push_back(
                        {member.entity_id,
                         omit_intra_file_callee_includes(artifact.source, artifact.callee_dependencies),
                         artifact.signature,
                         resolved_function_namespace(*function->second)});
                    continue;
                }
            }
            if (replacement_member && *replacement_member == member && !replacement_text.empty()) {
                input.function_artifacts.push_back(
                    {member.entity_id, std::string{replacement_text}, function->second->signature,
                     resolved_function_namespace(*function->second)});
                continue;
            }
            const auto artifact = generated_function_artifact(*function->second, nullptr, nullptr, query, nullptr,
                                                              queue_missing_function_artifacts, false,
                                                              source::GeneratedFunctionArtifactBuildMode::source_text);
            if (!artifact || artifact->source.empty())
                throw MissingGeneratedFunctionArtifact{member.entity_id, "implementation"};
            input.function_artifacts.push_back(
                {member.entity_id,
                 omit_intra_file_callee_includes(artifact->source, artifact->callee_dependencies), artifact->signature,
                 resolved_function_namespace(*function->second)});
            function_artifact_source_bytes += artifact->source.size();
            for (const auto& callee : artifact->callee_dependencies) {
                if (functions_by_id.contains(callee.function_id) || callee.header_path.empty())
                    continue;
                const std::filesystem::path callee_header{callee.header_path};
                if (callee_header.is_absolute() || callee_header.has_root_name() || callee_header.has_root_directory() ||
                    callee_header.extension() != ".h" ||
                    std::ranges::any_of(callee_header, [](const auto& component) {
                        return component == "." || component == "..";
                    }))
                    throw RpcError{-32001, "A function source artifact contains an invalid callee header path."};
                const auto relative_path = callee_header.lexically_normal().generic_string();
                if (!dependency_header_paths.emplace(relative_path).second)
                    continue;
                core::GeneratedSourceFile dependency;
                dependency.id = "generated-source:" + relative_path;
                dependency.relative_path = relative_path;
                dependency.kind = core::GeneratedSourceFileKind::header;
                input.dependency_files.push_back(std::move(dependency));
            }
        }
        function_artifact_span.attribute("recode.source.file.artifact_count",
                                         static_cast<std::int64_t>(input.function_artifacts.size()));
        function_artifact_span.attribute("recode.source.file.artifact_source_bytes",
                                         static_cast<std::int64_t>(function_artifact_source_bytes));
        function_artifact_span.result("source_text_artifacts_loaded");
        function_artifact_span.end();

        std::set<std::string, std::less<>> referenced_function_headers;
        for (const auto& artifact : input.function_artifacts) {
            std::istringstream lines{artifact.source};
            std::string line;
            while (std::getline(lines, line)) {
                const auto first = line.find_first_not_of(" \t");
                if (first == std::string::npos || !std::string_view{line}.substr(first).starts_with("#include"))
                    continue;
                const auto include = std::string_view{line}.substr(first);
                const auto quote_start = include.find('"');
                const auto quote_end = quote_start == std::string_view::npos ? std::string_view::npos
                                                                             : include.find('"', quote_start + 1U);
                if (quote_start == std::string_view::npos || quote_end == std::string_view::npos)
                    continue;
                auto path = std::filesystem::path{include.substr(quote_start + 1U, quote_end - quote_start - 1U)}
                                .generic_string();
                if (path.starts_with("functions/") && path.ends_with(".h"))
                    referenced_function_headers.emplace(std::move(path));
            }
        }
        std::unordered_set<std::string> known_function_header_paths;
        known_function_header_paths.reserve(input.dependency_files.size());
        for (const auto& dependency : input.dependency_files)
            known_function_header_paths.emplace(std::filesystem::path{dependency.relative_path}.generic_string());
        std::vector<std::string> unresolved_header_paths;
        unresolved_header_paths.reserve(referenced_function_headers.size());
        for (const auto& path : referenced_function_headers)
            if (!known_function_header_paths.contains(path))
                unresolved_header_paths.push_back(path);
        constexpr auto include_batch_size = core::contracts::maximum_generated_source_file_path_lookup_count;
        for (std::size_t offset{}; offset < unresolved_header_paths.size(); offset += include_batch_size) {
            const auto count = std::min(include_batch_size, unresolved_header_paths.size() - offset);
            const auto summaries = query->generated_source_file_summaries_by_path(
                std::span<const std::string>{unresolved_header_paths}.subspan(offset, count));
            if (!summaries)
                throw RpcError{-32001, "Unable to resolve function include identities for the generated "
                                       "implementation: " +
                                           summaries.error().message};
            for (const auto& summary : *summaries) {
                if (summary.kind != core::GeneratedSourceFileKind::header)
                    throw RpcError{-32001, "A generated function include resolved to a non-header file."};
                if (!added_header_ids.emplace(summary.id).second)
                    continue;
                core::GeneratedSourceFile dependency;
                dependency.id = summary.id;
                dependency.relative_path = summary.relative_path;
                dependency.kind = summary.kind;
                input.dependency_files.push_back(std::move(dependency));
            }
        }

        prepare_span.attribute("recode.source.file.function_count", static_cast<std::int64_t>(input.functions.size()));
        prepare_span.attribute("recode.source.file.artifact_count",
                               static_cast<std::int64_t>(input.function_artifacts.size()));
        prepare_span.attribute("recode.source.file.dependency_file_count",
                               static_cast<std::int64_t>(input.dependency_files.size()));
        prepare_span.result("inputs_ready");
        prepare_span.end();
        const auto& materializer = *context_.materialization_service;
        telemetry::Span materialize_span{"source.function.implementation.materialize",
                                         telemetry::current_operation_id(), telemetry::SpanKind::internal, "source"};
        materialize_span.attribute("recode.source.file.function_count",
                                   static_cast<std::int64_t>(input.functions.size()));
        const auto output = materializer.materialize(input, {});
        materialize_span.result(output ? "materialized" : "failed");
        materialize_span.end();
        if (!output)
            throw RpcError{-32001, "Unable to materialize the generated implementation: " + output.error().message};
        if (output->readiness == core::SourceMaterializationReadiness::native_refresh_required)
            throw RpcError{-32001, "A function assigned to the generated implementation needs native refresh."};
        if (output->files.size() != 1U)
            throw RpcError{-32001, "Source materialization did not return exactly one implementation file."};

        publish_materialized_source_file(output->files.front());
    }
    /// Reads marked function blocks, replaces one block, and writes a file in its stored member order.
    /// Legacy unmarked contents are accepted only for one-member files; this keeps co-located output unambiguous.
    void publish_function_file_layout(const core::GeneratedSourceFile& file,
                                      std::optional<core::GeneratedSourceFileMember> replacement_member = std::nullopt,
                                      std::string_view replacement_text = {},
                                      const std::map<std::string, source::GeneratedArtifactHandle, std::less<>>*
                                          replacement_sources = nullptr,
                                      bool queue_missing_function_artifacts = true,
                                      const std::unordered_set<std::string>* superseded_function_header_paths =
                                          nullptr) const {
        if (file.kind != core::GeneratedSourceFileKind::header &&
            file.kind != core::GeneratedSourceFileKind::implementation)
            throw RpcError{-32602, "Function members require a generated .h or .cpp file."};
        auto& stripes = source_file_publication_stripes();
        std::scoped_lock path_publication_lock{
            stripes[std::hash<std::string_view>{}(file.relative_path) % stripes.size()]};
        if (file.kind == core::GeneratedSourceFileKind::header &&
            (file.group_by_namespace || std::ranges::any_of(file.members, [](const auto& member) {
                 return member.entity_kind != core::GeneratedSourceEntityKind::function;
             }))) {
            static_cast<void>(publish_mixed_header_file_layout(file, replacement_member, replacement_text, true,
                                                               nullptr, queue_missing_function_artifacts));
            mark_function_file_members_materialized(file);
            return;
        }
        const bool single_function_replacement =
            file.kind == core::GeneratedSourceFileKind::implementation && !file.group_by_namespace &&
            file.members.size() == 1U && replacement_member && *replacement_member == file.members.front() &&
            !replacement_text.empty() && replacement_sources == nullptr;
        if (file.kind == core::GeneratedSourceFileKind::implementation && !single_function_replacement) {
            publish_grouped_function_implementation_file(file, replacement_member, replacement_text,
                                                         replacement_sources, queue_missing_function_artifacts,
                                                         superseded_function_header_paths);
            mark_function_file_members_materialized(file);
            return;
        }
        for (const auto& member : file.members)
            if (member.entity_kind != core::GeneratedSourceEntityKind::function ||
                member.role != (file.kind == core::GeneratedSourceFileKind::header
                                    ? core::GeneratedSourceEntityRole::declaration
                                    : core::GeneratedSourceEntityRole::definition))
                throw RpcError{-32602, "Function files currently require role-compatible function members."};

        const auto target = std::filesystem::path{context_.project_state.descriptor.rootPath} / "recode" /
                            std::filesystem::path{file.relative_path};
        std::error_code error;
        std::filesystem::create_directories(target.parent_path(), error);
        if (error)
            throw RpcError{-32001, "Unable to create the generated function-file directory: " + error.message()};
        std::string current;
        {
            std::ifstream input{target, std::ios::binary};
            if (input)
                current.assign(std::istreambuf_iterator<char>{input}, std::istreambuf_iterator<char>{});
            else if (std::filesystem::exists(target, error) && !error)
                throw RpcError{-32001, "Unable to read the existing generated function file."};
            error.clear();
        }

        constexpr std::string_view marker_prefix{"// <recode-function id=\""};
        constexpr std::string_view marker_suffix{"\">"};
        constexpr std::string_view marker_end{"// </recode-function>"};
        std::map<std::string, std::string> blocks;
        std::size_t cursor{};
        while (cursor < current.size()) {
            const auto line_end = current.find('\n', cursor);
            const auto end = line_end == std::string::npos ? current.size() : line_end;
            const auto line = std::string_view{current}.substr(cursor, end - cursor);
            const auto marker = line.find(marker_prefix);
            if (marker == std::string_view::npos) {
                cursor = line_end == std::string::npos ? current.size() : line_end + 1U;
                continue;
            }
            const auto id_start = marker + marker_prefix.size();
            const auto id_end = line.find(marker_suffix, id_start);
            if (id_end == std::string_view::npos)
                throw RpcError{-32001, "The generated function file contains a malformed function marker."};
            const std::string id{line.substr(id_start, id_end - id_start)};
            const auto body_start = line_end == std::string::npos ? current.size() : line_end + 1U;
            auto close_start = current.find(marker_end, body_start);
            if (close_start == std::string::npos)
                throw RpcError{-32001, "The generated function file contains an unclosed function marker in " +
                                           target.string() + " for " + id + " (" +
                                           std::to_string(current.size()) + " bytes)."};
            auto body_end = close_start;
            if (body_end > body_start && current[body_end - 1U] == '\n')
                --body_end;
            if (!blocks.emplace(id, current.substr(body_start, body_end - body_start)).second)
                throw RpcError{-32001, "The generated function file contains duplicate function markers."};
            const auto close_line_end = current.find('\n', close_start);
            cursor = close_line_end == std::string::npos ? current.size() : close_line_end + 1U;
        }

        const auto member_count = file.members.size();
        if (blocks.empty() && !current.empty() && member_count == 1U)
            blocks.emplace(file.members.front().entity_id, std::move(current));
        else if (blocks.empty() && !current.empty() && member_count > 1U)
            throw RpcError{-32001, "A populated legacy function file cannot be safely co-located until its function "
                                   "blocks are materialized."};
        if (replacement_member) {
            if (replacement_text.empty())
                throw RpcError{-32602, "A generated function block cannot be empty."};
            blocks.insert_or_assign(replacement_member->entity_id, std::string{replacement_text});
        }
        if (replacement_sources != nullptr)
            for (const auto& [function_id, artifact] : *replacement_sources) {
                if (!artifact || artifact->source.empty())
                    throw RpcError{-32602, "A generated function block cannot be empty."};
                if (std::ranges::any_of(file.members,
                                        [&](const auto& member) { return member.entity_id == function_id; }))
                    blocks.insert_or_assign(function_id, artifact->source);
            }

        std::vector<core::GeneratedSourceFileMember> ordered = file.members;
        // A one-member file has no ordering decision to make. Avoid two redundant metadata-query/snapshot round trips
        // per function (.h and .cpp) during queued materialization; automatic sorting is only needed for co-located
        // members.
        if (file.order_mode == core::GeneratedSourceOrderMode::automatic && ordered.size() > 1U) {
            std::vector<std::string> ids;
            ids.reserve(ordered.size());
            for (const auto& member : ordered)
                ids.push_back(member.entity_id);
            std::map<std::string, std::string> names;
            constexpr std::size_t metadata_batch_size{500U};
            const auto query = context_.project_state.facade ? context_.project_state.facade->query() : nullptr;
            for (std::size_t offset{}; query && offset < ids.size(); offset += metadata_batch_size) {
                const auto count = std::min(metadata_batch_size, ids.size() - offset);
                const auto page =
                    query->function_metadata_by_identity(std::span<const std::string>{ids}.subspan(offset, count));
                if (!page)
                    throw RpcError{-32001, "Unable to sort generated function members: " + page.error().message};
                for (const auto& item : *page)
                    names.emplace(item.identity.value(), item.name);
            }
            std::ranges::stable_sort(ordered, [&](const auto& left, const auto& right) {
                const auto left_name = names.find(left.entity_id);
                const auto right_name = names.find(right.entity_id);
                const auto left_key =
                    left_name == names.end() ? std::string_view{left.entity_id} : std::string_view{left_name->second};
                const auto right_key = right_name == names.end() ? std::string_view{right.entity_id}
                                                                 : std::string_view{right_name->second};
                return std::tie(left_key, left.entity_id) < std::tie(right_key, right.entity_id);
            });
        }
        std::string rendered;
        for (const auto& member : ordered) {
            const auto block = blocks.find(member.entity_id);
            if (block == blocks.end())
                throw RpcError{-32001, "Generated function file is missing member " + member.entity_id};
            rendered += "// <recode-function id=\"" + member.entity_id + "\">\n";
            rendered += block->second;
            if (!rendered.ends_with('\n'))
                rendered.push_back('\n');
            rendered += std::string{marker_end} + "\n\n";
        }
        source::GeneratedSourceRepository::write_generated(target, rendered, error);
        if (error)
            throw RpcError{-32001, "Unable to publish the generated function file: " + error.message()};
        publish_raw_source_file(file, rendered);
        mark_function_file_members_materialized(file);
    }

    /// Records a bounded recent marker after one complete function-owned file was published.
    /// Source-tree inventory still checks that both assigned role paths exist before reporting a function complete.
    void mark_function_file_members_materialized(const core::GeneratedSourceFile& file) const {
        for (const auto& member : file.members)
            if (member.entity_kind == core::GeneratedSourceEntityKind::function)
                context_.source_state.materialized_function_ids.insert(member.entity_id);
    }

    /// Produces the readonly declaration header corresponding to one generated function implementation.
    /// @param function Function identity or snapshot to process.
    /// @param source Source text to inspect or transform.
    /// @param signature Function signature to assign or inspect.
    /// @param project_query Optional query used when no cached source metadata was supplied.
    /// @param metadata Optional revision-matched type and file snapshot that avoids full project enumeration.
    [[nodiscard]] std::string
    generated_function_header(const core::FunctionSnapshot& function, std::string_view source,
                              const std::optional<core::FunctionSignature>& signature,
                              std::shared_ptr<const core::contracts::IProjectQuery> project_query = {},
                              std::shared_ptr<const SourceProjectMetadata> metadata = {}) const {
        if (!metadata) {
            if (!project_query && context_.project_state.facade)
                project_query = context_.project_state.facade->query();
            auto render_context = generated_source_text_context(project_query, {}, false, false);
            const auto query = project_query ? project_query->pinned_snapshot() : nullptr;
            if (query) {
                const auto primitive = query->data_type_file("type-file.primitives");
                if (!primitive)
                    throw RpcError{-32001,
                                   "Unable to resolve the generated primitive header: " + primitive.error().message};
                if (primitive->has_value())
                    render_context.data_type_files.push_back(std::move(**primitive));
            }
            return source::GeneratedSourceTextBuilder::render_function_header(function, source, signature,
                                                                              render_context);
        }
        return source::GeneratedSourceTextBuilder::render_function_header(
            function, source, signature, generated_source_text_context(std::move(project_query), std::move(metadata)));
    }

    /// Reads one marked function block and records its exact generated-file line offset.
    /// @param path Generated document that contains the marked function block.
    /// @param function_id Stable identity embedded in the block's opening marker.
    /// @param maximum_bytes Maximum accepted generated document and retained block size.
    /// @param maximum_lines Maximum accepted generated document line count.
    /// @return The zero-based line immediately after the marker and the bounded block contents.
    [[nodiscard]] static std::optional<std::pair<std::uint32_t, std::string>>
    read_bounded_generated_function_member(std::string_view path, std::string_view function_id,
                                           std::uintmax_t maximum_bytes, std::size_t maximum_lines) {
        std::error_code size_error;
        const auto file_size = std::filesystem::file_size(std::filesystem::path{path}, size_error);
        if (size_error || file_size > maximum_bytes || file_size > std::numeric_limits<std::size_t>::max())
            return std::nullopt;
        std::ifstream input{std::filesystem::path{path}, std::ios::binary};
        if (!input)
            return std::nullopt;
        const auto marker = "// <recode-function id=\"" + std::string{function_id} + "\">";
        constexpr std::string_view closing_marker{"// </recode-function>"};
        std::string line;
        std::string member_source;
        std::uint64_t line_number{};
        std::optional<std::uint32_t> line_offset;
        while (std::getline(input, line)) {
            if (line_number >= maximum_lines)
                return std::nullopt;
            if (!line.empty() && line.back() == '\r')
                line.pop_back();
            if (!line_offset) {
                if (line == marker) {
                    if (line_number >= std::numeric_limits<std::uint32_t>::max())
                        return std::nullopt;
                    line_offset = static_cast<std::uint32_t>(line_number + 1U);
                }
                ++line_number;
                continue;
            }
            if (line == closing_marker)
                return std::pair{*line_offset, std::move(member_source)};
            const auto maximum_size = static_cast<std::size_t>(maximum_bytes);
            if (line.size() >= maximum_size || member_source.size() > maximum_size - line.size() - 1U)
                return std::nullopt;
            member_source.append(line);
            member_source.push_back('\n');
            ++line_number;
        }
        return std::nullopt;
    }

    /// Finds the source-line base for a marked function block; unmarked single-function legacy files start at line
    /// zero.
    [[nodiscard]] static std::uint32_t function_file_member_line_offset(std::string_view path,
                                                                        std::string_view function_id) {
        std::ifstream input{std::filesystem::path{path}, std::ios::binary};
        if (!input)
            return 0U;
        const auto marker = "// <recode-function id=\"" + std::string{function_id} + "\">";
        std::string line;
        std::uint64_t line_number{};
        while (std::getline(input, line)) {
            if (!line.empty() && line.back() == '\r')
                line.pop_back();
            if (line == marker)
                return line_number < std::numeric_limits<std::uint32_t>::max()
                           ? static_cast<std::uint32_t>(line_number + 1U)
                           : 0U;
            ++line_number;
        }
        return 0U;
    }

    /// Reads one bounded generated file so the source service can align maps against its exact published bytes.
    /// @param path Selected generated file; callers already resolved its stable function-file identity.
    /// @param maximum_bytes Upper bound for bytes retained by this source-map operation.
    /// @return Exact file contents, or no value when the file is unavailable or outside the explicit bound.
    [[nodiscard]] static std::optional<std::string> read_bounded_generated_source(std::string_view path,
                                                                                  std::uintmax_t maximum_bytes) {
        std::error_code size_error;
        const auto file_size = std::filesystem::file_size(std::filesystem::path{path}, size_error);
        if (size_error || file_size > maximum_bytes || file_size > std::numeric_limits<std::size_t>::max())
            return std::nullopt;
        std::ifstream input{std::filesystem::path{path}, std::ios::binary};
        if (!input)
            return std::nullopt;
        std::string contents(static_cast<std::size_t>(file_size), '\0');
        input.read(contents.data(), static_cast<std::streamsize>(contents.size()));
        if (input.gcount() != static_cast<std::streamsize>(contents.size()))
            return std::nullopt;
        return contents;
    }

    /// Finds the function's actual definition rather than a recursive call with the same spelling.
    /// @param source Standalone generated source used to build the artifact's source map.
    /// @param function_name Sanitized or namespace-qualified name emitted in the C++ declaration.
    /// @param search_start First candidate byte in the source.
    /// @return Byte offset of the definition name, or npos when the definition is not present.
    [[nodiscard]] static std::size_t
    find_function_definition_name(std::string_view source, std::string_view function_name, std::size_t search_start) {
        constexpr std::array non_declaration_prefixes{
            std::string_view{"if"},       std::string_view{"else"},          std::string_view{"while"},
            std::string_view{"for"},      std::string_view{"switch"},        std::string_view{"case"},
            std::string_view{"return"},   std::string_view{"co_return"},     std::string_view{"throw"},
            std::string_view{"new"},      std::string_view{"delete"},        std::string_view{"sizeof"},
            std::string_view{"decltype"}, std::string_view{"static_assert"},
        };
        for (auto offset = find_function_declaration_name(source, function_name, search_start);
             offset != std::string_view::npos;
             offset = find_function_declaration_name(source, function_name, offset + function_name.size())) {
            const auto line_start = source.rfind('\n', offset);
            auto prefix = source.substr(line_start == std::string_view::npos ? 0U : line_start + 1U,
                                        offset - (line_start == std::string_view::npos ? 0U : line_start + 1U));
            const auto first = prefix.find_first_not_of(" \t\r");
            if (first == std::string_view::npos)
                continue; // A bare `name(...)` line is a call, not a C++ function definition.
            prefix.remove_prefix(first);
            const auto prefix_end =
                prefix.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_");
            const auto first_token = prefix.substr(0U, prefix_end);
            if (std::ranges::find(non_declaration_prefixes, first_token) != non_declaration_prefixes.end())
                continue;

            const auto open_parenthesis = source.find('(', offset + function_name.size());
            if (open_parenthesis == std::string_view::npos)
                continue;
            std::size_t parenthesis_depth{};
            bool in_string{};
            bool in_character{};
            bool escaped{};
            for (auto cursor = open_parenthesis; cursor < source.size(); ++cursor) {
                const auto value = source[cursor];
                if (in_string || in_character) {
                    if (escaped) {
                        escaped = false;
                        continue;
                    }
                    if (value == '\\') {
                        escaped = true;
                        continue;
                    }
                    if ((in_string && value == '"') || (in_character && value == '\''))
                        in_string = in_character = false;
                    continue;
                }
                if (value == '"') {
                    in_string = true;
                    continue;
                }
                if (value == '\'') {
                    in_character = true;
                    continue;
                }
                if (value == '(')
                    ++parenthesis_depth;
                else if (value == ')' && parenthesis_depth != 0U && --parenthesis_depth == 0U) {
                    const auto body = source.find('{', cursor + 1U);
                    const auto prototype_end = source.find(';', cursor + 1U);
                    if (body != std::string_view::npos &&
                        (prototype_end == std::string_view::npos || body < prototype_end))
                        return offset;
                    break;
                }
            }
        }
        return std::string_view::npos;
    }

    /// Aligns a standalone artifact map to its actual definition line after the file renderer coalesces includes
    /// and inserts generated-file markers. It streams the physical file and retains no document-sized buffer.
    [[nodiscard]] static std::uint32_t function_file_source_line_offset(std::string_view path,
                                                                        std::string_view function_id,
                                                                        std::string_view source,
                                                                        std::string_view emitted_function_name) {
        std::ifstream input{std::filesystem::path{path}, std::ios::binary};
        if (!input)
            return 0U;
        const auto marker = "// <recode-function id=\"" + std::string{function_id} + "\">";
        std::string line;
        std::uint64_t line_number{};
        bool inside_member{};
        std::optional<std::uint64_t> marker_offset;
        while (std::getline(input, line)) {
            if (!line.empty() && line.back() == '\r')
                line.pop_back();
            if (!inside_member) {
                if (line == marker) {
                    inside_member = true;
                    marker_offset = line_number + 1U;
                }
                ++line_number;
                continue;
            }
            if (line.starts_with("// </recode-function>"))
                break;
            if (emitted_function_name.empty() ||
                find_function_definition_name(line, emitted_function_name, 0U) == std::string_view::npos) {
                ++line_number;
                continue;
            }
            const auto source_name_offset = find_function_definition_name(source, emitted_function_name, 0U);
            if (source_name_offset == std::string_view::npos)
                break;
            const auto source_line =
                static_cast<std::uint64_t>(std::count(source.begin(), source.begin() + source_name_offset, '\n'));
            return line_number >= source_line && line_number - source_line <= std::numeric_limits<std::uint32_t>::max()
                       ? static_cast<std::uint32_t>(line_number - source_line)
                   : marker_offset && *marker_offset <= std::numeric_limits<std::uint32_t>::max()
                       ? static_cast<std::uint32_t>(*marker_offset)
                       : 0U;
        }
        return marker_offset && *marker_offset <= std::numeric_limits<std::uint32_t>::max()
                   ? static_cast<std::uint32_t>(*marker_offset)
                   : 0U;
    }

    /// Shifts the top-level source ranges in one bounded source-map page by a generated-file block offset.
    static void shift_source_map_ranges(JsonValue::Array& values, std::uint32_t line_offset) {
        if (line_offset == 0U)
            return;
        for (auto& value : values) {
            if (!value.is_object())
                continue;
            auto* range = value.find("range");
            if (range == nullptr || !range->is_object())
                continue;
            for (const auto key : {std::string_view{"startLine"}, std::string_view{"endLine"}}) {
                auto* line = range->find(key);
                if (line == nullptr || !line->is_number() || line->integer() < 0)
                    continue;
                const auto number = static_cast<std::uint64_t>(line->integer());
                if (number <= static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()) - line_offset)
                    *line = static_cast<std::int64_t>(number + line_offset);
            }
        }
    }

    /// Transforms standalone source coordinates into coordinates within one filtered generated-file member block.
    static void remap_source_map_ranges(JsonValue::Array& values, std::span<const std::uint32_t> line_map,
                                        std::uint32_t line_offset) {
        for (auto& value : values) {
            if (!value.is_object())
                continue;
            auto* range = value.find("range");
            if (range == nullptr || !range->is_object())
                continue;
            for (const auto key : {std::string_view{"startLine"}, std::string_view{"endLine"}}) {
                auto* line = range->find(key);
                if (line == nullptr || !line->is_number() || line->integer() < 0 ||
                    static_cast<std::uint64_t>(line->integer()) >= line_map.size())
                    continue;
                const auto mapped =
                    static_cast<std::uint64_t>(line_map[static_cast<std::size_t>(line->integer())]) + line_offset;
                if (mapped <= static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))
                    *line = static_cast<std::int64_t>(mapped);
            }
        }
    }

    /// Creates a source-map DTO for a known function document without searching every function path.
    /// @param function Function identity or snapshot to process.
    /// @param path Filesystem path of the selected artifact or resource.
    /// @param include_high_pcode_source_nodes Whether the response includes source-node mappings for high P-code.
    /// @param include_namespace_entries Whether to map namespace wrappers for an explicitly selected grouped member.
    [[nodiscard]] JsonValue generated_function_source_map(const core::FunctionSnapshot& function, std::string_view path,
                                                          bool include_high_pcode_source_nodes = false,
                                                          bool include_namespace_entries = false) const {
        auto response = generated_function_source_map(function, path, generated_function_artifact(function),
                                                      include_high_pcode_source_nodes);
        if (include_namespace_entries && std::filesystem::path{path}.extension() == ".h")
            append_grouped_function_namespace_source_map_entries(response, function, path);
        return response;
    }

    /// Adds bounded namespace-wrapper mappings for the selected member of one grouped generated header.
    /// @param response One selected function's existing source-map response.
    /// @param function Canonical function whose namespace identifies the emitted wrapper prefixes.
    /// @param path Exact generated header path already validated by the source-map request.
    void append_grouped_function_namespace_source_map_entries(JsonValue& response,
                                                               const core::FunctionSnapshot& function,
                                                               std::string_view path) const {
        if (function.namespace_name.empty() || !response.is_object())
            return;
        auto* response_entries = response.find("entries");
        if (response_entries == nullptr || !response_entries->is_array())
            return;

        constexpr std::uintmax_t maximum_document_bytes = 16U * 1024U * 1024U;
        constexpr std::size_t maximum_document_lines = 250000U;
        const auto source = read_bounded_generated_source(path, maximum_document_bytes);
        if (!source)
            return;
        const auto line_count = source->empty() ? 0U : 1U + static_cast<std::size_t>(std::ranges::count(*source, '\n'));
        if (line_count > maximum_document_lines)
            return;

        const auto live_query = context_.project_state.facade ? context_.project_state.facade->query() : nullptr;
        std::string current_path = function.namespace_name;
        if (live_query && !function.namespace_id.empty()) {
            const auto path = live_query->namespace_path_by_id_checked(function.namespace_id);
            if (!path)
                throw RpcError{-32001, "Unable to resolve namespace source-map identity: " + path.error().message};
            if (path->has_value())
                current_path = **path;
        }
        if (current_path.empty())
            return;
        const auto source_text_context = generated_source_text_context(live_query, {}, false, false);
        const auto emitted_path = source_text_context.source_namespace_name
                                      ? source_text_context.source_namespace_name(function.namespace_name)
                                      : source::TypeRendering::source_namespace_name(current_path);
        if (emitted_path.empty())
            return;

        auto relative_path = std::filesystem::path{path}.generic_string();
        const auto generated_root = std::filesystem::path{context_.project_state.descriptor.rootPath} / "recode";
        const std::filesystem::path candidate{relative_path};
        if (candidate.is_absolute()) {
            std::error_code relative_error;
            relative_path = std::filesystem::relative(candidate, generated_root, relative_error).generic_string();
            if (relative_error)
                return;
        } else if (relative_path.starts_with("recode/")) {
            relative_path.erase(0U, std::string_view{"recode/"}.size());
        }
        if (relative_path.empty() || relative_path.starts_with("../") || relative_path == "..")
            return;

        auto file_id = function.key.entity.value() + ".source-map";
        if (live_query) {
            const auto pinned_query = live_query->pinned_snapshot();
            if (pinned_query) {
                const auto selected_file = pinned_query->generated_source_file_by_path(relative_path);
                if (!selected_file)
                    throw RpcError{-32001, "Unable to resolve grouped namespace-map file identity: " +
                                               selected_file.error().message};
                if (selected_file->has_value())
                    file_id = selected_file->value().id;
            }
        }
        const core::SourceMaterializationNamespaceMapRequest request{
            .source = *source,
            .current_namespace_path = current_path,
            .emitted_namespace_path = emitted_path,
            .context = core::SourceMaterializationSourceMapContext{
                .file_id = std::move(file_id),
                .relative_path = relative_path,
                .file_generation = source_version(),
                .namespace_id_by_current_path = [live_query](std::string_view path)
                    -> std::optional<core::NamespaceId> {
                    if (!live_query)
                        return std::nullopt;
                    const auto id = live_query->namespace_id_by_current_path_checked(path);
                    if (!id)
                        throw RpcError{-32001, "Unable to resolve namespace source-map path: " + id.error().message};
                    return *id;
                },
            },
        };
        const auto mapped = context_.materialization_service->map_namespace_declarations(request);
        if (!mapped)
            throw RpcError{-32001, "Grouped namespace source mapping failed: " + mapped.error().message};
        for (const auto& entry : *mapped)
            response_entries->array().emplace_back(object({
                {"range", source_range(entry.start_line, entry.start_column, entry.end_line, entry.end_column)},
                {"entityType", "namespace"},
                {"entityId", entry.entity_id},
                {"namespaceId", entry.namespace_id.value()},
                {"name", entry.name},
                {"editTarget", entry.edit_target},
                {"namespacePath", entry.namespace_path},
            }));
    }

    /// Creates a function source map from an artifact already pinned by the caller.
    /// @param function Function identity or snapshot to process.
    /// @param path Filesystem path of the selected artifact or resource.
    /// @param artifact Immutable artifact already loaded for the same function.
    /// @param include_high_pcode_source_nodes Whether the response includes source-node mappings for high P-Code.
    [[nodiscard]] JsonValue generated_function_source_map(const core::FunctionSnapshot& function, std::string_view path,
                                                          GeneratedArtifactHandle artifact,
                                                          bool include_high_pcode_source_nodes = false) const {
        JsonValue::Array entries;
        JsonValue::Array mappings;
        JsonValue::Array coverage_mappings;
        std::string source_for_line_map;
        const bool is_header = std::filesystem::path(path).extension() == ".h";
        if (!artifact)
            throw RpcError{-32001, "Generated function artifact could not be pinned for source-map generation"};
        const auto live_query = context_.project_state.facade ? context_.project_state.facade->query() : nullptr;
        const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
        const auto source_text_context = generated_source_text_context(query, {}, false, false);
        if (is_header) {
            const auto header = generated_function_header(function, artifact->source, artifact->signature);
            source_for_line_map = header;
            // Use the canonical ABI that generated the declaration before trying to reconstruct it from C++ text.
            // Re-parsing a collision-safe source alias such as `engine::Ped_*` can produce a transient type ID that
            // has no SQLite descriptor, leaving the declaration's type token without an editable source-map entry.
            auto signature = artifact->signature ? artifact->signature : function.signature;
            if (!signature)
                signature = function_signature_for_source(function, artifact->source, {}, nullptr, true);
            if (!signature)
                signature = recovered_parameter_signature(artifact->entries, function.key.entity.value());
            const auto comments = artifact->signature ? function_comment_text(*artifact->signature) : std::string{};
            const auto comments_offset = comments.empty() ? std::string::npos : header.find(comments);
            const auto declaration_search_start =
                comments_offset == std::string::npos ? 0U : comments_offset + comments.size();
            const auto header_path = std::filesystem::path{path}.generic_string();
            append_function_declaration_source_map_entries(
                entries, function, signature, header, declaration_search_start, query, header_path,
                artifact->signature ? std::addressof(*artifact->signature) : nullptr, true, true,
                &source_text_context);
        } else {
            source_for_line_map = artifact->source;
            entries = artifact->entries;
            const bool has_declaration_map = std::ranges::any_of(entries, [&](const auto& entry) {
                if (!entry.is_object())
                    return false;
                const auto* entity_id = entry.find("entityId");
                const auto* edit_target = entry.find("editTarget");
                return entity_id != nullptr && entity_id->is_string() &&
                       entity_id->string() == function.key.entity.value() && edit_target != nullptr &&
                       edit_target->is_string() && edit_target->string() == "prototype";
            });
            auto signature = function_signature_for_source(function, artifact->source, {}, nullptr, true);
            if (!signature)
                signature = artifact->signature ? artifact->signature : function.signature;
            if (!signature)
                signature = recovered_parameter_signature(entries, function.key.entity.value());
            if (!has_declaration_map || signature) {
                append_function_declaration_source_map_entries(
                    entries, function, signature, artifact->source, 0U, query,
                    std::filesystem::path{path}.generic_string(),
                    artifact->signature ? std::addressof(*artifact->signature) : nullptr, !has_declaration_map,
                    !has_declaration_map, &source_text_context);
            }
            // Global type selections are session overlays, so patch their source-map DTOs without rebuilding a
            // potentially expensive function artifact just to move a type range to the selected canonical type.
            if (!context_.source_state.global_type_overrides.empty()) {
                const auto live_query =
                    context_.project_state.facade ? context_.project_state.facade->query() : nullptr;
                const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
                for (auto& entry : entries) {
                    if (!entry.is_object())
                        continue;
                    const auto* entity_type = entry.find("entityType");
                    const auto* entity_id = entry.find("entityId");
                    if (entity_type == nullptr || !entity_type->is_string() || entity_type->string() != "global" ||
                        entity_id == nullptr || !entity_id->is_string())
                        continue;
                    const auto override = context_.source_state.global_type_overrides.find(entity_id->string());
                    if (override == context_.source_state.global_type_overrides.end())
                        continue;
                    entry.object().insert_or_assign("typeId", override->second);
                    if (query) {
                        if (const auto type = query->data_type(override->second))
                            entry.object().insert_or_assign("typeKind", type_wire_kind(type->kind));
                    }
                }
            }
            // New artifacts already carry typed service-produced declaration maps. Older in-memory artifact
            // variants are repaired above before the editor-facing ranges are shifted into the physical file.
            mappings = artifact->instruction_mappings;
            coverage_mappings = artifact->instruction_coverage_mappings;
        }
        bool grouped_member{};
        bool strip_member_namespace{};
        if (query) {
            auto relative_path = std::string{path};
            std::ranges::replace(relative_path, '\\', '/');
            const auto generated_root = std::filesystem::path{context_.project_state.descriptor.rootPath} / "recode";
            const std::filesystem::path candidate{relative_path};
            if (candidate.is_absolute()) {
                std::error_code relative_error;
                relative_path = std::filesystem::relative(candidate, generated_root, relative_error).generic_string();
                if (relative_error)
                    relative_path.clear();
            } else if (relative_path.starts_with("recode/")) {
                relative_path.erase(0U, std::string_view{"recode/"}.size());
            }
            if (!relative_path.empty()) {
                const auto layout = query->generated_source_file_by_path(relative_path);
                if (layout && layout->has_value()) {
                    const auto& file = layout->value();
                    grouped_member =
                        file.kind == core::GeneratedSourceFileKind::implementation
                            ? file.group_by_namespace
                            : file.group_by_namespace || std::ranges::any_of(file.members, [](const auto& member) {
                                  return member.entity_kind != core::GeneratedSourceEntityKind::function;
                              });
                    strip_member_namespace = file.group_by_namespace;
                }
            }
        }
        const auto source_map_signature = artifact->signature ? artifact->signature : function.signature;
        const auto emitted_function_name = TypeRendering::source_function_declaration_name(
            function.name, function.namespace_name, source_map_signature && source_map_signature->this_call);
        if (grouped_member) {
            const auto signature = artifact->signature ? artifact->signature : function.signature;
            const bool member_function = signature && signature->this_call;
            const auto qualified =
                TypeRendering::source_qualified_function_name(function.name, function.namespace_name);
            const auto separator = qualified.rfind("::");
            const auto name_space =
                !member_function && separator != std::string::npos ? qualified.substr(0U, separator) : std::string{};
            constexpr std::uintmax_t maximum_document_bytes = 16U * 1024U * 1024U;
            constexpr std::size_t maximum_document_lines = 250000U;
            bool member_remapped{};
            if (const auto member_source = read_bounded_generated_function_member(
                    path, function.key.entity.value(), maximum_document_bytes, maximum_document_lines)) {
                const auto line_map = context_.materialization_service->map_document_source_lines(
                    source_for_line_map, member_source->second, static_cast<std::size_t>(maximum_document_bytes),
                    maximum_document_lines);
                if (line_map) {
                    remap_source_map_ranges(entries, *line_map, member_source->first);
                    remap_source_map_ranges(mappings, *line_map, member_source->first);
                    remap_source_map_ranges(coverage_mappings, *line_map, member_source->first);
                    member_remapped = true;
                }
            }
            if (!member_remapped) {
                // Keep older unmarked or oversized files navigable using the renderer's bounded composition map.
                const auto line_offset = function_file_member_line_offset(path, function.key.entity.value());
                const auto line_map = context_.materialization_service->map_composed_member_source_lines(
                    core::SourceMaterializationComposedMemberLineMapRequest{
                        .source = source_for_line_map,
                        .header = is_header,
                        .strip_namespace = strip_member_namespace,
                        .name_space = name_space,
                    });
                if (!line_map)
                    throw RpcError{-32001, "Unable to map composed source member lines: " + line_map.error().message};
                remap_source_map_ranges(entries, *line_map, line_offset);
                remap_source_map_ranges(mappings, *line_map, line_offset);
                remap_source_map_ranges(coverage_mappings, *line_map, line_offset);
            }
        } else {
            constexpr std::uintmax_t maximum_document_bytes = 16U * 1024U * 1024U;
            constexpr std::size_t maximum_document_lines = 250000U;
            const auto published_source = read_bounded_generated_source(path, maximum_document_bytes);
            const auto& materializer = *context_.materialization_service;
            const auto line_map =
                published_source
                    ? materializer.map_document_source_lines(source_for_line_map, *published_source,
                                                             maximum_document_bytes, maximum_document_lines)
                    : core::Result<std::vector<std::uint32_t>>{std::unexpected(core::Error{
                          core::DiagnosticCode::invalid_argument, "Published generated source is unavailable", {}})};
            if (line_map) {
                remap_source_map_ranges(entries, *line_map, 0U);
                remap_source_map_ranges(mappings, *line_map, 0U);
                remap_source_map_ranges(coverage_mappings, *line_map, 0U);
            } else {
                // Keep navigation available when an oversized or concurrently replaced file cannot be aligned under
                // the source-map byte/line budget; the definition-based line offset remains the bounded fallback.
                const auto line_offset = function_file_source_line_offset(path, function.key.entity.value(),
                                                                          source_for_line_map, emitted_function_name);
                shift_source_map_ranges(entries, line_offset);
                shift_source_map_ranges(mappings, line_offset);
                shift_source_map_ranges(coverage_mappings, line_offset);
            }
        }
        JsonValue::Object response{{"documentPath", std::string{path}},
                                   {"sourceVersion", static_cast<std::int64_t>(source_version())},
                                   {"entries", std::move(entries)},
                                   {"instructionMappings", std::move(mappings)},
                                   {"instructionCoverageMappings", std::move(coverage_mappings)}};
        if (include_high_pcode_source_nodes && std::filesystem::path(path).extension() == ".cpp")
            response.emplace("highPcodeSourceNodes", artifact->high_pcode_source_nodes);
        return JsonValue{std::move(response)};
    }

    /// Builds one source-map response through the source-mapping service while borrowing canonical project snapshots.
    /// @param params JSON-RPC parameter object supplied by the caller.
    /// @param pinned_query Immutable project query to reuse when a parent operation already selected its revision.
    /// @param search_request_id Optional parent Global Search request identifier for trace-level attribution.
    [[nodiscard]] JsonValue
    source_map(const JsonValue& params, std::shared_ptr<const core::contracts::IProjectQuery> pinned_query = {},
               std::string_view search_request_id = {},
               std::optional<std::pair<std::uint32_t, std::uint32_t>> cursor_position = std::nullopt) const {
        telemetry::Span span{"rpc.source.map", telemetry::current_operation_id(), telemetry::SpanKind::server, "rpc"};
        span.attribute("rpc.method", "source/map");
        if (!search_request_id.empty())
            span.attribute("recode.search.request_id", search_request_id);
        const auto path = required_string(params, "documentPath");
        const auto* type_file_path_value = params.find("typeFileRelativePath");
        if (type_file_path_value != nullptr &&
            (!type_file_path_value->is_string() || type_file_path_value->string().empty() ||
             type_file_path_value->string().size() > 4096U))
            throw RpcError{-32602, "typeFileRelativePath must be a nonempty project-relative path"};
        const auto* include_high_pcode_source_nodes = params.find("includeHighPcodeSourceNodes");
        if (include_high_pcode_source_nodes != nullptr && !include_high_pcode_source_nodes->is_boolean())
            throw RpcError{-32602, "includeHighPcodeSourceNodes must be boolean"};
        const auto* include_global_entries_value = params.find("includeGlobalEntries");
        if (include_global_entries_value != nullptr && !include_global_entries_value->is_boolean())
            throw RpcError{-32602, "includeGlobalEntries must be boolean"};
        const bool include_global_entries =
            include_global_entries_value == nullptr || include_global_entries_value->boolean();
        const auto* selected_function_id = params.find("functionId");
        if (selected_function_id != nullptr &&
            (!selected_function_id->is_string() || selected_function_id->string().empty() ||
             selected_function_id->string().size() > 512U))
            throw RpcError{-32602, "functionId must be a nonempty stable function identity"};
        const auto* selected_function_ids_value = params.find("functionIds");
        std::vector<std::string> selected_function_ids;
        if (selected_function_ids_value != nullptr) {
            if (selected_function_id != nullptr || !selected_function_ids_value->is_array() ||
                selected_function_ids_value->array().empty() ||
                selected_function_ids_value->array().size() >
                    core::contracts::maximum_function_snapshot_identity_batch_size)
                throw RpcError{-32602, "functionIds must contain 1 to 64 identities and cannot accompany functionId"};
            std::unordered_set<std::string> unique_function_ids;
            unique_function_ids.reserve(selected_function_ids_value->array().size());
            for (const auto& value : selected_function_ids_value->array()) {
                if (!value.is_string() || value.string().empty() || value.string().size() > 512U ||
                    !unique_function_ids.insert(value.string()).second)
                    throw RpcError{-32602, "functionIds must contain unique, nonempty function identities"};
                selected_function_ids.push_back(value.string());
            }
        }
        const auto* selected_global_id = params.find("globalId");
        if (selected_global_id != nullptr &&
            (!selected_global_id->is_string() || selected_global_id->string().empty() ||
             selected_global_id->string().size() > 512U))
            throw RpcError{-32602, "globalId must be a nonempty stable symbol identity"};
        const auto* selected_global_line = params.find("globalLine");
        const auto* selected_global_declaration_text = params.find("globalDeclarationText");
        if ((selected_global_line == nullptr) != (selected_global_declaration_text == nullptr))
            throw RpcError{-32602, "globalLine and globalDeclarationText must be supplied together"};
        std::optional<std::pair<std::uint32_t, std::string>> selected_global_declaration;
        if (selected_global_line != nullptr) {
            if (selected_global_id == nullptr || !selected_global_line->is_number() ||
                !selected_global_declaration_text->is_string())
                throw RpcError{-32602, "global declaration hints require globalId, a line number, and source text"};
            const auto zero_based_line = selected_global_line->integer();
            const auto& declaration_text = selected_global_declaration_text->string();
            if (zero_based_line < 0 ||
                static_cast<std::uint64_t>(zero_based_line) >= std::numeric_limits<std::uint32_t>::max() ||
                declaration_text.size() > 16384U || declaration_text.find_first_of("\r\n") != std::string::npos)
                throw RpcError{-32602, "Selected global declaration hint is outside its bounded range"};
            selected_global_declaration.emplace(static_cast<std::uint32_t>(zero_based_line), declaration_text);
        }

        const auto live_query = pinned_query                    ? std::move(pinned_query)
                                : context_.project_state.facade ? context_.project_state.facade->query()
                                                                : nullptr;
        // A source-map request makes a single revision-pinned view available to every nested lookup and renderer.
        // Re-pinning at each helper would reopen SQLite snapshots for one bounded document request.
        const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
        if ((selected_global_id != nullptr || selected_function_id != nullptr || !selected_function_ids.empty()) &&
            !query)
            throw RpcError{-32001, "A project must be open to map selected generated entities."};
        // Only generated type headers need a type-file binding; function and global maps use separate snapshots.
        const auto selected_type_file_path = type_file_path_value != nullptr
                                                 ? std::optional<std::string>{type_file_path_value->string()}
                                                 : GeneratedSourceRepository::type_header_relative_path(
                                                       path, context_.project_state.descriptor.rootPath);
        const auto lookup_mode = !query                                ? "no_project_query"
                                 : type_file_path_value != nullptr     ? "explicit_type_file"
                                 : selected_type_file_path.has_value() ? "derived_type_file"
                                                                       : "non_type_document";
        span.attribute("recode.rpc.source.map.lookup_mode", lookup_mode);
        std::vector<core::DataTypeFileBinding> data_type_files;
        if (query && selected_type_file_path) {
            // Resolve one selected header by its SQLite index instead of copying every generated type-file binding.
            auto selected_file = query->data_type_file_by_path(*selected_type_file_path);
            if (!selected_file)
                throw RpcError{-32001,
                               "Unable to resolve the selected generated type file: " + selected_file.error().message};
            if (*selected_file) {
                if ((**selected_file).relative_path != *selected_type_file_path)
                    throw RpcError{-32602, "The selected generated type path does not match its indexed binding."};
                data_type_files.push_back(std::move(**selected_file));
                const auto target = std::filesystem::path{context_.project_state.descriptor.rootPath} / "recode" /
                                    data_type_files.back().relative_path;
                std::error_code file_error;
                const bool materialized = std::filesystem::is_regular_file(target, file_error);
                // On Windows, filesystem status helpers report a missing path through `ec` instead of returning
                // `false` with a clear code; a selected deferred header is expected to be absent in this branch.
                if (file_error == std::errc::no_such_file_or_directory)
                    file_error.clear();
                if (file_error)
                    throw RpcError{-32001,
                                   "Unable to inspect the selected generated type header: " + file_error.message()};
                if (!materialized) {
                    // A deferred source/tree inventory may omit a valid indexed header. Publish only its owning
                    // binding so F12 does not trigger a project-wide source-tree walk.
                    static_cast<void>(publish_type_header(data_type_files.back().id, {}));
                    span.attribute("recode.source.map.type_header_materialized_on_demand", true);
                }
            } else {
                throw RpcError{-32602, "No indexed generated type header owns the selected path."};
            }
        }
        if (query && selected_global_id != nullptr) {
            if (std::filesystem::path(path).extension() != ".h")
                throw RpcError{-32602, "globalId is only valid for a generated header."};
            const auto requested_global_id = selected_global_id->string();
            const auto declaration_id = canonical_global_symbol_id(query, requested_global_id);
            auto symbol = known_generated_global_symbol(query, declaration_id);
            if (!symbol)
                symbol = known_generated_global_symbol(query, requested_global_id);
            if (!symbol)
                throw RpcError{-32602, "Unknown generated global symbol identity: " + requested_global_id};
            auto effective_name = symbol->name;
            if (const auto rename = context_.source_state.global_renames.find(requested_global_id);
                rename != context_.source_state.global_renames.end() &&
                global_name_override_matches(symbol->name, rename->second))
                effective_name = rename->second.second;
            else if (const auto rename = context_.source_state.global_renames.find(declaration_id);
                     rename != context_.source_state.global_renames.end() &&
                     global_name_override_matches(symbol->name, rename->second))
                effective_name = rename->second.second;
            auto effective_type_id = symbol->type_id;
            if (const auto type_override = context_.source_state.global_type_overrides.find(requested_global_id);
                type_override != context_.source_state.global_type_overrides.end())
                effective_type_id = type_override->second;
            else if (const auto type_override = context_.source_state.global_type_overrides.find(declaration_id);
                     type_override != context_.source_state.global_type_overrides.end())
                effective_type_id = type_override->second;
            if (effective_type_id.empty())
                effective_type_id = primitive_global_type_id(symbol->size);
            if (effective_type_id.empty())
                effective_type_id = "type.uint1";

            // Global declarations use a collision-free C++ spelling that includes the stable project identity.
            // Search and Listing keep the original display name, so resolve the emitted token from the same helper
            // used by the header renderer instead of searching for the unmodified symbol name.
            const auto qualified_emitted_name =
                TypeRendering::source_global_qualified_name(effective_name, symbol->namespace_name, symbol->id);
            const auto emitted_name_separator = qualified_emitted_name.rfind("::");
            const auto emitted_name = emitted_name_separator == std::string::npos
                                          ? qualified_emitted_name
                                          : qualified_emitted_name.substr(emitted_name_separator + 2U);
            const auto find_global_name_token =
                [&](std::string_view line) -> std::optional<std::pair<std::size_t, std::string_view>> {
                if (const auto position = find_identifier(line, emitted_name))
                    return std::pair{*position, std::string_view{emitted_name}};
                // Preserve navigation for imported headers that already contain the original C++ spelling. Newly
                // rendered headers use the stable unique token above; both spellings map to the same symbol ID.
                if (const auto position = find_identifier(line, effective_name))
                    return std::pair{*position, std::string_view{effective_name}};
                return std::nullopt;
            };

            std::string declaration_member_id;
            const auto global_owner =
                generated_global_file_owner(query, requested_global_id, declaration_id, declaration_member_id);
            if (!global_owner)
                throw RpcError{-32602,
                               "The selected global has no generated-file assignment: " + selected_global_id->string()};
            auto normalized_document_path = path;
            std::ranges::replace(normalized_document_path, '\\', '/');
            const auto expected_global_suffix = "/" + global_owner->relative_path;
            if (normalized_document_path != global_owner->relative_path &&
                !normalized_document_path.ends_with(expected_global_suffix))
                throw RpcError{-32602, "The selected global does not belong to the requested generated header."};
            const auto global_path = std::filesystem::path{context_.project_state.descriptor.rootPath} / "recode" /
                                     global_owner->relative_path;
            const auto marker_id = declaration_member_id;
            const auto marker = "// <recode-global id=\"" + marker_id + "\">";
            const auto find_declaration = [&]() -> std::optional<std::pair<std::uint32_t, std::string>> {
                std::ifstream input{global_path, std::ios::binary};
                if (!input)
                    return std::nullopt;
                std::uint64_t line_number{};
                std::string line;
                while (std::getline(input, line)) {
                    if (!line.empty() && line.back() == '\r')
                        line.pop_back();
                    if (line == marker) {
                        // The marker can be followed by generated namespace wrappers before the inline definition.
                        // Stay within this one marker block and skip only those wrappers; the work is bounded by the
                        // selected symbol's namespace depth and never scans the surrounding project inventory.
                        while (std::getline(input, line)) {
                            ++line_number;
                            if (!line.empty() && line.back() == '\r')
                                line.pop_back();
                            if (line == "// </recode-global>")
                                break;
                            if (line.starts_with("namespace ") || line.starts_with("} // namespace "))
                                continue;
                            const auto name_token = find_global_name_token(line);
                            if (name_token && line_number <= std::numeric_limits<std::uint32_t>::max())
                                return std::pair{static_cast<std::uint32_t>(line_number), std::move(line)};
                            // A generated declaration occupies one line. Do not allow a malformed marker to match
                            // an unrelated later global declaration.
                            break;
                        }
                        break;
                    }
                    ++line_number;
                }
                if (input.bad())
                    throw RpcError{-32001,
                                   "Unable to read the generated global header for selected declaration mapping."};
                return std::nullopt;
            };
            auto declaration = selected_global_declaration;
            bool used_cursor_line_hint = declaration.has_value();
            if (declaration && !find_global_name_token(declaration->second)) {
                // The editor can hold an older declaration after a rename/type rewrite. Fall back to the stable
                // marker only for this stale-line case; the normal cursor path remains independent of header size.
                declaration.reset();
                used_cursor_line_hint = false;
                span.attribute("recode.rpc.source.map.global_line_hint_stale", true);
            }
            // Compatibility callers without a cursor hint still resolve by the stable marker. Interactive F12
            // supplies the open editor's line, avoiding a scan through every preceding global declaration.
            if (!declaration)
                declaration = find_declaration();
            if (!declaration) {
                // The global search can select a canonical symbol before an untyped declaration has been added to
                // the shared header. Publish only that identity, then resolve its marker in the generated file.
                static_cast<void>(publish_global_type_header(selected_global_id->string()));
                declaration = find_declaration();
                span.attribute("recode.rpc.source.map.global_header_materialized_on_demand", true);
            }
            if (!declaration)
                throw RpcError{-32001, "The selected global declaration is absent from the generated global header."};
            const auto name_token = find_global_name_token(declaration->second);
            if (!name_token)
                throw RpcError{-32001, "The selected global name is absent from its generated declaration."};
            const auto [name_position, source_name] = *name_token;
            JsonValue::Array selected_entries;
            selected_entries.push_back(
                object({{"range",
                         source_range(declaration->first, static_cast<std::uint32_t>(name_position), declaration->first,
                                      static_cast<std::uint32_t>(name_position + source_name.size()))},
                        {"entityType", "global"},
                        {"entityId", declaration_id},
                        {"name", effective_name},
                        {"editTarget", "name"}}));

            // Resolve only this declaration's type chain and header membership so F12 stays bounded by the selected
            // global rather than mapping every global or searching every generated type header.
            const auto outer_type = query->data_type(effective_type_id);
            const auto outer_kind = outer_type ? outer_type->kind : core::DataTypeKind::unknown;
            auto concrete_type_id = effective_type_id;
            auto concrete_type = outer_type;
            std::set<std::string> visited_type_ids;
            while (concrete_type &&
                   (concrete_type->kind == core::DataTypeKind::pointer ||
                    concrete_type->kind == core::DataTypeKind::array) &&
                   visited_type_ids.insert(concrete_type_id).second) {
                concrete_type_id = concrete_type->element_type;
                concrete_type = query->data_type(concrete_type_id);
                if (!concrete_type && TypeRendering::is_ghidra_null_type_identity(concrete_type_id)) {
                    concrete_type_id = "type.void";
                    concrete_type = query->data_type(concrete_type_id);
                }
            }
            if (concrete_type) {
                const auto type_token = TypeRendering::source_name(*concrete_type);
                const auto type_position =
                    find_identifier(std::string_view{declaration->second}.substr(0U, name_position), type_token);
                if (type_position) {
                    const auto qualified_type_start =
                        TypeRendering::qualified_source_name_start(declaration->second, *type_position);
                    const auto qualified_type_end = *type_position + type_token.size();
                    std::string definition_type_path;
                    const std::array requested_type_ids{concrete_type->id};
                    const auto memberships = query->data_type_file_paths_for_types(requested_type_ids);
                    if (memberships) {
                        const auto membership = std::ranges::find(*memberships, concrete_type->id,
                                                                  &core::contracts::ProjectModelTypeFilePath::type_id);
                        if (membership != memberships->end())
                            definition_type_path = membership->relative_path;
                    }
                    auto type_edit =
                        object({{"range", source_range(declaration->first,
                                                       static_cast<std::uint32_t>(qualified_type_start),
                                                       declaration->first,
                                                       static_cast<std::uint32_t>(qualified_type_end))},
                                {"entityType", "global"},
                                {"entityId", declaration_id},
                                {"name", effective_name},
                                {"typeId", effective_type_id},
                                {"typeKind", type_wire_kind(outer_kind)},
                                {"editTarget", "type"},
                                {"definitionTypeId", concrete_type->id}});
                    if (!definition_type_path.empty())
                        type_edit.object().emplace("definitionTypePath", definition_type_path);
                    selected_entries.push_back(std::move(type_edit));

                    auto type_reference =
                        object({{"range", source_range(declaration->first,
                                                       static_cast<std::uint32_t>(qualified_type_start),
                                                       declaration->first,
                                                       static_cast<std::uint32_t>(qualified_type_end))},
                                {"entityType", "type"},
                                {"entityId", concrete_type->id},
                                {"name", type_token},
                                {"typeId", effective_type_id},
                                {"definitionTypeId", concrete_type->id}});
                    if (!definition_type_path.empty())
                        type_reference.object().emplace("definitionTypePath", definition_type_path);
                    selected_entries.push_back(std::move(type_reference));
                }
            }
            span.attribute("recode.rpc.source.map.global_lookup", "indexed_identity_and_declaration_range");
            span.attribute("recode.rpc.source.map.global_declaration_lookup",
                           used_cursor_line_hint ? "cursor_line_hint" : "stable_marker_scan");
            span.attribute("recode.rpc.source.map.entry_count", static_cast<std::int64_t>(selected_entries.size()));
            span.result("mapped_selected_global");
            return object({{"documentPath", path},
                           {"sourceVersion", static_cast<std::int64_t>(source_version())},
                           {"entries", std::move(selected_entries)},
                           {"instructionMappings", JsonValue::Array{}}});
        }
        std::vector<core::FunctionSnapshot> selected_functions;
        std::span<const core::FunctionSnapshot> source_map_functions{context_.query_state.functions};
        bool functions_match_document{};
        if (query && selected_function_id != nullptr) {
            const auto snapshot = query->pinned_snapshot();
            if (!snapshot)
                throw RpcError{-32001, "Unable to pin the project query for selected function mapping."};
            const auto function = snapshot->function_by_identity(selected_function_id->string());
            if (!function)
                throw RpcError{-32001,
                               "Unable to resolve selected function for source mapping: " + function.error().message};
            if (!function->has_value())
                throw RpcError{-32602, "Unknown function identity for source mapping."};
            const auto extension = std::filesystem::path(path).extension().string();
            const auto role = extension == ".h" ? core::GeneratedSourceEntityRole::declaration
                                                : core::GeneratedSourceEntityRole::definition;
            const auto expected_relative =
                assigned_function_source_relative_path(snapshot, function->value(), role).generic_string();
            auto normalized_path = path;
            std::ranges::replace(normalized_path, '\\', '/');
            const auto expected_suffix = "/" + expected_relative;
            if (normalized_path != expected_relative && !normalized_path.ends_with(expected_suffix))
                throw RpcError{-32602, "Selected function identity does not own the requested source document."};
            selected_functions.push_back(std::move(function->value()));
            source_map_functions = std::span<const core::FunctionSnapshot>{selected_functions};
            functions_match_document = true;
            span.attribute("recode.source.map.function_lookup", "indexed_identity");
        } else if (query && !selected_function_ids.empty()) {
            const auto extension = std::filesystem::path(path).extension().string();
            if (extension != ".h" && extension != ".cpp")
                throw RpcError{-32602, "functionIds are only valid for generated .h or .cpp files."};
            auto normalized_path = path;
            std::ranges::replace(normalized_path, '\\', '/');
            const auto generated_root = std::filesystem::path{context_.project_state.descriptor.rootPath} / "recode";
            std::filesystem::path path_candidate{normalized_path};
            std::string relative_path;
            if (path_candidate.is_absolute()) {
                std::error_code relative_error;
                relative_path =
                    std::filesystem::relative(path_candidate, generated_root, relative_error).generic_string();
                if (relative_error)
                    throw RpcError{-32602, "The requested function source path is outside the generated source root."};
            } else {
                relative_path = path_candidate.generic_string();
                if (relative_path.starts_with("recode/"))
                    relative_path.erase(0U, std::string_view{"recode/"}.size());
            }
            const auto file = query->generated_source_file_by_path(relative_path);
            if (!file)
                throw RpcError{-32001,
                               "Unable to resolve the selected generated function file: " + file.error().message};
            if (!file->has_value())
                throw RpcError{-32602, "The requested generated file has no indexed function members."};
            const auto role = extension == ".h" ? core::GeneratedSourceEntityRole::declaration
                                                : core::GeneratedSourceEntityRole::definition;
            for (const auto& function_id : selected_function_ids) {
                const core::GeneratedSourceFileMember member{core::GeneratedSourceEntityKind::function, function_id,
                                                             role};
                if (std::ranges::find(file->value().members, member) == file->value().members.end())
                    throw RpcError{-32602, "A selected function does not own the requested generated file."};
            }
            const auto functions = query->function_snapshots_by_identity(selected_function_ids);
            if (!functions)
                throw RpcError{-32001, "Unable to resolve selected generated functions: " + functions.error().message};
            if (functions->size() != selected_function_ids.size())
                throw RpcError{-32602, "One or more selected function identities are no longer present."};
            selected_functions = std::move(*functions);
            source_map_functions = std::span<const core::FunctionSnapshot>{selected_functions};
            functions_match_document = true;
            span.attribute("recode.source.map.function_lookup", "indexed_identity_batch");
            span.attribute("recode.source.map.function_batch_size",
                           static_cast<std::int64_t>(selected_function_ids.size()));
        }
        auto type_lookup_cache =
            std::make_shared<std::unordered_map<std::string, std::optional<core::DataTypeDescriptor>>>();
        std::optional<core::GeneratedSourceFile> selected_generated_layout;
        if (query && std::filesystem::path{path}.extension() == ".h") {
            auto normalized_path = path;
            std::ranges::replace(normalized_path, '\\', '/');
            const auto generated_root = std::filesystem::path{context_.project_state.descriptor.rootPath} / "recode";
            const std::filesystem::path candidate{normalized_path};
            std::string relative_path;
            if (candidate.is_absolute()) {
                std::error_code relative_error;
                relative_path = std::filesystem::relative(candidate, generated_root, relative_error).generic_string();
                if (relative_error || relative_path.starts_with("../") || relative_path == "..")
                    relative_path.clear();
            } else {
                relative_path = candidate.generic_string();
                if (relative_path.starts_with("recode/"))
                    relative_path.erase(0U, std::string_view{"recode/"}.size());
            }
            if (!relative_path.empty()) {
                const auto layout = query->generated_source_file_by_path(relative_path);
                if (!layout)
                    throw RpcError{-32001,
                                   "Unable to resolve generated source-file membership: " + layout.error().message};
                selected_generated_layout = std::move(*layout);
            }
        }
        std::size_t type_descriptor_batch_count{};
        std::size_t type_descriptor_requested_count{};
        std::size_t type_descriptor_result_count{};
        std::size_t type_descriptor_fallback_lookup_count{};
        if (query && !data_type_files.empty()) {
            telemetry::Span prefetch_span{"source.map.type_descriptor_prefetch", telemetry::current_operation_id(),
                                          telemetry::SpanKind::internal, "source"};
            const auto& selected_file = data_type_files.front();
            std::unordered_set<std::string> owner_type_ids;
            owner_type_ids.reserve(selected_file.type_ids.size());
            for (const auto& type_id : selected_file.type_ids)
                if (!type_id.empty())
                    owner_type_ids.emplace(type_id);
            std::vector<std::string> pending_type_ids(selected_file.type_ids.begin(), selected_file.type_ids.end());
            prefetch_type_descriptor_closure(query, owner_type_ids, std::move(pending_type_ids), *type_lookup_cache,
                                             prefetch_span, type_descriptor_batch_count,
                                             type_descriptor_requested_count, type_descriptor_result_count,
                                             type_descriptor_fallback_lookup_count);
            prefetch_span.attribute("recode.source.map.type_descriptor.owner_count",
                                    static_cast<std::int64_t>(owner_type_ids.size()));
            prefetch_span.attribute("recode.source.map.type_descriptor.requested_count",
                                    static_cast<std::int64_t>(type_descriptor_requested_count));
            prefetch_span.attribute("recode.source.map.type_descriptor.result_count",
                                    static_cast<std::int64_t>(type_descriptor_result_count));
            prefetch_span.attribute("recode.source.map.type_descriptor.batch_count",
                                    static_cast<std::int64_t>(type_descriptor_batch_count));
            prefetch_span.attribute("recode.source.map.type_descriptor.fallback_lookup_count",
                                    static_cast<std::int64_t>(type_descriptor_fallback_lookup_count));
            prefetch_span.result("selected_header_type_descriptors_loaded");
        }
        span.attribute(
            "recode.rpc.source.map.type_descriptor.owner_count",
            static_cast<std::int64_t>(data_type_files.empty() ? 0U : data_type_files.front().type_ids.size()));
        span.attribute("recode.rpc.source.map.type_descriptor.requested_count",
                       static_cast<std::int64_t>(type_descriptor_requested_count));
        span.attribute("recode.rpc.source.map.type_descriptor.batch_count",
                       static_cast<std::int64_t>(type_descriptor_batch_count));
        span.attribute("recode.rpc.source.map.type_descriptor.fallback_lookup_count",
                       static_cast<std::int64_t>(type_descriptor_fallback_lookup_count));
        auto namespace_mapping_index =
            namespace_path_mapping_index(query);
        if (!namespace_mapping_index)
            throw RpcError{-32001, "Unable to load namespace rename mappings: " + namespace_mapping_index.error().message};
        const auto namespace_index = *namespace_mapping_index;
        std::vector<core::NamespaceId> selected_namespace_ids;
        selected_namespace_ids.reserve(type_lookup_cache->size() + selected_functions.size());
        for (auto& [type_id, descriptor] : *type_lookup_cache) {
            static_cast<void>(type_id);
            if (descriptor && !descriptor->namespace_id.empty())
                selected_namespace_ids.push_back(descriptor->namespace_id);
        }
        for (auto& function : selected_functions)
            if (!function.namespace_id.empty())
                selected_namespace_ids.push_back(function.namespace_id);
        std::unordered_map<core::NamespaceId, std::string> current_path_by_namespace_id;
        if (query && !selected_namespace_ids.empty()) {
            const auto selected_paths = query->namespace_paths_by_identity_checked(selected_namespace_ids);
            if (!selected_paths)
                throw RpcError{-32001, "Unable to resolve selected namespace IDs: " + selected_paths.error().message};
            current_path_by_namespace_id.reserve(selected_paths->size());
            for (const auto& mapping : *selected_paths)
                current_path_by_namespace_id.insert_or_assign(mapping.namespace_id, mapping.current_path);
            for (auto& [type_id, descriptor] : *type_lookup_cache) {
                static_cast<void>(type_id);
                if (!descriptor)
                    continue;
                if (const auto path = current_path_by_namespace_id.find(descriptor->namespace_id);
                    path != current_path_by_namespace_id.end())
                    descriptor->namespace_name = path->second;
            }
            for (auto& function : selected_functions)
                if (const auto path = current_path_by_namespace_id.find(function.namespace_id);
                    path != current_path_by_namespace_id.end())
                    function.namespace_name = path->second;
        }
        std::set<std::string, std::less<>> namespace_prefix_paths;
        const auto append_namespace_prefixes = [&namespace_prefix_paths](std::string_view path) {
            for (const auto& prefix : core::namespace_path_prefixes(path))
                namespace_prefix_paths.emplace(prefix);
        };
        for (const auto& [namespace_id, path] : current_path_by_namespace_id) {
            static_cast<void>(namespace_id);
            append_namespace_prefixes(path);
        }
        std::shared_ptr<const std::unordered_map<std::string, core::NamespaceId>> namespace_id_by_path;
        if (query && !namespace_prefix_paths.empty()) {
            const std::vector<std::string> requested_paths{namespace_prefix_paths.begin(), namespace_prefix_paths.end()};
            const auto resolved = query->namespace_ids_by_current_paths_checked(requested_paths);
            if (!resolved)
                throw RpcError{-32001, "Unable to resolve namespace source-map identities: " +
                                           resolved.error().message};
            auto index = std::make_shared<std::unordered_map<std::string, core::NamespaceId>>();
            index->reserve(resolved->size());
            for (const auto& mapping : *resolved)
                index->insert_or_assign(mapping.current_path, mapping.namespace_id);
            namespace_id_by_path = std::move(index);
        }
        const auto source_type_metadata = cached_source_project_metadata(query);
        const auto source_type_context = generated_source_text_context(query, source_type_metadata, false, false);
        const source::SourceMappingContext context{
            .project_root = context_.project_state.descriptor.rootPath,
            .source_version = source_version(),
            .materialization_service = context_.materialization_service.get(),
            .project_open = query != nullptr,
            .data_type_files = std::span<const core::DataTypeFileBinding>{data_type_files},
            .functions = source_map_functions,
            .function_layout_count = context_.query_state.project_function_count,
            .functions_match_document = functions_match_document,
            .cursor_position = cursor_position,
            .source_type_name = source_type_context.source_type_name,
            .current_namespace_path = [namespace_index](std::string_view namespace_path) {
                return core::current_namespace_path(*namespace_index, namespace_path);
            },
            .source_namespace_name = source_type_context.source_namespace_name,
            .namespace_id_by_current_path = [namespace_id_by_path](std::string_view namespace_path)
                -> std::optional<core::NamespaceId> {
                if (!namespace_id_by_path)
                    return std::nullopt;
                const auto found = namespace_id_by_path->find(std::string{namespace_path});
                return found == namespace_id_by_path->end() ? std::nullopt
                                                            : std::optional<core::NamespaceId>{found->second};
            },
            .find_type =
                [query, type_lookup_cache](std::string_view type_id) {
                    const std::string key{type_id};
                    if (const auto cached = type_lookup_cache->find(key); cached != type_lookup_cache->end())
                        return cached->second;
                    auto type = query ? query->data_type(type_id) : std::optional<core::DataTypeDescriptor>{};
                    return type_lookup_cache->emplace(key, std::move(type)).first->second;
                },
            .render_type_file =
                [this, query, &data_type_files, type_lookup_cache,
                 selected_generated_layout](const auto& types, std::string_view relative_path) {
                    std::optional<core::GeneratedSourceFile> generic_layout;
                    if (selected_generated_layout && selected_generated_layout->relative_path == relative_path) {
                        generic_layout = selected_generated_layout;
                    } else {
                        const auto layout_result = query->generated_source_file_by_path(relative_path);
                        if (!layout_result)
                            throw RpcError{-32001, "Unable to resolve source-map type-header layout: " +
                                                       layout_result.error().message};
                        generic_layout = std::move(*layout_result);
                    }
                    const std::filesystem::path selected_relative_path{relative_path};
                    if (selected_relative_path.is_absolute() || selected_relative_path.has_root_name() ||
                        std::ranges::any_of(selected_relative_path,
                                            [](const auto& component) { return component == ".."; }))
                        throw RpcError{-32001, "Generated type source-map path is not a safe project-relative path"};
                    const auto target = std::filesystem::path{context_.project_state.descriptor.rootPath} / "recode" /
                                        selected_relative_path;
                    std::error_code source_status_error;
                    const bool source_exists = std::filesystem::exists(target, source_status_error);
                    if (source_status_error)
                        throw RpcError{-32001, "Unable to inspect the current generated type header: " +
                                                   source_status_error.message()};
                    if (source_exists) {
                        std::error_code file_size_error;
                        const auto file_size = std::filesystem::file_size(target, file_size_error);
                        if (file_size_error)
                            throw RpcError{-32001, "Unable to size the current generated type header: " +
                                                       file_size_error.message()};
                        constexpr std::uintmax_t maximum_type_map_source_bytes = 16U * 1024U * 1024U;
                        if (file_size > maximum_type_map_source_bytes)
                            throw RpcError{-32001, "Current generated type header exceeds the 16 MiB source-map limit"};
                        std::ifstream input{target, std::ios::binary};
                        if (!input)
                            throw RpcError{-32001, "Unable to open the current generated type header for mapping"};
                        std::string current_source(static_cast<std::size_t>(file_size), '\0');
                        if (file_size != 0U) {
                            input.read(current_source.data(), static_cast<std::streamsize>(file_size));
                            if (input.gcount() != static_cast<std::streamsize>(file_size))
                                throw RpcError{-32001, "Current generated type header changed while being mapped"};
                        }
                        return current_source;
                    }
                    const auto binding =
                        std::ranges::find(data_type_files, relative_path, &core::DataTypeFileBinding::relative_path);
                    if (binding == data_type_files.end())
                        return generated_type_file(types, relative_path, query, nullptr, {}, type_lookup_cache,
                                                   generic_layout ? std::addressof(*generic_layout) : nullptr);
                    return generated_type_file(types, relative_path, query, std::addressof(*binding), {},
                                               type_lookup_cache,
                                               generic_layout ? std::addressof(*generic_layout) : nullptr);
                },
            .global_entries =
                [this, query, include_global_entries, selected_generated_layout](std::string_view path) {
                    if (!include_global_entries || !selected_generated_layout ||
                        selected_generated_layout->relative_path.empty())
                        return JsonValue::Array{};
                    const auto& layout = *selected_generated_layout;
                    auto normalized_path = std::string{path};
                    std::ranges::replace(normalized_path, '\\', '/');
                    const auto expected_path = layout.relative_path;
                    if (normalized_path != expected_path && !normalized_path.ends_with("/" + expected_path))
                        return JsonValue::Array{};
                    std::map<std::string, GeneratedGlobalSymbol> file_symbols;
                    const auto retained_symbols = context_.source_state.repository.generated_global_symbols();
                    std::vector<std::string> file_global_ids;
                    for (const auto& member : layout.members) {
                        if (member.entity_kind != core::GeneratedSourceEntityKind::global ||
                            member.role != core::GeneratedSourceEntityRole::declaration)
                            continue;
                        file_global_ids.push_back(member.entity_id);
                    }
                    constexpr auto global_descriptor_batch_size =
                        core::contracts::maximum_project_model_symbol_descriptor_lookup_count;
                    std::map<std::string, GeneratedGlobalSymbol, std::less<>> current_project_symbols;
                    if (query)
                        for (std::size_t offset{}; offset < file_global_ids.size();
                             offset += global_descriptor_batch_size) {
                            const auto count = std::min(global_descriptor_batch_size, file_global_ids.size() - offset);
                            const auto current = project_global_symbols_by_identity(
                                query, std::span<const std::string>{file_global_ids}.subspan(offset, count));
                            current_project_symbols.insert(current.begin(), current.end());
                        }
                    for (const auto& global_id : file_global_ids) {
                        std::optional<GeneratedGlobalSymbol> symbol;
                        if (const auto current = current_project_symbols.find(global_id);
                            current != current_project_symbols.end())
                            symbol = current->second;
                        if (retained_symbols) {
                            if (const auto retained = retained_symbols->symbols.find(global_id);
                                retained != retained_symbols->symbols.end()) {
                                if (!symbol)
                                    symbol = retained->second;
                                else {
                                    if (symbol->type_id.empty())
                                        symbol->type_id = retained->second.type_id;
                                    if (symbol->size == 0U)
                                        symbol->size = retained->second.size;
                                }
                            }
                        }
                        if (symbol)
                            file_symbols.emplace(global_id, std::move(*symbol));
                    }
                    if (file_symbols.empty())
                        return JsonValue::Array{};
                    apply_global_symbol_overlays(file_symbols);
                    const auto snapshot = query ? query->pinned_snapshot() : nullptr;
                    const auto metadata = snapshot ? cached_source_project_metadata(snapshot) : nullptr;
                    std::string source_override;
                    if (std::ranges::any_of(layout.members, [](const auto& member) {
                            return member.entity_kind != core::GeneratedSourceEntityKind::global;
                        })) {
                        const auto target = std::filesystem::path{context_.project_state.descriptor.rootPath} /
                                            "recode" / std::filesystem::path{layout.relative_path};
                        std::ifstream input{target, std::ios::binary};
                        if (input)
                            source_override.assign(std::istreambuf_iterator<char>{input},
                                                   std::istreambuf_iterator<char>{});
                    }
                    return generated_global_source_entries(file_symbols, query, metadata, std::addressof(layout),
                                                           source_override);
                },
            .function_entries =
                [this, include_namespace_entries = selected_function_id != nullptr](
                    const auto& function, std::string_view document_path, bool include_pcode) {
                    return generated_function_source_map(function, document_path, include_pcode,
                                                         include_namespace_entries);
                }};
        auto response = source::SourceMappingService::map(
            path, include_high_pcode_source_nodes != nullptr && include_high_pcode_source_nodes->boolean(), context);
        span.attribute("recode.source.map.entry_count",
                       static_cast<std::int64_t>(response.at("entries").array().size()));
        span.result("mapped");
        return response;
    }
    /// Builds source resolution from current type descriptors, pinned functions, and narrow generation/mapping
    /// callbacks.
    /// @return Resolver using the newest canonical type revision with the surrounding request's pinned function view.
    [[nodiscard]] SourceResolutionService source_resolution_service() {
        const auto live_query = type_lookup_query();
        const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
        const auto metadata = cached_source_project_metadata(query);
        const auto find_type = [metadata](std::string_view id) -> const core::DataTypeDescriptor* {
            if (!metadata)
                return nullptr;
            const auto found = metadata->type_indices.find(id);
            return found == metadata->type_indices.end() ? nullptr
                                                         : std::addressof(metadata->data_types[found->second]);
        };
        return SourceResolutionService{SourceResolutionContext{
            // A type edit can advance canonical descriptors before Listing replaces its request-pinned query.
            .query = query,
            .find_type = find_type,
            .functions = context_.query_state.functions,
            .project_root = context_.project_state.descriptor.rootPath,
            .function_layout_count = context_.query_state.project_function_count,
            .parse_address = [this](std::string_view address) { return context_.parse_address(address); },
            .address_string = [this](const core::Address& address) { return context_.address_string(address); },
            .generated_function_artifact = [this](const core::FunctionSnapshot& function)
                -> source::GeneratedArtifactHandle { return generated_function_artifact(function); },
            .source_map =
                [this, query](const JsonValue& params,
                              std::optional<std::pair<std::uint32_t, std::uint32_t>> cursor_position) {
                    return source_map(params, query, {}, cursor_position);
                },
            .type_wire_kind = [](core::DataTypeKind kind) { return type_wire_kind(kind); },
        }};
    }

    /// Uses a signature preserved before a local type edit, or recovers one from generated C when analysis has not
    /// projected it yet.
    /// @param function Function identity or snapshot to process.
    /// @param source Source text to inspect or transform.
    /// @param project_query Optional caller query reused while resolving type names.
    /// @param metadata Optional revision snapshot containing the precomputed source-spelling index.
    /// @param prefer_source_signature Resolve the emitted declarator even when analyzer metadata has a signature.
    /// @return The preserved or recovered function ABI, or no value when no usable prototype exists.
    [[nodiscard]] std::optional<core::FunctionSignature>
    function_signature_for_source(const core::FunctionSnapshot& function, std::string_view source,
                                  std::shared_ptr<const core::contracts::IProjectQuery> project_query = {},
                                  const SourceProjectMetadata* metadata = nullptr,
                                  bool prefer_source_signature = false) const {
        if (function.signature && !prefer_source_signature)
            return function.signature;
        if (const auto preserved =
                context_.source_state.local_type_signature_overrides.find(function.key.entity.value());
            preserved != context_.source_state.local_type_signature_overrides.end() && !prefer_source_signature) {
            auto signature = preserved->second;
            for (std::size_t index = 0; index < signature.parameters.size(); ++index) {
                const auto symbol_id = function.key.entity.value() + ".parameter." + std::to_string(index);
                if (const auto rename = context_.source_state.variable_renames.find(symbol_id);
                    rename != context_.source_state.variable_renames.end())
                    signature.parameters[index].name = rename->second.second;
            }
            return signature;
        }
        if (!context_.project_state.facade || source.empty())
            return std::nullopt;

        // Find either the namespace-level basename or fully qualified member definition emitted from the persisted
        // signature, then balance its parameter list before looking for the definition body.
        const auto emitted_function_name = TypeRendering::source_function_declaration_name(
            function.name, function.namespace_name, function.signature && function.signature->this_call);
        const auto name_offset = find_function_declaration_name(source, emitted_function_name, 0U);
        if (name_offset == std::string_view::npos)
            return std::nullopt;
        const auto open = source.find('(', name_offset + emitted_function_name.size());
        if (open == std::string_view::npos)
            return std::nullopt;
        std::size_t parenthesis_depth = 0;
        auto close = std::string_view::npos;
        for (auto cursor = open; cursor < source.size(); ++cursor) {
            if (source[cursor] == '(') {
                ++parenthesis_depth;
            } else if (source[cursor] == ')' && parenthesis_depth > 0U && --parenthesis_depth == 0U) {
                close = cursor;
                break;
            }
        }
        if (close == std::string_view::npos || source.find('{', close + 1U) == std::string_view::npos)
            return std::nullopt;
        const auto name_line_start = source.rfind('\n', name_offset);
        auto declaration_start = name_line_start == std::string_view::npos ? 0U : name_line_start + 1U;
        while (declaration_start != 0U) {
            const auto previous_line_end = declaration_start - 1U;
            if (previous_line_end == 0U)
                break;
            const auto previous_line_break = source.rfind('\n', previous_line_end - 1U);
            const auto previous_line_start =
                previous_line_break == std::string_view::npos ? 0U : previous_line_break + 1U;
            const auto previous_line = source.substr(previous_line_start, previous_line_end - previous_line_start);
            const auto first = previous_line.find_first_not_of(" \t\r");
            if (first == std::string_view::npos || previous_line.substr(first).starts_with("//") ||
                previous_line.substr(first).starts_with("/*") || previous_line.substr(first).starts_with("*"))
                break;
            declaration_start = previous_line_start;
        }
        auto return_type = std::string(source.substr(declaration_start, name_offset - declaration_start));
        const auto trim = [](std::string& text) {
            const auto first = text.find_first_not_of(" \t\r\n");
            if (first == std::string::npos) {
                text.clear();
                return;
            }
            const auto last = text.find_last_not_of(" \t\r\n");
            text = text.substr(first, last - first + 1U);
        };
        trim(return_type);
        // Ghidra places convention markers such as `__thiscall` before the result type in some declarations.
        // Remove ABI and storage modifiers before matching the remaining spelling to the project's type table.
        /// Recognizes ABI/storage words that are not part of a return type's canonical spelling.
        /// @param token One whitespace-delimited declaration token preceding the function name.
        /// @return True when the token should be removed before type lookup.
        const auto is_return_declaration_modifier = [](std::string_view token) {
            constexpr std::array modifiers{
                std::string_view{"__cdecl"},     std::string_view{"__stdcall"},    std::string_view{"__fastcall"},
                std::string_view{"__thiscall"},  std::string_view{"__vectorcall"}, std::string_view{"__ptr64"},
                std::string_view{"__unaligned"}, std::string_view{"__restrict"},   std::string_view{"static"},
                std::string_view{"extern"},      std::string_view{"inline"},       std::string_view{"register"},
            };
            return std::ranges::find(modifiers, token) != modifiers.end();
        };
        std::string type_spelling;
        for (std::size_t cursor = 0; cursor < return_type.size();) {
            const auto token_start = return_type.find_first_not_of(" \t\r\n", cursor);
            if (token_start == std::string::npos)
                break;
            const auto token_end = return_type.find_first_of(" \t\r\n", token_start);
            const auto token = std::string_view{return_type}.substr(token_start, token_end == std::string::npos
                                                                                     ? return_type.size() - token_start
                                                                                     : token_end - token_start);
            if (!is_return_declaration_modifier(token)) {
                if (!type_spelling.empty())
                    type_spelling.push_back(' ');
                type_spelling.append(token);
            }
            if (token_end == std::string::npos)
                break;
            cursor = token_end + 1U;
        }
        return_type = std::move(type_spelling);
        std::shared_ptr<const core::contracts::IProjectQuery> fallback_type_query;
        const std::map<std::string, core::DataTypeId>* type_ids_by_spelling{};
        if (metadata != nullptr) {
            type_ids_by_spelling = std::addressof(metadata->type_ids_by_source_spelling);
        } else {
            const auto live_query = project_query ? std::move(project_query) : context_.project_state.facade->query();
            fallback_type_query = live_query ? live_query->pinned_snapshot() : nullptr;
            if (!fallback_type_query)
                return std::nullopt;
        }
        const auto project_type_by_source_name = [&](std::string_view name_space,
                                                     std::string_view name) -> std::optional<core::DataTypeId> {
            if (!fallback_type_query)
                return std::nullopt;
            const auto exact = fallback_type_query->data_type_by_name(name_space, name);
            if (exact && *exact)
                return core::DataTypeId{(**exact).id};
            if (name_space.empty()) {
                // Generated C can omit the archive namespace for a uniquely named class receiver. Resolve only an
                // exact, unique spelling through the name index; never choose arbitrarily between same-named types.
                const auto unqualified = fallback_type_query->data_type_by_unqualified_name(name);
                if (unqualified && *unqualified)
                    return core::DataTypeId{(**unqualified).id};
            }
            return std::nullopt;
        };
        std::unordered_map<std::string, std::optional<core::DataTypeId>> resolved_type_cache;
        const auto resolve_type = [&](std::string_view spelling) -> std::optional<core::DataTypeId> {
            auto normalized = normalize_source_type_spelling(spelling);
            if (const auto cached = resolved_type_cache.find(normalized); cached != resolved_type_cache.end())
                return cached->second;
            std::optional<core::DataTypeId> resolved = TypeRendering::builtin_type_identity_from_source(normalized);
            if (!resolved && type_ids_by_spelling != nullptr) {
                if (const auto found = type_ids_by_spelling->find(normalized); found != type_ids_by_spelling->end())
                    resolved = found->second;
                if (!resolved && metadata != nullptr) {
                    resolved = TypeRendering::canonical_type_identity_from_source(
                        normalized, [metadata](std::string_view identity) -> std::optional<core::DataTypeId> {
                            const auto found = metadata->type_indices.find(identity);
                            if (found == metadata->type_indices.end())
                                return std::nullopt;
                            return core::DataTypeId{metadata->data_types[found->second].id};
                        });
                }
            } else if (!resolved && fallback_type_query) {
                // Resolve only the handful of spellings present in this prototype through the indexed name query.
                // This keeps interactive function metadata independent of the full project type catalog size.
                resolved = TypeRendering::canonical_type_identity_from_source(
                    normalized,
                    [query = fallback_type_query](std::string_view identity) -> std::optional<core::DataTypeId> {
                        const auto descriptor = query->data_type(identity);
                        return descriptor ? std::optional<core::DataTypeId>{core::DataTypeId{descriptor->id}}
                                          : std::nullopt;
                    });
                if (!resolved) {
                    if (const auto alias = TypeRendering::project_source_type_alias(normalized)) {
                        resolved = project_type_by_source_name(alias->name_space, alias->name);
                    }
                }
                const auto separator = normalized.rfind("::");
                const auto name_space = separator == std::string::npos
                                            ? std::string_view{}
                                            : std::string_view{normalized}.substr(0U, separator);
                const auto name = separator == std::string::npos ? std::string_view{normalized}
                                                                 : std::string_view{normalized}.substr(separator + 2U);
                if (!resolved)
                    resolved = project_type_by_source_name(name_space, name);
            }
            // Canonical primitive rows can be present by stable ID even when an imported type-name index cannot
            // disambiguate a compiler spelling. Accept these exact built-in aliases only when their rows exist.
            constexpr std::array primitive_spellings{
                std::pair{std::string_view{"void_t"}, std::string_view{"type.void"}},
                std::pair{std::string_view{"int1"}, std::string_view{"type.int1"}},
                std::pair{std::string_view{"uint1"}, std::string_view{"type.uint1"}},
                std::pair{std::string_view{"int2"}, std::string_view{"type.int2"}},
                std::pair{std::string_view{"uint2"}, std::string_view{"type.uint2"}},
                std::pair{std::string_view{"int4"}, std::string_view{"type.int4"}},
                std::pair{std::string_view{"uint4"}, std::string_view{"type.uint4"}},
                std::pair{std::string_view{"int8"}, std::string_view{"type.int8"}},
                std::pair{std::string_view{"uint8"}, std::string_view{"type.uint8"}},
                std::pair{std::string_view{"uint32_t"}, std::string_view{"type.uint32"}},
                std::pair{std::string_view{"uint64_t"}, std::string_view{"type.uint64"}},
            };
            if (!resolved)
                for (const auto& [spelling, type_id] : primitive_spellings)
                    if (normalized == spelling) {
                        const bool exists =
                            metadata != nullptr
                                ? metadata->type_indices.contains(std::string{type_id})
                                : fallback_type_query && fallback_type_query->data_type(type_id).has_value();
                        if (exists)
                            resolved = core::DataTypeId{std::string{type_id}};
                        break;
                    }
            // These compiler-spec scalars are native built-ins but are not rows in GTA's imported type catalog.
            // Keep them as transient provider names; the native TypeFactory resolves them by its existing name.
            if (!resolved && (normalized == "bool" || normalized == "float4" || normalized == "float8"))
                resolved = core::DataTypeId{normalized};
            // Pointers emitted by native C have no required project typedef row. Retain their normalized
            // declarator when its pointee is a known primitive or indexed project type; QueryTypeProvider
            // reconstructs the exact pointer around that pointee when the native decompiler asks for the ABI.
            if (!resolved && normalized.ends_with('*') && normalized.find('*') == normalized.size() - 1U) {
                const auto pointee = std::string_view{normalized}.substr(0U, normalized.size() - 1U);
                bool known_pointee = TypeRendering::builtin_type_identity_from_source(pointee).has_value() ||
                                     pointee == "bool" || pointee == "code" || pointee == "float4" ||
                                     pointee == "float8";
                if (!known_pointee && type_ids_by_spelling != nullptr)
                    known_pointee = type_ids_by_spelling->contains(std::string{pointee});
                if (!known_pointee && metadata != nullptr) {
                    known_pointee = TypeRendering::canonical_type_identity_from_source(
                                        pointee,
                                        [metadata](std::string_view identity) -> std::optional<core::DataTypeId> {
                                            const auto found = metadata->type_indices.find(identity);
                                            if (found == metadata->type_indices.end())
                                                return std::nullopt;
                                            return core::DataTypeId{metadata->data_types[found->second].id};
                                        })
                                        .has_value();
                }
                if (!known_pointee && fallback_type_query) {
                    if (const auto alias = TypeRendering::project_source_type_alias(pointee)) {
                        known_pointee = project_type_by_source_name(alias->name_space, alias->name).has_value();
                    }
                    const auto separator = pointee.rfind("::");
                    const auto name_space =
                        separator == std::string_view::npos ? std::string_view{} : pointee.substr(0U, separator);
                    const auto name = separator == std::string_view::npos ? pointee : pointee.substr(separator + 2U);
                    if (!known_pointee)
                        known_pointee = project_type_by_source_name(name_space, name).has_value();
                }
                if (known_pointee)
                    resolved = core::DataTypeId{normalized};
            }
            // Pointer-to-array parameter spellings are also transient provider types. Validate their bounded,
            // exact shape here; the native provider resolves the element type and constructs the ABI pointer.
            if (!resolved) {
                constexpr std::string_view pointer_array_marker{"(*)["};
                const auto marker = normalized.find(pointer_array_marker);
                if (marker != std::string::npos && marker > 0U && normalized.back() == ']') {
                    const auto extent = std::string_view{normalized}.substr(marker + pointer_array_marker.size(),
                                                                            normalized.size() - marker -
                                                                                pointer_array_marker.size() - 1U);
                    std::size_t element_count{};
                    bool valid_extent = !extent.empty();
                    for (const auto digit : extent) {
                        if (digit < '0' || digit > '9' || element_count > (1'048'576U - 9U) / 10U) {
                            valid_extent = false;
                            break;
                        }
                        element_count = element_count * 10U + static_cast<std::size_t>(digit - '0');
                    }
                    if (valid_extent && element_count > 0U && element_count <= 1'048'576U)
                        resolved = core::DataTypeId{normalized};
                }
            }
            resolved_type_cache.emplace(std::move(normalized), resolved);
            return resolved;
        };
        const auto resolve_return_type = [&](std::string spelling) -> std::optional<core::DataTypeId> {
            while (!spelling.empty()) {
                if (const auto type_id = resolve_type(spelling))
                    return *type_id;
                if (spelling == "void")
                    return core::DataTypeId{"type.void"};
                const auto separator = spelling.find_last_of(" \t");
                if (separator == std::string::npos)
                    break;
                spelling.resize(separator);
                trim(spelling);
            }
            return std::nullopt;
        };
        const auto return_type_id = resolve_return_type(return_type);
        if (!return_type_id)
            return std::nullopt;
        core::FunctionSignature signature;
        signature.return_type = *return_type_id;
        const auto parsed_parameters =
            TypeRendering::parse_source_parameters(source.substr(open + 1U, close - open - 1U));
        if (!parsed_parameters)
            return std::nullopt;
        for (std::uint32_t ordinal = 0; ordinal < parsed_parameters->size(); ++ordinal) {
            const auto& parameter = (*parsed_parameters)[ordinal];
            const auto parameter_type_id = resolve_type(parameter.type_spelling);
            if (!parameter_type_id)
                return std::nullopt;
            signature.parameters.push_back(
                core::FunctionParameter{parameter.name, *parameter_type_id, {}, ordinal, false});
        }
        signature.source = "generated_source";
        return signature;
    }

    /// Selects source persisted in a native artifact or its newer generated presentation for bounded ABI recovery.
    /// @param envelope Parsed durable function artifact.
    /// @return Generated source retained by the envelope, preferring the RPC presentation when available.
    [[nodiscard]] static std::optional<std::string_view>
    durable_source_for_signature_recovery(const JsonValue& envelope) noexcept {
        if (!envelope.is_object())
            return std::nullopt;
        if (const auto* presentation = envelope.find("rpcArtifact");
            presentation != nullptr && presentation->is_object()) {
            const auto* source = presentation->find("source");
            if (source != nullptr && source->is_string() && !source->string().empty())
                return source->string();
        }
        // Native task artifacts always retain the decompiler C body at the envelope root. Generated RPC source is
        // published to files separately, so older/current durable rows may have no nested rpcArtifact at all.
        const auto* native_source = envelope.find("source");
        if (native_source != nullptr && native_source->is_string() && !native_source->string().empty())
            return native_source->string();
        return std::nullopt;
    }

    /// Rejects durable signatures produced at or after the current coordinator run was admitted.
    /// @param source_run_id Durable task run that published the candidate artifact.
    /// @param exclusive_ceiling Coordinator run ID carried by its child tasks, or zero outside a coordinator run.
    /// @return True when the artifact predates the run and is safe as a stable prototype input.
    [[nodiscard]] static bool signature_artifact_precedes_run_watermark(std::uint64_t source_run_id,
                                                                        std::uint64_t exclusive_ceiling) noexcept {
        return exclusive_ceiling == 0U || source_run_id < exclusive_ceiling;
    }

    /// Resolves a missing canonical ABI from durable metadata or generated C and optionally retains the parsed result.
    /// @param function Canonical function snapshot whose editable prototype is requested.
    /// @param project_query Optional caller query reused by source generation and type recovery.
    /// @param allow_source_reconstruction Whether an absent durable artifact may queue source reconstruction.
    /// @param retain_recovered_signature Whether a newly parsed signature may enter the session cache.
    /// @return Stored or recovered signature, or no value when native source has no complete prototype.
    /// @throws RpcError when native source generation cannot be queued or completed.
    /// @post When retention is enabled, a completed recovery, including an unparseable or absent prototype, is cached
    /// until function invalidation or source revision change. With retention disabled, no new cache entry is kept.
    /// Thrown failures remain retryable. The generated artifact is available to the next source request without
    /// repeating its native decompilation while the bounded artifact entry remains resident.
    [[nodiscard]] std::optional<core::FunctionSignature>
    recoverable_function_signature(const core::FunctionSnapshot& function,
                                   std::shared_ptr<const core::contracts::IProjectQuery> project_query = {},
                                   bool allow_source_reconstruction = true, bool retain_recovered_signature = true,
                                   std::uint64_t artifact_source_run_id_exclusive_ceiling = 0U) const {
        if (function.signature)
            return function.signature;
        const auto function_id = function.key.entity.value();
        const auto current_source_version = source_version();
        {
            const std::scoped_lock cache_lock{recovered_function_signatures_mutex_};
            if (const auto cached = context_.source_state.recovered_function_signatures.find(function_id);
                cached != context_.source_state.recovered_function_signatures.end() &&
                cached->second.source_version == current_source_version &&
                (artifact_source_run_id_exclusive_ceiling == 0U ||
                 (cached->second.durable_artifact_source &&
                  signature_artifact_precedes_run_watermark(cached->second.source_task_run_id,
                                                            artifact_source_run_id_exclusive_ceiling))))
                return cached->second.signature;
        }
        if (context_.project_state.facade) {
            // An inferred local-type lock is a session edit to the ABI input and must outrank older durable metadata.
            if (const auto override = context_.source_state.local_type_signature_overrides.find(function_id);
                override != context_.source_state.local_type_signature_overrides.end())
                return override->second;
            const auto durable = context_.project_state.facade->durable_artifact(function_id);
            if (!durable)
                throw RpcError{-32000, durable.error().message};
            if (durable->has_value() && signature_artifact_precedes_run_watermark(
                                            durable->value().run_id, artifact_source_run_id_exclusive_ceiling)) {
                JsonValue envelope;
                try {
                    envelope = JsonValue::parse(durable->value().artifact_json);
                } catch (const std::exception&) {
                    throw RpcError{-32000, "Durable function artifact is malformed while recovering its prototype"};
                }
                auto signature = signature_from_durable_artifact(durable->value(), envelope);
                if (signature) {
                    if (retain_recovered_signature) {
                        const std::scoped_lock cache_lock{recovered_function_signatures_mutex_};
                        context_.source_state.recovered_function_signatures.insert_or_assign(
                            function_id, BackendSourceState::CachedFunctionSignature{current_source_version, signature,
                                                                                     durable->value().run_id, true});
                    }
                    return signature;
                }
                // A durable native artifact retains its original C source even before an RPC presentation exists.
                // Recover its prototype with indexed type-name lookups; this bounded read does not enqueue or
                // decompile the callee and therefore remains safe on a call-site query path.
                if (const auto source = durable_source_for_signature_recovery(envelope)) {
                    auto live_query = project_query ? project_query : context_.project_state.facade->query();
                    const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
                    signature = function_signature_for_source(function, *source, query);
                    if (signature) {
                        if (retain_recovered_signature) {
                            const std::scoped_lock cache_lock{recovered_function_signatures_mutex_};
                            context_.source_state.recovered_function_signatures.insert_or_assign(
                                function_id, BackendSourceState::CachedFunctionSignature{
                                                 current_source_version, signature, durable->value().run_id, true});
                        }
                        return signature;
                    }
                }
                // Durable rows can have complete generated C but no inferred-prototype payload. Continue through the
                // artifact parser so an absent optional column does not hide an ABI that the stored source still shows.
            }
        }
        if (!allow_source_reconstruction) {
            // function/get is an interactive metadata read. It may report a prototype already stored by analysis or
            // a completed durable decompilation, but it must not reconstruct one by walking every project type.
            return std::nullopt;
        }
        // The artifact builder owns source-generation decompilation and stores its output in the bounded LRU. Metadata
        // can then reuse that same source immediately, while this smaller map retains the ABI after artifact eviction.
        const auto artifact = generated_function_artifact(function, nullptr, nullptr, project_query);
        std::optional<core::FunctionSignature> signature;
        if (artifact) {
            const auto live_query = project_query                   ? std::move(project_query)
                                    : context_.project_state.facade ? context_.project_state.facade->query()
                                                                    : nullptr;
            const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
            signature = artifact->signature ? artifact->signature
                                            : function_signature_for_source(function, artifact->source, query);
        }
        if (retain_recovered_signature) {
            const std::scoped_lock cache_lock{recovered_function_signatures_mutex_};
            context_.source_state.recovered_function_signatures.insert_or_assign(
                function_id, BackendSourceState::CachedFunctionSignature{current_source_version, signature, 0U, false});
        }
        return signature;
    }

    /// Restores a function ABI from the indexed prototype column or its equivalent portable artifact member.
    /// @param artifact Durable native artifact whose optional inferred-prototype column may be empty.
    /// @param envelope Parsed durable artifact object containing the recovered-signature fallback.
    /// @return Recovered ABI when either durable representation has one, or no value when both are absent.
    /// @throws RpcError when a non-empty persisted signature is malformed or lacks required fields.
    [[nodiscard]] static std::optional<core::FunctionSignature>
    signature_from_durable_artifact(const decompilation_index::FunctionArtifactEnvelope& artifact,
                                    const JsonValue& envelope) {
        if (const auto signature = parse_durable_signature(artifact.inferred_prototype_json); signature)
            return signature;
        const auto* recovered_signature = envelope.find("recoveredSignature");
        if (recovered_signature == nullptr || recovered_signature->is_null())
            return std::nullopt;
        if (!recovered_signature->is_object())
            throw RpcError{-32000, "Durable recovered signature must be a JSON object"};
        return parse_durable_signature(recovered_signature->stringify());
    }

    /// Parses the portable inferred-prototype JSON stored with a durable function artifact.
    /// @param serialized Versioned signature document captured by the durable runtime snapshot builder.
    /// @return Recovered signature when the document has the supported schema, or no value for an empty document.
    /// @throws RpcError when non-empty persisted JSON is malformed or misses required signature identities.
    [[nodiscard]] static std::optional<core::FunctionSignature> parse_durable_signature(std::string_view serialized) {
        if (serialized.empty())
            return std::nullopt;
        JsonValue document;
        try {
            document = JsonValue::parse(serialized);
        } catch (const std::exception&) {
            throw RpcError{-32000, "Durable inferred prototype JSON is malformed"};
        }
        if (!document.is_object())
            throw RpcError{-32000, "Durable inferred prototype must be a JSON object"};
        const auto* return_type = document.find("returnType");
        const auto* convention = document.find("callingConvention");
        const auto* parameters = document.find("parameters");
        if (return_type == nullptr || !return_type->is_string() || convention == nullptr || !convention->is_string() ||
            parameters == nullptr || !parameters->is_array())
            throw RpcError{-32000, "Durable inferred prototype is missing required signature fields"};
        core::FunctionSignature signature;
        signature.return_type = core::DataTypeId{return_type->string()};
        signature.calling_convention.name = convention->string();
        const auto read_boolean = [&](std::string_view key) {
            const auto* value = document.find(key);
            if (value == nullptr || !value->is_boolean())
                throw RpcError{-32000, "Durable inferred prototype contains an invalid " + std::string{key}};
            return value->boolean();
        };
        signature.no_return = read_boolean("noReturn");
        signature.variadic = read_boolean("variadic");
        signature.inline_hint = read_boolean("inline");
        signature.this_call = read_boolean("thisCall");
        if (const auto* source = document.find("source"); source != nullptr && source->is_string())
            signature.source = source->string();
        for (const auto& value : parameters->array()) {
            if (!value.is_object())
                throw RpcError{-32000, "Durable inferred prototype contains a non-object parameter"};
            const auto* id = value.find("id");
            const auto* name = value.find("name");
            const auto* type = value.find("type");
            const auto* ordinal = value.find("ordinal");
            const auto* indirect = value.find("indirect");
            if (id == nullptr || !id->is_string() || name == nullptr || !name->is_string() || type == nullptr ||
                !type->is_string() || ordinal == nullptr || !ordinal->is_integer() || indirect == nullptr ||
                !indirect->is_boolean() || ordinal->integer() < 0 ||
                ordinal->integer() > std::numeric_limits<std::uint32_t>::max())
                throw RpcError{-32000, "Durable inferred prototype contains an invalid parameter"};
            core::FunctionParameter parameter;
            parameter.id = id->string();
            parameter.name = name->string();
            parameter.type = core::DataTypeId{type->string()};
            parameter.ordinal = static_cast<std::uint32_t>(ordinal->integer());
            parameter.indirect = indirect->boolean();
            signature.parameters.push_back(std::move(parameter));
        }
        return signature;
    }

    /// Finds a function name occurrence that begins a declaration instead of matching an include path or comment.
    /// @param source Generated header or implementation text to search.
    /// @param function_name Canonical source name emitted in the declaration.
    /// @param search_start Initial position in the document.
    /// @return Byte offset of a name followed by its parameter list, or npos when no declaration is present.
    [[nodiscard]] static std::size_t
    find_function_declaration_name(std::string_view source, std::string_view function_name, std::size_t search_start) {
        if (function_name.empty())
            return std::string_view::npos;
        const auto is_identifier_character = [](char character) {
            const auto value = static_cast<unsigned char>(character);
            return std::isalnum(value) || character == '_';
        };
        for (auto offset = source.find(function_name, search_start); offset != std::string_view::npos;
             offset = source.find(function_name, offset + 1U)) {
            const auto end = offset + function_name.size();
            if (offset > 0U && is_identifier_character(function_name.front()) &&
                is_identifier_character(source[offset - 1U]))
                continue;
            if (end < source.size() && is_identifier_character(function_name.back()) &&
                is_identifier_character(source[end]))
                continue;
            auto after_name = source.find_first_not_of(" \t\r\n", end);
            if (after_name == std::string_view::npos || source[after_name] != '(')
                continue;
            const auto line_start = source.rfind('\n', offset);
            auto declaration_prefix =
                source.substr(line_start == std::string_view::npos ? 0U : line_start + 1U,
                              offset - (line_start == std::string_view::npos ? 0U : line_start + 1U));
            const auto first = declaration_prefix.find_first_not_of(" \t\r");
            if (first != std::string_view::npos) {
                declaration_prefix.remove_prefix(first);
                if (declaration_prefix.starts_with("//") || declaration_prefix.starts_with("*") ||
                    declaration_prefix.starts_with("#"))
                    continue;
            }
            return offset;
        }
        return std::string_view::npos;
    }

    /// Converts a byte offset in generated ASCII source to a zero-based line/character pair.
    /// @param source Source text to inspect or transform.
    /// @param offset Offset from the start of the associated address space, buffer, or source text.
    [[nodiscard]] static std::pair<std::uint32_t, std::uint32_t> source_position(std::string_view source,
                                                                                 std::size_t offset) {
        const auto bounded_offset = std::min(offset, source.size());
        const auto line_start = source.rfind('\n', bounded_offset);
        const auto line = static_cast<std::uint32_t>(std::count(source.begin(), source.begin() + bounded_offset, '\n'));
        const auto character = bounded_offset - (line_start == std::string_view::npos ? 0U : line_start + 1U);
        return {line, static_cast<std::uint32_t>(character)};
    }

    /// Queues source generation for the selected analyzed function without waiting for native work or publication.
    /// @param params JSON-RPC request containing the stable function `entityId`.
    /// @return Mutation-shaped invalidation paths for the function implementation and declaration header.
    /// @throws RpcError when the project is unanalyzed, the function is unknown, or durable queue admission fails.
    [[nodiscard]] JsonValue refresh_source_entity(const JsonValue& params) {
        const auto entity_id = required_string(params, "entityId");
        const auto* ensure_only_value = params.find("ensureOnly");
        if (ensure_only_value != nullptr && !ensure_only_value->is_boolean())
            throw RpcError{-32602, "ensureOnly must be a boolean"};
        const bool ensure_only = ensure_only_value != nullptr && ensure_only_value->boolean();
        const auto facade = context_.project_state.facade;
        const auto query = facade ? facade->query() : nullptr;
        const auto snapshot = query ? query->pinned_snapshot() : nullptr;
        if (!snapshot)
            return source_mutation(params, "refresh");
        if (!context_.project_state.facade || !context_.project_state.analyzed)
            throw RpcError{-32001, "Analyze the project before generating function source."};

        // The interactive workspace retains only a bounded function page. Resolve a selected identity directly from
        // the indexed project query so listing navigation works even when source/tree deliberately deferred its
        // project-wide function inventory.
        const auto selected = snapshot->function_by_identity(entity_id);
        if (!selected)
            throw RpcError{-32001, "Selected function could not be resolved: " + selected.error().message};
        if (!selected->has_value())
            return source_mutation(params, "refresh");
        const auto& function = selected->value();
        if (function.external)
            throw RpcError{-32001, "External functions cannot be queued for local decompilation."};
        if (!source::is_function_source_candidate(function))
            throw RpcError{-32001, "Selected function has no body range to decompile."};

        telemetry::Span span{"source.function.refresh.enqueue", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        span.attribute("recode.source.materialization.scope", "single_function");
        span.attribute("recode.function.external", false);
        span.attribute("recode.function.body_range_count", static_cast<std::int64_t>(function.body.ranges().size()));
        const auto source_relative =
            assigned_function_source_relative_path(snapshot, function, core::GeneratedSourceEntityRole::definition);
        const auto header_relative =
            assigned_function_source_relative_path(snapshot, function, core::GeneratedSourceEntityRole::declaration);
        span.attribute("recode.source.materialization.file_count",
                       static_cast<std::int64_t>(header_relative.empty() ? 1 : 2));
        if (ensure_only) {
            const auto source_path =
                std::filesystem::path{context_.project_state.descriptor.rootPath} / "recode" / source_relative;
            std::error_code status_error;
            const auto header_path =
                std::filesystem::path{context_.project_state.descriptor.rootPath} / "recode" / header_relative;
            const bool source_exists = std::filesystem::is_regular_file(source_path, status_error);
            // A missing selected artifact is the expected case; Windows may report it through the error code.
            if (status_error == std::errc::no_such_file_or_directory)
                status_error.clear();
            if (status_error) {
                span.fail(
                    core::Error::make(core::DiagnosticCode::resource_unavailable,
                                      "Unable to inspect the selected generated source: " + status_error.message()),
                    "inspect_selected_source");
                throw RpcError{-32001, "Unable to inspect the selected generated source: " + status_error.message()};
            }
            const bool header_exists =
                header_relative.empty() || std::filesystem::is_regular_file(header_path, status_error);
            if (status_error == std::errc::no_such_file_or_directory)
                status_error.clear();
            if (status_error) {
                span.fail(
                    core::Error::make(core::DiagnosticCode::resource_unavailable,
                                      "Unable to inspect the selected generated header: " + status_error.message()),
                    "inspect_selected_header");
                throw RpcError{-32001, "Unable to inspect the selected generated header: " + status_error.message()};
            }
            const bool materialized = source_exists && header_exists;
            span.attribute("recode.source.materialization.already_present", materialized);
            if (materialized) {
                span.result("already_materialized");
                return object(
                    {{"entityId", entity_id},
                     {"changedFiles", JsonValue::Array{}},
                     {"removedFiles", JsonValue::Array{}},
                     {"invalidatedFiles", header_relative.empty() ? JsonValue::Array{source_relative.generic_string()}
                                                                  : JsonValue::Array{source_relative.generic_string(),
                                                                                     header_relative.generic_string()}},
                     {"sourceVersion", static_cast<std::int64_t>(source_version())}});
            }
        }
        context_.invalidate_function_source_artifacts(entity_id);
        const auto queued =
            context_.project_state.facade->enqueue_decompilation_refresh({}, {entity_id}, false, 0, {}, true);
        if (!queued) {
            span.fail(queued.error(), "enqueue_selected_function");
            throw RpcError{-32001, "Selected function source could not be queued: " + queued.error().message};
        }
        span.result("queued");
        return object({{"entityId", entity_id},
                       {"changedFiles", JsonValue::Array{}},
                       {"removedFiles", JsonValue::Array{}},
                       {"invalidatedFiles",
                        header_relative.empty()
                            ? JsonValue::Array{source_relative.generic_string()}
                            : JsonValue::Array{source_relative.generic_string(), header_relative.generic_string()}},
                       {"sourceVersion", static_cast<std::int64_t>(source_version())}});
    }

    /// Persists one namespace rename as a sparse path override and republishes only the selected generated header.
    /// @param params JSON-RPC parameters: `namespaceId`, `newName`, and `documentPath`; grouped headers may also
    /// provide the selected `functionId` whose namespace wrapper is being edited.
    /// @return Mutation metadata for the namespace and the selected header invalidated for shared source refresh.
    [[nodiscard]] JsonValue rename_namespace(const JsonValue& params) {
        telemetry::Span span{"rpc.source.rename_namespace", telemetry::current_operation_id(),
                             telemetry::SpanKind::server, "rpc"};
        span.attribute("rpc.method", "source/renameNamespace");
        const auto namespace_id_text = required_string(params, "namespaceId");
        const auto new_name = required_string(params, "newName");
        const auto document_path = required_string(params, "documentPath");
        const auto* selected_function_id = params.find("functionId");
        if (selected_function_id != nullptr &&
            (!selected_function_id->is_string() || selected_function_id->string().empty() ||
             selected_function_id->string().size() > 512U))
            throw RpcError{-32602, "functionId must be a nonempty stable function identity"};
        if (namespace_id_text.size() > 256U || new_name.size() > 4096U)
            throw RpcError{-32602, "namespaceId and newName exceed their supported lengths"};
        const auto is_identifier_start = [](unsigned char character) {
            return (character >= 'A' && character <= 'Z') || (character >= 'a' && character <= 'z') ||
                   character == '_';
        };
        const auto is_identifier_continue = [&](unsigned char character) {
            return is_identifier_start(character) || (character >= '0' && character <= '9');
        };
        if (new_name.empty() || !is_identifier_start(static_cast<unsigned char>(new_name.front())) ||
            !std::ranges::all_of(std::string_view{new_name}.substr(1U), [&](char character) {
                return is_identifier_continue(static_cast<unsigned char>(character));
            }))
            throw RpcError{-32602, "newName must be a valid C++ namespace identifier"};
        if (!context_.project_state.facade)
            throw RpcError{-32001, "A project must be open before renaming a namespace"};
        const auto query_owner = context_.project_state.facade->query();
        auto query = query_owner ? query_owner->pinned_snapshot() : nullptr;
        if (!query)
            throw RpcError{-32001, "The project query is unavailable while renaming a namespace"};
        const core::NamespaceId namespace_id{namespace_id_text};
        const auto selected_path = query->namespace_path_by_id_checked(namespace_id);
        if (!selected_path)
            throw RpcError{-32001, "Unable to resolve namespace identity: " + selected_path.error().message};
        if (!selected_path->has_value())
            throw RpcError{-32602, "The selected namespace identity is no longer current"};
        const auto& namespace_path = **selected_path;

        const auto relative_path = GeneratedSourceRepository::generated_source_relative_path(
            document_path, context_.project_state.descriptor.rootPath);
        if (!relative_path || !relative_path->ends_with(".h"))
            throw RpcError{-32602, "Namespace rename requires a generated header"};

        // Imported type headers may only have a legacy DataTypeFileBinding row, while Group Methods produces a
        // mixed generated-source layout (type and function declarations) under classes/.../*.h. Accept either
        // indexed owner, but only let the grouped-header path through when the caller identifies a declaration
        // member in that exact file.
        const auto file_result = query->data_type_file_by_path(*relative_path);
        if (!file_result)
            throw RpcError{-32001, "Unable to resolve the generated type header: " + file_result.error().message};
        const bool selected_type_file =
            file_result->has_value() && file_result->value().relative_path == *relative_path;
        std::optional<std::string> publish_file_id;
        std::optional<core::SourceFileIdentity> source_file_seed;
        bool selected_generated_header{};
        if (selected_type_file) {
            publish_file_id = file_result->value().id;
            source_file_seed = core::SourceFileIdentity{core::SourceFileIdentityKind::data_type_binding,
                                                        file_result->value().id};
        } else if (selected_function_id != nullptr) {
            const auto layout_result = query->generated_source_file_by_path(*relative_path);
            if (!layout_result)
                throw RpcError{-32001, "Unable to resolve the grouped generated header: " +
                                           layout_result.error().message};
            if (layout_result->has_value()) {
                const auto& layout = layout_result->value();
                const core::GeneratedSourceFileMember selected_member{
                    core::GeneratedSourceEntityKind::function, selected_function_id->string(),
                    core::GeneratedSourceEntityRole::declaration};
                if (layout.kind == core::GeneratedSourceFileKind::header &&
                    std::ranges::find(layout.members, selected_member) != layout.members.end()) {
                    selected_generated_header = true;
                    publish_file_id = layout.id;
                    source_file_seed = core::SourceFileIdentity{core::SourceFileIdentityKind::generated_layout,
                                                                layout.id};
                }
            }
            if (!publish_file_id)
                throw RpcError{-32602, "The selected function does not own the grouped generated header"};
        } else {
            const auto layout_result = query->generated_source_file_by_path(*relative_path);
            if (!layout_result)
                throw RpcError{-32001, "Unable to resolve the generated header: " +
                                           layout_result.error().message};
            if (layout_result->has_value()) {
                const auto& layout = layout_result->value();
                selected_generated_header = layout.kind == core::GeneratedSourceFileKind::header &&
                                            !layout.members.empty();
                if (selected_generated_header) {
                    publish_file_id = layout.id;
                    source_file_seed = core::SourceFileIdentity{core::SourceFileIdentityKind::generated_layout,
                                                                layout.id};
                }
            }
            if (!selected_generated_header)
                throw RpcError{-32602, "The selected path is not an indexed generated header"};
        }

        JsonValue::Object source_map_params{{"documentPath", document_path}};
        // A legacy indexed type binding may live outside the conventional types/ directory. Pass the exact owner
        // resolved above so source_map does not classify it as an ordinary non-type document and return no entries.
        if (selected_type_file)
            source_map_params.emplace("typeFileRelativePath", *relative_path);
        if (selected_function_id != nullptr)
            source_map_params.emplace("functionId", selected_function_id->string());
        const auto selected_map = source_map(JsonValue{std::move(source_map_params)}, query);
        const auto mapped_namespace = std::ranges::find_if(selected_map.at("entries").array(),
                                                           [&](const auto& entry) {
            const auto* type = entry.find("entityType");
            const auto* id = entry.find("namespaceId");
            return type != nullptr && type->is_string() && type->string() == "namespace" && id != nullptr &&
                   id->is_string() && id->string() == namespace_id.value();
        });
        if (mapped_namespace == selected_map.at("entries").array().end())
            throw RpcError{-32602, "The namespace is not mapped in the selected generated header"};
        const auto separator = namespace_path.rfind("::");
        auto new_path = namespace_path.substr(0U, separator == std::string::npos ? 0U : separator + 2U);
        new_path += new_name;
        if (new_path == namespace_path)
            return object({{"entityId", namespace_id.value()},
                           {"changedFiles", JsonValue::Array{}},
                           {"removedFiles", JsonValue::Array{}},
                           {"invalidatedFiles", JsonValue::Array{}},
                           {"sourceVersion", static_cast<std::int64_t>(source_version())}});

        const auto expected_revision = query->current_revision();
        // The namespace path and selected-file evidence are now copied into local values. Release the shared-cache
        // reader before committing the rename, then let the facade reject any intervening project revision change.
        query.reset();
        const auto committed = context_.project_state.facade->rename_namespace(
            namespace_id, namespace_path, new_path, expected_revision, std::move(source_file_seed));
        if (!committed)
            throw RpcError{-32001, "Namespace rename was not committed: " + committed.error().message};

        auto result = object({{"entityId", namespace_id.value()},
                              {"changedFiles", JsonValue::Array{}},
                              {"removedFiles", JsonValue::Array{}},
                              {"invalidatedFiles", JsonValue::Array{*relative_path}},
                              {"sourceVersion", static_cast<std::int64_t>(source_version())}})
                          .object();
        span.attribute("recode.source.namespace.id", namespace_id.value());
        span.attribute("recode.source.namespace.new_path", new_path);
        span.attribute("recode.source.namespace.selected_file", *relative_path);
        span.attribute("recode.source.namespace.selected_generated_header", selected_generated_header);
        span.result("source_refresh_queued");
        return JsonValue{std::move(result)};
    }

    /// Builds a lock-scoped context and delegates generated-source edits to the mutation coordinator.
    /// @param params JSON-RPC parameter object supplied by the caller.
    /// @param operation P-code operation or JSON operation value to inspect.
    [[nodiscard]] JsonValue source_mutation(const JsonValue& params, std::string_view operation) {
        std::string source_owner_function_id;
        const JsonValue* requested_owner = params.find("symbolId");
        if (requested_owner == nullptr)
            requested_owner = params.find("entityId");
        if (requested_owner == nullptr)
            requested_owner = params.find("functionId");
        std::optional<std::unique_lock<std::recursive_mutex>> source_header_publication_lock;
        if (operation == "rename" && requested_owner != nullptr && requested_owner->is_string() &&
            context_.project_state.facade) {
            std::optional<std::string> selected_header_path;
            {
                const auto live_query = context_.project_state.facade->query();
                const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
                if (query) {
                    const auto requested_id = requested_owner->string();
                    if (const auto type = query->data_type(requested_id)) {
                        if (!type->file_id.empty()) {
                            const auto binding = query->data_type_file(type->file_id);
                            if (!binding)
                                throw RpcError{-32001, "Unable to resolve the renamed type's generated header: " +
                                                           binding.error().message};
                            if (binding->has_value())
                                selected_header_path = binding->value().relative_path;
                        }
                        if (!selected_header_path) {
                            const auto owner = query->generated_source_file_for_member(
                                core::GeneratedSourceEntityKind::data_type, type->id,
                                core::GeneratedSourceEntityRole::declaration);
                            if (!owner)
                                throw RpcError{-32001, "Unable to resolve the renamed type's generated header: " +
                                                           owner.error().message};
                            if (owner->has_value())
                                selected_header_path = owner->value().relative_path;
                        }
                    } else {
                        const auto global_id = canonical_global_symbol_id(query, requested_id);
                        const auto symbol = query->symbol_by_identity(global_id);
                        if (symbol && (symbol->kind == core::SymbolKind::data ||
                                       symbol->kind == core::SymbolKind::label) && symbol->address) {
                            const auto owner = query->generated_source_file_for_member(
                                core::GeneratedSourceEntityKind::global, global_id,
                                core::GeneratedSourceEntityRole::declaration);
                            if (!owner)
                                throw RpcError{-32001, "Unable to resolve the renamed global's generated header: " +
                                                           owner.error().message};
                            if (owner->has_value())
                                selected_header_path = owner->value().relative_path;
                        }
                    }
                }
            }
            if (selected_header_path && std::filesystem::path{*selected_header_path}.extension() == ".h") {
                telemetry::Span lock_span{"source.mutation.header_path_reservation", telemetry::current_operation_id(),
                                          telemetry::SpanKind::internal, "source"};
                lock_span.attribute("recode.source.file.relative_path", *selected_header_path);
                const auto started_at = std::chrono::steady_clock::now();
                source_header_publication_lock.emplace(source_file_publication_lock_for(*selected_header_path));
                lock_span.attribute("recode.source.file.path_lock_wait_us",
                                    std::chrono::duration_cast<std::chrono::microseconds>(
                                        std::chrono::steady_clock::now() - started_at)
                                        .count());
                lock_span.result("reserved_before_mutation");
            }
        }
        if (requested_owner != nullptr && requested_owner->is_string()) {
            source_owner_function_id = requested_owner->string();
            const auto parameter_separator = source_owner_function_id.find(".parameter.");
            const auto local_separator = source_owner_function_id.find(".local.");
            const auto owner_separator = parameter_separator == std::string::npos ? local_separator
                                         : local_separator == std::string::npos
                                             ? parameter_separator
                                             : std::min(parameter_separator, local_separator);
            if (owner_separator != std::string::npos)
                source_owner_function_id.resize(owner_separator);
        }
        std::optional<std::string> source_owner_definition_path;
        std::optional<std::string> source_owner_declaration_path;
        if (!source_owner_function_id.empty() && context_.project_state.facade) {
            const auto live_query = context_.project_state.facade->query();
            const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
            if (query) {
                const auto copy_owner_path = [&](core::GeneratedSourceEntityRole role) -> std::optional<std::string> {
                    const auto owner = query->generated_source_file_for_member(
                        core::GeneratedSourceEntityKind::function, source_owner_function_id, role);
                    if (!owner)
                        throw RpcError{-32001, "Unable to resolve function source ownership before mutation: " +
                                                   owner.error().message};
                    return owner->has_value() ? std::optional<std::string>{owner->value().relative_path} : std::nullopt;
                };
                source_owner_definition_path = copy_owner_path(core::GeneratedSourceEntityRole::definition);
                source_owner_declaration_path = copy_owner_path(core::GeneratedSourceEntityRole::declaration);
            }
        }
        return source::SourceMutationCoordinator::apply(
            params, operation,
            source::SourceMutationContext{
                .facade = context_.project_state.facade,
                .resolve_project_global =
                    [this](std::string_view symbol_id) -> std::optional<source::ProjectGlobalSymbol> {
                    const auto query = context_.project_state.facade ? context_.project_state.facade->query() : nullptr;
                    if (!query)
                        return std::nullopt;
                    const auto identity = canonical_global_symbol_id(query, symbol_id);
                    const auto symbol = query->symbol_by_identity(identity);
                    if (!symbol ||
                        (symbol->kind != core::SymbolKind::data && symbol->kind != core::SymbolKind::label) ||
                        !symbol->address)
                        return std::nullopt;
                    return source::ProjectGlobalSymbol{identity, symbol->name};
                },
                .source_owner_function_id = std::move(source_owner_function_id),
                .source_owner_definition_path = std::move(source_owner_definition_path),
                .source_owner_declaration_path = std::move(source_owner_declaration_path),
                .project_id = context_.project_state.descriptor.id,
                .functions = context_.query_state.functions,
                .variable_renames = context_.source_state.variable_renames,
                .global_renames = context_.source_state.global_renames,
                .function_renames = context_.source_state.function_renames,
                .global_symbol_names = context_.source_state.global_symbol_names,
                .parameter_symbol_names = context_.source_state.parameter_symbol_names,
                .local_symbol_names = context_.source_state.local_symbol_names,
                .symbol_names_mutex = context_.source_state.symbol_names_mutex,
                .global_type_overrides = context_.source_state.global_type_overrides,
                .local_type_overrides = context_.source_state.local_type_overrides,
                .local_variable_type_bindings = context_.source_state.local_variable_type_bindings,
                .local_type_signature_overrides = context_.source_state.local_type_signature_overrides,
                .source_revision = context_.source_state.source_revision,
                .repository = context_.source_state.repository,
                .refresh_function_snapshot =
                    [this](std::string_view function_id) { invoke_refresh_function_snapshot(function_id); },
                .publish_global_header =
                    [this](std::string_view symbol_id) { return publish_global_type_header(symbol_id); },
                .invalidate_function_source_artifacts =
                    [this](std::string_view function_id) {
                        context_.invalidate_function_source_artifacts(function_id);
                    },
                .enqueue_global_symbol_dependents =
                    [this](std::string_view symbol_id) {
                        const std::vector<decompilation_index::DependencyKey> keys{
                            {decompilation_index::DependencyEntityKind::global_symbol, std::string{symbol_id}, {}}};
                        const auto queued = context_.project_state.facade->enqueue_decompilation_refresh(
                            keys, {}, false, 0,
                            [this](std::span<const std::string> function_ids) {
                                // Overlays change source presentation without changing native input fingerprints. Evict
                                // only the indexed users so the durable publisher cannot reuse their old cached text.
                                for (const auto& function_id : function_ids)
                                    context_.invalidate_function_source_artifacts(function_id);
                            },
                            true, context_.source_state.source_revision);
                        if (!queued)
                            throw RpcError{-32001,
                                           "Global symbol dependents could not be queued: " + queued.error().message};
                    },
                .generated_function_artifact = [this](const auto& function) -> source::GeneratedArtifactHandle {
                    return generated_function_artifact(function);
                },
                .function_signature_for_source =
                    [this](const auto& function, std::string_view source_text) {
                        return function_signature_for_source(function, source_text);
                    },
                .build_type_mutation_result =
                    [this](std::string entity_id, std::uint64_t revision, std::string affected_type_id) {
                        return type_mutation_result(std::move(entity_id), revision, std::move(affected_type_id));
                    },
                .integer_bitfield_type_width =
                    [this](std::string_view type_id, std::set<std::string>& active_types) {
                        return type_rpc_service().integer_bitfield_type_width(type_id, active_types);
                    },
                .source_version = [this] { return source_version(); },
                .source_artifact_cache_key =
                    [this](const auto& function) { return source_artifact_cache_key(function); },
                .find_identifier = [](std::string_view text, std::string_view identifier,
                                      std::size_t start) { return find_identifier(text, identifier, start); }});
    }
    /// Converts a canonical type kind to the frontend wire spelling.
    /// @param kind Data-type category to serialize for the RPC response.
    [[nodiscard]] static std::string type_wire_kind(core::DataTypeKind kind) {
        return TypeRendering::wire_kind(kind);
    }

    /// Finds one complete identifier token without matching a substring inside another identifier.
    /// @param line Source line or log line to process.
    /// @param token Cancellation token or authentication token associated with the operation.
    /// @param start The start input used to identify or retrieve the requested value.
    [[nodiscard]] static std::optional<std::size_t> find_identifier(std::string_view line, std::string_view token,
                                                                    std::size_t start = 0) {
        return TypeRendering::find_identifier(line, token, start);
    }

    /// Resolves a stable data-type ID to the unparenthesized spelling emitted in generated source.
    /// @param id Stable identity of the item to look up or change.
    /// @param project_query Optional caller query reused with the surrounding RPC operation.
    /// @return C++ source spelling for the type, or its stable ID when no descriptor can be resolved.
    [[nodiscard]] std::string current_namespace_path_for(
        std::string_view imported_path,
        std::shared_ptr<const core::contracts::IProjectQuery> project_query = {}) const {
        const auto live_query = project_query ? std::move(project_query) : type_lookup_query();
        const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
        const auto mappings = namespace_path_mapping_index(query);
        if (!mappings)
            throw RpcError{-32001, "Unable to load namespace rename mappings: " + mappings.error().message};
        return core::current_namespace_path(**mappings, imported_path);
    }

    /// Resolves an entity's current namespace path by its stable identity.
    /// @param namespace_id Stable namespace identity recorded on the entity snapshot.
    /// @param project_query Optional pinned project query to reuse for the surrounding operation.
    /// @return The current namespace path, or an empty path for an unnamespaced entity.
    [[nodiscard]] std::string current_namespace_path_for(
        const core::NamespaceId& namespace_id,
        std::shared_ptr<const core::contracts::IProjectQuery> project_query = {}) const {
        if (namespace_id.empty())
            return {};
        const auto live_query = project_query ? std::move(project_query) : type_lookup_query();
        if (!live_query)
            throw RpcError{-32001, "Cannot resolve a namespace identity without an open project query"};
        const auto query = live_query->pinned_snapshot();
        if (!query)
            throw RpcError{-32001, "Cannot resolve a namespace identity without a pinned project query"};
        const auto path = query->namespace_path_by_id_checked(namespace_id);
        if (!path)
            throw RpcError{-32001, "Unable to resolve namespace identity: " + path.error().message};
        if (!*path)
            throw RpcError{-32001, "Namespace identity is absent from the current project catalog"};
        return **path;
    }

    /// Resolves a current user-visible path back to its imported spelling for indexed canonical-name searches.
    [[nodiscard]] std::string original_namespace_path_for(
        std::string_view current_path,
        std::shared_ptr<const core::contracts::IProjectQuery> project_query = {}) const {
        const auto live_query = project_query ? std::move(project_query) : type_lookup_query();
        const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
        const auto mappings = namespace_path_mapping_index(query);
        if (!mappings)
            throw RpcError{-32001, "Unable to load namespace rename mappings: " + mappings.error().message};
        return core::original_namespace_path(**mappings, current_path);
    }

    [[nodiscard]] std::string
    source_type_spelling_for_id(std::string_view id,
                                std::shared_ptr<const core::contracts::IProjectQuery> project_query = {}) const {
        const auto live_query = project_query ? std::move(project_query) : type_lookup_query();
        const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
        const auto mappings = namespace_path_mapping_index(query);
        if (!mappings)
            throw RpcError{-32001, "Unable to load namespace rename mappings: " + mappings.error().message};
        const auto resolver = [query, mappings](std::string_view type_id) -> std::optional<core::DataTypeDescriptor> {
            auto type = query ? query->data_type(type_id) : std::nullopt;
            if (type)
                type->namespace_name = core::current_namespace_path(**mappings, type->namespace_name);
            return type;
        };
        return TypeRendering::source_spelling(id, resolver);
    }

    /// Produces a valid C++ declarator for arrays and pointers while preserving the caller's stable source name.
    /// @param id Stable ID of the data type being declared.
    /// @param declarator Name or abstract declarator to place in the generated declaration.
    /// @param project_query Optional current or revision-pinned query reused with the surrounding RPC operation.
    /// @param root_type Optional descriptor already resolved by the caller for this exact root identity.
    /// @return A C++ declaration such as `uint32_t values[4]` or `uint32_t (*pointer)[4]`.
    [[nodiscard]] std::string
    source_type_declaration_for_id(std::string_view id, std::string declarator,
                                   std::shared_ptr<const core::contracts::IProjectQuery> project_query = {},
                                   std::optional<core::DataTypeDescriptor> root_type = {}) const {
        // Keep a caller-supplied query view intact so the root descriptor and dependent type lookups use the same
        // current or pinned catalog. Callers without one get a fresh pinned source query.
        const auto query = project_query ? std::move(project_query) : [&] {
            const auto live_query = type_lookup_query();
            return live_query ? live_query->pinned_snapshot() : nullptr;
        }();
        const auto mappings = namespace_path_mapping_index(query);
        if (!mappings)
            throw RpcError{-32001, "Unable to load namespace rename mappings: " + mappings.error().message};
        const auto resolver = [query, mappings, id, root_type = std::move(root_type)](
                                  std::string_view type_id) -> std::optional<core::DataTypeDescriptor> {
            std::optional<core::DataTypeDescriptor> type;
            if (root_type && type_id == id)
                type = root_type;
            else
                type = query ? query->data_type(type_id) : std::nullopt;
            if (type)
                type->namespace_name = core::current_namespace_path(**mappings, type->namespace_name);
            return type;
        };
        return TypeRendering::source_declaration(id, std::move(declarator), resolver);
    }

    /// Resolves a stable data-type ID to the complete C++ spelling used by DTOs.
    /// @param id Stable identity of the item to look up or change.
    /// @param project_query Optional caller query reused with the surrounding RPC operation.
    /// @return User-facing type spelling or a stable fallback when no descriptor can be resolved.
    [[nodiscard]] std::string
    type_name_for_id(std::string_view id,
                     std::shared_ptr<const core::contracts::IProjectQuery> project_query = {}) const {
        const auto live_query = project_query ? std::move(project_query) : type_lookup_query();
        const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
        const auto mappings = namespace_path_mapping_index(query);
        if (!mappings)
            throw RpcError{-32001, "Unable to load namespace rename mappings: " + mappings.error().message};
        const auto resolver = [query, mappings](std::string_view type_id) -> std::optional<core::DataTypeDescriptor> {
            auto type = query ? query->data_type(type_id) : std::nullopt;
            if (type)
                type->namespace_name = core::current_namespace_path(**mappings, type->namespace_name);
            return type;
        };
        return TypeRendering::display_name(id, resolver);
    }

    /// Converts a canonical generated-file binding to its complete wire DTO.
    /// Builds the type service with the current project and narrow rendering/source-tree callbacks.
    [[nodiscard]] TypeRpcService type_rpc_service() {
        // Scope descriptor and rendered-name reuse to this RPC so field types share SQLite reads without stale cache
        // state surviving a project mutation or a later request.
        auto descriptors = std::make_shared<std::unordered_map<std::string, std::optional<core::DataTypeDescriptor>>>();
        auto rendered_names = std::make_shared<std::unordered_map<std::string, std::string>>();
        const auto resolve_type_name = [this, descriptors, rendered_names](std::string_view id) {
            if (const auto cached = rendered_names->find(std::string{id}); cached != rendered_names->end())
                return cached->second;

            // Remember absent IDs as well, because partial project models can repeat one unresolved type reference.
            const auto resolve_descriptor = [this, descriptors](std::string_view requested_id) {
                const auto [cached, inserted] = descriptors->try_emplace(std::string{requested_id});
                if (inserted)
                    cached->second = context_.project_state.facade
                                         ? context_.project_state.facade->query()->data_type(requested_id)
                                         : std::nullopt;
                return cached->second;
            };
            auto name = TypeRendering::display_name(id, resolve_descriptor);
            rendered_names->emplace(std::string{id}, name);
            return name;
        };
        return TypeRpcService{TypeRpcContext{
            context_.project_state.facade, context_.project_state.descriptor.rootPath,
            context_.listing_state.marker_sequence, resolve_type_name,
            [this](std::string_view id) {
                // Type detail timestamps must include the aggregate kind so SQLite can seek
                // event_history_target_recent instead of scanning every project event by ID.
                if (!context_.project_state.facade)
                    return std::uint64_t{};
                const auto query = context_.project_state.facade->query();
                if (!query)
                    return std::uint64_t{};
                const std::array<std::string, 1U> identities{std::string{id}};
                const auto timestamps = query->last_modified_at_batch(identities, "type");
                return timestamps && timestamps->size() == 1U ? timestamps->front() : std::uint64_t{};
            },
            [this] { return source_version(); },
            [this](std::string_view id) { context_.invalidate_function_source_artifacts_for_type(id); },
            [this](std::string entity_id, std::uint64_t revision, std::string function_id) {
                return function_source_mutation_result(std::move(entity_id), revision, function_id);
            },
            [this](std::string_view entity_id, std::string_view affected_type_id) {
                return publish_type_header(entity_id, affected_type_id);
            },
            [this](const core::DataTypeDescriptor& type, std::shared_ptr<const core::contracts::IProjectQuery> query) {
                if (!query)
                    throw RpcError{-32001, "A pinned project query is required to render a type report declaration."};
                core::DataTypeFileBinding binding;
                if (!type.file_id.empty()) {
                    const auto indexed_binding = query->data_type_file(type.file_id);
                    if (!indexed_binding)
                        throw RpcError{-32001, "Unable to resolve a type report's generated header: " +
                                                   indexed_binding.error().message};
                    if (indexed_binding->has_value())
                        binding = indexed_binding->value();
                }
                if (binding.relative_path.empty()) {
                    binding.id = "type-file.report-preview";
                    binding.relative_path = "types/type_report_preview.h";
                    binding.type_ids.push_back(type.id);
                }
                return generated_type_file(std::vector<core::DataTypeDescriptor>{type}, binding.relative_path,
                                           std::move(query), std::addressof(binding));
            }}};
    }

    /// Builds a function-scoped invalidation response without waiting for queued source publication.
    /// @param entity_id Stable identity of the edited function, parameter, or local.
    /// @param revision Canonical project revision produced by the mutation.
    /// @param function_id Owning function identity whose source and header were refreshed.
    /// @return Targeted invalidation paths resolved by one indexed function-identity query.
    /// @throws RpcError when the project query cannot resolve the owning function.
    [[nodiscard]] JsonValue function_source_mutation_result(std::string entity_id, std::uint64_t revision,
                                                            std::string_view function_id) const {
        if (!context_.project_state.facade)
            throw RpcError{-32001, "No project is open"};
        const auto live_query = context_.project_state.facade->query();
        const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
        if (!query)
            throw RpcError{-32001, "The function source mutation owner query is unavailable"};
        const auto projected = query->function_by_identity(function_id);
        if (!projected)
            throw RpcError{-32000, "Unable to read the function source mutation owner: " + projected.error().message};
        if (!projected->has_value())
            throw RpcError{-32001, "The function source mutation owner is absent from the current project projection"};
        const auto& function = projected->value();

        ArtifactChangeSet changes;
        changes.invalidated_files = {source::GeneratedSourceRepository::function_source_relative_path(
                                         function, ".cpp", context_.query_state.project_function_count)
                                         .generic_string(),
                                     source::GeneratedSourceRepository::function_source_relative_path(
                                         function, ".h", context_.query_state.project_function_count)
                                         .generic_string()};
        changes.source_version = source_version();
        changes.revision = revision;
        auto result = changes.to_json().object();
        result.emplace("entityId", std::move(entity_id));
        return JsonValue{std::move(result)};
    }

    /// Shapes source-mutation responses through the type service's shared impact and DTO mapping.
    /// @param entity_id Stable identity of the project entity to inspect or update.
    /// @param revision Project revision associated with the requested operation.
    /// @param affected_type_id Stable identity of the data type affected by the mutation.
    [[nodiscard]] JsonValue type_mutation_result(std::string entity_id, std::uint64_t revision,
                                                 std::string affected_type_id = {}) {
        return type_rpc_service().type_mutation_result(std::move(entity_id), revision, std::move(affected_type_id));
    }

    /// Validates an image ID parameter against the loaded image.
    /// @param params JSON-RPC parameter object supplied by the caller.
    void validate_image(const JsonValue& params) const {
        if (required_string(params, "imageId") != context_.query_state.image_id)
            throw RpcError{-32602, "Unknown image ID"};
    }

    /// Returns a monotonic generated-source version that advances for canonical project revisions and process-local
    /// source overlays. Adding the local counter ensures an overlay still invalidates the manifest when the project
    /// already has a numerically larger persisted revision.
    [[nodiscard]] std::uint64_t source_version() const {
        const auto canonical = context_.project_state.facade
                                   ? context_.project_state.facade->query()->current_revision().value
                                   : std::uint64_t{};
        const auto maximum = std::numeric_limits<std::uint64_t>::max();
        if (context_.source_state.source_revision > maximum - canonical)
            return maximum;
        return canonical + context_.source_state.source_revision;
    }
};

} // namespace recode::runtime::rpc::service
