// Module purpose: Converts the decompiler's portable High-Pcode SSA provenance into explicit snapshot schemas and
// delegates the resulting request to the provider-independent recorder. It owns bounded schema inference only; target
// execution, address reads, call pairing, and JSON record validation remain in the existing recorder/provider layers.
export module recode.service.test_snapshots.high_pcode_schema;

import std;
import recode.core;
import recode.core.contracts.debugger;
import recode.core.contracts.test_snapshot_recorder;
import recode.observability.telemetry;
import recode.service.test_snapshots.snapshot_recorder;

export namespace recode::services::test_snapshots {
namespace core = recode::core;
namespace telemetry = recode::observability::telemetry;

/// Describes a value's storage-independent facts required to capture an ABI input or output.
struct SnapshotSchemaValueFacts {
    /// Stable type identity copied into the portable schema; it must be non-empty for captured bindings.
    std::string type_id;
    /// Number of bytes captured for this value at a register or stack boundary.
    std::uint32_t width{};
/// Whether this ABI value is a data pointer that should be normalized to a captured object when one is known.
    bool pointer{};
    /// Whether the ABI value is a floating-point value returned or passed in an XMM register.
    bool floating_point{};
    /// Whether the value is a pointer to an array whose extent is selected from the configured element limit.
    bool pointee_is_array{};
    /// Callee argument ordinal that carries this array's element count, when caller High-Pcode proves the pairing.
    std::optional<std::size_t> pointee_count_parameter_index;
    /// Number of bytes in one pointee element, or zero when the producer does not know its size.
    std::uint32_t pointee_element_width{};
    /// Whether a pointee may be read by the function or callee represented by this fact.
    bool pointee_read{true};
    /// Whether a pointee may be written by the function or callee represented by this fact.
    bool pointee_write{true};
    /// Whether an unknown pointer-sized ABI value should become a stable object or function reference when possible,
    /// while preserving ordinary integer values as bytes.
    bool address_or_bytes{};
    /// Whether this pointer identifies executable code and must become a module-relative function reference.
    bool code_pointer{};
};

/// Maps one decompiler register-space slice to the debugger's portable register spelling.
struct SnapshotSchemaRegisterMapping {
    /// Byte offset of the register in the decompiler register space.
    std::uint64_t storage_offset{};
    /// Portable register name accepted by `IBaseDebugSession::read_register`.
    std::string register_name;
};

/// Describes a callee that can be identified and mocked at a direct or argument-backed indirect High-Pcode call site.
struct HighPcodeSnapshotCallee;

/// Supplies the ABI and module facts that High-Pcode alone cannot encode as a portable recorder request.
struct HighPcodeSnapshotContext {
    /// Request metadata such as target identity, ABI, selected thread, and resource limits; schemas/sites are replaced.
    core::SnapshotRecordingRequest recording;
    /// Loaded executable module basename used to turn analyzed absolute code/data addresses into stable RVAs.
    std::string module;
    /// Runtime-independent image base corresponding to `module` in the decompilation address space.
    std::uint64_t image_base{};
    /// Image extent used to distinguish same-image global addresses from unrelated constants.
    std::uint64_t image_size{};
    /// Ordered target-function parameter facts used to capture entry arguments and identify incoming pointer roots.
    std::vector<SnapshotSchemaValueFacts> parameters;
    /// Result fact used to capture the target's ABI return value at its final RET boundary.
    std::optional<SnapshotSchemaValueFacts> result;
    /// Explicit register aliases; an empty list selects the Windows x64 GPR/XMM mapping.
    std::vector<SnapshotSchemaRegisterMapping> register_mappings;
    /// Canonical names of target formal parameters, used when HighSymbol provenance preserves a parameter name
    /// but the corresponding register pieces are unavailable or were not propagated through SSA.
    std::vector<std::string> parameter_names;
    /// Known callees keyed by a direct CALL target or an identified function-pointer argument.
    std::vector<HighPcodeSnapshotCallee> callees;
};

/// Describes a callee that can be identified and mocked at a direct or argument-backed indirect High-Pcode call site.
struct HighPcodeSnapshotCallee {
    /// Address encoded by the direct call target operand; for an import this may be a resolved IAT thunk address.
    std::uint64_t pcode_target_address{};
    /// Stable identity key shared by all call sites targeting this function.
    std::string callee_key;
    /// Module-qualified local, imported, or forwarded function identity written into the capture request.
    core::SnapshotAddressSelector identity;
    /// Ordered callee ABI parameters captured before the call instruction executes.
    std::vector<SnapshotSchemaValueFacts> parameters;
    /// Optional ABI return fact captured after the exact call activation returns.
    std::optional<SnapshotSchemaValueFacts> result;
    /// Completed callee graph when the runtime already decompiled this known same-image function for effect coverage.
    std::shared_ptr<const core::Decompilation> decompilation;
    /// Caller parameter ordinal supplying this dynamic function pointer; empty for statically addressed calls.
    std::optional<std::size_t> call_target_parameter_index;
};

/// Builds recorder schemas from a completed High-Pcode SSA graph and records the selected function through any provider.
class HighPcodeSnapshotService final {
public:
    /// Constructs a stateless schema builder and provider-independent recorder facade.
    HighPcodeSnapshotService() = default;

    /// Resolves complete target, memory, return, and known-callee schemas from one decompilation result.
    /// @param decompilation Completed graph containing varnode/operation provenance and original instruction lengths.
    /// @param context Stable target/ABI/module facts and optional direct-callee metadata; schema fields are output.
    /// @return Recording request ready for `ITestSnapshotRecorder::record`.
    /// @errors Returns invalid_argument for an incomplete graph/context and unsupported when a LOAD/STORE address
    /// cannot be tied to an entry register, stack slot, or same-image global.
    [[nodiscard]] core::Result<core::SnapshotRecordingRequest>
    prepare(const core::Decompilation& decompilation, HighPcodeSnapshotContext context) const;

    /// Derives schemas and records one invocation against the selected debugger provider.
    /// @param session Debugger session whose execution facet will stop at the supplied target/call/return boundaries.
    /// @param decompilation Completed target High-Pcode SSA graph.
    /// @param context Stable target/ABI/module facts and optional direct-callee metadata.
    /// @return Validated portable invocation record from the provider-independent recorder.
    /// @errors Returns schema-analysis diagnostics, unsupported when the provider lacks execution control, or a
    /// provider/recorder error for address resolution, exact reads, boundaries, cancellation, or limits.
    [[nodiscard]] core::Result<core::SchemaFunctionSnapshot>
    record(core::contracts::IBaseDebugSession& session, const core::Decompilation& decompilation,
           HighPcodeSnapshotContext context) const;

    /// Records one invocation from a request whose schemas were prepared once for repeated trace visits.
    /// @param session Debugger provider currently stopped at the target's first instruction.
    /// @param request Validated target/callee schemas derived from one completed High-Pcode graph.
    /// @return Portable invocation timeline after the provider confirms normal return.
    /// @errors Returns schema validation, provider execution, exact-read, or snapshot integrity diagnostics.
    [[nodiscard]] core::Result<core::SchemaFunctionSnapshot>
    record(core::contracts::IBaseDebugSession& session, const core::SnapshotRecordingRequest& request) const;
};

namespace high_pcode_schema_detail {

/// Compares one operation's native opcode value with the stable core p-code enum.
/// @param operation High-Pcode provenance record emitted by the native decompiler.
/// @param expected Core opcode whose unchanged numeric identity is used across the decompiler boundary.
/// @return True when the operation belongs to the requested opcode, regardless of display spelling.
[[nodiscard]] bool is_opcode(const core::DecompilationPcodeOperationProvenance& operation,
                             core::PcodeOpcode expected) noexcept {
    return operation.opcode_value == std::to_underlying(expected);
}

/// Identifies graph operations whose RAM operands describe control targets rather than data accesses.
/// @param operation High-Pcode operation to classify before direct-global discovery.
/// @return True for branch, call, or return boundaries that must not become memory cells.
[[nodiscard]] bool is_control_flow_operation(const core::DecompilationPcodeOperationProvenance& operation) noexcept {
    return is_opcode(operation, core::PcodeOpcode::branch) || is_opcode(operation, core::PcodeOpcode::cbranch) ||
           is_opcode(operation, core::PcodeOpcode::branch_ind) || is_opcode(operation, core::PcodeOpcode::call) ||
           is_opcode(operation, core::PcodeOpcode::call_ind) || is_opcode(operation, core::PcodeOpcode::return_op);
}

/// Holds the address expression used to resolve a memory operation plus its final cell displacement.
struct AddressRoute {
    /// Register, module symbol, or pointer chain that identifies the containing memory view.
    core::SnapshotAddressExpression base;
    /// Fixed byte displacement from `base`, or the field offset within a dynamic element.
    std::int64_t offset{};
    /// Whether one or more non-constant index operations select repeated elements.
    bool dynamic_index{};
    /// Stride for a dynamic index; one is the conservative byte-array fallback.
    std::uint32_t stride{1U};
    /// SSA value that computes a dynamic index, when High-Pcode retains its definition.
    std::optional<std::uint32_t> dynamic_index_value;
    /// Target parameter ordinal used as a bound by a recognized modulo-index expression.
    std::optional<std::size_t> count_parameter_index;
    /// High-Pcode CALL sequence that first makes this address route available in the ABI result register.
    std::optional<std::uint64_t> after_call_sequence;
};

/// Owns the grouped memory paths discovered in one High-Pcode graph.
using MemoryAccess = std::tuple<AddressRoute, std::uint32_t, bool, bool, std::string>;
using MemoryAccessMap = std::map<std::string, std::vector<MemoryAccess>>;

/// Represents a resolved High-Pcode value as an integer constant or a pointer route.
struct ResolvedValue {
    /// Optional constant bit pattern used for offsets and direct CALL targets.
    std::optional<std::uint64_t> constant;
    /// Optional pointer route used for memory address calculation.
    std::optional<AddressRoute> route;
};

/// Returns a signed interpretation of a constant-sized two's-complement P-code offset.
/// @param value Constant bit pattern used as a byte offset.
/// @param width Source varnode width, capped at the supported 64-bit address size.
/// @return Sign-extended offset or no value when the width cannot be represented.
[[nodiscard]] std::optional<std::int64_t> signed_constant(std::uint64_t value, std::uint32_t width) noexcept;

/// Converts an absolute same-image pointer into a module-qualified route.
/// @param context Target image identity and bounds.
/// @param address Absolute High-Pcode constant treated as a possible global address.
/// @return Module-relative route when the address falls inside the selected image.
[[nodiscard]] std::optional<AddressRoute> global_route(const HighPcodeSnapshotContext& context,
                                                       std::uint64_t address) {
    if (context.image_size == 0U || address < context.image_base ||
        address - context.image_base >= context.image_size)
        return std::nullopt;
    AddressRoute route;
    route.base.root.kind = core::SnapshotAddressRootKind::module_symbol;
    route.base.root.module = context.module;
    route.base.root.relative_address = address - context.image_base;
    return route;
}

/// Infers the element stride when Low/High-Pcode expresses indexing as `base + index * constant`.
/// @param graph Completed SSA graph containing the index definition.
/// @param value_id SSA value whose definition may be an integer multiply.
/// @return Positive byte stride representable by a schema cell, or one for byte indexing/unknown scale.
[[nodiscard]] std::uint32_t dynamic_stride(const core::Decompilation& graph, std::uint32_t value_id) {
    const auto value = std::ranges::find(graph.varnode_provenance, value_id,
                                         &core::DecompilationVarnodeProvenance::create_index);
    if (value == graph.varnode_provenance.end() || !value->defining_op)
        return 1U;
    const auto operation = std::ranges::find(graph.pcode_provenance, *value->defining_op,
                                             &core::DecompilationPcodeOperationProvenance::sequence);
    if (operation == graph.pcode_provenance.end() || !is_opcode(*operation, core::PcodeOpcode::int_mult) ||
        operation->input_varnodes.size() != 2U)
        return 1U;
    for (const auto input_id : operation->input_varnodes) {
        const auto input = std::ranges::find(graph.varnode_provenance, input_id,
                                             &core::DecompilationVarnodeProvenance::create_index);
        if (input == graph.varnode_provenance.end() || input->space != "const" || input->offset == 0U ||
            input->offset > std::numeric_limits<std::uint32_t>::max())
            continue;
        return static_cast<std::uint32_t>(input->offset);
    }
    return 1U;
}

/// Finds one operation by its stable sequence ID.
/// @param graph Completed decompilation whose provenance is being indexed.
/// @param sequence Defining operation sequence referenced by a varnode.
/// @return Borrowed operation, or null when the graph has a broken reference.
[[nodiscard]] const core::DecompilationPcodeOperationProvenance*
find_operation(const core::Decompilation& graph, std::uint64_t sequence) {
    const auto found = std::ranges::find(graph.pcode_provenance, sequence,
                                         &core::DecompilationPcodeOperationProvenance::sequence);
    return found == graph.pcode_provenance.end() ? nullptr : std::addressof(*found);
}

/// Finds one SSA value by its creation index.
/// @param graph Completed decompilation whose values are being indexed.
/// @param id Varnode creation index referenced by an operation.
/// @return Borrowed value, or null when the graph has a broken reference.
[[nodiscard]] const core::DecompilationVarnodeProvenance* find_value(const core::Decompilation& graph,
                                                                     std::uint32_t id) {
    const auto found = std::ranges::find(graph.varnode_provenance, id,
                                         &core::DecompilationVarnodeProvenance::create_index);
    return found == graph.varnode_provenance.end() ? nullptr : std::addressof(*found);
}

/// Maps known decompiler storage offsets to portable Windows x64 register names.
/// @param context Snapshot context containing optional architecture-specific aliases.
/// @return Explicit aliases, or the supported Windows x64 GPR/XMM and stack-register aliases.
[[nodiscard]] std::vector<SnapshotSchemaRegisterMapping> register_mappings(const HighPcodeSnapshotContext& context) {
    if (!context.register_mappings.empty())
        return context.register_mappings;
    return {{0x00U, "rax"}, {0x08U, "rcx"}, {0x10U, "rdx"}, {0x18U, "rbx"}, {0x20U, "rsp"},
            {0x28U, "rbp"}, {0x30U, "rsi"}, {0x38U, "rdi"}, {0x80U, "r8"},  {0x88U, "r9"},
            {0x90U, "r10"}, {0x98U, "r11"}, {0xa0U, "r12"}, {0xa8U, "r13"}, {0xb0U, "r14"},
            {0xb8U, "r15"}, {0x1200U, "xmm0"}, {0x1210U, "xmm1"}, {0x1220U, "xmm2"},
            {0x1230U, "xmm3"}};
}

/// Converts a register-space offset into the provider-neutral name accepted by the debugger session.
/// @param mappings Explicit or default register aliases.
/// @param offset Decompiler register-space byte offset.
/// @return Portable register spelling, or an empty string when the storage has no supported alias.
[[nodiscard]] std::string register_name(std::span<const SnapshotSchemaRegisterMapping> mappings,
                                        std::uint64_t offset) {
    const auto found = std::ranges::find(mappings, offset, &SnapshotSchemaRegisterMapping::storage_offset);
    return found == mappings.end() ? std::string{} : found->register_name;
}

/// Produces a stable key for one containing address route so fields and indexes share one object view.
/// @param route Address route whose root and pointer steps identify a containing object independently of its cell.
/// @return Canonical process-address-free object key.
[[nodiscard]] std::string route_key(const AddressRoute& route) {
    std::string key = std::to_string(std::to_underlying(route.base.root.kind)) + ":" +
                      route.base.root.register_name + ":" + route.base.root.module + ":" +
                      route.base.root.symbol + ":" + route.base.root.schema_id + ":" + route.base.root.object_id;
    if (route.base.root.relative_address)
        key += ":rva=" + std::to_string(*route.base.root.relative_address);
    for (const auto& step : route.base.steps)
        key += step.kind == core::SnapshotAddressStepKind::add_offset ? ":a=" + std::to_string(step.offset) : ":d";
    if (route.after_call_sequence)
        key += ":call=" + std::to_string(*route.after_call_sequence);
    return key;
}

/// Adds reads and writes represented as direct mapped RAM varnodes to a schema access map.
/// @param operation SSA operation whose operands may directly name mapped module storage.
/// @param graph Decompilation used to resolve every operation operand and output identity.
/// @param context Module identity and image bounds used to reject non-image addresses.
/// @param accesses Grouped memory routes that receive the accesses by stable root and offset.
/// @return Success, or an error when a direct mapped varnode has an invalid byte width.
/// @sideeffects Adds reads from mapped global inputs and writes from mapped global SSA destinations.
[[nodiscard]] core::Result<void> append_direct_global_varnode_accesses(
    const core::DecompilationPcodeOperationProvenance& operation, const core::Decompilation& graph,
    const HighPcodeSnapshotContext& context, MemoryAccessMap& accesses) {
    const auto append = [&](const core::DecompilationVarnodeProvenance& value, bool read, bool write)
        -> core::Result<void> {
        if (value.space != "ram" && value.space != "data")
            return {};
        const auto route = global_route(context, value.offset);
        if (!route)
            return {};
        // Direct RAM varnodes also carry branch targets and anonymous code addresses. Only mapped, named variables
        // represent data globals after High-Pcode's LOAD/STORE promotion.
        if (value.high_variable_name.empty() || value.stable_symbol_identity.find(".mapped.ram.") == std::string::npos)
            return {};
        if (value.size == 0U)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "A direct High-Pcode module varnode has no representable access width."));
        const auto key = route_key(*route);
        accesses[key].emplace_back(*route, value.size, read, write, key);
        return {};
    };

    for (const auto input_id : operation.input_varnodes) {
        const auto* input = find_value(graph, input_id);
        if (input == nullptr)
            continue;
        auto appended = append(*input, true, false);
        if (!appended)
            return appended;
    }
    if (operation.output_varnode) {
        const auto* output = find_value(graph, *operation.output_varnode);
        if (output != nullptr) {
            // A mapped global output is High-Pcode's SSA destination for the assigned value even when the source
            // operation is arithmetic or a merge; limiting this to COPY misses promoted global stores.
            auto appended = append(*output, false, true);
            if (!appended)
                return appended;
        }
    }
    return {};
}

/// Adds one signed displacement while preventing schema-path overflow.
/// @param route Address route updated in place.
/// @param offset Signed byte displacement from a constant or scaled index.
/// @return True when the resulting offset remains representable.
[[nodiscard]] bool add_offset(AddressRoute& route, std::int64_t offset) noexcept {
    if ((offset > 0 && route.offset > std::numeric_limits<std::int64_t>::max() - offset) ||
        (offset < 0 && route.offset < std::numeric_limits<std::int64_t>::min() - offset))
        return false;
    route.offset += offset;
    return true;
}

/// Converts one signed cell displacement into a nonnegative offset from the shared object base.
/// @param displacement Cell displacement observed in High-Pcode.
/// @param base_displacement Minimum displacement selected as the object base.
/// @return Unsigned offset from that base, or no value when the distance cannot fit in 64 bits.
[[nodiscard]] std::optional<std::uint64_t> relative_displacement(std::int64_t displacement,
                                                                std::int64_t base_displacement) noexcept {
    if (displacement < base_displacement)
        return std::nullopt;
    if (base_displacement >= 0)
        return static_cast<std::uint64_t>(displacement - base_displacement);
    if (displacement < 0)
        return static_cast<std::uint64_t>(displacement - base_displacement);
    const auto negative_extent = static_cast<std::uint64_t>(-(base_displacement + 1)) + 1U;
    const auto positive_extent = static_cast<std::uint64_t>(displacement);
    if (positive_extent > std::numeric_limits<std::uint64_t>::max() - negative_extent)
        return std::nullopt;
    return negative_extent + positive_extent;
}

/// Resolves one SSA value through pointer-preserving operations to a register, stack, global, or loaded pointer.
/// @param graph Completed High-Pcode provenance graph.
/// @param id Value creation index to resolve.
/// @param context Target module and image facts needed for global address normalization.
/// @param mappings Supported decompiler-to-debugger register aliases.
/// @param parameter_registers Entry registers known to contain ABI arguments.
/// @param active Recursion guard protecting malformed or cyclic SSA references.
/// @return A constant, a stable address route, or an empty value for an unsupported non-address expression.
[[nodiscard]] ResolvedValue resolve_value(
    const core::Decompilation& graph, std::uint32_t id, const HighPcodeSnapshotContext& context,
    std::span<const SnapshotSchemaRegisterMapping> mappings,
    const std::unordered_set<std::string>& parameter_registers, std::unordered_set<std::uint32_t>& active) {
    const auto* value = find_value(graph, id);
    if (value == nullptr || !active.insert(id).second)
        return {};
    const auto release = [&] { active.erase(id); };
    if (value->space == "const") {
        release();
        return ResolvedValue{.constant = value->offset};
    }
    if (value->space == "stack") {
        AddressRoute route;
        route.base.root.kind = core::SnapshotAddressRootKind::register_value;
        route.base.root.register_name = context.recording.abi.stack_pointer_register;
        route.offset = static_cast<std::int64_t>(value->offset);
        release();
        return ResolvedValue{.route = std::move(route)};
    }
    if ((value->space == "register" || value->space == "registers") && !value->defining_op) {
        const std::string name = register_name(mappings, value->offset);
        static constexpr std::array<std::string_view, 8U> preserved_windows_x64_registers{
            "rbx", "rbp", "rsi", "rdi", "r12", "r13", "r14", "r15"};
        const bool is_preserved_entry_register =
            std::ranges::find(preserved_windows_x64_registers, name) != preserved_windows_x64_registers.end();
        // High-Pcode can carry a live pointer through a loop in a nonvolatile GPR even when it is not a declared
        // parameter. Windows x64 guarantees those entry values are preserved by the caller, so they are valid roots.
        if (!name.empty() && (parameter_registers.contains(name) ||
                              name == context.recording.abi.stack_pointer_register || is_preserved_entry_register)) {
            AddressRoute route;
            route.base.root.kind = core::SnapshotAddressRootKind::register_value;
            route.base.root.register_name = name;
            release();
            return ResolvedValue{.route = std::move(route)};
        }
        release();
        return {};
    }
    if ((value->space == "ram" || value->space == "data") && !value->defining_op && context.image_size != 0U &&
        value->offset >= context.image_base && value->offset - context.image_base < context.image_size) {
        AddressRoute route;
        route.base.root.kind = core::SnapshotAddressRootKind::module_symbol;
        route.base.root.module = context.module;
        route.base.root.relative_address = value->offset - context.image_base;
        release();
        return ResolvedValue{.route = std::move(route)};
    }
    if (!value->defining_op) {
        release();
        return {};
    }

    const auto* operation = find_operation(graph, *value->defining_op);
    if (operation == nullptr) {
        release();
        return {};
    }
    if (is_opcode(*operation, core::PcodeOpcode::call) || is_opcode(*operation, core::PcodeOpcode::call_ind)) {
        // A returned data pointer is only meaningful after its CALL continuation; the recorder binds RAX there and
        // pins the resulting address before any later call can clobber the volatile result register.
        AddressRoute route;
        route.base.root.kind = core::SnapshotAddressRootKind::register_value;
        route.base.root.register_name = "rax";
        route.after_call_sequence = operation->sequence;
        release();
        return ResolvedValue{.route = std::move(route)};
    }
    const auto first_input = [&]() -> ResolvedValue {
        if (operation->input_varnodes.empty())
            return {};
        return resolve_value(graph, operation->input_varnodes.front(), context, mappings, parameter_registers, active);
    };
    ResolvedValue result;
    if (is_opcode(*operation, core::PcodeOpcode::copy) || is_opcode(*operation, core::PcodeOpcode::cast) ||
        is_opcode(*operation, core::PcodeOpcode::int_zext) || is_opcode(*operation, core::PcodeOpcode::int_sext) ||
        is_opcode(*operation, core::PcodeOpcode::subpiece) || is_opcode(*operation, core::PcodeOpcode::indirect)) {
        // INDIRECT preserves its first value operand while its second operand records the memory-side-effect site.
        result = first_input();
    } else if (is_opcode(*operation, core::PcodeOpcode::multiequal)) {
        std::optional<AddressRoute> merged_route;
        bool conflicting_routes{};
        for (const auto input_id : operation->input_varnodes) {
            auto incoming = resolve_value(graph, input_id, context, mappings, parameter_registers, active);
            if (!incoming.route)
                continue;
            if (!merged_route) {
                merged_route = std::move(incoming.route);
                continue;
            }
            const auto& left = *merged_route;
            const auto& right = *incoming.route;
            const bool same_path = route_key(left) == route_key(right) && left.offset == right.offset &&
                                   left.dynamic_index == right.dynamic_index && left.stride == right.stride &&
                                   left.dynamic_index_value == right.dynamic_index_value &&
                                   left.count_parameter_index == right.count_parameter_index;
            if (!same_path) {
                conflicting_routes = true;
                break;
            }
        }
        // Phi inputs that carry the same address route can be collapsed; unresolved non-address scalars do not
        // contribute a competing memory root, but two distinct address routes remain unsupported.
        if (merged_route && !conflicting_routes)
            result.route = std::move(merged_route);
    } else if (is_opcode(*operation, core::PcodeOpcode::load) && operation->input_varnodes.size() == 2U) {
        // Native High-Pcode preserves the LOAD space selector in input zero and stores its effective address in one.
        auto address = resolve_value(graph, operation->input_varnodes[1], context, mappings, parameter_registers,
                                     active);
        if (address.constant)
            address.route = global_route(context, *address.constant);
        if (address.route) {
            // A pointer-valued load adds one checked dereference step; scalar loads are ignored unless another
            // operation later uses their result as an address.
            if (address.route->offset != 0) {
                address.route->base.steps.push_back(
                    core::SnapshotAddressStep{core::SnapshotAddressStepKind::add_offset, address.route->offset});
                address.route->offset = 0;
            }
            address.route->base.steps.push_back(
                core::SnapshotAddressStep{core::SnapshotAddressStepKind::dereference_pointer, 0});
            result = std::move(address);
        }
    } else if ((is_opcode(*operation, core::PcodeOpcode::int_add) ||
                is_opcode(*operation, core::PcodeOpcode::ptrsub) ||
                is_opcode(*operation, core::PcodeOpcode::ptradd)) && operation->input_varnodes.size() >= 2U) {
        auto left = resolve_value(graph, operation->input_varnodes[0], context, mappings, parameter_registers, active);
        auto right = resolve_value(graph, operation->input_varnodes[1], context, mappings, parameter_registers, active);
        if (left.constant)
            left.route = global_route(context, *left.constant);
        if (right.constant)
            right.route = global_route(context, *right.constant);
        if (left.route)
            left.constant.reset();
        if (right.route)
            right.constant.reset();
        if (is_opcode(*operation, core::PcodeOpcode::ptradd) && operation->input_varnodes.size() >= 3U) {
            auto scale = resolve_value(graph, operation->input_varnodes[2], context, mappings, parameter_registers,
                                       active);
            if (left.route) {
                left.route->dynamic_index = !right.constant.has_value();
                if (left.route->dynamic_index)
                    left.route->dynamic_index_value = operation->input_varnodes[1];
                left.route->stride = scale.constant && *scale.constant > 0U &&
                                             *scale.constant <= std::numeric_limits<std::uint32_t>::max()
                                         ? static_cast<std::uint32_t>(*scale.constant)
                                         : 1U;
                if (right.constant) {
                    const auto* index = find_value(graph, operation->input_varnodes[1]);
                    const auto signed_index = index == nullptr ? std::nullopt
                                                               : signed_constant(*right.constant, index->size);
                    if (!signed_index ||
                        (*signed_index > 0 && *signed_index > std::numeric_limits<std::int64_t>::max() /
                                                                  static_cast<std::int64_t>(left.route->stride)) ||
                        (*signed_index < 0 && *signed_index < std::numeric_limits<std::int64_t>::min() /
                                                                  static_cast<std::int64_t>(left.route->stride)) ||
                        !add_offset(*left.route, *signed_index * static_cast<std::int64_t>(left.route->stride))) {
                        release();
                        return {};
                    }
                }
                result = std::move(left);
            }
        } else if (left.route && right.constant) {
            auto route = std::move(*left.route);
            const auto* constant = find_value(graph, operation->input_varnodes[1]);
            const auto offset = constant == nullptr ? std::nullopt : signed_constant(*right.constant, constant->size);
            if (offset && add_offset(route, *offset))
                result.route = std::move(route);
        } else if (right.route && left.constant) {
            auto route = std::move(*right.route);
            const auto* constant = find_value(graph, operation->input_varnodes[0]);
            const auto offset = constant == nullptr ? std::nullopt : signed_constant(*left.constant, constant->size);
            if (offset && add_offset(route, *offset))
                result.route = std::move(route);
        } else if (left.route || right.route) {
            auto route = left.route ? std::move(*left.route) : std::move(*right.route);
            route.dynamic_index = true;
            const auto index_id = left.route ? operation->input_varnodes[1] : operation->input_varnodes[0];
            route.dynamic_index_value = index_id;
            route.stride = dynamic_stride(graph, index_id);
            result.route = std::move(route);
        }
    }
    release();
    return result;
}

/// Maps one argument ordinal to the standard Windows x64 entry or pre-CALL storage location.
/// @param ordinal Zero-based argument position shared by integer and floating-point registers.
/// @param floating_point Selects the positional XMM register for the first four arguments.
/// @param at_entry True selects the callee-entry stack layout; false selects the caller pre-CALL layout.
/// @param stack_register Receives the register name when the argument is stack-passed.
/// @param stack_offset Receives the stack-pointer displacement when the argument is stack-passed.
/// @return Register spelling, or empty when `stack_offset` carries the argument location.
[[nodiscard]] std::string windows_x64_argument_location(std::size_t ordinal, bool floating_point, bool at_entry,
                                                        std::string_view stack_register,
                                                        std::optional<std::int64_t>& stack_offset) {
    static constexpr std::array<std::string_view, 4U> integer_registers{"rcx", "rdx", "r8", "r9"};
    static constexpr std::array<std::string_view, 4U> floating_registers{"xmm0", "xmm1", "xmm2", "xmm3"};
    if (ordinal < integer_registers.size())
        return std::string{floating_point ? floating_registers[ordinal] : integer_registers[ordinal]};
    static_cast<void>(stack_register);
    const std::int64_t base = at_entry ? 0x28 : 0x20;
    const auto stack_index = static_cast<std::int64_t>(ordinal - integer_registers.size());
    stack_offset = base + stack_index * 8;
    return {};
}

/// Resolves an SSA value copied from one positional Windows x64 argument register.
/// @param graph High-Pcode provenance that preserves the value definition chain.
/// @param value_id SSA value whose source register may identify a function parameter.
/// @param context Target ABI parameter facts used to map register positions.
/// @param mappings Register-space offsets accepted by the active debugger provider.
/// @param active Recursion guard for malformed or cyclic provenance.
/// @return Zero-based target parameter ordinal, or no value when the origin is not a supported entry argument.
[[nodiscard]] std::optional<std::size_t> parameter_index_from_value(
    const core::Decompilation& graph, std::uint32_t value_id, const HighPcodeSnapshotContext& context,
    std::span<const SnapshotSchemaRegisterMapping> mappings, std::unordered_set<std::uint32_t>& active) {
    const auto* value = find_value(graph, value_id);
    if (value == nullptr || !active.insert(value_id).second)
        return std::nullopt;
    const auto release = [&] { active.erase(value_id); };
    if (!value->high_variable_name.empty()) {
        for (std::size_t index = 0U; index < context.parameter_names.size(); ++index) {
            if (context.parameter_names[index] == value->high_variable_name) {
                release();
                return index;
            }
        }
    }
    if (!value->stable_symbol_identity.empty()) {
        for (std::size_t index = 0U; index < context.parameters.size(); ++index) {
            const auto expected_identity =
                context.recording.target_key + ".parameter." + std::to_string(index);
            if (value->stable_symbol_identity == expected_identity) {
                release();
                return index;
            }
        }
    }
    if ((value->space == "register" || value->space == "registers") && !value->defining_op) {
        const auto name = register_name(mappings, value->offset);
        for (std::size_t index = 0U; index < context.parameters.size(); ++index) {
            std::optional<std::int64_t> stack_offset;
            const auto argument_register = windows_x64_argument_location(
                index, context.parameters[index].floating_point, true, "rsp", stack_offset);
            if (!argument_register.empty() && argument_register == name) {
                release();
                return index;
            }
        }
    }
    if (value->defining_op) {
        const auto* operation = find_operation(graph, *value->defining_op);
        if (operation != nullptr && is_opcode(*operation, core::PcodeOpcode::multiequal) &&
            !operation->input_varnodes.empty()) {
            std::optional<std::size_t> merged_parameter;
            bool all_inputs_match = true;
            for (const auto input_id : operation->input_varnodes) {
                const auto input_parameter =
                    parameter_index_from_value(graph, input_id, context, mappings, active);
                if (!input_parameter || (merged_parameter && *merged_parameter != *input_parameter)) {
                    all_inputs_match = false;
                    break;
                }
                merged_parameter = input_parameter;
            }
            release();
            return all_inputs_match ? merged_parameter : std::nullopt;
        }
        if (operation != nullptr && operation->input_varnodes.size() == 1U &&
            (is_opcode(*operation, core::PcodeOpcode::copy) || is_opcode(*operation, core::PcodeOpcode::cast) ||
             is_opcode(*operation, core::PcodeOpcode::int_zext) ||
             is_opcode(*operation, core::PcodeOpcode::int_sext) ||
             is_opcode(*operation, core::PcodeOpcode::subpiece))) {
            const auto result = parameter_index_from_value(graph, operation->input_varnodes.front(), context, mappings,
                                                           active);
            release();
            return result;
        }
        if (operation != nullptr && is_opcode(*operation, core::PcodeOpcode::indirect) &&
            !operation->input_varnodes.empty()) {
            const auto result = parameter_index_from_value(graph, operation->input_varnodes.front(), context, mappings,
                                                           active);
            release();
            return result;
        }
    }
    release();
    return std::nullopt;
}

/// Checks whether an address-producing SSA value depends on one exact incoming argument storage location.
/// @param graph High-Pcode provenance traversed without interpreting arithmetic semantics.
/// @param value_id SSA node whose producers are searched for the argument storage root.
/// @param register_name ABI register name, or empty when the argument is stack-passed.
/// @param stack_offset Callee-entry stack displacement, or empty when the argument is register-passed.
/// @param mappings Register-space aliases used by the active debug provider.
/// @param active Recursion guard for loop-carried and malformed SSA graphs.
/// @return True if the node's producer chain reaches the requested incoming storage location.
[[nodiscard]] bool depends_on_argument_storage(
    const core::Decompilation& graph, std::uint32_t value_id, std::string_view register_name,
    std::optional<std::int64_t> stack_offset, std::span<const SnapshotSchemaRegisterMapping> mappings,
    std::unordered_set<std::uint32_t>& active) {
    const auto* value = find_value(graph, value_id);
    if (value == nullptr || !active.insert(value_id).second)
        return false;
    const auto release = [&] { active.erase(value_id); };
    if ((value->space == "register" || value->space == "registers") && !value->defining_op &&
        !register_name.empty() && register_name == high_pcode_schema_detail::register_name(mappings, value->offset)) {
        release();
        return true;
    }
    if (value->space == "stack" && !value->defining_op && stack_offset &&
        static_cast<std::int64_t>(value->offset) == *stack_offset) {
        release();
        return true;
    }
    if (value->defining_op) {
        const auto* operation = find_operation(graph, *value->defining_op);
        // CALL results are modeled by the explicit post-call RAX route; their arguments are not a valid substitute.
        if (operation != nullptr && !is_opcode(*operation, core::PcodeOpcode::call) &&
            !is_opcode(*operation, core::PcodeOpcode::call_ind)) {
            for (const auto input_id : operation->input_varnodes) {
                if (depends_on_argument_storage(graph, input_id, register_name, stack_offset, mappings, active)) {
                    release();
                    return true;
                }
            }
        }
    }
    release();
    return false;
}

/// Recovers a conservative array root when a complex loop phi hides one unique data-pointer formal.
/// @param graph High-Pcode value graph containing the unresolved memory address.
/// @param address_value_id Address SSA node whose exact arithmetic route could not be represented.
/// @param context Target ABI and pointer facts used to enumerate formal argument locations.
/// @param mappings Register-space aliases used by the active debug provider.
/// @return A target argument route and its ordinal, or no value for zero or multiple matching data pointers.
[[nodiscard]] std::optional<std::pair<AddressRoute, std::size_t>>
recover_unique_pointer_parameter_route(const core::Decompilation& graph, std::uint32_t address_value_id,
                                       const HighPcodeSnapshotContext& context,
                                       std::span<const SnapshotSchemaRegisterMapping> mappings) {
    std::optional<std::pair<AddressRoute, std::size_t>> recovered;
    for (std::size_t index = 0U; index < context.parameters.size(); ++index) {
        const auto& facts = context.parameters[index];
        if (!facts.pointer || facts.code_pointer)
            continue;
        std::optional<std::int64_t> stack_offset;
        const auto register_name = windows_x64_argument_location(
            index, facts.floating_point, true, context.recording.abi.stack_pointer_register, stack_offset);
        std::unordered_set<std::uint32_t> dependency_walk;
        if (!depends_on_argument_storage(graph, address_value_id, register_name, stack_offset, mappings,
                                         dependency_walk))
            continue;
        if (recovered)
            return std::nullopt;

        AddressRoute route;
        route.dynamic_index = true;
        route.dynamic_index_value = address_value_id;
        route.stride = 1U;
        if (!register_name.empty()) {
            route.base.root.kind = core::SnapshotAddressRootKind::register_value;
            route.base.root.register_name = register_name;
        } else {
            route.base.root.kind = core::SnapshotAddressRootKind::register_value;
            route.base.root.register_name = context.recording.abi.stack_pointer_register;
            route.base.steps.push_back(
                core::SnapshotAddressStep{core::SnapshotAddressStepKind::add_offset, *stack_offset});
            route.base.steps.push_back(
                core::SnapshotAddressStep{core::SnapshotAddressStepKind::dereference_pointer, 0});
        }
        if (facts.pointee_count_parameter_index)
            route.count_parameter_index = facts.pointee_count_parameter_index;
        recovered.emplace(std::move(route), index);
    }
    return recovered;
}

/// Finds a target parameter used as the divisor of a remainder-bounded dynamic index.
/// @param graph High-Pcode provenance for the array index expression.
/// @param value_id SSA value used to compute the array index.
/// @param context Target parameter facts used to recognize an entry argument divisor.
/// @param mappings Register-space offsets accepted by the active debugger provider.
/// @param active Recursion guard shared across the recursive index expression walk.
/// @return Parameter ordinal from `index % parameter`, or no value when the DFG proves no such bound.
[[nodiscard]] std::optional<std::size_t> count_parameter_from_index(
    const core::Decompilation& graph, std::uint32_t value_id, const HighPcodeSnapshotContext& context,
    std::span<const SnapshotSchemaRegisterMapping> mappings, std::unordered_set<std::uint32_t>& active) {
    const auto* value = find_value(graph, value_id);
    if (value == nullptr || !value->defining_op || !active.insert(value_id).second)
        return std::nullopt;
    const auto release = [&] { active.erase(value_id); };
    const auto* operation = find_operation(graph, *value->defining_op);
    if (operation == nullptr) {
        release();
        return std::nullopt;
    }
    if ((is_opcode(*operation, core::PcodeOpcode::int_rem) ||
         is_opcode(*operation, core::PcodeOpcode::int_srem)) && operation->input_varnodes.size() == 2U) {
        std::unordered_set<std::uint32_t> parameter_walk;
        const auto parameter = parameter_index_from_value(graph, operation->input_varnodes[1], context, mappings,
                                                          parameter_walk);
        release();
        return parameter;
    }
    for (const auto input : operation->input_varnodes) {
        const auto parameter = count_parameter_from_index(graph, input, context, mappings, active);
        if (parameter) {
            release();
            return parameter;
        }
    }
    release();
    return std::nullopt;
}

/// Creates a portable ABI binding at a register or Windows x64 stack slot.
/// @param id Stable schema-local field identity.
/// @param role Argument, result, or auxiliary role written into the snapshot.
/// @param facts Value type and pointer semantics.
/// @param ordinal Positional argument index, or zero for a result binding.
/// @param at_entry True for target entry layout; false for the caller's pre-CALL layout.
/// @return Complete binding declaration for the recorder. Pointer bindings use address-or-bytes so known captured
/// objects still become stable references while opaque external pointers remain representable.
[[nodiscard]] core::SnapshotBindingSchema make_binding(std::string id, std::string role,
                                                       const SnapshotSchemaValueFacts& facts, std::size_t ordinal,
                                                       bool at_entry) {
    std::optional<std::int64_t> stack_offset;
    const auto location = windows_x64_argument_location(ordinal, facts.floating_point, at_entry, "rsp", stack_offset);
    if (role == "result")
        return core::SnapshotBindingSchema{.binding_id = std::move(id),
                                           .role = std::move(role),
                                           .type_id = facts.type_id,
                                           .register_name = facts.floating_point ? "xmm0" : "rax",
                                           .width = facts.width,
                                           .encoding = facts.code_pointer
                                                           ? core::SnapshotCellEncoding::code_pointer
                                                       : facts.pointer || facts.address_or_bytes
                                                           ? core::SnapshotCellEncoding::address_or_bytes
                                                           : core::SnapshotCellEncoding::bytes};
    return core::SnapshotBindingSchema{.binding_id = std::move(id),
                                       .role = std::move(role),
                                       .argument_index = static_cast<std::uint32_t>(ordinal),
                                       .type_id = facts.type_id,
                                       .register_name = location,
                                       .stack_pointer_offset = stack_offset,
                                       .width = facts.width,
                                       .encoding = facts.code_pointer
                                                       ? core::SnapshotCellEncoding::code_pointer
                                                   : facts.pointer || facts.address_or_bytes
                                                       ? core::SnapshotCellEncoding::address_or_bytes
                                                       : core::SnapshotCellEncoding::bytes};
}

/// Returns a signed interpretation of a constant-sized two's-complement P-code offset.
/// @param value Constant bit pattern used as a byte offset.
/// @param width Source varnode width, capped at the supported 64-bit address size.
/// @return Sign-extended offset or no value when the width cannot be represented.
[[nodiscard]] std::optional<std::int64_t> signed_constant(std::uint64_t value, std::uint32_t width) noexcept {
    if (width == 0U || width > sizeof(std::uint64_t))
        return std::nullopt;
    if (width == sizeof(std::uint64_t))
        return static_cast<std::int64_t>(value);
    const auto bits = width * 8U;
    const auto sign_bit = std::uint64_t{1} << (bits - 1U);
    const auto mask = (std::uint64_t{1} << bits) - 1U;
    const auto normalized = value & mask;
    return (normalized & sign_bit) != 0U ? static_cast<std::int64_t>(normalized | ~mask)
                                         : static_cast<std::int64_t>(normalized);
}

/// Finds the original instruction size used to compute one CALL's exact continuation.
/// @param graph Decompilation containing decoded instructions.
/// @param address Absolute instruction address recorded by the CALL operation.
/// @return Nonzero instruction length, or no value when provenance is incomplete.
[[nodiscard]] std::optional<std::uint32_t> instruction_length(const core::Decompilation& graph,
                                                              std::uint64_t address) {
    const auto provenance = std::ranges::find(graph.instruction_provenance, address,
                                               &core::DecompilationInstructionProvenance::address);
    if (provenance != graph.instruction_provenance.end() && provenance->length != 0U)
        return provenance->length;
    const auto decoded = std::ranges::find_if(graph.raw_instructions, [address](const auto& instruction) {
        return instruction.key.address.offset == address;
    });
    if (decoded == graph.raw_instructions.end() || decoded->length == 0U)
        return std::nullopt;
    return static_cast<std::uint32_t>(decoded->length);
}

/// Translates an absolute in-image address into a stable module-relative selector.
/// @param context Target module and image base used for address normalization.
/// @param address Absolute address from decompiler operation provenance.
/// @return Module-relative selector, or no value for an address outside the selected image.
[[nodiscard]] std::optional<core::SnapshotAddressSelector> selector_for_address(
    const HighPcodeSnapshotContext& context, std::uint64_t address) {
    if (address < context.image_base ||
        (context.image_size != 0U && address - context.image_base >= context.image_size))
        return std::nullopt;
    return core::SnapshotAddressSelector{context.module, {}, address - context.image_base};
}

/// Coalesces repeated High-Pcode observations that describe the same schema cell.
/// @param accesses Operations grouped under one shared address root.
/// @return A stable ordered set of exact cells with read/write permissions unioned across all operations.
/// @sideeffects None; the source access map remains unchanged for later caller-specific summaries.
[[nodiscard]] std::vector<MemoryAccess> coalesce_memory_accesses(std::span<const MemoryAccess> accesses) {
    std::vector<MemoryAccess> coalesced;
    coalesced.reserve(accesses.size());
    for (const auto& access : accesses) {
        const auto& [route, width, read, write, key] = access;
        const auto existing = std::ranges::find_if(coalesced, [&](const auto& candidate) {
            const auto& [candidate_route, candidate_width, candidate_read, candidate_write, candidate_key] = candidate;
            static_cast<void>(candidate_read);
            static_cast<void>(candidate_write);
            return key == candidate_key && route.offset == candidate_route.offset && width == candidate_width &&
                   route.dynamic_index == candidate_route.dynamic_index && route.stride == candidate_route.stride &&
                   route.dynamic_index_value == candidate_route.dynamic_index_value &&
                   route.count_parameter_index == candidate_route.count_parameter_index;
        });
        if (existing == coalesced.end()) {
            coalesced.push_back(access);
            continue;
        }
        std::get<2>(*existing) = std::get<2>(*existing) || read;
        std::get<3>(*existing) = std::get<3>(*existing) || write;
    }
    return coalesced;
}

/// Resolves one address route to a stable object schema, grouping statically related fields and array cells.
/// @param accesses Memory operations grouped by their canonical route.
/// @param context Recorder limits and target schema identity.
/// @param object_id Stable generated object identity.
/// @return Object extent and cells representing all read/write operations in the group.
/// @errors Returns invalid_argument when a cell offset or bounded array extent cannot fit in the schema representation.
[[nodiscard]] core::Result<std::pair<core::SnapshotObjectSchema, std::vector<core::SnapshotCellSchema>>>
make_memory_object(const std::vector<MemoryAccess>& accesses, const HighPcodeSnapshotContext& context,
                   std::string object_id, std::string_view parameter_binding_prefix) {
    const auto coalesced_accesses = coalesce_memory_accesses(accesses);
    const auto& [first_route, first_width, first_read, first_write, first_key] = coalesced_accesses.front();
    static_cast<void>(first_width);
    static_cast<void>(first_read);
    static_cast<void>(first_write);
    static_cast<void>(first_key);
    AddressRoute normalized = first_route;
    const auto minimum_displacement = std::ranges::min(coalesced_accesses, {}, [](const auto& access) {
        return std::get<0>(access).offset;
    });
    const auto base_displacement = std::get<0>(minimum_displacement).offset;
    normalized.offset = 0;
    if (base_displacement != 0)
        normalized.base.steps.push_back(
            core::SnapshotAddressStep{core::SnapshotAddressStepKind::add_offset, base_displacement});
    bool has_dynamic_access{};
    bool all_dynamic_accesses_share_count{true};
    std::optional<std::size_t> count_parameter_index;
    std::optional<std::uint32_t> count_element_stride;
    for (const auto& [route, width, read, write, key] : coalesced_accesses) {
        static_cast<void>(width);
        static_cast<void>(read);
        static_cast<void>(write);
        static_cast<void>(key);
        if (!route.dynamic_index)
            continue;
        has_dynamic_access = true;
        const auto stride = std::max(1U, route.stride);
        if (!route.count_parameter_index ||
            (count_parameter_index && count_parameter_index != route.count_parameter_index) ||
            (count_element_stride && count_element_stride != stride)) {
            all_dynamic_accesses_share_count = false;
            continue;
        }
        count_parameter_index = route.count_parameter_index;
        count_element_stride = stride;
    }
    const bool use_count_binding = has_dynamic_access && all_dynamic_accesses_share_count &&
                                   count_parameter_index.has_value() && count_element_stride.has_value();
    core::SnapshotObjectSchema object;
    object.object_id = std::move(object_id);
    object.base = normalized.base;
    object.alignment = 1U;
    object.on_null = core::SnapshotNullPolicy::absent;
    object.extent_kind = use_count_binding ? core::SnapshotExtentKind::count_binding
                                          : core::SnapshotExtentKind::fixed;
    object.fixed_bytes = 1U;
    object.element_stride = use_count_binding ? *count_element_stride : 1U;
    object.maximum_elements = context.recording.limits.default_array_elements;
    if (use_count_binding)
        object.count_binding_id = std::string{parameter_binding_prefix} + std::to_string(*count_parameter_index);
    for (const auto& [route, width, read, write, key] : coalesced_accesses) {
        static_cast<void>(read);
        static_cast<void>(write);
        static_cast<void>(key);
        const auto offset = relative_displacement(route.offset, base_displacement);
        if (!offset || width == 0U)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "High-Pcode memory object extent cannot represent its observed cell offset."));
        std::uint64_t span = width;
        if (route.dynamic_index && !use_count_binding) {
            const auto stride = std::max(1U, route.stride);
            const auto elements = context.recording.limits.default_array_elements;
            const auto repeated_extent = static_cast<std::uint64_t>(elements - 1U) * stride;
            if (repeated_extent > std::numeric_limits<std::uint64_t>::max() - width)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Configured High-Pcode array extent overflows 64 bits."));
            span = repeated_extent + width;
        }
        if (*offset > std::numeric_limits<std::uint64_t>::max() - span)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "High-Pcode memory object extent overflows 64 bits."));
        if (!use_count_binding)
            object.fixed_bytes = std::max(object.fixed_bytes, *offset + span);
    }
    std::vector<core::SnapshotCellSchema> cells;
    cells.reserve(coalesced_accesses.size());
    std::size_t ordinal{};
    for (const auto& [route, width, read, write, key] : coalesced_accesses) {
        static_cast<void>(route);
        const auto offset = relative_displacement(route.offset, base_displacement);
        if (!offset || width == 0U)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "High-Pcode memory cell cannot represent its object-relative offset."));
        const std::string cell_id = object.object_id + ".cell." + std::to_string(ordinal++);
        cells.push_back(core::SnapshotCellSchema{.cell_id = cell_id,
                                                 .object_id = object.object_id,
                                                 .offset = *offset,
                                                 .element_width = width,
                                                 .count_kind = route.dynamic_index
                                                                   ? (use_count_binding ? core::SnapshotCountKind::binding
                                                                                        : core::SnapshotCountKind::configured)
                                                                   : core::SnapshotCountKind::fixed,
                                                 .fixed_count = 1U,
                                                 .count_binding_id =
                                                     route.dynamic_index && use_count_binding
                                                         ? std::string{parameter_binding_prefix} +
                                                               std::to_string(*count_parameter_index)
                                                         : "",
                                                 .maximum_count = context.recording.limits.default_array_elements,
                                                 .stride = route.dynamic_index ? std::max(1U, route.stride) : width,
                                                 .read = read,
                                                 .write = write});
    }
    return std::pair{std::move(object), std::move(cells)};
}

/// Collects module-global memory operations from a known callee without treating unrelated pointer arguments as
/// caller-owned paths. These same-image effects are merged into the target schema so call deltas remain replayable.
/// @param graph Completed High-Pcode SSA graph for the callee.
/// @param context Callee ABI, module image, and recorder facts used to resolve the paths.
/// @param mappings Portable debugger aliases for the callee's entry register space.
/// @return Global memory accesses grouped by stable root; local and parameter-rooted paths are left to callee schemas.
[[nodiscard]] core::Result<MemoryAccessMap>
global_memory_accesses(const core::Decompilation& graph, const HighPcodeSnapshotContext& context,
                       std::span<const SnapshotSchemaRegisterMapping> mappings) {
    MemoryAccessMap accesses;
    std::unordered_set<std::string> parameter_registers;
    for (std::size_t index = 0U; index < context.parameters.size() && index < 4U; ++index) {
        std::optional<std::int64_t> stack_offset;
        const auto location = windows_x64_argument_location(index, context.parameters[index].floating_point, true,
                                                            context.recording.abi.stack_pointer_register,
                                                            stack_offset);
        if (!location.empty())
            parameter_registers.insert(location);
    }
    std::unordered_map<std::uint32_t, const core::DecompilationVarnodeProvenance*> values_by_id;
    for (const auto& value : graph.varnode_provenance)
        values_by_id.emplace(value.create_index, std::addressof(value));
    for (const auto& operation : graph.pcode_provenance) {
        const bool load = is_opcode(operation, core::PcodeOpcode::load);
        const bool store = is_opcode(operation, core::PcodeOpcode::store);
        if (!load && !store) {
            // High-Pcode may promote a named global into direct RAM varnodes and eliminate its LOAD/STORE pair.
            // Preserve those SSA reads/writes so same-image callee effects survive the transformation.
            if (!is_control_flow_operation(operation)) {
                auto appended = append_direct_global_varnode_accesses(operation, graph, context, accesses);
                if (!appended)
                    return std::unexpected(appended.error());
            }
            continue;
        }
        if (operation.input_varnodes.size() <= 1U || (store && operation.input_varnodes.size() <= 2U))
            continue;
        std::unordered_set<std::uint32_t> resolving;
        auto address = resolve_value(graph, operation.input_varnodes[1], context, mappings, parameter_registers,
                                      resolving);
        if (address.constant)
            address.route = global_route(context, *address.constant);
        if (!address.route || address.route->base.root.kind != core::SnapshotAddressRootKind::module_symbol)
            continue;
        const auto width = load && operation.output_varnode && values_by_id.contains(*operation.output_varnode)
                               ? values_by_id.at(*operation.output_varnode)->size
                           : store && values_by_id.contains(operation.input_varnodes[2])
                               ? values_by_id.at(operation.input_varnodes[2])->size
                               : 0U;
        if (width == 0U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Callee global memory operation has no known access width."));
        if (address.route->dynamic_index && address.route->dynamic_index_value) {
            std::unordered_set<std::uint32_t> index_walk;
            address.route->count_parameter_index = count_parameter_from_index(
                graph, *address.route->dynamic_index_value, context, mappings, index_walk);
        }
        const auto key = route_key(*address.route);
        accesses[key].emplace_back(std::move(*address.route), width, load, store, key);
    }
    return accesses;
}

/// Converts one captured entry object into a same-address LEAVE view restricted to fields written by the function.
/// @param enter_object Object whose invocation-local absolute address was pinned at target entry.
/// @param enter_cells Cells proven readable or writable by High P-code.
/// @param leave_id Target LEAVE schema that owns the bound-object references.
/// @return Output object and cells that expose written state after the function returns; counted views inherit their
/// exact captured ENTER extent so output capture does not depend on a clobbered count register.
[[nodiscard]] std::pair<core::SnapshotObjectSchema, std::vector<core::SnapshotCellSchema>>
make_leave_memory_object(const core::SnapshotObjectSchema& enter_object,
                         std::span<const core::SnapshotCellSchema> enter_cells, std::string_view enter_id) {
    core::SnapshotAddressRoot root;
    root.kind = core::SnapshotAddressRootKind::bound_object;
    root.schema_id = std::string{enter_id};
    root.object_id = enter_object.object_id;
    auto leave_object = enter_object;
    leave_object.base = core::SnapshotAddressExpression{std::move(root), {}};
    if (leave_object.extent_kind != core::SnapshotExtentKind::fixed) {
        // The recorder reuses the extent pinned at ENTER; the original count binding is intentionally not reread.
        leave_object.extent_kind = core::SnapshotExtentKind::configured_window;
        leave_object.count_binding_id.clear();
    }
    std::vector<core::SnapshotCellSchema> leave_cells;
    for (const auto& cell : enter_cells) {
        if (cell.object_id != enter_object.object_id || !cell.write)
            continue;
        auto output = cell;
        output.read = false;
        output.write = true;
        if (output.count_kind == core::SnapshotCountKind::binding) {
            // A caller's count register may be overwritten by the function, so the saved object extent is the
            // authority for how many output elements remain readable at this boundary.
            output.count_kind = core::SnapshotCountKind::configured;
            output.count_binding_id.clear();
        }
        leave_cells.push_back(std::move(output));
    }
    return {std::move(leave_object), std::move(leave_cells)};
}

} // namespace high_pcode_schema_detail

/// Analyzes the High-Pcode graph and returns the exact request consumed by the existing portable recorder.
/// @param decompilation Completed target graph; incomplete provenance is rejected when it affects memory/boundaries.
/// @param context Target ABI, stable module identity, function argument types, known callees, and limits.
/// @return Prepared recorder request with ENTER/LEAVE schemas, call boundaries, and return selectors.
/// @errors Returns invalid_argument for malformed inputs and unsupported when any memory access cannot be rooted.
core::Result<core::SnapshotRecordingRequest>
HighPcodeSnapshotService::prepare(const core::Decompilation& decompilation,
                                  HighPcodeSnapshotContext context) const {
    namespace detail = high_pcode_schema_detail;
    if (decompilation.status != core::DecompilationStatus::complete || decompilation.pcode_provenance.empty() ||
        decompilation.varnode_provenance.empty())
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::invalid_argument,
            std::format("Snapshot schema generation requires complete High-Pcode SSA provenance "
                        "(status={}, operations={}, varnodes={}, blocks={}).",
                        static_cast<unsigned>(decompilation.status), decompilation.pcode_provenance.size(),
                        decompilation.varnode_provenance.size(), decompilation.high_control_flow_blocks.size())));
    if (context.module.empty() || context.recording.target_key.empty() || context.recording.target.module.empty() ||
        context.recording.abi.pointer_bytes == 0U || context.recording.limits.default_array_elements == 0U)
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Snapshot schema context is missing target, module, pointer, or array facts."));
    if (context.recording.abi.architecture.find("64") == std::string::npos ||
        context.recording.abi.byte_order != core::debugger::ByteOrder::little)
        return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                 "High-Pcode snapshot schema generation currently requires a little-endian 64-bit ABI."));

    // Preserve the source context because address resolution still reads its ABI register aliases and bounded-array
    // settings while the mutable request accumulates the generated ENTER, CALL, and LEAVE schemas.
    auto request = context.recording;
    request.schemas.clear();
    request.call_sites.clear();
    request.callees.clear();
    request.return_sites.clear();
    request.enter_schema_id = "target.enter";
    request.leave_schema_id = "target.leave";
    auto aliases = detail::register_mappings(context);
    std::unordered_set<std::string> parameter_registers;
    for (std::size_t index = 0U; index < context.parameters.size() && index < 4U; ++index) {
        std::optional<std::int64_t> stack_offset;
        const auto location = detail::windows_x64_argument_location(index, context.parameters[index].floating_point,
                                                                     true, "rsp", stack_offset);
        if (!location.empty())
            parameter_registers.insert(location);
    }

    core::SnapshotCaptureSchema enter;
    enter.schema_id = request.enter_schema_id;
    enter.fingerprint = "high-pcode-enter-v1";
    enter.phase = core::SnapshotObservationPhase::target_enter;
    for (std::size_t index = 0U; index < context.parameters.size(); ++index) {
        const auto& facts = context.parameters[index];
        if (facts.width == 0U || facts.type_id.empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Snapshot target parameter facts require a type identity and width."));
        enter.bindings.push_back(detail::make_binding("target.arg." + std::to_string(index), "argument", facts, index,
                                                      true));
    }

    std::unordered_map<std::uint64_t, const core::DecompilationPcodeOperationProvenance*> operations_by_sequence;
    for (const auto& operation : decompilation.pcode_provenance)
        operations_by_sequence.emplace(operation.sequence, std::addressof(operation));
    std::unordered_map<std::uint32_t, const core::DecompilationVarnodeProvenance*> values_by_id;
    for (const auto& value : decompilation.varnode_provenance)
        values_by_id.emplace(value.create_index, std::addressof(value));
    detail::MemoryAccessMap memory_accesses;
    std::map<std::uint64_t, std::vector<detail::MemoryAccess>> call_result_accesses;
    std::vector<const core::DecompilationPcodeOperationProvenance*> calls;
    std::vector<const core::DecompilationPcodeOperationProvenance*> returns;

    for (const auto& operation : decompilation.pcode_provenance) {
        // Native High-Pcode stores the canonical Sleigh spelling in lowercase; keep boundary discovery tied to that
        // portable value instead of the uppercase names used in UI documentation and architecture manuals.
        if (detail::is_opcode(operation, core::PcodeOpcode::return_op)) {
            returns.push_back(std::addressof(operation));
            continue;
        }
        if (detail::is_opcode(operation, core::PcodeOpcode::call) ||
            detail::is_opcode(operation, core::PcodeOpcode::call_ind)) {
            calls.push_back(std::addressof(operation));
            continue;
        }
        const bool load = detail::is_opcode(operation, core::PcodeOpcode::load);
        const bool store = detail::is_opcode(operation, core::PcodeOpcode::store);
        if (!load && !store && !detail::is_control_flow_operation(operation)) {
            // Direct global varnodes are High-Pcode's optimized form for some source-level LOAD/STORE effects.
            auto appended = detail::append_direct_global_varnode_accesses(operation, decompilation, context,
                                                                           memory_accesses);
            if (!appended)
                return std::unexpected(appended.error());
        }
        if (!load && !store)
            continue;
        if (!operation.memory_space || (*operation.memory_space != "ram" && *operation.memory_space != "data" &&
                                        *operation.memory_space != "stack"))
            return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                     "High-Pcode memory operation uses an unsupported address space."));
        constexpr std::size_t address_input_index = 1U;
        if (operation.input_varnodes.size() <= address_input_index ||
            (store && operation.input_varnodes.size() <= 2U))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "High-Pcode memory operation is missing its address operand."));
        std::unordered_set<std::uint32_t> resolving;
        auto address = detail::resolve_value(decompilation, operation.input_varnodes[address_input_index], context,
                                             aliases, parameter_registers, resolving);
        if (address.constant)
            address.route = detail::global_route(context, *address.constant);
        if (!address.route) {
            // Recursive loop phis may obscure the byte arithmetic while still proving dependence on one pointer
            // formal. Keep this fallback bounded and only use it when that data-pointer root is unambiguous.
            auto recovered = detail::recover_unique_pointer_parameter_route(
                decompilation, operation.input_varnodes[address_input_index], context, aliases);
            if (recovered)
                address.route = std::move(recovered->first);
        }
        if (!address.route) {
            const auto address_value_id = operation.input_varnodes[address_input_index];
            const auto* address_value = detail::find_value(decompilation, address_value_id);
            const auto address_space = address_value == nullptr ? std::string_view{"unknown"}
                                                                 : std::string_view{address_value->space};
            std::string producer_details;
            // Keep an unsupported-route diagnostic actionable without dumping the entire decompilation graph.
            if (address_value != nullptr && address_value->defining_op) {
                const auto* producer = detail::find_operation(decompilation, *address_value->defining_op);
                if (producer != nullptr) {
                    producer_details = std::format(" produced by {} operation {} (opcode {}, {} input(s), output {}) with inputs",
                                                   producer->opcode, producer->sequence, producer->opcode_value,
                                                   producer->input_varnodes.size(),
                                                   producer->output_varnode ? std::to_string(*producer->output_varnode)
                                                                             : std::string{"none"});
                    producer_details += " [";
                    for (std::size_t index = 0U; index < producer->input_varnodes.size() && index < 8U; ++index) {
                        if (index != 0U)
                            producer_details += ", ";
                        const auto* input = detail::find_value(decompilation, producer->input_varnodes[index]);
                        producer_details += input == nullptr
                                                ? std::format("{}<missing>", producer->input_varnodes[index])
                                                : std::format("{}<{}+0x{:X}/{}>", producer->input_varnodes[index],
                                                              input->space, input->offset, input->size);
                    }
                    producer_details += "]";
                }
            }
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::unsupported,
                std::format("A High-Pcode LOAD or STORE address cannot be rooted in an entry argument, stack slot, or same-image global (operation {}, address value {} in {} space{}).",
                            operation.sequence, address_value_id, address_space, producer_details),
                "Inspect the unsupported address provenance and add a supported register/global mapping or bounded schema."));
        }
        const auto value_width = load
                                     ? (operation.output_varnode && values_by_id.contains(*operation.output_varnode)
                                            ? values_by_id.at(*operation.output_varnode)->size
                                            : 0U)
                                     : (operation.input_varnodes.size() > 2U &&
                                                values_by_id.contains(operation.input_varnodes[2])
                                            ? values_by_id.at(operation.input_varnodes[2])->size
                                            : 0U);
        if (value_width == 0U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "High-Pcode memory operation has no known access width."));
        if (address.route->dynamic_index && address.route->dynamic_index_value) {
            std::unordered_set<std::uint32_t> index_walk;
            address.route->count_parameter_index = detail::count_parameter_from_index(
                decompilation, *address.route->dynamic_index_value, context, aliases, index_walk);
        }
        const auto key = detail::route_key(*address.route);
        if (address.route->after_call_sequence) {
            call_result_accesses[*address.route->after_call_sequence].emplace_back(
                std::move(*address.route), value_width, load, store, key);
        } else {
            memory_accesses[key].emplace_back(std::move(*address.route), value_width, load, store, key);
        }
    }

    for (const auto& callee : context.callees) {
        const bool is_direct_call_target = std::ranges::any_of(calls, [&](const auto* operation) {
            if (operation->call_target_address == callee.pcode_target_address)
                return true;
            if (operation->input_varnodes.empty())
                return false;
            const auto* target_value = detail::find_value(decompilation, operation->input_varnodes.front());
            if (target_value != nullptr && target_value->space == "const" &&
                target_value->offset == callee.pcode_target_address)
                return true;
            if (!callee.call_target_parameter_index ||
                !detail::is_opcode(*operation, core::PcodeOpcode::call_ind))
                return false;
            std::unordered_set<std::uint32_t> active;
            const auto parameter_index = detail::parameter_index_from_value(
                decompilation, operation->input_varnodes.front(), context, aliases, active);
            return parameter_index == callee.call_target_parameter_index;
        });
        if (!is_direct_call_target || !callee.decompilation)
            continue;
        auto callee_context = context;
        callee_context.recording = request;
        callee_context.recording.target_key = callee.callee_key;
        callee_context.recording.target = callee.identity;
        callee_context.module = callee.identity.module;
        callee_context.parameters = callee.parameters;
        callee_context.result = callee.result;
        callee_context.callees.clear();
        auto globals = detail::global_memory_accesses(*callee.decompilation, callee_context, aliases);
        if (!globals)
            return std::unexpected(globals.error());
        for (auto& [key, accesses] : *globals) {
            auto& target_accesses = memory_accesses[key];
            target_accesses.insert(target_accesses.end(), std::make_move_iterator(accesses.begin()),
                                   std::make_move_iterator(accesses.end()));
        }
    }

    // A CALL may mutate any caller-visible object through an argument or a global, and the target DFG contains no
    // summary of those effects. Keep declared caller cells writable across calls; the recorder still stores only
    // bytes that actually differ at each boundary, so this widens permissions without bloating the snapshot.
    const bool may_have_callee_memory_effects = !calls.empty();
    for (auto& [key, accesses] : memory_accesses) {
        static_cast<void>(key);
        if (!may_have_callee_memory_effects)
            continue;
        for (auto& access : accesses)
            std::get<3>(access) = true;
    }

    std::unordered_map<std::string, std::vector<core::SnapshotCellSchema>> cells_by_object;
    std::size_t object_index{};
    for (auto& [key, accesses] : memory_accesses) {
        const auto object_id = "target.memory." + std::to_string(object_index++);
        const bool object_may_be_written = std::ranges::any_of(accesses, [](const auto& access) {
            return std::get<3>(access);
        });
        if (object_may_be_written) {
            // Cells share one pinned address recipe, and High-Pcode can promote writes to only the SSA version of
            // one field. Keep the entire object writable once any field in that view is proven to change so an
            // adjacent alias or promoted field cannot be rejected as a read-only mutation at runtime.
            for (auto& access : accesses)
                std::get<3>(access) = true;
        }
        auto memory_object = detail::make_memory_object(accesses, context, object_id, "target.arg.");
        if (!memory_object)
            return std::unexpected(memory_object.error());
        auto [object, cells] = std::move(*memory_object);
        enter.objects.push_back(std::move(object));
        enter.cells.insert(enter.cells.end(), cells.begin(), cells.end());
        cells_by_object.emplace(object_id, std::move(cells));
    }

    core::SnapshotCaptureSchema leave;
    leave.schema_id = request.leave_schema_id;
    leave.fingerprint = "high-pcode-leave-v1";
    leave.phase = core::SnapshotObservationPhase::target_leave;
    if (context.result && context.result->width != 0U) {
        if (context.result->type_id.empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Snapshot target result facts require a type identity."));
        leave.bindings.push_back(detail::make_binding("target.result", "result", *context.result, 0U, false));
    }
    for (const auto& object : enter.objects) {
        auto [output_object, output_cells] = detail::make_leave_memory_object(object, cells_by_object.at(object.object_id),
                                                                               enter.schema_id);
        if (!output_cells.empty()) {
            leave.objects.push_back(std::move(output_object));
            leave.cells.insert(leave.cells.end(), output_cells.begin(), output_cells.end());
        }
    }

    std::ranges::sort(calls, [](const auto* left, const auto* right) {
        return std::tie(left->address, left->sequence) < std::tie(right->address, right->sequence);
    });
    std::ranges::sort(returns, [](const auto* left, const auto* right) {
        return std::tie(left->address, left->sequence) < std::tie(right->address, right->sequence);
    });
    std::optional<std::uint64_t> previous_return_address;
    for (const auto* operation : returns) {
        if (previous_return_address == operation->address)
            continue;
        previous_return_address = operation->address;
        const auto selector = detail::selector_for_address(context, operation->address);
        if (!selector)
            return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                     "A target RETURN instruction is outside its selected image."));
        request.return_sites.push_back(*selector);
    }
    if (request.return_sites.empty())
        return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                 "High-Pcode graph contains no target RETURN boundary."));

    std::unordered_set<std::uint64_t> call_addresses;
    const HighPcodeSnapshotCallee* unique_traced_callback{};
    bool multiple_traced_callbacks{};
    for (const auto& candidate : context.callees) {
        if (!candidate.call_target_parameter_index)
            continue;
        if (unique_traced_callback != nullptr) {
            multiple_traced_callbacks = true;
            break;
        }
        unique_traced_callback = std::addressof(candidate);
    }
    for (std::size_t ordinal = 0U; ordinal < calls.size(); ++ordinal) {
        const auto* operation = calls[ordinal];
        if (!call_addresses.insert(operation->address).second)
            continue;
        const auto call_selector = detail::selector_for_address(context, operation->address);
        const auto length = detail::instruction_length(decompilation, operation->address);
        if (!call_selector || !length || operation->address > std::numeric_limits<std::uint64_t>::max() - *length)
            return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                     "A High-Pcode CALL site has no stable instruction continuation."));
        const auto continuation = detail::selector_for_address(context, operation->address + *length);
        if (!continuation)
            return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                     "A CALL continuation falls outside the selected image."));
        const HighPcodeSnapshotCallee* callee{};
        if (operation->call_target_address) {
            const auto found = std::ranges::find(context.callees, *operation->call_target_address,
                                                  &HighPcodeSnapshotCallee::pcode_target_address);
            if (found != context.callees.end())
                callee = std::addressof(*found);
        }
        if (callee == nullptr && !operation->input_varnodes.empty()) {
            const auto* target_value = detail::find_value(decompilation, operation->input_varnodes.front());
            if (target_value != nullptr && target_value->space == "const") {
                const auto found = std::ranges::find(context.callees, target_value->offset,
                                                     &HighPcodeSnapshotCallee::pcode_target_address);
                if (found != context.callees.end())
                    callee = std::addressof(*found);
            }
            if (callee == nullptr && detail::is_opcode(*operation, core::PcodeOpcode::call_ind)) {
                std::unordered_set<std::uint32_t> active;
                const auto parameter_index = detail::parameter_index_from_value(
                    decompilation, operation->input_varnodes.front(), context, aliases, active);
                if (parameter_index && *parameter_index < context.parameters.size() &&
                    context.parameters[*parameter_index].code_pointer) {
                    const auto found = std::ranges::find_if(context.callees, [&](const auto& candidate) {
                        return candidate.call_target_parameter_index == parameter_index;
                    });
                    if (found != context.callees.end())
                        callee = std::addressof(*found);
                }
                // Some native graphs retain the callback formal as CALLIND's display/input value but omit its
                // HighSymbol provenance after loop lowering. When the trace supplied exactly one same-image
                // callback, use it as the candidate for unresolved CALLIND sites; TTD validates each actual
                // destination against that identity before the schema is committed.
                if (callee == nullptr && unique_traced_callback != nullptr && !multiple_traced_callbacks)
                    callee = unique_traced_callback;
            }
        }
        core::SnapshotCallSiteSchema site;
        site.site_key = "call." + std::to_string(operation->address - decompilation.function.entry.offset);
        site.instruction = *call_selector;
        site.continuation = *continuation;
        site.mode = callee == nullptr ? core::SnapshotCallMode::passthrough : core::SnapshotCallMode::mock;
        if (const auto result_accesses = call_result_accesses.find(operation->sequence);
            result_accesses != call_result_accesses.end()) {
            const auto schema_id = "target." + site.site_key + ".after_call";
            core::SnapshotCaptureSchema post_call;
            post_call.schema_id = schema_id;
            post_call.fingerprint = "high-pcode-call-result-v1";
            post_call.phase = core::SnapshotObservationPhase::after_call;
            auto accesses = result_accesses->second;
            // The result pointer can be followed at this boundary, but its allocation extent is not statically known.
            // Retain the configured bounded-window policy instead of reading a volatile pre-call count register.
            for (auto& access : accesses) {
                std::get<0>(access).count_parameter_index.reset();
                // Any later direct call can mutate an object retained from an earlier result, even if High-Pcode
                // records only the load side of that alias in the target function's own graph.
                if (may_have_callee_memory_effects)
                    std::get<3>(access) = true;
            }
            auto memory = detail::make_memory_object(accesses, context,
                                                      "target." + site.site_key + ".memory.0", "");
            if (!memory)
                return std::unexpected(memory.error());
            auto [object, cells] = std::move(*memory);
            post_call.objects.push_back(std::move(object));
            post_call.cells = std::move(cells);
            site.post_call_schema_id = schema_id;
            request.schemas.push_back(std::move(post_call));
        }
        if (callee != nullptr) {
            if (callee->callee_key.empty() || callee->identity.module.empty())
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Known callee metadata requires a stable key and module identity."));
            site.callee_key = callee->callee_key;
            // Repeated CALL instructions to one callee share one declaration; duplicating its schema IDs would make
            // an otherwise valid multi-call function fail recorder validation before the first invocation runs.
            if (std::ranges::none_of(request.callees, [&](const auto& existing) {
                    return existing.callee_key == callee->callee_key;
                })) {
                const auto callee_enter_id = callee->callee_key + ".enter";
                const auto callee_leave_id = callee->callee_key + ".leave";
                core::SnapshotCalleeSchema callee_schema{.callee_key = callee->callee_key,
                                                          .identity = callee->identity,
                                                          .enter_schema_id = callee_enter_id,
                                                          .leave_schema_id = callee_leave_id};
                request.callees.push_back(std::move(callee_schema));

                core::SnapshotCaptureSchema callee_enter;
                callee_enter.schema_id = callee_enter_id;
                callee_enter.fingerprint = "high-pcode-callee-enter-v1";
                callee_enter.phase = core::SnapshotObservationPhase::before_call;
                auto callee_parameter_facts = callee->parameters;
                for (std::size_t parameter_index = 0U; parameter_index < callee_parameter_facts.size();
                     ++parameter_index) {
                    auto& facts = callee_parameter_facts[parameter_index];
                    if (facts.width == 0U || facts.type_id.empty())
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::invalid_argument,
                            "Known callee parameter facts require type identities and widths."));

                    std::optional<std::size_t> caller_pointer_parameter;
                    if (operation->input_varnodes.size() > parameter_index + 1U) {
                        std::unordered_set<std::uint32_t> argument_walk;
                        const auto origin = detail::parameter_index_from_value(
                            decompilation, operation->input_varnodes[parameter_index + 1U], context, aliases,
                            argument_walk);
                        if (origin && *origin < context.parameters.size() && context.parameters[*origin].pointer &&
                            !context.parameters[*origin].code_pointer)
                            caller_pointer_parameter = *origin;
                    }
                    std::string caller_pointer_root_key;
                    if (caller_pointer_parameter) {
                        std::optional<std::int64_t> target_stack_offset;
                        const auto target_register = detail::windows_x64_argument_location(
                            *caller_pointer_parameter, context.parameters[*caller_pointer_parameter].floating_point,
                            true, request.abi.stack_pointer_register, target_stack_offset);
                        detail::AddressRoute target_root;
                        target_root.base.root.kind = core::SnapshotAddressRootKind::register_value;
                        if (!target_register.empty()) {
                            target_root.base.root.register_name = target_register;
                        } else {
                            target_root.base.root.register_name = request.abi.stack_pointer_register;
                            target_root.base.steps.push_back(core::SnapshotAddressStep{
                                core::SnapshotAddressStepKind::add_offset, *target_stack_offset});
                            target_root.base.steps.push_back(core::SnapshotAddressStep{
                                core::SnapshotAddressStepKind::dereference_pointer, 0});
                        }
                        caller_pointer_root_key = detail::route_key(target_root);
                    }
                    // Register positions are reused at every CALL. Inherit an array shape only when SSA traces
                    // this exact callee argument back to the same data-pointer formal that owns the array route.
                    const auto matching_array_access = caller_pointer_parameter &&
                                                               facts.width == request.abi.pointer_bytes
                        ? std::ranges::find_if(memory_accesses, [&](const auto& entry) {
                              return std::ranges::any_of(entry.second, [&](const auto& access) {
                                  const auto& route = std::get<0>(access);
                                  return route.dynamic_index &&
                                         detail::route_key(route) == caller_pointer_root_key;
                              });
                          })
                        : memory_accesses.end();
                    if (matching_array_access != memory_accesses.end()) {
                        // The exact CALL operand and target parameter route jointly prove that this callee receives
                        // the caller's array pointer; other values in the same positional register are unrelated.
                        facts.pointer = true;
                        facts.address_or_bytes = false;
                        facts.code_pointer = false;
                        facts.pointee_is_array = true;
                        facts.pointee_read = false;
                        facts.pointee_write = false;
                        std::optional<std::size_t> target_count_parameter;
                        for (const auto& access : matching_array_access->second) {
                            const auto& route = std::get<0>(access);
                            if (!route.dynamic_index)
                                continue;
                            facts.pointee_element_width = std::max(facts.pointee_element_width,
                                                                   std::max(1U, route.stride));
                            facts.pointee_read = facts.pointee_read || std::get<2>(access);
                            facts.pointee_write = facts.pointee_write || std::get<3>(access);
                            if (!target_count_parameter)
                                target_count_parameter = route.count_parameter_index;
                            else if (route.count_parameter_index != target_count_parameter)
                                target_count_parameter.reset();
                        }

                        if (target_count_parameter && *target_count_parameter < context.parameters.size()) {
                            // Pair the count only when the CALL operand's SSA chain identifies the target count
                            // formal; positional-register equality alone is unsafe after the caller reuses a register.
                            std::optional<std::size_t> callee_count_parameter;
                            if (operation->input_varnodes.size() >= callee_parameter_facts.size() + 1U) {
                                for (std::size_t candidate = 0U; candidate < callee_parameter_facts.size();
                                     ++candidate) {
                                    std::unordered_set<std::uint32_t> argument_walk;
                                    const auto origin = detail::parameter_index_from_value(
                                        decompilation, operation->input_varnodes[candidate + 1U], context, aliases,
                                        argument_walk);
                                    if (origin == target_count_parameter) {
                                        callee_count_parameter = candidate;
                                        break;
                                    }
                                }
                            }
                            if (callee_count_parameter)
                                facts.pointee_count_parameter_index = callee_count_parameter;
                        }
                    }
                    callee_enter.bindings.push_back(detail::make_binding(
                        callee->callee_key + ".arg." + std::to_string(parameter_index), "argument", facts,
                        parameter_index, false));
                    if (!facts.pointer || facts.pointee_element_width == 0U)
                        continue;
                    std::optional<std::int64_t> stack_offset;
                    const auto pointer_register = detail::windows_x64_argument_location(parameter_index, false, false,
                                                                                         "rsp", stack_offset);
                    core::SnapshotAddressRoot root;
                    if (pointer_register.empty()) {
                        root.kind = core::SnapshotAddressRootKind::register_value;
                        root.register_name = request.abi.stack_pointer_register;
                    } else {
                        root.kind = core::SnapshotAddressRootKind::register_value;
                        root.register_name = pointer_register;
                    }
                    core::SnapshotAddressExpression base{std::move(root), {}};
                    if (stack_offset) {
                        base.steps.push_back(core::SnapshotAddressStep{core::SnapshotAddressStepKind::add_offset,
                                                                       *stack_offset});
                        base.steps.push_back(core::SnapshotAddressStep{
                            core::SnapshotAddressStepKind::dereference_pointer, 0});
                    }
                    const auto object_id = callee->callee_key + ".arg_memory." + std::to_string(parameter_index);
                    const auto stride = std::max(1U, facts.pointee_element_width);
                    const auto dynamic = facts.pointee_is_array;
                    const auto count_binding_id = facts.pointee_count_parameter_index
                                                      ? callee->callee_key + ".arg." +
                                                            std::to_string(*facts.pointee_count_parameter_index)
                                                      : std::string{};
                    core::SnapshotObjectSchema object{
                        .object_id = object_id,
                        .base = std::move(base),
                        .extent_kind = dynamic ? (count_binding_id.empty()
                                                      ? core::SnapshotExtentKind::configured_window
                                                      : core::SnapshotExtentKind::count_binding)
                                               : core::SnapshotExtentKind::fixed,
                        .fixed_bytes = dynamic ? 0U : stride,
                        .count_binding_id = count_binding_id,
                        .element_stride = stride,
                        .maximum_elements = request.limits.default_array_elements,
                        .alignment = 1U,
                        .on_null = core::SnapshotNullPolicy::absent};
                    callee_enter.objects.push_back(object);
                    callee_enter.cells.push_back(core::SnapshotCellSchema{
                        .cell_id = object_id + ".value",
                        .object_id = object_id,
                        .element_width = stride,
                        .count_kind = dynamic ? (count_binding_id.empty() ? core::SnapshotCountKind::configured
                                                                          : core::SnapshotCountKind::binding)
                                              : core::SnapshotCountKind::fixed,
                        .fixed_count = 1U,
                        .count_binding_id = count_binding_id,
                        .maximum_count = request.limits.default_array_elements,
                        .stride = stride,
                        .read = facts.pointee_read,
                        .write = facts.pointee_write});
                }
                if (callee->decompilation) {
                    auto callee_context = context;
                    callee_context.recording = request;
                    callee_context.recording.target_key = callee->callee_key;
                    callee_context.recording.target = callee->identity;
                    callee_context.module = callee->identity.module;
                    callee_context.parameters = callee_parameter_facts;
                    callee_context.result = callee->result;
                    callee_context.callees.clear();
                    auto globals = detail::global_memory_accesses(*callee->decompilation, callee_context, aliases);
                    if (!globals)
                        return std::unexpected(globals.error());
                    std::size_t global_ordinal{};
                    for (auto& [key, accesses] : *globals) {
                        static_cast<void>(key);
                        const auto object_id = callee->callee_key + ".global_memory." +
                                               std::to_string(global_ordinal++);
                        auto global = detail::make_memory_object(accesses, callee_context, object_id,
                                                                 callee->callee_key + ".arg.");
                        if (!global)
                            return std::unexpected(global.error());
                        auto [object, cells] = std::move(*global);
                        callee_enter.objects.push_back(std::move(object));
                        callee_enter.cells.insert(callee_enter.cells.end(), cells.begin(), cells.end());
                    }
                }
                core::SnapshotCaptureSchema callee_leave;
                callee_leave.schema_id = callee_leave_id;
                callee_leave.fingerprint = "high-pcode-callee-leave-v1";
                callee_leave.phase = core::SnapshotObservationPhase::after_call;
                if (callee->result && callee->result->width != 0U)
                    callee_leave.bindings.push_back(detail::make_binding(callee->callee_key + ".result", "result",
                                                                          *callee->result, 0U, false));
                for (const auto& object : callee_enter.objects) {
                    const auto output = detail::make_leave_memory_object(object, callee_enter.cells,
                                                                          callee_enter.schema_id);
                    if (!output.second.empty()) {
                        callee_leave.objects.push_back(output.first);
                        callee_leave.cells.insert(callee_leave.cells.end(), output.second.begin(), output.second.end());
                    }
                }
                request.schemas.push_back(std::move(callee_enter));
                request.schemas.push_back(std::move(callee_leave));
            }
        }
        request.call_sites.push_back(std::move(site));
    }

    request.schemas.push_back(std::move(enter));
    request.schemas.push_back(std::move(leave));
    return request;
}

/// Builds schemas from High-Pcode and delegates one invocation to the provider-independent recording implementation.
/// @param session Debugger provider used for execution and state reads.
/// @param decompilation Completed target High-Pcode graph and instruction provenance.
/// @param context Target ABI/module metadata and any direct-callee identities known to the project.
/// @return Portable invocation snapshot after the debugger confirms the selected activation returned.
/// @errors Returns schema-analysis failures and recorder/provider failures unchanged.
core::Result<core::SchemaFunctionSnapshot>
HighPcodeSnapshotService::record(core::contracts::IBaseDebugSession& session,
                                 const core::Decompilation& decompilation,
                                 HighPcodeSnapshotContext context) const {
    namespace detail = high_pcode_schema_detail;
    telemetry::Span span{"test_snapshot.high_pcode_record", context.recording.operation_id,
                         telemetry::SpanKind::internal, "test_snapshots"};
    span.attribute("recode.test_snapshot.high_pcode.operation_count",
                   static_cast<std::int64_t>(decompilation.high_pcode.size()));
    span.attribute("recode.test_snapshot.high_pcode.call_count",
                   static_cast<std::int64_t>(std::ranges::count_if(decompilation.pcode_provenance, [](const auto& op) {
                       return detail::is_opcode(op, core::PcodeOpcode::call) ||
                              detail::is_opcode(op, core::PcodeOpcode::call_ind);
                   })));
    auto request = prepare(decompilation, std::move(context));
    if (!request) {
        span.fail("High-Pcode snapshot schema preparation failed");
        span.attribute("recode.test_snapshot.failure_code",
                       static_cast<std::int64_t>(static_cast<std::uint16_t>(request.error().code)));
        return std::unexpected(request.error());
    }
    return record(session, *request);
}

/// Records one invocation from a previously prepared request so repeated target visits reuse the schema analysis.
/// @param session Debugger provider used for execution and state reads.
/// @param request Caller-owned request prepared from a completed High-Pcode SSA graph.
/// @return Portable invocation snapshot after the debugger confirms the selected activation returned.
/// @errors Returns recorder validation failures and provider execution/read diagnostics unchanged.
core::Result<core::SchemaFunctionSnapshot>
HighPcodeSnapshotService::record(core::contracts::IBaseDebugSession& session,
                                 const core::SnapshotRecordingRequest& request) const {
    telemetry::Span span{"test_snapshot.record_prepared", request.operation_id, telemetry::SpanKind::internal,
                         "test_snapshots"};
    span.attribute("recode.test_snapshot.schema_count", static_cast<std::int64_t>(request.schemas.size()));
    span.attribute("recode.test_snapshot.call_site_count", static_cast<std::int64_t>(request.call_sites.size()));
    SchemaFunctionSnapshotRecorder recorder;
    auto result = recorder.record(session, request);
    if (!result) {
        span.fail("Prepared snapshot recording failed");
        span.attribute("recode.test_snapshot.failure_code",
                       static_cast<std::int64_t>(static_cast<std::uint16_t>(result.error().code)));
        return std::unexpected(result.error());
    }
    span.result("recorded");
    return result;
}

} // namespace recode::services::test_snapshots
