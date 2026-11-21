// Module Purpose: Owns trace-driven generated-test snapshot RPC orchestration and High-Pcode schema preparation.
// It borrows the active project facade and canonical query indexes from BackendService, while keeping TTD recording,
// schema validation, and per-target outcome mapping out of the central RPC composition module.
export module recode.runtime.rpc.service.trace_test_snapshot_rpc;

import recode.core;
import recode.observability.telemetry;
import recode.runtime.api.project;
import recode.runtime.rpc.json;
import recode.runtime.rpc.protocol.error;
import recode.runtime.rpc.service.backend_state;
import recode.runtime.rpc.service.snapshot_targets;
import recode.runtime.rpc.service.source.function_artifact_builder;
import recode.runtime.rpc.service.source.generated_source_repository;
import recode.runtime.rpc.snapshot_abi;
import recode.service.debugger.win_ttd;
import recode.service.test_snapshots.high_pcode_schema;
import recode.service.test_snapshots.snapshot_json;
import pe_loader;
import std;

export namespace recode::runtime::rpc::service {
namespace api = recode::runtime::api;
namespace core = recode::core;
namespace telemetry = recode::observability::telemetry;
namespace test_snapshots = recode::services::test_snapshots;
namespace win_ttd = recode::services::debugger::win_ttd;
namespace runtime_snapshot_abi = recode::runtime::rpc::snapshot_abi;
namespace pe = ::pe;
using recode::runtime::rpc::JsonValue;
using recode::runtime::rpc::RpcError;
using recode::runtime::rpc::object;
using recode::runtime::rpc::service::snapshot_targets::resolve_snapshot_runtime_entry;
using recode::runtime::rpc::service::snapshot_targets::SnapshotPdbCatalog;
using recode::runtime::rpc::service::snapshot_targets::snapshot_kernel_api_import_call_targets;
using recode::runtime::rpc::service::snapshot_targets::snapshot_pdb_call_targets;
namespace generated_source = recode::runtime::rpc::service::source;

/// Supplies short-lived borrowed project facts and backend-owned path/function adapters to snapshot RPC handling.
/// The context is valid only while BackendService holds its serialized request and state locks.
struct TraceTestSnapshotRpcContext final {
    /// Shared project facade used for queries, instruction decoding, and durable queue admission during the request.
    std::shared_ptr<api::ProjectFacade>& facade;
    /// Active generated-source root used to constrain test and snapshot output paths.
    const std::string& project_root;
    /// Active binary path used to read PE metadata and recover function ABI candidates.
    const std::string& binary_path;
    /// Original source executable basename kept as the project name for migrated primary-input staging.
    const std::string& project_name;
    /// Active processor architecture used to choose supported snapshot calling conventions.
    const std::string& architecture;
    /// Preferred image base associated with the borrowed canonical query indexes.
    const std::uint64_t& preferred_image_base;
    /// Canonical function snapshots searched by single-target and bulk snapshot operations.
    const std::vector<core::FunctionSnapshot>& functions;
    /// Whole-project function count used by the count-aware default source-path fallback.
    const std::size_t& function_layout_count;
    /// Decoded instruction snapshots referenced by function-to-instruction index vectors.
    const std::vector<core::Instruction>& instructions;
    /// Ordered instruction positions owned by each function in the canonical query snapshot.
    const std::vector<std::vector<std::size_t>>& function_instruction_indices;
    /// Backend function lookup that preserves the RPC layer's stable unknown-function diagnostic.
    std::function<const core::FunctionSnapshot&(std::string_view)> find_function;
    /// Backend path validator that rejects traces outside the active project's finalized trace catalog.
    std::function<std::filesystem::path(std::string_view)> validated_snapshot_trace;
    /// Backend ABI helper that returns a stored or cached native-decompiler-recovered signature when available.
    std::function<std::optional<core::FunctionSignature>(const core::FunctionSnapshot&)> recoverable_function_signature;
    /// Backend decoder context that selects the processor mode for stale instruction-byte recovery.
    std::function<core::ProcessorContext()> instruction_processor_context;
};

/// Handles traceTestSnapshot requests without owning project lifetime, query snapshots, or the debugger transport.
/// The backend must keep its request/state locks held until the synchronous call returns.
class TraceTestSnapshotRpcService final {
public:
    /// Binds the request-scoped project snapshot and backend adapters used by every operation.
    /// @param context References and callbacks that remain valid for the duration of one serialized RPC request.
    explicit TraceTestSnapshotRpcService(TraceTestSnapshotRpcContext context) : context_(std::move(context)) {}

    /// Dispatches one trace-test snapshot request through the existing schema and TTD recording workflow.
    /// @param method Stable trace-test snapshot method selected by the JSON-RPC dispatcher.
    /// @param params Trace path, function selection, and bounded invocation limit supplied by the client.
    /// @return Per-target statuses and aggregate snapshot counts consumed by the frontend.
    /// @throws RpcError When method parameters, project state, generated paths, or target identity are invalid.
    [[nodiscard]] JsonValue handle(std::string_view method, const JsonValue& params) {
        return schema_trace_test_snapshot_rpc(method, params);
    }

private:
    /// Rebinds selectors for the analyzed primary image to the exact image basename loaded by the TTD trace.
    /// Migration stages the primary PE under `migration-primary.exe`, while its trace retains the imported source
    /// basename. Other module-qualified imports remain untouched.
    static void bind_snapshot_module_alias(core::SnapshotRecordingRequest& request,
                                          std::string_view analyzed_module,
                                          std::string_view trace_module) {
        const auto bind = [&](core::SnapshotAddressSelector& selector) {
            if (selector.module == analyzed_module)
                selector.module = trace_module;
        };
        bind(request.target);
        for (auto& site : request.call_sites) {
            bind(site.instruction);
            bind(site.continuation);
        }
        for (auto& site : request.return_sites)
            bind(site);
        for (auto& callee : request.callees)
            bind(callee.identity);
        for (auto& schema : request.schemas)
            for (auto& object : schema.objects)
                if (object.base.root.module == analyzed_module)
                    object.base.root.module = trace_module;
    }

    /// Converts a required JSON string member to the snapshot service's stable invalid-parameter diagnostic.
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

    /// Checks strict canonical child-path containment for generated test and snapshot directories.
    /// @param parent Canonical directory that owns the permitted generated subtree.
    /// @param candidate Canonical path whose location must remain beneath that owner.
    /// @return True only for a non-empty relative path without parent-traversal components.
    [[nodiscard]] static bool path_is_within(const std::filesystem::path& parent,
                                             const std::filesystem::path& candidate) {
        const auto relative = candidate.lexically_relative(parent);
        if (relative.empty() || relative.is_absolute())
            return false;
        return std::ranges::none_of(relative, [](const auto& component) { return component == ".."; });
    }

    /// Converts a filesystem path to UTF-8 for stable frontend transport.
    /// @param value Filesystem path whose platform representation must not leak into the wire DTO.
    /// @return Generic UTF-8 path spelling suitable for JSON transport.
    [[nodiscard]] static std::string path_utf8(const std::filesystem::path& value) {
        const auto encoded = value.generic_u8string();
        return {reinterpret_cast<const char*>(encoded.data()), encoded.size()};
    }

    /// Borrows the active canonical project facade, ABI facts, and query indexes for the synchronous request.
    TraceTestSnapshotRpcContext context_;

    /// Resolves schema-preparation facts from current backend analysis and an editable generated test folder.
    /// @param function Canonical analyzed function selected by stable backend identity.
    /// @param query Live canonical project view used to pin the target's query revision after path validation.
    /// @param create_test_folder Whether the backend may create the implied generated `build/tests` directory.
    /// @param target_query Receives one immutable query snapshot reused for type resolution and schema preparation.
    /// @return Validated snapshot target facts, or no value when bulk selection should skip a function without tests.
    /// @post Creates missing generated test directories only when `create_test_folder` is true.
    /// @throws RpcError When metadata is stale, a path escapes the function's generated tree, or filesystem access
    /// fails.
    [[nodiscard]] std::optional<snapshot_facts::SnapshotTargetFacts>
    trace_test_snapshot_target(const core::FunctionSnapshot& function,
                               const std::shared_ptr<const core::contracts::IProjectQuery>& query,
                               SnapshotPdbCatalog& pdb_catalog,
                               bool create_test_folder,
                               std::shared_ptr<const core::contracts::IProjectQuery>& target_query) const {
        const auto generated_root = std::filesystem::path{context_.project_root} / "recode";
        const core::GeneratedSourceFileMember source_member{core::GeneratedSourceEntityKind::function,
                                                            function.key.entity.value(),
                                                            core::GeneratedSourceEntityRole::definition};
        std::filesystem::path source_relative;
        if (query) {
            const auto owner = query->generated_source_file_for_member(
                source_member.entity_kind, source_member.entity_id, source_member.role);
            if (!owner)
                throw RpcError{-32001, "Unable to resolve the function's generated test directory: " +
                                           owner.error().message};
            if (owner->has_value()) source_relative = std::string{owner->value().relative_path};
        }
        if (source_relative.empty())
            source_relative = source::GeneratedSourceRepository::function_source_relative_path(
                function, ".cpp", context_.function_layout_count);
        const auto function_root = generated_root / source_relative.parent_path();
        const auto build_root = function_root / "build";
        const auto test_root = build_root / "tests";
        std::error_code error;
        for (const auto& path : {function_root, build_root, test_root}) {
            const auto status = std::filesystem::symlink_status(path, error);
            if (!error && std::filesystem::is_symlink(status))
                throw RpcError{-32602, "Generated function test paths cannot contain symbolic links."};
            if (error == std::errc::no_such_file_or_directory) {
                error.clear();
                if (!create_test_folder)
                    return std::nullopt;
                continue;
            }
            if (error)
                throw RpcError{-32001, "Unable to inspect the generated function test folder."};
        }
        if (create_test_folder)
            std::filesystem::create_directories(test_root, error);
        if (error)
            throw RpcError{-32001, "Unable to create the generated function test folder."};
        const auto test_status = std::filesystem::symlink_status(test_root, error);
        if (error || std::filesystem::is_symlink(test_status) || !std::filesystem::is_directory(test_status))
            return std::nullopt;
        const auto canonical_generated = std::filesystem::canonical(generated_root, error);
        if (error)
            throw RpcError{-32001, "The generated ReCode source root is unavailable."};
        const auto canonical_tests = std::filesystem::canonical(test_root, error);
        if (error || !path_is_within(canonical_generated, canonical_tests))
            throw RpcError{-32602, "The generated function test folder resolves outside the ReCode source tree."};
        if (!query)
            throw RpcError{-32001, "The project query is unavailable while preparing a trace snapshot."};
        target_query = query->pinned_snapshot();
        if (!target_query)
            throw RpcError{-32001, "The project query could not pin a stable revision for trace snapshot preparation."};
        const auto resolved_signature = context_.recoverable_function_signature(function);
        if (!resolved_signature)
            throw RpcError{-32602,
                           "The function has no recoverable prototype. Refresh its signature before creating tests: " +
                               function.name + " (" + function.key.entity.value() + ")"};
        auto signature = *resolved_signature;
        // The decompiler may retain a prototype while leaving its calling convention explicitly unknown. For this
        // Windows PE backend, that missing ABI fact has the same verified x64 default as an absent signature and must
        // not prevent schema preparation from deriving positional register storage.
        if ((signature.calling_convention.name.empty() || signature.calling_convention.name == "unknown") &&
            context_.architecture == "x86-64")
            signature.calling_convention = core::CallingConvention{"windows-x64", {}};
        // Keep PDB-repaired ABI facts together so schema preparation does not reread mutable project metadata.
        auto snapshot_function = function;
        snapshot_function.signature = signature;
        // Resolve one ABI type and its immediate pointee so schema preparation can accept only explicitly bounded
        // pointer-to-scalar access; nested pointers and aggregates remain visible as unsupported types.
        const auto type_for = [&](std::string type_id) {
            snapshot_facts::SnapshotAbiTypeFacts result;
            for (std::size_t depth = 0; depth < 16U; ++depth) {
                const auto type = target_query->data_type(type_id);
                if (!type)
                    return result;
                if (type->kind == core::DataTypeKind::typedef_type && !type->element_type.empty()) {
                    type_id = type->element_type;
                    continue;
                }
                result.kind = type->kind;
                result.size = type->size;
                result.signed_value = type->signed_value;
                if (type->kind == core::DataTypeKind::pointer && !type->element_type.empty()) {
                    auto pointee_id = type->element_type;
                    for (std::size_t pointee_depth = 0; pointee_depth < 16U; ++pointee_depth) {
                        const auto pointee = target_query->data_type(pointee_id);
                        if (!pointee)
                            break;
                        if (pointee->kind == core::DataTypeKind::typedef_type && !pointee->element_type.empty()) {
                            pointee_id = pointee->element_type;
                            continue;
                        }
                        result.pointee_kind = pointee->kind;
                        result.pointee_size = pointee->size;
                        result.pointee_alignment = pointee->alignment;
                        result.pointee_signed = pointee->signed_value;
                        result.pointee_fingerprint = pointee_id;
                        break;
                    }
                }
                return result;
            }
            return result;
        };
        std::vector<snapshot_facts::SnapshotAbiTypeFacts> parameter_types;
        parameter_types.reserve(signature.parameters.size());
        for (const auto& parameter : signature.parameters)
            parameter_types.push_back(type_for(parameter.type.value()));

        const auto binary = std::filesystem::path{context_.binary_path};
        const auto module = binary.filename().string();
        if (function.key.entry.offset < context_.preferred_image_base)
            throw RpcError{-32602, "The function entry cannot be normalized to the analyzed image RVA."};
        const auto instruction_owner = find_function_index_by_entry(context_.functions, function.key.entry);
        if (!instruction_owner)
            throw RpcError{-32602, "The analyzed function instruction index is stale. Reload the project and retry."};
        std::vector<core::Instruction> instructions;
        const auto instruction_indices = core::instruction_indices_in_function(function, context_.instructions);
        for (const auto index : instruction_indices) {
            if (index >= context_.instructions.size())
                throw RpcError{-32001, "The analyzed function instruction index is inconsistent."};
            auto instruction = context_.instructions[index];
            if (instruction.pcode.operations.empty() && context_.facade && !instruction.bytes.empty()) {
                const core::contracts::DecodeRequest decode_request{instruction.key.address, instruction.bytes,
                                                                    context_.instruction_processor_context()};
                const auto decoded = context_.facade->decode_instruction(decode_request);
                if (decoded)
                    instruction = core::materialize_decoded_instruction(*decoded, instruction.key.address);
            }
            instructions.push_back(std::move(instruction));
        }

        auto snapshot_directory = test_root / "snapshots";
        std::filesystem::create_directories(snapshot_directory, error);
        if (error)
            throw RpcError{-32001, "Unable to create the generated snapshot output directory."};
        const auto snapshot_status = std::filesystem::symlink_status(snapshot_directory, error);
        if (error || std::filesystem::is_symlink(snapshot_status) || !std::filesystem::is_directory(snapshot_status))
            throw RpcError{-32602, "The snapshot output directory must be a regular generated test directory."};
        const auto canonical_snapshots = std::filesystem::canonical(snapshot_directory, error);
        if (error || !path_is_within(canonical_tests, canonical_snapshots))
            throw RpcError{-32602, "The snapshot output directory resolves outside its generated test folder."};
        // Snapshot ABI validation consumes the PE loader stable Sleigh language ID, not its display label.
        const auto snapshot_architecture = context_.architecture == "x86-64"
                                               ? std::string{"x86:LE:64:default"}
                                               : context_.architecture;
        const auto pointer_width = static_cast<std::uint8_t>(
            context_.architecture.find("64") != std::string::npos ? 64U : 32U);
        auto return_type = type_for(signature.return_type.value());
        // A sibling PDB with matching PE identity can repair root argument types and omitted returns without
        // changing project metadata; exact-RVA symbols also expose pointer/scalar disagreements hidden by analysis.
        const auto same_snapshot_abi_type = [](const snapshot_facts::SnapshotAbiTypeFacts& left,
                                               const snapshot_facts::SnapshotAbiTypeFacts& right) {
            return left.kind == right.kind && left.size == right.size && left.signed_value == right.signed_value &&
                   left.pointee_kind == right.pointee_kind && left.pointee_size == right.pointee_size &&
                   left.pointee_alignment == right.pointee_alignment && left.pointee_signed == right.pointee_signed &&
                   left.pointee_fingerprint == right.pointee_fingerprint;
        };
        std::uint64_t function_rva{};
        std::uint32_t root_code_extent{};
        if (pointer_width == 64U && context_.architecture == "x86-64") {
            telemetry::Span pdb_root_abi_span{"rpc.trace_test_snapshot.pdb_root_abi",
                                              telemetry::current_operation_id(), telemetry::SpanKind::internal, "rpc"};
            function_rva = function.key.entry.offset - context_.preferred_image_base;
            const auto pdb_root = snapshot_pdb_call_targets(pdb_catalog, module, context_.preferred_image_base,
                                                           function_rva, &root_code_extent, true);
            // A complete prototype assigned through function/prototype/set is the user's source contract; PDB's
            // width-only ABI must not downgrade a precise pointer or structure type back to undefinedN.
            const bool preserve_user_signature = signature.source == "user";
            bool recovered_root_return{};
            bool recovered_root_convention{};
            std::size_t recovered_root_parameter_count{};
            if (!preserve_user_signature && !pdb_root.empty() && pdb_root.front().parameter_types.size() ==
                                         pdb_root.front().signature.parameters.size()) {
                const auto& recovered = pdb_root.front();
                const bool can_recover_missing_root_parameters =
                    signature.parameters.empty() && !recovered.signature.parameters.empty();
                if (recovered.signature.parameters.size() == signature.parameters.size() ||
                    can_recover_missing_root_parameters) {
                    bool root_signature_changed{};
                    if (can_recover_missing_root_parameters) {
                        // An unanalyzed root may have an empty placeholder prototype; an exact-RVA PDB record is
                        // authoritative for its supported positional ABI and prevents the replay from dropping args.
                        signature.parameters = recovered.signature.parameters;
                        parameter_types = recovered.parameter_types;
                        recovered_root_parameter_count = parameter_types.size();
                        root_signature_changed = true;
                    }
                    // Exact-RVA PDB evidence is tied to the selected PE's RSDS identity, so it also repairs a
                    // resolved-but-wrong scalar classification such as a pointer-sized output parameter.
                    for (std::size_t ordinal = 0U; ordinal < parameter_types.size(); ++ordinal) {
                        if (same_snapshot_abi_type(parameter_types[ordinal], recovered.parameter_types[ordinal]))
                            continue;
                        parameter_types[ordinal] = recovered.parameter_types[ordinal];
                        signature.parameters[ordinal].type = recovered.signature.parameters[ordinal].type;
                        ++recovered_root_parameter_count;
                        root_signature_changed = true;
                    }
                    if (signature.calling_convention.name != recovered.signature.calling_convention.name ||
                        signature.this_call != recovered.signature.this_call) {
                        signature.calling_convention = recovered.signature.calling_convention;
                        signature.this_call = recovered.signature.this_call;
                        recovered_root_convention = true;
                        root_signature_changed = true;
                    }
                    if (signature.return_storage.empty() && !same_snapshot_abi_type(return_type, recovered.return_type)) {
                        const auto canonical_type_id = [&]() -> std::optional<core::DataTypeId> {
                            using Kind = core::DataTypeKind;
                            std::string candidate;
                            if (recovered.return_type.kind == Kind::signed_integer) {
                                if (recovered.return_type.size == 1U)
                                    candidate = "type.int1";
                                else if (recovered.return_type.size == 2U)
                                    candidate = "type.int2";
                                else if (recovered.return_type.size == 4U)
                                    candidate = "type.int4";
                                else if (recovered.return_type.size == 8U)
                                    candidate = "type.int8";
                            } else if (recovered.return_type.kind == Kind::unsigned_integer) {
                                if (recovered.return_type.size == 1U)
                                    candidate = "type.uint1";
                                else if (recovered.return_type.size == 2U)
                                    candidate = "type.uint2";
                                else if (recovered.return_type.size == 4U)
                                    candidate = "type.uint4";
                                else if (recovered.return_type.size == 8U)
                                    candidate = "type.uint8";
                            } else if (recovered.return_type.kind == Kind::floating_point) {
                                if (recovered.return_type.size == sizeof(float))
                                    candidate = "type.float4";
                                else if (recovered.return_type.size == sizeof(double))
                                    candidate = "type.float8";
                            } else if (recovered.return_type.kind == Kind::boolean) {
                                candidate = "type.bool";
                            }
                            if (candidate.empty())
                                return std::nullopt;
                            const auto resolved = target_query->data_type(candidate);
                            if (!resolved || resolved->kind != recovered.return_type.kind ||
                                resolved->size != recovered.return_type.size ||
                                resolved->signed_value != recovered.return_type.signed_value)
                                return std::nullopt;
                            return core::DataTypeId{candidate};
                        }();
                        signature.return_type = canonical_type_id.value_or(recovered.signature.return_type);
                        return_type = recovered.return_type;
                        recovered_root_return = true;
                        root_signature_changed = true;
                    }
                    if (root_signature_changed) {
                        snapshot_function.signature = signature;
                    }
                }
            }
            pdb_root_abi_span.attribute("recode.trace_test_snapshot.pdb_root_candidate_count",
                                        static_cast<std::int64_t>(pdb_root.size()));
            pdb_root_abi_span.attribute("recode.trace_test_snapshot.pdb_root_parameter_count",
                                        static_cast<std::int64_t>(recovered_root_parameter_count));
            const bool recovered_root_abi =
                recovered_root_return || recovered_root_convention || recovered_root_parameter_count != 0U;
            pdb_root_abi_span.result(preserve_user_signature ? "preserved_user_signature"
                                                              : recovered_root_abi ? "recovered"
                                                                                   : "no_compatible_root_abi");
        }
        if (root_code_extent > 0U && root_code_extent <= 1024U * 1024U && context_.facade) {
            telemetry::Span body_decode_span{"rpc.trace_test_snapshot.body_decode",
                                             telemetry::current_operation_id(), telemetry::SpanKind::internal, "rpc"};
            body_decode_span.attribute("recode.trace_test_snapshot.code_extent_size",
                                       static_cast<std::int64_t>(root_code_extent));
            std::size_t decoded_instruction_count{};
            bool decoded_complete_body{};
            const auto* loaded_image = pdb_catalog.image();
            if (loaded_image && function_rva < loaded_image->optional_header().size_of_image &&
                root_code_extent <= loaded_image->optional_header().size_of_image - function_rva &&
                function.key.entry.offset <= std::numeric_limits<std::uint64_t>::max() - root_code_extent) {
                // PDB-only analysis can create an exact function symbol without decoding its body. Fill that gap from
                // the PE's bounded PDB code extent so TTD call boundaries still have real Sleigh instructions.
                std::map<std::uint64_t, core::Instruction> body_instructions;
                for (const auto& instruction : instructions)
                    body_instructions.try_emplace(instruction.key.address.offset, instruction);
                const auto code_end_rva = function_rva + root_code_extent;
                auto cursor_rva = function_rva;
                while (cursor_rva < code_end_rva) {
                    const auto address = core::Address{
                        function.key.entry.space, context_.preferred_image_base + cursor_rva};
                    auto existing = body_instructions.find(address.offset);
                    if (existing != body_instructions.end() && existing->second.length > 0U &&
                        !existing->second.pcode.operations.empty() &&
                        existing->second.length <= code_end_rva - cursor_rva) {
                        cursor_rva += existing->second.length;
                        continue;
                    }

                    const auto available = std::min<std::uint64_t>(15U, code_end_rva - cursor_rva);
                    auto raw_bytes = loaded_image->read_memory(address.offset, available);
                    if (!raw_bytes)
                        break;
                    const core::contracts::DecodeRequest decode_request{
                        address, core::Bytes{std::move(*raw_bytes)}, context_.instruction_processor_context()};
                    const auto decoded = context_.facade->decode_instruction(decode_request);
                    if (!decoded || decoded->length == 0U || decoded->length > available ||
                        decoded->length > code_end_rva - cursor_rva)
                        break;

                    auto materialized = core::materialize_decoded_instruction(*decoded, address);
                    if (existing == body_instructions.end())
                        body_instructions.emplace(address.offset, std::move(materialized));
                    else
                        existing->second = std::move(materialized);
                    cursor_rva += decoded->length;
                    ++decoded_instruction_count;
                }
                decoded_complete_body = cursor_rva == code_end_rva;
                instructions.clear();
                instructions.reserve(body_instructions.size());
                for (auto& [address, instruction] : body_instructions) {
                    static_cast<void>(address);
                    instructions.push_back(std::move(instruction));
                }
            }
            body_decode_span.attribute("recode.trace_test_snapshot.decoded_instruction_count",
                                       static_cast<std::int64_t>(decoded_instruction_count));
            body_decode_span.result(decoded_complete_body ? "complete" : "partial_or_unavailable");
        }
        // The SDK uses one positional Windows x64 name after any exact-RVA PDB repair establishes receiver metadata.
        const auto snapshot_calling_convention = runtime_snapshot_abi::normalize_windows_x64_calling_convention(
            pointer_width, signature.calling_convention.name, signature.this_call);
        std::vector<snapshot_facts::SnapshotCallTargetFacts> call_targets;
        std::set<std::uint64_t> included_callees;
        std::optional<std::vector<snapshot_facts::SnapshotCallTargetFacts>> pdb_snapshot_call_targets;
        // Direct and indirect call candidates need the same bounded receiver type as root functions. Parse the full
        // PDB lazily once because many snapshots have no imported member callees to normalize.
        const auto pdb_snapshot_target_for = [&](std::uint64_t relative_entry)
            -> const snapshot_facts::SnapshotCallTargetFacts* {
            // Resolves `relative_entry` to the cached, bounded TTD ABI projection. The returned pointer remains valid
            // until schema preparation finishes; unsupported or absent targets return null.
            telemetry::Span member_abi_span{"rpc.trace_test_snapshot.pdb_member_target",
                                            telemetry::current_operation_id(), telemetry::SpanKind::internal, "rpc"};
            if (!pdb_snapshot_call_targets) {
                pdb_snapshot_call_targets = snapshot_pdb_call_targets(pdb_catalog, module,
                                                                      context_.preferred_image_base,
                                                                      std::nullopt, nullptr, true);
                member_abi_span.attribute("recode.trace_test_snapshot.pdb_candidate_count",
                                          static_cast<std::int64_t>(pdb_snapshot_call_targets->size()));
            }
            const auto found = std::ranges::find_if(*pdb_snapshot_call_targets, [&](const auto& candidate) {
                return candidate.identity.relative_entry == relative_entry;
            });
            if (found == pdb_snapshot_call_targets->end()) {
                member_abi_span.result("no_supported_target");
                return nullptr;
            }
            if (!found->parameter_types.empty() && found->parameter_types.front().kind == core::DataTypeKind::pointer)
                member_abi_span.attribute("recode.trace_test_snapshot.pdb_receiver_extent",
                                          static_cast<std::int64_t>(found->parameter_types.front().pointee_size));
            member_abi_span.result("identity_matched");
            return &*found;
        };
        for (const auto& instruction : instructions) {
            const bool is_direct_call = instruction.flow.kind == core::FlowKind::call ||
                                        instruction.flow.kind == core::FlowKind::conditional_call;
            // Conditional exits can tail-delegate from multiple blocks; use body membership to distinguish those
            // boundaries from ordinary intra-function branches instead of relying on the highest decoded address.
            const bool is_direct_tail_jump = instruction.flow.kind == core::FlowKind::branch &&
                                             instruction.flow.terminal && !instruction.flow.has_fallthrough &&
                                             instruction.flow.target &&
                                             instruction.flow.target->space == function.key.entry.space &&
                                             !function.body.contains(*instruction.flow.target);
            if ((!is_direct_call && !is_direct_tail_jump) || !instruction.flow.target)
                continue;
            const auto callee = target_query->function_at(*instruction.flow.target);
            if (!callee || callee->key.entry.offset < context_.preferred_image_base)
                continue;
            const auto callee_rva = callee->key.entry.offset - context_.preferred_image_base;
            if (included_callees.contains(callee_rva))
                continue;
            // A direct callee can have a rendered/recovered C prototype without an analyzer-persisted signature.
            auto callee_signature =
                context_.recoverable_function_signature(*callee).value_or(core::FunctionSignature{});
            std::vector<snapshot_facts::SnapshotAbiTypeFacts> callee_parameter_types;
            const auto* pdb_member_target = callee_signature.source == "pdb" && callee_signature.this_call
                                                ? pdb_snapshot_target_for(callee_rva)
                                                : nullptr;
            if (callee_signature.source == "pdb" && callee_signature.this_call && !pdb_member_target)
                continue;
            if (pdb_member_target) {
                // The canonical report signature describes `this` with an opaque named pointee. The identity-matched
                // PDB target keeps that receiver's bounded object extent for TTD's pointer proof.
                callee_signature = pdb_member_target->signature;
                callee_parameter_types = pdb_member_target->parameter_types;
            } else if (!callee_signature.parameters.empty()) {
                callee_parameter_types.reserve(callee_signature.parameters.size());
                for (const auto& parameter : callee_signature.parameters)
                    callee_parameter_types.push_back(type_for(parameter.type.value()));
            } else {
                // A direct callee without a recovered prototype is inspected only after a concrete caller instruction
                // identifies it; register reads before the first call can then recover the used Windows x64 slots.
                // Listing instructions deliberately are not hydrated into the project-wide RPC snapshot. ABI
                // inference stops trusting caller-saved registers at the first CALL, so query only the entry window
                // instead of materializing a potentially huge callee body for this compatibility fallback.
                constexpr std::uint64_t maximum_entry_evidence_bytes{4U * 1024U};
                core::AddressRangeSet entry_evidence_ranges;
                const auto entry_body_range = std::ranges::find_if(
                    callee->body.ranges(), [&](const core::AddressRange& range) {
                        return range.contains(callee->key.entry);
                    });
                if (entry_body_range != callee->body.ranges().end()) {
                    const auto available_after_entry = entry_body_range->end.offset - callee->key.entry.offset;
                    const auto evidence_end_offset =
                        callee->key.entry.offset +
                        std::min(available_after_entry, maximum_entry_evidence_bytes - 1U);
                    entry_evidence_ranges.add(core::AddressRange{
                        callee->key.entry, core::Address{callee->key.entry.space, evidence_end_offset}});
                }
                auto callee_instructions = entry_evidence_ranges.empty()
                                               ? std::vector<core::Instruction>{}
                                               : target_query->instructions_in(entry_evidence_ranges);
                for (auto& callee_instruction : callee_instructions) {
                    if (callee_instruction.pcode.operations.empty() && context_.facade &&
                        !callee_instruction.bytes.empty()) {
                        const core::contracts::DecodeRequest decode_request{
                            callee_instruction.key.address, callee_instruction.bytes,
                            context_.instruction_processor_context()};
                        if (const auto decoded = context_.facade->decode_instruction(decode_request))
                            callee_instruction =
                                core::materialize_decoded_instruction(*decoded, callee_instruction.key.address);
                    }
                }
                const auto entry_parameters =
                    runtime_snapshot_abi::infer_windows_x64_entry_register_parameters(callee_instructions);
                for (std::size_t ordinal = 0U; ordinal < entry_parameters.size(); ++ordinal) {
                    if (!entry_parameters[ordinal])
                        break;
                    const auto evidence = *entry_parameters[ordinal];
                    if (evidence.value_size == 0U || evidence.value_size > sizeof(std::uint64_t))
                        break;
                    const auto location = runtime_snapshot_abi::locate_windows_x64_argument(
                        ordinal, evidence.floating_point, evidence.value_size,
                        runtime_snapshot_abi::WindowsX64ArgumentBoundary::pre_call);
                    if (!location || (location->kind !=
                                          runtime_snapshot_abi::WindowsX64ArgumentLocationKind::integer_register &&
                                      location->kind !=
                                          runtime_snapshot_abi::WindowsX64ArgumentLocationKind::floating_point_register))
                        break;
                    const auto type_id = "undefined" + std::to_string(evidence.value_size);
                    callee_signature.parameters.push_back(core::FunctionParameter{
                        .name = std::format("inferred_arg_{}", ordinal),
                        .type = core::DataTypeId{type_id},
                        .storage = {core::StorageLocation{"register", location->register_space_offset,
                                                          evidence.value_size}},
                        .ordinal = static_cast<std::uint32_t>(ordinal),
                    });
                    callee_parameter_types.push_back(snapshot_facts::SnapshotAbiTypeFacts{
                        .kind = evidence.floating_point ? core::DataTypeKind::floating_point
                                                        : core::DataTypeKind::unknown,
                        .size = evidence.value_size,
                    });
                }
                if (callee_signature.calling_convention.name.empty())
                    callee_signature.calling_convention.name = snapshot_calling_convention;
            }
            if (callee_parameter_types.size() != callee_signature.parameters.size())
                continue;
            const auto callee_return_type = pdb_member_target != nullptr
                                                ? pdb_member_target->return_type
                                                : type_for(callee_signature.return_type.value());
            included_callees.insert(callee_rva);
            call_targets.push_back(snapshot_facts::SnapshotCallTargetFacts{
                .identity = {module, callee_rva},
                .signature = std::move(callee_signature),
                .parameter_types = std::move(callee_parameter_types),
                .return_type = callee_return_type,
            });
        }
        const auto accepts_function_pointer = [](const auto& parameter) {
            return parameter.kind == core::DataTypeKind::pointer &&
                   parameter.pointee_kind == core::DataTypeKind::function_definition;
        };
        const bool root_accepts_callback = std::ranges::any_of(parameter_types, accepts_function_pointer);
        const bool direct_callee_accepts_callback = std::ranges::any_of(call_targets, [](const auto& candidate) {
            return std::ranges::any_of(candidate.parameter_types, [](const auto& parameter) {
                return parameter.kind == core::DataTypeKind::pointer &&
                       parameter.pointee_kind == core::DataTypeKind::function_definition;
            });
        });
        if (root_accepts_callback || direct_callee_accepts_callback) {
            telemetry::Span callback_abi_span{"rpc.trace_test_snapshot.pdb_callback_targets",
                                              telemetry::current_operation_id(), telemetry::SpanKind::internal, "rpc"};
            // A callback can enter the target through an indirect call, so retain bounded PDB ABI candidates even
            // when no statically decoded direct destination identifies them.
            if (!pdb_snapshot_call_targets) {
                pdb_snapshot_call_targets = snapshot_pdb_call_targets(
                    pdb_catalog, module, context_.preferred_image_base, std::nullopt, nullptr, true);
            }
            std::size_t appended_callback_target_count{};
            for (const auto& candidate : *pdb_snapshot_call_targets) {
                if (included_callees.insert(candidate.identity.relative_entry).second) {
                    call_targets.push_back(candidate);
                    ++appended_callback_target_count;
                }
            }
            callback_abi_span.attribute("recode.trace_test_snapshot.pdb_candidate_count",
                                        static_cast<std::int64_t>(pdb_snapshot_call_targets->size()));
            callback_abi_span.attribute("recode.trace_test_snapshot.callback_target_count",
                                        static_cast<std::int64_t>(appended_callback_target_count));
            callback_abi_span.result(pdb_snapshot_call_targets->empty() ? "no_candidates" : "loaded");
        }
        // PE imports have no analyzed function entry; include only APIs with an exact replay-side ABI adapter.
        for (auto imported_target : snapshot_kernel_api_import_call_targets(pdb_catalog.image(),
                                                                             context_.preferred_image_base)) {
            if (included_callees.insert(imported_target.identity.relative_entry).second)
                call_targets.push_back(std::move(imported_target));
        }
        // The decoder can retain fallthrough for unresolved targets; every decoded terminal BRANCHIND may delegate
        // from a conditional exit, with TTD supplying the concrete destination at the executed boundary.
        const bool contains_indirect_tail_jump = std::ranges::any_of(
            instructions, [](const core::Instruction& instruction) {
                return instruction.flow.kind == core::FlowKind::indirect_branch && instruction.flow.terminal &&
                       !instruction.flow.has_fallthrough &&
                       std::ranges::any_of(instruction.pcode.operations, [](const core::PcodeOp& operation) {
                           return operation.opcode == core::PcodeOpcode::branch_ind;
                       });
            });
        const bool contains_indirect_transfer =
            contains_indirect_tail_jump ||
            std::ranges::any_of(instructions, [](const core::Instruction& instruction) {
                return instruction.flow.kind == core::FlowKind::indirect_call ||
                       std::ranges::any_of(instruction.pcode.operations, [](const core::PcodeOp& operation) {
                           return operation.opcode == core::PcodeOpcode::call_ind;
                       });
            });
        const bool contains_unindexed_direct_target = std::ranges::any_of(
            instructions, [&](const core::Instruction& instruction) {
                const bool direct_call = instruction.flow.kind == core::FlowKind::call ||
                                         instruction.flow.kind == core::FlowKind::conditional_call;
                return direct_call && instruction.flow.target &&
                       instruction.flow.target->space == function.key.entry.space &&
                       !target_query->function_at(*instruction.flow.target);
            });
        if ((contains_indirect_transfer || contains_unindexed_direct_target) && pointer_width == 64U &&
            context_.architecture == "x86-64") {
            telemetry::Span pdb_abi_span{"rpc.trace_test_snapshot.pdb_call_abi",
                                         telemetry::current_operation_id(), telemetry::SpanKind::internal, "rpc"};
            const auto pdb_call_targets =
                snapshot_pdb_call_targets(pdb_catalog, module, context_.preferred_image_base);
            for (const auto& pdb_target : pdb_call_targets) {
                if (included_callees.insert(pdb_target.identity.relative_entry).second)
                    call_targets.push_back(pdb_target);
            }
            pdb_abi_span.attribute("recode.trace_test_snapshot.pdb_candidate_count",
                                   static_cast<std::int64_t>(pdb_call_targets.size()));
            pdb_abi_span.result(pdb_call_targets.empty() ? "no_supported_targets" : "identity_matched");
        }
        if (contains_indirect_transfer) {
            // TTD supplies the actual destination of an indirect CALL or terminal indirect JMP. Include same-image
            // function ABIs that are already analyzed plus identity-matched PDB members absent from the function
            // index. Do not decompile unrelated functions: lazy recovery of every possible indirect destination
            // delays a one-call snapshot and would turn uncertain metadata into guessed calling conventions.
            for (const auto& candidate : context_.functions) {
                if (candidate.key.entry.space != function.key.entry.space ||
                    candidate.key.entry.offset < context_.preferred_image_base)
                    continue;
                const auto candidate_rva = candidate.key.entry.offset - context_.preferred_image_base;
                if (included_callees.contains(candidate_rva))
                    continue;
                const auto qualified_name = candidate.namespace_name.empty()
                                                 ? candidate.name
                                                 : candidate.namespace_name + "::" + candidate.name;
                const auto first_scope = qualified_name.find("::");
                const auto second_scope = first_scope == std::string::npos
                                              ? std::string::npos
                                              : qualified_name.find("::", first_scope + 2U);
                const bool nested_qualified_name = second_scope != std::string::npos;
                if (candidate.signature && nested_qualified_name && !candidate.signature->this_call &&
                    candidate.signature->calling_convention.name != "__thiscall") {
                    const auto& source_signature = *candidate.signature;
                    const bool receiver_already_explicit =
                        !source_signature.parameters.empty() && source_signature.parameters.front().name == "this";
                    if (!receiver_already_explicit) {
                        // CodeView LF_MFUNCTIONs may use the unified x64 cdecl spelling while omitting their hidden
                        // receiver. Model that RCX object slot explicitly before validating remaining positional args.
                        auto member_signature = source_signature;
                        member_signature.this_call = true;
                        member_signature.calling_convention = core::CallingConvention{"__thiscall", {}};
                        std::vector<snapshot_facts::SnapshotAbiTypeFacts> member_parameter_types;
                        member_parameter_types.reserve(member_signature.parameters.size() + 1U);
                        member_parameter_types.push_back(snapshot_facts::SnapshotAbiTypeFacts{
                            .kind = core::DataTypeKind::pointer,
                            .size = 8U,
                            .pointee_kind = core::DataTypeKind::structure,
                            .pointee_size = 1U,
                            .pointee_alignment = 1U,
                            .pointee_fingerprint = "type.implicit_this",
                        });
                        member_signature.parameters.insert(member_signature.parameters.begin(),
                                                           core::FunctionParameter{
                                                               .name = "this",
                                                               .type = core::DataTypeId{"undefined8"},
                                                               .storage = {core::StorageLocation{"register", 8U, 8U}},
                                                               .ordinal = 0U,
                                                           });
                        for (std::size_t ordinal = 1U; ordinal < member_signature.parameters.size(); ++ordinal) {
                            auto& parameter = member_signature.parameters[ordinal];
                            parameter.ordinal = static_cast<std::uint32_t>(ordinal);
                            // Source metadata often assigns explicit member arguments starting at RCX; the hidden
                            // receiver shifts them to RDX, R8, and R9 under the unified Windows x64 ABI.
                            parameter.storage.clear();
                            member_parameter_types.push_back(type_for(parameter.type.value()));
                        }
                        included_callees.insert(candidate_rva);
                        call_targets.push_back(snapshot_facts::SnapshotCallTargetFacts{
                            .identity = {module, candidate_rva},
                            .signature = std::move(member_signature),
                            .parameter_types = std::move(member_parameter_types),
                            .return_type = type_for(source_signature.return_type.value()),
                        });
                        continue;
                    }
                }
                if (!candidate.signature) {
                    // Recover only register evidence from the already indexed body of a qualified C++ method. This
                    // avoids decompiling unrelated candidates while giving virtual overrides a checked receiver ABI.
                    const auto candidate_owner = find_function_index_by_entry(context_.functions, candidate.key.entry);
                    if (!nested_qualified_name || !candidate_owner)
                        continue;
                    std::vector<core::Instruction> candidate_instructions;
                    const auto instruction_indices =
                        core::instruction_indices_in_function(candidate, context_.instructions);
                    for (const auto index : instruction_indices) {
                        if (index < context_.instructions.size())
                            candidate_instructions.push_back(context_.instructions[index]);
                    }
                    if (candidate_instructions.empty())
                        continue;
                    const auto entry_parameters =
                        runtime_snapshot_abi::infer_windows_x64_entry_register_parameters(candidate_instructions);
                    core::FunctionSignature inferred_signature;
                    inferred_signature.calling_convention = core::CallingConvention{"__thiscall", {}};
                    inferred_signature.this_call = true;
                    inferred_signature.return_type = core::DataTypeId{"undefined8"};
                    inferred_signature.return_storage = {core::StorageLocation{"register", 0U, 8U}};
                    std::vector<snapshot_facts::SnapshotAbiTypeFacts> inferred_parameter_types;
                    inferred_signature.parameters.push_back(core::FunctionParameter{
                        .name = "this",
                        .type = core::DataTypeId{"undefined8"},
                        .storage = {core::StorageLocation{"register", 8U, 8U}},
                        .ordinal = 0U,
                    });
                    inferred_parameter_types.push_back(snapshot_facts::SnapshotAbiTypeFacts{
                        .kind = core::DataTypeKind::pointer,
                        .size = 8U,
                        .pointee_kind = core::DataTypeKind::structure,
                        .pointee_size = 1U,
                        .pointee_alignment = 1U,
                        .pointee_fingerprint = "type.implicit_this",
                    });
                    for (std::size_t ordinal = 1U; ordinal < entry_parameters.size(); ++ordinal) {
                        if (!entry_parameters[ordinal])
                            break;
                        const auto evidence = *entry_parameters[ordinal];
                        if (evidence.value_size == 0U || evidence.value_size > sizeof(std::uint64_t))
                            break;
                        const auto location = runtime_snapshot_abi::locate_windows_x64_argument(
                            ordinal, evidence.floating_point, evidence.value_size,
                            runtime_snapshot_abi::WindowsX64ArgumentBoundary::pre_call);
                        if (!location ||
                            (location->kind != runtime_snapshot_abi::WindowsX64ArgumentLocationKind::integer_register &&
                             location->kind != runtime_snapshot_abi::WindowsX64ArgumentLocationKind::floating_point_register))
                            break;
                        const auto type_id = "undefined" + std::to_string(evidence.value_size);
                        inferred_signature.parameters.push_back(core::FunctionParameter{
                            .name = std::format("inferred_arg_{}", ordinal),
                            .type = core::DataTypeId{type_id},
                            .storage = {core::StorageLocation{"register", location->register_space_offset,
                                                              evidence.value_size}},
                            .ordinal = static_cast<std::uint32_t>(inferred_signature.parameters.size()),
                        });
                        inferred_parameter_types.push_back(snapshot_facts::SnapshotAbiTypeFacts{
                            .kind = evidence.floating_point ? core::DataTypeKind::floating_point
                                                            : core::DataTypeKind::unknown,
                            .size = evidence.value_size,
                        });
                    }
                    included_callees.insert(candidate_rva);
                    call_targets.push_back(snapshot_facts::SnapshotCallTargetFacts{
                        .identity = {module, candidate_rva},
                        .signature = std::move(inferred_signature),
                        .parameter_types = std::move(inferred_parameter_types),
                        .return_type = snapshot_facts::SnapshotAbiTypeFacts{
                            .kind = core::DataTypeKind::unknown,
                            .size = 8U,
                        },
                    });
                    continue;
                }
                const auto* pdb_member_target = candidate.signature->source == "pdb" &&
                                                        candidate.signature->this_call
                                                    ? pdb_snapshot_target_for(candidate_rva)
                                                    : nullptr;
                if (candidate.signature->source == "pdb" && candidate.signature->this_call &&
                    !pdb_member_target)
                    continue;
                std::vector<snapshot_facts::SnapshotAbiTypeFacts> candidate_parameter_types;
                auto candidate_signature = *candidate.signature;
                if (pdb_member_target != nullptr) {
                    // Use the bounded snapshot PDB projection for member receivers; canonical signatures remain
                    // richer for reports, but their named forward declarations do not carry a proven object extent.
                    candidate_signature = pdb_member_target->signature;
                    candidate_parameter_types = pdb_member_target->parameter_types;
                } else {
                    candidate_parameter_types.reserve(candidate.signature->parameters.size());
                    for (const auto& parameter : candidate.signature->parameters)
                        candidate_parameter_types.push_back(type_for(parameter.type.value()));
                }
                included_callees.insert(candidate_rva);
                call_targets.push_back(snapshot_facts::SnapshotCallTargetFacts{
                    .identity = {module, candidate_rva},
                    .signature = std::move(candidate_signature),
                    .parameter_types = std::move(candidate_parameter_types),
                    .return_type = pdb_member_target != nullptr
                                       ? pdb_member_target->return_type
                                       : type_for(candidate.signature->return_type.value()),
                });
            }
        }
        return snapshot_facts::SnapshotTargetFacts{
            .function = std::move(snapshot_function),
            .identity =
                core::SnapshotFunctionIdentity{module, function.key.entry.offset - context_.preferred_image_base},
            .architecture = snapshot_architecture,
            .pointer_width = pointer_width,
            .calling_convention = snapshot_calling_convention,
            .parameter_types = std::move(parameter_types),
            .return_type = return_type,
            .call_targets = std::move(call_targets),
            .snapshot_directory = std::move(snapshot_directory)};
    }

    /// Converts one typed ABI row into the width and pointer facts required by High-Pcode schema inference.
    /// @param type Stable project type identity attached to the function signature.
    /// @param abi Width, signedness, and immediate pointee facts recovered from project or PDB metadata.
    /// @param pointer_bytes Target pointer width used only when legacy ABI metadata omits a pointer width.
    /// @return Snapshot facts used for positional ABI bindings and pointer-reachable capture windows.
    [[nodiscard]] static test_snapshots::SnapshotSchemaValueFacts
    snapshot_schema_facts(std::string type, const snapshot_facts::SnapshotAbiTypeFacts& abi,
                          std::uint8_t pointer_bytes) {
        const bool pointer = abi.kind == core::DataTypeKind::pointer;
        const bool code_pointer = pointer && abi.pointee_kind == core::DataTypeKind::function_definition;
        const auto width = pointer && abi.size == 0U ? pointer_bytes : abi.size;
        return test_snapshots::SnapshotSchemaValueFacts{
            .type_id = type.empty() ? "unknown." + std::to_string(abi.size) : std::move(type),
            .width = width,
            .pointer = pointer && !code_pointer,
            .floating_point = abi.kind == core::DataTypeKind::floating_point,
            .pointee_is_array = abi.pointee_kind == core::DataTypeKind::array,
            .pointee_element_width = pointer && !code_pointer ? std::max(1U, abi.pointee_size) : 0U,
            .pointee_read = true,
            .pointee_write = true,
            .address_or_bytes = abi.kind == core::DataTypeKind::unknown && width == pointer_bytes,
            .code_pointer = code_pointer};
    }

    /// Resolves one ABI type and its immediate pointee from the pinned project query.
    /// @param query Immutable project view used to resolve typedefs and pointee metadata.
    /// @param type_id Stable type identity from a recovered callee prototype.
    /// @return Bounded facts used by the trace recorder to model call arguments and memory effects.
    [[nodiscard]] static snapshot_facts::SnapshotAbiTypeFacts
    snapshot_abi_type(const std::shared_ptr<const core::contracts::IProjectQuery>& query, std::string type_id) {
        snapshot_facts::SnapshotAbiTypeFacts result;
        for (std::size_t depth = 0; depth < 16U; ++depth) {
            const auto type = query->data_type(type_id);
            if (!type)
                return result;
            if (type->kind == core::DataTypeKind::typedef_type && !type->element_type.empty()) {
                type_id = type->element_type;
                continue;
            }
            result.kind = type->kind;
            result.size = type->size;
            result.signed_value = type->signed_value;
            if (type->kind == core::DataTypeKind::pointer && !type->element_type.empty()) {
                auto pointee_id = type->element_type;
                for (std::size_t pointee_depth = 0; pointee_depth < 16U; ++pointee_depth) {
                    const auto pointee = query->data_type(pointee_id);
                    if (!pointee)
                        break;
                    if (pointee->kind == core::DataTypeKind::typedef_type && !pointee->element_type.empty()) {
                        pointee_id = pointee->element_type;
                        continue;
                    }
                    result.pointee_kind = pointee->kind;
                    result.pointee_size = pointee->size;
                    result.pointee_alignment = pointee->alignment;
                    result.pointee_signed = pointee->signed_value;
                    result.pointee_fingerprint = pointee_id;
                    break;
                }
            }
            return result;
        }
        return result;
    }

    /// Builds the target and callee schema context from analyzed ABI facts plus one completed decompiler graph.
    /// @param target Existing generated-test target that supplies stable identity, ABI, and known callees.
    /// @param query Immutable project view used to validate data and image facts.
    /// @param operation_id Current RPC operation identity propagated into snapshot telemetry.
    /// @return Complete context required by `HighPcodeSnapshotService::prepare`.
    /// @errors Returns invalid_argument for incomplete ABI metadata and unsupported for non-x64 target images.
    [[nodiscard]] core::Result<test_snapshots::HighPcodeSnapshotContext>
    high_pcode_snapshot_context(const snapshot_facts::SnapshotTargetFacts& target,
                                const core::Decompilation& decompilation,
                                const std::shared_ptr<const core::contracts::IProjectQuery>& query,
                                core::OperationId operation_id, SnapshotPdbCatalog& pdb_catalog,
                                std::span<const snapshot_facts::SnapshotCallTargetFacts> additional_call_targets = {}) const {
        const auto signature = target.function.signature;
        if (!signature)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Snapshot target has no resolved function signature."));
        if (target.pointer_width != 64U || target.architecture != "x86:LE:64:default")
            return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                     "High-Pcode snapshots currently require Windows x64 functions."));
        if (signature->parameters.size() != target.parameter_types.size())
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_mismatch,
                                                     "Snapshot ABI parameter metadata no longer matches the function prototype."));

        test_snapshots::HighPcodeSnapshotContext context;
        context.module = target.identity.module;
        context.image_base = context_.preferred_image_base;
        context.image_size = 0U;
        context.recording.operation_id = std::move(operation_id);
        context.recording.target_key = target.function.key.entity.value();
        context.recording.target = core::SnapshotAddressSelector{target.identity.module, {},
                                                                  target.identity.relative_entry};
        context.recording.abi = core::SnapshotAbiSchema{
            target.architecture,
            static_cast<std::uint8_t>(target.pointer_width / 8U),
            core::debugger::ByteOrder::little,
            signature->calling_convention.name.empty() || signature->calling_convention.name == "unknown"
                ? "windows-x64"
                : signature->calling_convention.name,
            "rsp"};
        context.recording.concurrency = core::SnapshotConcurrency::unchecked_shared;
        context.recording.limits.default_array_elements = 20U;
        context.recording.limits.maximum_memory_bytes = 1024U * 1024U;
        context.recording.limits.maximum_objects = 256U;
        context.recording.limits.maximum_calls = 4096U;
        context.recording.limits.maximum_path_steps = 64U;
        context.parameters.reserve(signature->parameters.size());
        context.parameter_names.reserve(signature->parameters.size());
        for (std::size_t index = 0U; index < signature->parameters.size(); ++index) {
            context.parameter_names.push_back(signature->parameters[index].name);
            auto facts = snapshot_schema_facts(signature->parameters[index].type.value(),
                                               target.parameter_types[index], context.recording.abi.pointer_bytes);
            if (facts.width == 0U || facts.width > 64U || facts.type_id.empty())
                return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                         "Snapshot target parameter has an unsupported ABI width or type."));
            // A captured callback argument can prove that a PDB-opaque pointer is executable even when its
            // pointee node is not modeled as a function definition. Preserve that evidence for CALLIND
            // parameter association below; the callback candidate itself is still constrained by the trace and
            // same-image function lookup in the RPC layer.
            if (std::ranges::any_of(additional_call_targets, [&](const auto& candidate) {
                    return candidate.call_target_parameter_index == index;
                }))
                facts.code_pointer = true;
            context.parameters.push_back(facts);
        }
        const auto return_facts = snapshot_schema_facts(signature->return_type.value(), target.return_type,
                                                        context.recording.abi.pointer_bytes);
        if (target.return_type.kind != core::DataTypeKind::void_type && target.return_type.size != 0U) {
            if (return_facts.width > 64U || return_facts.type_id.empty())
                return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                         "Snapshot target return value has an unsupported ABI width or type."));
            context.result = return_facts;
        }

        const auto* image = pdb_catalog.image();
        if (image && image->optional_header().image_base == context.image_base)
            context.image_size = image->optional_header().size_of_image;
        if (context.image_size == 0U) {
            // The PE image size is preferred, but a valid analyzed memory map still bounds same-image global routes
            // when the binary file is no longer available beside the project.
            std::uint64_t image_end = context.image_base;
            for (const auto& region : query->memory_regions())
                if (region.range.start.space == target.function.key.entry.space &&
                    region.range.start.offset >= context.image_base)
                    image_end = std::max(image_end, region.range.end.offset);
            if (image_end > context.image_base)
                context.image_size = image_end - context.image_base;
        }

        std::vector<const snapshot_facts::SnapshotCallTargetFacts*> call_target_candidates;
        call_target_candidates.reserve(target.call_targets.size() + additional_call_targets.size());
        for (const auto& candidate : target.call_targets)
            call_target_candidates.push_back(std::addressof(candidate));
        for (const auto& candidate : additional_call_targets)
            call_target_candidates.push_back(std::addressof(candidate));

        std::set<std::uint64_t> seen_callee_addresses;
        for (const auto* candidate_pointer : call_target_candidates) {
            const auto& candidate = *candidate_pointer;
            if (candidate.identity.relative_entry > std::numeric_limits<std::uint64_t>::max() - context.image_base ||
                candidate.parameter_types.size() != candidate.signature.parameters.size())
                continue;
            const auto target_address = context.image_base + candidate.identity.relative_entry;
            if (!seen_callee_addresses.insert(target_address).second) {
                // The bounded PDB candidate scan may already have admitted this same callback by RVA. Preserve
                // trace-derived parameter provenance on that existing ABI record instead of dropping it with the
                // duplicate address.
                if (candidate.call_target_parameter_index) {
                    const auto existing = std::ranges::find(context.callees, target_address,
                                                            &test_snapshots::HighPcodeSnapshotCallee::pcode_target_address);
                    if (existing != context.callees.end() && !existing->call_target_parameter_index)
                        existing->call_target_parameter_index = candidate.call_target_parameter_index;
                }
                continue;
            }
            const bool imported = !candidate.external_module.empty() && !candidate.external_symbol.empty();
            const std::string identity_module = imported ? candidate.external_module : candidate.identity.module;
            if (identity_module.empty())
                continue;
            core::SnapshotAddressSelector identity;
            if (imported) {
                identity.module = identity_module;
                identity.symbol = identity_module + "!" + candidate.external_symbol;
            } else {
                identity.module = identity_module;
                identity.relative_address = candidate.identity.relative_entry;
            }
            std::vector<test_snapshots::SnapshotSchemaValueFacts> parameters;
            parameters.reserve(candidate.signature.parameters.size());
            bool supported = true;
            for (std::size_t index = 0U; index < candidate.signature.parameters.size(); ++index) {
                auto facts = snapshot_schema_facts(candidate.signature.parameters[index].type.value(),
                                                   candidate.parameter_types[index],
                                                   context.recording.abi.pointer_bytes);
                if (facts.width == 0U || facts.width > 64U || facts.type_id.empty()) {
                    supported = false;
                    break;
                }
                parameters.push_back(std::move(facts));
            }
            if (!supported)
                continue;
            std::optional<test_snapshots::SnapshotSchemaValueFacts> result;
            if (candidate.return_type.kind != core::DataTypeKind::void_type && candidate.return_type.size != 0U) {
                auto facts = snapshot_schema_facts(candidate.signature.return_type.value(), candidate.return_type,
                                                   context.recording.abi.pointer_bytes);
                if (facts.width == 0U || facts.width > 64U)
                    continue;
                result = std::move(facts);
            }
            context.callees.push_back(test_snapshots::HighPcodeSnapshotCallee{
                target_address,
                "callee." + std::to_string(candidate.identity.relative_entry),
                std::move(identity),
                std::move(parameters),
                std::move(result),
                {},
                candidate.call_target_parameter_index});
        }

        // Indexed instruction flow can omit a direct target even when the durable High-Pcode/source map retains
        // the exact CALL destination. Resolve those destinations in bounded batches so the snapshot schema models
        // the same calls that Edit Source redirects through Patch SDK references.
        constexpr std::size_t maximum_direct_pcode_callees{4096U};
        constexpr std::size_t direct_pcode_lookup_batch_size{64U};
        std::map<std::uint64_t, std::set<std::uint64_t>> raw_targets_by_entry;
        for (const auto& operation : decompilation.pcode_provenance) {
            if (operation.opcode_value != std::to_underlying(core::PcodeOpcode::call) ||
                !operation.call_target_address ||
                (operation.call_target_space &&
                 *operation.call_target_space != target.function.key.entry.space.name()))
                continue;
            const auto raw_target = *operation.call_target_address;
            auto entry_offset = raw_target;
            if (entry_offset < context.image_base) {
                if (entry_offset > std::numeric_limits<std::uint64_t>::max() - context.image_base)
                    continue;
                entry_offset += context.image_base;
            }
            if (entry_offset < context.image_base ||
                (context.image_size != 0U && entry_offset - context.image_base >= context.image_size))
                continue;
            raw_targets_by_entry[entry_offset].insert(raw_target);
            if (raw_targets_by_entry.size() > maximum_direct_pcode_callees)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_unavailable,
                    "Snapshot preparation exceeds the 4,096 direct-call target limit.",
                    "Split the function or reduce its direct-call set before recording a portable snapshot."));
        }

        std::vector<core::Address> direct_entries;
        direct_entries.reserve(raw_targets_by_entry.size());
        for (const auto& [entry_offset, raw_targets] : raw_targets_by_entry) {
            static_cast<void>(raw_targets);
            direct_entries.emplace_back(target.function.key.entry.space, entry_offset);
        }
        for (std::size_t offset = 0U; offset < direct_entries.size(); offset += direct_pcode_lookup_batch_size) {
            const auto count = std::min(direct_pcode_lookup_batch_size, direct_entries.size() - offset);
            const auto prototypes = query->function_prototypes_at(
                std::span<const core::Address>{direct_entries}.subspan(offset, count));
            if (!prototypes)
                return std::unexpected(prototypes.error());
            for (const auto& prototype : *prototypes) {
                if (prototype.external || !prototype.signature ||
                    prototype.entry.offset < context.image_base ||
                    prototype.entry.space != target.function.key.entry.space)
                    continue;
                const auto raw_targets = raw_targets_by_entry.find(prototype.entry.offset);
                if (raw_targets == raw_targets_by_entry.end())
                    continue;
                const auto relative_entry = prototype.entry.offset - context.image_base;
                for (const auto raw_target : raw_targets->second) {
                    if (std::ranges::any_of(context.callees, [raw_target](const auto& callee) {
                            return callee.pcode_target_address == raw_target;
                        }))
                        continue;
                    std::vector<test_snapshots::SnapshotSchemaValueFacts> parameters;
                    parameters.reserve(prototype.signature->parameters.size());
                    bool supported = true;
                    for (const auto& parameter : prototype.signature->parameters) {
                        const auto abi = snapshot_abi_type(query, parameter.type.value());
                        auto facts = snapshot_schema_facts(parameter.type.value(), abi,
                                                           context.recording.abi.pointer_bytes);
                        if (facts.width == 0U || facts.width > 64U || facts.type_id.empty()) {
                            supported = false;
                            break;
                        }
                        parameters.push_back(std::move(facts));
                    }
                    if (!supported)
                        continue;
                    std::optional<test_snapshots::SnapshotSchemaValueFacts> result;
                    const auto return_abi = snapshot_abi_type(query, prototype.signature->return_type.value());
                    if (return_abi.kind != core::DataTypeKind::void_type && return_abi.size != 0U) {
                        auto facts = snapshot_schema_facts(prototype.signature->return_type.value(), return_abi,
                                                           context.recording.abi.pointer_bytes);
                        if (facts.width > 64U || facts.type_id.empty())
                            continue;
                        result = std::move(facts);
                    }
                    context.callees.push_back(test_snapshots::HighPcodeSnapshotCallee{
                        raw_target,
                        "callee." + std::to_string(relative_entry),
                        core::SnapshotAddressSelector{context.module, {}, relative_entry},
                        std::move(parameters),
                        std::move(result)});
                }
            }
        }
        return context;
    }

    /// Loads an already-persisted native snapshot or requests queue work without waiting for decompilation.
    /// @param function Current function snapshot whose native artifact is required for snapshot analysis.
    /// @return Restored native evidence or a pending/queue/publication/schema diagnostic.
    [[nodiscard]] core::Result<core::Decompilation>
    durable_decompilation(const core::FunctionSnapshot& function) const {
        if (!context_.facade)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Snapshot generation requires an open project"));
        const auto artifact = context_.facade->durable_artifact(function.key.entity.value());
        if (!artifact)
            return std::unexpected(artifact.error());
        if (!artifact->has_value()) {
            // Snapshot RPCs can initiate native work, but they must return control to the backend while the durable
            // worker performs it; callers can retry after the task publishes its artifact.
            const std::vector<std::string> function_ids{function.key.entity.value()};
            const auto queued = context_.facade->enqueue_decompilation_refresh({}, function_ids, false, 0);
            if (!queued)
                return std::unexpected(queued.error());
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "The function snapshot is queued for asynchronous decompilation",
                "Retry snapshot generation after the function task completes."));
        }
        try {
            const auto envelope = JsonValue::parse(artifact->value().artifact_json);
            return generated_source::GeneratedFunctionArtifactBuilder::restore_from_durable(function, envelope);
        } catch (const std::exception& error) {
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "Durable native snapshot provenance is malformed", error.what()));
        }
    }

    /// Attaches completed High-Pcode graphs for known same-image callees that occur in the selected function body.
    /// @param context Mutable target schema context whose known callees will receive graph provenance when available.
    /// @param target Selected function metadata used to resolve the analyzed address space.
    /// @param decompilation Selected function graph used to restrict work to actual direct CALL targets.
    /// @param query Immutable project view used to resolve a callee entry to its current function identity.
    /// @return Number of callees whose complete graphs were attached; unresolved callees retain ABI-only schemas.
    /// @sideeffects Requests durable queue work for callees and records bounded telemetry for fallback cases.
    [[nodiscard]] core::Result<std::size_t> attach_snapshot_callee_decompilations(
        test_snapshots::HighPcodeSnapshotContext& context, const snapshot_facts::SnapshotTargetFacts& target,
        const core::Decompilation& decompilation,
        const std::shared_ptr<const core::contracts::IProjectQuery>& query) const {
        telemetry::Span span{"rpc.trace_test_snapshot.callee_decompilation", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "rpc"};
        std::unordered_set<std::uint64_t> direct_targets;
        for (const auto& operation : decompilation.pcode_provenance) {
            if (operation.opcode_value != std::to_underlying(core::PcodeOpcode::call) &&
                operation.opcode_value != std::to_underlying(core::PcodeOpcode::call_ind))
                continue;
            if (operation.call_target_address) {
                direct_targets.insert(*operation.call_target_address);
            } else if (!operation.input_varnodes.empty()) {
                const auto target_value = std::ranges::find(decompilation.varnode_provenance,
                                                            operation.input_varnodes.front(),
                                                            &core::DecompilationVarnodeProvenance::create_index);
                if (target_value != decompilation.varnode_provenance.end() && target_value->space == "const")
                    direct_targets.insert(target_value->offset);
            }
        }
        std::size_t attached{};
        std::vector<std::string> queued_callee_ids;
        for (auto& callee : context.callees) {
            if (!direct_targets.contains(callee.pcode_target_address) ||
                callee.identity.module != context.module || callee.pcode_target_address == target.function.key.entry.offset)
                continue;
            auto entry_offset = callee.pcode_target_address;
            if (entry_offset < context_.preferred_image_base &&
                entry_offset <= std::numeric_limits<std::uint64_t>::max() - context_.preferred_image_base)
                entry_offset += context_.preferred_image_base;
            const core::Address entry{target.function.key.entry.space, entry_offset};
            const auto function = query->function_at(entry);
            if (!function || function->key == target.function.key)
                continue;
            auto graph = durable_decompilation(*function);
            if (!graph) {
                if (graph.error().message == "The function snapshot is queued for asynchronous decompilation") {
                    queued_callee_ids.push_back(function->key.entity.value());
                    continue;
                }
                telemetry::log(telemetry::Severity::warning, "rpc",
                               "Snapshot callee graph is unavailable; retaining its ABI-only schema",
                               std::array{telemetry::Field{"recode.snapshot.callee_rva",
                                                           static_cast<std::int64_t>(callee.identity.relative_address.value_or(0U))},
                                          telemetry::Field{"recode.snapshot.failure_stage",
                                                           std::string{"durable_artifact"}}});
                continue;
            }
            if (graph->status != core::DecompilationStatus::complete || graph->pcode_provenance.empty()) {
                telemetry::log(telemetry::Severity::warning, "rpc",
                               "Snapshot callee graph is unavailable; retaining its ABI-only schema",
                               std::array{telemetry::Field{"recode.snapshot.callee_rva",
                                                           static_cast<std::int64_t>(callee.identity.relative_address.value_or(0U))},
                                          telemetry::Field{"recode.snapshot.failure_stage",
                                                           std::string{"decompile_incomplete"}}});
                continue;
            }
            callee.decompilation = std::make_shared<const core::Decompilation>(std::move(*graph));
            ++attached;
        }
        if (!queued_callee_ids.empty()) {
            std::ranges::sort(queued_callee_ids);
            queued_callee_ids.erase(std::unique(queued_callee_ids.begin(), queued_callee_ids.end()),
                                    queued_callee_ids.end());
            std::string queued_ids;
            for (const auto& function_id : queued_callee_ids) {
                if (!queued_ids.empty())
                    queued_ids += ", ";
                queued_ids += function_id;
            }
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "Snapshot callee graph is queued for asynchronous decompilation: " + queued_ids,
                "Retry snapshot generation after all listed function tasks complete."));
        }
        span.attribute("recode.test_snapshot.callee_decompiled_count", static_cast<std::int64_t>(attached));
        span.result(attached == 0U ? "abi_only" : "graphs_attached");
        return attached;
    }

    /// Builds bounded ABI candidates for same-image callbacks captured in one target invocation's function-pointer
    /// arguments. These candidates let High-Pcode bind CALLIND sites back to the exact callback parameter.
    /// @param target Function whose portable argument bindings were recorded.
    /// @param invocation Trace-derived target invocation containing normalized callback identities.
    /// @param query Pinned indexed project view used for one callback entry and its prototype.
    /// @return Supported callback candidates keyed by their target-function argument ordinal.
    [[nodiscard]] std::vector<snapshot_facts::SnapshotCallTargetFacts> snapshot_callback_call_targets(
        const snapshot_facts::SnapshotTargetFacts& target, const core::SchemaFunctionSnapshot& invocation,
        const std::shared_ptr<const core::contracts::IProjectQuery>& query) const {
        constexpr std::size_t maximum_callback_parameters{64U};
        std::vector<snapshot_facts::SnapshotCallTargetFacts> callbacks;
        const auto signature = target.function.signature;
        if (!signature || !query)
            return callbacks;
        std::size_t typed_function_references{};
        std::size_t same_module_references{};
        std::size_t indexed_functions{};
        std::size_t recovered_signatures{};
        std::size_t supported_abis{};
        const auto count = std::min({invocation.arguments.size(), signature->parameters.size(),
                                     target.parameter_types.size(), maximum_callback_parameters});
        callbacks.reserve(count);
        for (std::size_t index = 0U; index < count; ++index) {
            const auto& argument = invocation.arguments[index];
            // Some PDB catalogs represent a function-pointer typedef as an opaque named node instead of a
            // pointer-to-function descriptor. The trace's typed function_reference plus High-Pcode CALLIND
            // parameter provenance is stronger evidence than that lossy pointee classification.
            if (argument.value.kind != core::SchemaSnapshotValueKind::function_reference ||
                !argument.value.function.relative_address)
                continue;
            ++typed_function_references;
            if (argument.value.function.module != target.identity.module)
                continue;
            ++same_module_references;
            const auto relative_entry = *argument.value.function.relative_address;
            if (relative_entry > std::numeric_limits<std::uint64_t>::max() - context_.preferred_image_base)
                continue;
            const core::Address callback_entry{target.function.key.entry.space,
                                               context_.preferred_image_base + relative_entry};
            const auto callback_function = query->function_at(callback_entry);
            if (!callback_function)
                continue;
            ++indexed_functions;
            auto callback_signature = context_.recoverable_function_signature(*callback_function);
            if (!callback_signature && callback_function->signature)
                callback_signature = callback_function->signature;
            if (!callback_signature)
                continue;
            ++recovered_signatures;

            std::vector<snapshot_facts::SnapshotAbiTypeFacts> parameter_types;
            parameter_types.reserve(callback_signature->parameters.size());
            bool supported = true;
            for (const auto& parameter : callback_signature->parameters) {
                auto parameter_abi = snapshot_abi_type(query, parameter.type.value());
                const auto facts = snapshot_schema_facts(parameter.type.value(), parameter_abi,
                                                         static_cast<std::uint8_t>(target.pointer_width / 8U));
                if (facts.width == 0U || facts.width > 64U || facts.type_id.empty()) {
                    supported = false;
                    break;
                }
                parameter_types.push_back(std::move(parameter_abi));
            }
            if (!supported)
                continue;
            ++supported_abis;
            auto return_type = snapshot_abi_type(query, callback_signature->return_type.value());
            callbacks.push_back(snapshot_facts::SnapshotCallTargetFacts{
                .identity = {argument.value.function.module, relative_entry},
                .signature = *callback_signature,
                .parameter_types = std::move(parameter_types),
                .return_type = std::move(return_type),
                // Invocation argument bindings are constructed in target ABI order. Use this stable positional
                // ordinal rather than optional recorder metadata, which can describe a nested binding instead.
                .call_target_parameter_index = static_cast<std::uint32_t>(index),
            });
        }
        if (typed_function_references != 0U && callbacks.empty())
            telemetry::log(telemetry::Severity::warning, "rpc", "Traced callback was not admitted to snapshot schema",
                           std::array{telemetry::Field{"recode.snapshot.callback_typed_references",
                                                       static_cast<std::int64_t>(typed_function_references)},
                                      telemetry::Field{"recode.snapshot.callback_same_module_references",
                                                       static_cast<std::int64_t>(same_module_references)},
                                      telemetry::Field{"recode.snapshot.callback_indexed_functions",
                                                       static_cast<std::int64_t>(indexed_functions)},
                                      telemetry::Field{"recode.snapshot.callback_recovered_signatures",
                                                       static_cast<std::int64_t>(recovered_signatures)},
                                      telemetry::Field{"recode.snapshot.callback_supported_abis",
                                                       static_cast<std::int64_t>(supported_abis)}});
        return callbacks;
    }

    /// Prepares automatic capture routes from the function's completed High-Pcode graph.
    /// @param target Generated-test target supplying function, ABI, and known callee identities.
    /// @param query Immutable project view used while preparing data and callee schemas.
    /// @return Fully typed recording request ready for the debugger-independent snapshot service.
    /// @errors Returns queue, decompilation, schema-generation, or unsupported-target diagnostics.
    [[nodiscard]] core::Result<core::SnapshotRecordingRequest>
    prepare_high_pcode_snapshot_request(const snapshot_facts::SnapshotTargetFacts& target,
                                        const std::shared_ptr<const core::contracts::IProjectQuery>& query,
                                        SnapshotPdbCatalog& pdb_catalog,
                                        std::span<const snapshot_facts::SnapshotCallTargetFacts> additional_call_targets = {}) const {
        auto decompiled = durable_decompilation(target.function);
        if (!decompiled)
            return std::unexpected(decompiled.error());

        test_snapshots::HighPcodeSnapshotService snapshot_service;
        auto context = high_pcode_snapshot_context(target, *decompiled, query, telemetry::current_operation_id(),
                                                   pdb_catalog, additional_call_targets);
        if (!context)
            return std::unexpected(context.error());
        const auto attached = attach_snapshot_callee_decompilations(*context, target, *decompiled, query);
        if (!attached)
            return std::unexpected(attached.error());
        return snapshot_service.prepare(*decompiled, std::move(*context));
    }

    /// Reads and validates one user-selected schema file inside the target's own schema directory.
    /// @param target Generated-test target whose identity and ABI constrain the custom schema.
    /// @param filename Direct-child `.json` filename selected through the VS Code schema menu.
    /// @return Parsed request with the current RPC operation ID attached.
    /// @errors Returns invalid_argument for unsafe paths, malformed schemas, or target/ABI mismatches; I/O errors are
    /// returned when the selected file cannot be read safely.
    [[nodiscard]] core::Result<core::SnapshotRecordingRequest>
    read_custom_snapshot_schema(const snapshot_facts::SnapshotTargetFacts& target,
                                std::string_view filename) const {
        if (filename.empty() || filename.size() > 255U || filename == "." || filename == ".." ||
            filename.find_first_of("/\\:") != std::string_view::npos || !filename.ends_with(".json"))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Custom snapshot schema must be a direct-child JSON filename.",
                "Choose a schema from this function's build/tests/snapshots/schemas folder."));

        const auto schema_directory = target.snapshot_directory / "schemas";
        const auto schema_path = schema_directory / std::filesystem::path{filename};
        std::error_code error;
        const auto directory_status = std::filesystem::symlink_status(schema_directory, error);
        if (error || std::filesystem::is_symlink(directory_status) ||
            !std::filesystem::is_directory(directory_status))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "The selected function's snapshot schema directory is unavailable or unsafe.",
                "Create a regular build/tests/snapshots/schemas directory and retry."));
        const auto file_status = std::filesystem::symlink_status(schema_path, error);
        if (error || std::filesystem::is_symlink(file_status) || !std::filesystem::is_regular_file(file_status))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "The selected custom snapshot schema is not a regular file.",
                "Select an existing JSON schema directly inside build/tests/snapshots/schemas."));
        const auto canonical_directory = std::filesystem::canonical(schema_directory, error);
        if (error)
            return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                     "Unable to resolve the custom snapshot schema directory."));
        const auto canonical_file = std::filesystem::canonical(schema_path, error);
        if (error || canonical_file.parent_path() != canonical_directory)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "The selected custom snapshot schema resolves outside its schema directory."));
        const auto size = std::filesystem::file_size(canonical_file, error);
        if (error || size > 4U * 1024U * 1024U)
            return std::unexpected(core::Error::make(
                error ? core::DiagnosticCode::io_failure : core::DiagnosticCode::invalid_argument,
                "The selected custom snapshot schema is unreadable or exceeds the 4 MiB limit."));
        std::ifstream input{canonical_file, std::ios::binary};
        if (!input.is_open())
            return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                     "Unable to open the selected custom snapshot schema."));
        const std::string contents{std::istreambuf_iterator<char>{input}, std::istreambuf_iterator<char>{}};
        if (input.bad())
            return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                     "Unable to read the complete custom snapshot schema."));

        auto parsed = test_snapshots::parse_snapshot_recording_schema(contents);
        if (!parsed)
            return std::unexpected(parsed.error());
        const auto same_module = std::ranges::equal(
            parsed->target.module, target.identity.module, [](char left, char right) {
                return std::tolower(static_cast<unsigned char>(left)) ==
                       std::tolower(static_cast<unsigned char>(right));
            });
        if (parsed->target_key != target.function.key.entity.value() || !same_module ||
            !parsed->target.symbol.empty() || parsed->target.relative_address != target.identity.relative_entry ||
            parsed->abi.architecture != target.architecture ||
            parsed->abi.pointer_bytes != target.pointer_width / 8U ||
            parsed->abi.byte_order != core::debugger::ByteOrder::little ||
            parsed->abi.calling_convention != target.calling_convention ||
            parsed->abi.stack_pointer_register != "rsp")
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_mismatch,
                "The selected snapshot schema targets a different function or ABI.",
                "Use a schema generated for this function, or update its target identity and Windows x64 ABI fields."));
        parsed->operation_id = telemetry::current_operation_id();
        return std::move(*parsed);
    }

    /// Writes a snapshot and a relative link to its generated or user-selected schema. Generated schemas use a stable
    /// content address beneath `schemas/`, so repeat recordings reuse the same exact document.
    /// @param directory Canonical generated function snapshot directory validated by the target builder.
    /// @param operation_id Current operation identity used to avoid clobbering prior snapshots.
    /// @param ordinal One-based invocation order within this target and trace operation.
    /// @param request Prepared request whose routes explain the snapshot's memory/global identities.
    /// @param snapshot Validated portable invocation timeline returned by the recorder.
    /// @param custom_schema_filename Existing user schema selected from the target's `schemas` directory, if any.
    /// @return Relative snapshot filename suitable for the frontend response.
    /// @errors Returns serialization or I/O failure; a failed second commit removes the first artifact.
    [[nodiscard]] static core::Result<std::filesystem::path>
    write_schema_snapshot(const std::filesystem::path& directory, std::string_view operation_id,
                          std::uint64_t ordinal, const core::SnapshotRecordingRequest& request,
                          const core::SchemaFunctionSnapshot& snapshot,
                          std::optional<std::string_view> custom_schema_filename = std::nullopt) {
        std::string safe_operation;
        safe_operation.reserve(std::min<std::size_t>(operation_id.size(), 64U));
        for (const unsigned char character : operation_id) {
            if (safe_operation.size() == 64U)
                break;
            safe_operation.push_back(std::isalnum(character) || character == '_' || character == '-'
                                         ? static_cast<char>(character)
                                         : '_');
        }
        if (safe_operation.empty())
            safe_operation = "snapshot";
        auto filename = std::filesystem::path{
            std::format("snapshot-{}-{:06}.json", safe_operation, ordinal)};
        auto destination = directory / filename;
        const auto schema_directory = directory / "schemas";
        std::error_code error;
        std::filesystem::create_directories(schema_directory, error);
        if (error)
            return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                     "Unable to create the snapshot schema directory."));
        const auto schema_directory_status = std::filesystem::symlink_status(schema_directory, error);
        if (error || std::filesystem::is_symlink(schema_directory_status) ||
            !std::filesystem::is_directory(schema_directory_status))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "The snapshot schema directory must be a regular directory."));

        std::optional<std::string> serialized_schema;
        std::filesystem::path schema_filename;
        if (custom_schema_filename) {
            if (custom_schema_filename->empty() || custom_schema_filename->size() > 255U ||
                custom_schema_filename->find_first_of("/\\:") != std::string_view::npos ||
                !custom_schema_filename->ends_with(".json"))
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Custom snapshot schema reference is not a safe JSON filename."));
            schema_filename = std::filesystem::path{*custom_schema_filename};
        } else {
            const auto encoded_schema = test_snapshots::serialize_snapshot_recording_schema(request);
            if (!encoded_schema)
                return std::unexpected(encoded_schema.error());
            serialized_schema = *encoded_schema;
            // Addressing by canonical content makes identical automatic analyses reuse one immutable file.
            std::uint64_t schema_hash = 14695981039346656037ULL;
            for (const unsigned char byte : *serialized_schema) {
                schema_hash ^= byte;
                schema_hash *= 1099511628211ULL;
            }
            schema_filename = std::filesystem::path{
                std::format("recording-schema-{:016x}.schema.json", schema_hash)};
        }
        const auto schema_destination = schema_directory / schema_filename;
        auto schema_temporary = schema_destination;
        schema_temporary += ".tmp";
        const auto schema_reference = (std::filesystem::path{"schemas"} / schema_filename).generic_string();
        const auto serialized_snapshot = test_snapshots::serialize_schema_function_snapshot(
            snapshot, schema_reference);
        if (!serialized_snapshot)
            return std::unexpected(serialized_snapshot.error());

        bool snapshot_exists = std::filesystem::exists(destination, error);
        if (error)
            return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                     "Unable to check whether the snapshot artifact already exists."));
        if (snapshot_exists) {
            // Some direct in-process callers reuse the surrounding operation ID across tests. Keep the natural
            // operation/ordinal name when unique, then add a process-unique suffix without deleting prior records.
            static std::atomic_uint64_t collision_sequence{};
            for (std::uint32_t attempt = 0U; snapshot_exists && attempt < 1024U; ++attempt) {
                const auto suffix = collision_sequence.fetch_add(1U, std::memory_order_relaxed) + 1U;
                filename = std::filesystem::path{
                    std::format("snapshot-{}-{:06}-{:08}.json", safe_operation, ordinal, suffix)};
                destination = directory / filename;
                error.clear();
                snapshot_exists = std::filesystem::exists(destination, error);
                if (error)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::io_failure,
                        "Unable to check a collision-safe snapshot artifact name."));
            }
            if (snapshot_exists)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_unavailable,
                    "Could not allocate a unique snapshot filename after repeated operation ID collisions."));
        }
        const bool schema_exists = std::filesystem::exists(schema_destination, error);
        if (error)
            return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                     "Unable to check whether the schema artifact already exists."));
        if (custom_schema_filename && !schema_exists)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "The selected custom snapshot schema disappeared before commit."));
        if (schema_exists) {
            const auto schema_status = std::filesystem::symlink_status(schema_destination, error);
            if (error || std::filesystem::is_symlink(schema_status) ||
                !std::filesystem::is_regular_file(schema_status))
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "The snapshot schema artifact must be a regular file."));
        }
        if (schema_exists && serialized_schema) {
            std::ifstream existing_schema{schema_destination, std::ios::binary};
            const std::string existing_contents{std::istreambuf_iterator<char>{existing_schema},
                                                std::istreambuf_iterator<char>{}};
            if (!existing_schema.good() && !existing_schema.eof())
                return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                         "Unable to read the existing snapshot schema artifact."));
            if (existing_contents != *serialized_schema)
                return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                         "A snapshot schema artifact with a different body already exists."));
        }

        // Build both complete temporary files before publishing either name so readers never discover partial JSON.
        auto temporary = destination;
        temporary += ".tmp";
        const auto write_temporary = [](const std::filesystem::path& path,
                                        std::string_view contents) -> core::Result<void> {
            std::ofstream output{path, std::ios::binary | std::ios::trunc};
            if (!output.is_open())
                return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                         "Unable to create a temporary snapshot artifact file."));
            output.write(contents.data(), static_cast<std::streamsize>(contents.size()));
            output.flush();
            if (!output.good()) {
                output.close();
                std::error_code cleanup_error;
                std::filesystem::remove(path, cleanup_error);
                return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                         "Unable to write a complete snapshot artifact file."));
            }
            return {};
        };
        if (!schema_exists && serialized_schema) {
            const auto schema_written = write_temporary(schema_temporary, *serialized_schema);
            if (!schema_written)
                return std::unexpected(schema_written.error());
        }
        const auto snapshot_written = write_temporary(temporary, *serialized_snapshot);
        if (!snapshot_written) {
            if (!schema_exists)
                std::filesystem::remove(schema_temporary, error);
            return std::unexpected(snapshot_written.error());
        }

        if (!schema_exists && serialized_schema) {
            std::filesystem::rename(schema_temporary, schema_destination, error);
            if (error) {
                std::filesystem::remove(temporary, error);
                std::filesystem::remove(schema_temporary, error);
                return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                         "Unable to commit the complete snapshot schema artifact."));
            }
        }
        std::filesystem::rename(temporary, destination, error);
        if (error) {
            std::filesystem::remove(temporary, error);
            return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                     "Unable to commit the complete snapshot record artifact."));
        }
        return filename;
    }

    /// Creates snapshots by decompiling each selected function, preparing its High-Pcode schemas, and recording through
    /// a Windows TTD replay session.
    /// @param method RPC operation selecting one function or every function with an existing generated test project.
    /// @param params Project-owned trace path, optional function identity, and bounded invocation limit.
    /// @return Aggregate counts and stable per-function outcomes consumed by the existing frontend command.
    /// @throws RpcError When the project, trace, test project, or request parameters are invalid.
    [[nodiscard]] JsonValue schema_trace_test_snapshot_rpc(std::string_view method, const JsonValue& params) {
        if (method != "traceTestSnapshot/create" && method != "traceTestSnapshot/createAll")
            throw RpcError{-32601, "Unknown function snapshot method: " + std::string(method)};
        if (!context_.facade)
            throw RpcError{-32001, "No project is open."};
        telemetry::Span span{"rpc.trace_test_snapshot", telemetry::current_operation_id(), telemetry::SpanKind::server,
                             "rpc"};
        const auto started = std::chrono::steady_clock::now();
        const auto trace = context_.validated_snapshot_trace(required_string(params, "tracePath"));
        std::uint64_t invocation_limit{};
        if (const auto* limit = params.find("limit"); limit != nullptr) {
            if (!std::holds_alternative<std::int64_t>(limit->storage()) || limit->integer() < 0 ||
                limit->integer() > 100000)
                throw RpcError{-32602, "Snapshot invocation limit must be an integer from 0 through 100000."};
            invocation_limit = static_cast<std::uint64_t>(limit->integer());
        }
        std::optional<std::string> custom_schema_file;
        if (const auto* schema_file = params.find("schemaFile"); schema_file != nullptr) {
            if (method != "traceTestSnapshot/create" || params.find("functionIds") != nullptr ||
                !schema_file->is_string())
                throw RpcError{-32602, "schemaFile requires one functionId on traceTestSnapshot/create."};
            custom_schema_file = schema_file->string();
            if (custom_schema_file->empty() || custom_schema_file->size() > 255U ||
                custom_schema_file->find_first_of("/\\:") != std::string::npos ||
                !custom_schema_file->ends_with(".json"))
                throw RpcError{-32602,
                               "schemaFile must be a direct-child JSON filename in the selected function's schemas folder."};
        }
        span.attribute("recode.trace_test_snapshot.schema_mode", custom_schema_file ? "custom" : "high_pcode");
        const auto query = context_.facade->query();
        // All selected targets belong to the same analyzed image. Keep one checked PE/PDB parse for this request;
        // the catalog's two optional objects are released automatically when the RPC returns.
        SnapshotPdbCatalog pdb_catalog{std::filesystem::path{context_.binary_path}, context_.preferred_image_base};
        std::vector<const core::FunctionSnapshot*> functions;
        if (method == "traceTestSnapshot/create") {
            if (const auto* function_ids = params.find("functionIds"); function_ids != nullptr) {
                if (!function_ids->is_array() || function_ids->array().empty() || params.find("functionId") != nullptr)
                    throw RpcError{-32602,
                                   "Snapshot create requires either one functionId or a non-empty functionIds array."};
                std::set<std::string, std::less<>> unique_ids;
                functions.reserve(function_ids->array().size());
                for (const auto& function_id : function_ids->array()) {
                    if (!function_id.is_string() || function_id.string().empty() ||
                        !unique_ids.insert(function_id.string()).second)
                        throw RpcError{-32602, "Snapshot functionIds must contain unique non-empty strings."};
                    functions.push_back(std::addressof(context_.find_function(function_id.string())));
                }
            } else {
                functions.push_back(std::addressof(context_.find_function(required_string(params, "functionId"))));
            }
        } else {
            functions.reserve(context_.functions.size());
            for (const auto& function : context_.functions)
                functions.push_back(std::addressof(function));
        }

        JsonValue::Array targets;
        std::size_t targets_with_tests{};
        std::size_t targets_created{};
        std::size_t invocations_scanned{};
        std::size_t snapshots_created{};
        std::size_t invocations_unsupported{};
        std::size_t target_failures{};
        std::shared_ptr<core::contracts::IReplayDebugger> snapshot_debugger;
        std::shared_ptr<core::contracts::IReplayDebugSession> replay_session;
        std::optional<core::replay::Position> first_trace_position;
        std::size_t replay_trace_open_count{};
        std::size_t replay_trace_reset_count{};
        const auto maximum_invocations = invocation_limit == 0U ? 100000U : invocation_limit;
        // One request can contain many selected functions over the same immutable trace. Reuse one TTD engine and
        // return its cursor to the first trace position between targets instead of reopening the trace per target.
        const auto position_replay_for_target = [&]() -> core::Result<void> {
            if (!replay_session) {
                telemetry::Span open_span{"rpc.trace_test_snapshot.replay_open", telemetry::current_operation_id(),
                                          telemetry::SpanKind::internal, "rpc"};
                const auto debugger = win_ttd::create_win_ttd();
                if (!debugger) {
                    open_span.fail(debugger.error(), "create_replay_debugger");
                    return std::unexpected(debugger.error());
                }
                snapshot_debugger = *debugger;
                auto created = snapshot_debugger->create_session();
                if (!created) {
                    open_span.fail(created.error(), "create_replay_session");
                    snapshot_debugger.reset();
                    return std::unexpected(created.error());
                }
                replay_session = *created;
                auto opened = replay_session->open_trace(trace);
                if (!opened) {
                    open_span.fail(opened.error(), "open_trace");
                    replay_session.reset();
                    snapshot_debugger.reset();
                    return std::unexpected(opened.error());
                }
                ++replay_trace_open_count;
                auto first_position = replay_session->position();
                if (!first_position) {
                    open_span.fail(first_position.error(), "read_first_trace_position");
                    replay_session.reset();
                    snapshot_debugger.reset();
                    return std::unexpected(first_position.error());
                }
                first_trace_position = *first_position;
                open_span.result("trace_opened");
                return {};
            }

            telemetry::Span reset_span{"rpc.trace_test_snapshot.replay_reset", telemetry::current_operation_id(),
                                       telemetry::SpanKind::internal, "rpc"};
            if (!first_trace_position) {
                const auto error = core::Error::make(core::DiagnosticCode::resource_mismatch,
                                                     "TTD replay session has no captured first trace position.");
                reset_span.fail(error, "validate_first_trace_position");
                return std::unexpected(error);
            }
            const auto seek = replay_session->seek(*first_trace_position);
            if (!seek) {
                reset_span.fail(seek.error(), "seek_first_trace_position");
                return std::unexpected(seek.error());
            }
            const auto active_threads = replay_session->threads();
            if (!active_threads) {
                reset_span.fail(active_threads.error(), "enumerate_initial_threads");
                return std::unexpected(active_threads.error());
            }
            if (active_threads->empty()) {
                const auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "TTD trace has no active thread at its first position.");
                reset_span.fail(error, "validate_initial_threads");
                return std::unexpected(error);
            }
            const auto selected_thread = std::ranges::find_if(
                *active_threads, [](const auto& thread) { return thread.current; });
            const auto& initial_thread = selected_thread == active_threads->end() ? active_threads->front()
                                                                                   : *selected_thread;
            const auto selected = replay_session->select_thread(initial_thread.id);
            if (!selected) {
                reset_span.fail(selected.error(), "select_initial_thread");
                return std::unexpected(selected.error());
            }
            ++replay_trace_reset_count;
            reset_span.result("trace_rewound");
            return {};
        };
        for (const auto* function : functions) {
            // Single-target capture owns its output directory and does not require an SDK-generated test adapter; bulk
            // creation stays scoped to functions whose test output tree was already selected by the caller.
            std::shared_ptr<const core::contracts::IProjectQuery> target_query;
            auto target = trace_test_snapshot_target(*function, query, pdb_catalog,
                                                     method == "traceTestSnapshot/create", target_query);
            if (!target) {
                if (method == "traceTestSnapshot/create")
                    throw RpcError{-32602, "Create tests for this editable function before generating snapshots."};
                continue;
            }
            ++targets_with_tests;
            JsonValue::Array diagnostics;
            std::vector<std::filesystem::path> snapshot_files;
            std::size_t target_invocations{};
            std::size_t target_snapshots{};
            std::string status{"no_invocations"};
            const auto append_error = [&](const core::Error& error) {
                diagnostics.push_back(object({{"code", static_cast<std::int64_t>(error.code)},
                                              {"message", error.message},
                                              {"remediation", error.remediation}}));
            };

            test_snapshots::HighPcodeSnapshotService snapshot_service;
            // Custom files already contain the complete prepared route graph, so only the automatic choice invokes
            // decompilation and High-Pcode schema derivation on this recording request.
            auto prepared = custom_schema_file ? read_custom_snapshot_schema(*target, *custom_schema_file)
                                               : prepare_high_pcode_snapshot_request(*target, target_query, pdb_catalog);
            // Snapshot type reads finish with schema preparation; release the read transaction before a potentially
            // long TTD replay so the immutable analysis view cannot retain old SQLite WAL pages.
            target_query.reset();
            if (!prepared) {
                append_error(prepared.error());
                status = prepared.error().code == core::DiagnosticCode::unsupported ? "unsupported" : "failed";
            } else {
                prepared->operation_id = telemetry::current_operation_id();
                const auto positioned = position_replay_for_target();
                if (!positioned) {
                    append_error(positioned.error());
                    status = "failed";
                } else {
                    // Resolve the selected analyzed function's RVA through the provider because trace-time module
                    // bases can differ from the preferred addresses stored in the project model.
                    const auto runtime_entry = resolve_snapshot_runtime_entry(
                        *replay_session, target->identity.module, context_.project_name,
                        target->identity.relative_entry);
                    if (!runtime_entry) {
                        append_error(runtime_entry.error());
                        status = "failed";
                    } else {
                        // The TTD image can retain its source basename while migration stages the same PE as
                        // migration-primary.exe. Bind every same-image selector to the module proven to own this
                        // resolved runtime entry before the recorder binds schema roots.
                        const auto loaded_modules = replay_session->modules();
                        if (loaded_modules) {
                            const auto trace_module = std::ranges::find_if(*loaded_modules, [&](const auto& module) {
                                return module.base.space == runtime_entry->space &&
                                       runtime_entry->offset >= module.base.offset &&
                                       runtime_entry->offset - module.base.offset < module.size;
                            });
                            if (trace_module != loaded_modules->end())
                                bind_snapshot_module_alias(*prepared, target->identity.module, trace_module->name);
                        }
                        const auto& entry = *runtime_entry;
                        for (std::uint64_t ordinal = 1U; ordinal <= maximum_invocations; ++ordinal) {
                            const auto current_ip = replay_session->instruction_pointer();
                            if (!current_ip) {
                                append_error(current_ip.error());
                                status = "failed";
                                break;
                            }
                            if (*current_ip != entry) {
                                const std::array breakpoint{entry};
                                const auto stop = replay_session->continue_to_breakpoint(breakpoint, true);
                                if (!stop) {
                                    append_error(stop.error());
                                    status = "failed";
                                    break;
                                }
                                if (stop->reason == core::replay::StopReason::boundary)
                                    break;
                                if (stop->reason != core::replay::StopReason::watchpoint) {
                                    append_error(core::Error::make(
                                        core::DiagnosticCode::resource_mismatch,
                                        "TTD stopped before the selected function entry."));
                                    status = "failed";
                                    break;
                                }
                            }
                            auto active_threads = replay_session->threads();
                            if (!active_threads) {
                                append_error(active_threads.error());
                                status = "failed";
                                break;
                            }
                            const auto target_thread = std::ranges::find_if(
                                *active_threads, [&](const auto& thread) { return thread.instruction_pointer == entry; });
                            if (target_thread == active_threads->end())
                                continue;
                            const auto selected = replay_session->select_thread(target_thread->id);
                            if (!selected) {
                                append_error(selected.error());
                                status = "failed";
                                break;
                            }
                            ++target_invocations;
                            ++invocations_scanned;
                            const auto invocation_position = replay_session->position();
                            if (!invocation_position) {
                                append_error(invocation_position.error());
                                status = "failed";
                                break;
                            }
                            auto captured = snapshot_service.record(*replay_session, *prepared);
                            if (!captured) {
                                append_error(captured.error());
                                status = captured.error().code == core::DiagnosticCode::unsupported ? "unsupported"
                                                                                                    : "failed";
                                break;
                            }
                            if (!custom_schema_file) {
                                target_query = query->pinned_snapshot();
                                if (!target_query) {
                                    append_error(core::Error::make(
                                        core::DiagnosticCode::resource_unavailable,
                                        "The project query could not pin a revision to resolve a traced callback."));
                                    status = "failed";
                                    break;
                                }
                                const auto callbacks = snapshot_callback_call_targets(*target, *captured, target_query);
                                if (!callbacks.empty()) {
                                    auto callback_prepared = prepare_high_pcode_snapshot_request(
                                        *target, target_query, pdb_catalog, callbacks);
                                    target_query.reset();
                                    if (!callback_prepared) {
                                        append_error(callback_prepared.error());
                                        status = callback_prepared.error().code == core::DiagnosticCode::unsupported
                                                     ? "unsupported"
                                                     : "failed";
                                        break;
                                    }
                                    const auto mock_site_count = [](const auto& request) {
                                        return std::ranges::count_if(request.call_sites, [](const auto& site) {
                                            return site.mode == core::SnapshotCallMode::mock;
                                        });
                                    };
                                    if (mock_site_count(*callback_prepared) > mock_site_count(*prepared)) {
                                        callback_prepared->operation_id = telemetry::current_operation_id();
                                        const auto rewound = replay_session->seek(*invocation_position);
                                        if (!rewound) {
                                            append_error(rewound.error());
                                            status = "failed";
                                            break;
                                        }
                                        const auto reselected = replay_session->select_thread(target_thread->id);
                                        if (!reselected) {
                                            append_error(reselected.error());
                                            status = "failed";
                                            break;
                                        }
                                        auto callback_capture = snapshot_service.record(*replay_session,
                                                                                        *callback_prepared);
                                        if (!callback_capture) {
                                            append_error(callback_capture.error());
                                            status = callback_capture.error().code ==
                                                             core::DiagnosticCode::unsupported
                                                         ? "unsupported"
                                                         : "failed";
                                            break;
                                        }
                                        prepared = std::move(callback_prepared);
                                        captured = std::move(callback_capture);
                                    }
                                } else {
                                    target_query.reset();
                                }
                            }
                            const auto file = write_schema_snapshot(
                                target->snapshot_directory, telemetry::current_operation_id().value(), ordinal,
                                *prepared, *captured,
                                custom_schema_file ? std::optional<std::string_view>{*custom_schema_file}
                                                   : std::nullopt);
                            if (!file) {
                                append_error(file.error());
                                status = "failed";
                                break;
                            }
                            snapshot_files.push_back(*file);
                            ++target_snapshots;
                            ++snapshots_created;
                            status = "created";
                        }
                    }
                }
            }
            if (target_snapshots > 0U)
                ++targets_created;
            if (status == "failed")
                ++target_failures;
            if (status == "unsupported")
                ++invocations_unsupported;
            JsonValue::Array snapshot_paths;
            for (const auto& path : snapshot_files)
                snapshot_paths.push_back(path_utf8(path));
            targets.push_back(object({{"functionId", function->key.entity.value()},
                                      {"name", function->name},
                                      {"module", target->identity.module},
                                      {"relativeEntry", std::to_string(target->identity.relative_entry)},
                                      {"status", status},
                                      {"invocationsScanned", static_cast<std::int64_t>(target_invocations)},
                                      {"snapshotsCreated", static_cast<std::int64_t>(target_snapshots)},
                                      {"snapshotFiles", std::move(snapshot_paths)},
                                      {"diagnostics", std::move(diagnostics)}}));
        }

        const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - started);
        span.attribute("recode.trace_test_snapshot.target_count", static_cast<std::int64_t>(targets.size()));
        span.attribute("recode.trace_test_snapshot.invocation_count", static_cast<std::int64_t>(invocations_scanned));
        span.attribute("recode.trace_test_snapshot.created_count", static_cast<std::int64_t>(snapshots_created));
        span.attribute("recode.trace_test_snapshot.unsupported_count",
                       static_cast<std::int64_t>(invocations_unsupported));
        span.attribute("recode.trace_test_snapshot.failed_target_count", static_cast<std::int64_t>(target_failures));
        span.attribute("recode.trace_test_snapshot.pe_load_attempt_count",
                       static_cast<std::int64_t>(pdb_catalog.image_load_attempt_count()));
        span.attribute("recode.trace_test_snapshot.pdb_parse_attempt_count",
                       static_cast<std::int64_t>(pdb_catalog.pdb_parse_attempt_count()));
        span.attribute("recode.trace_test_snapshot.ttd_trace_open_count",
                       static_cast<std::int64_t>(replay_trace_open_count));
        span.attribute("recode.trace_test_snapshot.ttd_trace_reset_count",
                       static_cast<std::int64_t>(replay_trace_reset_count));
        const auto result_category = target_failures > 0U ? "partial_failure"
                                  : invocations_unsupported > 0U ? "unsupported"
                                  : invocations_scanned == 0U ? "no_invocations"
                                  : snapshots_created == 0U ? "no_snapshots"
                                                            : "ok";
        span.result(result_category);
        telemetry::log(target_failures > 0U || invocations_unsupported > 0U ? telemetry::Severity::warning
                                                                           : telemetry::Severity::info,
                       "trace_test_snapshot", "High-Pcode TTD snapshot recording completed",
                       std::array{telemetry::Field{"recode.trace_test_snapshot.result_category",
                                                   std::string{result_category}},
                                  telemetry::Field{"recode.trace_test_snapshot.created_count",
                                                   static_cast<std::int64_t>(snapshots_created)},
                                  telemetry::Field{"recode.trace_test_snapshot.failed_target_count",
                                                   static_cast<std::int64_t>(target_failures)}});
        return object({{"traceFile", path_utf8(trace.filename())},
                       {"targetsScanned", static_cast<std::int64_t>(functions.size())},
                       {"targetsWithTests", static_cast<std::int64_t>(targets_with_tests)},
                       {"targetsProcessed", static_cast<std::int64_t>(targets.size())},
                       {"targetsCreated", static_cast<std::int64_t>(targets_created)},
                       {"invocationsScanned", static_cast<std::int64_t>(invocations_scanned)},
                       {"snapshotsCreated", static_cast<std::int64_t>(snapshots_created)},
                       {"invocationsUnsupported", static_cast<std::int64_t>(invocations_unsupported)},
                       {"targetFailures", static_cast<std::int64_t>(target_failures)},
                       {"elapsedMs", elapsed.count()},
                       {"targets", JsonValue{std::move(targets)}}});
    }

};

} // namespace recode::runtime::rpc::service
