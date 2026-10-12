// Module purpose: This module derives conservative, graph-scoped affine memory-address expressions and exact
// access-site observations from native SSA P-Code. It keeps byte access width separate from address identity, uses the
// numeric P-Code opcode when present, and treats unsupported or width-changing arithmetic as an opaque residual so
// callers can inspect evidence without inferring aliasing or reaching stores.
export module recode.core.memory_expression;

import std;
import recode.core.address_space;
import recode.core.diagnostics;
import recode.core.pcode_opcode;

export namespace recode::core {

/// Bounds recursive expression expansion so adversarial graphs cannot cause unbounded analysis work.
inline constexpr std::size_t maximum_memory_expression_depth = 256U;
/// Bounds the number of distinct SSA atoms retained by one normalized affine expression.
inline constexpr std::size_t maximum_memory_expression_terms = 4096U;
/// Bounds graph records accepted by this pure memory-observation pass.
inline constexpr std::size_t maximum_memory_expression_graph_records = 1'000'000U;

/// Copies the value facts needed to interpret one graph-local SSA Varnode without importing graph persistence types.
struct MemoryExpressionValue final {
    /// Function-local identity of this exact SSA value.
    std::uint32_t id{};
    /// Native Varnode space; the exact spelling `const` marks an integer bit-vector constant.
    std::string address_space;
    /// Native byte offset or the low 64 bits of a constant value.
    std::uint64_t offset{};
    /// Width of the captured Varnode in bytes; affine arithmetic supports widths from one through eight bytes.
    std::uint32_t width_bytes{};

    /// Compares the complete value snapshot used by the expression pass.
    friend bool operator==(const MemoryExpressionValue&, const MemoryExpressionValue&) = default;
};

/// Copies the ordered operation facts required by memory-address normalization and access inventory.
struct MemoryExpressionOperation final {
    /// Function-local operation identity retained by the native graph.
    std::uint64_t id{};
    /// Exact producer opcode spelling; classification is ASCII case-insensitive but this field is never rewritten.
    std::string opcode;
    /// Instruction address space for source provenance, not the target memory selected by LOAD or STORE.
    std::string address_space;
    /// Instruction address where the operation originated.
    std::uint64_t address{};
    /// SSA value defined by this operation, when the native operation produces one.
    std::optional<std::uint32_t> output_value;
    /// Native operation operands in original order, including LOAD/STORE input zero's space selector.
    std::vector<std::uint32_t> input_values;
    /// Target memory space selected by native LOAD/STORE input zero; absence means unknown.
    std::optional<AddressSpaceId> memory_space;
    /// Numeric operation identity disambiguating native spellings such as `+` from floating-point arithmetic.
    std::uint32_t opcode_value{};

    /// Compares every source and effect field consumed by the pass.
    friend bool operator==(const MemoryExpressionOperation&, const MemoryExpressionOperation&) = default;
};

/// Identifies one immutable DFG view and the graph-local records from which accesses are derived.
struct MemoryExpressionGraphInput final {
    /// Stable exact-graph scope, normally the DFG hypothesis ID or its payload fingerprint.
    std::string graph_scope;
    /// Native values indexed by their graph-local IDs.
    std::vector<MemoryExpressionValue> values;
    /// Native operations in captured sequence order.
    std::vector<MemoryExpressionOperation> operations;
};

/// Describes why an SSA atom appears in a normalized address expression.
enum class MemoryExpressionAtomKind : std::uint8_t {
    /// The atom is an input or other value with no expandable affine definition.
    value,
    /// The atom is the output of an unsupported or width-incompatible operation retained as a residual.
    residual
};

/// Stores one graph-scoped SSA value multiplied by a modular bit-vector coefficient.
struct MemoryExpressionTerm final {
    /// Graph-local value ID; interpret it only together with the owning expression's graph scope.
    std::uint32_t value_id{};
    /// Coefficient represented modulo the expression's pointer width.
    std::uint64_t coefficient{};
    /// Distinguishes an opaque producer result from an unexpanded input/base value.
    MemoryExpressionAtomKind atom_kind{};

    /// Compares one canonical term including its residual status.
    friend bool operator==(const MemoryExpressionTerm&, const MemoryExpressionTerm&) = default;
};

/// Represents an address as a graph-scoped modular displacement plus canonical SSA terms.
struct MemoryExpression final {
    /// Exact DFG identity that scopes every term ID and prevents cross-graph value collisions.
    std::string graph_scope;
    /// Target memory address space; absence is explicit unknown and blocks cross-access equivalence claims.
    std::optional<AddressSpaceId> memory_space;
    /// Width of the effective address in bytes; unlike access width, it participates in expression identity.
    std::uint32_t pointer_width_bytes{};
    /// Modular displacement bits, interpreted at `pointer_width_bytes` rather than as an unbounded integer.
    std::uint64_t displacement_bits{};
    /// Terms sorted by value ID and atom kind with repeated equal atoms combined modulo the pointer width.
    std::vector<MemoryExpressionTerm> terms;

    /// Compares the complete graph-scoped canonical expression representation.
    friend bool operator==(const MemoryExpression&, const MemoryExpression&) = default;
};

/// Identifies whether an observed operation reads or writes the selected memory space.
enum class MemoryAccessDirection : std::uint8_t {
    /// Native LOAD reads bytes from its effective address.
    read,
    /// Native STORE writes bytes to its effective address.
    write
};

/// Retains one exact LOAD/STORE observation and its safely normalized address when available.
struct MemoryAccessObservation final {
    /// Exact DFG scope required to interpret operation and value IDs in this record.
    std::string graph_scope;
    /// Graph-local native operation sequence identity for the access site.
    std::uint64_t operation_id{};
    /// Original native opcode spelling retained from the graph.
    std::string opcode;
    /// Machine instruction address space supplying operation provenance.
    std::string instruction_address_space;
    /// Machine instruction address supplying operation provenance.
    std::uint64_t instruction_address{};
    /// Read or write behavior of the native memory operation.
    MemoryAccessDirection direction{};
    /// Target memory space selector, absent when the old or malformed graph lacks it.
    std::optional<AddressSpaceId> memory_space;
    /// Effective-address SSA value from ordered operand one, absent if the operand is unavailable.
    std::optional<std::uint32_t> address_value_id;
    /// Canonical modular address form, absent when its width or operand evidence cannot be interpreted.
    std::optional<MemoryExpression> address_expression;
    /// Byte width of the loaded result or stored value; remains independent from address identity.
    std::optional<std::uint32_t> access_width_bytes;
    /// Loaded result value for LOAD or stored source value for STORE, when captured.
    std::optional<std::uint32_t> value_id;
    /// Stable explanation when the exact access site cannot produce an address expression.
    std::optional<std::string> expression_unknown_reason;

    /// Compares exact access identity, range width, and available address evidence.
    friend bool operator==(const MemoryAccessObservation&, const MemoryAccessObservation&) = default;
};

/// Returns a stable direction spelling for API and report output.
/// @param direction Read or write operation kind.
/// @return `read` for LOAD and `write` for STORE.
[[nodiscard]] inline constexpr std::string_view memory_access_direction_name(MemoryAccessDirection direction) noexcept {
    return direction == MemoryAccessDirection::read ? "read" : "write";
}

/// Returns true only when two complete known-space expressions are equal in the same exact DFG scope.
/// @param left First normalized address expression.
/// @param right Second normalized address expression.
/// @return True only for same-scope, same-space, same-width canonical expressions with a known selector.
[[nodiscard]] inline bool memory_expressions_equivalent(const MemoryExpression& left,
                                                        const MemoryExpression& right) noexcept {
    return left.memory_space.has_value() && right.memory_space.has_value() && left == right;
}

/// Interprets displacement bits as a signed two's-complement value when it fits in the host signed range.
/// @param expression Canonical expression whose pointer width determines the sign bit.
/// @return Sign-extended displacement or no value for an unsupported width.
[[nodiscard]] inline std::optional<std::int64_t>
memory_expression_signed_displacement(const MemoryExpression& expression) noexcept {
    if (expression.pointer_width_bytes == 0U || expression.pointer_width_bytes > sizeof(std::uint64_t))
        return std::nullopt;
    if (expression.pointer_width_bytes == sizeof(std::uint64_t))
        return std::bit_cast<std::int64_t>(expression.displacement_bits);
    const auto bit_count = expression.pointer_width_bytes * 8U;
    const std::uint64_t mask = (std::uint64_t{1U} << bit_count) - 1U;
    const std::uint64_t sign_bit = std::uint64_t{1U} << (bit_count - 1U);
    const std::uint64_t extended = (expression.displacement_bits & sign_bit) != 0U
                                       ? (expression.displacement_bits | ~mask)
                                       : (expression.displacement_bits & mask);
    return std::bit_cast<std::int64_t>(extended);
}

/// Formats a canonical expression for stable reports without treating it as source-level syntax.
/// @param expression Exact graph-scoped address form to render.
/// @return Compact diagnostic spelling that includes space, width, modular displacement, and each SSA atom.
[[nodiscard]] inline std::string memory_expression_text(const MemoryExpression& expression) {
    std::string text = expression.memory_space ? std::string{expression.memory_space->name()} : "unknown-space";
    text += "/" + std::to_string(expression.pointer_width_bytes * 8U) + "[";
    const auto displacement = memory_expression_signed_displacement(expression);
    if (displacement)
        text += std::format("{:+}", *displacement);
    else
        text += "0x" + std::format("{:x}", expression.displacement_bits);
    for (const auto& term : expression.terms) {
        text += term.coefficient == 1U ? "+" : "+" + std::to_string(term.coefficient) + "*";
        if (term.atom_kind == MemoryExpressionAtomKind::residual)
            text += "residual:";
        text += "v" + std::to_string(term.value_id);
    }
    text += "]";
    return text;
}

/// Derives exact memory access sites and conservative affine addresses from one captured DFG.
/// @param graph Exact graph scope, values, and operations; each ID is meaningful only within this scope.
/// @return Deterministically ordered LOAD/STORE observations or a diagnostic for duplicate or overlarge inputs.
[[nodiscard]] Result<std::vector<MemoryAccessObservation>>
derive_memory_access_observations(const MemoryExpressionGraphInput& graph);

/// Derives observations from graph-like value and operation ranges without copying the retained DFG collections.
/// @tparam Values Sized forward range whose rows provide id, address_space, offset, and width_bytes fields.
/// @tparam Operations Sized forward range whose rows provide the captured High P-Code operation fields.
/// @param graph_scope Exact owning graph identity used to scope every returned value and operation reference.
/// @param values Immutable graph value range; rows must remain alive for the duration of this call.
/// @param operations Immutable graph operation range; operand vectors remain borrowed and are never modified.
/// @return Deterministically ordered LOAD/STORE observations or a diagnostic for duplicate or overlarge inputs.
template <class Values, class Operations>
    requires std::ranges::sized_range<const Values> && std::ranges::forward_range<const Values> &&
             std::ranges::sized_range<const Operations> && std::ranges::forward_range<const Operations>
[[nodiscard]] Result<std::vector<MemoryAccessObservation>>
derive_memory_access_observations(std::string_view graph_scope, const Values& values, const Operations& operations);

} // namespace recode::core

namespace recode::core {
namespace memory_expression_detail {

/// Stores a width-bounded affine value before the target memory space is attached at its access site.
struct AffineValue final {
    /// Bit-vector width used by every term and displacement.
    std::uint32_t width_bytes{};
    /// Modular constant bits at `width_bytes`.
    std::uint64_t displacement{};
    /// Sorted graph-local terms whose coefficients use the same modular width.
    std::vector<MemoryExpressionTerm> terms;
    /// Prevents a malformed recursive definition from being simplified as an ordinary opaque leaf.
    bool cyclic{};
};

/// Computes a bit mask that retains exactly the low bits of one supported byte width.
/// @param width_bytes Width in the inclusive range one through eight.
/// @return All-one mask for the width, or zero for an unsupported width.
[[nodiscard]] std::uint64_t width_mask(std::uint32_t width_bytes) noexcept {
    if (width_bytes == sizeof(std::uint64_t))
        return std::numeric_limits<std::uint64_t>::max();
    if (width_bytes == 0U || width_bytes > sizeof(std::uint64_t))
        return 0U;
    return (std::uint64_t{1U} << (width_bytes * 8U)) - 1U;
}

/// Compares opcode spelling with an uppercase P-Code name without changing the stored spelling.
/// @param opcode Exact captured native spelling.
/// @param expected Canonical uppercase spelling.
/// @return True when the two ASCII names match ignoring letter case.
[[nodiscard]] bool opcode_is(std::string_view opcode, std::string_view expected) noexcept {
    if (opcode.size() != expected.size())
        return false;
    for (std::size_t index = 0U; index < opcode.size(); ++index) {
        char actual = opcode[index];
        if (actual >= 'a' && actual <= 'z')
            actual = static_cast<char>(actual - 'a' + 'A');
        if (actual != expected[index])
            return false;
    }
    return true;
}

/// Classifies an operation with its typed native opcode when available, falling back to canonical text for adapters.
/// @tparam Operation Native graph row or portable memory-expression test adapter.
/// @param operation Exact retained operation whose spelling is not rewritten by classification.
/// @param expected Canonical P-Code identity required by the affine transfer.
/// @param spelling Stable uppercase name used by adapters without a numeric opcode.
/// @return Whether the exact operation denotes `expected`; numeric unknowns permit text-only adapter matching.
template <class Operation>
[[nodiscard]] bool operation_is_opcode(const Operation& operation, PcodeOpcode expected,
                                       std::string_view spelling) noexcept {
    if constexpr (requires { operation.opcode_value; }) {
        if (operation.opcode_value != std::to_underlying(PcodeOpcode::unknown))
            return operation.opcode_value == std::to_underlying(expected);
    }
    return opcode_is(operation.opcode, spelling);
}

/// Combines equal SSA atoms modulo a supported width and restores canonical value-ID order.
/// @param terms Potentially repeated affine terms to merge.
/// @param width_bytes Pointer width that defines coefficient arithmetic.
/// @return Canonical terms, or no value if the configured term budget is exceeded.
[[nodiscard]] std::optional<std::vector<MemoryExpressionTerm>>
canonicalize_terms(std::vector<MemoryExpressionTerm> terms, std::uint32_t width_bytes) {
    const std::uint64_t mask = width_mask(width_bytes);
    for (auto& term : terms)
        term.coefficient &= mask;
    std::ranges::sort(terms, [](const auto& left, const auto& right) {
        return std::tie(left.value_id, left.atom_kind) < std::tie(right.value_id, right.atom_kind);
    });
    std::vector<MemoryExpressionTerm> result;
    result.reserve(terms.size());
    for (const auto& term : terms) {
        if (term.coefficient == 0U)
            continue;
        if (!result.empty() && result.back().value_id == term.value_id && result.back().atom_kind == term.atom_kind) {
            result.back().coefficient = (result.back().coefficient + term.coefficient) & mask;
            if (result.back().coefficient == 0U)
                result.pop_back();
        } else {
            result.push_back(term);
        }
        if (result.size() > maximum_memory_expression_terms)
            return std::nullopt;
    }
    return result;
}

/// Combines two affine bit-vector expressions with a signed modular scale.
/// @param left First expression, retained without mutation.
/// @param right Second expression to add after scaling its terms and displacement.
/// @param scale Modular coefficient applied to the right expression.
/// @return Combined expression or no value when widths differ or the term budget is exceeded.
[[nodiscard]] std::optional<AffineValue> combine(const AffineValue& left, const AffineValue& right,
                                                 std::uint64_t scale) {
    // Different-width operands need explicit extension semantics; cyclic definitions cannot support any transfer.
    if (left.width_bytes != right.width_bytes || left.cyclic || right.cyclic)
        return std::nullopt;
    const auto mask = width_mask(left.width_bytes);
    std::vector<MemoryExpressionTerm> terms = left.terms;
    terms.reserve(left.terms.size() + right.terms.size());
    for (const auto& term : right.terms)
        terms.push_back(MemoryExpressionTerm{term.value_id, (term.coefficient * scale) & mask, term.atom_kind});
    auto canonical = canonicalize_terms(std::move(terms), left.width_bytes);
    if (!canonical)
        return std::nullopt;
    return AffineValue{left.width_bytes, (left.displacement + right.displacement * scale) & mask,
                       std::move(*canonical)};
}

} // namespace memory_expression_detail

/// Derives exact memory access sites and conservative affine addresses from one captured DFG.
/// @param graph Exact graph scope, values, and operations; each ID is meaningful only within this scope.
/// @return Deterministically ordered LOAD/STORE observations or a diagnostic for duplicate or overlarge inputs.
template <class Values, class Operations>
    requires std::ranges::sized_range<const Values> && std::ranges::forward_range<const Values> &&
             std::ranges::sized_range<const Operations> && std::ranges::forward_range<const Operations>
Result<std::vector<MemoryAccessObservation>>
derive_memory_access_observations(std::string_view graph_scope, const Values& values, const Operations& operations) {
    using namespace memory_expression_detail;
    // Empty identity and unbounded inputs are rejected before any graph-sized indexes are allocated.
    if (graph_scope.empty())
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument, "A memory graph scope cannot be empty"));
    if (values.size() > maximum_memory_expression_graph_records ||
        operations.size() > maximum_memory_expression_graph_records)
        return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                           "A memory expression graph exceeds its configured record bound"));

    using Value = std::ranges::range_value_t<const Values>;
    using Operation = std::ranges::range_value_t<const Operations>;
    std::unordered_map<std::uint32_t, const Value*> values_by_id;
    std::unordered_map<std::uint32_t, const Operation*> definitions_by_value;
    std::unordered_set<std::uint64_t> operation_ids;
    values_by_id.reserve(values.size());
    definitions_by_value.reserve(values.size());
    operation_ids.reserve(operations.size());
    for (const auto& value : values)
        if (!values_by_id.emplace(value.id, &value).second)
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "A memory expression graph contains a duplicate value ID"));
    for (const auto& operation : operations) {
        if (!operation_ids.insert(operation.id).second)
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "A memory expression graph contains a duplicate operation ID"));
        if (operation.output_value && !definitions_by_value.emplace(*operation.output_value, &operation).second)
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "A memory expression graph defines one value more than once"));
    }

    std::unordered_map<std::uint32_t, AffineValue> expression_cache;
    std::unordered_set<std::uint32_t> expression_stack;
    expression_cache.reserve(values.size());
    expression_stack.reserve(maximum_memory_expression_depth);
    std::function<std::optional<AffineValue>(std::uint32_t, std::size_t)> expression_for_value;
    expression_for_value = [&](std::uint32_t value_id, std::size_t depth) -> std::optional<AffineValue> {
        if (const auto cached = expression_cache.find(value_id); cached != expression_cache.end())
            return cached->second;
        const auto found_value = values_by_id.find(value_id);
        if (found_value == values_by_id.end())
            return std::nullopt;
        const Value& value = *found_value->second;
        const std::uint64_t mask = width_mask(value.width_bytes);
        if (mask == 0U)
            return std::nullopt;
        if (value.address_space == "const") {
            AffineValue constant{value.width_bytes, value.offset & mask, {}};
            expression_cache.emplace(value_id, constant);
            return constant;
        }
        // A depth or recursion fallback remains local to this path; caching it could make a later shallower query
        // depend on access order or turn a cycle into an apparently ordinary atom.
        if (depth >= maximum_memory_expression_depth || !expression_stack.insert(value_id).second)
            return AffineValue{value.width_bytes, 0U, {{value_id, 1U, MemoryExpressionAtomKind::residual}}, true};
        const auto finish = [&](AffineValue result) {
            expression_stack.erase(value_id);
            expression_cache.insert_or_assign(value_id, result);
            return std::optional<AffineValue>{std::move(result)};
        };
        const auto residual = [&]() {
            return finish(AffineValue{value.width_bytes, 0U, {{value_id, 1U, MemoryExpressionAtomKind::residual}}});
        };
        const auto definition = definitions_by_value.find(value_id);
        if (definition == definitions_by_value.end())
            return finish(AffineValue{value.width_bytes, 0U, {{value_id, 1U, MemoryExpressionAtomKind::value}}});
        const Operation& operation = *definition->second;
        if (operation.output_value != value_id || depth + 1U >= maximum_memory_expression_depth)
            return residual();

        const auto operand = [&](std::size_t ordinal) -> std::optional<AffineValue> {
            if (ordinal >= operation.input_values.size())
                return std::nullopt;
            const auto input = values_by_id.find(operation.input_values[ordinal]);
            if (input == values_by_id.end() || input->second->width_bytes != value.width_bytes)
                return std::nullopt;
            auto expression = expression_for_value(input->first, depth + 1U);
            if (!expression || expression->width_bytes != value.width_bytes)
                return std::nullopt;
            return expression;
        };
        /// Converts a possibly narrow pointer offset operand without losing its P-Code bit-vector boundary.
        /// @param ordinal Input position of the integer offset, index, or element-size operand.
        /// @return The operand widened to the result pointer width, or no value when its width or definition is unsafe.
        const auto pointer_offset_operand = [&](std::size_t ordinal) -> std::optional<AffineValue> {
            if (ordinal >= operation.input_values.size())
                return std::nullopt;
            const auto input = values_by_id.find(operation.input_values[ordinal]);
            if (input == values_by_id.end() || input->second->width_bytes == 0U ||
                input->second->width_bytes > value.width_bytes)
                return std::nullopt;
            auto expression = expression_for_value(input->first, depth + 1U);
            if (!expression || expression->cyclic)
                return std::nullopt;
            if (expression->width_bytes == value.width_bytes)
                return expression;

            // Preserve the narrow SSA result as one unsigned input atom; expanding its definitions could discard
            // truncation that PTRADD/PTRSUB apply before widening the operand into the output pointer width.
            if (!expression->terms.empty())
                return AffineValue{value.width_bytes, 0U,
                                   {{input->first, 1U, MemoryExpressionAtomKind::value}}};
            expression->width_bytes = value.width_bytes;
            expression->displacement &= width_mask(value.width_bytes);
            return expression;
        };
        // Same-width COPY and CAST preserve every bit; numeric identity keeps the printer's `(cast)` spelling safe.
        const bool exact_copy = operation_is_opcode(operation, PcodeOpcode::copy, "COPY");
        const bool exact_cast =
            operation_is_opcode(operation, PcodeOpcode::cast, "CAST") || opcode_is(operation.opcode, "(CAST)");
        if ((exact_copy || exact_cast) && operation.input_values.size() == 1U) {
            if (auto source = operand(0U); source && !source->cyclic)
                return finish(std::move(*source));
            return residual();
        }
        const bool integer_add = operation_is_opcode(operation, PcodeOpcode::int_add, "INT_ADD");
        const bool integer_subtract = operation_is_opcode(operation, PcodeOpcode::int_sub, "INT_SUB");
        if ((integer_add || integer_subtract) && operation.input_values.size() == 2U) {
            auto left = operand(0U);
            auto right = operand(1U);
            if (left && right) {
                const std::uint64_t scale = integer_add ? 1U : width_mask(value.width_bytes);
                if (auto combined = combine(*left, *right, scale))
                    return finish(std::move(*combined));
            }
            return residual();
        }
        if (operation_is_opcode(operation, PcodeOpcode::int_mult, "INT_MULT") && operation.input_values.size() == 2U) {
            auto left = operand(0U);
            auto right = operand(1U);
            if (left && right) {
                if (left->terms.empty()) {
                    // A term-free operand is an exact bit-vector constant after its own supported computation.
                    if (auto scaled = combine(AffineValue{value.width_bytes, 0U, {}}, *right, left->displacement))
                        return finish(std::move(*scaled));
                } else if (right->terms.empty()) {
                    if (auto scaled = combine(AffineValue{value.width_bytes, 0U, {}}, *left, right->displacement))
                        return finish(std::move(*scaled));
                }
            }
            return residual();
        }
        if (operation_is_opcode(operation, PcodeOpcode::ptradd, "PTRADD") &&
            operation.input_values.size() == 3U) {
            auto base = operand(0U);
            auto index = pointer_offset_operand(1U);
            auto element_size = pointer_offset_operand(2U);
            // High P-Code keeps scaled pointer arithmetic as one ternary operation. A constant element size is an
            // exact affine coefficient, so constant indexes collapse to byte offsets while variable indexes remain
            // scaled terms that the array-candidate pass can inspect separately.
            if (base && index && element_size && element_size->terms.empty()) {
                if (auto combined = combine(*base, *index, element_size->displacement))
                    return finish(std::move(*combined));
            }
            return residual();
        }
        if (operation_is_opcode(operation, PcodeOpcode::ptrsub, "PTRSUB") &&
            operation.input_values.size() == 2U) {
            auto base = operand(0U);
            auto byte_offset = pointer_offset_operand(1U);
            // Ghidra defines PTRSUB as forming the address of a subfield; its numeric transfer is base plus offset.
            if (base && byte_offset) {
                if (auto combined = combine(*base, *byte_offset, 1U))
                    return finish(std::move(*combined));
            }
            return residual();
        }
        return residual();
    };

    std::vector<MemoryAccessObservation> observations;
    observations.reserve(std::ranges::count_if(operations, [](const auto& operation) {
        return operation_is_opcode(operation, PcodeOpcode::load, "LOAD") ||
               operation_is_opcode(operation, PcodeOpcode::store, "STORE");
    }));
    for (const auto& operation : operations) {
        const bool is_load = operation_is_opcode(operation, PcodeOpcode::load, "LOAD");
        const bool is_store = operation_is_opcode(operation, PcodeOpcode::store, "STORE");
        if (!is_load && !is_store)
            continue;
        MemoryAccessObservation observation;
        observation.graph_scope = graph_scope;
        observation.operation_id = operation.id;
        observation.opcode = operation.opcode;
        observation.instruction_address_space = operation.address_space;
        observation.instruction_address = operation.address;
        observation.direction = is_load ? MemoryAccessDirection::read : MemoryAccessDirection::write;
        observation.memory_space = operation.memory_space;
        // Native High P-Code operand zero is the LOAD/STORE space selector; operand one remains the effective address.
        if (operation.input_values.size() > 1U) {
            observation.address_value_id = operation.input_values[1U];
            if (const auto address_value = values_by_id.find(*observation.address_value_id);
                address_value != values_by_id.end()) {
                if (auto expression = expression_for_value(address_value->first, 0U)) {
                    observation.address_expression =
                        MemoryExpression{std::string{graph_scope}, operation.memory_space, expression->width_bytes,
                                         expression->displacement, std::move(expression->terms)};
                } else {
                    observation.expression_unknown_reason =
                        "effective-address width or value is outside the supported affine domain";
                }
            } else {
                observation.expression_unknown_reason = "effective-address value is absent from the owning DFG";
            }
        } else {
            observation.expression_unknown_reason =
                "native LOAD/STORE has no ordered operand-one effective-address value";
        }
        // The loaded/stored value determines this site's byte range; it never changes address-expression identity.
        if (is_load) {
            observation.value_id = operation.output_value;
            if (operation.output_value) {
                if (const auto loaded = values_by_id.find(*operation.output_value);
                    loaded != values_by_id.end() && loaded->second->width_bytes > 0U)
                    observation.access_width_bytes = loaded->second->width_bytes;
            }
        } else if (operation.input_values.size() > 2U) {
            observation.value_id = operation.input_values[2U];
            if (const auto stored = values_by_id.find(*observation.value_id);
                stored != values_by_id.end() && stored->second->width_bytes > 0U)
                observation.access_width_bytes = stored->second->width_bytes;
        }
        observations.push_back(std::move(observation));
    }
    return observations;
}

/// Adapts the portable owning test/input record to the borrowed-range implementation without changing graph semantics.
/// @param graph Exact graph scope, values, and operations; each ID is meaningful only within this scope.
/// @return Deterministically ordered LOAD/STORE observations or the generic analyzer's diagnostic.
Result<std::vector<MemoryAccessObservation>>
derive_memory_access_observations(const MemoryExpressionGraphInput& graph) {
    return derive_memory_access_observations(graph.graph_scope, graph.values, graph.operations);
}

} // namespace recode::core
