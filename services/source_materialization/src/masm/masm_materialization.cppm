// Module purpose: This module renders independently assemblable MASM companions from bounded instruction and
// initializer snapshots. Runtime owns indexed capture, symbol lookup, freshness, and publication.
export module recode.source_materialization.masm;

import std;
import recode.source_materialization.masm.data_sections;
export import recode.source_materialization.masm.reference_resolver;
import recode.core.address;
import recode.core.diagnostics;
import recode.core.memory_region;
import recode.core.reference;
import recode.core.source_materialization;
import recode.core.function;
import recode.core.instruction;
import recode.core.contracts.project_query;

export namespace recode::source_materialization::masm {

/// One captured instruction boundary. Assembly text is the source for MASM instruction emission; encoded bytes also
/// preserve the exact length of instructions, such as multi-byte NOPs, that MASM may otherwise canonicalize.
struct Instruction final {
    core::Address address;
    std::vector<std::uint8_t> bytes;
    std::string assembly;
    std::optional<core::Address> branch_target;
    std::vector<ResolvedReference> references;
};

/// A byte interval inside one selected function body that has no captured instruction ownership.
struct InstructionGap final {
    std::size_t function_index{};
    core::Address start;
    core::Address end_exclusive;
};

/// A complete original PE runtime interval. Both endpoints are independent symbols, but
/// their existence alone does not prove that all intervening machine code was captured.
struct RuntimeCodeInterval final {
    core::Address begin;
    core::Address end_exclusive;
};

/// Selected data bytes that lie inside an executable runtime interval. They remain at
/// their original offsets in the emitted code section, while their global definition is
/// materialized independently through the ordinary data-source path.
struct EmbeddedData final {
    core::Address address;
    std::vector<std::uint8_t> bytes;
};

/// An original runtime-function prefix whose instruction boundaries are part of the copied
/// unwind metadata. End is exclusive. V2 may protect the complete interval for epilog offsets.
struct UnwindLayoutConstraint final {
    core::Address begin;
    core::Address end_exclusive;
    std::vector<std::uint8_t> operation_end_offsets;
};

/// Definition member owned by one generated implementation file.
struct Function final {
    std::string entity_id;
    std::string display_name;
    std::string msvc_link_name;
    std::vector<Instruction> instructions;
    /// Public source definitions participate in the MSVC link-name ABI; captured private code remains local to this object.
    bool public_definition{true};
    /// Emits this private body even when no captured operand references it (for function-only assembly artifacts).
    bool emit_private_definition{};
    /// Exclusive boundaries of original owned body ranges. These are source-address identities,
    /// not offsets to add to a relocated procedure. The renderer exports zero-size labels only at
    /// actual emitted instruction ends; it must never invent a boundary in an undecoded byte range.
    std::vector<core::Address> code_end_boundaries;
    /// Starts of the same owned ranges. Export separate anchors at actual instruction starts,
    /// even if the main procedure symbol happens to be emitted at another fragment.
    std::vector<core::Address> code_start_boundaries;
    std::vector<UnwindLayoutConstraint> unwind_layout_constraints;
    /// Full interval coverage is required even when UNWIND_INFO has no prolog operations.
    std::vector<RuntimeCodeInterval> runtime_code_intervals;
    /// Selected data roots embedded in executable PE ranges, retained to preserve original offsets.
    std::vector<EmbeddedData> embedded_data;
};

/// One source-owned global whose definition must be present in an assembly-only build.
/// The byte extent can include the adjacent mapped data used by an address-based reference.
struct GlobalDefinition final {
    core::Address source_address; ///< Address of the first byte in the imported image.
    std::string msvc_link_name; ///< Exact COFF linker symbol used by C++ and MASM references.
    std::vector<std::uint8_t> bytes; ///< Captured initializer bytes for this definition and its owned extent.
    std::uint32_t alignment{1U}; ///< Power-of-two alignment of the emitted label.
    bool writable{}; ///< Whether the source region permits writes.
};

/// One bounded private snapshot of image storage, including data read out of executable sections.
struct ReadOnlyData final {
    core::Address source_address; ///< First byte in the imported image.
    std::string label; ///< Private assembly identity referenced by the original operands.
    std::vector<std::uint8_t> bytes; ///< Original storage; relocation slots override these bytes.
    std::uint32_t alignment{1U}; ///< Power-of-two alignment of the private label.
    std::vector<MemoryRelocation> relocations; ///< Non-overlapping fields ordered by byte offset.
    bool switch_table{}; ///< Proven DWORD dispatch table, rather than a byte-typed storage label.
};

/// Exact numeric token that names a referenced memory base in decoded x86 operands.
struct MemoryOperand final {
    std::size_t literal_start{}; ///< Offset in the original assembly string.
    std::size_t literal_length{}; ///< Length of the address token to replace, excluding the operand expression.
    std::size_t width{}; ///< Explicit Listing operand width in bytes; zero when unavailable.
    std::size_t operand_index{}; ///< Zero-based Listing operand position.
    bool indexed{}; ///< Other registers participate in the effective address.
    bool image_relative{}; ///< A register expression contains the referenced address minus the PE image base.
    std::string index_register; ///< Scaled register that selects an indexed element, when present.
    std::size_t index_scale{}; ///< Encoded element stride for the scaled index, when recognized.
    std::string base_register; ///< Unique unscaled x64 GPR base, when the expression has one.
    std::uint64_t literal_value{}; ///< Numeric displacement before image-base interpretation.
    bool has_unscaled_register{}; ///< Whether the address expression has an unscaled symbolic/register term.
};

/// Visits proven positive displacement tokens in structured bracket expressions.
template <typename Visitor>
inline void for_each_memory_operand(std::string_view assembly, Visitor&& visitor) {
    assembly = assembly.substr(0U, assembly.find_first_of(";#"));
    std::size_t operand_index{};
    std::size_t operand_start{};
    for (std::size_t cursor{}; cursor < assembly.size(); ++cursor) {
        if (assembly[cursor] == ',') {
            ++operand_index;
            operand_start = cursor + 1U;
        }
        if (assembly[cursor] != '[')
            continue;
        const auto end = assembly.find(']', cursor + 1U);
        if (end == std::string_view::npos)
            break;
        const auto prefix_end = cursor != 0U ? assembly.find_last_not_of(" \t", cursor - 1U)
                                             : std::string_view::npos;
        const auto parsed = references::parse_address_expression(
            assembly.substr(cursor + 1U, end - cursor - 1U));
        if (parsed && parsed->displacement && !parsed->negative &&
            (prefix_end == std::string_view::npos || assembly[prefix_end] != ':')) {
            MemoryOperand candidate{cursor + 1U + parsed->literal_offset, parsed->literal_length, 0U, operand_index};
            candidate.literal_value = *parsed->displacement;
            candidate.indexed = !parsed->base.empty() || !parsed->index.empty();
            candidate.has_unscaled_register = !parsed->base.empty();
            candidate.index_register = parsed->index;
            candidate.index_scale = parsed->scale;
            if (!parsed->ambiguous_base)
                candidate.base_register = parsed->base;
            auto prefix = std::string{assembly.substr(operand_start, cursor - operand_start)};
            std::ranges::transform(prefix, prefix.begin(), [](unsigned char c) {
                return static_cast<char>(std::toupper(c));
            });
            constexpr std::array<std::pair<std::string_view, std::size_t>, 10U> widths{{
                {"ZMMWORD PTR", 64U}, {"YMMWORD PTR", 32U}, {"XMMWORD PTR", 16U}, {"OWORD PTR", 16U},
                {"TBYTE PTR", 10U}, {"FWORD PTR", 6U}, {"QWORD PTR", 8U}, {"DWORD PTR", 4U},
                {"WORD PTR", 2U}, {"BYTE PTR", 1U},
            }};
            for (const auto& [spelling, width] : widths)
                if (prefix.find(spelling) != std::string::npos) {
                    candidate.width = width;
                    break;
                }
            if (!visitor(std::move(candidate)))
                return;
        }
        cursor = end;
    }
}

/// Finds the memory displacement that agrees with the projected target, ignoring immediates and scale factors.
/// @param assembly Decoded x86 instruction with bracketed memory expressions.
/// @param address Exact projected or independently verified base VA.
/// @param image_base Preferred PE image base, or zero if unavailable.
/// @return The unique matching memory operand, or no result when absent or ambiguous.
[[nodiscard]] inline std::optional<MemoryOperand> memory_operand(std::string_view assembly, std::uint64_t address,
                                                                std::uint64_t image_base) {
    std::optional<MemoryOperand> absolute;
    std::optional<MemoryOperand> relative;
    bool ambiguous_absolute{};
    bool ambiguous_relative{};
    for_each_memory_operand(assembly, [&](MemoryOperand candidate) {
        if (candidate.literal_value == address) {
            if (absolute)
                ambiguous_absolute = true;
            else
                absolute = std::move(candidate);
        } else if (candidate.has_unscaled_register && image_base != 0U && address >= image_base &&
                   candidate.literal_value == address - image_base) {
            if (relative)
                ambiguous_relative = true;
            else
                relative = std::move(candidate);
        }
        return true;
    });
    if (ambiguous_absolute || ambiguous_relative)
        return std::nullopt;
    if (absolute)
        return absolute;
    if (relative) {
        relative->image_relative = true;
        return relative;
    }
    return std::nullopt;
}

/// Identifies a captured control-flow edge that should resolve to a code definition or procedure label.
[[nodiscard]] inline bool is_function_reference(core::ReferenceKind kind) noexcept {
    switch (kind) {
    case core::ReferenceKind::conditional_jump:
    case core::ReferenceKind::unconditional_jump:
    case core::ReferenceKind::conditional_call:
    case core::ReferenceKind::unconditional_call:
    case core::ReferenceKind::computed_jump:
    case core::ReferenceKind::computed_call:
    case core::ReferenceKind::call_override_unconditional:
    case core::ReferenceKind::jump_override_unconditional:
    case core::ReferenceKind::callother_override_call:
    case core::ReferenceKind::callother_override_jump:
    case core::ReferenceKind::thunk:
    case core::ReferenceKind::conditional_computed_jump:
    case core::ReferenceKind::conditional_computed_call:
        return true;
    default:
        return false;
    }
}

/// Carries the location and addressing registers of an x64 jump-table load for capture and bounds checking.
struct SwitchTableBase final {
    core::Address address; ///< Original VA of the first DWORD slot.
    std::string image_base_register; ///< Register holding the image base when the indexed load executes.
    std::string index_register; ///< Register selecting the DWORD slot, not any upstream selector index.
    bool uses_reloaded_image_base{}; ///< The ADD consumes a separate image-base reload after the load.
};

/// Normalizes x86 register-width aliases so range checks can be matched to the register used by a table index.
/// A GPR alias describes the architectural parent and the width of the explicit operand.
using GprMask = std::uint16_t;

struct GprAlias final {
    std::string_view parent;
    std::uint8_t width;
    GprMask mask;
};

[[nodiscard]] inline std::string normalized_register_token(std::string_view token) {
    std::string result;
    result.reserve(token.size());
    for (const unsigned char character : token)
        if (!std::isspace(character))
            result.push_back(static_cast<char>(std::toupper(character)));
    return result;
}

[[nodiscard]] inline std::optional<GprAlias> gpr_alias(std::string_view token) {
    const auto name = normalized_register_token(token);
    // High-byte aliases share the parent of their low-byte and wider aliases.
    static constexpr std::array<std::array<std::string_view, 5>, 16> aliases{{
        {{"RAX", "EAX", "AX", "AL", "AH"}},
        {{"RBX", "EBX", "BX", "BL", "BH"}},
        {{"RCX", "ECX", "CX", "CL", "CH"}},
        {{"RDX", "EDX", "DX", "DL", "DH"}},
        {{"RSI", "ESI", "SI", "SIL", ""}},
        {{"RDI", "EDI", "DI", "DIL", ""}},
        {{"RBP", "EBP", "BP", "BPL", ""}},
        {{"RSP", "ESP", "SP", "SPL", ""}},
        {{"R8", "R8D", "R8W", "R8B", ""}},
        {{"R9", "R9D", "R9W", "R9B", ""}},
        {{"R10", "R10D", "R10W", "R10B", ""}},
        {{"R11", "R11D", "R11W", "R11B", ""}},
        {{"R12", "R12D", "R12W", "R12B", ""}},
        {{"R13", "R13D", "R13W", "R13B", ""}},
        {{"R14", "R14D", "R14W", "R14B", ""}},
        {{"R15", "R15D", "R15W", "R15B", ""}},
    }};
    static constexpr std::array<std::uint8_t, 5> widths{8U, 4U, 2U, 1U, 1U};
    if (!name.empty())
        for (std::size_t reg{}; reg < aliases.size(); ++reg)
            for (std::size_t i{}; i < aliases[reg].size(); ++i)
                if (aliases[reg][i] == name)
                    return GprAlias{aliases[reg].front(), widths[i], static_cast<GprMask>(1U << reg)};
    return std::nullopt;
}

[[nodiscard]] inline std::string canonical_gpr_register(std::string_view token) {
    if (const auto alias = gpr_alias(token))
        return std::string{alias->parent};
    return normalized_register_token(token);
}

/// Parses the first instruction token and its first two comma-separated operands without retaining comments.
[[nodiscard]] inline std::optional<std::pair<std::string_view, std::string_view>>
first_two_masm_operands(std::string_view assembly) {
    assembly = assembly.substr(0U, assembly.find_first_of(";#"));
    const auto mnemonic_end = assembly.find_first_of(" \t");
    if (mnemonic_end == std::string_view::npos)
        return std::nullopt;
    auto operands = assembly.substr(mnemonic_end);
    const auto first = operands.find_first_not_of(" \t");
    if (first == std::string_view::npos)
        return std::nullopt;
    operands.remove_prefix(first);
    const auto separator = operands.find(',');
    if (separator == std::string_view::npos)
        return std::nullopt;
    auto left = operands.substr(0U, separator);
    auto right = operands.substr(separator + 1U);
    const auto trim = [](std::string_view value) {
        const auto first_nonspace = value.find_first_not_of(" \t");
        if (first_nonspace == std::string_view::npos)
            return std::string_view{};
        const auto last_nonspace = value.find_last_not_of(" \t");
        return value.substr(first_nonspace, last_nonspace - first_nonspace + 1U);
    };
    left = trim(left);
    right = trim(right);
    if (left.empty() || right.empty())
        return std::nullopt;
    return std::pair{left, right};
}

/// Parses the immediate spelling used by common MASM and decoded-listing formats.
[[nodiscard]] inline std::optional<std::uint64_t> parse_masm_unsigned_immediate(std::string_view text) {
    return references::parse_unsigned_literal(text);
}

[[nodiscard]] inline std::string normalized_instruction_mnemonic(std::string_view assembly) {
    return normalized_register_token(assembly.substr(0U, assembly.find_first_of(" \t\r\n;#")));
}

[[nodiscard]] inline std::string_view first_masm_operand(std::string_view assembly) noexcept {
    assembly = assembly.substr(0U, assembly.find_first_of(";#"));
    const auto operation_end = assembly.find_first_of(" \t");
    if (operation_end == std::string_view::npos)
        return {};
    auto operands = assembly.substr(operation_end);
    const auto first = operands.find_first_not_of(" \t");
    if (first == std::string_view::npos)
        return {};
    operands.remove_prefix(first);
    const auto end = operands.find(',');
    auto operand = operands.substr(0U, end);
    const auto trimmed = operand.find_last_not_of(" \t");
    if (trimmed == std::string_view::npos)
        return {};
    return operand.substr(0U, trimmed + 1U);
}

[[nodiscard]] inline GprMask register_mask(std::string_view operand) {
    const auto alias = gpr_alias(operand);
    return alias ? alias->mask : GprMask{};
}

inline constexpr std::array gpr_destination_write_operations{
    std::string_view{"MOV"}, std::string_view{"MOVZX"}, std::string_view{"MOVSX"},
    std::string_view{"MOVSXD"}, std::string_view{"LEA"}, std::string_view{"ADD"},
    std::string_view{"SUB"}, std::string_view{"ADC"}, std::string_view{"SBB"},
    std::string_view{"AND"}, std::string_view{"OR"}, std::string_view{"XOR"},
    std::string_view{"INC"}, std::string_view{"DEC"}, std::string_view{"NEG"},
    std::string_view{"NOT"}, std::string_view{"SHL"}, std::string_view{"SAL"},
    std::string_view{"SHR"}, std::string_view{"SAR"}, std::string_view{"ROL"},
    std::string_view{"ROR"}, std::string_view{"BSWAP"}, std::string_view{"BTS"},
    std::string_view{"BTR"}, std::string_view{"BTC"}};

/// Identifies an explicitly written vector/FPU register without confusing data-size words such as `XMMWORD` for a
/// register. These register banks do not alias the integer GPRs tracked by image-base and index analyses.
[[nodiscard]] inline bool is_vector_or_fpu_register_token(std::string_view token) {
    const auto name = normalized_register_token(token);
    if (name == "ST")
        return true;
    constexpr std::array prefixes{std::string_view{"XMM"}, std::string_view{"YMM"},
                                  std::string_view{"ZMM"}, std::string_view{"MM"},
                                  std::string_view{"K"}, std::string_view{"ST"},
                                  std::string_view{"BND"}, std::string_view{"TMM"}};
    for (const auto prefix : prefixes) {
        if (!name.starts_with(prefix) || name.size() == prefix.size())
            continue;
        if (std::ranges::all_of(name.substr(prefix.size()), [](unsigned char value) {
                return value >= '0' && value <= '9';
            }))
            return true;
    }
    return false;
}

/// Detects vector/FPU register operands across source and destination positions, including vector operations whose
/// explicit destination is memory. Their explicit GPR destination, when present, remains available to the caller.
[[nodiscard]] inline bool has_vector_or_fpu_register_operand(std::string_view assembly) {
    assembly = assembly.substr(0U, assembly.find_first_of(";#"));
    for (std::size_t cursor{}; cursor < assembly.size();) {
        if (!std::isalnum(static_cast<unsigned char>(assembly[cursor]))) {
            ++cursor;
            continue;
        }
        const auto start = cursor++;
        while (cursor < assembly.size() && std::isalnum(static_cast<unsigned char>(assembly[cursor])))
            ++cursor;
        if (is_vector_or_fpu_register_token(assembly.substr(start, cursor - start)))
            return true;
    }
    return false;
}

/// One architectural effect summary: every established zero-extension is also a possible write.
/// Unknown effects invalidate facts but never establish them.
struct GprEffects final {
    GprMask writes{};
    GprMask zero_extends{};
};

[[nodiscard]] inline GprEffects gpr_effects(const Instruction& instruction) {
    const auto operation = normalized_instruction_mnemonic(instruction.assembly);
    constexpr auto all = std::numeric_limits<GprMask>::max();
    const auto explicit_destination = [](std::string_view operand) -> GprEffects {
        const auto alias = gpr_alias(operand);
        return alias ? GprEffects{alias->mask, alias->width == 4U ? alias->mask : GprMask{}}
                     : GprEffects{};
    };
    const auto combine = [](GprEffects left, GprEffects right) -> GprEffects {
        return {static_cast<GprMask>(left.writes | right.writes),
                static_cast<GprMask>(left.zero_extends | right.zero_extends)};
    };
    const auto accumulator = register_mask("RAX");
    const auto data = register_mask("RDX");
    const auto stack = register_mask("RSP");
    if (operation.starts_with("LOOP"))
        return {register_mask("RCX"), 0U};
    if (operation == "PUSH" || operation == "PUSHF" || operation == "PUSHFD" || operation == "PUSHFQ")
        return {stack, 0U};
    if (operation == "POP")
        return combine({stack, 0U}, explicit_destination(first_masm_operand(instruction.assembly)));
    if (operation == "POPF" || operation == "POPFD" || operation == "POPFQ")
        return {stack, 0U};
    if (operation.starts_with('J') || operation.starts_with("RET") || operation == "CMP" ||
        operation == "TEST" || operation == "BT" || operation == "NOP" || operation == "PAUSE" ||
        operation == "VZEROUPPER" || operation == "VZEROALL")
        return {};
    if (operation == "XCHG" || operation == "XADD") {
        const auto operands = first_two_masm_operands(instruction.assembly);
        return operands ? combine(explicit_destination(operands->first), explicit_destination(operands->second))
                        : GprEffects{all, 0U};
    }
    if (operation == "CDQE" || operation == "CBW")
        return {accumulator, 0U};
    if (operation == "CWDE")
        return {accumulator, accumulator};
    if (operation == "CQO" || operation == "CWD")
        return {data, 0U};
    if (operation == "CDQ")
        return {data, data};
    if (operation == "IMUL") {
        if (const auto operands = first_two_masm_operands(instruction.assembly)) {
            const auto destination = explicit_destination(operands->first);
            return destination.writes ? destination : GprEffects{all, 0U};
        }
        if (first_masm_operand(instruction.assembly).empty())
            return {all, 0U};
        return {static_cast<GprMask>(accumulator | data), 0U};
    }
    if (operation == "MUL" || operation == "DIV" || operation == "IDIV")
        return {static_cast<GprMask>(accumulator | data), 0U};
    if (operation == "CALL" || operation == "CALLQ")
        // Returning Microsoft x64 calls preserve the ABI nonvolatile registers.
        return {static_cast<GprMask>(accumulator | register_mask("RCX") | data |
                                     register_mask("R8") | register_mask("R9") |
                                     register_mask("R10") | register_mask("R11")), 0U};
    if (std::ranges::contains(gpr_destination_write_operations, operation) ||
        operation.starts_with("CMOV") || operation.starts_with("SET"))
        return explicit_destination(first_masm_operand(instruction.assembly));
    // Vector/FPU operands cannot alias GPRs. Keep the existing conservative destination-only
    // policy for Listing SIMD instructions; do not infer zero-extension from an unclassified opcode.
    if (has_vector_or_fpu_register_operand(instruction.assembly))
        return {register_mask(first_masm_operand(instruction.assembly)), 0U};
    return {all, 0U};
}

[[nodiscard]] inline GprMask gpr_write_mask(const Instruction& instruction) {
    return gpr_effects(instruction).writes;
}

[[nodiscard]] inline GprMask zero_extended_gpr_write_mask(const Instruction& instruction) {
    return gpr_effects(instruction).zero_extends;
}

/// Proves a bounded value on an equality branch that jumps past a normal range guard.
/// Only a short affine producer and exact register transfers are accepted; unknown writes and
/// alternate entries fail closed, so an unproven bypass can never enlarge a captured table.
[[nodiscard]] inline bool guarded_index_bypass_is_bounded(
    std::span<const Instruction> instructions, std::size_t compare_index, std::size_t load_index,
    std::string_view index_register, std::uint64_t maximum_index,
    std::span<const std::size_t> predecessor_counts = {}) {
    constexpr std::size_t maximum_local_distance{24U};
    const auto index = gpr_alias(index_register);
    if (!index || compare_index >= instructions.size() || load_index >= instructions.size())
        return false;
    const auto register_index = [](const GprAlias& alias) {
        return static_cast<std::size_t>(std::countr_zero(alias.mask));
    };
    const auto trim = [](std::string_view text) {
        const auto start = text.find_first_not_of(" \t");
        if (start == std::string_view::npos)
            return std::string_view{};
        const auto end = text.find_last_not_of(" \t");
        return text.substr(start, end - start + 1U);
    };
    const auto add_signed = [](std::uint64_t value, std::int64_t displacement)
        -> std::optional<std::uint64_t> {
        if (displacement >= 0) {
            const auto amount = static_cast<std::uint64_t>(displacement);
            if (value > std::numeric_limits<std::uint64_t>::max() - amount)
                return std::nullopt;
            return value + amount;
        }
        const auto amount = static_cast<std::uint64_t>(-(displacement + 1)) + 1U;
        if (value < amount)
            return std::nullopt;
        return value - amount;
    };
    const auto truncate = [](std::uint64_t value, std::uint8_t width) -> std::optional<std::uint64_t> {
        if (width == 8U)
            return value;
        if (width == 4U)
            return value & 0xFFFFFFFFU;
        return std::nullopt;
    };
    const auto is_control_flow = [](std::string_view operation) {
        return operation.starts_with('J') || operation.starts_with("LOOP") ||
               operation.starts_with("CALL") || operation.starts_with("RET") ||
               operation == "UD2" || operation == "HLT" || operation.starts_with("IRET");
    };
    const auto contiguous = [](const Instruction& previous, const Instruction& next) {
        return !previous.bytes.empty() && previous.address.space == next.address.space &&
               previous.address.offset <= std::numeric_limits<std::uint64_t>::max() - previous.bytes.size() &&
               previous.address.offset + previous.bytes.size() == next.address.offset;
    };

    const auto compare_address = instructions[compare_index].address;
    const auto first_target = compare_address.offset;
    const auto last_target = instructions[load_index].address.offset;
    std::vector<std::pair<std::size_t, std::size_t>> incoming_bypasses;
    for (std::size_t source{}; source < instructions.size(); ++source) {
        const auto& instruction = instructions[source];
        if (!instruction.branch_target || instruction.branch_target->space != compare_address.space ||
            instruction.branch_target->offset <= first_target || instruction.branch_target->offset > last_target)
            continue;
        std::optional<std::size_t> destination;
        for (auto i = compare_index + 1U; i <= load_index; ++i)
            if (instructions[i].address == *instruction.branch_target) {
                destination = i;
                break;
            }
        if (!destination || source >= compare_index ||
            normalized_instruction_mnemonic(instruction.assembly) != "JMP")
            return false;
        incoming_bypasses.emplace_back(source, *destination);
    }
    if (incoming_bypasses.empty())
        return false;
    if (!predecessor_counts.empty()) {
        if (load_index >= predecessor_counts.size())
            return false;
        for (auto i = compare_index + 1U; i <= load_index; ++i) {
            const auto expected = std::size_t{1U} + static_cast<std::size_t>(std::ranges::count_if(
                incoming_bypasses, [i](const auto& incoming) { return incoming.second == i; }));
            if (i >= predecessor_counts.size() || predecessor_counts[i] != expected)
                return false;
        }
    }

    std::size_t proven_bypasses{};
    const auto first_condition = compare_index > maximum_local_distance
        ? compare_index - maximum_local_distance : 0U;
    for (const auto& [bypass_index, destination_index] : incoming_bypasses) {
        bool bypass_proven{};
        for (auto condition_branch_index = first_condition + 1U;
             condition_branch_index < bypass_index; ++condition_branch_index) {
            const auto& condition_branch = instructions[condition_branch_index];
            const auto operation = normalized_instruction_mnemonic(condition_branch.assembly);
            if ((operation != "JNZ" && operation != "JNE") || !condition_branch.branch_target ||
                condition_branch.branch_target->space != compare_address.space || condition_branch_index == 0U)
                continue;
            std::optional<std::size_t> guarded_path_start;
            for (auto i = condition_branch_index + 1U; i <= compare_index; ++i)
                if (instructions[i].address == *condition_branch.branch_target) {
                    guarded_path_start = i;
                    break;
                }
            if (!guarded_path_start)
                continue;
            bool reaches_guard_compare{true};
            for (auto i = *guarded_path_start; i < compare_index; ++i)
                if (instructions[i].branch_target ||
                    is_control_flow(normalized_instruction_mnemonic(instructions[i].assembly)) ||
                    !contiguous(instructions[i], instructions[i + 1U])) {
                    reaches_guard_compare = false;
                    break;
                }
            if (!reaches_guard_compare)
                continue;
            const auto condition_compare_index = condition_branch_index - 1U;
            const auto& condition_compare = instructions[condition_compare_index];
            if (normalized_instruction_mnemonic(condition_compare.assembly) != "CMP")
                continue;
            const auto operands = first_two_masm_operands(condition_compare.assembly);
            const auto selector = operands ? gpr_alias(operands->first) : std::nullopt;
            const auto selector_value = operands ? parse_masm_unsigned_immediate(operands->second) : std::nullopt;
            if (!selector || !selector_value || (selector->width != 4U && selector->width != 8U))
                continue;
            bool branch_skips_condition{};
            for (const auto& source : instructions)
                if (source.branch_target && *source.branch_target == condition_branch.address) {
                    branch_skips_condition = true;
                    break;
                }
            if (branch_skips_condition)
                continue;

            // Equality on a 32-bit alias bounds its full parent only when a reaching write
            // established x64 zero-extension. A qword compare directly proves the full value.
            bool selector_is_full_value = selector->width == 8U;
            if (!selector_is_full_value) {
                const auto first_definition = condition_compare_index > maximum_local_distance
                    ? condition_compare_index - maximum_local_distance : 0U;
                for (auto i = condition_compare_index; i-- > first_definition;) {
                    const auto effects = gpr_effects(instructions[i]);
                    if (!(effects.writes & selector->mask))
                        continue;
                    selector_is_full_value = (effects.zero_extends & selector->mask) != 0U;
                    break;
                }
            }
            if (!selector_is_full_value)
                continue;

            std::optional<std::uint64_t> exact_index;
            std::size_t producer_index = condition_compare_index;
            if (selector->mask == index->mask) {
                exact_index = *selector_value;
            } else {
                const auto first_definition = condition_compare_index > maximum_local_distance
                    ? condition_compare_index - maximum_local_distance : 0U;
                bool found_definition{};
                for (auto i = condition_compare_index; i-- > first_definition;) {
                    const auto effects = gpr_effects(instructions[i]);
                    if (!(effects.writes & index->mask))
                        continue;
                    found_definition = true;
                    producer_index = i;
                    const auto destination = gpr_alias(first_masm_operand(instructions[i].assembly));
                    const auto operands_at_definition = first_two_masm_operands(instructions[i].assembly);
                    if (!destination || destination->mask != index->mask || !operands_at_definition ||
                        (destination->width != 4U && destination->width != 8U))
                        break;
                    const auto mnemonic = normalized_instruction_mnemonic(instructions[i].assembly);
                    std::uint64_t value{};
                    if (mnemonic == "MOV") {
                        const auto source = gpr_alias(trim(operands_at_definition->second));
                        if (!source || source->mask != selector->mask)
                            break;
                        if (source->width != destination->width)
                            break;
                        value = *selector_value;
                    } else if (mnemonic == "LEA") {
                        const auto expression_text = operands_at_definition->second;
                        const auto open = expression_text.find('[');
                        const auto close = open == std::string_view::npos ? std::string_view::npos
                                                                          : expression_text.find(']', open + 1U);
                        if (close == std::string_view::npos)
                            break;
                        const auto expression = references::parse_address_expression(
                            expression_text.substr(open + 1U, close - open - 1U));
                        const auto source = expression ? gpr_alias(expression->base) : std::nullopt;
                        if (!expression || !source || source->mask != selector->mask ||
                            !expression->index.empty() || expression->ambiguous_base ||
                            (expression->negative && !expression->displacement) ||
                            (expression->displacement && *expression->displacement >
                                static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())))
                            break;
                        const auto displacement = expression->displacement
                            ? static_cast<std::int64_t>(*expression->displacement) : std::int64_t{};
                        const auto adjusted = add_signed(*selector_value,
                            expression->negative ? -displacement : displacement);
                        if (!adjusted)
                            break;
                        value = *adjusted;
                    } else {
                        break;
                    }
                    exact_index = truncate(value, destination->width);
                    break;
                }
                if (!found_definition || !exact_index)
                    continue;

                // An edge entering after the chosen definition would invalidate the affine value.
                bool alternate_entry{};
                for (const auto& source : instructions)
                    if (source.branch_target && source.branch_target->space == compare_address.space &&
                        source.branch_target->offset > instructions[producer_index].address.offset &&
                        source.branch_target->offset <= instructions[condition_compare_index].address.offset &&
                        source.address.offset < instructions[producer_index].address.offset) {
                        alternate_entry = true;
                        break;
                    }
                if (alternate_entry)
                    continue;
                bool producer_chain_valid{true};
                for (auto i = producer_index; i < condition_compare_index; ++i) {
                    if (!contiguous(instructions[i], instructions[i + 1U]) ||
                        (i != producer_index && (instructions[i].branch_target ||
                         is_control_flow(normalized_instruction_mnemonic(instructions[i].assembly)) ||
                         (gpr_effects(instructions[i]).writes & index->mask)))) {
                        producer_chain_valid = false;
                        break;
                    }
                }
                if (!producer_chain_valid)
                    continue;
            }
            if (!exact_index)
                continue;

            // The equality edge is the conditional's fallthrough. Reject any second entry into
            // that short path, then transfer the exact index through recognized scalar updates.
            bool path_valid{true};
            for (const auto& source : instructions)
                if (source.branch_target && source.branch_target->space == compare_address.space &&
                    source.branch_target->offset >= instructions[condition_branch_index + 1U].address.offset &&
                    source.branch_target->offset <= instructions[bypass_index].address.offset) {
                    path_valid = false;
                    break;
                }
            const auto transfer_index = [&](const Instruction& current, std::uint64_t& value) {
                const auto mnemonic = normalized_instruction_mnemonic(current.assembly);
                if (mnemonic == "CDQE" && index->mask == register_mask("RAX")) {
                    const auto masked = value & 0xFFFFFFFFU;
                    const auto signed_value = static_cast<std::int32_t>(masked);
                    value = static_cast<std::uint64_t>(static_cast<std::int64_t>(signed_value));
                    return true;
                }
                const auto destination = gpr_alias(first_masm_operand(current.assembly));
                if (!destination || destination->mask != index->mask)
                    return false;
                const auto operands_at_instruction = first_two_masm_operands(current.assembly);
                if (mnemonic == "INC" || mnemonic == "DEC") {
                    value = mnemonic == "INC" ? value + 1U : value - 1U;
                } else if ((mnemonic == "ADD" || mnemonic == "SUB") && operands_at_instruction) {
                    const auto immediate = parse_masm_unsigned_immediate(operands_at_instruction->second);
                    if (!immediate)
                        return false;
                    value = mnemonic == "ADD" ? value + *immediate : value - *immediate;
                } else if (mnemonic == "MOV" && operands_at_instruction) {
                    const auto source = gpr_alias(trim(operands_at_instruction->second));
                    if (source && source->mask == selector->mask && source->width == destination->width)
                        value = *selector_value;
                    else if (const auto immediate = parse_masm_unsigned_immediate(operands_at_instruction->second))
                        value = *immediate;
                    else
                        return false;
                } else {
                    return false;
                }
                const auto narrowed = truncate(value, destination->width);
                if (!narrowed)
                    return false;
                value = *narrowed;
                return true;
            };
            const auto transfer_range = [&](std::size_t first, std::size_t last) {
                for (auto i = first; i < last; ++i) {
                    const auto& current = instructions[i];
                    if (current.branch_target || is_control_flow(normalized_instruction_mnemonic(current.assembly)) ||
                        i + 1U >= instructions.size() || !contiguous(current, instructions[i + 1U]))
                        return false;
                    const auto effects = gpr_effects(current);
                    if ((effects.writes & index->mask) && !transfer_index(current, *exact_index))
                        return false;
                }
                return true;
            };
            if (path_valid && transfer_range(condition_branch_index + 1U, bypass_index) &&
                transfer_range(destination_index, load_index) && *exact_index <= maximum_index) {
                bypass_proven = true;
                break;
            }
        }
        if (!bypass_proven)
            return false;
        ++proven_bypasses;
    }
    return proven_bypasses == incoming_bypasses.size();
}

/// Reads a guarded unsigned bound through a bounded straight-line suffix. Track the width of
/// each proven register value, rather than assuming a particular compiler's compare/index register pair.
[[nodiscard]] inline std::optional<std::size_t> infer_guarded_index_count(
    std::span<const Instruction> instructions, std::size_t load_index, std::string_view index_register,
    std::span<const GprMask> zero_extended_before = {},
    std::span<const std::size_t> predecessor_counts = {}) {
    constexpr std::size_t maximum_guard_distance{8U};
    constexpr std::uint64_t maximum_index_count{64U * 1024U};
    const auto index = gpr_alias(index_register);
    if (load_index >= instructions.size() || !index)
        return std::nullopt;
    const auto low_alias = [](std::string_view operand) -> std::optional<GprAlias> {
        const auto name = normalized_register_token(operand);
        if (name == "AH" || name == "BH" || name == "CH" || name == "DH")
            return std::nullopt; // High bytes are not low-width views of the parent.
        return gpr_alias(name);
    };
    const auto contiguous = [](const Instruction& previous, const Instruction& next) {
        return !previous.bytes.empty() && previous.address.space == next.address.space &&
               previous.address.offset <= std::numeric_limits<std::uint64_t>::max() - previous.bytes.size() &&
               previous.address.offset + previous.bytes.size() == next.address.offset;
    };
    const auto control_flow = [](std::string_view operation) {
        return operation.starts_with('J') || operation.starts_with("LOOP") ||
               operation.starts_with("CALL") || operation.starts_with("RET") ||
               operation == "UD2" || operation == "HLT" || operation.starts_with("IRET");
    };
    // The comparison must dominate its fallthrough suffix, including the load itself.
    const auto single_entry_suffix = [&](std::size_t first, std::size_t last) {
        for (auto i = first + 1U; i <= last; ++i) {
            if (!contiguous(instructions[i - 1U], instructions[i]))
                return false;
            if (!predecessor_counts.empty() &&
                (i >= predecessor_counts.size() || predecessor_counts[i] != 1U))
                return false;
        }
        if (!predecessor_counts.empty())
            return true;
        const auto& begin = instructions[first].address;
        const auto& finish = instructions[last].address;
        for (const auto& instruction : instructions)
            if (instruction.branch_target && instruction.branch_target->space == begin.space &&
                instruction.branch_target->offset > begin.offset &&
                instruction.branch_target->offset <= finish.offset)
                return false;
        return true;
    };
    const auto first_candidate = load_index > maximum_guard_distance ? load_index - maximum_guard_distance : 0U;
    const auto zero_extended = [&](std::size_t compare_index, const GprAlias& compared) {
        if (!zero_extended_before.empty())
            return compare_index < zero_extended_before.size() &&
                   (zero_extended_before[compare_index] & compared.mask) != 0U;
        // Standalone memory-read classification may not have CFG facts. Use a bounded reaching
        // definition with the same architectural effects and reject alternate entry points.
        for (auto i = compare_index; i > first_candidate;) {
            --i;
            if (!contiguous(instructions[i], instructions[i + 1U]))
                return false;
            const auto& instruction = instructions[i];
            const auto operation = normalized_instruction_mnemonic(instruction.assembly);
            if (control_flow(operation)) {
                if (!operation.starts_with('J') || operation.starts_with("JMP") ||
                    !instruction.branch_target ||
                    instruction.branch_target->space != instructions[compare_index].address.space ||
                    instruction.branch_target->offset <= instructions[compare_index].address.offset)
                    return false;
            }
            const auto effects = gpr_effects(instruction);
            if (effects.writes & compared.mask)
                return (effects.zero_extends & compared.mask) != 0U &&
                       single_entry_suffix(i, compare_index);
        }
        return false;
    };

    for (auto compare_index = load_index; compare_index-- > first_candidate;) {
        const auto& comparison = instructions[compare_index];
        if (normalized_instruction_mnemonic(comparison.assembly) != "CMP" || compare_index + 1U >= load_index)
            continue;
        const auto operands = first_two_masm_operands(comparison.assembly);
        if (!operands)
            continue;
        const auto compared = low_alias(operands->first);
        const auto immediate = parse_masm_unsigned_immediate(operands->second);
        if (!compared || !immediate || *immediate >= maximum_index_count)
            continue;
        const auto& branch = instructions[compare_index + 1U];
        const auto& load = instructions[load_index];
        const auto operation = normalized_instruction_mnemonic(branch.assembly);
        const bool greater = operation == "JA" || operation == "JNBE";
        const bool greater_equal = operation == "JAE" || operation == "JNB" || operation == "JNC";
        if ((!greater && !greater_equal) || !branch.branch_target ||
            branch.branch_target->space != load.address.space ||
            branch.branch_target->offset <= load.address.offset ||
            load.bytes.size() > std::numeric_limits<std::uint64_t>::max() - load.address.offset ||
            branch.branch_target->offset < load.address.offset + load.bytes.size())
            continue;
        const auto count = greater ? *immediate + 1U : *immediate;
        if (count == 0U || count > maximum_index_count)
            continue;
        const auto maximum = count - 1U;
        if (!single_entry_suffix(compare_index, load_index) &&
            !guarded_index_bypass_is_bounded(instructions, compare_index, load_index,
                                             index_register, maximum, predecessor_counts))
            continue;

        // Width of the low part known to be <= maximum, per architectural parent. A narrower
        // low view is also bounded; arbitrary high-byte views and partial writes are not inferred.
        std::array<std::uint8_t, 16U> widths{};
        const auto register_index = [](const GprAlias& alias) {
            return static_cast<std::size_t>(std::countr_zero(alias.mask));
        };
        widths[register_index(*compared)] = compared->width == 4U && zero_extended(compare_index, *compared)
            ? 8U : compared->width;
        bool valid = true;
        for (auto i = compare_index + 2U; i < load_index; ++i) {
            const auto& instruction = instructions[i];
            const auto mnemonic = normalized_instruction_mnemonic(instruction.assembly);
            if (instruction.branch_target || control_flow(mnemonic)) {
                valid = false;
                break;
            }
            const auto incoming = widths;
            const auto effects = gpr_effects(instruction);
            for (std::size_t reg{}; reg < widths.size(); ++reg)
                if (effects.writes & (GprMask{1U} << reg))
                    widths[reg] = 0U;
            auto copy = first_two_masm_operands(instruction.assembly);
            std::optional<GprAlias> destination;
            std::optional<GprAlias> source;
            if (mnemonic == "CDQE" || mnemonic == "CWDE" || mnemonic == "CBW") {
                destination = gpr_alias(mnemonic == "CDQE" ? "RAX" : mnemonic == "CWDE" ? "EAX" : "AX");
                source = gpr_alias(mnemonic == "CDQE" ? "EAX" : mnemonic == "CWDE" ? "AX" : "AL");
            } else if (copy) {
                destination = low_alias(copy->first);
                source = low_alias(copy->second);
            }
            if (!destination || !source || incoming[register_index(*source)] < source->width)
                continue;
            const bool move = mnemonic == "MOV" && destination->width == source->width;
            const bool zero_extend = mnemonic == "MOVZX" && destination->width > source->width;
            const bool sign_extend = (mnemonic == "MOVSX" || mnemonic == "MOVSXD" ||
                                      mnemonic == "CDQE" || mnemonic == "CWDE" || mnemonic == "CBW") &&
                                     destination->width > source->width && source->width < 8U &&
                                     maximum < (std::uint64_t{1U} << (source->width * 8U - 1U));
            if (move || zero_extend || sign_extend)
                widths[register_index(*destination)] = destination->width == 4U ? 8U : destination->width;
        }
        if (valid && widths[register_index(*index)] >= index->width)
            return static_cast<std::size_t>(count);
    }
    return std::nullopt;
}

/// A validated DWORD load and its zero-extending destination, independent of the following instructions.
struct RvaTableLoad {
    SwitchTableBase table;
    GprMask destination;
};

/// Reconstructs an encoded image-relative displacement when Listing has already rendered it as a symbol.
/// @param assembly Decoded instruction text containing a symbolic `IMAGEREL` displacement and scaled address terms.
/// @param encoded_rva The four-byte displacement decoded from the instruction encoding.
/// @return A copy with the symbolic displacement replaced by the encoded value, or no result when its effective-
/// address terms or relocation syntax cannot be proven.
/// @sideeffects None; the helper only creates a bounded temporary copy of the supplied instruction text.
[[nodiscard]] inline std::optional<std::string> normalize_symbolic_image_relative_displacement(
    std::string_view assembly, std::uint32_t encoded_rva) {
    const auto open = assembly.find('[');
    const auto close = open == std::string_view::npos ? std::string_view::npos : assembly.find(']', open + 1U);
    if (close == std::string_view::npos)
        return std::nullopt;

    auto expression = assembly.substr(open + 1U, close - open - 1U);
    std::string upper_expression{expression};
    std::ranges::transform(upper_expression, upper_expression.begin(), [](unsigned char character) {
        return static_cast<char>(std::toupper(character));
    });
    constexpr std::string_view modifier{"IMAGEREL"};
    const auto modifier_position = upper_expression.find(modifier);
    if (modifier_position == std::string::npos ||
        upper_expression.find(modifier, modifier_position + modifier.size()) != std::string::npos ||
        modifier_position + modifier.size() >= expression.size() ||
        !std::isspace(static_cast<unsigned char>(expression[modifier_position + modifier.size()])))
        return std::nullopt;

    auto prefix = expression.substr(0U, modifier_position);
    const auto prefix_end = prefix.find_last_not_of(" \t\r\n");
    if (prefix_end == std::string_view::npos || prefix[prefix_end] != '+')
        return std::nullopt;
    prefix = prefix.substr(0U, prefix_end);
    const auto register_terms = references::parse_address_expression(prefix);
    if (!register_terms || register_terms->negative || register_terms->displacement ||
        register_terms->base.empty() || register_terms->index.empty())
        return std::nullopt;

    auto symbolic_target = expression.substr(modifier_position + modifier.size());
    const auto target_start = symbolic_target.find_first_not_of(" \t\r\n");
    if (target_start == std::string_view::npos ||
        symbolic_target.find_first_of("[];#") != std::string_view::npos)
        return std::nullopt;

    // The instruction bytes are authoritative for the linked displacement; symbol spelling is only presentation.
    std::string normalized{assembly};
    normalized.replace(open + 1U + modifier_position, close - open - 1U - modifier_position,
                       std::format("{:x}h", encoded_rva));
    return normalized;
}

[[nodiscard]] inline std::optional<RvaTableLoad> parse_rva_table_load(
    const Instruction& load, std::uint64_t image_base) {
    if (image_base == 0U || load.bytes.size() < 6U ||
        normalized_instruction_mnemonic(load.assembly) != "MOV")
        return std::nullopt;
    const auto operands = first_two_masm_operands(load.assembly);
    const auto destination = operands ? gpr_alias(operands->first) : std::nullopt;
    if (!destination || destination->width != 4U)
        return std::nullopt;
    const auto rva = read_little_endian_dword(std::span<const std::uint8_t>{load.bytes}.last(4U));
    // A disp32 in the supported 64-bit addressing form is sign extended.
    if (rva > static_cast<std::uint32_t>(std::numeric_limits<std::int32_t>::max()) ||
        rva > std::numeric_limits<std::uint64_t>::max() - image_base)
        return std::nullopt;
    const core::Address address{load.address.space, image_base + rva};
    auto operand = memory_operand(load.assembly, address.offset, image_base);
    if (!operand)
        if (const auto normalized = normalize_symbolic_image_relative_displacement(load.assembly, rva))
            operand = memory_operand(*normalized, address.offset, image_base);
    if (!operand || !operand->image_relative || operand->width != sizeof(std::uint32_t) ||
        operand->operand_index != 1U || operand->index_scale != sizeof(std::uint32_t))
        return std::nullopt;
    const auto base = gpr_alias(operand->base_register);
    const auto index = gpr_alias(operand->index_register);
    if (!base || !index || base->width != 8U || index->width != 8U)
        return std::nullopt;
    return RvaTableLoad{{address, std::string{base->parent}, operand->index_register, false}, destination->mask};
}

/// Tracks only the values relevant to an image-relative dispatch. All bitsets describe full architectural GPRs.
struct DispatchRegisterState {
    GprMask bases{};
    GprMask rvas{};
    GprMask destinations{};
    GprMask reloaded_bases{};
    GprMask reloaded_destinations{};

    void kill(GprMask registers) noexcept {
        bases &= static_cast<GprMask>(~registers);
        rvas &= static_cast<GprMask>(~registers);
        destinations &= static_cast<GprMask>(~registers);
        reloaded_bases &= static_cast<GprMask>(~registers);
        reloaded_destinations &= static_cast<GprMask>(~registers);
    }
};

[[nodiscard]] inline DispatchRegisterState begin_rva_dispatch(const RvaTableLoad& load, GprMask incoming_bases) {
    DispatchRegisterState state;
    state.bases = incoming_bases;
    state.kill(load.destination);
    state.rvas = load.destination; // MOV r32, m32 zero-extends the table entry.
    return state;
}

/// An indirect JMP must consume a full-width register, not a direct target or memory operand.
[[nodiscard]] inline GprMask indirect_jump_register(const Instruction& instruction) {
    if (instruction.branch_target)
        return 0U;
    const auto operation = normalized_instruction_mnemonic(instruction.assembly);
    std::string operand;
    if (operation == "JMP" || operation == "JMPQ")
        operand = normalized_register_token(first_masm_operand(instruction.assembly));
    else {
        // Some Listing providers omit whitespace between JMP and its register operand.
        const auto compact = normalized_register_token(
            std::string_view{instruction.assembly}.substr(0U, instruction.assembly.find_first_of(";#")));
        if (!compact.starts_with("JMP"))
            return 0U;
        operand = compact.substr(3U);
    }
    const auto alias = gpr_alias(operand);
    return alias && alias->width == 8U ? alias->mask : GprMask{};
}

/// Parse the supported LEA arithmetic expression (two unscaled full-width registers, no displacement).
[[nodiscard]] inline std::optional<std::pair<GprMask, GprMask>>
lea_register_sum(std::string_view operand) {
    const auto normalized = normalized_register_token(operand);
    if (!normalized.starts_with('[') || !normalized.ends_with(']'))
        return std::nullopt;
    const auto expression = std::string_view{normalized}.substr(1U, normalized.size() - 2U);
    const auto plus = expression.find('+');
    if (plus == std::string_view::npos)
        return std::nullopt;
    const auto left = gpr_alias(expression.substr(0U, plus));
    const auto right = gpr_alias(expression.substr(plus + 1U));
    if (!left || !right || left->width != 8U || right->width != 8U)
        return std::nullopt;
    return std::pair{left->mask, right->mask};
}

/// Transfer semantics shared by every recognized dispatch suffix, rather than matching a fixed instruction sequence.
inline void advance_rva_dispatch(DispatchRegisterState& state, const Instruction& instruction,
                                 GprMask image_base_anchor = 0U) {
    const auto incoming = state;
    const auto operation = normalized_instruction_mnemonic(instruction.assembly);
    const auto operands = first_two_masm_operands(instruction.assembly);
    state.kill(gpr_write_mask(instruction));
    if (image_base_anchor) {
        state.kill(image_base_anchor);
        state.bases |= image_base_anchor;
        state.reloaded_bases |= image_base_anchor;
        return;
    }
    if (!operands)
        return;
    const auto destination = gpr_alias(operands->first);
    if (!destination)
        return;
    const auto source = gpr_alias(operands->second);
    const auto dest = destination->mask;
    if (operation == "MOV" && source && source->width == destination->width) {
        if (destination->width == 8U) {
            if (incoming.bases & source->mask) state.bases |= dest;
            if (incoming.destinations & source->mask) state.destinations |= dest;
            if (incoming.reloaded_bases & source->mask) state.reloaded_bases |= dest;
            if (incoming.reloaded_destinations & source->mask) state.reloaded_destinations |= dest;
        }
        if (destination->width >= 4U && (incoming.rvas & source->mask))
            state.rvas |= dest;
        return;
    }
    if (destination->width != 8U)
        return;
    std::optional<std::pair<GprMask, GprMask>> sum;
    if (operation == "ADD" && source && source->width == 8U)
        sum = std::pair{dest, source->mask};
    else if (operation == "LEA")
        sum = lea_register_sum(operands->second);
    if (!sum)
        return;
    const auto [left, right] = *sum;
    const bool left_base = (incoming.bases & left) && (incoming.rvas & right);
    const bool right_base = (incoming.bases & right) && (incoming.rvas & left);
    if (!left_base && !right_base)
        return;
    state.destinations |= dest;
    if ((left_base && (incoming.reloaded_bases & left)) || (right_base && (incoming.reloaded_bases & right)))
        state.reloaded_destinations |= dest;
}

/// Compatibility entry point for a single load/add/jump path; production discovery uses the same transfer semantics.
[[nodiscard]] inline std::optional<SwitchTableBase> resolve_switch_table_base(
    const Instruction& load, const Instruction& add, const Instruction& jump, std::uint64_t image_base,
    std::span<const std::string> reloaded_registers = {}) {
    const auto parsed = parse_rva_table_load(load, image_base);
    if (!parsed)
        return std::nullopt;
    auto state = begin_rva_dispatch(*parsed, register_mask(parsed->table.image_base_register));
    for (const auto& reg : reloaded_registers) {
        const auto mask = register_mask(reg);
        state.kill(mask);
        state.bases |= mask;
        state.reloaded_bases |= mask;
    }
    advance_rva_dispatch(state, add);
    const auto target = indirect_jump_register(jump);
    if (!(target & state.destinations))
        return std::nullopt;
    auto result = parsed->table;
    result.uses_reloaded_image_base = (target & state.reloaded_destinations) != 0U;
    return result;
}

/// Returns whether text is a bounded, lexically safe MSVC decorated linker identity.
[[nodiscard]] inline bool valid_msvc_link_name(std::string_view value) noexcept {
    return !value.empty() && value.size() <= 4096U && value.front() == '?' &&
           std::ranges::all_of(value, [](unsigned char character) {
               return (character >= 'a' && character <= 'z') || (character >= 'A' && character <= 'Z') ||
                      (character >= '0' && character <= '9') || character == '_' || character == '@' ||
                      character == '$' || character == '?';
           });
}

/// Creates the deterministic private procedure identity used by one MASM object for an unresolved code target.
[[nodiscard]] inline std::string local_function_link_name(const core::Address& address,
                                                            std::string_view database_name = {}) {
    std::string result{"?__recode_local_function_"};
    const auto append_identifier_fragment = [&result](std::string_view value) {
        for (const unsigned char character : value) {
            if ((character >= 'a' && character <= 'z') || (character >= 'A' && character <= 'Z') ||
                (character >= '0' && character <= '9') || character == '_')
                result.push_back(static_cast<char>(character));
            else if (!result.ends_with('_'))
                result.push_back('_');
            if (result.size() >= 120U)
                break;
        }
    };
    append_identifier_fragment(database_name);
    if (!database_name.empty())
        result.push_back('_');
    append_identifier_fragment(address.space.name());
    if (!result.ends_with('_'))
        result.push_back('_');
    result += std::format("{:x}", address.offset);
    result += "@@YAXXZ";
    return result;
}

/// Creates a deterministic private data label for a copied mapped range.
[[nodiscard]] inline std::string local_read_only_data_label(const core::Address& address) {
    std::string label{"L_rdata_"};
    for (const unsigned char character : address.space.name()) {
        if ((character >= 'a' && character <= 'z') || (character >= 'A' && character <= 'Z') ||
            (character >= '0' && character <= '9') || character == '_')
            label.push_back(static_cast<char>(character));
        else if (!label.ends_with('_'))
            label.push_back('_');
    }
    label += '_' + std::format("{:x}", address.offset);
    return label;
}

/// Union of compatible memory reads that require one bounded private data copy.
struct MemoryReadRequirements final {
    std::size_t width{};
    bool indexed{};
    bool address_only{};
    std::optional<std::size_t> bounded_indexed_bytes; ///< Exact span implied by a proven index guard, when known.

    void include(const MemoryReadRequirements& candidate) noexcept {
        width = std::max(width, candidate.width);
        indexed |= candidate.indexed;
        address_only |= candidate.address_only;
        if (candidate.bounded_indexed_bytes)
            bounded_indexed_bytes = std::max(bounded_indexed_bytes.value_or(0U), *candidate.bounded_indexed_bytes);
    }
};

/// Applies MASM service policy to one reference before runtime decides whether it can read/copy that address.
/// Writable, executable, unresolved, scalar, control-flow and ambiguous operand references are not data copies.
[[nodiscard]] inline std::optional<MemoryReadRequirements> classify_read_only_memory_read(
    const Instruction& instruction, const core::Reference& reference, const core::MemoryRegion& region,
    std::uint64_t image_base, std::span<const Instruction> function_instructions = {},
    std::size_t instruction_index = std::numeric_limits<std::size_t>::max()) {
    if (!reference.target || reference.external || is_function_reference(reference.kind) ||
        reference.kind == core::ReferenceKind::stack ||
        reference.kind == core::ReferenceKind::scalar || reference.kind == core::ReferenceKind::fallthrough ||
        reference.location_kind == core::ReferenceLocationKind::stack ||
        reference.location_kind == core::ReferenceLocationKind::register_location)
        return std::nullopt;
    const auto kind = core::effective_reference_kind(reference);
    if (kind == core::ReferenceKind::write || kind == core::ReferenceKind::write_indirect ||
        kind == core::ReferenceKind::read_write || kind == core::ReferenceKind::read_write_indirect)
        return std::nullopt;
    if (!region.initialized || !region.permissions.readable || region.permissions.writable)
        return std::nullopt;
    const auto operand = memory_operand(instruction.assembly, reference.target->offset, image_base);
    if (!operand || (reference.operand_index && *reference.operand_index < 4U &&
                     *reference.operand_index != operand->operand_index))
        return std::nullopt;
    const bool address_only = instruction.assembly.starts_with("LEA ");
    if (address_only || reference.target->offset == image_base || operand->width == 0U)
        return std::nullopt;
    std::optional<std::size_t> bounded_indexed_bytes;
    if (operand->indexed && !operand->index_register.empty() && operand->index_scale != 0U &&
        instruction_index < function_instructions.size()) {
        const auto count = infer_guarded_index_count(function_instructions, instruction_index, operand->index_register);
        if (count && *count != 0U && *count - 1U <=
                (std::numeric_limits<std::size_t>::max() - operand->width) / operand->index_scale)
            bounded_indexed_bytes = (*count - 1U) * operand->index_scale + operand->width;
    }
    // Executable PE regions commonly contain byte lookup maps as well as jump tables. Bounded byte maps can be
    // copied verbatim; DWORD dispatch tables require the relocation-aware switch resolver and are not raw copies.
    if (region.permissions.executable && (!bounded_indexed_bytes || operand->width != 1U || operand->index_scale != 1U))
        return std::nullopt;
    return MemoryReadRequirements{operand->width, operand->indexed, address_only, bounded_indexed_bytes};
}

/// All bounded source facts needed to materialize one `.cpp` file's `.asm` companion.
struct Input final {
    std::string implementation_relative_path;
    /// Preferred VA base from the imported PE metadata; zero means unavailable.
    std::uint64_t preferred_image_base{};
    /// Emits assembler errors as comments so incomplete but useful source remains assemblable by default.
    bool non_strict_errors{true};
    std::vector<Function> functions;
    std::vector<GlobalDefinition> global_definitions;
    std::vector<ReadOnlyData> read_only_data;
    /// Structurally identified dispatches that must bind to emitted switch storage.
    std::map<core::Address, core::Address> required_switch_tables;
    std::size_t maximum_output_bytes{96U * 1024U * 1024U};
    /// Validated dispatch edges discovered from original table bytes, including cases omitted by Listing.
    std::map<core::Address, std::vector<core::Address>> verified_dispatch_targets;
    /// Opt in to alignment-semantic changes for legacy mixed C++/ASM bodies.
    bool relax_stack_alignment{};
};

/// Captured address indexes passed from runtime so switch-table policy does not rebuild project-wide lookup state.
using InstructionLocationIndex =
    std::map<core::Address, std::vector<std::pair<std::size_t, std::size_t>>>;
using InstructionRangeIndex = std::map<core::Address, std::uint64_t>;
using ReferenceAddressIndex = std::map<core::Address, std::vector<core::Reference>>;

/// One bounded executable lookup range proven by a guarded indexed read.
struct GuardedExecutableReadRange final {
    std::size_t function_index{};
    core::Address source;
    core::Address target;
    std::size_t byte_count{};
};

/// Finds finite byte lookup tables referenced by captured instructions in executable image regions.
/// Runtime supplies only bounded instructions, references, and mapped-region facts; this policy performs no reads.
[[nodiscard]] inline std::vector<GuardedExecutableReadRange> detect_guarded_executable_read_ranges(
    const Input& input, const InstructionLocationIndex& instruction_locations,
    const ReferenceAddressIndex& references_by_address,
    const std::map<core::Address, core::MemoryRegion>& regions_by_target) {
    std::map<std::pair<std::size_t, core::Address>, GuardedExecutableReadRange> ranges;
    for (const auto& [source, references] : references_by_address) {
        const auto locations = instruction_locations.find(source);
        if (locations == instruction_locations.end())
            continue;
        for (const auto& reference : references) {
            if (!reference.target)
                continue;
            const auto region = regions_by_target.find(*reference.target);
            if (region == regions_by_target.end() || reference.target->space != region->second.range.start.space ||
                reference.target->space != region->second.range.end.space ||
                reference.target->offset < region->second.range.start.offset ||
                reference.target->offset > region->second.range.end.offset)
                continue;
            for (const auto& [function_index, instruction_index] : locations->second) {
                if (function_index >= input.functions.size() ||
                    instruction_index >= input.functions[function_index].instructions.size())
                    continue;
                const auto& instructions = input.functions[function_index].instructions;
                const auto requirements = classify_read_only_memory_read(
                    instructions[instruction_index], reference, region->second,
                    input.preferred_image_base, instructions, instruction_index);
                if (!requirements || !requirements->bounded_indexed_bytes ||
                    *requirements->bounded_indexed_bytes == 0U ||
                    *requirements->bounded_indexed_bytes - 1U >
                        region->second.range.end.offset - reference.target->offset)
                    continue;
                const auto key = std::pair{function_index, *reference.target};
                const auto [found, inserted] = ranges.try_emplace(key, GuardedExecutableReadRange{
                    function_index, source, *reference.target, *requirements->bounded_indexed_bytes});
                if (!inserted && requirements->bounded_indexed_bytes.value() > found->second.byte_count) {
                    found->second.source = source;
                    found->second.byte_count = *requirements->bounded_indexed_bytes;
                }
            }
        }
    }
    std::vector<GuardedExecutableReadRange> result;
    result.reserve(ranges.size());
    for (auto& [key, range] : ranges) {
        static_cast<void>(key);
        result.push_back(std::move(range));
    }
    return result;
}

/// Returns the control-flow reference kind proven by a decoded direct branch instruction.
/// Ghidra may omit the corresponding reference record while retaining the instruction's decoded target.
[[nodiscard]] inline std::optional<core::ReferenceKind> direct_branch_reference_kind(
    std::string_view assembly) noexcept {
    assembly = assembly.substr(0U, assembly.find_first_of(";#"));
    const auto mnemonic_end = assembly.find_first_of(" \t\r\n");
    auto mnemonic = assembly.substr(0U, mnemonic_end);
    const auto equals_ascii_case_insensitive = [](std::string_view left, std::string_view right) {
        return left.size() == right.size() && std::ranges::equal(left, right, [](unsigned char a, unsigned char b) {
                   return std::toupper(a) == std::toupper(b);
               });
    };
    if (equals_ascii_case_insensitive(mnemonic, "JMP") ||
        equals_ascii_case_insensitive(mnemonic, "JMPQ"))
        return core::ReferenceKind::unconditional_jump;
    if (equals_ascii_case_insensitive(mnemonic, "LOOP") ||
        equals_ascii_case_insensitive(mnemonic, "LOOPE") ||
        equals_ascii_case_insensitive(mnemonic, "LOOPNE") ||
        equals_ascii_case_insensitive(mnemonic, "LOOPNZ") ||
        equals_ascii_case_insensitive(mnemonic, "LOOPZ") ||
        (mnemonic.size() > 1U && std::toupper(static_cast<unsigned char>(mnemonic.front())) == 'J' &&
         !equals_ascii_case_insensitive(mnemonic, "JMPF")))
        return core::ReferenceKind::conditional_jump;
    return std::nullopt;
}

/// Synthesizes direct control-flow references from decoder-proven branch targets, including edges without xrefs.
[[nodiscard]] inline std::vector<core::Reference> direct_branch_references(const Function& function) {
    std::vector<core::Reference> references;
    for (const auto& instruction : function.instructions) {
        if (!instruction.branch_target)
            continue;
        const auto kind = direct_branch_reference_kind(instruction.assembly);
        if (!kind)
            continue;
        core::Reference reference;
        reference.source = instruction.address;
        reference.target = instruction.branch_target;
        reference.kind = *kind;
        references.push_back(std::move(reference));
    }
    return references;
}

/// Synthesizes direct control-flow references for the currently captured function set.
[[nodiscard]] inline std::vector<core::Reference> direct_branch_references(const Input& input) {
    std::vector<core::Reference> references;
    for (const auto& function : input.functions) {
        auto function_references = direct_branch_references(function);
        references.insert(references.end(), std::make_move_iterator(function_references.begin()),
                          std::make_move_iterator(function_references.end()));
    }
    return references;
}

/// Finds decoded direct branch destinations whose instruction bodies are not yet in this bounded MASM input.
/// Runtime applies executable-region and owner checks before adding these addresses to its code-target closure.
[[nodiscard]] inline std::vector<core::Address> unmaterialized_direct_branch_targets(const Input& input) {
    std::set<core::Address> captured_instruction_addresses;
    for (const auto& function : input.functions)
        for (const auto& instruction : function.instructions)
            captured_instruction_addresses.emplace(instruction.address);

    std::set<core::Address> targets;
    for (const auto& function : input.functions) {
        for (const auto& instruction : function.instructions) {
            if (!instruction.branch_target || captured_instruction_addresses.contains(*instruction.branch_target))
                continue;
            if (direct_branch_reference_kind(instruction.assembly))
                targets.emplace(*instruction.branch_target);
        }
    }
    return {targets.begin(), targets.end()};
}

/// A case target is already materialized when an instruction at that exact address is captured or staged.
/// This lets several jump tables share one recovered case body without decoding and publishing it repeatedly.
[[nodiscard]] inline bool switch_case_target_already_materialized(
    const core::Address& target, const InstructionLocationIndex& instruction_locations,
    const InstructionRangeIndex& staged_instruction_ranges) noexcept {
    return instruction_locations.contains(target) || staged_instruction_ranges.contains(target);
}

/// One already-classified instruction reference whose project lookups are complete and ready for attachment.
/// Runtime resolves target identities and linker names; the service owns instruction fanout and local branch labels.
struct InstructionReferenceBinding final {
    core::Address source_address; ///< Captured instruction address that owns this reference.
    ResolvedReference reference; ///< Linker-facing target and readable identity selected from bounded project facts.
    bool local_branch{}; ///< Whether every instruction at the source address branches to this target locally.
};

/// Bounded outcome counters for attaching references to captured instruction rows.
struct InstructionReferenceAttachment final {
    std::size_t attached_reference_count{}; ///< Number of instruction rows that received a reference.
    std::size_t local_branch_count{}; ///< Number of bindings resolved to local instruction labels.
};

/// A proven x64 image-relative switch dispatch candidate selected from one bounded file capture.
struct SwitchTableDispatchCandidate final {
    std::size_t function_index{};
    core::Address load;
    core::Address table;
    std::set<core::Address> allowed;
    std::optional<std::size_t> slot_count; ///< Evidence-backed exclusive index limit, when decoded flow proves one.
    bool uses_reloaded_image_base{}; ///< The RVA load and ADD use independently established image-base registers.
    std::optional<core::Address> dispatch; ///< Indirect transfer whose validated slots become CFG edges.
};

/// Aggregate counters for the bounded structural switch-discovery pass.
struct SwitchTableDiscoveryStats final {
    std::size_t image_base_anchor_count{};
    std::size_t parsed_table_load_count{};
    std::size_t load_without_image_base_count{};
    std::size_t suffix_start_missing_count{};
    std::size_t suffix_instruction_count{};
    std::size_t suffix_control_flow_stop_count{};
    std::size_t suffix_lost_value_stop_count{};
    std::size_t suffix_path_end_count{};
    std::size_t suffix_indirect_jump_count{};
    std::size_t suffix_unmatched_jump_count{};
    std::size_t candidate_count{};
};

using SwitchTableDispatchIdentity = std::tuple<std::size_t, core::Address, core::Address>;

/// Validated DWORD destinations and any selected-function instructions still needed for a dispatch table.
struct SwitchTableSlotResolution final {
    std::vector<core::Address> slots;
    std::vector<core::Address> missing_function_instructions;
};

/// Consecutive captured Listing rows that form a safe candidate case tail.
struct SwitchTableCaseTailCapture final {
    std::vector<Instruction> instructions;
    std::vector<core::Address> addresses;
    bool ends_in_return{};
};

/// A bounded address-taken code body recovered from an unowned, contiguous Listing range.
struct AddressTakenCodeTargetCapture final {
    Function function; ///< Local function body captured from one executable address target.
    std::vector<core::Reference> control_references; ///< Direct control transfers decoded within that body.
};

/// Distinguishes a complete known function gap from a body bounded by terminal control flow.
enum class SwitchTableCaseCapturePath : std::uint8_t {
    bounded_function_gap, ///< Every byte up to the next owned instruction boundary was decoded.
    terminal_body, ///< A contiguous body ended at a decoded unconditional transfer or return.
};

/// A recovered table case body and the evidence that bounds its emitted instructions.
struct SwitchTableCaseBodyCapture final {
    AddressTakenCodeTargetCapture body; ///< Validated local code and its decoded control references.
    SwitchTableCaseCapturePath path{}; ///< Capture bound used to prove the body is complete for this entry.
};

/// Flow policy for one instruction in a bounded address-taken code body.
enum class AddressTakenCodeTargetFlowDisposition : std::uint8_t { continue_fallthrough, terminal, unsupported };

/// Classifies whether a decoded instruction can continue a bounded address-taken body or proves its end.
[[nodiscard]] inline AddressTakenCodeTargetFlowDisposition classify_address_taken_code_target_flow(
    core::FlowKind kind, bool has_target, bool has_fallthrough, std::string_view mnemonic) noexcept {
    const auto mnemonic_is = [mnemonic](std::string_view expected) {
        return std::ranges::equal(mnemonic, expected, [](unsigned char left, unsigned char right) {
            return std::toupper(left) == std::toupper(right);
        });
    };
    if (kind == core::FlowKind::return_op || mnemonic_is("RET") || mnemonic_is("RETN"))
        return AddressTakenCodeTargetFlowDisposition::terminal;
    if ((kind == core::FlowKind::branch || kind == core::FlowKind::conditional_branch) && has_target &&
        !has_fallthrough)
        return AddressTakenCodeTargetFlowDisposition::terminal;
    if (kind == core::FlowKind::indirect_branch && !has_fallthrough)
        return AddressTakenCodeTargetFlowDisposition::terminal;
    if (kind == core::FlowKind::none || kind == core::FlowKind::call ||
        kind == core::FlowKind::conditional_call || kind == core::FlowKind::conditional_branch ||
        kind == core::FlowKind::indirect_call)
        return AddressTakenCodeTargetFlowDisposition::continue_fallthrough;
    return AddressTakenCodeTargetFlowDisposition::unsupported;
}

/// Builds assembler text from the decoder mnemonic and optional formatted operands.
/// @param instruction Decoded instruction whose mnemonic and assembly fields may independently be empty.
/// @return One complete instruction line, or no value when neither field contains usable instruction text.
[[nodiscard]] inline std::optional<std::string> masm_instruction_text(const core::Instruction& instruction) {
    if (instruction.assembly.empty()) {
        if (instruction.mnemonic.empty())
            return std::nullopt;
        return instruction.mnemonic;
    }
    if (instruction.mnemonic.empty())
        return instruction.assembly;

    auto assembly = std::string_view{instruction.assembly};
    const auto first_non_whitespace = assembly.find_first_not_of(" \t");
    if (first_non_whitespace != std::string_view::npos)
        assembly.remove_prefix(first_non_whitespace);
    const auto first_token = assembly.substr(0U, assembly.find_first_of(" \t"));
    if (std::ranges::equal(first_token, instruction.mnemonic, [](unsigned char left, unsigned char right) {
            return std::toupper(left) == std::toupper(right);
        }))
        return instruction.assembly;
    return instruction.mnemonic + ' ' + instruction.assembly;
}

/// Common validation for every recovered instruction, before admitting it into an owned byte range.
[[nodiscard]] inline bool valid_recovered_instruction(const core::Instruction& instruction,
                                                       const core::Address& first, std::uint64_t cursor,
                                                       std::uint64_t remaining) noexcept {
    return instruction.key.address.space == first.space && instruction.key.address.offset == cursor &&
           instruction.length != 0U && instruction.length <= 15U &&
           instruction.length == instruction.bytes.size() && instruction.length <= remaining &&
           instruction.length <= std::numeric_limits<std::uint64_t>::max() - cursor &&
           (!instruction.mnemonic.empty() || !instruction.assembly.empty());
}

/// Only direct decoded control-flow targets are linker references. Indirect operand addresses are not.
[[nodiscard]] inline std::optional<core::ReferenceKind> recovered_direct_flow_kind(core::FlowKind kind) noexcept {
    switch (kind) {
    case core::FlowKind::branch: return core::ReferenceKind::unconditional_jump;
    case core::FlowKind::conditional_branch: return core::ReferenceKind::conditional_jump;
    case core::FlowKind::call: return core::ReferenceKind::unconditional_call;
    case core::FlowKind::conditional_call: return core::ReferenceKind::conditional_call;
    default: return std::nullopt;
    }
}

/// Returns whether a contiguous Listing prefix starting at an address already proves a bounded code body.
/// A row beginning at the target is not sufficient by itself: incomplete analysis can omit the terminal row.
[[nodiscard]] inline bool address_taken_code_target_listing_has_terminal(
    std::span<const core::contracts::ListingQueryRecord> records, core::Address first) noexcept {
    auto cursor = first.offset;
    for (const auto& row : records) {
        const auto& instruction = row.instruction;
        if (!valid_recovered_instruction(instruction, first, cursor,
                                         std::numeric_limits<std::uint64_t>::max() - cursor))
            return false;
        if (recovered_direct_flow_kind(instruction.flow.kind) && !instruction.flow.target)
            return false;
        const auto disposition = classify_address_taken_code_target_flow(
            instruction.flow.kind, instruction.flow.target.has_value(), instruction.flow.has_fallthrough,
            instruction.mnemonic);
        if (disposition == AddressTakenCodeTargetFlowDisposition::terminal)
            return true;
        if (disposition == AddressTakenCodeTargetFlowDisposition::unsupported)
            return false;
        cursor += instruction.length;
    }
    return false;
}

/// Confirms that Listing rows overlapping an image-decoded target body are the same prefix, byte for byte.
/// Rows after the decoded terminal are outside the target body and do not affect this check.
[[nodiscard]] inline bool address_taken_code_target_listing_matches_decoded_prefix(
    std::span<const core::contracts::ListingQueryRecord> listing,
    std::span<const core::contracts::ListingQueryRecord> decoded, core::Address first) noexcept {
    if (listing.empty() || decoded.empty() || listing.front().instruction.key.address != first ||
        decoded.front().instruction.key.address != first)
        return false;
    const auto& last = decoded.back().instruction;
    if (last.length == 0U || last.key.address.offset > std::numeric_limits<std::uint64_t>::max() - last.length)
        return false;
    const auto decoded_end = last.key.address.offset + last.length;
    std::size_t decoded_index{};
    bool matched{};
    for (const auto& row : listing) {
        const auto& listed = row.instruction;
        if (listed.key.address.space != first.space)
            return false;
        if (listed.key.address.offset >= decoded_end)
            break;
        while (decoded_index < decoded.size() &&
               decoded[decoded_index].instruction.key.address.offset < listed.key.address.offset)
            ++decoded_index;
        if (decoded_index == decoded.size())
            return false;
        const auto& image = decoded[decoded_index].instruction;
        if (image.key.address != listed.key.address || image.length != listed.length || listed.length == 0U ||
            image.length != image.bytes.size() || listed.length != listed.bytes.size() ||
            !std::ranges::equal(image.bytes.values(), listed.bytes.values()))
            return false;
        matched = true;
        ++decoded_index;
    }
    return matched;
}

/// Explicit per-file admission limits shared by runtime capture and the deterministic MASM renderer.
struct CaptureLimits final {
    std::size_t functions{9'000U};
    std::size_t instructions{25'000U};
    std::size_t instruction_bytes{2U * 1024U * 1024U};
    std::size_t references{8'192U};
    std::size_t address_taken_code_target_instructions{512U};
    std::size_t address_taken_code_target_bytes{4U * 1024U};
    // A bounded x86 gap can contain one-byte instructions, so the instruction budget must cover every
    // byte in the 4 KiB range; the 25,000-instruction per-file cap remains the aggregate limit.
    std::size_t code_gap_instructions{4U * 1024U};
    std::size_t code_gap_bytes{4U * 1024U};
    std::size_t types{16'384U};
    std::size_t read_only_data_bytes{16U * 1024U * 1024U};
    std::size_t read_only_data_range_bytes{64U * 1024U};
    std::size_t diagnostic_events{16U};
    std::size_t diagnostic_bytes{512U};
    std::size_t dispatch_suffix_instructions{10U};
};

inline constexpr CaptureLimits capture_limits{};

/// Complete MASM text and compileability diagnostics for one source file.
struct Output final {
    std::string relative_path;
    std::string content;
    std::vector<std::string> diagnostics;
    std::size_t instruction_count{};
    std::size_t switch_table_reference_count{}; ///< Instruction operands redirected into captured table copies.
    std::size_t propagated_image_base_reference_count{}; ///< Repeated indexed accesses using a verified target.
    bool compile_ready{};
    /// Known reconstruction failures independent of assembler error presentation.
    bool has_materialization_errors{};
    /// Known branch width changes that invalidate original entry-relative offsets.
    std::size_t widened_branch_count{};
    /// Hard layout failures cannot be made compile-ready by commenting out diagnostics.
    bool has_unwind_layout_errors{};
};

/// Database-free deterministic renderer for MSVC MASM source companions.
class MaterializationService final {
public:
    /// Restores address order and rebuilds the matching per-file index after a batch of code recovery.
    static void order_captured_instructions(Input& input, InstructionLocationIndex& locations) {
        locations.clear();
        for (std::size_t function_index{}; function_index < input.functions.size(); ++function_index) {
            auto& instructions = input.functions[function_index].instructions;
            std::ranges::sort(instructions, {}, &Instruction::address);
            for (std::size_t index{}; index < instructions.size(); ++index)
                locations[instructions[index].address].emplace_back(function_index, index);
        }
    }

    /// Finds uncovered bytes inside selected function bodies and PE runtime-function intervals.
    /// Runtime intervals may include leading or trailing executable padding outside the Listing body;
    /// unclassified gaps are decoded from original bytes, while selected inline data is retained verbatim.
    [[nodiscard]] static std::vector<InstructionGap> find_instruction_gaps(
        const Input& input, std::span<const core::FunctionSnapshot> selected_functions) {
        std::vector<InstructionGap> gaps;
        const auto function_count = std::min(input.functions.size(), selected_functions.size());
        for (std::size_t function_index{}; function_index < function_count; ++function_index) {
            const auto& instructions = input.functions[function_index].instructions;
            std::vector<const Instruction*> ordered;
            ordered.reserve(instructions.size());
            for (const auto& instruction : instructions)
                ordered.push_back(std::addressof(instruction));
            std::ranges::sort(ordered, [](const Instruction* left, const Instruction* right) {
                return left->address < right->address;
            });
            for (std::size_t index{1U}; index < ordered.size(); ++index) {
                const auto& previous = *ordered[index - 1U];
                const auto& next = *ordered[index];
                if (previous.address.space != next.address.space || previous.bytes.empty() ||
                    previous.address.offset > std::numeric_limits<std::uint64_t>::max() - previous.bytes.size())
                    continue;
                const auto gap_start = previous.address.offset + previous.bytes.size();
                if (gap_start >= next.address.offset)
                    continue;
                const auto gap_last = next.address.offset - 1U;
                const bool belongs_to_body_range = std::ranges::any_of(
                    selected_functions[function_index].body.ranges(), [&](const core::AddressRange& range) {
                        return range.start.space == previous.address.space &&
                               range.start.offset <= gap_start && range.end.offset >= gap_last;
                    });
                if (belongs_to_body_range)
                    gaps.push_back({function_index, {previous.address.space, gap_start}, next.address});
            }

            for (const auto& interval : input.functions[function_index].runtime_code_intervals) {
                if (interval.begin.space != interval.end_exclusive.space ||
                    interval.begin.offset >= interval.end_exclusive.offset)
                    continue;
                auto cursor = interval.begin.offset;
                for (const auto* instruction : ordered) {
                    if (instruction->address.space != interval.begin.space || instruction->bytes.empty() ||
                        instruction->address.offset > std::numeric_limits<std::uint64_t>::max() -
                                                           instruction->bytes.size())
                        continue;
                    const auto instruction_end = instruction->address.offset + instruction->bytes.size();
                    if (instruction_end <= cursor)
                        continue;
                    if (instruction->address.offset >= interval.end_exclusive.offset)
                        break;
                    if (instruction->address.offset > cursor)
                        gaps.push_back({function_index, {interval.begin.space, cursor},
                            {interval.begin.space, std::min(instruction->address.offset,
                                                            interval.end_exclusive.offset)}});
                    cursor = std::max(cursor, instruction_end);
                    if (cursor >= interval.end_exclusive.offset)
                        break;
                }
                if (cursor < interval.end_exclusive.offset)
                    gaps.push_back({function_index, {interval.begin.space, cursor}, interval.end_exclusive});
            }
        }
        std::ranges::sort(gaps, [](const InstructionGap& left, const InstructionGap& right) {
            return std::tie(left.function_index, left.start, left.end_exclusive) <
                   std::tie(right.function_index, right.start, right.end_exclusive);
        });
        gaps.erase(std::unique(gaps.begin(), gaps.end(), [](const InstructionGap& left, const InstructionGap& right) {
            return left.function_index == right.function_index && left.start == right.start &&
                   left.end_exclusive == right.end_exclusive;
        }), gaps.end());
        std::map<std::size_t, std::vector<const EmbeddedData*>> embedded_by_function;
        for (std::size_t function_index{}; function_index < function_count; ++function_index) {
            const auto& embedded = input.functions[function_index].embedded_data;
            std::vector<const EmbeddedData*> ordered_data;
            ordered_data.reserve(embedded.size());
            for (const auto& data : embedded)
                if (!data.bytes.empty() && data.bytes.size() <=
                    std::numeric_limits<std::uint64_t>::max() - data.address.offset)
                    ordered_data.push_back(std::addressof(data));
            std::ranges::sort(ordered_data, {}, [](const EmbeddedData* data) { return data->address; });
            if (!ordered_data.empty())
                embedded_by_function.emplace(function_index, std::move(ordered_data));
        }

        std::vector<InstructionGap> split;
        for (const auto& gap : gaps) {
            const auto data_for_function = embedded_by_function.find(gap.function_index);
            if (data_for_function == embedded_by_function.end()) {
                split.push_back(gap);
                continue;
            }
            auto cursor = gap.start.offset;
            for (const auto* data : data_for_function->second) {
                if (data->address.space != gap.start.space ||
                    data->address.offset > std::numeric_limits<std::uint64_t>::max() - data->bytes.size())
                    continue;
                const auto data_end = data->address.offset + data->bytes.size();
                if (data_end <= cursor || data->address.offset >= gap.end_exclusive.offset)
                    continue;
                if (data->address.offset > cursor)
                    split.push_back({gap.function_index, {gap.start.space, cursor},
                                     {gap.start.space, std::min(data->address.offset,
                                                                gap.end_exclusive.offset)}});
                cursor = std::max(cursor, std::min(data_end, gap.end_exclusive.offset));
                if (cursor >= gap.end_exclusive.offset)
                    break;
            }
            if (cursor < gap.end_exclusive.offset)
                split.push_back({gap.function_index, {gap.start.space, cursor}, gap.end_exclusive});
        }
        return split;
    }

    /// Finds image-relative dispatches even when computed-jump references are absent.
    /// @param input Bounded companion instructions and original image identity.
    /// @param instruction_locations Exact address-to-row index used to stay on the same contiguous decoded path.
    /// @param references_by_address Projected anchors and computed destinations used as independent evidence.
    /// @return Structural candidates; the caller still validates table bytes and destination ownership.
    [[nodiscard]] std::vector<SwitchTableDispatchCandidate>
    detect_switch_table_dispatches(const Input& input, const InstructionLocationIndex& instruction_locations,
                                   const ReferenceAddressIndex& references_by_address,
                                   SwitchTableDiscoveryStats* stats = nullptr) const {
        std::vector<SwitchTableDispatchCandidate> candidates;
        for (std::size_t function_index{}; function_index < input.functions.size(); ++function_index) {
            const auto& function = input.functions[function_index];
            const auto analysis = analyze_image_bases(function, input.preferred_image_base,
                input.verified_dispatch_targets, &references_by_address, true);
            if (stats)
                stats->image_base_anchor_count += analysis.image_base_anchor_count;
            const auto next_instruction = [&](const Instruction& current) -> const Instruction* {
                if (current.address.offset > std::numeric_limits<std::uint64_t>::max() - current.bytes.size())
                    return nullptr;
                const auto location = instruction_locations.find(
                    core::Address{current.address.space, current.address.offset + current.bytes.size()});
                if (location == instruction_locations.end())
                    return nullptr;
                const auto owner = std::ranges::find(location->second, function_index,
                                                     &std::pair<std::size_t, std::size_t>::first);
                // A multi-entry suffix is not a proven straight-line dispatch.
                return owner == location->second.end() || owner->second >= function.instructions.size() ||
                               analysis.predecessors[owner->second] != 1U
                           ? nullptr
                           : std::addressof(function.instructions[owner->second]);
            };
            const auto image_base_anchor = [&](const Instruction& instruction) {
                return proven_image_base_anchor(instruction, input.preferred_image_base, &references_by_address, true);
            };
            for (std::size_t load_index{}; load_index < function.instructions.size(); ++load_index) {
                const auto& load = function.instructions[load_index];
                const auto parsed = parse_rva_table_load(load, input.preferred_image_base);
                if (!parsed)
                    continue;
                if (stats)
                    ++stats->parsed_table_load_count;
                if (!(analysis.entry_reachable_before[load_index] &
                      register_mask(parsed->table.image_base_register))) {
                    if (stats)
                        ++stats->load_without_image_base_count;
                    continue;
                }
                auto state = begin_rva_dispatch(*parsed, analysis.entry_reachable_before[load_index]);
                const Instruction* jump{};
                bool reloaded{};
                auto* current = next_instruction(load);
                if (!current && stats)
                    ++stats->suffix_start_missing_count;
                for (std::size_t remaining = capture_limits.dispatch_suffix_instructions;
                     current && remaining != 0U; --remaining) {
                    if (stats)
                        ++stats->suffix_instruction_count;
                    if (const auto target = indirect_jump_register(*current)) {
                        if (stats)
                            ++stats->suffix_indirect_jump_count;
                        if (state.destinations & target) {
                            jump = current;
                            reloaded = (state.reloaded_destinations & target) != 0U;
                        } else if (stats)
                            ++stats->suffix_unmatched_jump_count;
                        break;
                    }
                    const auto operation = normalized_instruction_mnemonic(current->assembly);
                    if (current->branch_target || operation.starts_with('J') ||
                        operation.starts_with("LOOP") || operation.starts_with("RET")) {
                        if (stats)
                            ++stats->suffix_control_flow_stop_count;
                        break;
                    }
                    advance_rva_dispatch(state, *current, register_mask(image_base_anchor(*current)));
                    if (!(state.rvas | state.destinations)) {
                        if (stats)
                            ++stats->suffix_lost_value_stop_count;
                        break;
                    }
                    current = next_instruction(*current);
                    if (!current && stats)
                        ++stats->suffix_path_end_count;
                }
                if (!jump)
                    continue;
                SwitchTableDispatchCandidate candidate{function_index, load.address, parsed->table.address, {},
                    infer_guarded_index_count(function.instructions, load_index, parsed->table.index_register,
                                              analysis.zero_extended_before, analysis.predecessors),
                    reloaded, jump->address};
                if (const auto dispatch = references_by_address.find(jump->address);
                    dispatch != references_by_address.end())
                    for (const auto& edge : dispatch->second)
                        if (edge.target && (edge.kind == core::ReferenceKind::computed_jump ||
                                            edge.kind == core::ReferenceKind::conditional_computed_jump))
                            candidate.allowed.emplace(*edge.target);
                // Computed-jump xrefs are often absent or incomplete for register-indirect dispatch. The exact
                // instruction chain and image-base-relative table load identify the candidate; bounded table bytes
                // and destination checks later validate it.
                candidates.push_back(std::move(candidate));
                if (stats)
                    ++stats->candidate_count;
            }
        }
        return candidates;
    }

    /// Returns newly discovered dispatches while suppressing identities already processed by the caller.
    /// Re-running this after adding bounded address-taken case instructions discovers nested switch tables without
    /// repeating work for the original function instructions.
    [[nodiscard]] std::vector<SwitchTableDispatchCandidate> discover_unseen_switch_table_dispatches(
        const Input& input, const InstructionLocationIndex& instruction_locations,
        const ReferenceAddressIndex& references_by_address,
        std::set<SwitchTableDispatchIdentity>& discovered, SwitchTableDiscoveryStats* stats = nullptr) const {
        std::vector<SwitchTableDispatchCandidate> unseen;
        for (auto& candidate : detect_switch_table_dispatches(input, instruction_locations,
                                                               references_by_address, stats)) {
            if (discovered.emplace(candidate.function_index, candidate.load, candidate.table).second)
                unseen.push_back(std::move(candidate));
        }
        return unseen;
    }

    /// Validates the RVA slots captured for one proven switch dispatch and identifies missing local case entries.
    /// Bytes and function snapshots are supplied by runtime; this policy performs no project or memory reads.
    [[nodiscard]] core::Result<std::optional<SwitchTableSlotResolution>> resolve_switch_table_slots(
        const Input& input, std::span<const core::FunctionSnapshot> functions,
        const SwitchTableDispatchCandidate& candidate, std::span<const std::uint8_t> bytes,
        const InstructionLocationIndex& instruction_locations) const {
        constexpr std::size_t maximum_switch_table_bytes{256U * sizeof(std::uint32_t)};
        if (candidate.function_index >= input.functions.size() || candidate.function_index >= functions.size() ||
            input.functions[candidate.function_index].entity_id !=
                functions[candidate.function_index].key.entity.value() ||
            bytes.size() > maximum_switch_table_bytes ||
            (candidate.slot_count && (*candidate.slot_count == 0U || *candidate.slot_count > 256U)))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Switch-table resolution does not match a bounded selected MASM function"));

        const auto& function = functions[candidate.function_index];
        std::set<core::Address> seen;
        SwitchTableSlotResolution resolution;
        const auto available_slots = std::min(bytes.size() / sizeof(std::uint32_t),
                                              candidate.slot_count.value_or(bytes.size() / sizeof(std::uint32_t)));
        for (std::size_t slot{}; slot < available_slots;
             ++slot) {
            const auto offset = slot * sizeof(std::uint32_t);
            const auto rva = read_little_endian_dword(bytes.subspan(offset));
            if (rva == 0U || rva > std::numeric_limits<std::uint64_t>::max() - input.preferred_image_base)
                break;
            const core::Address target{candidate.table.space, input.preferred_image_base + rva};
            // Projected flow edges can be incomplete. An exact owned instruction or function range is stronger
            // evidence than proximity and also permits cold cases far from the dispatch. Runtime still validates
            // the ownership and executable extent of any missing instruction before emitting a relocation.
            const auto location = instruction_locations.find(target);
            const bool captured = location != instruction_locations.end() &&
                std::ranges::any_of(location->second, [&](const auto& owner) {
                    return owner.first == candidate.function_index;
                });
            if (!candidate.allowed.contains(target) && !captured && !function.body.contains(target) &&
                (target.offset < function.key.entry.offset ||
                 (target.offset > candidate.load.offset && target.offset - candidate.load.offset > 4096U)))
                break;
            seen.emplace(target);
            resolution.slots.push_back(target);
        }
        if (candidate.slot_count && resolution.slots.size() != *candidate.slot_count)
            return std::optional<SwitchTableSlotResolution>{};
        if (resolution.slots.empty() || !std::ranges::includes(seen, candidate.allowed))
            return std::optional<SwitchTableSlotResolution>{};

        for (const auto& target : seen) {
            const auto location = instruction_locations.find(target);
            if (location == instruction_locations.end() ||
                std::ranges::none_of(location->second, [&](const auto& item) {
                    return item.first == candidate.function_index;
                }))
                resolution.missing_function_instructions.push_back(target);
        }
        return std::optional<SwitchTableSlotResolution>{std::move(resolution)};
    }

    /// Bounds one switch-table read without mistaking an interior symbol for the end of a proven table.
    /// `available_bytes` and `next_table_distance` are hard mapping/candidate limits. A symbol boundary is only
    /// a heuristic when neither a guarded slot count nor a following structural table candidate bounds the read.
    [[nodiscard]] std::optional<std::size_t> switch_table_capture_extent(
        const SwitchTableDispatchCandidate& candidate, std::size_t available_bytes,
        std::optional<std::size_t> next_table_distance, std::optional<std::size_t> next_symbol_distance) const {
        constexpr std::size_t maximum_switch_table_bytes{256U * sizeof(std::uint32_t)};
        auto hard_limit = std::min(available_bytes, maximum_switch_table_bytes);
        if (next_table_distance)
            hard_limit = std::min(hard_limit, *next_table_distance);

        if (candidate.slot_count) {
            if (*candidate.slot_count == 0U || *candidate.slot_count > 256U)
                return std::nullopt;
            const auto required_bytes = *candidate.slot_count * sizeof(std::uint32_t);
            return required_bytes <= hard_limit ? std::optional<std::size_t>{required_bytes} : std::nullopt;
        }

        // A later structurally recognized dispatch provides a stronger boundary than a symbol that may point
        // into one of this table's entries. Keep the candidate distance as a hard cap above; do not truncate at
        // an interior symbol when the table has no independently proven slot count.
        if (next_symbol_distance && !next_table_distance)
            hard_limit = std::min(hard_limit, *next_symbol_distance);
        return hard_limit == 0U ? std::nullopt : std::optional<std::size_t>{hard_limit};
    }

    /// Retains only exact contiguous, straight-line Listing rows for a bounded imported switch case tail.
    /// Runtime queries the range; service policy decides which rows can be considered for recovery.
    [[nodiscard]] core::Result<SwitchTableCaseTailCapture> capture_switch_table_case_tail(
        std::span<const core::contracts::ListingQueryRecord> records, core::Address first) const {
        constexpr std::size_t maximum_record_count{256U};
        if (records.size() > maximum_record_count)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "Switch-table case-tail Listing page exceeds its 256-row budget"));

        SwitchTableCaseTailCapture capture;
        capture.instructions.reserve(records.size());
        capture.addresses.reserve(records.size());
        auto cursor = first.offset;
        for (const auto& row : records) {
            const auto& decoded = row.instruction;
            if (!valid_recovered_instruction(decoded, first, cursor,
                                              std::numeric_limits<std::uint64_t>::max() - cursor) ||
                (decoded.flow.kind != core::FlowKind::none && decoded.flow.kind != core::FlowKind::return_op))
                break;
            auto assembly = masm_instruction_text(decoded);
            if (!assembly)
                break;
            capture.addresses.push_back(decoded.key.address);
            capture.instructions.push_back({decoded.key.address, decoded.bytes.values(), std::move(*assembly), {}, {}});
            if (decoded.flow.kind == core::FlowKind::return_op || decoded.mnemonic == "RET") {
                capture.ends_in_return = true;
                break;
            }
            cursor += decoded.length;
        }
        return capture;
    }

    /// Captures a jump-table case by preferring a complete owned gap, then a proven terminal body prefix.
    /// @param records Contiguous decoded rows beginning exactly at the table destination; a partial prefix is usable
    /// only when it contains a terminal instruction.
    /// @param first Exact address selected by the jump-table slot.
    /// @param end_exclusive Optional next owned instruction boundary used to validate a complete code gap.
    /// @param entity_id Deterministic private identity assigned to any recovered instructions.
    /// @param link_name Valid deterministic MASM procedure identity for the recovered body.
    /// @return Recovered code and the bound that proved it, or no value when neither bound can be established.
    [[nodiscard]] std::optional<SwitchTableCaseBodyCapture> capture_switch_table_case_body(
        std::span<const core::contracts::ListingQueryRecord> records, core::Address first,
        std::optional<core::Address> end_exclusive, std::string entity_id, std::string link_name) const {
        if (end_exclusive) {
            // A known owner boundary supports multi-block gaps and is the strongest available extent proof.
            if (auto gap = capture_function_instruction_gap(records, first, *end_exclusive,
                                                             entity_id, link_name))
                return SwitchTableCaseBodyCapture{std::move(*gap), SwitchTableCaseCapturePath::bounded_function_gap};
        }

        // A terminal transfer makes bytes after it unreachable from this table entry. Retaining this safe prefix
        // lets ordinary jump tables survive undecodable alignment padding after a RET without copying that padding.
        if (auto terminal = capture_address_taken_code_target(records, first, std::move(entity_id),
                                                               std::move(link_name)))
            return SwitchTableCaseBodyCapture{std::move(*terminal), SwitchTableCaseCapturePath::terminal_body};
        return std::nullopt;
    }

    /// Captures a contiguous code target only when decoded Listing flow proves its terminal.
    [[nodiscard]] std::optional<AddressTakenCodeTargetCapture> capture_address_taken_code_target(
        std::span<const core::contracts::ListingQueryRecord> records, core::Address first,
        std::string entity_id, std::string link_name) const {
        return capture_bounded_code(records, first, std::nullopt, std::move(entity_id), std::move(link_name));
    }

    /// Captures every byte in an explicitly owned gap, including multiple basic blocks.
    [[nodiscard]] std::optional<AddressTakenCodeTargetCapture> capture_function_instruction_gap(
        std::span<const core::contracts::ListingQueryRecord> records, core::Address first,
        core::Address end_exclusive, std::string entity_id, std::string link_name) const {
        return capture_bounded_code(records, first, end_exclusive, std::move(entity_id), std::move(link_name));
    }

private:
    /// One admission and reference-construction policy. Only the proof of extent differs:
    /// an exact owned boundary permits multiple blocks, whereas an unowned prefix needs a terminal.
    [[nodiscard]] static std::optional<AddressTakenCodeTargetCapture> capture_bounded_code(
        std::span<const core::contracts::ListingQueryRecord> records, const core::Address& first,
        std::optional<core::Address> end_exclusive, std::string entity_id, std::string link_name) {
        const auto maximum_records = end_exclusive ? capture_limits.code_gap_instructions
                                                   : capture_limits.address_taken_code_target_instructions;
        const auto maximum_bytes = end_exclusive ? capture_limits.code_gap_bytes
                                                 : capture_limits.address_taken_code_target_bytes;
        if (records.empty() || records.size() > maximum_records || entity_id.empty() ||
            !valid_msvc_link_name(link_name))
            return std::nullopt;
        if (end_exclusive && (first.space != end_exclusive->space || first.offset >= end_exclusive->offset ||
                              end_exclusive->offset - first.offset > maximum_bytes))
            return std::nullopt;
        AddressTakenCodeTargetCapture capture;
        capture.function.entity_id = std::move(entity_id);
        capture.function.display_name = (end_exclusive ? "missing code instructions at " : "address-taken code at ") +
                                        address_text(first);
        capture.function.msvc_link_name = std::move(link_name);
        capture.function.public_definition = false;
        capture.function.instructions.reserve(records.size());
        capture.control_references.reserve(records.size());

        auto cursor = first.offset;
        bool terminated{};
        for (const auto& row : records) {
            const auto& decoded = row.instruction;
            const auto remaining = end_exclusive ? end_exclusive->offset - cursor
                                                : maximum_bytes - (cursor - first.offset);
            if (!valid_recovered_instruction(decoded, first, cursor, remaining))
                return std::nullopt;
            const auto direct = recovered_direct_flow_kind(decoded.flow.kind);
            if (direct && !decoded.flow.target)
                return std::nullopt;
            const auto disposition = classify_address_taken_code_target_flow(
                decoded.flow.kind, decoded.flow.target.has_value(), decoded.flow.has_fallthrough, decoded.mnemonic);
            if (!end_exclusive && disposition == AddressTakenCodeTargetFlowDisposition::unsupported)
                return std::nullopt;
            auto assembly = masm_instruction_text(decoded);
            if (!assembly)
                return std::nullopt;
            capture.function.instructions.push_back(
                {decoded.key.address, decoded.bytes.values(), std::move(*assembly),
                 direct ? decoded.flow.target : std::nullopt, {}});
            if (direct) {
                core::Reference reference;
                reference.source = decoded.key.address;
                reference.target = decoded.flow.target;
                reference.kind = *direct;
                capture.control_references.push_back(std::move(reference));
            }
            cursor += decoded.length;
            if (!end_exclusive && disposition == AddressTakenCodeTargetFlowDisposition::terminal) {
                terminated = true;
                break;
            }
        }
        if (end_exclusive ? cursor != end_exclusive->offset : !terminated)
            return std::nullopt;
        return capture;
    }

public:
    /// Returns unique direct call/jump targets that are outside one captured address-taken body.
    /// Runtime resolves which targets already have owners and whether their executable bytes can be captured.
    [[nodiscard]] std::vector<core::Address> address_taken_code_target_transfer_targets(
        const AddressTakenCodeTargetCapture& capture) const {
        return address_taken_code_target_reference_targets(capture, {});
    }

    /// Returns unique unresolved address targets referenced from one captured body.
    /// The caller resolves existing function/global owners and keeps only executable regions before capturing them.
    [[nodiscard]] std::vector<core::Address> address_taken_code_target_reference_targets(
        const AddressTakenCodeTargetCapture& capture, std::span<const core::Reference> references) const {
        std::set<core::Address> body_addresses;
        for (const auto& instruction : capture.function.instructions)
            body_addresses.emplace(instruction.address);

        std::set<core::Address> targets;
        const auto append_target = [&](const core::Reference& reference) {
            if (!reference.target || reference.source_reference || reference.external ||
                reference.location_kind == core::ReferenceLocationKind::stack ||
                reference.location_kind == core::ReferenceLocationKind::register_location ||
                reference.location_kind == core::ReferenceLocationKind::external ||
                reference.location_kind == core::ReferenceLocationKind::parameter ||
                reference.kind == core::ReferenceKind::scalar || reference.kind == core::ReferenceKind::stack ||
                reference.kind == core::ReferenceKind::external ||
                reference.kind == core::ReferenceKind::external_reference ||
                reference.kind == core::ReferenceKind::parameter ||
                reference.kind == core::ReferenceKind::indirection || body_addresses.contains(*reference.target))
                return;
            targets.emplace(*reference.target);
        };
        // The instruction model is the primary record of direct control-flow destinations. Keep
        // closure discovery correct even when a caller's reference query omits synthesized flow refs.
        for (const auto& instruction : capture.function.instructions)
            if (instruction.branch_target && !body_addresses.contains(*instruction.branch_target))
                targets.emplace(*instruction.branch_target);
        for (const auto& reference : capture.control_references)
            append_target(reference);
        for (const auto& reference : references)
            append_target(reference);
        return {targets.begin(), targets.end()};
    }

    /// Adapts the function companion's bounded inputs to the common reference-field planner.
    [[nodiscard]] core::Result<MemoryCopyRelocationPlan> plan_memory_copy_relocations(
        const ReadOnlyData& copy, core::Address capture_start, std::size_t halo_before,
        std::span<const std::uint8_t> captured_bytes, std::span<const core::Reference> references,
        std::span<const core::Address> switch_targets, std::uint64_t preferred_image_base,
        const InstructionLocationIndex& instruction_locations) const {
        return recode::source_materialization::masm::plan_memory_copy_relocations(
            copy.source_address, copy.bytes, copy.switch_table, switch_targets, capture_start, halo_before,
            captured_bytes, references, preferred_image_base, 8U,
            [&instruction_locations](const core::Address& target) { return instruction_locations.contains(target); },
            capture_limits.read_only_data_bytes, capture_limits.references);
    }

    /// Attaches the exact persisted ABI linker identities to the bounded function set for one file generation.
    /// This keeps name lookup and missing/ambiguous metadata policy out of the RPC adapter and never scans C++ text.
    [[nodiscard]] core::Result<void>
    apply_function_linkages(Input& input,
                            std::span<const core::SourceMaterializationFunctionLinkage> linkages) const {
        constexpr std::size_t maximum_function_count{9'000U};
        if (input.functions.size() > maximum_function_count || linkages.size() > maximum_function_count)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "MASM function linkage metadata exceeds the 9,000-record file budget"));

        std::unordered_map<std::string_view, const core::SourceMaterializationFunctionLinkage*> by_function;
        by_function.reserve(linkages.size());
        for (const auto& linkage : linkages) {
            if (linkage.function_id.empty() || linkage.function_id.size() > 512U)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::invalid_argument,
                    "MASM function linkage metadata contains an invalid function identity"));
            if (!by_function.emplace(linkage.function_id, std::addressof(linkage)).second)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::conflict,
                    "MASM function linkage metadata contains a duplicate function identity: " +
                        linkage.function_id));
        }

        std::unordered_set<std::string_view> seen_functions;
        seen_functions.reserve(input.functions.size());
        for (auto& function : input.functions) {
            if (function.entity_id.empty() || function.entity_id.size() > 512U ||
                !seen_functions.emplace(function.entity_id).second)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::invalid_argument,
                    "MASM input contains an invalid or duplicate function identity"));
            const auto found = by_function.find(function.entity_id);
            if (found == by_function.end())
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::projection_failure,
                    "The published source generation has no linker metadata for function " + function.entity_id +
                        "; regenerate its C++ source before MASM."));
            const auto& linkage = *found->second;
            if (linkage.link_name.empty())
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::unsupported,
                    "Unable to resolve the generated ABI linker identity for " + function.entity_id + ": " +
                        linkage.diagnostic));
            function.msvc_link_name = linkage.link_name;
        }
        return {};
    }

    /// Converts one runtime-captured Listing row into the corresponding bounded MASM input instruction.
    /// The query provider owns paging; conversion and source-address indexing stay with materialization policy.
    [[nodiscard]] core::Result<void> append_listing_instruction(
        Input& input, std::span<const core::FunctionSnapshot> selected_functions, std::size_t function_index,
        const core::contracts::ListingQueryRecord& record, InstructionLocationIndex& instruction_locations,
        std::vector<core::Address>& reference_addresses) const {
        if (function_index >= selected_functions.size() || function_index >= input.functions.size() ||
            input.functions[function_index].entity_id != selected_functions[function_index].key.entity.value())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::conflict,
                "MASM Listing row no longer matches its selected function identity"));

        const auto& function = selected_functions[function_index];
        const auto& instruction = record.instruction;
        Instruction converted;
        converted.address = instruction.key.address;
        converted.bytes = instruction.bytes.values();
        converted.assembly = instruction.assembly;
        // Native providers can store the mnemonic separately and put only operands in assembly. GZF rows may
        // already include it; prefix only when the first token is different.
        if (!instruction.mnemonic.empty()) {
            const auto text = std::string_view{instruction.assembly};
            const auto first = text.substr(0U, text.find_first_of(" \t"));
            if (!std::ranges::equal(first, instruction.mnemonic, [](unsigned char left, unsigned char right) {
                    return std::toupper(left) == std::toupper(right);
                })) {
                converted.assembly = instruction.mnemonic;
                if (!text.empty())
                    converted.assembly += ' ' + instruction.assembly;
            }
        }
        if (instruction.flow.target && function.body.contains(*instruction.flow.target))
            converted.branch_target = instruction.flow.target;

        const auto converted_index = input.functions[function_index].instructions.size();
        instruction_locations[instruction.key.address].emplace_back(function_index, converted_index);
        reference_addresses.push_back(instruction.key.address);
        input.functions[function_index].instructions.push_back(std::move(converted));
        return {};
    }

    /// Attaches pre-resolved references to every captured instruction at its source address.
    /// Runtime resolves identities and the materializer attaches them to the indexed instructions.
    /// @param input Mutable bounded MASM input whose function and instruction indices match the runtime capture.
    /// @param instruction_locations Capture-built address index mapping each instruction to its owning function row.
    /// @param bindings Ordered project-resolved references; callers keep source order stable for deterministic output.
    /// @return Attachment counts, or a diagnostic for invalid capture indices or budget overflow.
    [[nodiscard]] core::Result<InstructionReferenceAttachment> attach_instruction_references(
        Input& input, const InstructionLocationIndex& instruction_locations,
        std::span<const InstructionReferenceBinding> bindings) const {
        constexpr auto maximum_reference_bindings = capture_limits.references + capture_limits.instructions;
        if (input.functions.size() > capture_limits.functions || bindings.size() > maximum_reference_bindings)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "MASM instruction reference attachment exceeds the per-file capture budget"));

        InstructionReferenceAttachment result;
        for (const auto& binding : bindings) {
            auto reference = binding.reference;
            if (binding.local_branch) {
                reference.kind = ReferenceKind::local_label;
                ++result.local_branch_count;
            }

            const auto locations = instruction_locations.find(binding.source_address);
            if (locations == instruction_locations.end())
                continue;
            for (const auto& [function_index, instruction_index] : locations->second) {
                if (function_index >= input.functions.size() ||
                    instruction_index >= input.functions[function_index].instructions.size() ||
                    input.functions[function_index].instructions[instruction_index].address != binding.source_address)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::conflict,
                        "MASM instruction reference index no longer matches its captured input"));
                input.functions[function_index].instructions[instruction_index].references.push_back(reference);
                ++result.attached_reference_count;
            }
        }

        return result;
    }

    /// Confirms a branch edge is local only when its destination instruction is in every owning function body.
    /// A decoded direct target alone is insufficient: address-taken code captures can end in an external JMP.
    /// @param input Bounded functions and decoded instructions captured for one MASM source file.
    /// @param instruction_locations Capture-built address index for the same input.
    /// @param source Address of the source instruction.
    /// @param target Direct branch destination being classified.
    /// @return True only when every captured source instance branches to an instruction in its own function.
    [[nodiscard]] static bool is_local_branch_target(
        const Input& input, const InstructionLocationIndex& instruction_locations,
        core::Address source, core::Address target) {
        const auto sources = instruction_locations.find(source);
        const auto destinations = instruction_locations.find(target);
        if (sources == instruction_locations.end() || sources->second.empty() ||
            destinations == instruction_locations.end())
            return false;

        return std::ranges::all_of(sources->second, [&](const auto& source_location) {
            const auto [function_index, instruction_index] = source_location;
            if (function_index >= input.functions.size() ||
                instruction_index >= input.functions[function_index].instructions.size())
                return false;
            const auto& instruction = input.functions[function_index].instructions[instruction_index];
            if (instruction.address != source || instruction.branch_target != target)
                return false;
            return std::ranges::any_of(destinations->second, [function_index](const auto& target_location) {
                return target_location.first == function_index;
            });
        });
    }

    /// Renders one bounded MASM implementation file without performing queries or file I/O.
    [[nodiscard]] core::Result<Output> materialize(const Input& input) const {
        if (input.implementation_relative_path.empty() ||
            std::filesystem::path{input.implementation_relative_path}.extension() != ".cpp" ||
            input.maximum_output_bytes == 0U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                      "MASM input requires a .cpp path and a positive output budget"));
        Output output;
        auto relative_path = std::filesystem::path{input.implementation_relative_path};
        relative_path.replace_extension(".asm");
        output.relative_path = relative_path.generic_string();
        std::set<std::string, std::less<>> public_names;
        std::map<std::string, ReferenceKind, std::less<>> external_names;
        std::size_t global_definition_bytes{};
        std::size_t read_only_data_bytes{};
        std::map<std::string, core::Address, std::less<>> read_only_data_addresses;
        struct SwitchTableLabel final {
            std::string name;
            std::uint64_t size{};
        };
        std::map<core::Address, SwitchTableLabel> switch_table_labels;
        std::set<core::Address> exported_instruction_labels;
        for (const auto& blob : input.read_only_data) {
            if (!valid_assembler_identifier(blob.label) || blob.bytes.empty() || blob.alignment == 0U ||
                blob.alignment > 4096U || !std::has_single_bit(blob.alignment) ||
                blob.bytes.size() > maximum_read_only_data_bytes -
                                        std::min(maximum_read_only_data_bytes, read_only_data_bytes) ||
                !read_only_data_addresses.emplace(blob.label, blob.source_address).second)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::invalid_argument,
                    "A MASM read-only data range has an invalid label, alignment, extent, or duplicate identity"));
            read_only_data_bytes += blob.bytes.size();
            if (blob.switch_table &&
                !switch_table_labels.emplace(blob.source_address,
                                             SwitchTableLabel{blob.label, static_cast<std::uint64_t>(blob.bytes.size())})
                     .second)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::conflict,
                    "Multiple captured MASM switch tables share one source address"));
            std::size_t previous_end{};
            for (const auto& relocation : blob.relocations) {
                if (relocation.width == 0U || relocation.offset < previous_end ||
                    relocation.offset > blob.bytes.size() || relocation.width > blob.bytes.size() - relocation.offset)
                    return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                              "A copied MASM address field overlaps or exceeds its range"));
                previous_end = relocation.offset + relocation.width;
                if (relocation.target.kind == ReferenceKind::local_label)
                    exported_instruction_labels.emplace(relocation.target.target);
            }
        }
        // A decoded direct branch may target an instruction captured in another private PROC. MASM scopes
        // ordinary instruction labels to their PROC, so such edges need a file-scope label even though both
        // instruction bodies are present in this object.
        std::set<core::Address> captured_instruction_addresses;
        for (const auto& function : input.functions)
            for (const auto& instruction : function.instructions)
                captured_instruction_addresses.emplace(instruction.address);
        for (const auto& function : input.functions) {
            std::set<core::Address> function_instruction_addresses;
            for (const auto& instruction : function.instructions)
                function_instruction_addresses.emplace(instruction.address);
            for (const auto& instruction : function.instructions)
                if (instruction.branch_target && direct_branch_reference_kind(instruction.assembly) &&
                    captured_instruction_addresses.contains(*instruction.branch_target) &&
                    !function_instruction_addresses.contains(*instruction.branch_target))
                    exported_instruction_labels.emplace(*instruction.branch_target);
        }
        for (const auto& function : input.functions)
            for (const auto& instruction : function.instructions)
                for (const auto& reference : instruction.references)
                    if (reference.kind == ReferenceKind::local_data) {
                        const auto label = read_only_data_addresses.find(reference.link_name);
                        if (label == read_only_data_addresses.end() || label->second != reference.target)
                            return std::unexpected(core::Error::make(
                                core::DiagnosticCode::invalid_argument,
                                "A MASM local-data reference has no matching copied read-only data label"));
                    }
        for (const auto& definition : input.global_definitions) {
            if (!valid_msvc_link_name(definition.msvc_link_name) || definition.bytes.empty() ||
                definition.alignment == 0U || definition.alignment > 4096U ||
                !std::has_single_bit(definition.alignment) ||
                definition.bytes.size() > maximum_global_definition_bytes -
                                              std::min(maximum_global_definition_bytes,
                                                       global_definition_bytes))
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::invalid_argument,
                    "A MASM global definition has an invalid linker name, alignment, extent, or data budget"));
            global_definition_bytes += definition.bytes.size();
            const auto assembler_link_name = assembler_name(definition.msvc_link_name);
            if (!public_names.emplace(assembler_link_name).second)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::conflict,
                    "Multiple MASM definitions resolve to the same MSVC decorated name: " +
                        definition.msvc_link_name));
        }
        const auto valid_definition_name = [](std::string_view name, bool public_definition) {
            return public_definition ? valid_symbol(name) : valid_assembler_identifier(name);
        };
        std::ostringstream code;
        code << ".code\n";
        code << "RECODE_MASM_PRESERVE_INSTRUCTION_LENGTH MACRO instruction_label, expected_length\n"
             << "    IF ($ - instruction_label) LT expected_length\n"
             << "        DB (expected_length - ($ - instruction_label)) DUP (90h)\n"
             << "    ENDIF\n"
             << "    .ERRNZ ($ - instruction_label) - expected_length\n"
             << "ENDM\n\n";
        // Render source-owned bodies first. Private captures are emitted only when a rendered operand uses them.
        std::vector<const Function*> ordered_functions;
        ordered_functions.reserve(input.functions.size());
        for (const auto& function : input.functions)
            if (function.public_definition)
                ordered_functions.push_back(std::addressof(function));
        for (const auto& function : input.functions)
            if (!function.public_definition)
                ordered_functions.push_back(std::addressof(function));
        std::set<std::string, std::less<>> used_operand_symbols;
        std::set<core::Address> public_instruction_addresses;
        std::map<core::Address, const Function*> private_instruction_owners;
        std::map<std::string, const Function*, std::less<>> private_functions_by_symbol;
        for (const auto& function : input.functions) {
            if (function.public_definition) {
                for (const auto& instruction : function.instructions)
                    public_instruction_addresses.emplace(instruction.address);
                continue;
            }
            private_functions_by_symbol.try_emplace(function.msvc_link_name, std::addressof(function));
            for (const auto& instruction : function.instructions)
                private_instruction_owners.try_emplace(instruction.address, std::addressof(function));
        }
        std::vector<const Function*> pending_private_functions;
        const auto retain_private_function = [&](const Function& function) {
            if (!function.public_definition && used_operand_symbols.emplace(function.msvc_link_name).second)
                pending_private_functions.push_back(std::addressof(function));
        };
        for (const auto& function : input.functions)
            if (!function.public_definition && function.emit_private_definition)
                retain_private_function(function);
        const auto retain_instruction_targets = [&](const Function& function) {
            for (const auto& instruction : function.instructions) {
                for (const auto& reference : instruction.references) {
                    if (reference.kind == ReferenceKind::local_label &&
                        !public_instruction_addresses.contains(reference.target)) {
                        if (const auto owner = private_instruction_owners.find(reference.target);
                            owner != private_instruction_owners.end())
                            retain_private_function(*owner->second);
                    } else if (const auto owner = private_functions_by_symbol.find(reference.link_name);
                               reference.kind != ReferenceKind::external &&
                               owner != private_functions_by_symbol.end()) {
                        retain_private_function(*owner->second);
                    }
                }
            }
        };
        for (const auto& function : input.functions)
            if (function.public_definition)
                retain_instruction_targets(function);
        for (std::size_t next{}; next < pending_private_functions.size(); ++next)
            retain_instruction_targets(*pending_private_functions[next]);
        std::size_t switch_table_reference_count{};
        auto remaining_instruction_labels = exported_instruction_labels;
        for (const auto* function_pointer : ordered_functions) {
            const auto& function = *function_pointer;
            if (!function.public_definition && !used_operand_symbols.contains(function.msvc_link_name))
                continue;
            if (!valid_definition_name(function.msvc_link_name, function.public_definition))
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::unsupported,
                    "A function definition has no valid MSVC decorated linker name: " + function.entity_id));
            const auto assembler_link_name = assembler_name(function.msvc_link_name);
            if (!public_names.emplace(assembler_link_name).second)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::conflict,
                    "Multiple definitions resolve to the same MSVC decorated name: " + function.msvc_link_name));

            // Validate all requested end boundaries against the captured instruction stream before
            // declaring any PUBLIC symbol. An end can be adjacent to another procedure's entry,
            // but its label must remain on this side of any subsequent ALIGN or procedure padding.
            std::set<core::Address> remaining_code_ends(function.code_end_boundaries.begin(),
                                                        function.code_end_boundaries.end());
            std::set<core::Address> emitted_code_ends;
            std::set<core::Address> remaining_code_starts(function.code_start_boundaries.begin(),
                                                          function.code_start_boundaries.end());
            std::set<core::Address> emitted_code_starts;
            if (!remaining_code_ends.empty() || !remaining_code_starts.empty())
                for (const auto& instruction : function.instructions) {
                    if (instruction.bytes.empty() ||
                        instruction.bytes.size() > std::numeric_limits<std::uint64_t>::max() - instruction.address.offset)
                        continue;
                    if (remaining_code_starts.erase(instruction.address))
                        emitted_code_starts.emplace(instruction.address);
                    const core::Address end{instruction.address.space,
                                            instruction.address.offset + instruction.bytes.size()};
                    if (remaining_code_ends.erase(end))
                        emitted_code_ends.emplace(end);
                }
            for (const auto& data : function.embedded_data) {
                if (data.bytes.empty() || data.bytes.size() >
                    std::numeric_limits<std::uint64_t>::max() - data.address.offset)
                    continue;
                if (remaining_code_starts.erase(data.address))
                    emitted_code_starts.emplace(data.address);
                const core::Address end{data.address.space, data.address.offset + data.bytes.size()};
                if (remaining_code_ends.erase(end))
                    emitted_code_ends.emplace(end);
            }
            const auto report_missing = [&](const auto& boundaries, std::string_view role) {
                for (const auto& boundary : boundaries) {
                    const auto message = std::format("Missing decoded code-{} boundary at {} for {}",
                        role, address_text(boundary), function.entity_id);
                    output.diagnostics.push_back(message);
                    output.has_materialization_errors = true;
                    code << assembler_error_directive(message, input.non_strict_errors);
                }
            };
            report_missing(remaining_code_ends, "end");
            report_missing(remaining_code_starts, "start");

            code << "ALIGN 16\n";
            const auto declare_boundaries = [&](const auto& boundaries, auto name_for) -> core::Result<void> {
                for (const auto& boundary : boundaries) {
                    const auto name = name_for(function.msvc_link_name, boundary);
                    if (!public_names.emplace(name).second)
                        return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                            "Duplicate MASM code-boundary linker symbol: " + name));
                    code << "PUBLIC " << name << '\n';
                }
                return {};
            };
            if (const auto declared = declare_boundaries(emitted_code_ends, function_code_end_link_name); !declared)
                return std::unexpected(declared.error());
            if (const auto declared = declare_boundaries(emitted_code_starts, function_code_start_link_name); !declared)
                return std::unexpected(declared.error());
            if (function.public_definition)
                code << "PUBLIC " << assembler_link_name << '\n';
            code << assembler_link_name << " PROC";
            if (!function.public_definition)
                code << " PRIVATE";
            code << '\n';
            if (function.instructions.empty()) {
                const auto message = "Missing decoded body for " + function.entity_id;
                output.has_materialization_errors = true;
                code << assembler_error_directive(message, input.non_strict_errors);
                output.diagnostics.push_back(message);
                code << "UD2\n";
                ++output.instruction_count;
            }
            std::vector<core::Address> instruction_addresses;
            instruction_addresses.reserve(function.instructions.size());
            for (const auto& instruction : function.instructions)
                instruction_addresses.push_back(instruction.address);
            std::ranges::sort(instruction_addresses);
            instruction_addresses.erase(std::unique(instruction_addresses.begin(), instruction_addresses.end()),
                                        instruction_addresses.end());
            // A contiguous emitted run preserves original relative distances if encodings retain their widths.
            std::map<core::Address, std::size_t> instruction_runs;
            std::size_t run{};
            for (std::size_t i{}; i < function.instructions.size(); ++i) {
                const auto& current = function.instructions[i];
                if (i != 0U) {
                    const auto& previous = function.instructions[i - 1U];
                    if (previous.address.space != current.address.space ||
                        previous.bytes.size() > std::numeric_limits<std::uint64_t>::max() - previous.address.offset ||
                        previous.address.offset + previous.bytes.size() != current.address.offset)
                        ++run;
                }
                instruction_runs.try_emplace(current.address, run);
            }
            // A single emission-order traversal validates both full PE code intervals and
            // the prefixes whose exact instruction lengths are encoded in UNWIND_INFO.
            // An address-only set would accept a hole or an out-of-order instruction between
            // two valid boundary labels. Do not protect ordinary body instruction lengths
            // just because their interval has an exception-directory entry.
            std::vector<std::uint8_t> exact_unwind_lengths(function.instructions.size());
            std::vector<std::uint8_t> runtime_code(function.instructions.size());
            std::map<core::Address, std::size_t> unwind_instruction_indexes;
            std::map<core::Address, const EmbeddedData*> embedded_data_by_address;
            if (!function.runtime_code_intervals.empty() || !function.unwind_layout_constraints.empty() ||
                !function.embedded_data.empty())
                for (std::size_t index{}; index < function.instructions.size(); ++index)
                    unwind_instruction_indexes.try_emplace(function.instructions[index].address, index);
            for (const auto& data : function.embedded_data) {
                if (data.bytes.empty() || data.bytes.size() >
                    std::numeric_limits<std::uint64_t>::max() - data.address.offset)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::unsupported,
                        "Embedded runtime data has an invalid address or byte extent in " + function.entity_id));
                if (!embedded_data_by_address.emplace(data.address, std::addressof(data)).second)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::conflict,
                        "Multiple embedded runtime data ranges begin at " + address_text(data.address)));
                const auto data_end = data.address.offset + data.bytes.size();
                const auto next_instruction = unwind_instruction_indexes.lower_bound(data.address);
                if (next_instruction != unwind_instruction_indexes.end() &&
                    next_instruction->first.space == data.address.space && next_instruction->first.offset < data_end)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::conflict,
                        "Embedded runtime data overlaps a captured instruction at " +
                            address_text(next_instruction->first)));
                if (next_instruction != unwind_instruction_indexes.begin()) {
                    const auto& previous = *std::prev(next_instruction);
                    if (previous.first.space == data.address.space &&
                        previous.second < function.instructions.size() &&
                        function.instructions[previous.second].bytes.size() <=
                            std::numeric_limits<std::uint64_t>::max() - previous.first.offset &&
                        previous.first.offset + function.instructions[previous.second].bytes.size() >
                            data.address.offset)
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::conflict,
                            "Embedded runtime data overlaps a captured instruction at " + address_text(data.address)));
                }
            }
            for (auto current = embedded_data_by_address.begin(); current != embedded_data_by_address.end(); ++current) {
                const auto next = std::next(current);
                if (next == embedded_data_by_address.end())
                    break;
                const auto& data = *current->second;
                if (next->first.space == current->first.space &&
                    current->first.offset + data.bytes.size() > next->first.offset)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::conflict,
                        "Embedded runtime data ranges overlap at " + address_text(next->first)));
            }

            const auto report_unwind_layout_error = [&](std::string message) {
                output.diagnostics.push_back(message);
                output.has_materialization_errors = true;
                output.has_unwind_layout_errors = true;
                code << assembler_error_directive(message, false);
            };
            // The address index below proves coverage, not emission order. The renderer
            // traverses the original vector, so a reversed, duplicate or overlapping instruction
            // can make an apparently complete runtime interval describe the wrong machine code.
            // Runtime normally sorts recovered instructions; enforce that contract at this boundary.
            if (!function.runtime_code_intervals.empty() || !function.unwind_layout_constraints.empty()) {
                for (std::size_t i = 1U; i < function.instructions.size(); ++i) {
                    const auto& previous = function.instructions[i - 1U];
                    const auto& current = function.instructions[i];
                    if (!(previous.address < current.address) ||
                        (previous.address.space == current.address.space &&
                         (previous.bytes.size() > std::numeric_limits<std::uint64_t>::max() - previous.address.offset ||
                          previous.address.offset + previous.bytes.size() > current.address.offset))) {
                        report_unwind_layout_error("Runtime-function instructions are not in nonoverlapping emission order at " +
                                                   address_text(current.address));
                        break;
                    }
                }
            }
            // Runtime intervals may contain selected data roots in addition to instructions.
            // Unwind constraints pass allow_embedded_data=false because code offsets cannot
            // refer into data bytes. The visitor receives complete instruction boundaries only.
            const auto visit_interval = [&](const core::Address& begin, const core::Address& end,
                                            bool allow_embedded_data, auto visit) {
                if (begin.space != end.space || begin.offset > end.offset)
                    return false;
                auto cursor = begin;
                while (cursor.offset < end.offset) {
                    if (const auto instruction = unwind_instruction_indexes.find(cursor);
                        instruction != unwind_instruction_indexes.end()) {
                        const auto& captured = function.instructions[instruction->second];
                        if (captured.bytes.empty() || captured.bytes.size() > end.offset - cursor.offset)
                            return false;
                        cursor.offset += captured.bytes.size();
                        visit(instruction->second, cursor.offset - begin.offset);
                        continue;
                    }
                    if (!allow_embedded_data)
                        return false;
                    const auto data = embedded_data_by_address.find(cursor);
                    if (data == embedded_data_by_address.end() ||
                        data->second->bytes.size() > end.offset - cursor.offset)
                        return false;
                    cursor.offset += data->second->bytes.size();
                }
                return cursor == end;
            };
            for (const auto& interval : function.runtime_code_intervals) {
                if (interval.begin == interval.end_exclusive ||
                    !visit_interval(interval.begin, interval.end_exclusive, true,
                        [&](std::size_t index, std::uint64_t) { runtime_code[index] = 1U; }))
                    report_unwind_layout_error("Runtime-function interval is not completely captured at " +
                                               address_text(interval.begin));
            }
            for (const auto& constraint : function.unwind_layout_constraints) {
                std::set<std::uint64_t> boundaries{0U};
                const auto valid = visit_interval(constraint.begin, constraint.end_exclusive, false,
                    [&](std::size_t index, std::uint64_t end_offset) {
                        exact_unwind_lengths[index] = 1U;
                        boundaries.emplace(end_offset);
                    });
                if (!valid || !std::ranges::all_of(constraint.operation_end_offsets, [&](auto offset) {
                        return boundaries.contains(offset);
                    }))
                    report_unwind_layout_error("Unwind layout does not match captured instruction boundaries at " +
                                               address_text(constraint.begin));
            }
            const auto preserve_local_short_branches = resolve_local_short_branch_layout(
                function.instructions, instruction_addresses, instruction_runs, input.preferred_image_base,
                input.relax_stack_alignment);
            auto embedded_data = embedded_data_by_address.begin();
            const auto emit_embedded_data = [&](const EmbeddedData& data) {
                if (emitted_code_starts.erase(data.address))
                    code << function_code_start_link_name(function.msvc_link_name, data.address) << "::\n";
                code << label_for(data.address) << ":\n"
                     << "; Selected data retained at its original runtime-function offset.\n";
                write_bytes(code, data.bytes);
                if (!emitted_code_ends.empty() &&
                    data.bytes.size() <= std::numeric_limits<std::uint64_t>::max() - data.address.offset) {
                    const core::Address end{data.address.space, data.address.offset + data.bytes.size()};
                    if (emitted_code_ends.erase(end))
                        code << function_code_end_link_name(function.msvc_link_name, end) << "::\n";
                }
                code << '\n';
            };
            std::size_t propagated_reference_count{};
            const auto propagated_references = infer_repeated_image_base_references(
                function, input.preferred_image_base, input.verified_dispatch_targets, propagated_reference_count);
            output.propagated_image_base_reference_count += propagated_reference_count;
            for (std::size_t instruction_index{}; instruction_index < function.instructions.size();
                 ++instruction_index) {
                const auto& instruction = function.instructions[instruction_index];
                if (instruction.bytes.empty() || instruction.bytes.size() > 15U)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::unsupported,
                        "An instruction has an invalid x86 encoding length in " + function.entity_id));
                while (embedded_data != embedded_data_by_address.end() &&
                       embedded_data->first < instruction.address) {
                    emit_embedded_data(*embedded_data->second);
                    ++embedded_data;
                }
                // A field emitted outside PROC needs file scope. Ordinary labels remain scoped so overlapping
                // Listing bodies do not each try to define the same file-scope identity.
                if (emitted_code_starts.erase(instruction.address))
                    code << function_code_start_link_name(function.msvc_link_name, instruction.address) << "::\n";
                code << label_for(instruction.address)
                     << (remaining_instruction_labels.erase(instruction.address) != 0U ? "::\n" : ":\n");
                const bool local_branch_target = instruction.branch_target &&
                    std::ranges::binary_search(instruction_addresses, *instruction.branch_target);
                const bool preserve_local_short = preserve_local_short_branches[instruction_index] != 0U;
                std::optional<Instruction> inferred_adjusted_instruction;
                if (const auto inferred = propagated_references.find(instruction_index);
                    inferred != propagated_references.end() && !inferred->second.empty()) {
                    inferred_adjusted_instruction = instruction;
                    inferred_adjusted_instruction->references.insert(inferred_adjusted_instruction->references.end(),
                                                                      inferred->second.begin(), inferred->second.end());
                }
                const auto& reference_source = inferred_adjusted_instruction
                    ? *inferred_adjusted_instruction : instruction;
                std::optional<Instruction> table_adjusted_instruction;
                for (std::size_t reference_index{}; reference_index < reference_source.references.size();
                     ++reference_index) {
                    const auto& reference = reference_source.references[reference_index];
                    // A verified switch table is emitted as local data in this companion. Keep its instruction
                    // references bound to that emitted definition even when Listing also names a C++ global
                    // that is absent from an assembly-only build.
                    if (reference.kind == ReferenceKind::local_label || reference.kind == ReferenceKind::function ||
                        reference.kind == ReferenceKind::import_pointer)
                        continue;
                    auto table = switch_table_labels.upper_bound(reference.target);
                    if (table != switch_table_labels.begin()) {
                        --table;
                        const auto& table_address = table->first;
                        if (table_address.space == reference.target.space &&
                            reference.target.offset >= table_address.offset) {
                            const auto table_offset = reference.target.offset - table_address.offset;
                            if (table_offset < table->second.size) {
                                if (!table_adjusted_instruction)
                                    table_adjusted_instruction = reference_source;
                                auto& adjusted = table_adjusted_instruction->references[reference_index];
                                adjusted.kind = ReferenceKind::local_data;
                                adjusted.link_name = table->second.name;
                                adjusted.addend = table_offset;
                                ++switch_table_reference_count;
                            }
                        }
                    }
                }
                const auto& rendered_instruction = table_adjusted_instruction
                    ? *table_adjusted_instruction : reference_source;
                auto rendered_mnemonic = std::string{mnemonic(rendered_instruction.assembly)};
                std::ranges::transform(rendered_mnemonic, rendered_mnemonic.begin(), [](unsigned char character) {
                    return static_cast<char>(std::toupper(character));
                });
                if (rendered_mnemonic == "UNKNOWN")
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::unsupported,
                        std::format("Cannot materialize UNKNOWN instruction text at {}:0x{:x}; decode the original "
                                    "instruction bytes before MASM emission",
                                    rendered_instruction.address.space.name(),
                                    rendered_instruction.address.offset)));
                std::vector<std::string_view> operand_symbols;
                std::vector<std::uint64_t> relocated_reference_targets;
                const auto rendered = render_instruction(rendered_instruction, local_branch_target,
                                                          instruction_addresses, input.preferred_image_base,
                                                          operand_symbols, relocated_reference_targets,
                                                          preserve_local_short,
                                                          input.relax_stack_alignment && !exact_unwind_lengths[instruction_index]);
                if (const auto required = input.required_switch_tables.find(instruction.address);
                    required != input.required_switch_tables.end() &&
                    (!switch_table_labels.contains(required->second) ||
                     !std::ranges::contains(relocated_reference_targets, required->second.offset))) {
                    const auto message = "Unresolved switch table at " + address_text(required->second) +
                                         " for dispatch load " + address_text(instruction.address);
                    output.has_materialization_errors = true;
                    code << assembler_error_directive(message, input.non_strict_errors);
                    output.diagnostics.push_back(message);
                }
                for (const auto symbol : operand_symbols)
                    used_operand_symbols.emplace(symbol);
                if (std::ranges::contains(operand_symbols, std::string_view{"__ImageBase"}))
                    external_names.try_emplace("__ImageBase", ReferenceKind::global);
                std::set<std::string, std::less<>> annotations;
                std::set<std::string, std::less<>> fallback_warnings;
                for (const auto& reference : rendered_instruction.references) {
                    if (std::ranges::contains(operand_symbols, std::string_view{reference.link_name}) &&
                        reference.kind == ReferenceKind::global && reference.addend != 0U)
                        fallback_warnings.emplace(
                            "; Warning: Exact generated global not found; using the nearest generated global plus offset.");
                    else if (std::ranges::contains(operand_symbols, std::string_view{reference.link_name}) &&
                             reference.kind == ReferenceKind::section_offset)
                        fallback_warnings.emplace(
                            "; Warning: No generated global was found; using the mapped section start plus offset.");
                    if (reference.kind == ReferenceKind::local_label || reference.display_name.empty() ||
                        reference.display_name.find('?') != std::string::npos ||
                        reference.display_name.starts_with("Symbols:"))
                        continue;
                    annotations.emplace(safe_comment(reference.display_name));
                }
                for (const auto& warning : fallback_warnings)
                    code << warning << '\n';
                for (const auto& annotation : annotations)
                    code << "; " << annotation << '\n';
                for (const auto& reference : rendered_instruction.references) {
                    if (reference.kind == ReferenceKind::local_label || reference.kind == ReferenceKind::local_data ||
                        valid_symbol(reference.link_name) ||
                        std::ranges::contains(relocated_reference_targets, reference.target.offset))
                        continue;
                    // Analysis may associate a runtime-computed register-indirect access with a data-flow
                    // destination. It is not a relocation unless the decoded operand actually encodes that
                    // address; reporting it here would turn a non-static access into a false assembly error.
                    if (rendered && !instruction_encodes_reference_target(
                                        *rendered, reference.target.offset, input.preferred_image_base))
                        continue;
                    // A numeric address is not a linkable replacement for a missing owner; retain an error marker.
                    output.has_materialization_errors = true;
                    code << assembler_error_directive(
                        std::format("Unresolved MASM reference at 0x{} to 0x{}",
                                     hex(instruction.address.offset), hex(reference.target.offset)),
                        input.non_strict_errors);
                }
                if (!rendered) {
                    // Missing decoded text cannot be represented faithfully; retain an error marker at the body.
                    output.has_materialization_errors = true;
                    code << assembler_error_directive(
                        std::format("Missing decoded instruction text at 0x{}", hex(instruction.address.offset)),
                        input.non_strict_errors);
                    output.diagnostics.push_back("Missing decoded instruction text at " +
                                                 address_text(instruction.address) + " in " + function.entity_id +
                                                 "; emitted an assembler error.");
                    if (exact_unwind_lengths[instruction_index] || runtime_code[instruction_index]) {
                        output.has_unwind_layout_errors = true;
                        code << assembler_error_directive("Missing instruction in runtime-function interval", false);
                    }
                } else {
                    // COFF cannot relocate REL8 to a separate object. Preserve diagnostic source, but
                    // never report the original layout as intact after widening a branch.
                    if (instruction.bytes.size() == 2U && is_relative_branch_mnemonic(rendered_mnemonic) &&
                        rendered->find(" NEAR PTR ") != std::string::npos) {
                        ++output.widened_branch_count;
                        output.has_materialization_errors = true;
                        const auto diagnostic = "Original short branch widened at " + address_text(instruction.address);
                        output.diagnostics.push_back(diagnostic);
                        if (exact_unwind_lengths[instruction_index]) {
                            output.has_unwind_layout_errors = true;
                            code << assembler_error_directive(
                                "Branch relaxation changes a protected unwind instruction", false);
                        } else {
                            code << assembler_error_directive(diagnostic, input.non_strict_errors);
                        }
                    }
                    const bool exact_unwind_bytes_are_relocation_free =
                        exact_unwind_lengths[instruction_index] && relocated_reference_targets.empty() &&
                        operand_symbols.empty() &&
                        // Check the effective instruction, including inferred/adjusted references.
                        // Otherwise literal emission can undo a successful symbolic relocation.
                        can_emit_exact_unwind_instruction_bytes(rendered_instruction, input.preferred_image_base);
                    if (exact_unwind_bytes_are_relocation_free) {
                        // MASM may canonicalize redundant prefixes or immediate-width choices. The unwind
                        // operation offsets describe the original instruction boundaries, so preserve the
                        // original encoding for position-independent, relocation-free prolog instructions.
                        code << "; Unwind-protected instruction encoded from captured bytes: "
                             << safe_comment(instruction.assembly) << '\n';
                        write_bytes(code, instruction.bytes);
                    } else {
                        code << *rendered << '\n';
                    }
                    const bool fixed_width_relative_branch =
                        is_relative_branch_mnemonic(rendered_mnemonic) &&
                        has_direct_relative_branch_operand(*rendered) &&
                        (local_branch_target || has_resolved_branch_reference(instruction));
                    if (exact_unwind_lengths[instruction_index]) {
                        // COFF cannot express a byte-sized difference between labels in separate
                        // objects. Literal emission above is exact by construction; all instructions
                        // with symbolic or position-relative operands retain an assembler-time check.
                        if (!exact_unwind_bytes_are_relocation_free)
                            code << ".ERRNZ ($ - " << label_for(instruction.address) << ") - "
                                 << instruction.bytes.size() << "\n";
                    } else if (rendered_mnemonic != "NOP" && !fixed_width_relative_branch) {
                        code << "RECODE_MASM_PRESERVE_INSTRUCTION_LENGTH " << label_for(instruction.address) << ", "
                             << instruction.bytes.size() << "\n";
                    }
                }
                for (const auto& reference : rendered_instruction.references) {
                    if (reference.kind == ReferenceKind::local_data)
                        continue;
                    if (!valid_symbol(reference.link_name) && rendered &&
                        !instruction_encodes_reference_target(*rendered, reference.target.offset,
                                                               input.preferred_image_base))
                        continue;
                    // ml64 records even an unused EXTERN in COFF. Analysis-only edges (e.g. a switch table
                    // described by an indexed image-relative displacement) do not create linker dependencies.
                    if (!valid_symbol(reference.link_name) &&
                        std::ranges::contains(relocated_reference_targets, reference.target.offset))
                        continue;
                    if (!valid_symbol(reference.link_name) ||
                        std::ranges::contains(operand_symbols, std::string_view{reference.link_name}))
                        add_external(reference, external_names, output.diagnostics, output.has_materialization_errors);
                }
                // Emit the exclusive end after the instruction AND its length-preservation macro.
                // A widened branch or assembler padding now moves the boundary symbol naturally.
                // Double colon makes the label visible outside PROC; PUBLIC above exposes it to COFF.
                if (!emitted_code_ends.empty() &&
                    instruction.bytes.size() <= std::numeric_limits<std::uint64_t>::max() - instruction.address.offset) {
                    const core::Address end{instruction.address.space,
                                            instruction.address.offset + instruction.bytes.size()};
                    if (emitted_code_ends.erase(end))
                        code << function_code_end_link_name(function.msvc_link_name, end) << "::\n";
                }
                code << '\n';
                ++output.instruction_count;
            }
            while (embedded_data != embedded_data_by_address.end()) {
                emit_embedded_data(*embedded_data->second);
                ++embedded_data;
            }
            code << assembler_link_name << " ENDP\n\n";
        }

        std::ostringstream read_only_data;
        const bool has_emitted_read_only_data = !input.read_only_data.empty();
        if (has_emitted_read_only_data) {
            read_only_data << "recode_masm_rdata SEGMENT ALIGN(16) READ ALIAS(\".rdata\") 'CONST'\n";
            for (const auto& blob : input.read_only_data) {
                read_only_data << "ALIGN " << blob.alignment << '\n';
                read_only_data << blob.label << (blob.switch_table ? " LABEL DWORD\n" : " LABEL BYTE\n");
                const auto bytes = std::span<const std::uint8_t>{blob.bytes};
                std::size_t cursor{};
                for (const auto& field : blob.relocations) {
                    write_bytes(read_only_data, bytes.subspan(cursor, field.offset - cursor));
                    const auto& target = field.target;
                    std::string expression;
                    const auto relocation_addend = target.addend;
                    const auto relocation_kind = target.kind;
                    if (target.kind == ReferenceKind::local_label &&
                        !remaining_instruction_labels.contains(target.target)) {
                        expression = label_for(target.target);
                    } else if (target.kind == ReferenceKind::local_data) {
                        if (const auto label = read_only_data_addresses.find(target.link_name);
                            label != read_only_data_addresses.end() && label->second == target.target)
                            expression = target.link_name;
                    } else if (target.kind != ReferenceKind::local_data && target.kind != ReferenceKind::local_label &&
                               valid_symbol(target.link_name) &&
                               (field.width == 4U || field.width == 8U)) {
                        expression = assembler_name(target.link_name);
                        add_external(target, external_names, output.diagnostics, output.has_materialization_errors);
                    }
                    const bool pointer = field.encoding == MemoryRelocationEncoding::pointer;
                    if (expression.empty() || field.width != (pointer ? 8U : 4U)) {
                        const core::Address source{blob.source_address.space, blob.source_address.offset + field.offset};
                        const auto diagnostic = "Unresolved copied address field at " + address_text(source) +
                                                "; original bytes retained because no symbolic relocation was proven.";
                        output.diagnostics.push_back(diagnostic);
                        output.has_materialization_errors = true;
                        read_only_data << assembler_error_directive(
                            std::format("Unresolved copied address field at 0x{}", hex(source.offset)),
                            input.non_strict_errors);
                        if (field.width > bytes.size() - cursor)
                            return std::unexpected(core::Error::make(
                                core::DiagnosticCode::invalid_argument,
                                "A copied MASM address field extends beyond its source bytes"));
                        write_bytes(read_only_data, bytes.subspan(cursor, field.width));
                    } else {
                        if (relocation_addend != 0U &&
                            (relocation_kind == ReferenceKind::global ||
                             relocation_kind == ReferenceKind::section_offset)) {
                            read_only_data << (relocation_kind == ReferenceKind::global
                                ? "; Warning: Exact generated global not found; using the nearest generated global plus offset.\n"
                                : "; Warning: No generated global was found; using the mapped section start plus offset.\n");
                        }
                        read_only_data << (pointer ? "DQ OFFSET " :
                                           field.encoding == MemoryRelocationEncoding::image_relative
                                               ? "DD IMAGEREL " : "DD SECTIONREL ") << expression;
                        if (relocation_addend != 0U)
                            read_only_data << " + 0" << hex(relocation_addend) << 'h';
                        read_only_data << '\n';
                    }
                    cursor = field.offset + field.width;
                }
                write_bytes(read_only_data, bytes.subspan(cursor));
            }
            read_only_data << "recode_masm_rdata ENDS\n";
        }

        std::ostringstream global_data;
        std::vector<const GlobalDefinition*> ordered_global_definitions;
        ordered_global_definitions.reserve(input.global_definitions.size());
        for (const auto& definition : input.global_definitions)
            ordered_global_definitions.push_back(std::addressof(definition));
        std::ranges::sort(ordered_global_definitions, [](const auto* left, const auto* right) {
            return std::tie(left->writable, left->source_address, left->msvc_link_name) <
                   std::tie(right->writable, right->source_address, right->msvc_link_name);
        });
        for (const bool writable : {false, true}) {
            auto position = std::ranges::find_if(ordered_global_definitions, [writable](const auto* definition) {
                return definition->writable == writable;
            });
            if (position == ordered_global_definitions.end())
                continue;
            const auto segment = writable ? "recode_masm_global_data" : "recode_masm_global_rdata";
            global_data << segment << " SEGMENT ALIGN(16) "
                        << (writable ? "READ WRITE ALIAS(\".data\") 'DATA'\n"
                                     : "READ ALIAS(\".rdata\") 'CONST'\n");
            while (position != ordered_global_definitions.end()) {
                if ((*position)->writable != writable) {
                    ++position;
                    continue;
                }
                const auto group_begin = position;
                const auto& first = **group_begin;
                while (position != ordered_global_definitions.end() && (*position)->writable == writable &&
                       (*position)->source_address == first.source_address)
                    ++position;
                for (auto alias = group_begin; alias != position; ++alias)
                    if ((*alias)->bytes != first.bytes)
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::conflict,
                            "MASM globals at the same source address have inconsistent captured extents"));
                global_data << "ALIGN " << first.alignment << '\n';
                for (auto alias = group_begin; alias != position; ++alias) {
                    const auto name = assembler_name((*alias)->msvc_link_name);
                    global_data << "PUBLIC " << name << '\n' << name << " LABEL BYTE\n";
                }
                global_data << "; Source address " << address_text(first.source_address) << '\n';
                write_bytes(global_data, first.bytes);
            }
            global_data << segment << " ENDS\n";
        }

        std::ostringstream assembly;
        assembly << "; Generated companion for " << safe_comment(input.implementation_relative_path) << ".\n";
        assembly << "; Function bodies use decoded instructions; address-backed globals are emitted as MASM data.\n";
        // MSVC decorated names are case-sensitive; MASM otherwise folds identifiers to uppercase.
        assembly << "OPTION CASEMAP:NONE\n";
        for (const auto& [name, kind] : external_names) {
            if (public_names.contains(name))
                continue;
            assembly << "EXTERN " << name
                     << (kind == ReferenceKind::function ? ":PROC\n"
                         : kind == ReferenceKind::import_pointer ? ":QWORD\n"
                                                                 : ":BYTE\n");
        }
        assembly << "\n\n\n; Generated MASM companion from decoded instruction text; runtime equivalence is not asserted.\n";
        assembly << code.str();
        assembly << global_data.str();
        if (has_emitted_read_only_data)
            assembly << read_only_data.str();
        assembly << "END\n";
        output.content = assembly.str();
        output.switch_table_reference_count = switch_table_reference_count;
        if (output.content.size() > input.maximum_output_bytes)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                      "MASM output exceeds its per-file byte budget"));
        output.compile_ready = !output.has_unwind_layout_errors &&
                               (input.non_strict_errors || !output.has_materialization_errors);
        return output;
    }

private:
    static constexpr std::size_t maximum_global_definition_bytes{16U * 1024U * 1024U};
    static constexpr std::size_t maximum_read_only_data_bytes{16U * 1024U * 1024U};

    [[nodiscard]] static std::string assembler_name(std::string_view link_name) {
        return data_sections::assembler_link_name(link_name);
    }

    [[nodiscard]] static std::string_view mnemonic(std::string_view assembly) noexcept {
        const auto begin = assembly.find_first_not_of(" \t");
        if (begin == std::string_view::npos)
            return {};
        const auto end = assembly.find_first_of(" \t", begin);
        return assembly.substr(begin, end == std::string_view::npos ? std::string_view::npos : end - begin);
    }

    [[nodiscard]] static bool is_conditional_branch(std::string_view value) noexcept {
        static constexpr std::array branches{
            std::string_view{"JA"}, std::string_view{"JAE"}, std::string_view{"JB"}, std::string_view{"JBE"},
            std::string_view{"JC"}, std::string_view{"JCXZ"}, std::string_view{"JE"}, std::string_view{"JG"},
            std::string_view{"JGE"}, std::string_view{"JL"}, std::string_view{"JLE"}, std::string_view{"JNA"},
            std::string_view{"JNAE"}, std::string_view{"JNB"}, std::string_view{"JNBE"}, std::string_view{"JNC"},
            std::string_view{"JNE"}, std::string_view{"JNG"}, std::string_view{"JNGE"}, std::string_view{"JNL"},
            std::string_view{"JNLE"}, std::string_view{"JNO"}, std::string_view{"JNP"}, std::string_view{"JNS"},
            std::string_view{"JNZ"}, std::string_view{"JO"}, std::string_view{"JP"}, std::string_view{"JPE"},
            std::string_view{"JPO"}, std::string_view{"JS"}, std::string_view{"JZ"}, std::string_view{"JECXZ"},
            std::string_view{"JRCXZ"}};
        return std::ranges::find(branches, value) != branches.end();
    }

    [[nodiscard]] static bool is_relative_branch_mnemonic(std::string_view value) noexcept {
        return value == "JMP" || value == "JMPQ" || is_conditional_branch(value);
    }

    /// Exact bytes are only an alternative encoding for relocation-free instructions.
    /// Parse each complete operand before accepting it: a size qualifier such as QWORD PTR
    /// must not hide a RIP-relative or absolute bracket expression from the safety check.
    [[nodiscard]] static bool can_emit_exact_unwind_instruction_bytes(const Instruction& instruction,
                                                                      std::uint64_t preferred_image_base) {
        if (instruction.bytes.empty() || preferred_image_base == 0U || instruction.branch_target ||
            !instruction.references.empty())
            return false;

        const auto trim = [](std::string_view value) {
            const auto first = value.find_first_not_of(" \t\r\n");
            if (first == std::string_view::npos)
                return std::string_view{};
            return value.substr(first, value.find_last_not_of(" \t\r\n") - first + 1U);
        };
        const auto assembly = trim(std::string_view{instruction.assembly}.substr(
            0U, instruction.assembly.find_first_of(";#")));
        if (assembly.empty())
            return false;
        const auto operation = normalized_instruction_mnemonic(assembly);
        const bool indirect_allowed = operation == "CALL" || operation == "CALLQ" ||
                                      operation == "JMP" || operation == "JMPQ";
        // Conditional jumps, LOOP and XBEGIN always contain a position-dependent displacement.
        // Unknown CALL/JMP spellings must not bypass this policy either.
        if (!indirect_allowed && (operation.starts_with('J') || operation.starts_with("CALL") ||
                                  operation.starts_with("LOOP") || operation == "XBEGIN"))
            return false;

        const auto operation_end = assembly.find_first_of(" \t");
        if (operation_end == std::string_view::npos)
            return !indirect_allowed;
        auto operands = trim(assembly.substr(operation_end + 1U));
        if (operands.empty())
            return !indirect_allowed;
        bool first_operand = true;
        while (!operands.empty()) {
            const auto comma = operands.find(',');
            const auto operand = trim(operands.substr(0U, comma));
            if (operand.empty() || (indirect_allowed && (!first_operand || comma != std::string_view::npos)))
                return false;
            const auto open = operand.find('[');
            if (open != std::string_view::npos) {
                const auto close = operand.find(']', open + 1U);
                if (close == std::string_view::npos || close + 1U != operand.size())
                    return false;
                // Only an optional data-size qualifier may precede the bracket. Segment
                // overrides and symbol+register expressions require the normal symbolic path.
                const auto qualifier = normalized_register_token(operand.substr(0U, open));
                constexpr std::array<std::string_view, 12U> memory_qualifiers{
                    "", "BYTEPTR", "WORDPTR", "DWORDPTR", "QWORDPTR", "FWORDPTR",
                    "TBYTEPTR", "OWORDPTR", "XMMWORDPTR", "YMMWORDPTR", "ZMMWORDPTR", "MMWORDPTR"};
                if (!std::ranges::contains(memory_qualifiers, qualifier))
                    return false;
                const auto expression = references::parse_address_expression(
                    operand.substr(open + 1U, close - open - 1U));
                if (!expression || expression->ambiguous_base ||
                    (expression->base.empty() && expression->index.empty()) ||
                    (!expression->base.empty() && !gpr_alias(expression->base)) ||
                    (!expression->index.empty() && !gpr_alias(expression->index)) ||
                    (expression->displacement && *expression->displacement >= preferred_image_base))
                    return false;
            } else if (const auto reg = gpr_alias(operand)) {
                if (indirect_allowed && reg->width != 8U)
                    return false;
            } else {
                if (indirect_allowed)
                    return false;
                auto literal = operand;
                if (literal.starts_with('-') || literal.starts_with('+'))
                    literal = trim(literal.substr(1U));
                if (const auto immediate = references::parse_unsigned_literal(literal)) {
                    if (*immediate >= preferred_image_base)
                        return false;
                } else if (!is_vector_or_fpu_register_token(operand)) {
                    // Unknown or symbolic operands are not proof of position independence.
                    return false;
                }
            }
            first_operand = false;
            if (comma == std::string_view::npos)
                break;
            operands = trim(operands.substr(comma + 1U));
            if (operands.empty())
                return false;
        }
        return true;
    }

    [[nodiscard]] static bool has_resolved_branch_reference(const Instruction& instruction) noexcept {
        return std::ranges::any_of(instruction.references, [](const ResolvedReference& reference) {
            return reference.kind == ReferenceKind::local_label ||
                   (reference.kind == ReferenceKind::function && valid_symbol(reference.link_name));
        });
    }

    [[nodiscard]] static bool is_general_purpose_register(std::string_view value) {
        return gpr_alias(value).has_value();
    }

    [[nodiscard]] static std::string_view first_operand(std::string_view assembly) noexcept {
        return first_masm_operand(assembly);
    }

    [[nodiscard]] static std::string proven_image_base_anchor(
        const Instruction& instruction, std::uint64_t preferred_image_base,
        const ReferenceAddressIndex* projected, bool allow_numeric_without_reference) {
        if (preferred_image_base == 0U || instruction.branch_target ||
            normalized_register_token(mnemonic(instruction.assembly)) != "LEA")
            return {};
        const auto destination = gpr_alias(first_operand(instruction.assembly));
        if (!destination || destination->width != 8U)
            return {};
        const auto numeric = memory_operand(instruction.assembly, preferred_image_base, 0U);
        const auto operands = first_two_masm_operands(instruction.assembly);
        const bool numeric_anchor = numeric && !numeric->indexed;
        if (!numeric_anchor && (!operands || operands->second != "[__ImageBase]"))
            return {};
        if (numeric_anchor && allow_numeric_without_reference)
            return std::string{destination->parent};
        const auto matches = [&](const core::Address& address) {
            return address.space == instruction.address.space && address.offset == preferred_image_base;
        };
        if (std::ranges::any_of(instruction.references, [&](const ResolvedReference& reference) {
                return reference.kind != ReferenceKind::external && matches(reference.target);
            }))
            return std::string{destination->parent};
        if (projected) {
            const auto found = projected->find(instruction.address);
            if (found != projected->end() && std::ranges::any_of(found->second, [&](const core::Reference& edge) {
                    return edge.target && !edge.external && matches(*edge.target);
                }))
                return std::string{destination->parent};
        }
        return {};
    }

    struct ImageBaseAnalysis {
        std::vector<GprMask> before;
        std::vector<GprMask> entry_reachable_before;
        std::vector<GprMask> zero_extended_before;
        std::vector<std::size_t> predecessors;
        std::size_t image_base_anchor_count{};
    };

    /// A finite must-analysis over the captured CFG. A bit means every reached predecessor supplies ImageBase.
    /// Unknown effects kill bits; a full-width MOV copies a bit; a proven LEA establishes one.
    /// Only captured direct/verified indirect edges and contiguous fallthrough are admitted.
    [[nodiscard]] static ImageBaseAnalysis analyze_image_bases(
        const Function& function, std::uint64_t preferred_image_base,
        const std::map<core::Address, std::vector<core::Address>>& verified_dispatch_targets,
        const ReferenceAddressIndex* projected, bool allow_numeric_without_reference) {
        const auto count = function.instructions.size();
        ImageBaseAnalysis result{std::vector<GprMask>(count), std::vector<GprMask>(count),
                                 std::vector<GprMask>(count), std::vector<std::size_t>(count)};
        if (count == 0U || count > capture_limits.instructions || preferred_image_base == 0U)
            return result;
        std::map<core::Address, std::size_t> locations;
        for (std::size_t i{}; i < count; ++i)
            if (!locations.emplace(function.instructions[i].address, i).second)
                return result;

        struct Transfer {
            GprMask kill{};
            GprMask establish{};
            GprMask zero_extend{};
            GprMask copy_from{};
            GprMask copy_to{};
        };
        std::vector<Transfer> transfers(count);
        std::vector<std::vector<std::size_t>> successors(count);
        for (std::size_t i{}; i < count; ++i) {
            const auto& instruction = function.instructions[i];
            const auto operation = normalized_register_token(mnemonic(instruction.assembly));
            auto& transfer = transfers[i];
            const auto effects = gpr_effects(instruction);
            transfer.kill = effects.writes;
            transfer.zero_extend = effects.zero_extends;
            transfer.establish = register_mask(proven_image_base_anchor(
                instruction, preferred_image_base, projected, allow_numeric_without_reference));
            result.image_base_anchor_count += static_cast<std::size_t>(transfer.establish != 0U);
            if (operation == "MOV")
                if (const auto operands = first_two_masm_operands(instruction.assembly)) {
                    const auto destination = gpr_alias(operands->first);
                    const auto source = gpr_alias(operands->second);
                    if (destination && source && destination->width == 8U && source->width == 8U) {
                        transfer.copy_from = source->mask;
                        transfer.copy_to = destination->mask;
                    }
                }
            auto& edges = successors[i];
            const auto add_edge = [&](const core::Address& target) {
                if (const auto found = locations.find(target); found != locations.end())
                    edges.push_back(found->second);
            };
            if (instruction.branch_target)
                add_edge(*instruction.branch_target);
            if (operation.starts_with('J') || operation.starts_with("LOOP")) {
                if (projected)
                    if (const auto found = projected->find(instruction.address); found != projected->end())
                        for (const auto& edge : found->second)
                            if (edge.target && (edge.kind == core::ReferenceKind::computed_jump ||
                                                edge.kind == core::ReferenceKind::conditional_computed_jump))
                                add_edge(*edge.target);
                if (const auto found = verified_dispatch_targets.find(instruction.address);
                    found != verified_dispatch_targets.end())
                    for (const auto& target : found->second)
                        add_edge(target);
            }
            const bool terminal = operation.starts_with("JMP") || operation.starts_with("RET") ||
                                  operation == "UD2" || operation == "HLT" || operation.starts_with("IRET");
            if (!terminal && !instruction.bytes.empty() &&
                instruction.bytes.size() <= std::numeric_limits<std::uint64_t>::max() - instruction.address.offset)
                add_edge({instruction.address.space, instruction.address.offset + instruction.bytes.size()});
            std::ranges::sort(edges);
            edges.erase(std::unique(edges.begin(), edges.end()), edges.end());
            for (const auto target : edges)
                ++result.predecessors[target];
        }

        struct RegisterFacts {
            GprMask image_base{};
            GprMask zero_extended{};
            bool operator==(const RegisterFacts&) const = default;
        };
        // The two analyses differ only in their roots, never in transfer or merge semantics.
        // Keep one solver so newly supported instructions cannot diverge between discovery and rendering.
        const auto solve = [&](bool all_roots) {
            std::vector<std::optional<RegisterFacts>> states(count);
            std::vector<std::uint8_t> queued(count);
            std::vector<std::size_t> pending;
            pending.reserve(count);
            const auto merge = [&](std::size_t i, RegisterFacts incoming) {
                const auto merged = states[i]
                    ? RegisterFacts{static_cast<GprMask>(states[i]->image_base & incoming.image_base),
                                    static_cast<GprMask>(states[i]->zero_extended & incoming.zero_extended)}
                    : incoming;
                if (states[i] && *states[i] == merged)
                    return;
                states[i] = merged;
                if (!queued[i]) {
                    queued[i] = 1U;
                    pending.push_back(i);
                }
            };
            merge(0U, {});
            if (all_roots)
                for (std::size_t i{1U}; i < count; ++i)
                    if (result.predecessors[i] == 0U)
                        merge(i, {});
            while (!pending.empty()) {
                const auto i = pending.back();
                pending.pop_back();
                queued[i] = 0U;
                const auto incoming = *states[i];
                const auto& transfer = transfers[i];
                auto outgoing = RegisterFacts{
                    static_cast<GprMask>((incoming.image_base & ~transfer.kill) | transfer.establish),
                    static_cast<GprMask>((incoming.zero_extended & ~transfer.kill) | transfer.zero_extend)};
                if (incoming.image_base & transfer.copy_from)
                    outgoing.image_base = static_cast<GprMask>(outgoing.image_base | transfer.copy_to);
                if (incoming.zero_extended & transfer.copy_from)
                    outgoing.zero_extended = static_cast<GprMask>(outgoing.zero_extended | transfer.copy_to);
                for (const auto target : successors[i])
                    merge(target, outgoing);
            }
            return states;
        };

        // All-root facts are authoritative for relocation inference and guard bounds. Entry-only facts
        // are a discovery hint while unresolved computed-jump edges can leave case roots disconnected.
        const auto conservative = solve(true);
        const auto entry = solve(false);
        for (std::size_t i{}; i < count; ++i) {
            if (conservative[i]) {
                result.before[i] = conservative[i]->image_base;
                result.zero_extended_before[i] = conservative[i]->zero_extended;
            }
            if (entry[i])
                result.entry_reachable_before[i] = entry[i]->image_base;
        }
        return result;
    }

    [[nodiscard]] static bool has_relocatable_instruction_reference(const ResolvedReference& reference) noexcept {
        return reference.kind == ReferenceKind::local_label ||
               (reference.kind != ReferenceKind::external && valid_symbol(reference.link_name));
    }

    /// Static target witnesses are independent of register allocation. The CFG must prove the
    /// image-base value at each use; conflicting symbol identities for a target are never inferred.
    [[nodiscard]] static std::map<std::size_t, std::vector<ResolvedReference>>
    infer_repeated_image_base_references(
        const Function& function, std::uint64_t preferred_image_base,
        const std::map<core::Address, std::vector<core::Address>>& verified_dispatch_targets,
        std::size_t& inferred_count) {
        std::map<std::size_t, std::vector<ResolvedReference>> inferred;
        if (preferred_image_base == 0U || function.instructions.size() < 2U)
            return inferred;
        const auto analysis = analyze_image_bases(function, preferred_image_base,
                                                   verified_dispatch_targets, nullptr, false);
        const auto proven_target = [&](std::size_t i, const MemoryOperand& operand)
            -> std::optional<core::Address> {
            const auto base = gpr_alias(operand.base_register);
            if (!operand.indexed || !operand.has_unscaled_register || !base || base->width != 8U ||
                !(analysis.before[i] & base->mask) ||
                operand.literal_value > std::numeric_limits<std::uint64_t>::max() - preferred_image_base)
                return std::nullopt;
            return core::Address{function.instructions[i].address.space, preferred_image_base + operand.literal_value};
        };
        std::map<core::Address, ResolvedReference> witnesses;
        std::set<core::Address> ambiguous;
        for (std::size_t i{}; i < function.instructions.size(); ++i) {
            const auto& instruction = function.instructions[i];
            if (!analysis.before[i] || instruction.references.empty())
                continue;
            for_each_memory_operand(instruction.assembly, [&](const MemoryOperand& operand) {
                const auto target = proven_target(i, operand);
                if (!target || ambiguous.contains(*target))
                    return true;
                for (const auto& reference : instruction.references) {
                    if (reference.target != *target ||
                        (reference.kind != ReferenceKind::global && reference.kind != ReferenceKind::section_offset) ||
                        !has_relocatable_instruction_reference(reference))
                        continue;
                    const auto [existing, inserted] = witnesses.try_emplace(*target, reference);
                    if (!inserted && (existing->second.kind != reference.kind ||
                                      existing->second.link_name != reference.link_name ||
                                      existing->second.addend != reference.addend)) {
                        witnesses.erase(existing);
                        ambiguous.emplace(*target);
                        break;
                    }
                }
                return true;
            });
        }
        if (witnesses.empty())
            return inferred;
        for (std::size_t i{}; i < function.instructions.size(); ++i) {
            if (!analysis.before[i])
                continue;
            const auto& instruction = function.instructions[i];
            for_each_memory_operand(instruction.assembly, [&](const MemoryOperand& operand) {
                const auto target = proven_target(i, operand);
                if (!target)
                    return true;
                const auto witness = witnesses.find(*target);
                if (witness == witnesses.end() ||
                    std::ranges::any_of(instruction.references, [&](const ResolvedReference& reference) {
                        return reference.target == *target && has_relocatable_instruction_reference(reference);
                    }))
                    return true;
                auto& entries = inferred[i];
                if (std::ranges::none_of(entries, [&](const ResolvedReference& item) { return item.target == *target; })) {
                    entries.push_back(witness->second);
                    ++inferred_count;
                }
                return true;
            });
        }
        return inferred;
    }

    /// Rewrites aligned vector moves only for stack-relative memory operands, whose effective alignment can vary
    /// with the recovered frame layout. Memory-mapped globals retain their original alignment contract.
    static void normalize_alignment_sensitive_move(std::string& assembly) {
        bool stack_relative{};
        for (auto open = assembly.find('['); open != std::string::npos && !stack_relative;
             open = assembly.find('[', open + 1U)) {
            const auto close = assembly.find(']', open + 1U);
            if (close == std::string::npos)
                break;
            auto address = std::string_view{assembly}.substr(open + 1U, close - open - 1U);
            for (std::size_t cursor{}; cursor < address.size();) {
                if (!std::isalnum(static_cast<unsigned char>(address[cursor])) && address[cursor] != '_') {
                    ++cursor;
                    continue;
                }
                auto end = cursor + 1U;
                while (end < address.size() &&
                       (std::isalnum(static_cast<unsigned char>(address[end])) || address[end] == '_'))
                    ++end;
                const auto reg = canonical_gpr_register(address.substr(cursor, end - cursor));
                if (reg == "RSP" || reg == "RBP") {
                    stack_relative = true;
                    break;
                }
                cursor = end;
            }
        }
        if (!stack_relative)
            return;

        const auto operation = mnemonic(assembly);
        std::string normalized{operation};
        std::ranges::transform(normalized, normalized.begin(), [](unsigned char character) {
            return static_cast<char>(std::toupper(character));
        });
        static constexpr std::array equivalents{
            std::pair{std::string_view{"MOVAPS"}, std::string_view{"MOVUPS"}},
            std::pair{std::string_view{"MOVAPD"}, std::string_view{"MOVUPD"}},
            std::pair{std::string_view{"MOVDQA"}, std::string_view{"MOVDQU"}},
            std::pair{std::string_view{"VMOVAPS"}, std::string_view{"VMOVUPS"}},
            std::pair{std::string_view{"VMOVAPD"}, std::string_view{"VMOVUPD"}},
            std::pair{std::string_view{"VMOVDQA"}, std::string_view{"VMOVDQU"}},
            std::pair{std::string_view{"VMOVDQA32"}, std::string_view{"VMOVDQU32"}},
            std::pair{std::string_view{"VMOVDQA64"}, std::string_view{"VMOVDQU64"}},
        };
        const auto equivalent = std::ranges::find_if(equivalents, [&normalized](const auto& candidate) {
            return candidate.first == normalized;
        });
        if (equivalent != equivalents.end())
            assembly.replace(0U, operation.size(), equivalent->second);
    }

    /// Returns the MASM qualifier that preserves an encoded direct relative-branch width.
    [[nodiscard]] static std::string_view relative_branch_width_qualifier(
        std::string_view normalized_mnemonic, std::size_t instruction_length) noexcept {
        if (normalized_mnemonic == "JMP" || normalized_mnemonic == "JMPQ") {
            if (instruction_length == 2U)
                return " SHORT ";
            if (instruction_length == 5U)
                return " NEAR PTR ";
        } else if (is_conditional_branch(normalized_mnemonic)) {
            if (instruction_length == 2U)
                return " SHORT ";
            if (instruction_length == 6U)
                return " NEAR PTR ";
        }
        return {};
    }

    /// Distinguishes direct branch operands from register- and memory-indirect branches.
    [[nodiscard]] static bool has_direct_relative_branch_operand(std::string_view assembly) {
        const auto operation_end = assembly.find_first_of(" \t");
        if (operation_end == std::string_view::npos)
            return false;
        auto operand = assembly.substr(operation_end);
        const auto first = operand.find_first_not_of(" \t");
        if (first == std::string_view::npos)
            return false;
        operand.remove_prefix(first);
        if (operand.find_first_of("[]") != std::string_view::npos)
            return false;
        if (operand.starts_with("SHORT "))
            operand.remove_prefix(6U);
        else if (operand.starts_with("NEAR PTR "))
            operand.remove_prefix(9U);
        return !is_general_purpose_register(operand);
    }

    [[nodiscard]] static std::optional<std::uint64_t> numeric_relative_branch_value(
        std::string_view assembly) noexcept {
        const auto operation_end = assembly.find_first_of(" \t");
        if (operation_end == std::string_view::npos)
            return std::nullopt;
        auto operand = assembly.substr(operation_end);
        const auto first = operand.find_first_not_of(" \t");
        if (first == std::string_view::npos)
            return std::nullopt;
        operand.remove_prefix(first);
        if (operand.starts_with("SHORT "))
            operand.remove_prefix(6U);
        else if (operand.starts_with("NEAR PTR "))
            operand.remove_prefix(9U);
        if (operand.starts_with("0x") || operand.starts_with("0X"))
            return parse_masm_unsigned_immediate(operand);
        if (!operand.empty() && (operand.back() == 'h' || operand.back() == 'H'))
            return parse_masm_unsigned_immediate(operand);
        if (operand.empty() || !std::ranges::all_of(operand, [](unsigned char character) {
            return std::isxdigit(character) != 0;
        }))
            return std::nullopt;
        std::uint64_t value{};
        const auto [end, error] = std::from_chars(operand.data(), operand.data() + operand.size(), value, 16);
        return error == std::errc{} && end == operand.data() + operand.size()
                   ? std::optional<std::uint64_t>{value}
                   : std::nullopt;
    }

    /// Forces the encoded width even when a direct branch target is a different PROC in the same object.
    [[nodiscard]] static bool qualify_relative_branch_width(const Instruction& instruction,
                                                            std::string_view normalized_mnemonic,
                                                            std::string& assembly) {
        if (!is_relative_branch_mnemonic(normalized_mnemonic))
            return false;
        const auto numeric_target = numeric_relative_branch_value(assembly);
        const bool has_resolved_link_target = std::ranges::any_of(
            instruction.references, [&](const ResolvedReference& reference) {
                if (!valid_symbol(reference.link_name))
                    return false;
                if (numeric_target)
                    return reference.target.offset == *numeric_target;
                return !instruction.branch_target || reference.target == *instruction.branch_target;
            });
        const bool has_local_label_target = std::ranges::any_of(
            instruction.references, [&](const ResolvedReference& reference) {
                return reference.kind == ReferenceKind::local_label &&
                       (!numeric_target || reference.target.offset == *numeric_target);
            });
        if (numeric_target && !has_resolved_link_target && !has_local_label_target)
            return false;
        // A two-byte branch to a separately linked symbol cannot use a COFF REL8 relocation. The only
        // relocatable form is the near branch, so let it grow instead of asking MASM to encode SHORT external.
        const bool short_external_branch = instruction.bytes.size() == 2U && !has_local_label_target &&
                                           (has_resolved_link_target || (!numeric_target && !instruction.branch_target));
        const auto qualifier = (has_local_label_target || short_external_branch)
                                   ? std::string_view{" NEAR PTR "}
                                   : relative_branch_width_qualifier(normalized_mnemonic, instruction.bytes.size());
        if (qualifier.empty() || !has_direct_relative_branch_operand(assembly))
            return false;
        const auto operation_end = assembly.find_first_of(" \t");
        const auto operand_start = assembly.find_first_not_of(" \t", operation_end);
        if (operand_start != std::string::npos &&
            (assembly.compare(operand_start, 6U, "SHORT ") == 0 ||
             assembly.compare(operand_start, 9U, "NEAR PTR ") == 0))
            return true;
        assembly.replace(operation_end, operand_start - operation_end, qualifier);
        return true;
    }

    /// Renders a decoded instruction and reports only the identities inserted into its actual operands.
    /// @param instruction Listing instruction and semantic reference candidates.
    /// @param local_branch_target Whether the exact flow target is an instruction in this procedure.
    /// @param preferred_image_base Imported PE base used to match proven RVA displacements.
    /// @param operand_symbols Receives views into `instruction` for linker identities used by rendered operands.
    /// @param relocated_reference_targets Receives addresses whose original operand literals were replaced.
    /// @return Assembler source, or no value for unavailable Listing text.
    [[nodiscard]] static std::optional<std::string> render_instruction(
        const Instruction& instruction, bool local_branch_target,
        std::span<const core::Address> local_instruction_addresses, std::uint64_t preferred_image_base,
        std::vector<std::string_view>& operand_symbols,
        std::vector<std::uint64_t>& relocated_reference_targets,
        bool preserve_local_short, bool relax_stack_alignment) {
        const auto first = instruction.assembly.find_first_not_of(" \t\r\n");
        if (first == std::string::npos)
            return std::nullopt;
        auto result = instruction.assembly.substr(first);
        const auto comment = result.find_first_of(";#");
        if (comment != std::string::npos)
            result.resize(comment);
        while (!result.empty() && std::isspace(static_cast<unsigned char>(result.back())) != 0)
            result.pop_back();
        if (result.empty())
            return std::nullopt;

        if (relax_stack_alignment)
            normalize_alignment_sensitive_move(result);

        auto operation = mnemonic(result);
        std::string normalized_mnemonic{operation};
        std::ranges::transform(normalized_mnemonic, normalized_mnemonic.begin(), [](unsigned char character) {
            return static_cast<char>(std::toupper(character));
        });
        if (const auto suffix = normalized_mnemonic.find('.'); suffix != std::string::npos) {
            const auto prefix = normalized_mnemonic.substr(suffix + 1U);
            if (prefix == "LOCK" || prefix == "REP" || prefix == "REPE" || prefix == "REPNE") {
                const auto base = normalized_mnemonic.substr(0U, suffix);
                const bool string_instruction = prefix != "LOCK" &&
                    (base == "MOVSB" || base == "MOVSW" || base == "MOVSD" || base == "MOVSQ" ||
                     base == "STOSB" || base == "STOSW" || base == "STOSD" || base == "STOSQ" ||
                     base == "LODSB" || base == "LODSW" || base == "LODSD" || base == "LODSQ" ||
                     base == "SCASB" || base == "SCASW" || base == "SCASD" || base == "SCASQ" ||
                     base == "CMPSB" || base == "CMPSW" || base == "CMPSD" || base == "CMPSQ" ||
                     base == "INSB" || base == "INSW" || base == "INSD" || base == "OUTSB" ||
                     base == "OUTSW" || base == "OUTSD");
                const auto normalized_line = prefix + " " + base;
                result.replace(0U, string_instruction ? result.size() : operation.size(), normalized_line);
                operation = mnemonic(result);
                normalized_mnemonic = std::string{operation};
            }
        }
        // Disassemblers commonly spell the one-byte breakpoint opcode as INT3; MASM accepts it as INT 3.
        // Keeping the alias conversion here preserves the real instruction instead of emitting raw bytes.
        if (normalized_mnemonic == "INT3")
            return "INT 3";
        // MASM may encode an operand-form NOP using a shorter valid form than the original instruction. That shifts
        // every following label and invalidates metadata whose offsets come from the original function layout.
        // NOP has no relocation-bearing operands, so emit its captured encoding verbatim to retain its exact extent.
        if (normalized_mnemonic == "NOP") {
            if (instruction.bytes.empty())
                return std::nullopt;
            std::string encoded{"DB "};
            for (std::size_t index{}; index < instruction.bytes.size(); ++index) {
                if (index != 0U)
                    encoded.push_back(',');
                auto byte = std::format("{:02X}", instruction.bytes[index]);
                if (byte.front() >= 'A' && byte.front() <= 'F')
                    byte.insert(byte.begin(), '0');
                encoded += byte + 'h';
            }
            return encoded;
        }
        if (local_branch_target && instruction.branch_target) {
            // A direct local call (including recursion) needs a label even if Listing has no named edge.
            // Replace only a concrete direct address token; an indirect call must keep its operand intact.
            if (normalized_mnemonic == "CALL" || normalized_mnemonic == "CALLQ") {
                const auto operand_offset = operation.size();
                if (result.find_first_of("[]", operand_offset) == std::string::npos &&
                    replace_address_literal(result, instruction.branch_target->offset,
                                            label_for(*instruction.branch_target)))
                    return "CALL" + result.substr(operand_offset);
            } else if (normalized_mnemonic == "JMP" || normalized_mnemonic == "JMPQ" ||
                       is_conditional_branch(normalized_mnemonic)) {
                // Retain REL8 for contiguous local runs. MASM checks the final SHORT displacement.
                return normalized_mnemonic + (preserve_local_short ? " SHORT " : " NEAR PTR ") +
                       label_for(*instruction.branch_target);
            }
        }

        // A branch to a separately emitted PROC is not a same-function local edge, but MASM can still encode
        // a symbolic JMP/Jcc as a short branch. Keep a linkable width before references replace the numeric
        // target with its symbol; local-label references use rel32 because captured blocks can be far apart.
        static_cast<void>(qualify_relative_branch_width(instruction, normalized_mnemonic, result));

        if (normalized_mnemonic == "LEA" && preferred_image_base != 0U &&
            std::ranges::any_of(instruction.references, [preferred_image_base](const ResolvedReference& reference) {
                return reference.target.offset == preferred_image_base;
            }) && replace_address_literal(result, preferred_image_base, "__ImageBase")) {
            operand_symbols.emplace_back("__ImageBase");
            relocated_reference_targets.push_back(preferred_image_base);
        }

        // Listing text can encode an address-taken instruction inside this same procedure as an absolute VA.
        // Keeping that VA in a generated object points back into the original image, while MASM rejects LEA
        // with a bare absolute memory expression. Use the already-emitted local label so the address relocates
        // to the corresponding instruction in this object. The lookup is O(log N) in this function's bounded,
        // sorted instruction-address list.
        if (normalized_mnemonic == "LEA")
            if (const auto local_target = local_lea_instruction_target(instruction, result,
                                                                        local_instruction_addresses)) {
                static_cast<void>(replace_address_literal(result, local_target->offset, label_for(*local_target)));
                relocated_reference_targets.push_back(local_target->offset);
            }

        for (const auto& reference : instruction.references) {
            if (!has_relocatable_instruction_reference(reference))
                continue;
            auto expression = reference.kind == ReferenceKind::local_label ? label_for(reference.target)
                                                                          : assembler_name(reference.link_name);
            if (reference.addend != 0U) {
                const auto digits = hex(reference.addend);
                expression += digits.front() >= 'a' ? " + 0" : " + ";
                expression += digits + 'h';
            }
            if (const auto operand = memory_operand(result, reference.target.offset, preferred_image_base)) {
                if (reference.kind == ReferenceKind::section_offset && operand->indexed && !operand->image_relative)
                    continue; // A generic section edge does not prove the meaning of an absolute indexed term.
                // The projected VA and the displacement in this operand agree. Unlike a linear register tracker,
                // this evidence survives an unrelated conditional branch or a fragmented Listing body.
                if (operand->image_relative)
                    expression.insert(0U, "IMAGEREL ");
                result.replace(operand->literal_start, operand->literal_length, expression);
                if (reference.kind != ReferenceKind::local_data && reference.kind != ReferenceKind::local_label)
                    operand_symbols.emplace_back(reference.link_name);
                relocated_reference_targets.push_back(reference.target.offset);
            } else if (reference.kind != ReferenceKind::section_offset && reference.kind != ReferenceKind::local_data &&
                       result.find('[') == std::string::npos &&
                       replace_address_literal(result, reference.target.offset, expression)) {
                if (reference.kind != ReferenceKind::local_label)
                    operand_symbols.emplace_back(reference.link_name);
                relocated_reference_targets.push_back(reference.target.offset);
            }
        }

        // Ghidra listing uses C-style 0xNN literals. MASM requires H-suffix literals and a leading zero when
        // the first hexadecimal digit is A-F. Convert only complete numeric tokens, preserving other text.
        for (std::size_t cursor{}; (cursor = result.find("0x", cursor)) != std::string::npos;) {
            const auto begin = cursor + 2U;
            auto end = begin;
            while (end < result.size() && std::isxdigit(static_cast<unsigned char>(result[end])) != 0)
                ++end;
            if (end == begin) {
                cursor = begin;
                continue;
            }
            const bool token_end = end == result.size() ||
                !(std::isalnum(static_cast<unsigned char>(result[end])) != 0 || result[end] == '_');
            if (!token_end) {
                cursor = end;
                continue;
            }
            std::string literal = result.substr(begin, end - begin);
            std::ranges::transform(literal, literal.begin(), [](unsigned char character) {
                return static_cast<char>(std::toupper(character));
            });
            if (literal.front() >= 'A' && literal.front() <= 'F')
                literal.insert(literal.begin(), '0');
            literal.push_back('h');
            result.replace(cursor, end - cursor, literal);
            cursor += literal.size();
        }

        // Some listing providers already spell constants with MASM's H suffix. Make those literals legal too:
        // tokens such as f8h are parsed as identifiers unless prefixed with a zero. Restrict the rewrite to
        // complete hex-digit tokens so register, mnemonic, and decorated-symbol text is left untouched.
        for (std::size_t cursor{}; cursor < result.size();) {
            const auto is_hex_digit = [](unsigned char character) {
                return std::isxdigit(character) != 0;
            };
            const bool token_start = cursor == 0U ||
                !(std::isalnum(static_cast<unsigned char>(result[cursor - 1U])) != 0 ||
                  result[cursor - 1U] == '_' || result[cursor - 1U] == '?' || result[cursor - 1U] == '@');
            if (!token_start || ((result[cursor] < 'a' || result[cursor] > 'f') &&
                                 (result[cursor] < 'A' || result[cursor] > 'F'))) {
                ++cursor;
                continue;
            }
            auto digits_end = cursor;
            while (digits_end < result.size() &&
                   is_hex_digit(static_cast<unsigned char>(result[digits_end])))
                ++digits_end;
            if (digits_end == cursor || digits_end == result.size() ||
                (result[digits_end] != 'h' && result[digits_end] != 'H') ||
                (digits_end + 1U < result.size() &&
                 (std::isalnum(static_cast<unsigned char>(result[digits_end + 1U])) != 0 ||
                  result[digits_end + 1U] == '_'))) {
                cursor = std::max(cursor + 1U, digits_end);
                continue;
            }
            // MASM's H-suffix literal form collides with x86 high-byte register names (AH/BH/CH/DH).
            // Preserve those operands; treating them as numbers changes the instruction and can make it invalid.
            const auto token_length = digits_end - cursor;
            const auto first_character = static_cast<char>(std::toupper(static_cast<unsigned char>(result[cursor])));
            if (token_length == 1U && first_character >= 'A' && first_character <= 'D') {
                cursor = digits_end + 1U;
                continue;
            }
            result.insert(cursor, 1U, '0');
            cursor = digits_end + 2U;
        }

        if (mnemonic(result).empty())
            return std::nullopt;
        return result;
    }

    /// Relaxes local REL8 branches against the final emitted layout, including expansion of other branches.
    /// Preserved instruction-length macros keep ordinary instruction widths fixed; only direct branches can grow.
    [[nodiscard]] static std::vector<std::uint8_t> resolve_local_short_branch_layout(
        std::span<const Instruction> instructions, std::span<const core::Address> sorted_instruction_addresses,
        const std::map<core::Address, std::size_t>& instruction_runs, std::uint64_t preferred_image_base,
        bool relax_stack_alignment) {
        std::vector<std::uint8_t> preserve_short(instructions.size());
        std::map<core::Address, std::size_t> emitted_instruction_indexes;
        for (std::size_t i{}; i < instructions.size(); ++i)
            emitted_instruction_indexes.try_emplace(instructions[i].address, i);

        const auto is_local_target = [&](const Instruction& instruction) {
            return instruction.branch_target &&
                   std::ranges::binary_search(sorted_instruction_addresses, *instruction.branch_target);
        };
        for (std::size_t i{}; i < instructions.size(); ++i) {
            const auto& instruction = instructions[i];
            if (instruction.bytes.size() != 2U || !is_relative_branch_mnemonic(
                    normalized_register_token(mnemonic(instruction.assembly))) || !is_local_target(instruction))
                continue;
            const auto& target = *instruction.branch_target;
            if (instruction_runs.at(instruction.address) != instruction_runs.at(target) ||
                instruction.address.offset > std::numeric_limits<std::uint64_t>::max() - 2U)
                continue;
            const auto next = instruction.address.offset + 2U;
            preserve_short[i] = static_cast<std::uint8_t>(target.offset >= next
                ? target.offset - next <= 127U : next - target.offset <= 128U);
        }

        const auto encoded_length = [&](std::size_t instruction_index) {
            const auto& instruction = instructions[instruction_index];
            const auto operation = normalized_register_token(mnemonic(instruction.assembly));
            if (instruction.bytes.size() != 2U || !is_relative_branch_mnemonic(operation))
                return instruction.bytes.size();

            const bool local_target = is_local_target(instruction);
            std::vector<std::string_view> ignored_symbols;
            std::vector<std::uint64_t> ignored_relocated_targets;
            const auto rendered = render_instruction(instruction, local_target, sorted_instruction_addresses,
                                                       preferred_image_base, ignored_symbols,
                                                       ignored_relocated_targets,
                                                       preserve_short[instruction_index] != 0U,
                                                       relax_stack_alignment);
            if (!rendered || rendered->find(" NEAR PTR ") == std::string::npos)
                return instruction.bytes.size();
            return operation == "JMP" || operation == "JMPQ" ? std::size_t{5U} : std::size_t{6U};
        };

        // Widening an edge can push another REL8 edge across its range. Recompute the bounded per-function layout
        // until every remaining SHORT branch fits; each pass widens at least one branch or terminates.
        for (;;) {
            std::vector<std::uint64_t> offsets(instructions.size());
            std::uint64_t cursor{};
            for (std::size_t i{}; i < instructions.size(); ++i) {
                offsets[i] = cursor;
                const auto length = encoded_length(i);
                if (length > std::numeric_limits<std::uint64_t>::max() - cursor)
                    cursor = std::numeric_limits<std::uint64_t>::max();
                else
                    cursor += length;
            }

            bool widened{};
            for (std::size_t i{}; i < instructions.size(); ++i) {
                if (preserve_short[i] == 0U || !instructions[i].branch_target)
                    continue;
                const auto target = emitted_instruction_indexes.find(*instructions[i].branch_target);
                if (target == emitted_instruction_indexes.end() || offsets[i] >
                    std::numeric_limits<std::uint64_t>::max() - 2U)
                    continue;
                const auto next = offsets[i] + 2U;
                const auto target_offset = offsets[target->second];
                if (target_offset >= next ? target_offset - next <= 127U : next - target_offset <= 128U)
                    continue;
                preserve_short[i] = 0U;
                widened = true;
            }
            if (!widened)
                return preserve_short;
        }
    }

    /// Replaces an exact address token, leaving unrelated constants and register/memory syntax intact.
    /// @param text Decoded instruction text to update in place.
    /// @param address Target address supplied by the reference, not guessed from the instruction.
    /// @param symbol MASM spelling for that target.
    /// @return True only when a token was replaced and now refers to the symbol.
    static bool replace_address_literal(std::string& text, std::uint64_t address, std::string_view symbol) {
        const auto digits = hex(address);
        auto hex_value = digits;
        if (!hex_value.empty() && hex_value.front() >= 'a' && hex_value.front() <= 'f')
            hex_value.insert(hex_value.begin(), '0');
        const std::array spellings{std::string{"0x"} + digits, hex_value + "h"};
        bool replaced{};
        for (const auto& spelling : spellings) {
            std::size_t position{};
            while (position < text.size()) {
                const auto remaining = std::string_view{text}.substr(position);
                const auto match = std::ranges::search(remaining, spelling,
                    [](unsigned char left, unsigned char right) { return std::tolower(left) == right; });
                if (match.empty())
                    break;
                position += static_cast<std::size_t>(match.begin() - remaining.begin());
                const auto end = position + spelling.size();
                const bool left_boundary = position == 0U ||
                    !(std::isalnum(static_cast<unsigned char>(text[position - 1U])) != 0 || text[position - 1U] == '_');
                const bool right_boundary = end == text.size() ||
                    !(std::isalnum(static_cast<unsigned char>(text[end])) != 0 || text[end] == '_');
                if (left_boundary && right_boundary) {
                    text.replace(position, spelling.size(), symbol);
                    position += symbol.size();
                    replaced = true;
                } else {
                    position = end;
                }
            }
        }
        return replaced;
    }

    /// Checks whether one decoded instruction explicitly encodes a projected reference target.
    /// Register-derived addresses and other runtime-computed memory accesses are not relocation candidates.
    [[nodiscard]] static bool instruction_encodes_reference_target(std::string_view assembly, std::uint64_t target,
                                                                    std::uint64_t image_base) {
        if (memory_operand(assembly, target, image_base))
            return true;
        std::string probe{assembly};
        return replace_address_literal(probe, target, "__recode_reference_probe");
    }

    /// Finds a direct absolute LEA target when it names an instruction in the current procedure.
    [[nodiscard]] static std::optional<core::Address> local_lea_instruction_target(
        const Instruction& instruction, std::string_view assembly,
        std::span<const core::Address> local_instruction_addresses) {
        const auto open = assembly.find('[');
        if (open == std::string_view::npos)
            return std::nullopt;
        const auto close = assembly.find(']', open + 1U);
        if (close == std::string_view::npos)
            return std::nullopt;
        auto token = assembly.substr(open + 1U, close - open - 1U);
        const auto first = token.find_first_not_of(" \t");
        if (first == std::string_view::npos)
            return std::nullopt;
        token.remove_prefix(first);
        const auto last = token.find_last_not_of(" \t");
        token = token.substr(0U, last + 1U);

        int radix{10};
        if (token.starts_with("0x") || token.starts_with("0X")) {
            token.remove_prefix(2U);
            radix = 16;
        } else if (token.ends_with('h') || token.ends_with('H')) {
            token.remove_suffix(1U);
            radix = 16;
        } else {
            // Unqualified values in decoded assembly are not unambiguously addresses.
            return std::nullopt;
        }
        if (token.empty())
            return std::nullopt;
        std::uint64_t offset{};
        const auto [end, error] = std::from_chars(token.data(), token.data() + token.size(), offset, radix);
        if (error != std::errc{} || end != token.data() + token.size())
            return std::nullopt;

        const core::Address target{instruction.address.space, offset};
        return std::ranges::binary_search(local_instruction_addresses, target)
                   ? std::optional<core::Address>{target}
                   : std::nullopt;
    }

    [[nodiscard]] static bool valid_symbol(std::string_view name) noexcept {
        if (name.empty() || name.size() > 4096U)
            return false;
        return std::ranges::all_of(name, [](unsigned char character) {
            return (character >= 'a' && character <= 'z') || (character >= 'A' && character <= 'Z') ||
                   (character >= '0' && character <= '9') || character == '_' || character == '@' ||
                   character == '?' || character == '$';
        });
    }

    [[nodiscard]] static bool valid_assembler_identifier(std::string_view name) noexcept {
        if (name.empty() || name.size() > 4096U)
            return false;
        const auto first = static_cast<unsigned char>(name.front());
        const bool valid_first = (first >= 'a' && first <= 'z') || (first >= 'A' && first <= 'Z') ||
                                 first == '_' || first == '@' || first == '?' || first == '$';
        if (!valid_first)
            return false;
        return std::ranges::all_of(name.substr(1U), [](unsigned char character) {
            return (character >= 'a' && character <= 'z') || (character >= 'A' && character <= 'Z') ||
                   (character >= '0' && character <= '9') || character == '_' || character == '@' ||
                   character == '?' || character == '$';
        });
    }

    [[nodiscard]] static std::string safe_comment(std::string_view value) {
        std::string result;
        result.reserve(std::min<std::size_t>(value.size(), 220U));
        for (const unsigned char character : value) {
            if (result.size() >= 220U)
                break;
            if (character == '\r' || character == '\n' || character == '\0' || character < 0x20U)
                result.push_back(' ');
            else
                result.push_back(static_cast<char>(character));
        }
        return result;
    }

    [[nodiscard]] static std::string hex(std::uint64_t value) {
        std::array<char, 16U> buffer{};
        const auto [end, error] = std::to_chars(buffer.data(), buffer.data() + buffer.size(), value, 16);
        return error == std::errc{} ? std::string{buffer.data(), end} : std::string{"0"};
    }

    [[nodiscard]] static std::string address_text(const core::Address& address) {
        return address.space.name() + ":0x" + hex(address.offset);
    }

    [[nodiscard]] static std::string label_for(const core::Address& address) {
        std::string space;
        for (const unsigned char character : address.space.name())
            space.push_back(((character >= 'a' && character <= 'z') ||
                             (character >= 'A' && character <= 'Z') ||
                             (character >= '0' && character <= '9') || character == '_')
                                ? static_cast<char>(character)
                                : '_');
        if (space.empty())
            space = "unknown";
        return "L_" + space + "_" + hex(address.offset);
    }

    static void write_bytes(std::ostringstream& output, std::span<const std::uint8_t> bytes) {
        constexpr std::size_t bytes_per_line{16U};
        for (std::size_t offset{}; offset < bytes.size(); offset += bytes_per_line) {
            const auto count = std::min(bytes_per_line, bytes.size() - offset);
            output << "DB ";
            for (std::size_t index{}; index < count; ++index) {
                if (index != 0U)
                    output << ',';
                const auto byte = bytes[offset + index];
                // MASM reads an A-F leading character as an identifier, not a hexadecimal literal; its H-suffixed
                // numeric form therefore needs a zero prefix for both single-digit and A-F-leading bytes.
                if (byte < 0x10U || byte >= 0xA0U)
                    output << '0';
                output << std::uppercase << std::hex << static_cast<unsigned>(byte) << 'h' << std::dec;
            }
            output << '\n';
        }
    }

    static void add_external(const ResolvedReference& reference,
                             std::map<std::string, ReferenceKind, std::less<>>& external_names,
                             std::vector<std::string>& diagnostics, bool& has_materialization_errors) {
        if (reference.kind == ReferenceKind::local_label)
            return;
        if (!valid_symbol(reference.link_name)) {
            has_materialization_errors = true;
            diagnostics.push_back("Reference at " + address_text(reference.target) +
                                  " has no valid linker name; its decoded listing operand remains numeric.");
            return;
        }
        const auto assembler_link_name = assembler_name(reference.link_name);
        const auto [existing, inserted] = external_names.try_emplace(assembler_link_name, reference.kind);
        if (inserted || existing->second == reference.kind)
            return;
        // A code symbol can also be the operand of an address-taking instruction. Its call sites still need
        // a PROC declaration. Import identities describe pointer storage and keep the QWORD declaration.
        if (existing->second == ReferenceKind::import_pointer || reference.kind == ReferenceKind::import_pointer)
            existing->second = ReferenceKind::import_pointer;
        else if (existing->second == ReferenceKind::function || reference.kind == ReferenceKind::function)
            existing->second = ReferenceKind::function;
    }
};

} // namespace recode::source_materialization::masm
