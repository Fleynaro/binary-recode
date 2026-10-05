// Module purpose: This module defines the canonical set of p-code operation codes understood by analysis services.
// Keeping this vocabulary in core lets services and persistence exchange the same meaning without coupling values to
// project lifecycle or native implementations.
export module recode.core.pcode_opcode;

import std;

export namespace recode::core {

/// Stable public p-code opcode mapping; unknown values remain serializable.
enum class PcodeOpcode : std::uint16_t {
    unknown = 0,
    copy = 1,
    load = 2,
    store = 3,
    branch = 4,
    cbranch = 5,
    branch_ind = 6,
    call = 7,
    call_ind = 8,
    call_other = 9,
    return_op = 10,
    int_equal = 11,
    int_not_equal = 12,
    int_sless = 13,
    int_sless_equal = 14,
    int_less = 15,
    int_less_equal = 16,
    int_zext = 17,
    int_sext = 18,
    int_add = 19,
    int_sub = 20,
    int_carry = 21,
    int_scarry = 22,
    int_sborrow = 23,
    int_two_comp = 24,
    int_negate = 25,
    int_xor = 26,
    int_and = 27,
    int_or = 28,
    int_left = 29,
    int_right = 30,
    int_sright = 31,
    int_mult = 32,
    int_div = 33,
    int_sdiv = 34,
    int_rem = 35,
    int_srem = 36,
    bool_negate = 37,
    bool_xor = 38,
    bool_and = 39,
    bool_or = 40,
    float_equal = 41,
    float_not_equal = 42,
    float_less = 43,
    float_less_equal = 44,
    float_nan = 46,
    float_add = 47,
    float_div = 48,
    float_mult = 49,
    float_sub = 50,
    float_neg = 51,
    float_abs = 52,
    float_sqrt = 53,
    float_int_to_float = 54,
    float_float_to_float = 55,
    float_trunc = 56,
    float_ceil = 57,
    float_floor = 58,
    float_round = 59,
    multiequal = 60,
    indirect = 61,
    piece = 62,
    subpiece = 63,
    cast = 64,
    ptradd = 65,
    ptrsub = 66,
    segment_op = 67,
    cpool_ref = 68,
    new_op = 69,
    insert = 70,
    zpull = 71,
    popcount = 72,
    lzcount = 73,
    spull = 74,
};

/// Returns the stable textual spelling of an opcode.
/// @param opcode P-code opcode used to classify the operation.
[[nodiscard]] inline std::string_view pcode_opcode_name(PcodeOpcode opcode) noexcept {
    static constexpr std::array<std::string_view, 75> names{"UNKNOWN",
                                                            "COPY",
                                                            "LOAD",
                                                            "STORE",
                                                            "BRANCH",
                                                            "CBRANCH",
                                                            "BRANCHIND",
                                                            "CALL",
                                                            "CALLIND",
                                                            "CALLOTHER",
                                                            "RETURN",
                                                            "INT_EQUAL",
                                                            "INT_NOTEQUAL",
                                                            "INT_SLESS",
                                                            "INT_SLESSEQUAL",
                                                            "INT_LESS",
                                                            "INT_LESSEQUAL",
                                                            "INT_ZEXT",
                                                            "INT_SEXT",
                                                            "INT_ADD",
                                                            "INT_SUB",
                                                            "INT_CARRY",
                                                            "INT_SCARRY",
                                                            "INT_SBORROW",
                                                            "INT_2COMP",
                                                            "INT_NEGATE",
                                                            "INT_XOR",
                                                            "INT_AND",
                                                            "INT_OR",
                                                            "INT_LEFT",
                                                            "INT_RIGHT",
                                                            "INT_SRIGHT",
                                                            "INT_MULT",
                                                            "INT_DIV",
                                                            "INT_SDIV",
                                                            "INT_REM",
                                                            "INT_SREM",
                                                            "BOOL_NEGATE",
                                                            "BOOL_XOR",
                                                            "BOOL_AND",
                                                            "BOOL_OR",
                                                            "FLOAT_EQUAL",
                                                            "FLOAT_NOTEQUAL",
                                                            "FLOAT_LESS",
                                                            "FLOAT_LESSEQUAL",
                                                            "",
                                                            "FLOAT_NAN",
                                                            "FLOAT_ADD",
                                                            "FLOAT_DIV",
                                                            "FLOAT_MULT",
                                                            "FLOAT_SUB",
                                                            "FLOAT_NEG",
                                                            "FLOAT_ABS",
                                                            "FLOAT_SQRT",
                                                            "INT2FLOAT",
                                                            "FLOAT2FLOAT",
                                                            "FLOAT_TRUNC",
                                                            "FLOAT_CEIL",
                                                            "FLOAT_FLOOR",
                                                            "FLOAT_ROUND",
                                                            "MULTIEQUAL",
                                                            "INDIRECT",
                                                            "PIECE",
                                                            "SUBPIECE",
                                                            "CAST",
                                                            "PTRADD",
                                                            "PTRSUB",
                                                            "SEGMENTOP",
                                                            "CPOOLREF",
                                                            "NEW",
                                                            "INSERT",
                                                            "EXTRACT",
                                                            "POPCOUNT",
                                                            "LZCOUNT",
                                                            "SPULL"};
    const auto index = std::to_underlying(opcode);
    return index < names.size() && !names[index].empty() ? names[index] : "UNKNOWN";
}

/// Groups original P-Code opcodes into conservative analyzer-facing semantic families.
enum class PcodeSemanticKind : std::uint8_t {
    /// The operation copies one value without changing its bits.
    copy,
    /// The operation reads from an address selected by an explicit memory space.
    memory_read,
    /// The operation writes a value to an address selected by an explicit memory space.
    memory_write,
    /// The operation performs integer or boolean arithmetic while retaining its original opcode.
    integer_arithmetic,
    /// The operation performs floating-point arithmetic while retaining its original opcode.
    floating_arithmetic,
    /// The operation compares values whose ordering domain is described separately.
    comparison,
    /// The operation combines or negates normalized boolean values.
    boolean_logic,
    /// The operation converts, extends, or reinterprets a value.
    conversion,
    /// The operation assembles, extracts, or inserts explicit bit ranges.
    bit_slice,
    /// The operation computes an address from pointer and index operands.
    pointer_arithmetic,
    /// The operation selects one operand along an incoming CFG route.
    merge,
    /// The operation transfers control within the current function.
    control_flow,
    /// The operation transfers control to a direct callee.
    direct_call,
    /// The operation transfers control to an unresolved or computed callee.
    indirect_call,
    /// The operation returns control from the current function.
    return_value,
    /// The operation is a known architecture-specific or external-effect boundary.
    effect_barrier,
    /// The operation has no recognized contract and must remain conservative.
    opaque
};

/// Stable public schema version for normalized P-Code families and effect summaries.
inline constexpr std::string_view pcode_semantics_version{"pcode-semantics.v1"};

/// Describes the ordering domain carried by a comparison opcode.
enum class PcodeComparisonDomain : std::uint8_t {
    /// The operation is not a comparison.
    none,
    /// Equality compares integer bit patterns without signed ordering.
    integer_bits,
    /// Integer ordering interprets the operands as unsigned bit vectors.
    unsigned_integer,
    /// Integer ordering interprets the operands as signed two's-complement values.
    signed_integer,
    /// The operation follows floating-point comparison semantics.
    floating_point
};

/// Records effects that constrain safe analysis across one P-Code operation.
struct PcodeEffectSummary final {
    /// The opcode has a known direct memory-read behavior; unknown implicit reads use `unknown_effect` instead.
    bool reads_memory{};
    /// The opcode has a known direct memory-write behavior; unknown implicit writes use `unknown_effect` instead.
    bool writes_memory{};
    /// The opcode invokes a known direct callee.
    bool may_call{};
    /// The opcode changes the current function's control-flow path.
    bool changes_control_flow{};
    /// The operation can fail to produce an ordinary value for some inputs.
    bool may_trap{};
    /// Unmodeled effects may invalidate memory or interprocedural assumptions.
    bool unknown_effect{};

    /// Compares the full conservative effect classification.
    friend bool operator==(const PcodeEffectSummary&, const PcodeEffectSummary&) = default;
};

/// Combines a normalized family with comparison and effect details without replacing the original opcode.
struct PcodeOperationSemantics final {
    /// Analyzer-facing family for the unchanged native opcode spelling.
    PcodeSemanticKind kind{PcodeSemanticKind::opaque};
    /// Signedness domain when the family is a comparison.
    PcodeComparisonDomain comparison_domain{PcodeComparisonDomain::none};
    /// Known operations and conservative boundaries visible to consumers.
    PcodeEffectSummary effects{false, false, false, false, false, true};

    /// Compares all normalized fields while leaving exact opcode identity with the caller.
    friend bool operator==(const PcodeOperationSemantics&, const PcodeOperationSemantics&) = default;
};

/// Returns the stable external spelling of a normalized semantic family.
/// @param kind Semantic family to encode in APIs and reports.
/// @return Lowercase stable spelling that is independent of compiler enum names.
[[nodiscard]] inline constexpr std::string_view pcode_semantic_kind_name(PcodeSemanticKind kind) noexcept {
    switch (kind) {
        case PcodeSemanticKind::copy:
            return "copy";
        case PcodeSemanticKind::memory_read:
            return "memory_read";
        case PcodeSemanticKind::memory_write:
            return "memory_write";
        case PcodeSemanticKind::integer_arithmetic:
            return "integer_arithmetic";
        case PcodeSemanticKind::floating_arithmetic:
            return "floating_arithmetic";
        case PcodeSemanticKind::comparison:
            return "comparison";
        case PcodeSemanticKind::boolean_logic:
            return "boolean_logic";
        case PcodeSemanticKind::conversion:
            return "conversion";
        case PcodeSemanticKind::bit_slice:
            return "bit_slice";
        case PcodeSemanticKind::pointer_arithmetic:
            return "pointer_arithmetic";
        case PcodeSemanticKind::merge:
            return "merge";
        case PcodeSemanticKind::control_flow:
            return "control_flow";
        case PcodeSemanticKind::direct_call:
            return "direct_call";
        case PcodeSemanticKind::indirect_call:
            return "indirect_call";
        case PcodeSemanticKind::return_value:
            return "return";
        case PcodeSemanticKind::effect_barrier:
            return "effect_barrier";
        case PcodeSemanticKind::opaque:
            return "opaque";
    }
    return "opaque";
}

/// Returns the stable external spelling of a comparison ordering domain.
/// @param domain Comparison interpretation to encode in APIs and reports.
/// @return Lowercase stable spelling that is independent of compiler enum names.
[[nodiscard]] inline constexpr std::string_view pcode_comparison_domain_name(PcodeComparisonDomain domain) noexcept {
    switch (domain) {
        case PcodeComparisonDomain::none:
            return "none";
        case PcodeComparisonDomain::integer_bits:
            return "integer_bits";
        case PcodeComparisonDomain::unsigned_integer:
            return "unsigned_integer";
        case PcodeComparisonDomain::signed_integer:
            return "signed_integer";
        case PcodeComparisonDomain::floating_point:
            return "floating_point";
    }
    return "none";
}

/// Classifies one original opcode and keeps unknown operations behind conservative effects.
/// @param opcode Exact native opcode spelling retained in the High P-Code graph.
/// @return Normalized family, comparison domain, and effect barriers for the opcode.
[[nodiscard]] inline constexpr PcodeOperationSemantics pcode_operation_semantics(std::string_view opcode) noexcept {
    using Kind = PcodeSemanticKind;
    using Domain = PcodeComparisonDomain;
    using Effects = PcodeEffectSummary;
    // Native Ghidra operation names are lowercase while provider spellings are uppercase; normalize only this
    // classification comparison so the retained graph opcode remains byte-for-byte producer evidence.
    const auto matches = [opcode](std::string_view canonical) constexpr {
        if (opcode.size() != canonical.size())
            return false;
        for (std::size_t index = 0U; index < opcode.size(); ++index) {
            char actual = opcode[index];
            if (actual >= 'a' && actual <= 'z')
                actual = static_cast<char>(actual - 'a' + 'A');
            if (actual != canonical[index])
                return false;
        }
        return true;
    };
    // These explicit memory labels describe the opcode contract only; aliasing and reaching stores require separate
    // evidence, so no address or value transfer is inferred by this table.
    if (matches("COPY"))
        return {Kind::copy, Domain::none, {}};
    if (matches("LOAD"))
        return {Kind::memory_read, Domain::none, {true, false, false, false, true, false}};
    if (matches("STORE"))
        return {Kind::memory_write, Domain::none, {false, true, false, false, true, false}};
    if (matches("BRANCH") || matches("CBRANCH") || matches("BRANCHIND"))
        return {Kind::control_flow, Domain::none, {false, false, false, true, false, false}};
    if (matches("CALL"))
        return {Kind::direct_call, Domain::none, {false, false, true, true, true, true}};
    if (matches("CALLIND"))
        return {Kind::indirect_call, Domain::none, {false, false, true, true, true, true}};
    if (matches("RETURN"))
        return {Kind::return_value, Domain::none, {false, false, false, true, false, false}};
    if (matches("INT_EQUAL") || matches("INT_NOTEQUAL"))
        return {Kind::comparison, Domain::integer_bits, {}};
    if (matches("INT_LESS") || matches("INT_LESSEQUAL"))
        return {Kind::comparison, Domain::unsigned_integer, {}};
    if (matches("INT_SLESS") || matches("INT_SLESSEQUAL"))
        return {Kind::comparison, Domain::signed_integer, {}};
    // Equality tests preserve bit-pattern semantics while ordered comparisons keep signedness visible.
    if (matches("FLOAT_EQUAL") || matches("FLOAT_NOTEQUAL") || matches("FLOAT_LESS") || matches("FLOAT_LESSEQUAL") ||
        matches("FLOAT_NAN"))
        return {Kind::comparison, Domain::floating_point, {}};
    if (matches("INT_ZEXT") || matches("INT_SEXT") || matches("CAST") || matches("INT2FLOAT") ||
        matches("FLOAT2FLOAT") || matches("FLOAT_TRUNC") || matches("FLOAT_CEIL") || matches("FLOAT_FLOOR") ||
        matches("FLOAT_ROUND"))
        return {Kind::conversion, Domain::none, {}};
    if (matches("PIECE") || matches("SUBPIECE") || matches("INSERT") || matches("EXTRACT"))
        return {Kind::bit_slice, Domain::none, {}};
    if (matches("PTRADD") || matches("PTRSUB"))
        return {Kind::pointer_arithmetic, Domain::none, {}};
    if (matches("MULTIEQUAL"))
        return {Kind::merge, Domain::none, {}};
    if (matches("BOOL_NEGATE") || matches("BOOL_XOR") || matches("BOOL_AND") || matches("BOOL_OR"))
        return {Kind::boolean_logic, Domain::none, {}};
    // Divisions and remainders may trap; keeping this separate from their family prevents a pure-value assumption.
    if (matches("FLOAT_ADD") || matches("FLOAT_DIV") || matches("FLOAT_MULT") || matches("FLOAT_SUB") ||
        matches("FLOAT_NEG") || matches("FLOAT_ABS") || matches("FLOAT_SQRT"))
        return {Kind::floating_arithmetic, Domain::none, {false, false, false, false, matches("FLOAT_DIV"), false}};
    if (matches("INT_ADD") || matches("INT_SUB") || matches("INT_CARRY") || matches("INT_SCARRY") ||
        matches("INT_SBORROW") || matches("INT_2COMP") || matches("INT_NEGATE") || matches("INT_XOR") ||
        matches("INT_AND") || matches("INT_OR") || matches("INT_LEFT") || matches("INT_RIGHT") ||
        matches("INT_SRIGHT") || matches("INT_MULT") || matches("INT_DIV") || matches("INT_SDIV") ||
        matches("INT_REM") || matches("INT_SREM") || matches("POPCOUNT") || matches("LZCOUNT"))
        return {Kind::integer_arithmetic,
                Domain::none,
                {false, false, false, false,
                 matches("INT_DIV") || matches("INT_SDIV") || matches("INT_REM") || matches("INT_SREM"), false}};
    // Native/user extensions without a complete effect contract are barriers, never transparent copies.
    if (matches("CALLOTHER") || matches("INDIRECT") || matches("SEGMENTOP") || matches("CPOOLREF") || matches("NEW") ||
        matches("ZPULL") || matches("SPULL"))
        return {Kind::effect_barrier, Domain::none, {false, false, false, false, false, true}};
    // Any spelling outside the reviewed vocabulary is fully conservative until a rule explicitly models it.
    return {Kind::opaque, Domain::none, Effects{false, false, false, false, false, true}};
}

/// Classifies one canonical opcode using its stable P-Code spelling.
/// @param opcode Canonical P-Code opcode to classify.
/// @return Normalized family, comparison domain, and conservative effects.
[[nodiscard]] inline constexpr PcodeOperationSemantics pcode_operation_semantics(PcodeOpcode opcode) noexcept {
    return pcode_operation_semantics(pcode_opcode_name(opcode));
}

} // namespace recode::core
