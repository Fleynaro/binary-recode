export module analyzer_constant_propagation;

import analyzer;
import recode.observability.telemetry;
import std;

/// Owns the p-code constant propagation analyzer declaration and implementation.
export namespace recode::analyzer {

namespace telemetry = recode::observability::telemetry;

class ConstantPropagationAnalyzer final : public Analyzer {
public:
    /// Returns the ConstantPropagationAnalyzer-compatible contract.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override;

    /// Runs bounded fixed-point symbolic propagation over affected functions.
    void analyze(AnalysisContext&, std::span<const AnalysisEvent>, CancellationToken&) override;
};
} // namespace recode::analyzer

namespace recode::analyzer {
namespace {

/// Orders storage locations by their structured identity without formatting temporary string keys.
struct StorageLocationOrder {
    /// Compares address space, byte offset, then width to preserve exact varnode identity.
    /// @param left First storage location in the ordered comparison.
    /// @param right Second storage location in the ordered comparison.
    /// @return True when `left` belongs before `right` in the ordered map.
    [[nodiscard]] bool operator()(const sleigh_runtime::Varnode& left,
                                  const sleigh_runtime::Varnode& right) const {
        if (left.space != right.space) {
            return left.space < right.space;
        }
        if (left.offset != right.offset) {
            return left.offset < right.offset;
        }
        return left.size < right.size;
    }
};

/// Holds one function's known varnode constants without allocating formatted key strings during p-code evaluation.
using ValueFacts = std::map<sleigh_runtime::Varnode, std::uint64_t, StorageLocationOrder>;

/// Holds offsets from the function-entry stack base for register and unique p-code values.
using StackOffsetFacts = std::map<sleigh_runtime::Varnode, std::int64_t, StorageLocationOrder>;

/// Holds memory constants using the existing serialized address identity to preserve its invalidation behavior.
using MemoryFacts = std::map<std::string, std::uint64_t>;

/// Truncates a raw value to one p-code storage width before sign interpretation.
/// @param value Raw integer bits returned by the p-code evaluator.
/// @param size Destination width in bytes; zero and widths of at least eight preserve all bits.
/// @return The width-limited bit pattern used by constant and displacement evaluation.
[[nodiscard]] std::uint64_t truncate_value(std::uint64_t value, std::uint32_t size);

/// Converts an immediate or concrete fact to a signed byte displacement at its p-code width.
/// @param varnode Immediate or storage value whose bits may encode a signed stack displacement.
/// @param values Concrete facts associated with register or unique varnodes in the current flow state.
/// @return Sign-extended displacement when the value is known; otherwise no value.
[[nodiscard]] std::optional<std::int64_t> signed_displacement(const sleigh_runtime::Varnode& varnode,
                                                               const ValueFacts& values) {
    std::optional<std::uint64_t> raw;
    if (varnode.space.name() == "const") {
        raw = truncate_value(varnode.offset, varnode.size);
    } else if (const auto fact = values.find(varnode); fact != values.end()) {
        raw = fact->second;
    }
    if (!raw || varnode.size == 0U || varnode.size > sizeof(std::uint64_t)) {
        return std::nullopt;
    }
    const auto bits = varnode.size * 8U;
    if (bits == 64U) {
        return std::bit_cast<std::int64_t>(*raw);
    }
    const auto mask = (std::uint64_t{1} << bits) - 1U;
    const auto sign_bit = std::uint64_t{1} << (bits - 1U);
    const auto extended = (*raw & sign_bit) == 0U ? (*raw & mask) : (*raw | ~mask);
    return static_cast<std::int64_t>(extended);
}

/// Resolves a value that remains relative to the entry stack pointer after simple p-code arithmetic.
/// @param operation P-code write whose output may preserve the symbolic stack base.
/// @param values Concrete facts used when the other arithmetic input is a register or unique temporary.
/// @param stack_offsets Existing symbolic stack offsets for the current basic-block state.
/// @return The output's new stack offset when it is a copy or stack-plus-constant expression.
[[nodiscard]] std::optional<std::int64_t> evaluate_stack_offset(const sleigh_runtime::PcodeOp& operation,
                                                                const ValueFacts& values,
                                                                const StackOffsetFacts& stack_offsets) {
    if (!operation.output || operation.inputs.empty()) {
        return std::nullopt;
    }
    const auto stack_offset_of = [&](const sleigh_runtime::Varnode& varnode) -> std::optional<std::int64_t> {
        const auto found = stack_offsets.find(varnode);
        return found == stack_offsets.end() ? std::nullopt : std::optional{found->second};
    };
    if (operation.opcode == sleigh_runtime::PcodeOpcode::copy ||
        operation.opcode == sleigh_runtime::PcodeOpcode::cast ||
        operation.opcode == sleigh_runtime::PcodeOpcode::int_zext) {
        return stack_offset_of(operation.inputs.back());
    }
    if (operation.opcode == sleigh_runtime::PcodeOpcode::multiequal) {
        const auto first = stack_offset_of(operation.inputs.front());
        if (!first) {
            return std::nullopt;
        }
        for (const auto& input : operation.inputs) {
            if (stack_offset_of(input) != first) {
                return std::nullopt;
            }
        }
        return first;
    }
    if ((operation.opcode != sleigh_runtime::PcodeOpcode::int_add &&
         operation.opcode != sleigh_runtime::PcodeOpcode::int_sub) ||
        operation.inputs.size() < 2U) {
        return std::nullopt;
    }

    const auto left_offset = stack_offset_of(operation.inputs[operation.inputs.size() - 2U]);
    const auto right_offset = stack_offset_of(operation.inputs.back());
    const auto checked_offset = [](std::int64_t base, std::int64_t delta) -> std::optional<std::int64_t> {
        if ((delta > 0 && base > std::numeric_limits<std::int64_t>::max() - delta) ||
            (delta < 0 && base < std::numeric_limits<std::int64_t>::min() - delta)) {
            return std::nullopt;
        }
        return base + delta;
    };
    if (left_offset) {
        const auto displacement = signed_displacement(operation.inputs.back(), values);
        if (!displacement) {
            return std::nullopt;
        }
        if (operation.opcode == sleigh_runtime::PcodeOpcode::int_sub &&
            *displacement == std::numeric_limits<std::int64_t>::min()) {
            return std::nullopt;
        }
        return checked_offset(*left_offset, operation.opcode == sleigh_runtime::PcodeOpcode::int_add
                                               ? *displacement
                                               : -*displacement);
    }
    if (operation.opcode == sleigh_runtime::PcodeOpcode::int_add && right_offset) {
        const auto displacement = signed_displacement(operation.inputs[operation.inputs.size() - 2U], values);
        return displacement ? checked_offset(*right_offset, *displacement) : std::nullopt;
    }
    return std::nullopt;
}

/// Creates a stable key for absolute memory or a stack-relative slot in the current function.
/// @param operation LOAD or STORE operation supplying the memory space.
/// @param address P-code address varnode selected from the operation inputs.
/// @param values Concrete values known in the current flow state.
/// @param stack_offsets Symbolic stack-relative values known in the current flow state.
/// @return Memory identity when the address is concrete or stack-relative; otherwise no value.
[[nodiscard]] std::optional<std::string> memory_location_key(const sleigh_runtime::PcodeOp& operation,
                                                              const sleigh_runtime::Varnode& address,
                                                              const ValueFacts& values,
                                                              const StackOffsetFacts& stack_offsets) {
    const auto space = (operation.memory_space ? operation.memory_space->name() : std::string{"ram"}) + ":";
    if (address.space.name() == "const") {
        return space + std::to_string(address.offset);
    }
    if (const auto offset = stack_offsets.find(address); offset != stack_offsets.end()) {
        return space + "stack:" + std::to_string(offset->second);
    }
    if (const auto value = values.find(address); value != values.end()) {
        return space + std::to_string(value->second);
    }
    return std::nullopt;
}

/// Formats a varnode identity only for the historical memory-write invalidation path.
/// @param location Varnode whose prior memory fact is conditionally invalidated.
/// @return The stable legacy `space:offset:size` key used by that path.
[[nodiscard]] std::string memory_invalidation_key(const sleigh_runtime::Varnode& location) {
    return location.space.name() + ":" + std::to_string(location.offset) + ":" + std::to_string(location.size);
}

/// Truncates a value to the width of its p-code destination.
[[nodiscard]] std::uint64_t truncate_value(std::uint64_t value, std::uint32_t size) {
    if (size == 0 || size >= 8) {
        return value;
    }
    return value & ((std::uint64_t{1} << (size * 8U)) - 1U);
}

/// Evaluates one concrete p-code operation when its required inputs are known.
/// @param operation P-code operation whose output is evaluated, including any explicit memory space.
/// @param values Concrete register and temporary facts reaching this operation along the current path.
/// @param memory Concrete and stack-relative memory facts retained for the current path.
/// @param stack_offsets Symbolic stack-base offsets used to resolve local stack slots without absolute addresses.
/// @param context PE image and mapping used to read immutable memory when LOAD has a concrete address.
/// @return Concrete output bits when the operation can be resolved; otherwise no value.
[[nodiscard]] std::optional<std::uint64_t> evaluate_operation(const sleigh_runtime::PcodeOp& operation,
                                                              const ValueFacts& values,
                                                              const MemoryFacts& memory,
                                                              const StackOffsetFacts& stack_offsets,
                                                              const AnalysisContext& context) {
    const auto value_of = [&](const sleigh_runtime::Varnode& varnode) -> std::optional<std::uint64_t> {
        if (varnode.space.name() == "const") {
            return truncate_value(varnode.offset, varnode.size);
        }
        const auto value = values.find(varnode);
        if (value != values.end()) {
            return value->second;
        }
        return std::nullopt;
    };
    if (operation.opcode == sleigh_runtime::PcodeOpcode::copy ||
        operation.opcode == sleigh_runtime::PcodeOpcode::cast ||
        operation.opcode == sleigh_runtime::PcodeOpcode::int_zext) {
        if (operation.inputs.empty()) {
            return std::nullopt;
        }
        return value_of(operation.inputs.back());
    }
    if (operation.opcode == sleigh_runtime::PcodeOpcode::int_sext) {
        if (operation.inputs.empty()) {
            return std::nullopt;
        }
        const auto value = value_of(operation.inputs.back());
        if (!value || !operation.output || operation.inputs.back().size >= operation.output->size ||
            operation.inputs.back().size == 0 || operation.inputs.back().size >= 8) {
            return value;
        }
        const auto source_bits = operation.inputs.back().size * 8U;
        const auto source_mask = (std::uint64_t{1} << source_bits) - 1U;
        const auto sign_bit = std::uint64_t{1} << (source_bits - 1U);
        return (*value & sign_bit) == 0 ? *value : (*value | ~source_mask);
    }
    if (operation.opcode == sleigh_runtime::PcodeOpcode::int_two_comp ||
        operation.opcode == sleigh_runtime::PcodeOpcode::int_negate ||
        operation.opcode == sleigh_runtime::PcodeOpcode::bool_negate) {
        if (operation.inputs.empty())
            return std::nullopt;
        const auto value = value_of(operation.inputs.back());
        if (!value)
            return std::nullopt;
        if (operation.opcode == sleigh_runtime::PcodeOpcode::bool_negate)
            return *value == 0;
        if (operation.opcode == sleigh_runtime::PcodeOpcode::int_negate)
            return ~*value;
        return std::uint64_t{0} - *value;
    }
    if (operation.opcode == sleigh_runtime::PcodeOpcode::load) {
        if (operation.inputs.empty()) {
            return std::nullopt;
        }
        if (const auto key = memory_location_key(operation, operation.inputs.back(), values, stack_offsets)) {
            if (const auto stored = memory.find(*key); stored != memory.end()) {
                return stored->second;
            }
        }
        const auto address = value_of(operation.inputs.back());
        if (!address) {
            return std::nullopt;
        }
        const auto key = (operation.memory_space ? operation.memory_space->name() : std::string{"ram"}) + ":" +
                         std::to_string(*address);
        if (const auto stored = memory.find(key); stored != memory.end()) {
            return stored->second;
        }
        std::optional<Address> mapped;
        if (context.image().find_memory_region(*address)) {
            mapped = *address;
        } else if (const auto translated = context.image().rva_to_va(static_cast<pe::Rva>(*address)); translated) {
            mapped = *translated;
        }
        if (!mapped || !operation.output) {
            return std::nullopt;
        }
        const auto bytes = context.image().read_memory(*mapped, operation.output->size);
        if (!bytes) {
            return std::nullopt;
        }
        std::uint64_t loaded = 0;
        for (std::size_t index = 0; index < bytes->size() && index < sizeof(loaded); ++index) {
            loaded |= static_cast<std::uint64_t>((*bytes)[index]) << (index * 8U);
        }
        return loaded;
    }
    if (operation.opcode == sleigh_runtime::PcodeOpcode::multiequal) {
        if (operation.inputs.empty()) {
            return std::nullopt;
        }
        const auto first = value_of(operation.inputs.front());
        if (!first) {
            return std::nullopt;
        }
        for (const auto& input : operation.inputs) {
            if (value_of(input) != first) {
                return std::nullopt;
            }
        }
        return first;
    }
    if (operation.opcode == sleigh_runtime::PcodeOpcode::piece) {
        if (operation.inputs.size() < 2) {
            return std::nullopt;
        }
        const auto high = value_of(operation.inputs[operation.inputs.size() - 2]);
        const auto low = value_of(operation.inputs.back());
        if (!high || !low) {
            return std::nullopt;
        }
        const auto low_bits = operation.inputs.back().size * 8U;
        return low_bits >= 64 ? *low : (*high << low_bits) | *low;
    }
    if (operation.opcode == sleigh_runtime::PcodeOpcode::subpiece) {
        if (operation.inputs.size() < 2) {
            return std::nullopt;
        }
        const auto value = value_of(operation.inputs.front());
        const auto offset = value_of(operation.inputs.back());
        if (!value || !offset || *offset >= 8) {
            return std::nullopt;
        }
        return *value >> (*offset * 8U);
    }
    if (operation.opcode == sleigh_runtime::PcodeOpcode::ptradd ||
        operation.opcode == sleigh_runtime::PcodeOpcode::ptrsub) {
        if (operation.inputs.size() < 3) {
            return std::nullopt;
        }
        const auto base = value_of(operation.inputs[0]);
        const auto index = value_of(operation.inputs[1]);
        const auto element_size = value_of(operation.inputs[2]);
        if (!base || !index || !element_size) {
            return std::nullopt;
        }
        const auto displacement = *index * *element_size;
        return operation.opcode == sleigh_runtime::PcodeOpcode::ptradd ? *base + displacement : *base - displacement;
    }
    if (operation.inputs.size() < 2) {
        return std::nullopt;
    }
    const auto left = value_of(operation.inputs[operation.inputs.size() - 2]);
    const auto right = value_of(operation.inputs.back());
    if (!left || !right) {
        return std::nullopt;
    }
    switch (operation.opcode) {
        case sleigh_runtime::PcodeOpcode::int_add:
            return *left + *right;
        case sleigh_runtime::PcodeOpcode::int_sub:
            return *left - *right;
        case sleigh_runtime::PcodeOpcode::int_mult:
            return *left * *right;
        case sleigh_runtime::PcodeOpcode::int_and:
            return *left & *right;
        case sleigh_runtime::PcodeOpcode::int_or:
            return *left | *right;
        case sleigh_runtime::PcodeOpcode::int_xor:
            return *left ^ *right;
        case sleigh_runtime::PcodeOpcode::int_left:
        case sleigh_runtime::PcodeOpcode::int_right: {
            const auto width = operation.inputs[operation.inputs.size() - 2].size * 8U;
            if (width == 0 || *right >= width)
                return std::uint64_t{0};
            return operation.opcode == sleigh_runtime::PcodeOpcode::int_left ? *left << *right : *left >> *right;
        }
        case sleigh_runtime::PcodeOpcode::int_div:
            return *right == 0 ? std::nullopt : std::optional<std::uint64_t>{*left / *right};
        case sleigh_runtime::PcodeOpcode::int_rem:
            return *right == 0 ? std::nullopt : std::optional<std::uint64_t>{*left % *right};
        case sleigh_runtime::PcodeOpcode::int_equal:
            return *left == *right;
        case sleigh_runtime::PcodeOpcode::int_not_equal:
            return *left != *right;
        case sleigh_runtime::PcodeOpcode::int_less:
            return *left < *right;
        case sleigh_runtime::PcodeOpcode::int_less_equal:
            return *left <= *right;
        case sleigh_runtime::PcodeOpcode::int_sless:
        case sleigh_runtime::PcodeOpcode::int_sless_equal:
        case sleigh_runtime::PcodeOpcode::int_sdiv:
        case sleigh_runtime::PcodeOpcode::int_srem:
        case sleigh_runtime::PcodeOpcode::int_sright: {
            const auto as_signed = [](std::uint64_t value, std::uint32_t size) -> std::int64_t {
                if (size == 0 || size >= 8)
                    return static_cast<std::int64_t>(value);
                const auto bits = size * 8U;
                const auto mask = (std::uint64_t{1} << bits) - 1U;
                value &= mask;
                if ((value & (std::uint64_t{1} << (bits - 1U))) != 0)
                    value |= ~mask;
                return static_cast<std::int64_t>(value);
            };
            const auto left_signed = as_signed(*left, operation.inputs[operation.inputs.size() - 2].size);
            const auto right_signed = as_signed(*right, operation.inputs.back().size);
            if (operation.opcode == sleigh_runtime::PcodeOpcode::int_sless)
                return left_signed < right_signed;
            if (operation.opcode == sleigh_runtime::PcodeOpcode::int_sless_equal)
                return left_signed <= right_signed;
            if (operation.opcode == sleigh_runtime::PcodeOpcode::int_sdiv) {
                if (right_signed == 0 ||
                    (left_signed == std::numeric_limits<std::int64_t>::min() && right_signed == -1))
                    return std::nullopt;
                return static_cast<std::uint64_t>(left_signed / right_signed);
            }
            if (operation.opcode == sleigh_runtime::PcodeOpcode::int_srem) {
                if (right_signed == 0 ||
                    (left_signed == std::numeric_limits<std::int64_t>::min() && right_signed == -1))
                    return std::nullopt;
                return static_cast<std::uint64_t>(left_signed % right_signed);
            }
            const auto width = operation.inputs[operation.inputs.size() - 2].size * 8U;
            if (width == 0 || *right >= width)
                return left_signed < 0 ? std::numeric_limits<std::uint64_t>::max() : std::uint64_t{0};
            return static_cast<std::uint64_t>(left_signed >> *right);
        }
        case sleigh_runtime::PcodeOpcode::int_carry: {
            const auto bits = operation.inputs.back().size * 8U;
            if (bits == 0 || bits > 64)
                return std::nullopt;
            if (bits == 64)
                return *left > std::numeric_limits<std::uint64_t>::max() - *right;
            return (*left & ((std::uint64_t{1} << bits) - 1U)) + (*right & ((std::uint64_t{1} << bits) - 1U)) >=
                   (std::uint64_t{1} << bits);
        }
        case sleigh_runtime::PcodeOpcode::bool_xor:
            return ((*left != 0) != (*right != 0));
        case sleigh_runtime::PcodeOpcode::bool_and:
            return ((*left != 0) && (*right != 0));
        case sleigh_runtime::PcodeOpcode::bool_or:
            return ((*left != 0) || (*right != 0));
        case sleigh_runtime::PcodeOpcode::int_scarry:
        case sleigh_runtime::PcodeOpcode::int_sborrow: {
            const auto as_signed = [](std::uint64_t value, std::uint32_t size) -> std::int64_t {
                if (size == 0 || size >= 8)
                    return static_cast<std::int64_t>(value);
                const auto bits = size * 8U;
                const auto mask = (std::uint64_t{1} << bits) - 1U;
                value &= mask;
                if ((value & (std::uint64_t{1} << (bits - 1U))) != 0)
                    value |= ~mask;
                return static_cast<std::int64_t>(value);
            };
            const auto left_signed = as_signed(*left, operation.inputs[operation.inputs.size() - 2].size);
            const auto right_signed = as_signed(*right, operation.inputs.back().size);
            if (operation.opcode == sleigh_runtime::PcodeOpcode::int_scarry) {
                return (right_signed > 0 && left_signed > std::numeric_limits<std::int64_t>::max() - right_signed) ||
                       (right_signed < 0 && left_signed < std::numeric_limits<std::int64_t>::min() - right_signed);
            }
            return (right_signed < 0 && left_signed > std::numeric_limits<std::int64_t>::max() + right_signed) ||
                   (right_signed > 0 && left_signed < std::numeric_limits<std::int64_t>::min() + right_signed);
        }
        default:
            return std::nullopt;
    }
}

/// Returns a known value and stable location key represented by a STORE operation.
/// @param operation STORE operation whose final two inputs select the address and stored value.
/// @param values Concrete varnode values reaching this write.
/// @param stack_offsets Symbolic stack-base offsets for addresses that are not absolute VAs.
/// @return Memory identity and concrete stored bits when both are known; otherwise no value.
[[nodiscard]] std::optional<std::pair<std::string, std::uint64_t>>
store_value(const sleigh_runtime::PcodeOp& operation, const ValueFacts& values,
            const StackOffsetFacts& stack_offsets) {
    if (operation.inputs.size() < 2) {
        return std::nullopt;
    }
    const auto address = operation.inputs[operation.inputs.size() - 2];
    const auto value = operation.inputs.back();
    const auto key = memory_location_key(operation, address, values, stack_offsets);
    const auto value_it = value.space.name() == "const" ? std::optional<std::uint64_t>{value.offset}
                                                        : [&]() -> std::optional<std::uint64_t> {
        const auto found = values.find(value);
        return found == values.end() ? std::nullopt : std::optional{found->second};
    }();
    if (!key || !value_it) {
        return std::nullopt;
    }
    return std::pair{*key, *value_it};
}

} // namespace

/// Returns the Constant Propagation priority and code-event contract.
AnalyzerDescriptor ConstantPropagationAnalyzer::descriptor() const {
    // Function bodies are available synchronously from CreateFunctionCmd's
    // native context implementation; original Ghidra has no body analyzer
    // prerequisite to schedule here.
    return {"Constant Propagation", 596, {EventKind::code_added, EventKind::function_added}, {}};
}

/// Runs bounded p-code symbolic propagation through the functions named by the incoming code/function events.
/// @param context Current instruction listing, function bodies, options, and constant-fact store.
/// @param events Coalesced code/function mutations whose addresses determine the function scope; empty means a
/// deliberate direct full pass used by standalone callers.
/// @param cancellation Cooperative stop token checked between functions and within each basic-block worklist.
/// @remarks Restricting each event-driven pass to changed function bodies matches Ghidra's AddressSet scheduling and
/// prevents late byte discovery from replaying the whole binary's constant propagation for every new instruction.
void ConstantPropagationAnalyzer::analyze(AnalysisContext& context, std::span<const AnalysisEvent> events,
                                          CancellationToken& cancellation) {
    // Ported from Ghidra:
    // Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/ConstantPropagationAnalyzer.java
    // Ghidra/Features/Base/src/main/java/ghidra/program/util/SymbolicPropogator.java
    // Relevant methods: added(), flowConstants(), applyPcode(), and evaluator reference hooks.
    telemetry::Span span{"analyzer.constant_propagation", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "analyzer"};
    span.attribute("recode.analyzer.enabled", context.options().constant_propagation);
    span.attribute("recode.analyzer.machine", pe::machine_name(context.image().coff_header().machine));
    span.attribute("recode.analyzer.iteration_limit", std::int64_t{4096});
    std::size_t eligible_functions = 0;
    std::size_t empty_functions = 0;
    std::size_t processed_functions = 0;
    std::size_t total_blocks = 0;
    std::size_t dequeued_blocks = 0;
    std::size_t evaluated_operations = 0;
    std::size_t call_operations = 0;
    std::size_t successor_joins = 0;
    std::size_t changed_joins = 0;
    std::size_t facts_attempted = 0;
    std::size_t facts_added = 0;
    std::size_t stable_facts = 0;
    std::size_t unstable_facts = 0;
    std::size_t unresolved_writes = 0;
    std::size_t call_other_operations = 0;
    std::size_t symbolic_stack_values = 0;
    std::size_t stack_memory_loads = 0;
    std::size_t stack_memory_stores = 0;
    std::size_t computed_flow_targets = 0;
    std::size_t computed_flow_targets_disassembled = 0;
    std::size_t functions_at_iteration_limit = 0;
    std::size_t instructions_examined = 0;
    std::size_t progress_checkpoints = 0;
    std::size_t event_address_count = 0;
    std::size_t unowned_code_event_addresses = 0;
    const bool broad_rescan = events.empty();
    std::unordered_set<Address> affected_entries;
    bool cancelled = false;
    if (!context.options().constant_propagation) {
        span.result("disabled");
        telemetry::log(telemetry::Severity::debug, "analyzer", "Constant propagation is disabled",
                       std::array{telemetry::Field{"recode.analyzer.result", std::string{"disabled"}}});
        return;
    }
    // Event addresses are instruction-level in the native manager. Resolve them to exact body owners once so a
    // code-added event outside any function cannot cause a full pass over unrelated function graphs.
    if (!broad_rescan) {
        affected_entries.reserve(context.functions().size());
        std::size_t indexed_event_addresses{};
        for (const auto& event : events) {
            event_address_count += event.addresses.size();
            for (const Address address : event.addresses) {
                ++indexed_event_addresses;
                if ((indexed_event_addresses % 16384U) == 0U && cancellation.is_cancelled()) {
                    cancelled = true;
                    break;
                }
                const Function* function = event.kind == EventKind::function_added
                                               ? context.function_at(address)
                                               : context.function_containing(address);
                if (function != nullptr) {
                    affected_entries.insert(function->entry);
                } else if (event.kind == EventKind::code_added) {
                    ++unowned_code_event_addresses;
                }
            }
            if (cancelled) {
                break;
            }
        }
    }
    if (cancelled) {
        // Cancellation during a potentially large event batch must not fall through into propagation work.
        span.attribute("recode.analyzer.event_scope", "changed_functions");
        span.attribute("recode.analyzer.event_address_count", static_cast<std::int64_t>(event_address_count));
        span.attribute("recode.analyzer.affected_function_count",
                       static_cast<std::int64_t>(affected_entries.size()));
        span.attribute("recode.analyzer.cancelled", true);
        span.result("cancelled_while_indexing_events");
        return;
    }
    for (const auto& [entry, function] : context.functions()) {
        static_cast<void>(entry);
        if (function.blocks.empty()) {
            ++empty_functions;
            continue;
        }
        if (broad_rescan || affected_entries.contains(function.entry)) {
            ++eligible_functions;
            total_blocks += function.blocks.size();
        }
    }
    span.attribute("recode.analyzer.event_scope", broad_rescan ? "all_functions" : "changed_functions");
    span.attribute("recode.analyzer.event_address_count", static_cast<std::int64_t>(event_address_count));
    span.attribute("recode.analyzer.affected_function_count", static_cast<std::int64_t>(eligible_functions));
    span.attribute("recode.analyzer.unowned_code_event_address_count",
                   static_cast<std::int64_t>(unowned_code_event_addresses));
    std::optional<sleigh_runtime::Varnode> stack_pointer_register;
    if (context.image().coff_header().machine == pe::Machine::amd64) {
        stack_pointer_register = context.register_storage("RSP");
    } else if (context.image().coff_header().machine == pe::Machine::i386) {
        stack_pointer_register = context.register_storage("ESP");
    }
    span.attribute("recode.analyzer.stack_pointer_available", stack_pointer_register.has_value());
    const auto publish_work_progress = [&](std::string phase) {
        ++progress_checkpoints;
        context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
            .analyzer = "Constant Propagation",
            .phase = std::move(phase),
            .completed = processed_functions,
            .total = eligible_functions,
            .instructions_examined = instructions_examined,
            .functions_examined = processed_functions,
        });
    };
    publish_work_progress(broad_rescan ? "preparing full constant-propagation pass"
                                       : "indexing changed constant-propagation function bodies");
    for (const auto& [entry, function] : context.functions()) {
        if (function.blocks.empty() || (!broad_rescan && !affected_entries.contains(entry))) {
            continue;
        }
        ++processed_functions;
        if (processed_functions == 1U || (processed_functions % 128U) == 0U) {
            publish_work_progress(std::format("propagating constants in function 0x{:X}", entry));
        }
        struct FlowState {
            /// Constant values associated with register, unique, and other p-code storage locations.
            ValueFacts values;
            /// Stack-base-relative values preserve stack memory identity without inventing an absolute address.
            StackOffsetFacts stack_offsets;
            /// Constant values stored at concrete memory-space addresses along this path.
            MemoryFacts memory;
            /// Whether all predecessors agree on the facts represented by this state.
            bool path_stable{true};
        };
        // The worklist repeatedly revisits blocks, so resolve their starts once instead of linearly searching the
        // function's complete block vector on every dequeue.
        std::unordered_map<Address, const BasicBlock*> blocks_by_start;
        blocks_by_start.reserve(function.blocks.size());
        for (const auto& block : function.blocks) {
            blocks_by_start.try_emplace(block.start, &block);
        }
        std::map<Address, FlowState> incoming;
        std::deque<Address> worklist;
        FlowState entry_state;
        if (stack_pointer_register) {
            // Ghidra's VarnodeContext treats an unknown stack register as a symbolic address space. Zero here means
            // function-entry RSP/ESP, so equal stack slots can match across later adjustments and memory operations.
            entry_state.stack_offsets.emplace(*stack_pointer_register, 0);
        }
        incoming.emplace(function.blocks.front().start, std::move(entry_state));
        worklist.push_back(function.blocks.front().start);
        std::size_t iterations = 0;
        while (!worklist.empty() && iterations++ < 4096) {
            if (cancellation.is_cancelled()) {
                cancelled = true;
                break;
            }
            ++dequeued_blocks;
            if ((dequeued_blocks % 4096U) == 0U) {
                publish_work_progress(std::format("propagating constants in function 0x{:X}", entry));
            }
            const Address block_start = worklist.front();
            worklist.pop_front();
            const auto block_it = blocks_by_start.find(block_start);
            if (block_it == blocks_by_start.end()) {
                continue;
            }
            FlowState state = incoming.at(block_start);
            for (const Address address : block_it->second->instructions) {
                ++instructions_examined;
                if ((instructions_examined % 65536U) == 0U) {
                    publish_work_progress(std::format("propagating constants in function 0x{:X}", entry));
                }
                const auto instruction = context.instructions().find(address);
                if (instruction == context.instructions().end())
                    continue;
                for (const auto& operation : instruction->second.instruction.pcode) {
                    ++evaluated_operations;
                    if (operation.opcode == sleigh_runtime::PcodeOpcode::branch_ind ||
                        operation.opcode == sleigh_runtime::PcodeOpcode::call_ind) {
                        // SymbolicPropogator resolves a constant BRANCHIND/CALLIND target before resuming or
                        // clobbering call state. Restrict native flow materialization to mapped executable code;
                        // indirect IAT slots remain the responsibility of Reference's external-call path.
                        if (!operation.inputs.empty()) {
                            const auto& target_input = operation.inputs.back();
                            std::optional<std::uint64_t> raw_target;
                            if (target_input.space.name() == "const") {
                                raw_target = truncate_value(target_input.offset, target_input.size);
                            } else if (const auto fact = state.values.find(target_input); fact != state.values.end()) {
                                raw_target = fact->second;
                            }
                            std::optional<Address> target;
                            if (raw_target && context.executable_region(*raw_target)) {
                                target = *raw_target;
                            } else if (raw_target) {
                                const auto translated = context.image().rva_to_va(static_cast<pe::Rva>(*raw_target));
                                if (translated && context.executable_region(*translated)) {
                                    target = *translated;
                                }
                            }
                            if (target && !context.is_external_iat_address(*target)) {
                                const bool is_call = operation.opcode == sleigh_runtime::PcodeOpcode::call_ind;
                                const auto fallthrough =
                                    is_call && instruction->second.instruction.length <=
                                                   std::numeric_limits<Address>::max() - address
                                        ? std::optional<Address>{address + instruction->second.instruction.length}
                                        : std::nullopt;
                                const ReferenceKind kind = is_call ? ReferenceKind::computed_call
                                                                    : ReferenceKind::computed_jump;
                                static_cast<void>(context.add_reference(
                                    Reference{address, *target, kind, std::nullopt, fallthrough,
                                              FlowOverride::none, true}));
                                ++computed_flow_targets;
                                computed_flow_targets_disassembled += context.disassemble_flow(*target);
                            }
                        }
                        if (operation.opcode == sleigh_runtime::PcodeOpcode::branch_ind) {
                            continue;
                        }
                    }
                    if (operation.opcode == sleigh_runtime::PcodeOpcode::call ||
                        operation.opcode == sleigh_runtime::PcodeOpcode::call_ind) {
                        // Without a recovered prototype, a call may clobber any
                        // register except the stack pointer's symbolic base, and it does not invalidate known memory.
                        std::erase_if(state.values, [&](const auto& item) {
                            return item.first.space == "register" &&
                                   (!stack_pointer_register || item.first != *stack_pointer_register);
                        });
                        std::erase_if(state.stack_offsets, [&](const auto& item) {
                            return item.first.space == "register" &&
                                   (!stack_pointer_register || item.first != *stack_pointer_register);
                        });
                        ++call_operations;
                        continue;
                    }
                    if (operation.opcode == sleigh_runtime::PcodeOpcode::call_other) {
                        // Ghidra's CALLOTHER path applies a language fixup when present or invalidates only its output;
                        // a lock/unlock user-op with no output does not have CALL/CALLIND register-clobber semantics.
                        ++call_other_operations;
                        if (operation.output) {
                            if (operation.output->space == "ram") {
                                state.memory.erase(memory_invalidation_key(*operation.output));
                            } else {
                                state.values.erase(*operation.output);
                                state.stack_offsets.erase(*operation.output);
                            }
                            ++unresolved_writes;
                        }
                        continue;
                    }
                    if (operation.opcode == sleigh_runtime::PcodeOpcode::store) {
                        if (operation.inputs.size() >= 2U &&
                            state.stack_offsets.contains(operation.inputs[operation.inputs.size() - 2U])) {
                            ++stack_memory_stores;
                        }
                        const auto key = operation.inputs.size() >= 2U
                                             ? memory_location_key(operation, operation.inputs[operation.inputs.size() - 2U],
                                                                   state.values, state.stack_offsets)
                                             : std::nullopt;
                        if (const auto stored = store_value(operation, state.values, state.stack_offsets)) {
                            state.memory[stored->first] = stored->second;
                        } else if (key) {
                            // An unknown write still invalidates a prior value at an address we can identify.
                            state.memory.erase(*key);
                        }
                        continue;
                    }
                    if (operation.opcode == sleigh_runtime::PcodeOpcode::load && !operation.inputs.empty() &&
                        state.stack_offsets.contains(operation.inputs.back())) {
                        ++stack_memory_loads;
                    }
                    if (!operation.output)
                        continue;
                    if (const auto stack_offset = evaluate_stack_offset(operation, state.values, state.stack_offsets)) {
                        state.values.erase(*operation.output);
                        state.stack_offsets[*operation.output] = *stack_offset;
                        ++symbolic_stack_values;
                        continue;
                    }
                    const auto value =
                        evaluate_operation(operation, state.values, state.memory, state.stack_offsets, context);
                    state.stack_offsets.erase(*operation.output);
                    if (!value) {
                        // An unknown/unsupported write invalidates the prior
                        // fact. Retaining it would let a stale constant flow
                        // through a divide-by-zero, unresolved load, or other
                        // non-evaluable operation, unlike SymbolicPropogator.
                        if (operation.output->space == "ram")
                            state.memory.erase(memory_invalidation_key(*operation.output));
                        else
                            state.values.erase(*operation.output);
                        ++unresolved_writes;
                        continue;
                    }
                    const auto normalized = truncate_value(*value, operation.output->size);
                    state.values[*operation.output] = normalized;
                    ++facts_attempted;
                    stable_facts += state.path_stable ? 1U : 0U;
                    unstable_facts += state.path_stable ? 0U : 1U;
                    facts_added += context.add_constant_fact(
                                       ConstantFact{address, *operation.output, normalized, state.path_stable, entry})
                                       ? 1U
                                       : 0U;
                }
            }
            for (const Address successor : block_it->second->successors) {
                ++successor_joins;
                auto target = incoming.find(successor);
                if (target == incoming.end()) {
                    incoming.emplace(successor, state);
                    worklist.push_back(successor);
                    continue;
                }
                FlowState joined = target->second;
                const bool paths_match = target->second.values == state.values &&
                                         target->second.stack_offsets == state.stack_offsets &&
                                         target->second.memory == state.memory;
                std::erase_if(joined.values, [&](const auto& item) {
                    const auto other = state.values.find(item.first);
                    return other == state.values.end() || other->second != item.second;
                });
                std::erase_if(joined.stack_offsets, [&](const auto& item) {
                    const auto other = state.stack_offsets.find(item.first);
                    return other == state.stack_offsets.end() || other->second != item.second;
                });
                std::erase_if(joined.memory, [&](const auto& item) {
                    const auto other = state.memory.find(item.first);
                    return other == state.memory.end() || other->second != item.second;
                });
                joined.path_stable = target->second.path_stable && state.path_stable && paths_match;
                if (joined.values != target->second.values || joined.stack_offsets != target->second.stack_offsets ||
                    joined.memory != target->second.memory || joined.path_stable != target->second.path_stable) {
                    ++changed_joins;
                    target->second = std::move(joined);
                    worklist.push_back(successor);
                }
            }
        }
        if (!worklist.empty() && iterations >= 4096U) {
            ++functions_at_iteration_limit;
        }
        if (cancelled) {
            break;
        }
    }
    span.attribute("recode.analyzer.function_count", static_cast<std::int64_t>(context.functions().size()));
    span.attribute("recode.analyzer.eligible_function_count", static_cast<std::int64_t>(eligible_functions));
    span.attribute("recode.analyzer.empty_function_count", static_cast<std::int64_t>(empty_functions));
    span.attribute("recode.analyzer.processed_function_count", static_cast<std::int64_t>(processed_functions));
    span.attribute("recode.analyzer.basic_block_count", static_cast<std::int64_t>(total_blocks));
    span.attribute("recode.analyzer.instructions_examined", static_cast<std::int64_t>(instructions_examined));
    span.attribute("recode.analyzer.progress_checkpoint_count", static_cast<std::int64_t>(progress_checkpoints));
    span.attribute("recode.analyzer.blocks_dequeued", static_cast<std::int64_t>(dequeued_blocks));
    span.attribute("recode.analyzer.pcode_operations_evaluated", static_cast<std::int64_t>(evaluated_operations));
    span.attribute("recode.analyzer.calls_skipped", static_cast<std::int64_t>(call_operations));
    span.attribute("recode.analyzer.call_other_operations", static_cast<std::int64_t>(call_other_operations));
    span.attribute("recode.analyzer.symbolic_stack_values", static_cast<std::int64_t>(symbolic_stack_values));
    span.attribute("recode.analyzer.stack_memory_loads", static_cast<std::int64_t>(stack_memory_loads));
    span.attribute("recode.analyzer.stack_memory_stores", static_cast<std::int64_t>(stack_memory_stores));
    span.attribute("recode.analyzer.computed_flow_targets", static_cast<std::int64_t>(computed_flow_targets));
    span.attribute("recode.analyzer.computed_flow_target_instructions_disassembled",
                   static_cast<std::int64_t>(computed_flow_targets_disassembled));
    span.attribute("recode.analyzer.successor_joins", static_cast<std::int64_t>(successor_joins));
    span.attribute("recode.analyzer.changed_joins", static_cast<std::int64_t>(changed_joins));
    span.attribute("recode.analyzer.facts_attempted", static_cast<std::int64_t>(facts_attempted));
    span.attribute("recode.analyzer.facts_added", static_cast<std::int64_t>(facts_added));
    span.attribute("recode.analyzer.path_stable_facts", static_cast<std::int64_t>(stable_facts));
    span.attribute("recode.analyzer.path_unstable_facts", static_cast<std::int64_t>(unstable_facts));
    span.attribute("recode.analyzer.unresolved_writes", static_cast<std::int64_t>(unresolved_writes));
    span.attribute("recode.analyzer.functions_at_iteration_limit",
                   static_cast<std::int64_t>(functions_at_iteration_limit));
    span.attribute("recode.analyzer.cancelled", cancelled);
    if (cancelled) {
        span.result("cancelled");
        telemetry::log(telemetry::Severity::warning, "analyzer", "Constant propagation was cancelled",
                       std::array{telemetry::Field{"recode.analyzer.processed_function_count",
                                                   static_cast<std::int64_t>(processed_functions)},
                                  telemetry::Field{"recode.analyzer.facts_added", static_cast<std::int64_t>(facts_added)}});
    } else if (functions_at_iteration_limit != 0U) {
        span.result("iteration_limit");
        telemetry::log(telemetry::Severity::warning, "analyzer", "Constant propagation reached its worklist limit",
                       std::array{telemetry::Field{"recode.analyzer.functions_at_iteration_limit",
                                                   static_cast<std::int64_t>(functions_at_iteration_limit)},
                                  telemetry::Field{"recode.analyzer.iteration_limit", std::int64_t{4096}}});
    } else {
        const auto outcome = facts_added != 0U ? "facts_added"
                               : computed_flow_targets != 0U ? "computed_flow_targets_resolved"
                                               : eligible_functions == 0U
                                                     ? (broad_rescan ? "no_eligible_functions" : "no_affected_functions")
                                                     : "no_match";
        span.result(outcome);
        telemetry::log(facts_added != 0U || computed_flow_targets != 0U ? telemetry::Severity::info
                                                                       : telemetry::Severity::debug,
                       "analyzer",
                       "Constant propagation completed",
                       std::array{telemetry::Field{"recode.analyzer.result", std::string{outcome}},
                                  telemetry::Field{"recode.analyzer.facts_added", static_cast<std::int64_t>(facts_added)},
                                   telemetry::Field{"recode.analyzer.call_other_operations",
                                                    static_cast<std::int64_t>(call_other_operations)},
                                   telemetry::Field{"recode.analyzer.symbolic_stack_values",
                                                    static_cast<std::int64_t>(symbolic_stack_values)},
                                   telemetry::Field{"recode.analyzer.computed_flow_targets",
                                                    static_cast<std::int64_t>(computed_flow_targets)},
                                  telemetry::Field{"recode.analyzer.unresolved_writes",
                                                   static_cast<std::int64_t>(unresolved_writes)}});
    }
}

} // namespace recode::analyzer
