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
import recode.runtime.rpc.service.source.generated_header_manifest;
import recode.runtime.rpc.service.source.mapping;
import recode.runtime.rpc.service.source.mutations;
import recode.runtime.rpc.service.source.project_metadata;
import recode.services.source_materialization.generated_source_layout_scanner;
import recode.source_materialization.masm;
import recode.source_materialization.masm.data_sections;
import recode.source_materialization.msvc_name_mangler;
import recode.services.source_materialization.type_dependency_closure;
import recode.services.source_materialization.global_source_map_builder;
import recode.services.source_materialization.global_symbol_policy;
import recode.services.source_materialization.global_initializer_planner;
import recode.runtime.rpc.service.source.resolution;
import recode.runtime.rpc.service.source.text_builder;
import recode.runtime.rpc.service.source.type_rendering;
import recode.runtime.rpc.service.source.tree;
import recode.runtime.source_materialization.providers;
import std;

export namespace recode::runtime::rpc::service {
namespace detail {
/// Extracts exact imported-function addresses from call-site reference pages.
/// @param pages Outgoing reference pages for machine-level call instructions.
/// @return Sorted, unique targets only for references that are both call edges and external locations.
[[nodiscard]] std::vector<core::Address>
external_call_targets_from_callsite_pages(std::span<const core::ReferencePage> pages,
                                          bool include_migrated_import_links = false);
/// Returns exact memory cells read by known indirect call instructions.
[[nodiscard]] std::vector<core::Address>
indirect_call_pointer_cells(std::span<const core::ReferencePage> pages,
                            const std::set<core::Address>& indirect_callsites);

/// Bounded Listing or decoded-byte evidence for an unowned address-taken executable target.
struct AddressTakenCodeTargetListingCapture final {
    std::vector<core::contracts::ListingQueryRecord> records;
    std::vector<core::Reference> decoded_operand_references;
    bool missing_listing_start{};
    bool decoded{}; ///< A bounded gap or address-taken body was decoded through its proven end.
    bool rejected_decode{}; ///< Decoding stopped; a retained prefix still requires independent terminal-flow proof.
    bool matched_existing_listing_prefix{}; ///< Image-decoded rows matched an incomplete Listing prefix byte for byte.
    std::optional<core::Address> decode_failure_address;
    std::string decode_failure_bytes;
    std::string decode_failure_reason;
};

/// Captures a target body from indexed Listing rows, decoding a bounded byte gap when Listing has no start row.
/// An explicit end boundary instead decodes the complete bounded instruction gap, including multiple basic blocks.
[[nodiscard]] core::Result<AddressTakenCodeTargetListingCapture> capture_address_taken_code_target_listing(
    recode::runtime::source_materialization::ProjectSourceMaterializationQueryProvider& provider,
    const core::Address& address, const core::MemoryRegion& region, std::stop_token stop = {},
    std::optional<core::Address> end_exclusive = {}, std::uint64_t preferred_image_base = 0U);
/// Capture the original unwind layout constraints for the selected source-owned bodies only.
[[nodiscard]] core::Result<void> capture_masm_unwind_layout_constraints(
    const recode::runtime::source_materialization::ProjectSourceMaterializationQueryProvider& provider,
    recode::source_materialization::masm::Input& input, std::span<const core::FunctionSnapshot> functions);
} // namespace detail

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
using recode::runtime::rpc::service::source::SourceProjectMetadata;
using recode::runtime::rpc::service::source::SourceProjectMetadataRepository;
using recode::runtime::rpc::service::source::SourceResolutionContext;
using recode::runtime::rpc::service::source::SourceResolutionService;
using recode::runtime::rpc::service::source::TypeRendering;
using recode::services::source_materialization::GeneratedSourceLayoutScanner;
using recode::services::source_materialization::GlobalSourceMapBuilder;
using recode::services::source_materialization::GlobalInitializerPlanner;
using recode::services::source_materialization::GlobalSymbolPolicy;
using recode::services::source_materialization::TypeDependencyClosure;

[[nodiscard]] bool global_name_override_matches(std::string_view current_name,
                                                 const std::pair<std::string, std::string>& override) noexcept {
    return GlobalSymbolPolicy::name_override_matches(current_name, override);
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
    /// Controls whether incomplete MASM outputs retain active assembler `.ERR` directives.
    bool masm_non_strict_errors{true};
    /// Source-materialization implementation supplied by the BackendService composition root.
    std::shared_ptr<const core::contracts::ISourceMaterializationService> materialization_service;
    /// Backend-owned worker slot whose lifetime outlives this persistent service collaborator.
    std::jthread& generation_worker;
    /// State mutex shared with the worker and request router while generated artifacts are published.
    std::shared_mutex& state_mutex;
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
                                   const core::Decompilation* native_decompilation = nullptr);

    /// Registers missing default source paths for one bounded coordinator batch before function tasks are admitted.
    /// The batch uses one set-oriented membership lookup, one path-index lookup, and at most one file hydration query.
    [[nodiscard]] core::Result<core::Revision>
    prepare_queued_function_layouts(std::span<const core::FunctionSnapshot> functions,
                                    core::Revision expected_revision);

    /// Evicts cached source presentation for one dependency-index page before its generated files are regenerated.
    /// @param function_ids Stable dependent function identities returned by one bounded reverse-index page.
    void invalidate_queued_function_sources(std::span<const std::string> function_ids);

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
                                                             bool defer_masm_companion,
                                                             std::stop_token stop);

    /// Regenerates one `.cpp` file's MASM companion from its current stable managed source bytes.
    /// @param source_dependencies_refresh_requested Whether the durable task has already queued a source-only refresh.
    /// @return `true` when complete, `false` while referenced C++ linker identities are being published.
    [[nodiscard]] core::Result<bool> regenerate_masm_companion(const core::SourceFileIdentity& identity,
                                                                 std::uint64_t requested_revision,
                                                                 std::string_view input_fingerprint,
                                                                 bool source_dependencies_refresh_requested,
                                                                 std::stop_token stop);

private:
    /// Internal RPC code used to hand a dependency-wait outcome back from the MASM materializer callback.
    static constexpr std::int64_t masm_dependency_pending_error_code{-32003};

    /// Applies one source-location update from a fresh project snapshot. The public handler retries only when its
    /// bounded dependency/layout snapshot became stale before commit.
    [[nodiscard]] JsonValue generated_source_entity_location_set_once(
        const JsonValue& params, bool allow_partial_dependency_coverage);

    /// Generation attached to the current file-task call chain; source workers have independent thread-local state.
    inline static thread_local std::uint64_t active_source_artifact_cache_generation_id_{};

    /// Defers inline MASM publication for a bounded source-refresh file task until its coordinator barrier.
    inline static thread_local bool defer_masm_companion_for_source_publication_{};

    /// Restores the previous MASM publication mode after nested or consecutive source-file task execution.
    class ScopedMasmCompanionDeferral final {
    public:
        explicit ScopedMasmCompanionDeferral(bool defer) noexcept
            : previous_(std::exchange(defer_masm_companion_for_source_publication_, defer)) {}
        ~ScopedMasmCompanionDeferral() {
            defer_masm_companion_for_source_publication_ = previous_;
        }
        ScopedMasmCompanionDeferral(const ScopedMasmCompanionDeferral&) = delete;
        ScopedMasmCompanionDeferral& operator=(const ScopedMasmCompanionDeferral&) = delete;

    private:
        bool previous_{};
    };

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
    [[nodiscard]] static std::mutex& source_artifact_cache_generation_mutex(std::string_view function_id);

    /// Returns a fixed set of reentrant locks that serialize every publisher of the same physical source path.
    /// A collision only serializes unrelated files; it never weakens same-path write safety.
    [[nodiscard]] static std::array<std::recursive_mutex, 128>& source_file_publication_stripes();

    /// Returns the fixed publication lock shared by every writer of one physical generated-source path.
    [[nodiscard]] static std::recursive_mutex& source_file_publication_lock_for(std::string_view relative_path);

    /// Checks whether the durable file index already covers a queued file task's requested revision, including any
    /// enabled MASM companion. The caller holds that file's publication lock so a newer writer cannot race the check.
    [[nodiscard]] bool source_file_index_covers(const core::SourceFileIdentity& identity,
                                                const core::GeneratedSourceFile& file,
                                                std::uint64_t requested_revision) const;

    /// Loads only the type descriptors owned by one selected source file through bounded SQLite batches.
    /// @param type_ids Stable type IDs stored by the selected binding; duplicates are removed before querying.
    /// @param query Pinned project view that supplies the descriptors for this regeneration generation.
    /// @return Descriptors in binding order, excluding IDs no longer present in the current project view.
    [[nodiscard]] static std::vector<core::DataTypeDescriptor>
    load_data_types_for_source_file(std::span<const std::string> type_ids,
                                    const std::shared_ptr<const core::contracts::IProjectQuery>& query);

    /// Adapts a materialized output to runtime publication, then handles MASM and moved-path follow-up behavior.
    /// @param file Materializer output containing typed owner, exact digest, semantic edges, and direct includes.
    /// @throws RpcError when runtime publication or a required follow-up cannot be admitted.
    void publish_materialized_source_file(const core::SourceMaterializedFile& file) const;

    /// Regenerates or removes the adjacent MASM fallback for one just-published implementation file.
    /// Query and working-set bounds are scoped to the indexed members of that `.cpp` file.
    void publish_masm_companion(const core::SourceMaterializedFile& source_file,
                                bool schedule_missing_dependencies = true) const;

    /// Removes one stale file generation without deleting a path that still has a current owner.
    /// @param identity Typed owner whose projection row no longer exists.
    /// @param span Telemetry span receiving the terminal removal result.
    /// @return Success after stale edges are removed, or a diagnostic if indexed state cannot be reconciled.
    [[nodiscard]] core::Result<void> remove_obsolete_source_file(const core::SourceFileIdentity& identity,
                                                                  telemetry::Span& span) const;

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
                             std::shared_ptr<const SourceProjectMetadata> metadata = {}) const;

    /// Publishes one legacy-rendered file after rebuilding its reverse semantic and include edges from bounded inputs.
    void publish_raw_source_file(const core::GeneratedSourceFile& layout, std::string_view content) const;

    /// Routes a durable file task to the existing canonical renderer selected by its current member mix.
    /// @param file Current projected file layout loaded by typed owner identity.
    /// @param metadata Optional prepared project metadata used to render a header with its project-wide type plan.
    /// @return Success after the complete current source file and dependency snapshot have been published.
    void publish_current_generated_source_file(const core::GeneratedSourceFile& file,
                                               bool queue_missing_function_artifacts = true,
                                               const SourceProjectMetadata* metadata = nullptr) const;

    /// Resolves one function's current output paths and complete file layouts with bounded batched ownership and
    /// identity reads. The caller pins the project query and fences layout revisions before publication.
    [[nodiscard]] std::optional<std::vector<core::GeneratedSourceFile>>
    existing_function_file_layouts(const core::FunctionSnapshot& function,
                                   std::filesystem::path& source_relative,
                                   std::filesystem::path& header_relative,
                                   const std::shared_ptr<const core::contracts::IProjectQuery>& query) const;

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
    void invoke_refresh_function_snapshot(std::string_view function_id);

    /// Selects the newest canonical model query used by standalone source and type resolution operations.
    /// @return Current live facade query, or the backend's last query when no facade is available.
    /// Request handlers that need a stable multi-step view pass their local pin directly to nested helpers.
    [[nodiscard]] std::shared_ptr<const core::contracts::IProjectQuery> type_lookup_query() const;

    /// Returns an empty legacy path map. Live namespace names are resolved from NamespaceId on bounded entity reads;
    /// paths are mutable labels and cannot safely serve as identity or rename keys.
    [[nodiscard]] core::Result<std::shared_ptr<const core::NamespacePathMappingIndex>>
    namespace_path_mapping_index(std::shared_ptr<const core::contracts::IProjectQuery> query) const;

    /// Resolves snapshot namespace names from their stable IDs before bounded source materialization.
    /// The renderer receives only per-file inputs, so it cannot query the namespace catalog on its own.
    void apply_current_namespace_paths(
        core::SourceMaterializationInput& input,
        const std::shared_ptr<const core::contracts::IProjectQuery>& query) const;

    /// Reads one durable entity timestamp while keeping project query ownership in BackendService.
    /// @param id Stable canonical entity identity whose last-modified timestamp is requested.
    /// @return Durable timestamp, or zero for legacy/non-projected entities as defined by the backend callback.
    [[nodiscard]] std::uint64_t invoke_entity_last_modified(std::string_view id) const;

    /// Request-scoped backend state and callbacks; only the service object persists beyond an individual RPC call.
    BackendSourceRpcContext context_;
    /// Owns the bounded, revision-keyed source catalog snapshot shared by source RPC operations.
    mutable SourceProjectMetadataRepository source_project_metadata_repository_;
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
    /// Restores declaration visibility and physical member order from one bounded generated header scan.
    /// The path-keyed cache and file metadata remain runtime state; marker parsing is a source-materialization policy.
    void include_materialized_type_declarations(const std::filesystem::path& header_path,
                                                std::unordered_map<std::string, bool>& declarations,
                                                core::GeneratedSourceFile* layout = nullptr) const;
    /// Retains one exact header's declaration IDs, bounded by the 16 MiB scan and 50,000-member layout limits.
    mutable std::mutex materialized_type_declaration_cache_mutex_;
    mutable std::optional<MaterializedTypeDeclarationCache> materialized_type_declaration_cache_;

    /// Invalidates cached default.h files when declaration or source dependency-index semantics change.

    /// Detects session-local source edits that make a stored generated-text presentation stale for this function.
    /// @param function_id Stable identity whose scoped overlays determine whether native builder inputs are needed.
    /// @return True when any function-local or global rename/type override must be applied before file publication.
    [[nodiscard]] bool has_process_local_source_overlays(std::string_view function_id) const;

    /// Returns metadata already retained for the selected project revision without starting catalog paging.
    [[nodiscard]] std::shared_ptr<const SourceProjectMetadata>
    cached_source_project_metadata(const std::shared_ptr<const core::contracts::IProjectQuery>& query) const;

    /// Loads one revision-scoped source catalog snapshot through bounded indexed query pages.
    [[nodiscard]] std::shared_ptr<const SourceProjectMetadata>
    source_project_metadata(const std::shared_ptr<const core::contracts::IProjectQuery>& query,
                            bool build_source_type_spellings = true,
                            std::string_view project_id_override = {}, std::string_view project_root_override = {},
                            bool load_global_data_symbols = true, bool load_all_data_types = true) const;
    /// Finds directly called project functions using bounded indexed lookups at the caller's flow targets.
    /// @param function Caller snapshot whose body ranges bound flow-target inspection.
    /// @return Owned callee snapshots ordered by their materialized source names.
    [[nodiscard]] std::vector<core::FunctionSnapshot>
    called_functions(const core::FunctionSnapshot& function,
                     std::span<const core::Instruction> instruction_snapshot = {},
                     std::shared_ptr<const core::contracts::IProjectQuery> query_override = {},
                     std::span<const core::Address> decompiler_call_targets = {},
                     std::span<const core::Address> decompiler_call_sites = {},
                     std::span<const core::Address> decompiler_indirect_call_sites = {},
                     bool decompiler_callsite_provenance_complete = false) const;

    /// Loads the exact direct callee IDs captured with the caller's decompilation, if that snapshot is complete.
    /// A missing/partial marker means the caller must retain the bounded instruction-query fallback.
    [[nodiscard]] std::optional<std::vector<std::string>>
    source_callee_identities_from_index(const core::FunctionSnapshot& function) const;

    /// Resolves a bounded list of indexed callee IDs with set-oriented identity batches.
    [[nodiscard]] std::vector<core::FunctionSnapshot>
    source_callee_function_snapshots_from_identities(
        const core::FunctionSnapshot& function,
        const std::shared_ptr<const core::contracts::IProjectQuery>& query,
        std::span<const std::string> callee_identities) const;

    /// Reconstructs the bounded callee inputs that affect a durable function source presentation.
    /// @param function Current caller snapshot whose direct call targets are selected from its indexed body.
    /// @param project_query Query used to resolve current callee header ownership.
    /// @return Sorted, unique callee dependencies matching those recorded by the artifact builder.
    [[nodiscard]] std::vector<source::GeneratedFunctionCalleeDependency>
    current_callee_source_dependencies(const core::FunctionSnapshot& function,
                                       std::shared_ptr<const core::contracts::IProjectQuery> project_query,
                                       std::span<const core::Address> decompiler_call_targets = {}) const;

    /// Refreshes callee names and header owners from the durable artifact's bounded identity list.
    /// The caller's function revision produced this list, so source regeneration need not reload its listing chunks.
    [[nodiscard]] std::vector<source::GeneratedFunctionCalleeDependency>
    current_callee_source_dependencies_from_identities(
        const core::FunctionSnapshot& function,
        std::shared_ptr<const core::contracts::IProjectQuery> project_query,
        std::span<const std::string> callee_identities) const;

    /// Loads the exact source-call set captured by the decompilation dependency extractor, if available.
    /// Older or partial snapshots fall back to the bounded instruction-based resolver.
    [[nodiscard]] std::optional<std::vector<source::GeneratedFunctionCalleeDependency>>
    current_callee_source_dependencies_from_index(
        const core::FunctionSnapshot& function,
        std::shared_ptr<const core::contracts::IProjectQuery> project_query) const;

    /// Extracts only stable direct call addresses from a durable native build-input envelope.
    /// @param envelope Parsed artifact object that may contain `rpcBuildInput.pcodeOperations`.
    /// @return Deduplicated bounded targets that can be matched to current in-project function entries.
    [[nodiscard]] static std::vector<core::Address> durable_pcode_call_targets(const JsonValue& envelope);

    /// Reads exact CALL/CALLIND operation addresses from durable P-Code, if its operation list is present/valid.
    /// The pair contains all callsites followed by indirect callsites; `nullopt` means listing fallback is required.
    [[nodiscard]] static std::optional<std::pair<std::vector<core::Address>, std::vector<core::Address>>>
    durable_pcode_call_sites(const JsonValue& envelope);

    /// Reads the small source-dependency list without restoring the much larger debugger presentation graph.
    /// @param presentation Durable generated-function presentation object.
    /// @return Stored direct callee dependencies, or no value for an older presentation without this field.
    [[nodiscard]] static std::optional<std::vector<source::GeneratedFunctionCalleeDependency>>
    durable_callee_source_dependencies(const JsonValue& presentation);

public:
    /// Writes project-wide type and global headers from one stable SQLite view before function workers are released.
    /// @return Success after every current project header is on disk, or a diagnostic for a failed query or write.
    [[nodiscard]] core::Result<void> publish_project_headers();

    /// Assigns initial global shard layouts without materializing header bytes so queued file tasks can own output.
    [[nodiscard]] core::Result<void> prepare_project_header_layouts_for_queue(std::stop_token stop);

    /// Persists currentness manifests after every shared header was generated through a durable file task.
    [[nodiscard]] core::Result<void> finalize_queued_project_headers(std::uint64_t expected_project_revision);

    /// Plans, publishes one part, or finalizes the root for an initialized non-code section.
    /// A zero part index and zero part count requests the complete-boundary plan; a positive index publishes one part;
    /// a zero index and positive count publishes the root after all child tasks complete.
    [[nodiscard]] core::Result<std::vector<std::pair<std::uint64_t, std::uint64_t>>> regenerate_masm_data_section(
        const core::MemoryRegion& region, std::string_view artifact_name, std::uint64_t requested_revision,
        std::string_view input_fingerprint, std::uint32_t part_index, std::uint32_t part_count,
        std::optional<std::pair<std::uint64_t, std::uint64_t>> part_range,
        const std::function<core::Result<bool>()>& publication_gate, std::stop_token stop);

    /// Returns a bounded source-tree summary without enumerating model entities for large projects.
    /// @param type_count Exact count of canonical data-type records used to bound initial source inventory work.
    /// @return A summary containing the generated root and source-generation status.
    [[nodiscard]] JsonValue deferred_source_tree(std::size_t type_count);

    /// Returns the indexed body-backed function count only after dependency coverage matches the live project revision.
    /// The singleton summary keeps deferred source status independent of project-wide function enumeration.
    [[nodiscard]] std::optional<std::size_t> current_indexed_source_function_count() const;

    /// Returns a bounded initial workspace tree for projects whose source catalog would require a model-wide read.
    /// @return The ordinary generated tree for small projects, or a bounded summary for large projects.
    [[nodiscard]] JsonValue workspace_initial_source_tree();

    /// Returns an indexed path-prefix page for the generated-file selector.
    /// Expected work is one SQLite path-index range seek plus at most 101 summary rows; unrelated analysis records are
    /// not read or hydrated.
    [[nodiscard]] JsonValue generated_source_file_search(const JsonValue& params) const;

    /// Reads one generated file layout through its indexed ID or exact path and hydrates only its members.
    /// Type/global/function display labels use bounded batches of indexed primary-key lookups for selected members;
    /// actual emitted marker order is read from this file alone, and unrelated project entities are never enumerated.
    [[nodiscard]] JsonValue generated_source_file_get(const JsonValue& params) const;

    /// Reads one global's editable presentation and indexed generated-file assignment.
    /// Expected work is one stable symbol identity lookup, one member-owner lookup, and bounded type metadata.
    [[nodiscard]] JsonValue global_get(const JsonValue& params) const;
    [[nodiscard]] JsonValue queue_global_source_file(std::string_view symbol_id) const;
    [[nodiscard]] JsonValue publish_global_source_file(std::string_view symbol_id) const;
    [[nodiscard]] ArtifactChangeSet publish_generated_source_header_file_layout(
        const core::GeneratedSourceFile& file,
        std::optional<core::GeneratedSourceFileMember> replacement_member = std::nullopt,
        std::string_view replacement_text = {}, bool queue_missing_function_artifacts = true,
        const SourceProjectMetadata* metadata = nullptr) const;
    [[nodiscard]] ArtifactChangeSet publish_generated_source_file(std::string_view file_id) const;
    [[nodiscard]] JsonValue::Array generated_global_source_entries(const std::map<std::string, GeneratedGlobalSymbol>& symbols, std::shared_ptr<const core::contracts::IProjectQuery> query, std::shared_ptr<const SourceProjectMetadata> metadata, const core::GeneratedSourceFile* file_layout = nullptr, std::string_view source_override = {}) const;

    /// Persists layout settings on the selected physical file and its manual member order.
    /// The event delta is bounded by one file and its members; it never walks other project entities.
    [[nodiscard]] JsonValue generated_source_file_layout_set(const JsonValue& params);

    /// Moves one function declaration or definition to a managed file and synchronously republishes affected files.
    /// Ownership reads and writes are indexed by exact function role; work is bounded by the two affected files.
    /// Finds directly affected function bodies from exact indexed references, including users omitted by older or
    /// incomplete durable dependency records. Work is bounded by target references and affected source addresses; no
    /// function or instruction catalog is scanned.
    [[nodiscard]] std::set<std::string, std::less<>>
    function_users_from_reference_targets(const std::shared_ptr<const core::contracts::IProjectQuery>& query,
                                          std::span<const core::Address> target_addresses,
                                          std::size_t maximum_reference_count = 50'000U) const;

    /// Changes one entity role's assigned generated file and republishes only that file and direct dependents.
    [[nodiscard]] JsonValue generated_source_entity_location_set(const JsonValue& params,
                                                                 bool allow_partial_dependency_coverage = false);

    /// Moves one global declaration between indexed generated headers and republishes only those headers.
    /// The operation cost is bounded by the selected global and the two affected file memberships.
    [[nodiscard]] JsonValue generated_global_entity_location_set(const JsonValue& params);

    /// Collects indexed functions whose first parameter is a pointer to one structure into a selected source pair.
    /// Candidate discovery uses the decompilation reverse index; only candidate snapshots and affected file owners
    /// are read. The file/member mutation is committed once before synchronous publication of the changed files.
    /// @param params Request with a required structure `typeId` and optional `.h` path relative to generated `recode/`.
    /// @return Mutation metadata, the number of grouped functions, and dependency-index coverage.
    /// @throws RpcError When the structure, destination path, dependency index, or bounded ownership update is invalid.
    [[nodiscard]] JsonValue collect_structure_methods(const JsonValue& params);

    [[nodiscard]] JsonValue collect_structure_methods_impl(
        const JsonValue& params, telemetry::Span& grouping_span, std::string& failure_stage,
        std::chrono::steady_clock::time_point& stage_started_at);

    /// Publishes generated source metadata; function decompilation is controlled only through the durable task queue.
    /// @param background_generation Requests nonblocking queueing for an eligible generated-source pass.
    /// @param omit_function_inventory Publishes shared headers and observes queued work without building a
    /// project-wide function-file list.
    /// @param generation_finalizer Allows the background observer to publish the final manifest before reporting
    /// generation complete.
    /// @return Canonical generated file inventory and current function-generation progress.
    [[nodiscard]] JsonValue source_tree(bool background_generation = false, bool omit_function_inventory = false,
                                        bool generation_finalizer = false);

    /// Returns lightweight asynchronous generated-source progress without rendering or scanning the source tree.
    /// @return Current queue state, attempted function count, and bounded per-function failures.
    [[nodiscard]] JsonValue source_tree_status();

    /// Observes the durable decompilation lane and finalizes source-tree inventory after its work is published.
    /// @param facade Stable project facade retained for the lifetime of this generation pass.
    /// @param function_count Number of functions whose source files are missing from the initial inventory.
    /// @param generation_epoch Token used to discard late work after a project replacement.
    /// @param parent_context Captured RPC trace context propagated into the background worker.
    void start_function_source_generation(std::shared_ptr<api::ProjectFacade> facade, std::size_t function_count,
                                          std::uint64_t generation_epoch, telemetry::ContextSnapshot parent_context);
    /// Resolves the target pointer width from the Ghidra language/architecture identifier retained by the project.
    /// Unknown architecture spellings stay unknown so the renderer keeps its conservative storage overlay.
    [[nodiscard]] std::uint32_t target_pointer_size() const noexcept;

    /// Resolves the native wchar_t width from the target compiler family, not the host C++ compiler.
    /// Windows ABIs use a two-byte wchar_t; unknown compiler metadata keeps imported size mismatches conservative.
    [[nodiscard]] std::uint32_t target_wchar_size() const;

    /// Builds synchronous type lookups for generated-source rendering from one canonical query view.
    /// @param project_query Optional caller query shared by nested rendering lookups.
    /// @param metadata Optional descriptor snapshot already loaded for one source-generation revision.
    /// @param include_generated_files Whether to load shared file records for renderers that need type include paths.
    /// @return Rendering callbacks backed by the supplied revision snapshot or a bounded per-render type cache.
    [[nodiscard]] source::GeneratedSourceTextContext
    generated_source_text_context(std::shared_ptr<const core::contracts::IProjectQuery> project_query = {},
                                  std::shared_ptr<const SourceProjectMetadata> metadata = {},
                                  bool include_generated_files = true, bool index_type_paths = false) const;

    /// Resolves generic files that own the declaration members for a bounded set of types.
    /// @param query Pinned project query used for indexed reverse-owner lookups.
    /// @param type_ids Type declaration identities whose current file owners are needed.
    /// @param own_file Optional selected file that must be included even if it contains no type members.
    /// @return Complete generic file records for the selected owners, ordered by project-relative path.
    [[nodiscard]] static core::Result<std::vector<core::GeneratedSourceFile>>
    source_files_for_type_dependencies(const std::shared_ptr<const core::contracts::IProjectQuery>& query,
                                     std::span<const std::string> type_ids,
                                     const core::GeneratedSourceFile* own_file = nullptr,
                                     const SourceProjectMetadata* metadata = nullptr);

    /// Loads complete generic file records for a bounded set of stable identities.
    [[nodiscard]] static core::Result<std::vector<core::GeneratedSourceFile>>
    generated_source_files_by_identity(const std::shared_ptr<const core::contracts::IProjectQuery>& query,
                                       std::span<const std::string> file_ids);

    /// Adapts the pinned project query to the service-owned bounded type dependency traversal.
    static void
    prefetch_type_descriptor_closure(const std::shared_ptr<const core::contracts::IProjectQuery>& query,
                                     const std::unordered_set<std::string>& owner_type_ids,
                                     std::vector<std::string> pending_type_ids,
                                     std::unordered_map<std::string, std::optional<core::DataTypeDescriptor>>& cache,
                                     telemetry::Span& span, std::size_t& batch_count, std::size_t& requested_count,
                                     std::size_t& result_count, std::size_t& fallback_lookup_count,
                                     const SourceProjectMetadata* metadata = nullptr,
                                     std::string_view owner_relative_path = {},
                                     const std::unordered_map<std::string, std::unordered_set<std::string>>*
                                         omitted_header_dependencies = nullptr);

    /// Renders one selected generic header from its indexed file record and bounded members.
    /// @param relative_path Exact project-relative path whose source map is being built.
    /// @param query Immutable project query pinned by the parent request.
    /// @param file_layout Optional generic file record already resolved by the caller and borrowed until rendering
    /// ends.
    /// @return Complete generated header text with the same dependency includes as the canonical renderer.
    /// @throws RpcError when the file record or referenced descriptors cannot be read.
    [[nodiscard]] std::string
    generated_source_header_content(std::string_view relative_path,
                                    std::shared_ptr<const core::contracts::IProjectQuery> query,
                                    const core::GeneratedSourceFile* file_layout = nullptr,
                                    core::SourceMaterializedFile* materialized_output = nullptr) const;

    /// Assigns unbound globals to append-only 1000-member shards and renders those indexed default files.
    /// Existing explicit members retain their current shard, so discovering a new global never renumbers old ones.
    [[nodiscard]] std::vector<source::SourceTreeFile>
    prepare_default_global_sources(const std::map<std::string, GeneratedGlobalSymbol>& symbols,
                                   const std::shared_ptr<const core::contracts::IProjectQuery>& pinned_query,
                                   const std::shared_ptr<const SourceProjectMetadata>& metadata,
                                   const std::map<std::string, std::string>& global_aliases = {},
                                   bool materialize_outputs = true) const;

    /// Renders one generated header from the file's indexed members and file-owned ordering settings.
    /// Types, globals, and function declarations share one namespace-aware member stream. Descriptor and function
    /// reads are limited to the members and dependency closures of this file.
    /// Captures bounded inputs, delegates header composition, then publishes the returned bytes.
    /// Database access and filesystem effects stay here; source spelling, grouping, and source-map rules live in the
    /// service.
    [[nodiscard]] ArtifactChangeSet
    materialize_generated_source_header_file(
        const core::GeneratedSourceFile& file,
        std::optional<core::GeneratedSourceFileMember> replacement_member = std::nullopt,
        std::string_view replacement_text = {}, bool write_file = true,
        core::SourceMaterializedFile* materialized_output = nullptr,
        bool queue_missing_function_artifacts = true,
        const SourceProjectMetadata* metadata = nullptr,
        const std::unordered_map<std::string, std::unordered_set<std::string>>* omitted_header_dependencies =
            nullptr,
        std::vector<core::SourceMaterializedFile>* companion_outputs = nullptr,
        std::shared_ptr<const core::contracts::IProjectQuery> pinned_query = {}) const;

    /// Maps namespace prefixes represented by one bounded generated header in a single source pass.
    void append_generated_file_namespace_source_map_entries(
        JsonValue::Array& entries, std::string_view source,
        const std::map<std::string, GeneratedGlobalSymbol>& symbols,
        const std::shared_ptr<const core::contracts::IProjectQuery>& query,
        const core::GeneratedSourceFile* file_layout) const;

    /// Adds project data symbols and identifies IDs that refer to the same address-backed global declaration.
    /// The global-header renderer filters string-backed addresses without removing identities needed by source maps.
    /// @param symbols Map being assembled for the generated global header and editor source maps.
    /// @param metadata Bounded revision snapshot containing canonical data symbols and their type descriptors.
    [[nodiscard]] std::map<std::string, std::string>
    merge_project_global_symbols(std::map<std::string, GeneratedGlobalSymbol>& symbols,
                                 const SourceProjectMetadata& metadata) const;
    /// Applies process-local global name and type choices to one detached declaration map.
    /// @param symbols Mutable inventory whose overlays must match the files published for the current source version.
    void apply_global_symbol_overlays(std::map<std::string, GeneratedGlobalSymbol>& symbols) const;

    /// Collects stable global declarations already present in bounded artifacts and retains the merged inventory.
    /// @return Global declarations from process-local artifact handles and previously retained entries.
    [[nodiscard]] std::map<std::string, GeneratedGlobalSymbol> collect_generated_global_symbols() const;

    /// Resolves a canonical typed global by its exact indexed project identity.
    /// @param query Pinned current query used for symbol and type lookup.
    /// @param symbol_id Stable ID selected by the source editor.
    /// @return Typed project declaration when present, or no value for artifact-only globals.
    [[nodiscard]] std::optional<GeneratedGlobalSymbol>
    project_global_symbol(const std::shared_ptr<const core::contracts::IProjectQuery>& query,
                          std::string_view symbol_id) const;

    /// Maps an artifact identity to the canonical declaration identity selected for generated headers.
    /// @param symbol_id Exact project or artifact identity received by the RPC.
    /// @return Canonical project identity when this duplicate address/name was merged; otherwise the input ID.
    [[nodiscard]] std::string canonical_global_symbol_id(std::string_view symbol_id) const;

    /// Resolves an address-backed artifact identity to the project symbol that owns its generated declaration.
    /// The fallback performs one indexed exact-address lookup when the imported file inventory was reused before the
    /// process-local alias table was populated; it never scans the symbol or function catalog.
    [[nodiscard]] std::string
    canonical_global_symbol_id(const std::shared_ptr<const core::contracts::IProjectQuery>& query,
                               std::string_view symbol_id) const;

    /// Finds the member identity that actually owns one generated global declaration.
    /// Older imported layouts can retain an address identity while newer symbol resolution prefers a canonical
    /// project ID, so check the requested identity before following its alias.
    [[nodiscard]] std::optional<core::GeneratedSourceFile>
    generated_global_file_owner(const std::shared_ptr<const core::contracts::IProjectQuery>& query,
                                std::string_view requested_id, std::string_view canonical_id,
                                std::string& owner_member_id) const;

    /// Resolves a generated global's header from its function-local name/address provenance.
    /// This avoids recovering the same synthetic global by reading up to 32 durable owner artifacts per identity.
    [[nodiscard]] std::optional<std::string>
    generated_global_file_path(const std::shared_ptr<const core::contracts::IProjectQuery>& query,
                               const GeneratedGlobalSymbol& global) const;

    /// Resolves one global from its direct project identity, bounded inventories, or a related durable artifact.
    /// @param query Pinned project view used for exact symbol identity lookup.
    /// @param symbol_id Selected global identity, including artifact-only address IDs.
    /// @return The selected global descriptor when available.
    [[nodiscard]] std::optional<GeneratedGlobalSymbol>
    known_generated_global_symbol(const std::shared_ptr<const core::contracts::IProjectQuery>& query,
                                  std::string_view symbol_id) const;

    /// Recovers artifact-only global descriptors from the indexed functions that reference them.
    /// The function artifact LRU is intentionally bounded and may evict a descriptor while its file membership is
    /// durable. This fallback uses the reverse global-dependency index and reads only a small bounded number of
    /// directly related durable artifacts; it never walks the project function inventory.
    [[nodiscard]] std::map<std::string, GeneratedGlobalSymbol>
    recover_global_symbols_from_durable_artifacts(const std::shared_ptr<const core::contracts::IProjectQuery>& query,
                                                  std::span<const std::string> symbol_ids) const;

    /// Resolves a bounded set of generated-global IDs from current project symbols.
    /// Synthetic `global.<space>.0x<address>` identities are matched through the indexed address lookup when the
    /// canonical project symbol has a different ID. Only selected members and their type sizes are hydrated.
    /// @param query Pinned current query used for identity, address, and type-size lookups.
    /// @param symbol_ids IDs missing from the process-local generated-global cache.
    /// @return Resolvable source declarations keyed by the requested generated-global identity.
    [[nodiscard]] std::map<std::string, GeneratedGlobalSymbol>
    project_global_symbols_by_identity(const std::shared_ptr<const core::contracts::IProjectQuery>& query,
                                       std::span<const std::string> symbol_ids) const;

    /// Converts a half-open source range into the wire representation shared by
    /// the extension host and WebView.
    /// @param start_line Zero-based starting line of the source range.
    /// @param start_character Zero-based starting character within the source line.
    /// @param end_line Zero-based ending line of the source range.
    /// @param end_character Zero-based ending character within the source line.
    [[nodiscard]] static JsonValue source_range(std::uint32_t start_line, std::uint32_t start_character,
                                                std::uint32_t end_line, std::uint32_t end_character);

    /// Renders editable function and parameter documentation as stable single-line C++ comments.
    /// @param signature Function signature to assign or inspect.
    [[nodiscard]] static std::string function_comment_text(const core::FunctionSignature& signature);

    /// Delegates function declaration ranges to the materialization service and adapts its typed entries to the
    /// established RPC map JSON. The only project records gathered here are the signature's distinct types and the
    /// pointer/array element chain needed to render those exact tokens.
    void append_function_declaration_source_map_entries(
        JsonValue::Array& entries, const core::FunctionSnapshot& function,
        const std::optional<core::FunctionSignature>& signature, std::string_view source_text, std::size_t search_start,
        std::shared_ptr<const core::contracts::IProjectQuery> query, std::string relative_path,
        const core::FunctionSignature* comment_signature = nullptr, bool include_prototype = true,
        bool include_comments = true,
        const source::GeneratedSourceTextContext* source_text_context = nullptr,
        const core::GeneratedSourceFile* indexed_file_layout = nullptr) const;

    /// Replaces identifier tokens without changing strings or longer names.
    /// @param source Source text to inspect or transform.
    /// @param old_name Current name to replace.
    /// @param new_name Replacement name to assign.
    [[nodiscard]] static std::string replace_identifier(std::string source, std::string_view old_name,
                                                        std::string_view new_name);

    /// Returns the cache key for a complete debugger and navigation presentation.
    /// @param function Function identity or snapshot to process.
    [[nodiscard]] std::string source_artifact_cache_key(const core::FunctionSnapshot& function) const;

    /// Returns the lightweight cache key for generated C source and ABI data without debugger-only graph DTOs.
    /// @param function Function identity or snapshot to process.
    [[nodiscard]] std::string source_text_artifact_cache_key(const core::FunctionSnapshot& function) const;

    /// Reports whether either source-only text or a complete source presentation is cached for one function.
    /// @param function Function identity or snapshot to process.
    [[nodiscard]] bool has_cached_function_source_artifact(const core::FunctionSnapshot& function) const;

    /// Finds the closest earlier comparison instruction for a conditional branch at one address.
    /// The lookup borrows query indexes protected by the backend request lock and returns a wire-formatted address.
    /// @param function Function identity or snapshot to process.
    /// @param address Address of the instruction whose preceding branch is inspected.
    [[nodiscard]] std::optional<std::string>
    preceding_branch_condition_address(const core::FunctionSnapshot& function, std::uint64_t address,
                                       std::span<const core::Instruction> function_instructions) const;

    /// Resolves one function artifact against its durable native generation before applying the process-local cache.
    /// Clean reads treat SQLite as authoritative so another backend process cannot make an LRU hit override a newer
    /// task generation; process-local overlays still use their explicitly scoped presentation cache.
    /// @param cache_hit Optionally receives whether this lookup returned an existing artifact.
    /// @param function Function identity or snapshot to process.
    /// @param supplied_decompilation Optional precomputed decompilation to reuse for source generation.
    /// @param project_query Optional caller query reused by nested source metadata reads.
    /// @param supplied_function_instructions Optional bounded function-body rows already owned by report generation.
    /// @param retry_completed_missing_artifact Whether a missing publication artifact may retry a completed native
    ///        function task without replacing an active run.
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
                                std::span<const core::Instruction> supplied_function_instructions = {},
                                bool retry_completed_missing_artifact = false) const;

    /// Reconstructs a minimal core signature from recovered decompiler parameter entries for service mapping.
    /// This keeps legacy signature-less artifacts navigable without retaining a second runtime range algorithm.
    [[nodiscard]] static std::optional<core::FunctionSignature>
    recovered_parameter_signature(const JsonValue::Array& source_entries, std::string_view function_id);
    /// Resolves callee header paths through bounded set-oriented ownership queries.
    /// Declaration and definition roles are resolved together so the builder never issues one owner RPC per callee.
    [[nodiscard]] std::vector<std::filesystem::path>
    assigned_function_source_relative_paths(const std::shared_ptr<const core::contracts::IProjectQuery>& query,
                                            std::span<const core::FunctionSnapshot> functions) const;

    /// Resolves an assigned function file path, falling back to the stable default address tree.
    [[nodiscard]] std::filesystem::path
    assigned_function_source_relative_path(const std::shared_ptr<const core::contracts::IProjectQuery>& query,
                                           const core::FunctionSnapshot& function,
                                           core::GeneratedSourceEntityRole role) const;

    /// Registers only this function's missing default declaration/definition ownership rows.
    /// The operation writes at most two file snapshots and uses exact member/path indexes.
    [[nodiscard]] std::vector<core::GeneratedSourceFile>
    ensure_function_file_layouts(const core::FunctionSnapshot& function, const std::filesystem::path& source_relative,
                                 const std::filesystem::path& header_relative) const;

    /// Captures the selected functions and their current generated artifacts, then delegates grouped composition to the
    /// source-materialization service. Runtime retains only bounded query reads and filesystem publication.
    void publish_grouped_function_implementation_file(
        const core::GeneratedSourceFile& file,
        std::optional<core::GeneratedSourceFileMember> replacement_member = std::nullopt,
        std::string_view replacement_text = {},
        const std::map<std::string, source::GeneratedArtifactHandle, std::less<>>* replacement_sources =
            nullptr,
        bool queue_missing_function_artifacts = true,
        const std::unordered_set<std::string>* superseded_function_header_paths = nullptr) const;
    /// Reads marked function blocks, replaces one block, and writes a file in its stored member order.
    void publish_function_file_layout(const core::GeneratedSourceFile& file,
                                      std::optional<core::GeneratedSourceFileMember> replacement_member = std::nullopt,
                                      std::string_view replacement_text = {},
                                      const std::map<std::string, source::GeneratedArtifactHandle, std::less<>>*
                                          replacement_sources = nullptr,
                                      bool queue_missing_function_artifacts = true,
                                      const std::unordered_set<std::string>* superseded_function_header_paths =
                                          nullptr) const;

    /// Rebuilds global definition blocks into their generic implementation layout.
    [[nodiscard]] core::SourceMaterializedFile
    materialize_global_definition_file_layout(const core::GeneratedSourceFile& file) const;

    /// Records a bounded recent marker after one complete function-owned file was published.
    /// Source-tree inventory still checks that both assigned role paths exist before reporting a function complete.
    void mark_function_file_members_materialized(const core::GeneratedSourceFile& file) const;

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
                              std::shared_ptr<const SourceProjectMetadata> metadata = {}) const;

    /// Opens one selected file, then delegates bounded function-marker parsing to the source-materialization service.
    [[nodiscard]] static std::optional<std::pair<std::uint32_t, std::string>>
    read_bounded_generated_function_member(std::string_view path, std::string_view function_id,
                                           std::uintmax_t maximum_bytes, std::size_t maximum_lines);

    /// Reads the marker line base from one bounded generated file; the scanner keeps the physical file as a stream.
    [[nodiscard]] static std::uint32_t function_file_member_line_offset(std::string_view path,
                                                                        std::string_view function_id);

    /// Reads one bounded generated file so source maps can align to its exact published bytes.
    [[nodiscard]] static std::optional<std::string> read_bounded_generated_source(std::string_view path,
                                                                                  std::uintmax_t maximum_bytes);

    /// Delegates bounded physical-file line alignment to the source-materialization scanner.
    [[nodiscard]] static std::uint32_t function_file_source_line_offset(std::string_view path,
                                                                        std::string_view function_id,
                                                                        std::string_view source,
                                                                        std::string_view emitted_function_name);
    /// Shifts the top-level source ranges in one bounded source-map page by a generated-file block offset.
    static void shift_source_map_ranges(JsonValue::Array& values, std::uint32_t line_offset);

    /// Transforms standalone source coordinates into coordinates within one filtered generated-file member block.
    static void remap_source_map_ranges(JsonValue::Array& values, std::span<const std::uint32_t> line_map,
                                        std::uint32_t line_offset);

    /// Creates a source-map DTO for a known function document without searching every function path.
    /// @param function Function identity or snapshot to process.
    /// @param path Filesystem path of the selected artifact or resource.
    /// @param include_high_pcode_source_nodes Whether the response includes source-node mappings for high P-code.
    /// @param include_namespace_entries Whether to map namespace wrappers for an explicitly selected grouped member.
    [[nodiscard]] JsonValue generated_function_source_map(const core::FunctionSnapshot& function, std::string_view path,
                                                          bool include_high_pcode_source_nodes = false,
                                                          bool include_namespace_entries = false,
                                                          const core::GeneratedSourceFile* indexed_file_layout =
                                                              nullptr,
                                                          bool include_instruction_mappings = true) const;

    /// Adds bounded namespace-wrapper mappings for the selected member of one grouped generated header.
    /// @param response One selected function's existing source-map response.
    /// @param function Canonical function whose namespace identifies the emitted wrapper prefixes.
    /// @param path Exact generated header path already validated by the source-map request.
    void append_grouped_function_namespace_source_map_entries(JsonValue& response,
                                                               const core::FunctionSnapshot& function,
                                                               std::string_view path) const;

    /// Creates a function source map from an artifact already pinned by the caller.
    /// @param function Function identity or snapshot to process.
    /// @param path Filesystem path of the selected artifact or resource.
    /// @param artifact Immutable artifact already loaded for the same function.
    /// @param include_high_pcode_source_nodes Whether the response includes source-node mappings for high P-Code.
    [[nodiscard]] JsonValue generated_function_source_map(const core::FunctionSnapshot& function, std::string_view path,
                                                          GeneratedArtifactHandle artifact,
                                                          bool include_high_pcode_source_nodes = false,
                                                          const core::GeneratedSourceFile* indexed_file_layout =
                                                              nullptr,
                                                          bool include_instruction_mappings = true) const;

    /// Builds one source-map response through the source-mapping service while borrowing canonical project snapshots.
    /// @param params JSON-RPC parameter object supplied by the caller.
    /// @param pinned_query Immutable project query to reuse when a parent operation already selected its revision.
    /// @param search_request_id Optional parent Global Search request identifier for trace-level attribution.
    [[nodiscard]] JsonValue
    source_map(const JsonValue& params, std::shared_ptr<const core::contracts::IProjectQuery> pinned_query = {},
               std::string_view search_request_id = {},
               std::optional<std::pair<std::uint32_t, std::uint32_t>> cursor_position = std::nullopt) const;
    /// Builds source resolution from current type descriptors, pinned functions, and narrow generation/mapping
    /// callbacks.
    /// @return Resolver using the newest canonical type revision with the surrounding request's pinned function view.
    [[nodiscard]] SourceResolutionService source_resolution_service();

    /// Uses a signature preserved before a local type edit, or recovers one from native decompiler C when analysis
    /// has not projected it yet. Generated ReCode C++ must use the typed signature stored with its artifact.
    /// @param function Function identity or snapshot to process.
    /// @param source Native decompiler C text whose declaration carries ABI information not yet projected in SQLite.
    /// @param project_query Optional caller query reused while resolving type names.
    /// @param metadata Optional revision snapshot containing the precomputed source-spelling index.
    /// @param prefer_source_signature Resolve the emitted declarator even when analyzer metadata has a signature.
    /// @param has_hidden_return_parameter Whether native ABI analysis found a compiler-managed return-storage input.
    /// @return The preserved or recovered function ABI, or no value when no usable prototype exists.
    [[nodiscard]] std::optional<core::FunctionSignature>
    function_signature_for_source(const core::FunctionSnapshot& function, std::string_view source,
                                  std::shared_ptr<const core::contracts::IProjectQuery> project_query = {},
                                  const SourceProjectMetadata* metadata = nullptr,
                                  bool prefer_source_signature = false,
                                  bool has_hidden_return_parameter = false,
                                  std::string* declaration_name = nullptr,
                                  bool* declaration_has_c_linkage = nullptr) const;
    /// Names recovered global storage consistently across section definitions and assembly consumers.
    /// @param qualified_name Source-facing global identifier including its namespace, if any.
    /// @param type_id Canonical type identity used when a declarator omits ABI information.
    /// @param types Bounded transitive type closure for this source artifact.
    /// Selects source persisted in a native artifact or its newer generated presentation for bounded ABI recovery.
    /// @param envelope Parsed durable function artifact.
    /// @return Generated source retained by the envelope, preferring the RPC presentation when available.
    [[nodiscard]] static std::optional<std::string_view>
    durable_source_for_signature_recovery(const JsonValue& envelope) noexcept;

    /// Rejects durable signatures produced at or after the current coordinator run was admitted.
    /// @param source_run_id Durable task run that published the candidate artifact.
    /// @param exclusive_ceiling Coordinator run ID carried by its child tasks, or zero outside a coordinator run.
    /// @return True when the artifact predates the run and is safe as a stable prototype input.
    [[nodiscard]] static bool signature_artifact_precedes_run_watermark(std::uint64_t source_run_id,
                                                                        std::uint64_t exclusive_ceiling) noexcept;

    /// Resolves a missing canonical ABI from durable metadata or generated C and optionally retains the parsed result.
    /// @param function Canonical function snapshot whose editable prototype is requested.
    /// @param project_query Optional caller query reused by source generation and type recovery.
    /// @param allow_source_reconstruction Whether an absent durable artifact may queue source reconstruction.
    /// @param retain_recovered_signature Whether a newly parsed signature may enter the session cache.
    /// @param artifact_source_run_id_exclusive_ceiling Existing dependency generation fence, zero if unbounded.
    /// @param reuse_native_abi_during_refresh Whether a pinned native caller can consult a same-input prior ABI.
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
                                   std::uint64_t artifact_source_run_id_exclusive_ceiling = 0U,
                                   bool reuse_native_abi_during_refresh = false) const;

    /// Restores a function ABI from the indexed prototype column or its equivalent portable artifact member.
    /// @param artifact Durable native artifact whose optional inferred-prototype column may be empty.
    /// @param envelope Parsed durable artifact object containing the recovered-signature fallback.
    /// @return Recovered ABI when either durable representation has one, or no value when both are absent.
    /// @throws RpcError when a non-empty persisted signature is malformed or lacks required fields.
    [[nodiscard]] static std::optional<core::FunctionSignature>
    signature_from_durable_artifact(const decompilation_index::FunctionArtifactEnvelope& artifact,
                                    const JsonValue& envelope);

    /// Parses the portable inferred-prototype JSON stored with a durable function artifact.
    /// @param serialized Versioned signature document captured by the durable runtime snapshot builder.
    /// @return Recovered signature when the document has the supported schema, or no value for an empty document.
    /// @throws RpcError when non-empty persisted JSON is malformed or misses required signature identities.
    [[nodiscard]] static std::optional<core::FunctionSignature> parse_durable_signature(std::string_view serialized);

    /// Converts a byte offset in generated ASCII source to a zero-based line/character pair.
    /// @param source Source text to inspect or transform.
    /// @param offset Offset from the start of the associated address space, buffer, or source text.
    [[nodiscard]] static std::pair<std::uint32_t, std::uint32_t> source_position(std::string_view source,
                                                                                 std::size_t offset);

    /// Queues source generation for the selected analyzed function without waiting for native work or publication.
    /// @param params JSON-RPC request containing the stable function `entityId`.
    /// @return Mutation-shaped invalidation paths for the function implementation and declaration header.
    /// @throws RpcError when the project is unanalyzed, the function is unknown, or durable queue admission fails.
    [[nodiscard]] JsonValue refresh_source_entity(const JsonValue& params);

    /// Persists one namespace rename as a sparse path override and republishes only the selected generated header.
    /// @param params JSON-RPC parameters: `namespaceId`, `newName`, and `documentPath`; grouped headers may also
    /// provide the selected `functionId` whose namespace wrapper is being edited.
    /// @return Mutation metadata for the namespace and the selected header invalidated for shared source refresh.
    [[nodiscard]] JsonValue rename_namespace(const JsonValue& params);

    /// Builds a lock-scoped context and delegates generated-source edits to the mutation coordinator.
    /// @param params JSON-RPC parameter object supplied by the caller.
    /// @param operation P-code operation or JSON operation value to inspect.
    [[nodiscard]] JsonValue source_mutation(const JsonValue& params, std::string_view operation);
    /// Converts a canonical type kind to the frontend wire spelling.
    /// @param kind Data-type category to serialize for the RPC response.
    [[nodiscard]] static std::string type_wire_kind(core::DataTypeKind kind);

    /// Finds one complete identifier token without matching a substring inside another identifier.
    /// @param line Source line or log line to process.
    /// @param token Cancellation token or authentication token associated with the operation.
    /// @param start The start input used to identify or retrieve the requested value.
    [[nodiscard]] static std::optional<std::size_t> find_identifier(std::string_view line, std::string_view token,
                                                                    std::size_t start = 0);

    /// Resolves a stable data-type ID to the unparenthesized spelling emitted in generated source.
    /// @param id Stable identity of the item to look up or change.
    /// @param project_query Optional caller query reused with the surrounding RPC operation.
    /// @return C++ source spelling for the type, or its stable ID when no descriptor can be resolved.
    [[nodiscard]] std::string current_namespace_path_for(
        std::string_view imported_path,
        std::shared_ptr<const core::contracts::IProjectQuery> project_query = {}) const;

    /// Resolves an entity's current namespace path by its stable identity.
    /// @param namespace_id Stable namespace identity recorded on the entity snapshot.
    /// @param project_query Optional pinned project query to reuse for the surrounding operation.
    /// @return The current namespace path, or an empty path for an unnamespaced entity.
    [[nodiscard]] std::string current_namespace_path_for(
        const core::NamespaceId& namespace_id,
        std::shared_ptr<const core::contracts::IProjectQuery> project_query = {}) const;

    /// Resolves a current user-visible path back to its imported spelling for indexed canonical-name searches.
    [[nodiscard]] std::string original_namespace_path_for(
        std::string_view current_path,
        std::shared_ptr<const core::contracts::IProjectQuery> project_query = {}) const;

    [[nodiscard]] std::string
    source_type_spelling_for_id(std::string_view id,
                                std::shared_ptr<const core::contracts::IProjectQuery> project_query = {}) const;

    /// Produces a valid C++ declarator for arrays and pointers while preserving the caller's stable source name.
    /// @param id Stable ID of the data type being declared.
    /// @param declarator Name or abstract declarator to place in the generated declaration.
    /// @param project_query Optional current or revision-pinned query reused with the surrounding RPC operation.
    /// @param root_type Optional descriptor already resolved by the caller for this exact root identity.
    /// @return A C++ declaration such as `uint32_t values[4]` or `uint32_t (*pointer)[4]`.
    [[nodiscard]] std::string
    source_type_declaration_for_id(std::string_view id, std::string declarator,
                                   std::shared_ptr<const core::contracts::IProjectQuery> project_query = {},
                                   std::optional<core::DataTypeDescriptor> root_type = {}) const;

    /// Resolves a stable data-type ID to the complete C++ spelling used by DTOs.
    /// @param id Stable identity of the item to look up or change.
    /// @param project_query Optional caller query reused with the surrounding RPC operation.
    /// @return User-facing type spelling or a stable fallback when no descriptor can be resolved.
    [[nodiscard]] std::string
    type_name_for_id(std::string_view id,
                     std::shared_ptr<const core::contracts::IProjectQuery> project_query = {}) const;

    /// Converts a canonical generated-file binding to its complete wire DTO.
    /// Builds the type service with the current project and narrow rendering/source-tree callbacks.
    [[nodiscard]] TypeRpcService type_rpc_service();

    /// Applies a type update, then queues only its indexed source-file owner and reverse-indexed function users.
    /// @param params Type update request accepted by TypeRpcService.
    /// @return The bounded mutation response with the exact invalidation paths and pending publication state.
    [[nodiscard]] JsonValue type_update(const JsonValue& params);

    /// Queues publication and dependent-function refresh for one changed type identity.
    /// @param type_id Stable identity of the changed type.
    void queue_type_source_dependents(std::string_view type_id) const;

    /// Builds a function-scoped invalidation response without waiting for queued source publication.
    /// @param entity_id Stable identity of the edited function, parameter, or local.
    /// @param revision Canonical project revision produced by the mutation.
    /// @param function_id Owning function identity whose source and header were refreshed.
    /// @return Targeted invalidation paths resolved by one indexed function-identity query.
    /// @throws RpcError when the project query cannot resolve the owning function.
    [[nodiscard]] JsonValue function_source_mutation_result(std::string entity_id, std::uint64_t revision,
                                                            std::string_view function_id) const;

    /// Shapes source-mutation responses through the type service's shared impact and DTO mapping.
    /// @param entity_id Stable identity of the project entity to inspect or update.
    /// @param revision Project revision associated with the requested operation.
    /// @param affected_type_id Stable identity of the data type affected by the mutation.
    [[nodiscard]] JsonValue type_mutation_result(std::string entity_id, std::uint64_t revision,
                                                 std::string affected_type_id = {});

    /// Validates an image ID parameter against the loaded image.
    /// @param params JSON-RPC parameter object supplied by the caller.
    void validate_image(const JsonValue& params) const;

    /// Returns a monotonic generated-source version that advances for canonical project revisions and process-local
    /// source overlays. Adding the local counter ensures an overlay still invalidates the manifest when the project
    /// already has a numerically larger persisted revision.
    [[nodiscard]] std::uint64_t source_version() const;
};

} // namespace recode::runtime::rpc::service
