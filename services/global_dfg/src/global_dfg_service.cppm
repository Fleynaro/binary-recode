// Module purpose: This module owns immutable function-local Low P-code graphs and mutable virtual call-target links.
// It supplies thread-safe demand-driven register, stack, memory, guard, slice, context, and discriminator queries
// while keeping late target discovery out of the canonical per-function DFG and CFG.
export module recode.service.global_dfg;

import std;
import recode.core.abi_calling_convention;
import recode.core.address;
import recode.core.address_space;
import recode.core.diagnostics;
import recode.core.function;
import recode.core.pcode;
import recode.core.pcode_opcode;
import recode.core.storage_location;
import recode.core.contracts.global_dfg;
import recode.runtime.telemetry;
import recode.service.global_dfg.builder;
import recode.service.global_dfg.snapshot_codec;

namespace recode::services::global_dfg::detail {

using recode::core::Address;
using recode::core::AddressSpaceId;
using recode::core::DiagnosticCode;
using recode::core::Error;
using recode::core::FunctionKey;
using recode::core::PcodeOpcode;
using recode::core::Result;
using recode::core::StorageLocation;
using namespace recode::core::contracts;
namespace telemetry = recode::runtime::telemetry;

/// Produces one project-local key for a function identity and its code entry.
/// @param function Stable function entity and entry address to encode.
/// @return Canonical key used by graph, target, and reverse-caller indexes.
[[nodiscard]] std::string function_key(const FunctionKey& function) {
    return function.entity.value() + "@" + function.entry.space.name() + ":" +
           std::to_string(function.entry.offset);
}

/// Produces an address-only lookup key for direct call targets without scanning installed functions.
/// @param space Code address-space name carried by the caller's machine snapshot.
/// @param offset Constant direct-target address bits from the raw Low P-code operand.
/// @return Stable composite key for the entry-address index.
[[nodiscard]] std::string function_entry_key(std::string_view space, std::uint64_t offset) {
    return std::string{space} + ":" + std::to_string(offset);
}

/// Caps externally supplied identity text before it becomes an indexed telemetry attribute.
/// @param value Profile or protocol identity from a portable service input.
/// @return The original bounded label, or its first 128 bytes when the provider supplied an oversized value.
[[nodiscard]] std::string bounded_telemetry_label(std::string_view value) {
    constexpr std::size_t maximum_label_bytes = 128U;
    return std::string{value.substr(0U, std::min(value.size(), maximum_label_bytes))};
}

/// Attaches bounded function and logical-operation identity to one public service span.
/// @param span Public query span that must be distinguishable inside a multi-function trace.
/// @param function Stable function key named by the client's query.
/// @return No value; identity text is capped before it reaches indexed telemetry attributes.
void annotate_query_identity(telemetry::Span& span, const FunctionKey& function) {
    auto identity = function_key(function);
    if (identity.size() > 256U)
        identity.resize(256U);
    span.attribute("recode.global_dfg.function_identity", identity);
    const auto operation_id = telemetry::current_operation_id();
    if (!operation_id.empty())
        span.attribute("recode.global_dfg.operation_id", operation_id.value());
}

/// Records bounded range-query totals on the public value-flow span.
/// @param span Active service boundary whose result must be correlated with its trace.
/// @param result Completed range traversal, including any explicit frontier.
/// @return No value; records aggregate counts rather than hot-loop events.
void annotate_value_flow_result(telemetry::Span& span, const GlobalDfgValueFlowResult& result) {
    std::size_t exact_count{};
    std::size_t computed_count{};
    std::size_t unresolved_count{};
    for (const auto& transition : result.transitions) {
        exact_count += transition.precision == GlobalDfgValueFlowPrecision::exact_mapping ? 1U : 0U;
        computed_count += transition.semantics == GlobalDfgValueFlowSemantics::computed_dependency ? 1U : 0U;
        unresolved_count += transition.precision == GlobalDfgValueFlowPrecision::unresolved ? 1U : 0U;
    }
    span.attribute("recode.global_dfg.value_flow.node_count", static_cast<std::int64_t>(result.nodes.size()));
    span.attribute("recode.global_dfg.value_flow.transition_count",
                   static_cast<std::int64_t>(result.transitions.size()));
    span.attribute("recode.global_dfg.value_flow.exact_transition_count",
                   static_cast<std::int64_t>(exact_count));
    span.attribute("recode.global_dfg.value_flow.computed_transition_count",
                   static_cast<std::int64_t>(computed_count));
    span.attribute("recode.global_dfg.value_flow.unresolved_transition_count",
                   static_cast<std::int64_t>(unresolved_count));
    span.attribute("recode.global_dfg.value_flow.visited_states",
                   static_cast<std::int64_t>(result.visited_states));
    span.attribute("recode.global_dfg.target_snapshot_version",
                   static_cast<std::int64_t>(result.target_snapshot_version));
    span.attribute("recode.global_dfg.incomplete_reason", result.incomplete_reason);
    span.attribute("recode.global_dfg.incomplete", result.incomplete);
    span.result(result.incomplete ? "partial" : "ok");
}

/// Emits one aggregate warning when value-flow must stop at an unsupported or bounded frontier.
/// @param direction Stable traversal direction used for the bounded log category.
/// @param result Partial result whose stable reason and cost explain why traversal stopped.
/// @return No value; records no Low P-code contents or unbounded witness payload.
void log_value_flow_frontier(std::string_view direction, const GlobalDfgValueFlowResult& result) {
    telemetry::log(telemetry::Severity::warning, "global_dfg", "Value-flow traversal stopped at a modeled frontier",
                   std::array{telemetry::Field{"recode.global_dfg.value_flow.direction", std::string{direction}},
                              telemetry::Field{"recode.global_dfg.value_flow.incomplete_reason",
                                               result.incomplete_reason},
                              telemetry::Field{"recode.global_dfg.value_flow.visited_states",
                                               static_cast<std::int64_t>(result.visited_states)},
                              telemetry::Field{"recode.global_dfg.value_flow.transition_count",
                                               static_cast<std::int64_t>(result.transitions.size())}});
}

/// Produces one exact storage key without merging adjacent or overlapping bit ranges.
/// @param storage Storage slice selected by a value or memory-state query.
/// @return Canonical local key used by effect and candidate indexes.
[[nodiscard]] std::string storage_key(const StorageLocation& storage) {
    return storage.space.name() + ":" + std::to_string(storage.offset) + ":" + std::to_string(storage.size);
}

/// Compares two storage ranges and reports any overlapping byte interval in the same address space.
/// @param first First address-space-qualified byte slice.
/// @param second Second address-space-qualified byte slice.
/// @return True when both intervals overlap; overflowed endpoints conservatively count as overlapping.
[[nodiscard]] bool storage_overlaps(const StorageLocation& first, const StorageLocation& second) {
    if (first.space != second.space)
        return false;
    const auto first_end = first.offset + first.size;
    const auto second_end = second.offset + second.size;
    if (first_end < first.offset || second_end < second.offset)
        return true;
    return first.offset < second_end && second.offset < first_end;
}

/// Checks whether one explicit machine-effect slice fully covers another without overflowing its endpoints.
/// @param covering Storage range claimed to remain preserved across a call boundary.
/// @param requested Storage range whose post-call value is being resolved.
/// @return True only when the same address space and every requested byte are included.
[[nodiscard]] bool storage_covers(const StorageLocation& covering, const StorageLocation& requested) {
    if (covering.space != requested.space || covering.offset > requested.offset)
        return false;
    const auto covering_end = covering.offset + covering.size;
    const auto requested_end = requested.offset + requested.size;
    return covering_end >= covering.offset && requested_end >= requested.offset && covering_end >= requested_end;
}

/// Checks whether one demanded entry storage can carry an argument under a complete ABI profile.
/// @param profile Resolved register classes and stack-placement facts for the target function.
/// @param location Requested target-entry value or stack slot.
/// @return True for a configured argument register or bytes within the incoming stack-argument area; unrelated spaces stay broad.
[[nodiscard]] bool convention_allows_argument(const recode::core::AbiCallingConventionProfile& profile,
                                              const GlobalDfgLocation& location) {
    if (location.memory_contents)
        return true;
    if (location.storage.space.name() == "register") {
        return std::ranges::any_of(profile.argument_register_slots, [&](const auto& slot) {
            return storage_covers(slot.storage, location.storage);
        });
    }
    if (location.storage.space.name() == "stack") {
        // A byte-slice query may start inside a wider stack argument, so alignment applies to argument placement,
        // not to every queried subrange. The profile's first-argument boundary still excludes return/shadow slots.
        return location.storage.offset >= profile.first_stack_argument_offset_from_entry_sp;
    }
    return true;
}

/// Checks whether one machine register is a declared function result or preserved ABI state.
/// @param profile Resolved return slots and callee-preserved register ranges for one candidate target.
/// @param storage Caller register range requested after the call.
/// @return Pair of return-slot and preserved-register classifications, both false for volatile non-results.
[[nodiscard]] std::pair<bool, bool> convention_register_effect(
    const recode::core::AbiCallingConventionProfile& profile, const StorageLocation& storage) {
    const bool is_return = std::ranges::any_of(profile.return_register_slots, [&](const auto& slot) {
        return storage_covers(slot.storage, storage);
    });
    const bool is_preserved = std::ranges::any_of(profile.callee_preserved_registers, [&](const auto& preserved) {
        return storage_covers(preserved, storage);
    });
    return {is_return, is_preserved};
}

/// Finds an operation by stable ID through the immutable graph's prebuilt position index.
/// @param graph Local graph snapshot owning the operation.
/// @param id Stable operation ID requested by a point, slice, or access query.
/// @return Indexed vector position, or `operations.end()` when the ID is absent or the index is invalid.
[[nodiscard]] std::vector<GlobalDfgOperation>::const_iterator find_operation(
    const GlobalDfgLocalGraph& graph, GlobalDfgId id) {
    const auto index = graph.operation_index.find(id);
    if (index == graph.operation_index.end() || index->second >= graph.operations.size())
        return graph.operations.end();
    const auto found = graph.operations.cbegin() + static_cast<std::ptrdiff_t>(index->second);
    return found->id == id ? found : graph.operations.end();
}

/// Finds an SSA value by stable ID through the immutable graph's prebuilt position index.
/// @param graph Local graph snapshot owning the value.
/// @param id Stable SSA value ID requested by a resolver or slice query.
/// @return Indexed vector position, or `values.end()` when the ID is absent or the index is invalid.
[[nodiscard]] std::vector<GlobalDfgValue>::const_iterator find_value(
    const GlobalDfgLocalGraph& graph, GlobalDfgId id) {
    const auto index = graph.value_index.find(id);
    if (index == graph.value_index.end() || index->second >= graph.values.size())
        return graph.values.end();
    const auto found = graph.values.cbegin() + static_cast<std::ptrdiff_t>(index->second);
    return found->id == id ? found : graph.values.end();
}

/// Renders one linked comparison operand using the exact SSA identity emitted by the CFG guard builder.
/// @param graph Immutable local graph owning the linked value.
/// @param value_id Stable SSA value ID consumed by the comparison.
/// @return Width-qualified storage for constants/entry values or definition-qualified storage for derived values.
[[nodiscard]] std::string guard_value_key(const GlobalDfgLocalGraph& graph, GlobalDfgId value_id) {
    const auto value = find_value(graph, value_id);
    if (value == graph.values.end())
        return "value:v" + std::to_string(value_id);
    if ((value->kind == GlobalDfgValueKind::constant || value->kind == GlobalDfgValueKind::local_entry) &&
        value->storage)
        return storage_key(*value->storage);
    if (value->storage)
        return "value:v" + std::to_string(value->id) + "[" + storage_key(*value->storage) + "]";
    return "value:v" + std::to_string(value->id);
}

/// Stores one equality or inequality against an object-relative field loaded by a local access.
struct GuardTagConstraint final {
    /// Signed byte offset of the discriminator load from its normalized object base.
    std::int64_t field_offset{};
    /// True for equality, false for inequality.
    bool equality{};
    /// Constant value compared with the loaded tag bits.
    std::uint64_t value{};
};

/// Finds constant tag constraints on loads from one exact object base in a rendered local guard.
/// @param graph Graph whose SSA load identities and memory base relations own the predicate text.
/// @param object_base Machine storage proven to represent the same object in this caller or callee.
/// @param guard Predicate text whose load-result comparisons are inspected.
/// @return Same-object constant equality/inequality facts; unsupported predicates remain unclassified.
[[nodiscard]] std::vector<GuardTagConstraint> guard_tag_constraints(
    const GlobalDfgLocalGraph& graph, const StorageLocation& object_base, std::string_view guard) {
    std::vector<GuardTagConstraint> constraints;
    // A fact inside a disjunction is not required on every path; this matcher has no Boolean solver to prove which
    // arm supplied the caller context, so retain Unknown instead of treating every disjunct as a conjunction.
    if (guard.find("||") != std::string_view::npos)
        return constraints;
    /// Parses a bounded decimal constant embedded in the stable guard rendering.
    /// @param digits Decimal characters following the `const:` marker.
    /// @return Unsigned tag bits, or no value when the text is malformed or overflows.
    const auto parse_decimal = [](std::string_view digits) -> std::optional<std::uint64_t> {
        if (digits.empty())
            return std::nullopt;
        std::uint64_t value = 0U;
        for (const auto character : digits) {
            if (character < '0' || character > '9')
                return std::nullopt;
            const auto digit = static_cast<std::uint64_t>(character - '0');
            if (value > (std::numeric_limits<std::uint64_t>::max() - digit) / 10U)
                return std::nullopt;
            value = value * 10U + digit;
        }
        return value;
    };
    /// Finds the close parenthesis that bounds one rendered negation without confusing nested comparisons.
    /// @param expression Rendered guard containing the opening parenthesis.
    /// @param open Index of the opening parenthesis after a `!` token.
    /// @return Matching close index, or no value when the expression is malformed.
    const auto matching_parenthesis = [](std::string_view expression,
                                         std::size_t open) -> std::optional<std::size_t> {
        if (open >= expression.size() || expression[open] != '(')
            return std::nullopt;
        std::size_t depth = 0U;
        for (std::size_t index = open; index < expression.size(); ++index) {
            if (expression[index] == '(')
                ++depth;
            else if (expression[index] == ')') {
                if (depth == 0U)
                    return std::nullopt;
                --depth;
                if (depth == 0U)
                    return index;
            }
        }
        return std::nullopt;
    };
    for (const auto& access : graph.memory_accesses) {
        if (access.is_write || access.normalized_base != object_base || !access.normalized_offset ||
            !access.content_value)
            continue;
        const auto value = find_value(graph, *access.content_value);
        if (value == graph.values.end() || !value->storage)
            continue;
        const auto value_key = guard_value_key(graph, value->id);
        for (const auto& [relation, equality] :
             std::array{std::pair<std::string_view, bool>{" == const:", true},
                        std::pair<std::string_view, bool>{" != const:", false}}) {
            const auto marker = value_key + std::string{relation};
            auto position = guard.find(marker);
            while (position != std::string_view::npos) {
                const auto digits_start = position + marker.size();
                const auto digits_end = guard.find(':', digits_start);
                if (digits_end != std::string_view::npos) {
                    const auto constant = parse_decimal(guard.substr(digits_start, digits_end - digits_start));
                    if (constant) {
                        const auto size_end = guard.find_first_not_of("0123456789", digits_end + 1U);
                        const auto comparison_end = size_end == std::string_view::npos ? guard.size() : size_end;
                        bool classifiable = true;
                        std::size_t negation_count = 0U;
                        for (auto wrapper = guard.find("!("); wrapper != std::string_view::npos && wrapper < position;
                             wrapper = guard.find("!(", wrapper + 2U)) {
                            const auto closing = matching_parenthesis(guard, wrapper + 1U);
                            if (!closing || position >= *closing || comparison_end > *closing)
                                continue;
                            const auto body = guard.substr(wrapper + 2U, *closing - wrapper - 2U);
                            // Negating a conjunction or disjunction cannot be distributed into independent
                            // tag facts without a Boolean solver, so retain Unknown for every atom it contains.
                            if (body.find("&&") != std::string_view::npos ||
                                body.find("||") != std::string_view::npos) {
                                classifiable = false;
                                break;
                            }
                            ++negation_count;
                        }
                        if (classifiable) {
                            const bool negated = negation_count % 2U != 0U;
                            constraints.push_back(
                                GuardTagConstraint{*access.normalized_offset, equality != negated, *constant});
                        }
                    }
                }
                position = guard.find(marker, digits_start);
            }
        }
    }
    return constraints;
}

/// Compares local and caller tag predicates after both loads have been tied to the same object argument.
/// @param local_graph Graph containing the local access and its private object-relative tag loads.
/// @param local_base Object storage used by the callee access.
/// @param local_guard Local CFG predicate attached to that access.
/// @param caller_graph Graph containing the call-site path condition.
/// @param caller_base Caller storage obtained by mapping the callee object through this call.
/// @param caller_guard Caller-side path predicate accumulated along the context chain.
/// @param caller_complete True when all accumulated caller guard paths are modeled.
/// @return Incompatible only for a definite same-field contradiction; absent or incomplete facts remain Unknown.
[[nodiscard]] GlobalDfgContextCompatibility compare_context_guards(
    const GlobalDfgLocalGraph& local_graph, const StorageLocation& local_base,
    const GlobalDfgGuardResult& local_guard, const GlobalDfgLocalGraph& caller_graph,
    const StorageLocation& caller_base, std::string_view caller_guard, bool caller_complete) {
    if (!local_guard.complete || !caller_complete || local_guard.expression.starts_with("unknown") ||
        caller_guard.starts_with("unknown"))
        return GlobalDfgContextCompatibility::unknown;
    const auto local_constraints = guard_tag_constraints(local_graph, local_base, local_guard.expression);
    const auto caller_constraints = guard_tag_constraints(caller_graph, caller_base, caller_guard);
    bool saw_shared_field = false;
    for (const auto& local : local_constraints) {
        for (const auto& caller : caller_constraints) {
            if (local.field_offset != caller.field_offset)
                continue;
            saw_shared_field = true;
            if ((local.equality && caller.equality && local.value != caller.value) ||
                (local.equality && !caller.equality && local.value == caller.value) ||
                (!local.equality && caller.equality && local.value == caller.value))
                return GlobalDfgContextCompatibility::incompatible;
        }
    }
    return saw_shared_field ? GlobalDfgContextCompatibility::compatible
                            : GlobalDfgContextCompatibility::unknown;
}

/// Finds a memory access by stable ID through the immutable graph's prebuilt position index.
/// @param graph Local graph snapshot owning the access.
/// @param id Stable access ID requested by a memory resolver or slice query.
/// @return Indexed vector position, or `memory_accesses.end()` when absent or invalid.
[[nodiscard]] std::vector<GlobalDfgMemoryAccess>::const_iterator find_memory_access(
    const GlobalDfgLocalGraph& graph, GlobalDfgId id) {
    const auto index = graph.memory_access_index.find(id);
    if (index == graph.memory_access_index.end() || index->second >= graph.memory_accesses.size())
        return graph.memory_accesses.end();
    const auto found = graph.memory_accesses.cbegin() + static_cast<std::ptrdiff_t>(index->second);
    return found->id == id ? found : graph.memory_accesses.end();
}

/// Combines local input facts for every tracked slice that overlaps a requested machine-storage range.
/// @param graph Immutable graph carrying deterministic per-storage local input summaries.
/// @param requested Caller-selected register or stack storage range, which may be narrower or wider than a fixture.
/// @return Must if an overlapping slice is consumed on every path, May if consumption is possible, Unknown if only
///         incomplete evidence overlaps, and ProvenNo when complete summaries contain no overlapping consumer.
[[nodiscard]] GlobalDfgProofState local_input_state(const GlobalDfgLocalGraph& graph,
                                                    const StorageLocation& requested) {
    const auto exact = std::ranges::find(graph.input_summaries, requested, &GlobalDfgInputSummary::storage);
    if (exact != graph.input_summaries.end())
        return exact->state;

    bool saw_may = false;
    bool saw_unknown = false;
    bool saw_byte_slice = false;
    for (const auto& summary : graph.input_summaries) {
        if (summary.storage.size != 1U || !storage_overlaps(summary.storage, requested))
            continue;
        saw_byte_slice = true;
        if (summary.state == GlobalDfgProofState::must)
            return GlobalDfgProofState::must;
        saw_may = saw_may || summary.state == GlobalDfgProofState::may;
        saw_unknown = saw_unknown || summary.state == GlobalDfgProofState::unknown;
    }
    if (!saw_byte_slice) {
        // Oversized or overflowed varnodes intentionally keep one Unknown range instead of expanding byte-by-byte.
        for (const auto& summary : graph.input_summaries) {
            if (!storage_overlaps(summary.storage, requested))
                continue;
            saw_unknown = saw_unknown || summary.state == GlobalDfgProofState::unknown;
        }
    }
    if (saw_may)
        return GlobalDfgProofState::may;
    if (saw_unknown || graph.cfg_incomplete)
        return GlobalDfgProofState::unknown;
    return GlobalDfgProofState::proven_no;
}

/// Interprets one Low P-code constant as a signed byte-width bit vector for stack arithmetic.
/// @param value Value node that must be a constant with a known width from one to eight bytes.
/// @return Sign-extended value, or no result when the node cannot be interpreted safely.
[[nodiscard]] std::optional<std::int64_t> signed_constant(const GlobalDfgValue& value) {
    if (value.kind != GlobalDfgValueKind::constant || !value.constant_value || !value.storage ||
        value.storage->size == 0U || value.storage->size > sizeof(std::uint64_t))
        return std::nullopt;
    const auto width = value.storage->size * 8U;
    auto bits = *value.constant_value;
    if (width < 64U) {
        const auto mask = (std::uint64_t{1U} << width) - 1U;
        bits &= mask;
        const auto sign_bit = std::uint64_t{1U} << (width - 1U);
        if ((bits & sign_bit) != 0U)
            bits |= ~mask;
    }
    return std::bit_cast<std::int64_t>(bits);
}

/// Adds signed frame offsets without wrapping the ABI-relative stack coordinate.
/// @param first Existing displacement from the function-entry stack pointer.
/// @param second Signed displacement introduced by one Low P-code arithmetic operation.
/// @return Exact sum, or no result when signed overflow would make the frame address ambiguous.
[[nodiscard]] std::optional<std::int64_t> checked_stack_add(std::int64_t first, std::int64_t second) {
    if ((second > 0 && first > std::numeric_limits<std::int64_t>::max() - second) ||
        (second < 0 && first < std::numeric_limits<std::int64_t>::min() - second))
        return std::nullopt;
    return first + second;
}

/// Subtracts signed frame offsets without wrapping the ABI-relative stack coordinate.
/// @param first Existing displacement from the function-entry stack pointer.
/// @param second Signed displacement removed by one Low P-code arithmetic operation.
/// @return Exact difference, or no result when signed overflow would make the frame address ambiguous.
[[nodiscard]] std::optional<std::int64_t> checked_stack_subtract(std::int64_t first, std::int64_t second) {
    if ((second < 0 && first > std::numeric_limits<std::int64_t>::max() + second) ||
        (second > 0 && first < std::numeric_limits<std::int64_t>::min() + second))
        return std::nullopt;
    return first - second;
}

/// Converts a direct constant-address memory access into an overflow-checked absolute byte interval.
/// @param access Local LOAD or STORE carrying a normalized memory address and access width.
/// @return Half-open absolute address range, or no range for symbolic pointers, missing spaces, or overflow.
[[nodiscard]] std::optional<std::pair<std::uint64_t, std::uint64_t>> absolute_memory_interval(
    const GlobalDfgMemoryAccess& access) {
    if (!access.memory_space || !access.normalized_base || !access.normalized_offset ||
        access.normalized_base->space.name() != "const" || access.size_bytes == 0U)
        return std::nullopt;

    auto start = access.normalized_base->offset;
    const auto displacement = *access.normalized_offset;
    if (displacement >= 0) {
        const auto delta = static_cast<std::uint64_t>(displacement);
        if (start > std::numeric_limits<std::uint64_t>::max() - delta)
            return std::nullopt;
        start += delta;
    } else {
        // Avoid negating INT64_MIN directly while converting a signed displacement to its magnitude.
        const auto delta = static_cast<std::uint64_t>(-(displacement + 1)) + 1U;
        if (start < delta)
            return std::nullopt;
        start -= delta;
    }
    if (start > std::numeric_limits<std::uint64_t>::max() - access.size_bytes)
        return std::nullopt;
    return std::pair{start, start + access.size_bytes};
}

/// Finds CFG blocks reachable from a function entry when excluding absent paths is sound.
/// @param graph Immutable local graph whose absolute memory accesses may enter the program-wide interval index.
/// @return Known reachable block IDs, or no value when incomplete CFG facts require retaining all blocks.
[[nodiscard]] std::optional<std::unordered_set<GlobalDfgId>> reachable_blocks_for_global_memory(
    const GlobalDfgLocalGraph& graph) {
    if (graph.cfg_incomplete)
        return std::nullopt;

    const auto entry_block = std::ranges::find_if(graph.blocks, [&](const GlobalDfgBlock& block) {
        return std::ranges::any_of(block.instructions, [&](const Address& instruction) {
            return instruction.space.name() == graph.function.entry.space.name() &&
                   instruction.offset == graph.function.entry.offset;
        });
    });
    if (entry_block == graph.blocks.end())
        return std::nullopt;

    std::unordered_map<GlobalDfgId, std::vector<GlobalDfgId>> outgoing_blocks;
    for (const auto& edge : graph.cfg_edges) {
        if (edge.destination)
            outgoing_blocks[edge.source].push_back(*edge.destination);
    }

    std::unordered_set<GlobalDfgId> reachable{entry_block->id};
    std::vector<GlobalDfgId> pending{entry_block->id};
    for (std::size_t cursor = 0U; cursor < pending.size(); ++cursor) {
        const auto outgoing = outgoing_blocks.find(pending[cursor]);
        if (outgoing == outgoing_blocks.end())
            continue;
        for (const auto successor : outgoing->second) {
            // A cycle is ordinary CFG structure; enqueue each block once so indexing remains linear in the graph.
            if (reachable.insert(successor).second)
                pending.push_back(successor);
        }
    }
    return reachable;
}

/// Checks whether two normalized memory accesses must be disjoint or may address overlapping bytes.
/// @param first First access retaining its address-space, symbolic base, offset, and width.
/// @param second Second access compared against the first.
/// @return False only when the memory spaces differ or one exact common-base interval is disjoint.
[[nodiscard]] bool memory_accesses_may_alias(const GlobalDfgMemoryAccess& first,
                                             const GlobalDfgMemoryAccess& second) {
    if (first.memory_space && second.memory_space && first.memory_space != second.memory_space)
        return false;
    if (first.normalized_base && second.normalized_base && first.normalized_offset &&
        second.normalized_offset && first.normalized_base->space.name() == "const" &&
        second.normalized_base->space.name() == "const" && first.size_bytes != 0U &&
        second.size_bytes != 0U) {
        // Constant-space bases denote absolute addresses here; checked signed coordinates keep overflow a may-alias.
        const auto absolute_start = [](const StorageLocation& base, std::int64_t displacement)
            -> std::optional<std::int64_t> {
            if (base.offset > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))
                return std::nullopt;
            const auto signed_base = static_cast<std::int64_t>(base.offset);
            if ((displacement > 0 &&
                 signed_base > std::numeric_limits<std::int64_t>::max() - displacement) ||
                (displacement < 0 &&
                 signed_base < std::numeric_limits<std::int64_t>::min() - displacement))
                return std::nullopt;
            return signed_base + displacement;
        };
        const auto first_start = absolute_start(*first.normalized_base, *first.normalized_offset);
        const auto second_start = absolute_start(*second.normalized_base, *second.normalized_offset);
        if (!first_start || !second_start ||
            *first_start > std::numeric_limits<std::int64_t>::max() - first.size_bytes ||
            *second_start > std::numeric_limits<std::int64_t>::max() - second.size_bytes)
            return true;
        return *first_start < *second_start + second.size_bytes &&
               *second_start < *first_start + first.size_bytes;
    }
    if (!first.normalized_base || !second.normalized_base ||
        *first.normalized_base != *second.normalized_base || !first.normalized_offset ||
        !second.normalized_offset || first.size_bytes == 0U || second.size_bytes == 0U)
        return true;
    const auto max_offset = std::numeric_limits<std::int64_t>::max();
    if (*first.normalized_offset > max_offset - first.size_bytes ||
        *second.normalized_offset > max_offset - second.size_bytes)
        return true;
    const auto first_end = *first.normalized_offset + first.size_bytes;
    const auto second_end = *second.normalized_offset + second.size_bytes;
    return *first.normalized_offset < second_end && *second.normalized_offset < first_end;
}

/// Detects writes or opaque calls that may change a tag read before a later call boundary.
/// @param graph Caller snapshot containing both the tag access and the selected call.
/// @param tag_access Memory read whose historical comparison guarded the call.
/// @param call_operation Operation ID at which the guarded call reads its arguments.
/// @return True when an intervening call or may-alias STORE could invalidate the observed tag value.
[[nodiscard]] bool memory_observation_may_be_stale(const GlobalDfgLocalGraph& graph,
                                                    const GlobalDfgMemoryAccess& tag_access,
                                                    GlobalDfgId call_operation) {
    if (tag_access.operation >= call_operation)
        return true;
    if (std::ranges::any_of(graph.call_boundaries, [&](const GlobalDfgCallBoundary& boundary) {
            return boundary.operation > tag_access.operation && boundary.operation < call_operation;
        }))
        return true;
    // A tag observation is about the object selected by its base expression. Reassigning that base register
    // changes the object identity even when no memory write touches the tag bytes.
    if (tag_access.normalized_base &&
        std::ranges::any_of(graph.operations, [&](const GlobalDfgOperation& operation) {
            return operation.id > tag_access.operation && operation.id < call_operation &&
                   operation.low_pcode.output &&
                   storage_overlaps(*operation.low_pcode.output, *tag_access.normalized_base);
        }))
        return true;
    return std::ranges::any_of(graph.memory_accesses, [&](const GlobalDfgMemoryAccess& write) {
        return write.is_write && write.operation > tag_access.operation && write.operation < call_operation &&
               memory_accesses_may_alias(tag_access, write);
    });
}

/// Detects callee-side changes that can invalidate caller tag evidence before a selected field read.
/// @param tag_access Caller memory read whose value controls the call path.
/// @param callee Callee graph that owns the contextual field access.
/// @param field_access Memory access whose object base and operation bound the check.
/// @return True when a callee base rewrite, memory write, or opaque call may invalidate the earlier observation.
[[nodiscard]] bool contextual_memory_observation_may_be_stale(const GlobalDfgMemoryAccess& tag_access,
                                                               const GlobalDfgLocalGraph& callee,
                                                               const GlobalDfgMemoryAccess& field_access) {
    if (!field_access.normalized_base)
        return true;
    if (std::ranges::any_of(callee.operations, [&](const GlobalDfgOperation& operation) {
            return operation.id < field_access.operation && operation.low_pcode.output &&
                   storage_overlaps(*operation.low_pcode.output, *field_access.normalized_base);
        }))
        return true;
    if (std::ranges::any_of(callee.call_boundaries, [&](const GlobalDfgCallBoundary& boundary) {
            return boundary.operation < field_access.operation;
        }))
        return true;
    for (const auto& write : callee.memory_accesses) {
        if (write.is_write && write.operation < field_access.operation &&
            memory_accesses_may_alias(tag_access, write))
            return true;
    }
    return false;
}

/// Names the candidate callee set and residual uncertainty for one call-site revision.
struct CallTargetSet final {
    /// Candidate functions retained even when the list is known to be incomplete.
    std::vector<FunctionKey> candidates;
    /// Candidate entry addresses whose function identities are resolved by the current service index.
    std::vector<Address> candidate_entries;
    /// True while a target or effect alternative remains outside the listed candidates.
    bool residual_unknown{true};
    /// Revision incremented whenever candidate membership or completeness changes.
    std::uint64_t version{};
    /// Last accepted ordered producer sequence; absent rows retain legacy unordered update semantics.
    std::optional<std::uint64_t> source_change_sequence;
};

/// Locates one immutable caller graph and the call boundary stored inside it.
struct LocatedCall final {
    /// Owning graph retained through the current shared-lock scope.
    std::shared_ptr<const GlobalDfgLocalGraph> graph;
    /// Boundary record owned by graph.
    const GlobalDfgCallBoundary* boundary{};
};

/// Represents one predecessor state while resolving a local program point.
struct LocalQueryPoint final {
    /// Block whose terminal or interior machine state is examined.
    GlobalDfgId block{};
    /// Exclusive local operation ordinal for the reverse reaching-definition walk.
    std::size_t operation_count{};
    /// Guard accumulated while traversing exact CFG predecessor edges.
    std::string guard{"true"};
    /// Number of interprocedural effect boundaries expanded on this path.
    std::size_t call_depth{};
};

/// Provides isolated local graphs, versioned call links, and bounded global query operations.
class GlobalDataFlowService final : public IGlobalDataFlowService {
public:
    /// Constructs an empty project-scoped service with an optional ABI default for otherwise unannotated functions.
    /// @param options Global defaults applied only when an individual function does not provide an override.
    explicit GlobalDataFlowService(GlobalDfgServiceOptions options = {}) : options_(std::move(options)) {}

    /// Builds and publishes one immutable local graph from the supplied Low P-code snapshot.
    /// @param input Function metadata, decoded instruction flow, and raw Low P-code machine facts.
    /// @return Immutable graph handle or a typed input/build diagnostic.
    [[nodiscard]] Result<std::shared_ptr<const GlobalDfgLocalGraph>>
    build_function(const GlobalDfgFunctionInput& input) override {
        std::unique_lock publication_lock{publication_mutex_};
        telemetry::Span span{"global_dfg.service.build_function", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        const auto graph_version = reserve_graph_version(input.body_revision);
        auto revision_input = input;
        revision_input.body_revision = graph_version;
        // Resolve the service default once per immutable function revision so later target queries never depend on
        // mutable process configuration and a per-function profile remains an explicit override.
        if (!revision_input.calling_convention_profile)
            revision_input.calling_convention_profile = options_.default_calling_convention_profile;
        auto built = build_global_dfg_local_graph(revision_input);
        if (!built) {
            span.fail(built.error(), "local_graph_build");
            telemetry::log_diagnostic(telemetry::Severity::warning, "global_dfg", "local_graph_build", built.error());
            return std::unexpected(built.error());
        }
        auto graph = std::make_shared<const GlobalDfgLocalGraph>(std::move(*built));
        std::size_t invalidated_target_set_count = 0U;
        {
            std::unique_lock lock{mutex_};
            // A stable call-site ID can survive a body rebuild even when its CALL target or effect changed. Target
            // overlays describe the old machine snapshot, so retire them before exposing the replacement graph.
            invalidated_target_set_count = invalidate_replaced_target_sets_locked(function_key(graph->function));
            functions_.insert_or_assign(function_key(graph->function), graph);
            source_inputs_.insert_or_assign(function_key(graph->function), revision_input);
            discard_orphaned_target_sets_locked();
            rebuild_reverse_callers_locked();
            ++target_snapshot_version_;
        }
        span.attribute("recode.global_dfg.graph_version", static_cast<std::int64_t>(graph->graph_version));
        span.attribute("recode.global_dfg.function_operation_count",
                       static_cast<std::int64_t>(graph->operations.size()));
        span.attribute("recode.global_dfg.function_call_count",
                       static_cast<std::int64_t>(graph->call_boundaries.size()));
        span.attribute("recode.global_dfg.invalidated_call_target_set_count",
                       static_cast<std::int64_t>(invalidated_target_set_count));
        span.attribute("recode.global_dfg.calling_convention_profile",
                       graph->calling_convention_profile
                           ? bounded_telemetry_label(graph->calling_convention_profile->id)
                           : "none");
        span.result("ok");
        telemetry::log(telemetry::Severity::info, "global_dfg", "Function-local graph published",
                       std::array{telemetry::Field{"recode.global_dfg.graph_version",
                                                   static_cast<std::int64_t>(graph->graph_version)},
                                  telemetry::Field{"recode.global_dfg.operation_count",
                                                   static_cast<std::int64_t>(graph->operations.size())},
                                  telemetry::Field{"recode.global_dfg.call_count",
                                                   static_cast<std::int64_t>(graph->call_boundaries.size())},
                                  telemetry::Field{"recode.global_dfg.invalidated_call_target_set_count",
                                                   static_cast<std::int64_t>(invalidated_target_set_count)},
                                  telemetry::Field{"recode.global_dfg.calling_convention_profile",
                                                   graph->calling_convention_profile
                                                       ? bounded_telemetry_label(graph->calling_convention_profile->id)
                                                       : "none"}});
        return graph;
    }

    /// Removes one graph and its call links from the project-local service index.
    /// @param function Stable identity of the local graph to remove.
    /// @return Success when the graph existed and its links were removed.
    /// @errors Returns resource_unavailable when no graph with this exact identity is installed.
    [[nodiscard]] Result<void> remove_function(const FunctionKey& function) override {
        std::unique_lock publication_lock{publication_mutex_};
        telemetry::Span span{"global_dfg.service.remove_function", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        std::unique_lock lock{mutex_};
        const auto erased = functions_.erase(function_key(function));
        if (erased == 0U) {
            auto error = Error::make(DiagnosticCode::resource_unavailable,
                                     "Global DFG function graph is not installed",
                                     "Build the exact function revision before removing it.");
            span.fail(error, "remove_function");
            return std::unexpected(std::move(error));
        }
        source_inputs_.erase(function_key(function));
        discard_orphaned_target_sets_locked();
        rebuild_reverse_callers_locked();
        ++target_snapshot_version_;
        span.result("ok");
        return {};
    }

    /// Returns one immutable local graph by stable function identity.
    /// @param function Stable identity of the graph to find.
    /// @return Immutable graph handle or a typed missing-resource diagnostic.
    [[nodiscard]] Result<std::shared_ptr<const GlobalDfgLocalGraph>>
    get_local_graph(const FunctionKey& function,
                    std::optional<std::uint64_t> expected_graph_version = {}) const override {
        telemetry::Span span{"global_dfg.service.get_local_graph", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        annotate_query_identity(span, function);
        std::shared_lock lock{mutex_};
        const auto found = functions_.find(function_key(function));
        if (found == functions_.end()) {
            auto error = Error::make(DiagnosticCode::resource_unavailable,
                                     "Global DFG function graph is not installed",
                                     "Build the function from its Low P-code snapshot before querying it.");
            span.fail(error, "get_local_graph");
            return std::unexpected(std::move(error));
        }
        if (expected_graph_version && *expected_graph_version != found->second->graph_version) {
            auto error = stale_revision_error("graph", *expected_graph_version, found->second->graph_version);
            span.fail(error, "get_local_graph");
            return std::unexpected(std::move(error));
        }
        span.attribute("recode.global_dfg.graph_version", static_cast<std::int64_t>(found->second->graph_version));
        span.result("ok");
        return found->second;
    }

    /// Copies immutable graph handles and their shared mutation revision for automatic semantic scans.
    /// @return Deterministic graph inventory whose members were all current at target_snapshot_version.
    [[nodiscard]] GlobalDfgFunctionInventorySnapshot get_function_inventory_snapshot() const override {
        telemetry::Span span{"global_dfg.service.function_inventory_snapshot", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        std::shared_lock lock{mutex_};
        GlobalDfgFunctionInventorySnapshot snapshot;
        snapshot.target_snapshot_version = target_snapshot_version_;
        snapshot.functions.reserve(functions_.size());
        for (const auto& [key, graph] : functions_) {
            static_cast<void>(key);
            snapshot.functions.push_back(graph);
        }
        std::ranges::sort(snapshot.functions, [](const auto& left, const auto& right) {
            if (left->function.entry != right->function.entry)
                return left->function.entry < right->function.entry;
            return left->function.entity.value() < right->function.entity.value();
        });
        span.attribute("recode.global_dfg.function_count", static_cast<std::int64_t>(snapshot.functions.size()));
        span.attribute("recode.global_dfg.target_snapshot_version",
                       static_cast<std::int64_t>(snapshot.target_snapshot_version));
        span.result("ok");
        return snapshot;
    }

    /// Publishes a candidate set for one call without rebuilding its owning local graph.
    /// @param call_site Stable call-boundary identity returned by the local graph.
    /// @param candidates Candidate target functions, retained as one coherent target-set revision.
    /// @param residual_unknown_target True unless the supplied target set is proven exhaustive.
    /// @param source_change_sequence Optional producer sequence that rejects delayed updates and makes exact replay a no-op.
    /// @return New call-specific target-set revision, or the current revision for an idempotent replay.
    /// @errors Returns resource_unavailable when the call site is not installed, or conflict for stale or reused
    ///         sequences with different target facts.
    [[nodiscard]] Result<std::uint64_t>
    update_call_targets(std::string_view call_site, std::vector<FunctionKey> candidates,
                        bool residual_unknown_target,
                        std::optional<std::uint64_t> source_change_sequence = {}) override {
        std::unique_lock publication_lock{publication_mutex_};
        telemetry::Span span{"global_dfg.service.update_call_targets", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        std::unique_lock lock{mutex_};
        const auto owner = call_site_owners_.find(std::string{call_site});
        if (owner == call_site_owners_.end()) {
            auto error = Error::make(DiagnosticCode::resource_unavailable,
                                     "Global DFG call boundary is not installed",
                                     "Use a call-site ID from a currently installed local function graph.");
            span.fail(error, "update_call_targets");
            return std::unexpected(std::move(error));
        }
        std::set<std::string> unique_keys;
        std::vector<FunctionKey> unique_candidates;
        for (auto& candidate : candidates) {
            const auto key = function_key(candidate);
            if (unique_keys.insert(key).second)
                unique_candidates.push_back(std::move(candidate));
        }
        const auto sequence_check = inspect_target_sequence_locked(
            call_site, unique_candidates, {}, residual_unknown_target, source_change_sequence);
        if (!sequence_check) {
            span.attribute("recode.global_dfg.source_sequence_action", "rejected");
            span.fail(sequence_check.error(), "producer_sequence_validation");
            telemetry::log_diagnostic(telemetry::Severity::warning, "global_dfg",
                                      "call_target_sequence_validation", sequence_check.error());
            return std::unexpected(sequence_check.error());
        }
        // A no-op keeps semantic consumers valid because target membership and completeness did not change.
        if (sequence_check->has_value()) {
            span.attribute("recode.global_dfg.source_sequence_action",
                           "idempotent_or_content_unchanged");
            span.attribute("recode.global_dfg.target_set_version",
                           static_cast<std::int64_t>(sequence_check->value()));
            span.result("unchanged");
            telemetry::log(telemetry::Severity::info, "global_dfg",
                           "Call target producer replay left the published target row unchanged",
                           std::array{telemetry::Field{"recode.global_dfg.source_sequence_action",
                                                       "idempotent_or_content_unchanged"},
                                      telemetry::Field{"recode.global_dfg.target_set_version",
                                                      static_cast<std::int64_t>(sequence_check->value())}});
            return sequence_check->value();
        }
        const auto [target_set_version, reverse_link_delta] = publish_call_target_set_locked(
            call_site, std::move(unique_candidates), {}, residual_unknown_target, source_change_sequence);
        span.attribute("recode.global_dfg.source_sequence_action",
                       source_change_sequence ? "published" : "unordered_override");
        span.attribute("recode.global_dfg.candidate_count",
                       static_cast<std::int64_t>(unique_keys.size()));
        span.attribute("recode.global_dfg.residual_unknown_target", residual_unknown_target);
        span.attribute("recode.global_dfg.target_set_version", static_cast<std::int64_t>(target_set_version));
        span.attribute("recode.global_dfg.reverse_call_link_delta",
                       static_cast<std::int64_t>(reverse_link_delta));
        span.event("global_dfg.call_targets_published");
        span.result("ok");
        telemetry::log(telemetry::Severity::info, "global_dfg", "Call target relation was published",
                       std::array{telemetry::Field{"recode.global_dfg.candidate_count",
                                                   static_cast<std::int64_t>(unique_keys.size())},
                                  telemetry::Field{"recode.global_dfg.residual_unknown_target",
                                                   residual_unknown_target},
                                  telemetry::Field{"recode.global_dfg.target_set_version",
                                                   static_cast<std::int64_t>(target_set_version)},
                                  telemetry::Field{"recode.global_dfg.reverse_call_link_delta",
                                                   static_cast<std::int64_t>(reverse_link_delta)}});
        return target_set_version;
    }

    /// Publishes function entry addresses for a transfer identified by its owning function and machine address.
    /// The address list remains authoritative while function bodies are added or rebuilt in the service.
    /// @param caller Function whose installed local graph contains the transfer instruction.
    /// @param call_instruction Exact instruction address owning the CALL, CALLIND, or tail JMP.
    /// @param candidate_entries Possible target function entry addresses supplied by external analysis.
    /// @param residual_unknown_target True while an unlisted target or effect remains possible.
    /// @param source_change_sequence Optional ordered producer token used to reject delayed address-target updates.
    /// @return Monotonic target-set revision after reverse caller links have been refreshed, or the unchanged current
    ///         revision when this is an idempotent replay.
    /// @errors Returns a typed diagnostic when the caller or transfer is unavailable, when transfer identity is
    ///         ambiguous, or when the producer sequence is stale or conflicts with an accepted payload.
    [[nodiscard]] Result<std::uint64_t> update_call_targets_at(
        const FunctionKey& caller, const Address& call_instruction, std::vector<Address> candidate_entries,
        bool residual_unknown_target, std::optional<std::uint64_t> source_change_sequence = {}) override {
        std::unique_lock publication_lock{publication_mutex_};
        telemetry::Span span{"global_dfg.service.update_call_targets_at", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        annotate_query_identity(span, caller);
        std::unique_lock lock{mutex_};
        const auto graph = functions_.find(function_key(caller));
        if (graph == functions_.end()) {
            auto error = Error::make(DiagnosticCode::resource_unavailable,
                                     "Global DFG caller graph is not installed",
                                     "Build the caller from its Low P-code snapshot before attaching external targets.");
            span.fail(error, "update_call_targets_at");
            return std::unexpected(std::move(error));
        }

        const GlobalDfgCallBoundary* matching_boundary = nullptr;
        for (const auto& boundary : graph->second->call_boundaries) {
            const auto operation = find_operation(*graph->second, boundary.operation);
            if (operation == graph->second->operations.end() || operation->instruction_address != call_instruction)
                continue;
            if (matching_boundary) {
                auto error = Error::make(DiagnosticCode::invalid_argument,
                                         "More than one Global DFG transfer matches the instruction address",
                                         "Use a decoded instruction containing only one call-shaped P-code operation.");
                span.fail(error, "update_call_targets_at_ambiguous_site");
                return std::unexpected(std::move(error));
            }
            matching_boundary = &boundary;
        }
        if (!matching_boundary) {
            auto error = Error::make(DiagnosticCode::resource_unavailable,
                                     "Global DFG transfer is not installed at the requested instruction",
                                     "Use the address of a CALL, CALLIND, or modeled tail JMP in the caller graph.");
            span.fail(error, "update_call_targets_at_missing_site");
            return std::unexpected(std::move(error));
        }

        std::set<std::string> unique_entry_keys;
        std::vector<Address> unique_entries;
        unique_entries.reserve(candidate_entries.size());
        for (auto& entry : candidate_entries) {
            const auto key = function_entry_key(entry.space.name(), entry.offset);
            if (unique_entry_keys.insert(key).second)
                unique_entries.push_back(std::move(entry));
        }
        std::ranges::sort(unique_entries);
        const auto sequence_check = inspect_target_sequence_locked(
            matching_boundary->id, {}, unique_entries, residual_unknown_target, source_change_sequence);
        if (!sequence_check) {
            span.attribute("recode.global_dfg.source_sequence_action", "rejected");
            span.fail(sequence_check.error(), "producer_sequence_validation");
            telemetry::log_diagnostic(telemetry::Severity::warning, "global_dfg",
                                      "call_target_sequence_validation", sequence_check.error());
            return std::unexpected(sequence_check.error());
        }
        // A no-op keeps semantic consumers valid because target membership and completeness did not change.
        if (sequence_check->has_value()) {
            span.attribute("recode.global_dfg.source_sequence_action",
                           "idempotent_or_content_unchanged");
            span.attribute("recode.global_dfg.target_set_version",
                           static_cast<std::int64_t>(sequence_check->value()));
            span.result("unchanged");
            telemetry::log(telemetry::Severity::info, "global_dfg",
                           "Address-based call target producer replay left the published target row unchanged",
                           std::array{telemetry::Field{"recode.global_dfg.source_sequence_action",
                                                       "idempotent_or_content_unchanged"},
                                      telemetry::Field{"recode.global_dfg.target_set_version",
                                                      static_cast<std::int64_t>(sequence_check->value())}});
            return sequence_check->value();
        }
        const auto [target_set_version, reverse_link_delta] = publish_call_target_set_locked(
            matching_boundary->id, {}, std::move(unique_entries), residual_unknown_target, source_change_sequence);
        span.attribute("recode.global_dfg.source_sequence_action",
                       source_change_sequence ? "published" : "unordered_override");
        const auto [resolved_targets, residual, published_revision] =
            target_keys_locked(matching_boundary->id, *matching_boundary);
        static_cast<void>(published_revision);
        span.attribute("recode.global_dfg.candidate_entry_count",
                       static_cast<std::int64_t>(unique_entry_keys.size()));
        span.attribute("recode.global_dfg.resolved_function_count",
                       static_cast<std::int64_t>(resolved_targets.size()));
        span.attribute("recode.global_dfg.residual_unknown_target", residual);
        span.attribute("recode.global_dfg.target_set_version", static_cast<std::int64_t>(target_set_version));
        span.attribute("recode.global_dfg.reverse_call_link_delta",
                       static_cast<std::int64_t>(reverse_link_delta));
        span.event("global_dfg.address_targets_published");
        span.result("ok");
        telemetry::log(telemetry::Severity::info, "global_dfg", "Address-based call target relation was published",
                       std::array{telemetry::Field{"recode.global_dfg.candidate_entry_count",
                                                   static_cast<std::int64_t>(unique_entry_keys.size())},
                                  telemetry::Field{"recode.global_dfg.resolved_function_count",
                                                   static_cast<std::int64_t>(resolved_targets.size())},
                                  telemetry::Field{"recode.global_dfg.residual_unknown_target", residual},
                                  telemetry::Field{"recode.global_dfg.target_set_version",
                                                   static_cast<std::int64_t>(target_set_version)},
                                  telemetry::Field{"recode.global_dfg.reverse_call_link_delta",
                                                   static_cast<std::int64_t>(reverse_link_delta)}});
        return target_set_version;
    }

    /// Reads candidate targets and completeness under one shared graph-state lock.
    /// @param call_site Stable call-boundary identity returned by an immutable local graph.
    /// @return Coherent target snapshot with graph identities, retained addresses, and revision metadata.
    /// @errors Returns resource_unavailable when the call boundary is not installed.
    [[nodiscard]] Result<GlobalDfgCallTargetSnapshot> get_call_targets(std::string_view call_site) const override {
        telemetry::Span span{"global_dfg.service.get_call_targets", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        std::shared_lock lock{mutex_};
        const auto call = locate_call_locked(call_site);
        if (!call.boundary || !call.graph) {
            auto error = Error::make(DiagnosticCode::resource_unavailable,
                                     "Global DFG call boundary is not installed",
                                     "Use a call-site ID from a currently installed local function graph.");
            span.fail(error, "get_call_targets");
            return std::unexpected(std::move(error));
        }
        annotate_query_identity(span, call.graph->function);

        const auto [target_keys, residual, revision] = target_keys_locked(call_site, *call.boundary);
        GlobalDfgCallTargetSnapshot snapshot;
        snapshot.explicit_overlay = target_sets_.contains(std::string{call_site});
        snapshot.residual_unknown = residual;
        snapshot.version = revision;
        for (const auto& key : target_keys) {
            const auto graph = functions_.find(key);
            if (graph != functions_.end())
                snapshot.functions.push_back(graph->second->function);
        }
        if (snapshot.explicit_overlay) {
            const auto& overlay = target_sets_.at(std::string{call_site});
            snapshot.source_change_sequence = overlay.source_change_sequence;
            snapshot.entries.insert(snapshot.entries.end(), overlay.candidate_entries.begin(),
                                    overlay.candidate_entries.end());
            for (const auto& target : overlay.candidates)
                snapshot.entries.push_back(target.entry);
        } else if (call.boundary->direct_target) {
            snapshot.entries.push_back(Address{call.graph->function.entry.space, *call.boundary->direct_target});
        }
        for (const auto& target : snapshot.functions)
            snapshot.entries.push_back(target.entry);
        std::ranges::sort(snapshot.functions, [](const FunctionKey& left, const FunctionKey& right) {
            return function_key(left) < function_key(right);
        });
        snapshot.functions.erase(std::unique(snapshot.functions.begin(), snapshot.functions.end()),
                                 snapshot.functions.end());
        std::ranges::sort(snapshot.entries);
        snapshot.entries.erase(std::unique(snapshot.entries.begin(), snapshot.entries.end()),
                               snapshot.entries.end());

        span.attribute("recode.global_dfg.candidate_function_count",
                       static_cast<std::int64_t>(snapshot.functions.size()));
        span.attribute("recode.global_dfg.candidate_entry_count",
                       static_cast<std::int64_t>(snapshot.entries.size()));
        span.attribute("recode.global_dfg.explicit_target_overlay", snapshot.explicit_overlay);
        span.attribute("recode.global_dfg.residual_unknown_target", snapshot.residual_unknown);
        span.attribute("recode.global_dfg.target_set_version", static_cast<std::int64_t>(snapshot.version));
        span.result("ok");
        return snapshot;
    }

    /// Captures exact call-site ownership and target provenance through the service's indexed reverse lookup.
    /// @param call_site Stable call-boundary identity returned by the owning graph.
    /// @return Caller operation, caller graph revision, local target row, and global target revision from one lock.
    /// @errors Returns resource_unavailable when the call boundary is no longer installed.
    [[nodiscard]] Result<GlobalDfgCallSiteSnapshot> get_call_site_snapshot(
        std::string_view call_site) const override {
        telemetry::Span span{"global_dfg.service.get_call_site_snapshot", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        std::shared_lock lock{mutex_};
        const auto call = locate_call_locked(call_site);
        if (!call.boundary || !call.graph) {
            auto error = Error::make(DiagnosticCode::resource_unavailable,
                                     "Global DFG call boundary is not installed",
                                     "Use a call-site ID from a currently installed local function graph.");
            span.fail(error, "get_call_site_snapshot");
            return std::unexpected(std::move(error));
        }
        annotate_query_identity(span, call.graph->function);

        const auto [target_keys, residual, revision] = target_keys_locked(call_site, *call.boundary);
        GlobalDfgCallTargetSnapshot targets;
        targets.explicit_overlay = target_sets_.contains(std::string{call_site});
        targets.residual_unknown = residual;
        targets.version = revision;
        for (const auto& key : target_keys) {
            const auto graph = functions_.find(key);
            if (graph != functions_.end())
                targets.functions.push_back(graph->second->function);
        }
        if (targets.explicit_overlay) {
            const auto& overlay = target_sets_.at(std::string{call_site});
            targets.source_change_sequence = overlay.source_change_sequence;
            targets.entries.insert(targets.entries.end(), overlay.candidate_entries.begin(),
                                   overlay.candidate_entries.end());
            for (const auto& target : overlay.candidates)
                targets.entries.push_back(target.entry);
        } else if (call.boundary->direct_target) {
            targets.entries.push_back(Address{call.graph->function.entry.space, *call.boundary->direct_target});
        }
        for (const auto& target : targets.functions)
            targets.entries.push_back(target.entry);
        std::ranges::sort(targets.functions, [](const FunctionKey& left, const FunctionKey& right) {
            return function_key(left) < function_key(right);
        });
        targets.functions.erase(std::unique(targets.functions.begin(), targets.functions.end()), targets.functions.end());
        std::ranges::sort(targets.entries);
        targets.entries.erase(std::unique(targets.entries.begin(), targets.entries.end()), targets.entries.end());

        GlobalDfgCallSiteSnapshot snapshot;
        snapshot.call_site = std::string{call_site};
        snapshot.caller = call.graph->function;
        snapshot.caller_graph_version = call.graph->graph_version;
        snapshot.boundary = *call.boundary;
        snapshot.targets = std::move(targets);
        snapshot.target_snapshot_version = target_snapshot_version_;
        span.attribute("recode.global_dfg.graph_version", static_cast<std::int64_t>(snapshot.caller_graph_version));
        span.attribute("recode.global_dfg.target_snapshot_version",
                       static_cast<std::int64_t>(snapshot.target_snapshot_version));
        span.attribute("recode.global_dfg.candidate_function_count",
                       static_cast<std::int64_t>(snapshot.targets.functions.size()));
        span.attribute("recode.global_dfg.residual_unknown_target", snapshot.targets.residual_unknown);
        span.result("ok");
        return snapshot;
    }

    /// Saves rebuildable Low P-code inputs and explicit target overlays as portable JSON.
    /// @return Versioned deterministic snapshot text containing no native pointers or graph handles.
    /// @errors Returns an invalid-argument diagnostic if the current inputs cannot be represented by schema version 1.
    [[nodiscard]] Result<std::string> save_portable_snapshot() const override {
        telemetry::Span span{"global_dfg.service.save_portable_snapshot", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        GlobalDfgPortableSnapshot snapshot;
        {
            std::shared_lock lock{mutex_};
            snapshot.default_calling_convention_profile = options_.default_calling_convention_profile;
            snapshot.functions.reserve(source_inputs_.size());
            for (const auto& [key, input] : source_inputs_) {
                static_cast<void>(key);
                snapshot.functions.push_back(input);
            }
            snapshot.call_targets.reserve(target_sets_.size());
            for (const auto& [call_site, target_set] : target_sets_) {
                const auto call = locate_call_locked(call_site);
                if (!call.boundary || !call.graph)
                    continue;
                const auto operation = find_operation(*call.graph, call.boundary->operation);
                if (operation == call.graph->operations.end())
                    continue;
                GlobalDfgPortableCallTargetSet portable_target;
                portable_target.caller = call.graph->function;
                portable_target.call_instruction = operation->instruction_address;
                portable_target.pcode_ordinal = operation->pcode_ordinal;
                portable_target.candidates = target_set.candidates;
                portable_target.candidate_entries = target_set.candidate_entries;
                portable_target.residual_unknown = target_set.residual_unknown;
                portable_target.source_change_sequence = target_set.source_change_sequence;
                snapshot.call_targets.push_back(std::move(portable_target));
            }
        }
        auto encoded = encode_global_dfg_snapshot(snapshot);
        if (!encoded) {
            span.fail(encoded.error(), "snapshot_encode");
            telemetry::log_diagnostic(telemetry::Severity::warning, "global_dfg", "snapshot_encode", encoded.error());
            return std::unexpected(encoded.error());
        }
        span.attribute("recode.global_dfg.function_count", static_cast<std::int64_t>(snapshot.functions.size()));
        span.attribute("recode.global_dfg.target_overlay_count",
                       static_cast<std::int64_t>(snapshot.call_targets.size()));
        span.attribute("recode.global_dfg.snapshot_byte_count", static_cast<std::int64_t>(encoded->size()));
        span.result("ok");
        telemetry::log(telemetry::Severity::info, "global_dfg", "Portable service snapshot encoded",
                       std::array{telemetry::Field{"recode.global_dfg.function_count",
                                                   static_cast<std::int64_t>(snapshot.functions.size())},
                                  telemetry::Field{"recode.global_dfg.target_overlay_count",
                                                   static_cast<std::int64_t>(snapshot.call_targets.size())},
                                  telemetry::Field{"recode.global_dfg.snapshot_byte_count",
                                                   static_cast<std::int64_t>(encoded->size())}});
        return encoded;
    }

    /// Rebuilds a complete replacement service state before publishing any part of a portable snapshot.
    /// @param encoded_snapshot Versioned JSON returned by save_portable_snapshot.
    /// @return Success after local graphs and target overlays are atomically replaced.
    /// @errors Returns a decode/build diagnostic while preserving the previously published graph set on failure.
    [[nodiscard]] Result<void> load_portable_snapshot(std::string_view encoded_snapshot) override {
        std::unique_lock publication_lock{publication_mutex_};
        telemetry::Span span{"global_dfg.service.load_portable_snapshot", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        const auto snapshot = decode_global_dfg_snapshot(encoded_snapshot);
        if (!snapshot) {
            span.fail(snapshot.error(), "snapshot_decode");
            telemetry::log_diagnostic(telemetry::Severity::warning, "global_dfg", "snapshot_decode",
                                      snapshot.error());
            return std::unexpected(snapshot.error());
        }
        std::uint64_t first_graph_revision = next_graph_version_.load(std::memory_order_relaxed);
        std::uint64_t previous_target_snapshot = 0U;
        {
            std::shared_lock lock{mutex_};
            previous_target_snapshot = target_snapshot_version_;
        }
        GlobalDataFlowService staged{GlobalDfgServiceOptions{snapshot->default_calling_convention_profile}};
        staged.next_graph_version_.store(first_graph_revision, std::memory_order_relaxed);
        for (const auto& function : snapshot->functions) {
            const auto built = staged.build_function(function);
            if (!built) {
                span.fail(built.error(), "snapshot_graph_rebuild");
                return std::unexpected(built.error());
            }
        }

        for (const auto& portable_target : snapshot->call_targets) {
            const auto graph = staged.get_local_graph(portable_target.caller);
            if (!graph) {
                span.fail(graph.error(), "snapshot_target_owner");
                return std::unexpected(graph.error());
            }
            const auto operation = std::ranges::find_if((*graph)->operations, [&](const auto& candidate) {
                return candidate.instruction_address == portable_target.call_instruction &&
                       candidate.pcode_ordinal == portable_target.pcode_ordinal;
            });
            if (operation == (*graph)->operations.end()) {
                auto error = Error::make(DiagnosticCode::invalid_argument,
                                         "Portable call target no longer matches a Low P-code operation",
                                         "Rebuild the snapshot from the same caller body revision before loading it.");
                span.fail(error, "snapshot_target_boundary");
                return std::unexpected(std::move(error));
            }
            const auto boundary = std::ranges::find((*graph)->call_boundaries, operation->id,
                                                    &GlobalDfgCallBoundary::operation);
            if (boundary == (*graph)->call_boundaries.end()) {
                auto error = Error::make(DiagnosticCode::invalid_argument,
                                         "Portable target overlay does not name a call boundary",
                                         "Persist targets for Low P-code CALL, CALLIND, or modeled tail JMP boundaries.");
                span.fail(error, "snapshot_target_boundary");
                return std::unexpected(std::move(error));
            }
            const auto updated = portable_target.candidate_entries.empty()
                                     ? staged.update_call_targets(boundary->id, portable_target.candidates,
                                                                 portable_target.residual_unknown,
                                                                 portable_target.source_change_sequence)
                                     : staged.update_call_targets_at(portable_target.caller,
                                                                     portable_target.call_instruction,
                                                                     portable_target.candidate_entries,
                                                                     portable_target.residual_unknown,
                                                                     portable_target.source_change_sequence);
            if (!updated) {
                span.fail(updated.error(), "snapshot_target_publish");
                return std::unexpected(updated.error());
            }
        }

        std::unique_lock lock{mutex_};
        functions_.swap(staged.functions_);
        source_inputs_.swap(staged.source_inputs_);
        target_sets_.swap(staged.target_sets_);
        functions_by_entry_.swap(staged.functions_by_entry_);
        call_site_owners_.swap(staged.call_site_owners_);
        incoming_calls_.swap(staged.incoming_calls_);
        incoming_targets_by_site_.swap(staged.incoming_targets_by_site_);
        global_memory_accesses_by_space_.swap(staged.global_memory_accesses_by_space_);
        options_ = std::move(staged.options_);
        next_graph_version_.store(staged.next_graph_version_.load(std::memory_order_relaxed),
                                  std::memory_order_relaxed);
        next_target_revision_ = 0U;
        std::vector<std::string> target_sites;
        target_sites.reserve(target_sets_.size());
        for (const auto& [site, target] : target_sets_) {
            static_cast<void>(target);
            target_sites.push_back(site);
        }
        std::ranges::sort(target_sites);
        for (const auto& site : target_sites)
            target_sets_.at(site).version = ++next_target_revision_;
        target_snapshot_version_ = previous_target_snapshot + 1U;
        {
            std::lock_guard cache_lock{resolution_cache_mutex_};
            resolution_cache_.clear();
            resolution_cache_order_.clear();
        }
        span.attribute("recode.global_dfg.function_count", static_cast<std::int64_t>(functions_.size()));
        span.attribute("recode.global_dfg.target_overlay_count", static_cast<std::int64_t>(target_sets_.size()));
        span.attribute("recode.global_dfg.target_snapshot_version",
                       static_cast<std::int64_t>(target_snapshot_version_));
        span.result("ok");
        telemetry::log(telemetry::Severity::info, "global_dfg", "Portable service snapshot published",
                       std::array{telemetry::Field{"recode.global_dfg.function_count",
                                                   static_cast<std::int64_t>(functions_.size())},
                                  telemetry::Field{"recode.global_dfg.target_overlay_count",
                                                   static_cast<std::int64_t>(target_sets_.size())},
                                  telemetry::Field{"recode.global_dfg.target_snapshot_version",
                                                   static_cast<std::int64_t>(target_snapshot_version_)}});
        return {};
    }

    /// Resolves one storage or memory value at an exact local machine point.
    /// @param function Graph identity that owns the selected operation.
    /// @param point Operation and before/after position surrounding the query.
    /// @param location Register, stack, or memory-content location requested lazily.
    /// @param policy Explicit state, call-depth, and alias budgets.
    /// @return Guarded reaching alternatives with an explicit unknown remainder when needed.
    [[nodiscard]] Result<GlobalDfgResolutionResult>
    resolve_value_at(const FunctionKey& function, GlobalDfgProgramPoint point, GlobalDfgLocation location,
                     GlobalDfgQueryPolicy policy = {}) const override {
        telemetry::Span span{"global_dfg.query.resolve_value_at", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        annotate_query_identity(span, function);
        span.attribute("recode.global_dfg.query.operation_id", static_cast<std::int64_t>(point.operation));
        span.attribute("recode.global_dfg.query.position",
                       point.position == GlobalDfgPointPosition::before ? "before" : "after");
        span.attribute("recode.global_dfg.query.memory_contents", location.memory_contents);
        std::shared_lock lock{mutex_};
        const auto found = functions_.find(function_key(function));
        if (found == functions_.end()) {
            auto error = missing_function_error();
            span.fail(error, "resolve_value_at");
            return std::unexpected(std::move(error));
        }
        span.attribute("recode.global_dfg.graph_version", static_cast<std::int64_t>(found->second->graph_version));
        // Revision preconditions are checked while the same service snapshot lock protects both the root graph and
        // target relations, so a caller cannot accidentally combine identities from two published snapshots.
        if (policy.expected_graph_version && *policy.expected_graph_version != found->second->graph_version) {
            auto error = stale_revision_error("graph", *policy.expected_graph_version,
                                              found->second->graph_version);
            span.fail(error, "resolve_value_at");
            return std::unexpected(std::move(error));
        }
        if (point.graph_version && *point.graph_version != found->second->graph_version) {
            auto error = stale_revision_error("graph", *point.graph_version, found->second->graph_version);
            span.fail(error, "resolve_value_at");
            return std::unexpected(std::move(error));
        }
        if (policy.expected_target_snapshot_version &&
            *policy.expected_target_snapshot_version != target_snapshot_version_) {
            auto error = stale_revision_error("target snapshot", *policy.expected_target_snapshot_version,
                                              target_snapshot_version_);
            span.fail(error, "resolve_value_at");
            return std::unexpected(std::move(error));
        }
        const auto dependencies = target_dependency_signature_locked(*found->second);
        const auto cache_key = resolution_cache_key(*found->second, point, location, policy, dependencies);
        std::optional<GlobalDfgResolutionResult> cached;
        {
            std::lock_guard cache_lock{resolution_cache_mutex_};
            const auto entry = resolution_cache_.find(cache_key);
            if (entry != resolution_cache_.end())
                cached = entry->second;
        }
        const bool cache_hit = cached.has_value();
        Result<GlobalDfgResolutionResult> result;
        if (cached) {
            result = std::move(*cached);
        } else {
            std::set<std::string> active_calls;
            result = resolve_local_locked(*found->second, point, location, policy, active_calls, 0U);
            if (result)
                cache_resolution(cache_key, *result);
        }
        if (!result) {
            span.fail(result.error(), "resolve_value_at");
            telemetry::log_required(
                telemetry::Severity::warning, "global_dfg", "Global DFG value query could not resolve its reference",
                std::array{telemetry::Field{"recode.global_dfg.function_identity", function_key(function)},
                           telemetry::Field{"recode.global_dfg.graph_version",
                                            static_cast<std::int64_t>(found->second->graph_version)},
                           telemetry::Field{"recode.global_dfg.failure_reason", result.error().message},
                           telemetry::Field{"recode.global_dfg.operation_id",
                                            telemetry::current_operation_id().value()}});
            return std::unexpected(result.error());
        }
        apply_unknown_remainder_policy(*result, policy);
        result->graph_version = found->second->graph_version;
        result->target_snapshot_version = target_snapshot_version_;
        // Report bounded composition shape without emitting storage coordinates or source byte contents.
        std::size_t memory_fragment_count = 0U;
        for (const auto& alternative : result->alternatives)
            memory_fragment_count += alternative.value.memory_components.size();
        span.attribute("recode.global_dfg.memory_fragment_count",
                       static_cast<std::int64_t>(memory_fragment_count));
        span.attribute("recode.global_dfg.memory_composition_applied", memory_fragment_count != 0U);
        span.attribute("recode.global_dfg.graph_version", static_cast<std::int64_t>(found->second->graph_version));
        span.attribute("recode.global_dfg.target_snapshot_version",
                       static_cast<std::int64_t>(target_snapshot_version_));
        span.attribute("recode.global_dfg.query_cache_hit", cache_hit);
        span.attribute("recode.global_dfg.alternative_count",
                       static_cast<std::int64_t>(result->alternatives.size()));
        span.attribute("recode.global_dfg.visited_states", static_cast<std::int64_t>(result->visited_states));
        span.attribute("recode.global_dfg.summary_cache_hits",
                       static_cast<std::int64_t>(result->summary_cache_hits));
        span.attribute("recode.global_dfg.incomplete_reason", result->incomplete_reason);
        span.attribute("recode.global_dfg.unresolved", result->has_unresolved_remainder);
        span.result(result->has_unresolved_remainder ? "partial" : "ok");
        return result;
    }

    /// Resolves the machine state that reaches one call-site boundary.
    /// @param call_site Stable call boundary being queried.
    /// @param callee_location Storage slice requested at callee entry.
    /// @param policy Explicit state, call-depth, and alias budgets.
    /// @return Caller-side reaching alternatives, retaining untouched caller entries symbolically.
    [[nodiscard]] Result<GlobalDfgResolutionResult>
    resolve_call_input(std::string_view call_site, GlobalDfgLocation callee_location,
                       GlobalDfgQueryPolicy policy = {}) const override {
        telemetry::Span span{"global_dfg.query.resolve_call_input", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        span.attribute("recode.global_dfg.query.memory_contents", callee_location.memory_contents);
        span.attribute("recode.global_dfg.query.storage_space", callee_location.storage.space.name());
        span.attribute("recode.global_dfg.query.storage_size", static_cast<std::int64_t>(callee_location.storage.size));
        std::shared_lock lock{mutex_};
        const auto call = locate_call_locked(call_site);
        if (!call.boundary) {
            auto error = missing_call_error();
            span.fail(error, "resolve_call_input");
            return std::unexpected(std::move(error));
        }
        if (policy.expected_graph_version && *policy.expected_graph_version != call.graph->graph_version) {
            auto error = stale_revision_error("graph", *policy.expected_graph_version, call.graph->graph_version);
            span.fail(error, "resolve_call_input");
            return std::unexpected(std::move(error));
        }
        std::set<std::string> active_calls;
        auto result = resolve_call_input_locked(call, callee_location, policy, active_calls, 0U);
        if (!result) {
            span.fail(result.error(), "resolve_call_input");
            return std::unexpected(result.error());
        }
        if (policy.expected_target_snapshot_version &&
            *policy.expected_target_snapshot_version != target_snapshot_version_) {
            auto error = stale_revision_error("target snapshot", *policy.expected_target_snapshot_version,
                                              target_snapshot_version_);
            span.fail(error, "resolve_call_input");
            return std::unexpected(std::move(error));
        }
        apply_unknown_remainder_policy(*result, policy);
        result->graph_version = call.graph->graph_version;
        result->target_snapshot_version = target_snapshot_version_;
        span.attribute("recode.global_dfg.graph_version", static_cast<std::int64_t>(result->graph_version));
        span.attribute("recode.global_dfg.target_snapshot_version",
                       static_cast<std::int64_t>(result->target_snapshot_version));
        span.attribute("recode.global_dfg.alternative_count",
                       static_cast<std::int64_t>(result->alternatives.size()));
        span.attribute("recode.global_dfg.visited_states", static_cast<std::int64_t>(result->visited_states));
        span.attribute("recode.global_dfg.summary_cache_hits",
                       static_cast<std::int64_t>(result->summary_cache_hits));
        span.attribute("recode.global_dfg.incomplete_reason", result->incomplete_reason);
        span.attribute("recode.global_dfg.unresolved", result->has_unresolved_remainder);
        const bool convention_filtered =
            result->incomplete_reason == "storage_not_an_argument_for_calling_convention";
        span.attribute("recode.global_dfg.calling_convention.filter_applied", convention_filtered);
        span.result(result->has_unresolved_remainder ? "partial" : "ok");
        if (convention_filtered) {
            telemetry::log(telemetry::Severity::debug, "global_dfg",
                           "Calling convention excluded a requested callee-entry storage from argument binding",
                           std::array{telemetry::Field{"recode.global_dfg.storage_space",
                                                       callee_location.storage.space.name()},
                                      telemetry::Field{"recode.global_dfg.storage_size",
                                                       static_cast<std::int64_t>(callee_location.storage.size)},
                                      telemetry::Field{"recode.global_dfg.result_category",
                                                       result->incomplete_reason}});
        }
        return result;
    }

    /// Resolves the machine state after a call with candidate-specific effects and residual uncertainty.
    /// @param call_site Stable call boundary whose effects are queried.
    /// @param caller_location Storage slice requested after the call.
    /// @param policy Explicit state, call-depth, and alias budgets.
    /// @return Preserved, target-summary, call-effect, or unknown alternatives.
    [[nodiscard]] Result<GlobalDfgResolutionResult>
    resolve_call_output(std::string_view call_site, GlobalDfgLocation caller_location,
                        GlobalDfgQueryPolicy policy = {}) const override {
        telemetry::Span span{"global_dfg.query.resolve_call_output", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        span.attribute("recode.global_dfg.query.memory_contents", caller_location.memory_contents);
        span.attribute("recode.global_dfg.query.storage_space", caller_location.storage.space.name());
        span.attribute("recode.global_dfg.query.storage_size", static_cast<std::int64_t>(caller_location.storage.size));
        std::shared_lock lock{mutex_};
        const auto call = locate_call_locked(call_site);
        if (!call.boundary) {
            auto error = missing_call_error();
            span.fail(error, "resolve_call_output");
            return std::unexpected(std::move(error));
        }
        if (policy.expected_graph_version && *policy.expected_graph_version != call.graph->graph_version) {
            auto error = stale_revision_error("graph", *policy.expected_graph_version, call.graph->graph_version);
            span.fail(error, "resolve_call_output");
            return std::unexpected(std::move(error));
        }
        if (policy.expected_target_snapshot_version &&
            *policy.expected_target_snapshot_version != target_snapshot_version_) {
            auto error = stale_revision_error("target snapshot", *policy.expected_target_snapshot_version,
                                              target_snapshot_version_);
            span.fail(error, "resolve_call_output");
            return std::unexpected(std::move(error));
        }
        std::set<std::string> active_calls;
        auto result = resolve_call_output_locked(call, caller_location, policy, active_calls, 0U);
        apply_unknown_remainder_policy(result, policy);
        result.graph_version = call.graph->graph_version;
        result.target_snapshot_version = target_snapshot_version_;
        span.attribute("recode.global_dfg.graph_version", static_cast<std::int64_t>(result.graph_version));
        span.attribute("recode.global_dfg.target_snapshot_version",
                       static_cast<std::int64_t>(result.target_snapshot_version));
        span.attribute("recode.global_dfg.alternative_count",
                       static_cast<std::int64_t>(result.alternatives.size()));
        span.attribute("recode.global_dfg.visited_states", static_cast<std::int64_t>(result.visited_states));
        span.attribute("recode.global_dfg.summary_cache_hits",
                       static_cast<std::int64_t>(result.summary_cache_hits));
        span.attribute("recode.global_dfg.incomplete_reason", result.incomplete_reason);
        span.attribute("recode.global_dfg.unresolved", result.has_unresolved_remainder);
        const bool convention_filtered = result.incomplete_reason == "storage_is_not_a_return_register";
        span.attribute("recode.global_dfg.calling_convention.filter_applied", convention_filtered);
        span.result(result.has_unresolved_remainder ? "partial" : "ok");
        if (convention_filtered) {
            telemetry::log(telemetry::Severity::debug, "global_dfg",
                           "Calling convention excluded a requested caller register from callee return resolution",
                           std::array{telemetry::Field{"recode.global_dfg.storage_space",
                                                       caller_location.storage.space.name()},
                                      telemetry::Field{"recode.global_dfg.storage_size",
                                                       static_cast<std::int64_t>(caller_location.storage.size)},
                                      telemetry::Field{"recode.global_dfg.result_category",
                                                       result.incomplete_reason}});
        }
        return result;
    }

    /// Queries whether raw local operations consume a function's incoming storage bits.
    /// @param function Function whose local input behavior is summarized.
    /// @param storage Exact storage slice being classified.
    /// @return Conservative local May/Must/Unknown classification independent of call targets.
    [[nodiscard]] Result<GlobalDfgInputSummaryResult>
    local_may_read_input(const FunctionKey& function, StorageLocation storage,
                         std::optional<std::uint64_t> expected_graph_version = {}) const override {
        telemetry::Span span{"global_dfg.query.local_input_summary", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        annotate_query_identity(span, function);
        std::shared_lock lock{mutex_};
        const auto found = functions_.find(function_key(function));
        if (found == functions_.end()) {
            auto error = missing_function_error();
            span.fail(error, "local_input_summary");
            return std::unexpected(std::move(error));
        }
        if (expected_graph_version && *expected_graph_version != found->second->graph_version) {
            auto error = stale_revision_error("graph", *expected_graph_version, found->second->graph_version);
            span.fail(error, "local_input_summary");
            return std::unexpected(std::move(error));
        }
        GlobalDfgInputSummaryResult result;
        result.state = local_input_state(*found->second, storage);
        result.graph_version = found->second->graph_version;
        result.visited_states = 1U;
        result.exit_policy = GlobalDfgExitPolicy::all_reachable_paths_including_divergence;
        if (result.state == GlobalDfgProofState::unknown)
            result.incomplete_reason = "local_input_summary_unknown";
        span.attribute("recode.global_dfg.graph_version", static_cast<std::int64_t>(result.graph_version));
        span.attribute("recode.global_dfg.input_proof", proof_name(result.state));
        span.result("ok");
        return result;
    }

    /// Queries local and transit consumers through the current call-target snapshot.
    /// @param function Function whose effective input behavior is summarized.
    /// @param storage Exact storage slice being classified.
    /// @param policy Explicit call-depth and state budgets.
    /// @return May, proven-no, or unknown without creating transit-only local entries.
    [[nodiscard]] Result<GlobalDfgInputSummaryResult>
    effective_may_read_input(const FunctionKey& function, StorageLocation storage,
                             GlobalDfgQueryPolicy policy = {}) const override {
        telemetry::Span span{"global_dfg.query.effective_input_summary", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        annotate_query_identity(span, function);
        std::shared_lock lock{mutex_};
        const auto root = functions_.find(function_key(function));
        if (root == functions_.end()) {
            auto error = missing_function_error();
            span.fail(error, "effective_input_summary");
            return std::unexpected(std::move(error));
        }
        if (policy.expected_graph_version && *policy.expected_graph_version != root->second->graph_version) {
            auto error = stale_revision_error("graph", *policy.expected_graph_version, root->second->graph_version);
            span.fail(error, "effective_input_summary");
            return std::unexpected(std::move(error));
        }
        if (policy.expected_target_snapshot_version &&
            *policy.expected_target_snapshot_version != target_snapshot_version_) {
            auto error = stale_revision_error("target snapshot", *policy.expected_target_snapshot_version,
                                              target_snapshot_version_);
            span.fail(error, "effective_input_summary");
            return std::unexpected(std::move(error));
        }
        auto result = effective_input_locked(function, storage, policy);
        span.attribute("recode.global_dfg.graph_version", static_cast<std::int64_t>(result.graph_version));
        span.attribute("recode.global_dfg.target_snapshot_version",
                       static_cast<std::int64_t>(result.target_snapshot_version));
        span.attribute("recode.global_dfg.input_proof", proof_name(result.state));
        span.attribute("recode.global_dfg.visited_states", static_cast<std::int64_t>(result.visited_states));
        span.attribute("recode.global_dfg.incomplete_reason", result.incomplete_reason);
        span.result(result.state == GlobalDfgProofState::unknown ? "partial" : "ok");
        return result;
    }

    /// Returns the local CFG condition for one machine operation.
    /// @param function Function graph containing the operation.
    /// @param operation Stable local operation identity.
    /// @return Local guard kept separate from every caller-specific path condition.
    [[nodiscard]] Result<GlobalDfgGuardResult>
    get_local_guard(const FunctionKey& function, GlobalDfgId operation,
                    std::optional<std::uint64_t> expected_graph_version = {}) const override {
        telemetry::Span span{"global_dfg.query.local_guard", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        annotate_query_identity(span, function);
        std::shared_lock lock{mutex_};
        const auto found = functions_.find(function_key(function));
        if (found == functions_.end()) {
            auto error = missing_function_error();
            span.fail(error, "local_guard");
            return std::unexpected(std::move(error));
        }
        if (expected_graph_version && *expected_graph_version != found->second->graph_version) {
            auto error = stale_revision_error("graph", *expected_graph_version, found->second->graph_version);
            span.fail(error, "local_guard");
            return std::unexpected(std::move(error));
        }
        const auto guard = found->second->operation_guards.find(operation);
        if (guard == found->second->operation_guards.end()) {
            auto error = missing_operation_error();
            span.fail(error, "local_guard");
            return std::unexpected(std::move(error));
        }
        span.attribute("recode.global_dfg.guard_precision",
                       static_cast<std::int64_t>(guard->second.precision));
        span.result(guard->second.complete ? "ok" : "partial");
        return guard->second;
    }

    /// Traverses local definitions, matched calls, and shared absolute-memory vertices from either local or global roots.
    /// @param origin Local node or shared global-memory range from which dependency origins are requested.
    /// @param policy Explicit state, call-depth, and alias budgets.
    /// @return Matched-context nodes with a truncation marker when the query budget is exhausted.
    [[nodiscard]] GlobalDfgSliceResult
    backward_slice(GlobalDfgSliceOrigin origin, GlobalDfgQueryPolicy policy = {}) const override {
        telemetry::Span span{"global_dfg.query.backward_slice", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        std::shared_lock lock{mutex_};
        auto result = slice_locked(std::move(origin), policy, false);
        const auto global_memory_edge_count = static_cast<std::size_t>(std::ranges::count(
            result.edges, GlobalDfgEdgeKind::global_memory_content, &GlobalDfgSliceEdge::kind));
        const auto global_memory_node_count = static_cast<std::size_t>(std::ranges::count_if(
            result.nodes, [](const GlobalDfgNodeRef& node) { return node.global_memory_location.has_value(); }));
        span.attribute("recode.global_dfg.slice_node_count", static_cast<std::int64_t>(result.nodes.size()));
        span.attribute("recode.global_dfg.slice_edge_count", static_cast<std::int64_t>(result.edges.size()));
        span.attribute("recode.global_dfg.global_memory_edge_count",
                       static_cast<std::int64_t>(global_memory_edge_count));
        span.attribute("recode.global_dfg.global_memory_node_count",
                       static_cast<std::int64_t>(global_memory_node_count));
        span.attribute("recode.global_dfg.visited_states", static_cast<std::int64_t>(result.visited_states));
        span.attribute("recode.global_dfg.target_snapshot_version",
                       static_cast<std::int64_t>(result.target_snapshot_version));
        span.attribute("recode.global_dfg.incomplete_reason", result.incomplete_reason);
        span.attribute("recode.global_dfg.incomplete", result.incomplete);
        span.result(result.incomplete ? "partial" : "ok");
        if (global_memory_edge_count != 0U)
            telemetry::log(telemetry::Severity::debug, "global_dfg",
                           "Backward slice traversed cross-function global memory",
                           std::array{telemetry::Field{"recode.global_dfg.global_memory_edge_count",
                                                       static_cast<std::int64_t>(global_memory_edge_count)},
                                      telemetry::Field{"recode.global_dfg.global_memory_node_count",
                                                       static_cast<std::int64_t>(global_memory_node_count)},
                                      telemetry::Field{"recode.global_dfg.incomplete_reason",
                                                       result.incomplete_reason}});
        return result;
    }

    /// Traverses local SSA uses, known call targets, and shared global-memory vertices to possible consumers.
    /// @param origin Local node or shared global-memory range from which dependent consumers are requested.
    /// @param policy Explicit state, call-depth, and alias budgets.
    /// @return Matched-context nodes with a truncation marker when the query budget is exhausted.
    [[nodiscard]] GlobalDfgSliceResult
    forward_slice(GlobalDfgSliceOrigin origin, GlobalDfgQueryPolicy policy = {}) const override {
        telemetry::Span span{"global_dfg.query.forward_slice", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        std::shared_lock lock{mutex_};
        auto result = slice_locked(std::move(origin), policy, true);
        const auto global_memory_edge_count = static_cast<std::size_t>(std::ranges::count(
            result.edges, GlobalDfgEdgeKind::global_memory_content, &GlobalDfgSliceEdge::kind));
        const auto global_memory_node_count = static_cast<std::size_t>(std::ranges::count_if(
            result.nodes, [](const GlobalDfgNodeRef& node) { return node.global_memory_location.has_value(); }));
        span.attribute("recode.global_dfg.slice_node_count", static_cast<std::int64_t>(result.nodes.size()));
        span.attribute("recode.global_dfg.slice_edge_count", static_cast<std::int64_t>(result.edges.size()));
        span.attribute("recode.global_dfg.global_memory_edge_count",
                       static_cast<std::int64_t>(global_memory_edge_count));
        span.attribute("recode.global_dfg.global_memory_node_count",
                       static_cast<std::int64_t>(global_memory_node_count));
        span.attribute("recode.global_dfg.visited_states", static_cast<std::int64_t>(result.visited_states));
        span.attribute("recode.global_dfg.target_snapshot_version",
                       static_cast<std::int64_t>(result.target_snapshot_version));
        span.attribute("recode.global_dfg.incomplete_reason", result.incomplete_reason);
        span.attribute("recode.global_dfg.incomplete", result.incomplete);
        span.result(result.incomplete ? "partial" : "ok");
        if (global_memory_edge_count != 0U)
            telemetry::log(telemetry::Severity::debug, "global_dfg",
                           "Forward slice traversed cross-function global memory",
                           std::array{telemetry::Field{"recode.global_dfg.global_memory_edge_count",
                                                       static_cast<std::int64_t>(global_memory_edge_count)},
                                      telemetry::Field{"recode.global_dfg.global_memory_node_count",
                                                       static_cast<std::int64_t>(global_memory_node_count)},
                                      telemetry::Field{"recode.global_dfg.incomplete_reason",
                                                       result.incomplete_reason}});
        return result;
    }

    /// Traverses source ranges backward through local P-code semantics and matched interprocedural slice edges.
    /// @param origin Function-owned SSA value and selected value-bit ranges.
    /// @param policy State limits and optional address, selector, or control dependencies.
    /// @return Data-only transitions with operation witnesses and explicit mapping precision.
    /// @errors Missing, stale, or out-of-width values return an incomplete result with a stable reason.
    [[nodiscard]] GlobalDfgValueFlowResult backward_value_flow(
        GlobalDfgValueFlowOrigin origin, GlobalDfgValueFlowPolicy policy = {}) const override {
        telemetry::Span span{"global_dfg.query.backward_value_flow", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        annotate_query_identity(span, origin.function);
        span.attribute("recode.global_dfg.value_flow.range_count",
                       static_cast<std::int64_t>(origin.ranges.size()));
        std::shared_lock lock{mutex_};
        auto result = value_flow_locked(std::move(origin), policy, false);
        annotate_value_flow_result(span, result);
        if (result.incomplete)
            log_value_flow_frontier("backward", result);
        return result;
    }

    /// Traverses selected source ranges forward through local P-code semantics and matched interprocedural edges.
    /// @param origin Function-owned SSA value and selected value-bit ranges.
    /// @param policy State limits and optional address, selector, or control dependencies.
    /// @return Data-only transitions with operation witnesses and explicit mapping precision.
    /// @errors Missing, stale, or out-of-width values return an incomplete result with a stable reason.
    [[nodiscard]] GlobalDfgValueFlowResult forward_value_flow(
        GlobalDfgValueFlowOrigin origin, GlobalDfgValueFlowPolicy policy = {}) const override {
        telemetry::Span span{"global_dfg.query.forward_value_flow", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        annotate_query_identity(span, origin.function);
        span.attribute("recode.global_dfg.value_flow.range_count",
                       static_cast<std::int64_t>(origin.ranges.size()));
        std::shared_lock lock{mutex_};
        auto result = value_flow_locked(std::move(origin), policy, true);
        annotate_value_flow_result(span, result);
        if (result.incomplete)
            log_value_flow_frontier("forward", result);
        return result;
    }

    /// Finds reverse-indexed caller contexts while retaining the callee's local guard.
    /// @param function Function containing the queried access.
    /// @param memory_access Stable local memory access identity.
    /// @param policy Context count and call traversal budgets.
    /// @return Context-specific caller predicates and conservative object-binding status.
    [[nodiscard]] Result<GlobalDfgContextSearchResult>
    find_contexts_of_access(const FunctionKey& function, GlobalDfgId memory_access,
                            GlobalDfgContextSearchPolicy policy = {}) const override {
        telemetry::Span span{"global_dfg.query.contextual_access", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        annotate_query_identity(span, function);
        std::shared_lock lock{mutex_};
        const auto found = functions_.find(function_key(function));
        if (found == functions_.end()) {
            auto error = missing_function_error();
            span.fail(error, "contextual_access");
            return std::unexpected(std::move(error));
        }
        if (policy.query.expected_graph_version &&
            *policy.query.expected_graph_version != found->second->graph_version) {
            auto error = stale_revision_error("graph", *policy.query.expected_graph_version,
                                              found->second->graph_version);
            span.fail(error, "contextual_access");
            return std::unexpected(std::move(error));
        }
        if (policy.query.expected_target_snapshot_version &&
            *policy.query.expected_target_snapshot_version != target_snapshot_version_) {
            auto error = stale_revision_error("target snapshot", *policy.query.expected_target_snapshot_version,
                                              target_snapshot_version_);
            span.fail(error, "contextual_access");
            return std::unexpected(std::move(error));
        }
        const auto access = std::ranges::find(found->second->memory_accesses, memory_access,
                                              &GlobalDfgMemoryAccess::id);
        if (access == found->second->memory_accesses.end()) {
            auto error = missing_access_error();
            span.fail(error, "contextual_access");
            return std::unexpected(std::move(error));
        }
        if (policy.root_call_site) {
            // Validate the selected first hop before traversing so a misspelled or unrelated callsite cannot turn a
            // specific-invocation query into an apparently complete empty context set.
            const auto selected = locate_call_locked(*policy.root_call_site);
            if (!selected.boundary || !selected.graph) {
                auto error = missing_call_error();
                span.fail(error, "root_callsite_lookup");
                telemetry::log_diagnostic(telemetry::Severity::warning, "global_dfg",
                                          "context_root_callsite_missing", error);
                return std::unexpected(std::move(error));
            }
            const auto [selected_targets, selected_residual, selected_revision] =
                target_keys_locked(*policy.root_call_site, *selected.boundary);
            static_cast<void>(selected_residual);
            static_cast<void>(selected_revision);
            if (std::ranges::find(selected_targets, function_key(function)) == selected_targets.end()) {
                auto error = Error::make(DiagnosticCode::invalid_argument,
                                         "The selected context call site does not target the observed function",
                                         "Select a current call site whose target set contains this access's function.");
                span.fail(error, "root_callsite_target_mismatch");
                telemetry::log_diagnostic(telemetry::Severity::warning, "global_dfg",
                                          "context_root_callsite_target_mismatch", error);
                return std::unexpected(std::move(error));
            }
            span.attribute("recode.global_dfg.context.root_callsite_selected", true);
        } else {
            span.attribute("recode.global_dfg.context.root_callsite_selected", false);
        }
        const auto local_guard = found->second->operation_guards.find(access->operation);
        GlobalDfgContextSearchResult result;
        result.target_snapshot_version = target_snapshot_version_;
        /// Carries the mapped object and predicate evidence through each caller edge without changing local guards.
        struct PendingContextState final {
            /// Function whose callers are explored at this worklist step.
            std::string function_key;
            /// Ordered call sites from the original access outward through already visited callers.
            std::vector<GlobalDfgCallSiteId> call_chain;
            /// Caller predicates accumulated along the current context path.
            std::string accumulated_guard{"true"};
            /// Storage slice in function_key that carries the original queried object, when known.
            std::optional<StorageLocation> object_storage;
            /// True when every guard edge in the accumulated path is modeled.
            bool guard_complete{true};
            /// True when some caller in the path checks a tag on the same mapped object.
            bool object_binding_proven{};
            /// True when some target, alias, guard, or object mapping remains unresolved.
            bool binding_unresolved{};
            /// Compatibility already established between the original local guard and inner callers.
            GlobalDfgContextCompatibility compatibility{GlobalDfgContextCompatibility::unknown};
        };
        std::vector<PendingContextState> pending{{function_key(function), {}, "true", access->normalized_base,
                                                  true, false, false,
                                                  GlobalDfgContextCompatibility::unknown}};
        std::set<std::string> visited;
        const auto mark_incomplete = [&](std::string reason) {
            result.incomplete = true;
            if (result.incomplete_reason.empty())
                result.incomplete_reason = std::move(reason);
        };
        /// Determines whether one caller call block is reached by the installed function's known local CFG.
        /// @param graph Immutable caller graph whose synthetic entry edges and exact CFG edges are traversed.
        /// @param target_block Call block whose reachability controls whether its caller support is live.
        /// @return True or false when CFG edges establish the answer; no value when unresolved control flow can hide a path.
        const auto caller_block_reachability = [](const GlobalDfgLocalGraph& graph,
                                                  const GlobalDfgId target_block) -> std::optional<bool> {
            std::vector<GlobalDfgId> pending;
            std::unordered_set<GlobalDfgId> reached;
            for (const auto& edge : graph.cfg_edges) {
                if (edge.source != 0U)
                    continue;
                if (edge.destination)
                    pending.push_back(*edge.destination);
            }
            while (!pending.empty()) {
                const auto block = pending.back();
                pending.pop_back();
                if (!reached.insert(block).second)
                    continue;
                if (block == target_block)
                    return true;
                for (const auto& edge : graph.cfg_edges)
                    if (edge.source == block && edge.destination)
                        pending.push_back(*edge.destination);
            }
            if (graph.cfg_incomplete || graph.has_unmodeled_control_flow)
                return std::nullopt;
            return false;
        };
        /// Combines context predicates with a fixed rendering limit to prevent recursive formula growth.
        /// @param existing Guard facts accumulated from closer callers.
        /// @param added Guard fact from the newly discovered caller.
        /// @return Bounded conjunction or an explicit unknown when the rendering budget is exceeded.
        const auto combine_context_guards = [](std::string_view existing, std::string_view added) {
            if (existing == "true")
                return std::string{added};
            if (added == "true")
                return std::string{existing};
            auto combined = "(" + std::string{existing} + " && " + std::string{added} + ")";
            return combined.size() <= 512U ? combined : std::string{"unknown(context_guard_budget)"};
        };
        /// Merges compatibility facts from each matched object-binding edge in a nested caller chain.
        /// @param previous Compatibility established by inner caller contexts.
        /// @param current Compatibility established by this caller edge.
        /// @return Definite contradiction if either level conflicts, compatible if both support the path, otherwise
        ///         unknown when neither establishes a same-field tag comparison.
        const auto merge_compatibility = [](GlobalDfgContextCompatibility previous,
                                            GlobalDfgContextCompatibility current) {
            if (previous == GlobalDfgContextCompatibility::incompatible ||
                current == GlobalDfgContextCompatibility::incompatible)
                return GlobalDfgContextCompatibility::incompatible;
            if (previous == GlobalDfgContextCompatibility::compatible &&
                current == GlobalDfgContextCompatibility::compatible)
                return GlobalDfgContextCompatibility::compatible;
            return GlobalDfgContextCompatibility::unknown;
        };
        while (!pending.empty()) {
            if (result.visited_states >= policy.query.maximum_visited_states) {
                mark_incomplete("context_visited_state_budget");
                break;
            }
            auto current = std::move(pending.back());
            pending.pop_back();
            ++result.visited_states;
            if (current.call_chain.size() >= policy.query.maximum_call_depth) {
                if (incoming_calls_.contains(current.function_key))
                    mark_incomplete("context_call_depth_budget");
                continue;
            }
            const auto incoming = incoming_calls_.find(current.function_key);
            if (incoming == incoming_calls_.end())
                continue;
            for (const auto& site : incoming->second) {
                // A specific invocation filters only the first edge leaving the observed function; once that caller
                // is selected, its own ancestors remain available as provenance for the same invocation.
                if (current.call_chain.empty() && policy.root_call_site && site != *policy.root_call_site)
                    continue;
                if (result.visited_states >= policy.query.maximum_visited_states) {
                    mark_incomplete("context_visited_state_budget");
                    break;
                }
                ++result.visited_states;
                const auto owner = locate_call_locked(site);
                if (!owner.boundary) {
                    mark_incomplete("context_callsite_disappeared");
                    continue;
                }
                const auto [candidate_targets, residual_target, target_revision] =
                    target_keys_locked(site, *owner.boundary);
                static_cast<void>(target_revision);
                if (residual_target)
                    mark_incomplete("context_residual_target");
                if (std::ranges::find(candidate_targets, current.function_key) == candidate_targets.end())
                    continue;
                const auto call_block_reachable = caller_block_reachability(*owner.graph, owner.boundary->block);
                if (call_block_reachable == std::optional<bool>{false})
                    continue;
                const bool call_reachability_unknown = !call_block_reachable.has_value();
                if (call_reachability_unknown)
                    mark_incomplete("caller_callsite_reachability_unknown");
                if (std::ranges::find(current.call_chain, site) != current.call_chain.end()) {
                    // Repeating a call site would produce infinitely many unrolled context chains; report the
                    // widening so callers cannot mistake the retained finite prefix for an exhaustive result.
                    ++result.cycle_edges_widened;
                    mark_incomplete("context_cycle_widened");
                    continue;
                }
                auto context_chain = current.call_chain;
                context_chain.push_back(site);
                const auto guard = owner.graph->operation_guards.find(owner.boundary->operation);
                const auto edge_guard = guard == owner.graph->operation_guards.end()
                                            ? std::string{"unknown"}
                                            : guard->second.expression;
                const auto caller_guard = combine_context_guards(current.accumulated_guard, edge_guard);
                const bool edge_guard_complete = guard != owner.graph->operation_guards.end() &&
                                                 guard->second.complete &&
                                                 !call_reachability_unknown &&
                                                 !edge_guard.starts_with("unknown") &&
                                                 !caller_guard.starts_with("unknown");
                const bool binding_unresolved = current.binding_unresolved || residual_target ||
                                                call_reachability_unknown ||
                                                guard == owner.graph->operation_guards.end() ||
                                                !edge_guard_complete;
                std::vector<std::optional<StorageLocation>> mapped_bases;
                bool object_mapping_incomplete = false;
                if (current.object_storage) {
                    std::set<std::string> active_calls;
                    auto nested_policy = policy.query;
                    nested_policy.maximum_visited_states = policy.query.maximum_visited_states - result.visited_states;
                    const auto mapped_base = resolve_call_input_locked(
                        owner, GlobalDfgLocation{*current.object_storage, false, {}}, nested_policy, active_calls,
                        context_chain.size());
                    if (!mapped_base) {
                        object_mapping_incomplete = true;
                        mark_incomplete("context_object_binding_failed");
                        mapped_bases.push_back(std::nullopt);
                    } else {
                        const auto remaining_states = policy.query.maximum_visited_states -
                            std::min(result.visited_states, policy.query.maximum_visited_states);
                        if (mapped_base->visited_states > remaining_states) {
                            result.visited_states = policy.query.maximum_visited_states;
                            object_mapping_incomplete = true;
                            mark_incomplete("context_visited_state_budget");
                        } else {
                            result.visited_states += mapped_base->visited_states;
                        }
                        object_mapping_incomplete = object_mapping_incomplete ||
                                                    mapped_base->has_unresolved_remainder;
                        if (mapped_base->has_unresolved_remainder)
                            mark_incomplete(mapped_base->incomplete_reason.empty()
                                                ? "context_object_binding_incomplete"
                                                : mapped_base->incomplete_reason);
                        for (const auto& alternative : mapped_base->alternatives) {
                            if (!alternative.value.storage) {
                                mapped_bases.push_back(std::nullopt);
                                continue;
                            }
                            mapped_bases.push_back(*alternative.value.storage);
                        }
                        if (mapped_bases.empty())
                            mapped_bases.push_back(std::nullopt);
                    }
                } else {
                    mapped_bases.push_back(std::nullopt);
                }

                std::set<std::string> unique_mapped_bases;
                bool saw_missing_mapped_base = false;
                for (const auto& mapped_base : mapped_bases) {
                    if (!mapped_base) {
                        if (saw_missing_mapped_base)
                            continue;
                        saw_missing_mapped_base = true;
                    }
                    if (mapped_base && !unique_mapped_bases.insert(storage_key(*mapped_base)).second)
                        continue;
                    std::string state_key = current.function_key + "/" + site + "/" + caller_guard + "/" +
                                            (mapped_base ? storage_key(*mapped_base) : "no-object");
                    if (!visited.insert(state_key).second)
                        continue;
                    bool edge_object_tag_proven = false;
                    bool edge_binding_unresolved = binding_unresolved || object_mapping_incomplete || !mapped_base;
                    if (mapped_base && edge_guard_complete) {
                        for (const auto& candidate_access : owner.graph->memory_accesses) {
                            if (candidate_access.is_write || candidate_access.normalized_base != mapped_base ||
                                !candidate_access.content_value)
                                continue;
                            const auto loaded_value = find_value(*owner.graph, *candidate_access.content_value);
                            if (loaded_value == owner.graph->values.end() || !loaded_value->storage ||
                                edge_guard.find(storage_key(*loaded_value->storage)) == std::string::npos)
                                continue;
                            edge_object_tag_proven = true;
                            edge_binding_unresolved = edge_binding_unresolved ||
                                memory_observation_may_be_stale(*owner.graph, candidate_access,
                                                                owner.boundary->operation);
                        }
                    }
                    const bool object_binding_proven = current.object_binding_proven || edge_object_tag_proven;
                    const auto local_guard_result = local_guard == found->second->operation_guards.end()
                                                        ? GlobalDfgGuardResult{}
                                                        : local_guard->second;
                    auto edge_compatibility = GlobalDfgContextCompatibility::unknown;
                    if (access->normalized_base && mapped_base)
                        edge_compatibility = compare_context_guards(
                            *found->second, *access->normalized_base, local_guard_result, *owner.graph,
                            *mapped_base, edge_guard, edge_guard_complete);
                    // The root query has no prior call frame, so its first proven edge becomes the accumulated
                    // state; later frames combine with it and cannot erase an earlier Unknown result.
                    const auto compatibility = current.call_chain.empty()
                                                   ? edge_compatibility
                                                   : merge_compatibility(current.compatibility, edge_compatibility);
                    if (compatibility == GlobalDfgContextCompatibility::incompatible) {
                        ++result.filtered_incompatible_contexts;
                        continue;
                    }
                    if (result.contexts.size() >= policy.maximum_contexts) {
                        mark_incomplete("context_count_budget");
                        break;
                    }
                    GlobalDfgContextualAccess context;
                    context.function = function;
                    context.memory_access = memory_access;
                    context.call_chain = context_chain;
                    context.caller_guard = caller_guard;
                    context.local_guard = local_guard_result;
                    context.compatibility = compatibility;
                    context.object_binding_proven = object_binding_proven;
                    context.unresolved_context = edge_binding_unresolved;
                    context.graph_version = found->second->graph_version;
                    context.target_snapshot_version = target_snapshot_version_;
                    result.contexts.push_back(std::move(context));
                    pending.push_back(PendingContextState{
                        function_key(owner.graph->function), std::move(context_chain), caller_guard, mapped_base,
                        current.guard_complete && edge_guard_complete, object_binding_proven,
                        edge_binding_unresolved, compatibility});
                }
            }
            if (result.incomplete && result.visited_states >= policy.query.maximum_visited_states)
                break;
        }
        if (!pending.empty())
            mark_incomplete("context_traversal_truncated");
        span.attribute("recode.global_dfg.graph_version", static_cast<std::int64_t>(found->second->graph_version));
        span.attribute("recode.global_dfg.target_snapshot_version",
                       static_cast<std::int64_t>(result.target_snapshot_version));
        span.attribute("recode.global_dfg.context_count", static_cast<std::int64_t>(result.contexts.size()));
        span.attribute("recode.global_dfg.filtered_incompatible_context_count",
                       static_cast<std::int64_t>(result.filtered_incompatible_contexts));
        span.attribute("recode.global_dfg.context_cycle_edges_widened",
                       static_cast<std::int64_t>(result.cycle_edges_widened));
        span.attribute("recode.global_dfg.context_visited_states", static_cast<std::int64_t>(result.visited_states));
        span.attribute("recode.global_dfg.context_budget_hit", result.incomplete);
        span.attribute("recode.global_dfg.incomplete_reason", result.incomplete_reason);
        span.result(result.incomplete ? "partial" : "ok");
        return result;
    }

    /// Finds local tag comparisons that guard field accesses through the same machine-derived base expression.
    /// @param candidate Base storage and byte range defining the object-family search.
    /// @param policy Explicit state, context, and alias budgets.
    /// @return Evidence with operation provenance; shared field layout remains a hypothesis only.
    [[nodiscard]] GlobalDfgDiscriminatorEvidenceResult
    analyze_discriminator(GlobalDfgObjectFamilyCandidate candidate, GlobalDfgQueryPolicy policy = {}) const override {
        telemetry::Span span{"global_dfg.query.analyze_discriminator", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        annotate_query_identity(span, candidate.function);
        std::shared_lock lock{mutex_};
        GlobalDfgDiscriminatorEvidenceResult result;
        result.target_snapshot_version = target_snapshot_version_;
        const auto found = functions_.find(function_key(candidate.function));
        if (found == functions_.end() || candidate.end_field_offset <= candidate.first_field_offset) {
            result.incomplete = true;
            result.incomplete_reason = found == functions_.end() ? "candidate_graph_unavailable"
                                                                  : "invalid_field_range";
            span.result("partial");
            return result;
        }
        result.graph_version = found->second->graph_version;
        if ((candidate.graph_version && *candidate.graph_version != result.graph_version) ||
            (policy.expected_graph_version && *policy.expected_graph_version != result.graph_version) ||
            (policy.expected_target_snapshot_version &&
             *policy.expected_target_snapshot_version != result.target_snapshot_version)) {
            result.incomplete = true;
            result.incomplete_reason = "stale_query_revision";
            span.attribute("recode.global_dfg.graph_version", static_cast<std::int64_t>(result.graph_version));
            span.attribute("recode.global_dfg.target_snapshot_version",
                           static_cast<std::int64_t>(result.target_snapshot_version));
            span.attribute("recode.global_dfg.incomplete_reason", result.incomplete_reason);
            span.result("partial");
            return result;
        }
        const auto& graph = *found->second;
        std::size_t examined = 0U;
        for (const auto& field_access : graph.memory_accesses) {
            if (examined++ >= policy.maximum_visited_states) {
                result.incomplete = true;
                result.incomplete_reason = "discriminator_visited_state_budget";
                break;
            }
            if (!field_access.normalized_base || *field_access.normalized_base != candidate.base_storage ||
                !field_access.normalized_offset || *field_access.normalized_offset < candidate.first_field_offset ||
                *field_access.normalized_offset >= candidate.end_field_offset)
                continue;
            const auto field_guard = graph.operation_guards.find(field_access.operation);
            if (field_guard == graph.operation_guards.end())
                continue;
            // A condition printed inside a widened loop predicate is one observed route, not a condition that
            // holds for every execution reaching this access. Only exact, complete local guards may establish a
            // discriminator equality; retaining an attractive equality substring would invent a variant.
            const bool exact_local_guard = field_guard->second.complete &&
                                           field_guard->second.precision == GlobalDfgGuardPrecision::exact_under_cfg;
            const auto local_constraints = exact_local_guard
                                               ? guard_tag_constraints(
                                                     graph, candidate.base_storage, field_guard->second.expression)
                                               : std::vector<GuardTagConstraint>{};
            // A candidate tag that reaches a disjunctive or unsupported predicate cannot be silently treated as
            // an untagged access: Boolean simplification must not erase uncertainty about object identity.
            const bool candidate_tag_in_guard = std::ranges::any_of(graph.memory_accesses, [&](const auto& access) {
                if (access.is_write || access.operation >= field_access.operation ||
                    access.normalized_base != candidate.base_storage || !access.content_value)
                    return false;
                const auto value = find_value(graph, *access.content_value);
                return value != graph.values.end() && value->storage &&
                       field_guard->second.expression.find(storage_key(*value->storage)) != std::string::npos;
            });
            bool local_discriminator_evidence_added = false;
            std::set<std::pair<std::int64_t, std::uint64_t>> emitted_local_tags;
            for (const auto& constraint : local_constraints) {
                // A positive exact equality identifies a variant. Inequalities and ranges remain useful CFG facts,
                // but they cannot name one concrete class discriminator value without solving their path context.
                if (!constraint.equality ||
                    !emitted_local_tags.emplace(constraint.field_offset, constraint.value).second)
                    continue;
                const auto tag_access = std::ranges::find_if(graph.memory_accesses, [&](const auto& access) {
                    if (access.is_write || access.normalized_base != candidate.base_storage ||
                        access.normalized_offset != constraint.field_offset || !access.content_value)
                        return false;
                    const auto value = find_value(graph, *access.content_value);
                    if (value == graph.values.end() || !value->storage)
                        return false;
                    const auto exact_equality = guard_value_key(graph, value->id) + " == const:" +
                                                std::to_string(constraint.value) + ":";
                    return field_guard->second.expression.find(exact_equality) != std::string::npos;
                });
                if (tag_access == graph.memory_accesses.end())
                    continue;
                const auto tag_value = find_value(graph, *tag_access->content_value);
                const auto tag_load = find_operation(graph, tag_access->operation);
                if (tag_value == graph.values.end() || !tag_value->storage || tag_load == graph.operations.end())
                    continue;
                const auto tag_token = guard_value_key(graph, tag_value->id);
                const auto comparison_text = tag_token + " == const:" + std::to_string(constraint.value) + ":";
                const auto comparison = std::ranges::find_if(graph.operations, [&](const auto& operation) {
                    if (operation.low_pcode.opcode != PcodeOpcode::int_equal ||
                        operation.low_pcode.inputs.size() < 2U || operation.inputs.size() < 2U ||
                        field_guard->second.expression.find(comparison_text) == std::string::npos)
                        return false;
                    const auto& left = operation.low_pcode.inputs[0];
                    const auto& right = operation.low_pcode.inputs[1];
                    return (operation.inputs[0] == tag_value->id && right.space.name() == "const" &&
                            right.offset == constraint.value) ||
                           (operation.inputs[1] == tag_value->id && left.space.name() == "const" &&
                            left.offset == constraint.value);
                });
                if (comparison == graph.operations.end())
                    continue;
                if (memory_observation_may_be_stale(graph, *tag_access, field_access.operation)) {
                    // Keep the historical branch fact available in the CFG, but do not interpret a later field
                    // read as evidence that the old discriminator value still occupies memory.
                    result.incomplete = true;
                    if (result.incomplete_reason.empty())
                        result.incomplete_reason = "stale_local_discriminator_evidence";
                    continue;
                }
                GlobalDfgDiscriminatorEvidence evidence;
                evidence.function = graph.function;
                evidence.field_access = field_access.id;
                evidence.discriminator_access = tag_access->id;
                evidence.discriminator_function = graph.function;
                evidence.discriminator_value = constraint.value;
                evidence.discriminator_offset = constraint.field_offset;
                evidence.guard = field_guard->second.expression;
                evidence.same_object_proven = true;
                evidence.contextual = false;
                evidence.provenance.push_back(GlobalDfgNodeRef{graph.function, graph.graph_version,
                                                               tag_load->id, true});
                evidence.provenance.push_back(GlobalDfgNodeRef{graph.function, graph.graph_version,
                                                               comparison->id, true});
                evidence.provenance.push_back(GlobalDfgNodeRef{graph.function, graph.graph_version,
                                                               field_access.operation, true});
                evidence.context_call_chain.clear();
                result.evidence.push_back(std::move(evidence));
                local_discriminator_evidence_added = true;
            }
            if (candidate_tag_in_guard && !local_discriminator_evidence_added) {
                result.incomplete = true;
                if (result.incomplete_reason.empty())
                    result.incomplete_reason = "unclassified_local_discriminator_guard";
            }

            // A locally unconditional access may still have caller-specific tag evidence. Translate only when the
            // callee's base register resolves to the exact caller storage that its guarded tag LOAD used.
            if (field_access.normalized_base) {
                const auto callers = incoming_calls_.find(function_key(graph.function));
                if (callers != incoming_calls_.end()) {
                    for (const auto& site : callers->second) {
                        if (examined++ >= policy.maximum_visited_states) {
                            result.incomplete = true;
                            result.incomplete_reason = "discriminator_visited_state_budget";
                            break;
                        }
                        const auto call = locate_call_locked(site);
                        if (!call.boundary || !call.graph)
                            continue;
                        const auto [targets, residual, target_revision] = target_keys_locked(site, *call.boundary);
                        static_cast<void>(target_revision);
                        if (std::ranges::find(targets, function_key(graph.function)) == targets.end())
                            continue;
                        const auto call_guard = call.graph->operation_guards.find(call.boundary->operation);
                        if (call_guard == call.graph->operation_guards.end() ||
                            call_guard->second.expression == "true")
                            continue;
                        if (!call_guard->second.complete || residual)
                            result.incomplete = true;

                        std::set<std::string> active_calls;
                        const auto mapped_base = resolve_call_input_locked(
                            call, GlobalDfgLocation{*field_access.normalized_base, false, {}}, policy, active_calls, 0U);
                        if (!mapped_base || mapped_base->has_unresolved_remainder) {
                            result.incomplete = true;
                            continue;
                        }
                        for (const auto& binding : mapped_base->alternatives) {
                            if (!binding.value.storage)
                                continue;
                            const auto& caller_base = *binding.value.storage;
                            for (const auto& tag_access : call.graph->memory_accesses) {
                                if (tag_access.is_write || !tag_access.normalized_base ||
                                    *tag_access.normalized_base != caller_base || !tag_access.content_value)
                                    continue;
                                const auto tag_value = std::ranges::find(call.graph->values, *tag_access.content_value,
                                                                        &GlobalDfgValue::id);
                                if (tag_value == call.graph->values.end() || !tag_value->storage ||
                                    call_guard->second.expression.find(storage_key(*tag_value->storage)) ==
                                        std::string::npos)
                                    continue;
                                const auto tag_load = std::ranges::find(call.graph->operations, tag_access.operation,
                                                                        &GlobalDfgOperation::id);
                                if (tag_load == call.graph->operations.end() ||
                                    tag_load->id >= call.boundary->operation)
                                    continue;
                                if (caller_base != *field_access.normalized_base)
                                    continue;
                                const auto guard_compatibility = compare_context_guards(
                                    graph, *field_access.normalized_base, field_guard->second, *call.graph, caller_base,
                                    call_guard->second.expression, call_guard->second.complete && !residual);
                                if (guard_compatibility == GlobalDfgContextCompatibility::incompatible) {
                                    // A caller's exact tag cannot reach a field block requiring a contradictory value.
                                    continue;
                                }
                                if (guard_compatibility == GlobalDfgContextCompatibility::unknown &&
                                    (!field_guard->second.complete || !call_guard->second.complete || residual ||
                                     field_guard->second.expression.find("||") != std::string::npos ||
                                     call_guard->second.expression.find("||") != std::string::npos)) {
                                    result.incomplete = true;
                                    continue;
                                }
                                if (memory_observation_may_be_stale(*call.graph, tag_access,
                                                                    call.boundary->operation)) {
                                    result.incomplete = true;
                                    continue;
                                }
                                if (contextual_memory_observation_may_be_stale(tag_access, graph, field_access)) {
                                    result.incomplete = true;
                                    continue;
                                }
                                for (const auto& comparison : call.graph->operations) {
                                    const auto opcode = comparison.low_pcode.opcode;
                                    if (opcode != PcodeOpcode::int_equal && opcode != PcodeOpcode::int_not_equal &&
                                        opcode != PcodeOpcode::int_sless && opcode != PcodeOpcode::int_less)
                                        continue;
                                    const auto& inputs = comparison.low_pcode.inputs;
                                    if (inputs.size() < 2U)
                                        continue;
                                    const bool reads_tag = comparison.inputs.size() >= 2U &&
                                                           (comparison.inputs[0] == tag_value->id ||
                                                            comparison.inputs[1] == tag_value->id);
                                    const auto constant_input = inputs[0].space.name() == "const"
                                                                    ? std::optional<StorageLocation>{inputs[0]}
                                                                    : inputs[1].space.name() == "const"
                                                                          ? std::optional<StorageLocation>{inputs[1]}
                                                                          : std::nullopt;
                                    if (!reads_tag || !constant_input ||
                                        comparison.id >= call.boundary->operation)
                                        continue;
                                    const auto relation = opcode == PcodeOpcode::int_not_equal ? " != "
                                                          : opcode == PcodeOpcode::int_sless ? " <s "
                                                          : opcode == PcodeOpcode::int_less  ? " <u "
                                                                                             : " == ";
                                    const auto comparison_text = guard_value_key(*call.graph,
                                                                                 comparison.inputs[0]) +
                                                                 relation +
                                                                 guard_value_key(*call.graph,
                                                                                 comparison.inputs[1]);
                                    if (call_guard->second.expression.find(comparison_text) == std::string::npos)
                                        continue;

                                    GlobalDfgDiscriminatorEvidence evidence;
                                    evidence.function = graph.function;
                                    evidence.field_access = field_access.id;
                                    evidence.discriminator_access = tag_access.id;
                                    evidence.discriminator_function = call.graph->function;
                                    evidence.discriminator_value = constant_input->offset;
                                    evidence.discriminator_offset = tag_access.normalized_offset;
                                    evidence.guard = call_guard->second.expression;
                                    evidence.same_object_proven = caller_base == *field_access.normalized_base;
                                    evidence.contextual = true;
                                    evidence.context_call_chain.push_back(site);
                                    evidence.provenance.push_back(GlobalDfgNodeRef{call.graph->function,
                                                                                   call.graph->graph_version,
                                                                                   tag_load->id, true});
                                    evidence.provenance.push_back(GlobalDfgNodeRef{call.graph->function,
                                                                                   call.graph->graph_version,
                                                                                   comparison.id, true});
                                    evidence.provenance.push_back(GlobalDfgNodeRef{call.graph->function,
                                                                                   call.graph->graph_version,
                                                                                   call.boundary->operation, true});
                                    evidence.provenance.push_back(GlobalDfgNodeRef{graph.function,
                                                                                   graph.graph_version,
                                                                                   field_access.operation, true});
                                    if (!evidence.same_object_proven)
                                        result.incomplete = true;
                                    result.evidence.push_back(std::move(evidence));
                                }
                            }
                        }
                    }
                }
            }
        }

        // Repeated access to the same byte range under distinct caller tag values is layout evidence only.
        std::map<std::int64_t, std::set<std::uint64_t>> contextual_tags_by_field;
        std::map<std::int64_t, std::vector<GlobalDfgNodeRef>> contextual_provenance_by_field;
        for (const auto& evidence : result.evidence) {
            if (!evidence.contextual || !evidence.same_object_proven || !evidence.discriminator_value)
                continue;
            const auto access = find_memory_access(graph, evidence.field_access);
            if (access == graph.memory_accesses.end() || !access->normalized_offset)
                continue;
            contextual_tags_by_field[*access->normalized_offset].insert(*evidence.discriminator_value);
            auto& provenance = contextual_provenance_by_field[*access->normalized_offset];
            provenance.insert(provenance.end(), evidence.provenance.begin(), evidence.provenance.end());
        }
        for (auto& [field_offset, tag_values] : contextual_tags_by_field) {
            if (tag_values.size() < 2U)
                continue;
            GlobalDfgSharedLayoutHypothesis hypothesis;
            hypothesis.function = graph.function;
            hypothesis.base_storage = candidate.base_storage;
            hypothesis.common_field_offsets.push_back(field_offset);
            hypothesis.discriminator_values.assign(tag_values.begin(), tag_values.end());
            hypothesis.provenance = std::move(contextual_provenance_by_field[field_offset]);
            hypothesis.proves_inheritance = false;
            result.shared_layout_hypotheses.push_back(std::move(hypothesis));
        }
        span.attribute("recode.global_dfg.discriminator_evidence_count",
                       static_cast<std::int64_t>(result.evidence.size()));
        span.attribute("recode.global_dfg.shared_layout_hypothesis_count",
                       static_cast<std::int64_t>(result.shared_layout_hypotheses.size()));
        span.attribute("recode.global_dfg.graph_version", static_cast<std::int64_t>(result.graph_version));
        span.attribute("recode.global_dfg.target_snapshot_version",
                       static_cast<std::int64_t>(result.target_snapshot_version));
        span.attribute("recode.global_dfg.visited_states", static_cast<std::int64_t>(examined));
        span.attribute("recode.global_dfg.incomplete_reason", result.incomplete_reason);
        span.attribute("recode.global_dfg.evidence_incomplete", result.incomplete);
        span.result(result.incomplete ? "partial" : "ok");
        return result;
    }

private:
    /// Resolves one bit-range query using canonical operations, existing slice context, and bounded value states.
    /// @param origin Persistent value and optional least-significant-bit selection.
    /// @param policy Shared query limits and non-payload dependency switches.
    /// @param forward Selects consumers when true and origins when false.
    /// @return Semantic transitions with range mappings, guards, and canonical operation witnesses.
    [[nodiscard]] GlobalDfgValueFlowResult value_flow_locked(GlobalDfgValueFlowOrigin origin,
                                                             const GlobalDfgValueFlowPolicy& policy,
                                                             bool forward) const;

    /// Replaces one target overlay and refreshes only the reverse edges owned by that transfer.
    /// @param call_site Stable boundary identity that owns the new target set.
    /// @param candidates Function identities supplied by an in-process caller.
    /// @param candidate_entries Function entry addresses supplied by external analysis.
    /// @param residual_unknown_target True when an unlisted target/effect can still occur.
    /// @param source_change_sequence Ordered producer watermark to retain, or empty for legacy unordered updates.
    /// @return New target-set revision and the number of reverse caller links changed.
    /// @pre The caller holds the graph-state mutex and has serialized publication.
    [[nodiscard]] std::pair<std::uint64_t, std::size_t> publish_call_target_set_locked(
        std::string_view call_site, std::vector<FunctionKey> candidates, std::vector<Address> candidate_entries,
        bool residual_unknown_target, std::optional<std::uint64_t> source_change_sequence = {}) {
        auto& target_set = target_sets_[std::string{call_site}];
        target_set.candidates = std::move(candidates);
        target_set.candidate_entries = std::move(candidate_entries);
        target_set.residual_unknown = residual_unknown_target;
        target_set.source_change_sequence = source_change_sequence;
        target_set.version = ++next_target_revision_;
        const auto reverse_link_delta = refresh_incoming_site_locked(call_site);
        ++target_snapshot_version_;
        return {target_set.version, reverse_link_delta};
    }

    /// Checks sequence ordering and exact-payload replay for one serialized target-row mutation.
    /// @param call_site Stable call boundary whose current target row is protected by the caller-held graph mutex.
    /// @param candidates Canonicalized in-process function targets requested by the producer.
    /// @param candidate_entries Address-only targets requested by the producer.
    /// @param residual_unknown_target Whether unlisted target effects remain possible.
    /// @param source_change_sequence Optional producer sequence; absent values preserve legacy overwrite semantics.
    /// @return Current row revision for an idempotent replay or unchanged higher-sequence payload; empty when publish
    ///         must proceed. A failed result identifies a stale or conflicting sequence without changing target facts.
    [[nodiscard]] Result<std::optional<std::uint64_t>> inspect_target_sequence_locked(
        std::string_view call_site, const std::vector<FunctionKey>& candidates,
        const std::vector<Address>& candidate_entries, bool residual_unknown_target,
        std::optional<std::uint64_t> source_change_sequence) {
        if (!source_change_sequence)
            return std::optional<std::uint64_t>{};
        const auto current = target_sets_.find(std::string{call_site});
        if (current == target_sets_.end() || !current->second.source_change_sequence)
            return std::optional<std::uint64_t>{};

        const auto previous_sequence = *current->second.source_change_sequence;
        const bool identical_payload = same_target_payload(current->second, candidates, candidate_entries,
                                                           residual_unknown_target);
        if (*source_change_sequence < previous_sequence ||
            (*source_change_sequence == previous_sequence && !identical_payload)) {
            return std::unexpected(Error::make(
                DiagnosticCode::conflict,
                "Call target producer sequence is stale or was reused for different target facts",
                "Read the current call-target snapshot and publish a changed target set with a larger producer sequence."));
        }
        if (*source_change_sequence == previous_sequence || identical_payload) {
            // A newer sequence may attest unchanged facts; advance only its watermark without invalidating semantic
            // consumers whose target membership and completeness did not change.
            current->second.source_change_sequence = source_change_sequence;
            return std::optional<std::uint64_t>{current->second.version};
        }
        return std::optional<std::uint64_t>{};
    }

    /// Compares target membership independent of producer vector ordering.
    /// @param current Previously published target row protected by the graph-state mutex.
    /// @param candidates Proposed function targets.
    /// @param candidate_entries Proposed address-only targets.
    /// @param residual_unknown_target Proposed residual-target completeness bit.
    /// @return True only when candidate identities, entry addresses, and residual state all match exactly as sets.
    [[nodiscard]] static bool same_target_payload(const CallTargetSet& current,
                                                  const std::vector<FunctionKey>& candidates,
                                                  const std::vector<Address>& candidate_entries,
                                                  bool residual_unknown_target) {
        if (current.residual_unknown != residual_unknown_target)
            return false;
        std::vector<std::string> current_keys;
        std::vector<std::string> proposed_keys;
        current_keys.reserve(current.candidates.size());
        proposed_keys.reserve(candidates.size());
        for (const auto& function : current.candidates)
            current_keys.push_back(function_key(function));
        for (const auto& function : candidates)
            proposed_keys.push_back(function_key(function));
        std::ranges::sort(current_keys);
        std::ranges::sort(proposed_keys);
        if (current_keys != proposed_keys)
            return false;
        auto current_entries = current.candidate_entries;
        auto proposed_entries = candidate_entries;
        std::ranges::sort(current_entries);
        std::ranges::sort(proposed_entries);
        return current_entries == proposed_entries;
    }

    /// Reserves a globally unique graph revision no lower than the caller's source body revision.
    /// @param minimum_revision Minimum requested source revision.
    /// @return Unique revision used to scope IDs in the next built graph.
    std::uint64_t reserve_graph_version(std::uint64_t minimum_revision) {
        auto current = next_graph_version_.load(std::memory_order_relaxed);
        while (true) {
            auto selected = std::max(current, minimum_revision);
            if (next_graph_version_.compare_exchange_weak(current, selected + 1U, std::memory_order_relaxed))
                return selected;
        }
    }

    /// Returns a bounded typed diagnostic for a missing function graph.
    /// @return Resource diagnostic suitable for service and RPC error translation.
    [[nodiscard]] static Error missing_function_error() {
        return Error::make(DiagnosticCode::resource_unavailable,
                           "Global DFG function graph is not installed",
                           "Build the exact function from a Low P-code snapshot before querying it.");
    }

    /// Returns a bounded typed diagnostic for a missing call boundary.
    /// @return Resource diagnostic suitable for service and RPC error translation.
    [[nodiscard]] static Error missing_call_error() {
        return Error::make(DiagnosticCode::resource_unavailable,
                           "Global DFG call boundary is not installed",
                           "Use a call-site ID from an installed local function graph.");
    }

    /// Returns a bounded typed diagnostic for an absent operation identity.
    /// @return Input diagnostic suitable for service and RPC error translation.
    [[nodiscard]] static Error missing_operation_error() {
        return Error::make(DiagnosticCode::invalid_argument,
                           "Global DFG operation identity is not present in this graph",
                           "Use an operation ID from the exact graph revision returned by the service.");
    }

    /// Returns a bounded typed diagnostic for an absent memory-access identity.
    /// @return Input diagnostic suitable for service and RPC error translation.
    [[nodiscard]] static Error missing_access_error() {
        return Error::make(DiagnosticCode::invalid_argument,
                           "Global DFG memory access identity is not present in this graph",
                           "Use a memory access ID from the exact local graph returned by the service.");
    }

    /// Creates an actionable diagnostic when a caller's immutable graph or target handle is stale.
    /// @param revision_kind Stable revision category exposed by the query contract.
    /// @param expected Revision captured when the caller retained its node or snapshot handle.
    /// @param actual Current revision used by the service at query entry.
    /// @return Invalid-argument diagnostic that prevents silent reinterpretation of stale identities.
    [[nodiscard]] static Error stale_revision_error(std::string_view revision_kind, std::uint64_t expected,
                                                    std::uint64_t actual) {
        return Error::make(DiagnosticCode::invalid_argument,
                           "Global DFG query references a stale " + std::string{revision_kind} + " revision",
                           "Refresh the graph or call-target snapshot; expected revision " +
                               std::to_string(expected) + ", current revision is " + std::to_string(actual) + ".");
    }

    /// Computes the blocks executable from this graph's explicit synthetic entry edges.
    /// @param graph Immutable local CFG whose reachable block identities are requested.
    /// @return Stable block IDs reachable by following known in-function CFG edge destinations.
    /// @post Unknown and external destinations are not invented as local blocks; callers retain CFG uncertainty.
    [[nodiscard]] static std::unordered_set<GlobalDfgId> reachable_block_ids(
        const GlobalDfgLocalGraph& graph) {
        std::unordered_map<GlobalDfgId, std::vector<GlobalDfgId>> successors;
        std::deque<GlobalDfgId> pending;
        for (const auto& edge : graph.cfg_edges) {
            if (!edge.destination || *edge.destination == 0U || *edge.destination > graph.blocks.size())
                continue;
            if (edge.source == 0U)
                pending.push_back(*edge.destination);
            else if (edge.source <= graph.blocks.size())
                successors[edge.source].push_back(*edge.destination);
        }

        std::unordered_set<GlobalDfgId> reachable;
        while (!pending.empty()) {
            const auto block = pending.front();
            pending.pop_front();
            if (!reachable.insert(block).second)
                continue;
            if (const auto found = successors.find(block); found != successors.end())
                pending.insert(pending.end(), found->second.begin(), found->second.end());
        }
        return reachable;
    }

    /// Converts a proof category into its stable low-cardinality telemetry spelling.
    /// @param state Proof category selected by a local or effective input query.
    /// @return Stable category text safe for logs and spans.
    [[nodiscard]] static std::string_view proof_name(GlobalDfgProofState state) {
        switch (state) {
            case GlobalDfgProofState::proven_no:
                return "proven_no";
            case GlobalDfgProofState::may:
                return "may";
            case GlobalDfgProofState::must:
                return "must";
            case GlobalDfgProofState::unknown:
                return "unknown";
        }
        return "unknown";
    }

    /// Captures only call-target and callee-graph revisions reachable from one root graph.
    /// @param root Immutable function graph whose point query will be cached.
    /// @return Deterministic dependency signature; unrelated graph and target edits do not invalidate this query.
    [[nodiscard]] std::string target_dependency_signature_locked(const GlobalDfgLocalGraph& root) const {
        constexpr std::size_t maximum_dependency_functions = 16384U;
        std::set<std::string> visited;
        std::deque<std::string> pending{function_key(root.function)};
        std::string signature;
        const auto append = [&](std::string_view value) {
            signature.append(std::to_string(value.size()));
            signature.push_back(':');
            signature.append(value);
            signature.push_back(';');
        };

        while (!pending.empty()) {
            auto function = std::move(pending.front());
            pending.pop_front();
            if (!visited.insert(function).second)
                continue;
            if (visited.size() > maximum_dependency_functions) {
                // A pathological closure is still correct: the global revision becomes a conservative cache key.
                append("dependency_overflow");
                append(std::to_string(target_snapshot_version_));
                return signature;
            }
            const auto graph = functions_.find(function);
            if (graph == functions_.end()) {
                append("missing_function");
                append(function);
                continue;
            }

            append("function");
            append(function);
            append(std::to_string(graph->second->graph_version));
            for (const auto& boundary : graph->second->call_boundaries) {
                const auto [targets, residual, revision] = target_keys_locked(boundary.id, boundary);
                append("call");
                append(boundary.id);
                append(std::to_string(revision));
                append(residual ? "residual" : "exhaustive");
                for (const auto& target : targets) {
                    append(target);
                    pending.push_back(target);
                }
            }
        }
        return signature;
    }

    /// Builds a cache key that pins every query input and only its transitive call-target dependency closure.
    /// @param graph Immutable local graph whose operation/value IDs are queried.
    /// @param point Version-local operation and before/after position.
    /// @param location Exact storage or memory-content request.
    /// @param policy State, call-depth, alias, pointer, exit, and unknown-remainder options.
    /// @param target_dependencies Deterministic revision signature for reachable target links and callee graphs.
    /// @return Unambiguous value key; unrelated graph and target publications preserve reusable entries.
    [[nodiscard]] static std::string resolution_cache_key(
        const GlobalDfgLocalGraph& graph, const GlobalDfgProgramPoint& point,
        const GlobalDfgLocation& location, const GlobalDfgQueryPolicy& policy,
        std::string_view target_dependencies) {
        const auto memory_space = location.memory_space ? location.memory_space->name() : std::string{};
        return std::to_string(function_key(graph.function).size()) + ":" + function_key(graph.function) + "/" +
               std::to_string(graph.graph_version) + "/" + std::to_string(target_dependencies.size()) + ":" +
               std::string{target_dependencies} + "/" +
               std::to_string(point.operation) + "/" +
               std::to_string(static_cast<unsigned>(point.position)) + "/" + storage_key(location.storage) + "/" +
               std::to_string(location.memory_contents) + "/" + std::to_string(memory_space.size()) + ":" +
               memory_space + "/" + std::to_string(location.memory_base.has_value()) + "/" +
               (location.memory_base ? storage_key(*location.memory_base) : std::string{}) + "/" +
               std::to_string(location.memory_offset.value_or(0)) + "/" +
               std::to_string(policy.maximum_visited_states) + "/" +
               std::to_string(policy.maximum_call_depth) + "/" +
               std::to_string(policy.maximum_alias_candidates) + "/" +
               std::to_string(policy.maximum_pointer_dereference_depth) + "/" +
               std::to_string(static_cast<unsigned>(policy.exit_policy)) + "/" +
               std::to_string(policy.include_unknown_remainders) + "/" +
               std::to_string(policy.expected_graph_version.value_or(0U)) + "/" +
               std::to_string(policy.expected_target_snapshot_version.value_or(0U));
    }

    /// Inserts one completed result into a fixed-capacity FIFO cache for repeated point queries.
    /// @param key Fully versioned normalized query identity.
    /// @param result Completed value alternatives and their explicit incomplete status.
    /// @return No value; oldest cached point query is evicted when the fixed bound is reached.
    void cache_resolution(const std::string& key, const GlobalDfgResolutionResult& result) const {
        constexpr std::size_t maximum_cached_queries = 1024U;
        std::lock_guard cache_lock{resolution_cache_mutex_};
        if (resolution_cache_.contains(key))
            return;
        if (resolution_cache_order_.size() >= maximum_cached_queries) {
            resolution_cache_.erase(resolution_cache_order_.front());
            resolution_cache_order_.pop_front();
        }
        resolution_cache_order_.push_back(key);
        resolution_cache_.emplace(key, result);
    }

    /// Discards only call-target rows whose call sites disappeared with a replaced or removed graph.
    /// @return No value; target revisions for surviving call sites remain unchanged.
    void discard_orphaned_target_sets_locked() {
        std::set<std::string> live_sites;
        for (const auto& [key, graph] : functions_) {
            static_cast<void>(key);
            for (const auto& call : graph->call_boundaries)
                live_sites.insert(call.id);
        }
        std::erase_if(target_sets_, [&](const auto& entry) { return !live_sites.contains(entry.first); });
    }

    /// Invalidates explicit call-target facts owned by the graph whose body is about to be replaced.
    /// @param owner_key Canonical identity of the function being rebuilt.
    /// @return Number of call-site target overlays removed before publishing the replacement snapshot.
    [[nodiscard]] std::size_t invalidate_replaced_target_sets_locked(std::string_view owner_key) {
        const auto owner = functions_.find(std::string{owner_key});
        if (owner == functions_.end())
            return 0U;

        std::size_t invalidated = 0U;
        for (const auto& call : owner->second->call_boundaries)
            invalidated += target_sets_.erase(call.id);
        return invalidated;
    }

    /// Computes candidate keys and residual status from explicit identity/address overlays or direct targets.
    /// @param site Stable call-site identity to resolve.
    /// @param boundary Raw call boundary whose constant target may identify a known function.
    /// @return Deduplicated candidate function keys, residual uncertainty, and target revision.
    [[nodiscard]] std::tuple<std::vector<std::string>, bool, std::uint64_t>
    target_keys_locked(std::string_view site, const GlobalDfgCallBoundary& boundary) const {
        std::vector<std::string> keys;
        bool residual = true;
        std::uint64_t version = 0U;
        if (const auto updated = target_sets_.find(std::string{site}); updated != target_sets_.end()) {
            residual = updated->second.residual_unknown;
            version = updated->second.version;
            for (const auto& target : updated->second.candidates)
                keys.push_back(function_key(target));
            for (const auto& entry : updated->second.candidate_entries) {
                const auto indexed = functions_by_entry_.find(function_entry_key(entry.space.name(), entry.offset));
                if (indexed == functions_by_entry_.end()) {
                    // An externally discovered function may not have a decoded body yet; keep its effect unknown
                    // until graph publication makes this exact entry address resolvable.
                    residual = true;
                    continue;
                }
                keys.insert(keys.end(), indexed->second.begin(), indexed->second.end());
            }
            std::ranges::sort(keys);
            keys.erase(std::unique(keys.begin(), keys.end()), keys.end());
            return {std::move(keys), residual, version};
        }
        if (boundary.direct_target) {
            const auto target_space = boundary_target_space_locked(site);
            const auto indexed = functions_by_entry_.find(function_entry_key(target_space, *boundary.direct_target));
            if (indexed != functions_by_entry_.end())
                keys = indexed->second;
            residual = keys.empty();
        }
        std::ranges::sort(keys);
        keys.erase(std::unique(keys.begin(), keys.end()), keys.end());
        return {std::move(keys), residual, version};
    }

    /// Returns the code-space name of a raw direct target's owning call instruction.
    /// @param site Stable call-site identity whose graph supplies the address space.
    /// @return Code address-space name, or empty when the call owner cannot be located.
    [[nodiscard]] std::string boundary_target_space_locked(std::string_view site) const {
        const auto call = locate_call_locked(site);
        return call.boundary ? call.graph->function.entry.space.name() : std::string{};
    }

    /// Locates a call boundary through the stable inverse index while the service lock is held.
    /// @param site Stable call-site identity requested by a query or update.
    /// @return Owning immutable graph and its boundary pointer, or an empty location.
    [[nodiscard]] LocatedCall locate_call_locked(std::string_view site) const {
        const auto owner = call_site_owners_.find(std::string{site});
        if (owner == call_site_owners_.end())
            return {};
        const auto graph = functions_.find(owner->second);
        if (graph == functions_.end())
            return {};
        const auto index = graph->second->call_site_index.find(std::string{site});
        if (index == graph->second->call_site_index.end() || index->second >= graph->second->call_boundaries.size())
            return {};
        return LocatedCall{graph->second, &graph->second->call_boundaries[index->second]};
    }

    /// Indexes one absolute memory access so traversal can find overlapping locations without rescanning every graph.
    struct GlobalMemoryAccessIndexEntry final {
        /// Inclusive first byte of the constant-address memory interval.
        std::uint64_t first_byte{};
        /// Exclusive byte immediately after the interval.
        std::uint64_t end_byte{};
        /// Prefix maximum end used to skip ranges that cannot overlap a query's starting address.
        std::uint64_t prefix_max_end{};
        /// Canonical function-map key owning the immutable access record.
        std::string function_key;
        /// Stable ID of the graph-local LOAD or STORE operation.
        GlobalDfgId operation{};
        /// Stable access ID used to retrieve the access width and STORE content value.
        GlobalDfgId access_id{};
        /// True for a STORE, false for a LOAD.
        bool is_write{};
    };

    /// Rebuilds address, cross-function global-memory, and reverse-caller indexes after graph-set changes.
    /// @return No value; target-only updates use a bounded single-site delta instead of this full refresh.
    void rebuild_reverse_callers_locked() {
        functions_by_entry_.clear();
        call_site_owners_.clear();
        incoming_calls_.clear();
        incoming_targets_by_site_.clear();
        global_memory_accesses_by_space_.clear();
        for (const auto& [caller_key, graph] : functions_) {
            functions_by_entry_[function_entry_key(graph->function.entry.space.name(),
                                                   graph->function.entry.offset)]
                .push_back(caller_key);
            const auto reachable_blocks = reachable_blocks_for_global_memory(*graph);
            for (const auto& access : graph->memory_accesses) {
                if (!access.memory_space)
                    continue;
                if (reachable_blocks) {
                    const auto operation_position = graph->operation_index.find(access.operation);
                    if (operation_position == graph->operation_index.end() ||
                        !reachable_blocks->contains(graph->operations[operation_position->second].parent_block))
                        continue;
                }
                const auto interval = absolute_memory_interval(access);
                if (!interval)
                    continue;
                global_memory_accesses_by_space_[access.memory_space->name()].push_back(
                    GlobalMemoryAccessIndexEntry{interval->first, interval->second, 0U, caller_key,
                                                  access.operation, access.id, access.is_write});
            }
        }
        for (auto& [space_name, entries] : global_memory_accesses_by_space_) {
            static_cast<void>(space_name);
            std::ranges::sort(entries, [](const auto& left, const auto& right) {
                return std::tie(left.first_byte, left.end_byte, left.function_key, left.operation) <
                       std::tie(right.first_byte, right.end_byte, right.function_key, right.operation);
            });
            std::uint64_t prefix_max_end = 0U;
            for (auto& entry : entries) {
                prefix_max_end = std::max(prefix_max_end, entry.end_byte);
                entry.prefix_max_end = prefix_max_end;
            }
        }
        for (auto& [entry, function_keys] : functions_by_entry_) {
            static_cast<void>(entry);
            std::ranges::sort(function_keys);
        }
        for (const auto& [caller_key, graph] : functions_) {
            static_cast<void>(caller_key);
            for (const auto& boundary : graph->call_boundaries) {
                call_site_owners_.insert_or_assign(boundary.id, function_key(graph->function));
                auto [targets, residual, version] = target_keys_locked(boundary.id, boundary);
                static_cast<void>(residual);
                static_cast<void>(version);
                for (const auto& target : targets) {
                    incoming_calls_[target].push_back(boundary.id);
                    incoming_targets_by_site_[boundary.id].push_back(target);
                }
            }
        }
        for (auto& [target, sites] : incoming_calls_) {
            static_cast<void>(target);
            std::ranges::sort(sites);
            sites.erase(std::unique(sites.begin(), sites.end()), sites.end());
        }
    }

    /// Replaces reverse links for one updated target row and reports its bounded dependency delta.
    /// @param site Call boundary whose target set was just published.
    /// @return Number of caller-to-callee links added or removed for this one site.
    [[nodiscard]] std::size_t refresh_incoming_site_locked(std::string_view site) {
        const auto call = locate_call_locked(site);
        if (!call.boundary || !call.graph)
            return 0U;
        const auto [new_targets, residual, version] = target_keys_locked(site, *call.boundary);
        static_cast<void>(residual);
        static_cast<void>(version);
        const auto previous = incoming_targets_by_site_.find(std::string{site});
        const std::vector<std::string> empty;
        const auto& old_targets = previous == incoming_targets_by_site_.end() ? empty : previous->second;
        std::size_t changed = 0U;
        for (const auto& old_target : old_targets) {
            if (std::ranges::binary_search(new_targets, old_target))
                continue;
            const auto callers = incoming_calls_.find(old_target);
            if (callers == incoming_calls_.end())
                continue;
            std::erase(callers->second, std::string{site});
            if (callers->second.empty())
                incoming_calls_.erase(callers);
            ++changed;
        }
        for (const auto& new_target : new_targets) {
            if (std::ranges::binary_search(old_targets, new_target))
                continue;
            auto& callers = incoming_calls_[new_target];
            callers.push_back(std::string{site});
            std::ranges::sort(callers);
            callers.erase(std::unique(callers.begin(), callers.end()), callers.end());
            ++changed;
        }
        incoming_targets_by_site_.insert_or_assign(std::string{site}, new_targets);
        return changed;
    }

    /// Creates a portable symbolic value record for one persistent graph value.
    /// @param graph Immutable graph that owns the local value identity.
    /// @param value Persistent value record selected by the query.
    /// @return Symbolic result containing stable function, value, storage, and constant facts.
    [[nodiscard]] static GlobalDfgSymbolicValue symbolic_value(const GlobalDfgLocalGraph& graph,
                                                               const GlobalDfgValue& value) {
        GlobalDfgSymbolicValue symbolic;
        symbolic.kind = value.kind;
        symbolic.function = graph.function;
        symbolic.graph_version = graph.graph_version;
        symbolic.value_id = value.id;
        symbolic.storage = value.storage;
        symbolic.constant_value = value.constant_value;
        symbolic.detail = value.kind == GlobalDfgValueKind::local_entry ? "materialized local entry" : "local SSA value";
        if (value.kind == GlobalDfgValueKind::call_effect)
            symbolic.detail = "unresolved call effect";
        else if (value.kind == GlobalDfgValueKind::phi)
            symbolic.detail = "edge-indexed PHI";
        return symbolic;
    }

    /// Evaluates a finite constant-only SSA expression for safe concrete address substitution.
    /// @param graph Immutable graph that owns every visited SSA identity.
    /// @param value_id Value whose operation/PHI expression is checked.
    /// @param active_values Current recursion path used to reject cyclic PHIs.
    /// @return Exact unsigned bits for constants, copies, non-overflowing add/subtract, or equal constant PHIs.
    [[nodiscard]] static std::optional<std::uint64_t> evaluate_constant_value_locked(
        const GlobalDfgLocalGraph& graph, GlobalDfgId value_id, std::set<GlobalDfgId>& active_values) {
        if (!active_values.insert(value_id).second)
            return std::nullopt;
        const auto value = find_value(graph, value_id);
        if (value == graph.values.end()) {
            active_values.erase(value_id);
            return std::nullopt;
        }
        std::optional<std::uint64_t> result;
        if (value->kind == GlobalDfgValueKind::constant) {
            result = value->constant_value;
        } else if (value->kind == GlobalDfgValueKind::phi && !value->inputs.empty()) {
            bool equal_inputs = true;
            for (const auto input : value->inputs) {
                const auto input_value = evaluate_constant_value_locked(graph, input, active_values);
                if (!input_value || (result && result != input_value)) {
                    equal_inputs = false;
                    break;
                }
                result = input_value;
            }
            if (!equal_inputs)
                result.reset();
        } else if (value->kind == GlobalDfgValueKind::operation_output && value->defining_operation) {
            const auto operation = find_operation(graph, *value->defining_operation);
            if (operation != graph.operations.end() && operation->low_pcode.opcode == PcodeOpcode::copy &&
                operation->inputs.size() == 1U) {
                result = evaluate_constant_value_locked(graph, operation->inputs.front(), active_values);
            } else if (operation != graph.operations.end() && operation->inputs.size() == 2U &&
                       (operation->low_pcode.opcode == PcodeOpcode::int_add ||
                        operation->low_pcode.opcode == PcodeOpcode::int_sub)) {
                const auto left = evaluate_constant_value_locked(graph, operation->inputs[0], active_values);
                const auto right = evaluate_constant_value_locked(graph, operation->inputs[1], active_values);
                if (left && right) {
                    if (operation->low_pcode.opcode == PcodeOpcode::int_add &&
                        *left <= std::numeric_limits<std::uint64_t>::max() - *right)
                        result = *left + *right;
                    else if (operation->low_pcode.opcode == PcodeOpcode::int_sub && *left >= *right)
                        result = *left - *right;
                }
            }
        }
        active_values.erase(value_id);
        return result;
    }

    /// Creates a non-persistent symbolic entry for a transit-only function input.
    /// @param function Function whose incoming state is requested lazily.
    /// @param storage Exact machine storage slice being forwarded through the function.
    /// @return Symbolic entry that consumes no local graph value ID.
    [[nodiscard]] static GlobalDfgSymbolicValue implicit_entry(const FunctionKey& function,
                                                               const StorageLocation& storage) {
        GlobalDfgSymbolicValue value;
        value.kind = GlobalDfgValueKind::local_entry;
        value.function = function;
        value.storage = storage;
        value.detail = "ImplicitEntryRef; no persistent local node";
        return value;
    }

    /// Removes explicit Unknown rows only when the public caller opts out, while preserving incompleteness metadata.
    /// @param result Completed resolver result whose alternatives are about to cross the service boundary.
    /// @param policy Query policy that selects whether unknown remainders are returned as rows.
    /// @return No value; omitted uncertainty stays visible through the result flag and stable reason code.
    static void apply_unknown_remainder_policy(GlobalDfgResolutionResult& result,
                                               const GlobalDfgQueryPolicy& policy) {
        if (policy.include_unknown_remainders)
            return;
        const auto old_size = result.alternatives.size();
        std::erase_if(result.alternatives, [](const auto& alternative) {
            return alternative.value.kind == GlobalDfgValueKind::unknown;
        });
        if (result.alternatives.size() != old_size) {
            result.has_unresolved_remainder = true;
            if (result.incomplete_reason.empty())
                result.incomplete_reason = "unknown_remainders_omitted_by_policy";
        }
    }

    /// Applies the explicit unknown-row policy to slice explanations without hiding their incomplete status.
    /// @param result Bounded slice whose symbolic alternatives are returned to a client.
    /// @param policy Query policy selecting explicit Unknown alternatives.
    /// @return No value; omission is represented by the slice's incomplete flag and reason.
    static void apply_unknown_remainder_policy(GlobalDfgSliceResult& result,
                                               const GlobalDfgQueryPolicy& policy) {
        if (policy.include_unknown_remainders)
            return;
        const auto old_size = result.alternatives.size();
        std::erase_if(result.alternatives, [](const auto& alternative) {
            return alternative.value.kind == GlobalDfgValueKind::unknown;
        });
        if (result.alternatives.size() != old_size) {
            result.incomplete = true;
            if (result.incomplete_reason.empty())
                result.incomplete_reason = "unknown_remainders_omitted_by_policy";
        }
    }

    /// Creates a bounded unresolved alternative tied to a known function and storage slice.
    /// @param function Function whose state could not be resolved.
    /// @param storage Requested machine storage.
    /// @param reason Sanitized category explaining the incomplete relation.
    /// @return Unknown value alternative with no raw binary or user payload.
    [[nodiscard]] static GlobalDfgResolutionAlternative unknown_alternative(
        const FunctionKey& function, const StorageLocation& storage, std::string reason) {
        GlobalDfgSymbolicValue value;
        value.kind = GlobalDfgValueKind::unknown;
        value.function = function;
        value.storage = storage;
        value.detail = std::move(reason);
        return GlobalDfgResolutionAlternative{std::move(value), "unknown", GlobalDfgProofState::unknown, {}};
    }

    /// Adds one alternative unless an equivalent value/guard pair is already present.
    /// @param result Accumulator whose candidate alternatives are kept unique.
    /// @param alternative Guarded value to append.
    void append_alternative(GlobalDfgResolutionResult& result,
                            GlobalDfgResolutionAlternative alternative) const {
        const auto duplicate = std::ranges::find_if(result.alternatives, [&](const auto& current) {
            return current.value.kind == alternative.value.kind && current.value.function == alternative.value.function &&
                   current.value.value_id == alternative.value.value_id &&
                   current.value.constant_value == alternative.value.constant_value &&
                   current.value.storage == alternative.value.storage && current.guard == alternative.guard &&
                   current.value.detail == alternative.value.detail &&
                   current.value.memory_components == alternative.value.memory_components &&
                   current.value.memory_reaches_entry == alternative.value.memory_reaches_entry;
        });
        if (duplicate == result.alternatives.end())
            result.alternatives.push_back(std::move(alternative));
    }

    /// Finds the local operation position by graph identity.
    /// @param graph Local graph searched for one operation.
    /// @param operation Operation identity to find.
    /// @return Pair of owning block and operation ordinal, or no value when absent.
    [[nodiscard]] static std::optional<std::pair<GlobalDfgId, std::size_t>>
    operation_position(const GlobalDfgLocalGraph& graph, GlobalDfgId operation) {
        const auto block = graph.operation_blocks.find(operation);
        const auto ordinal = graph.operation_ordinals.find(operation);
        if (block == graph.operation_blocks.end() || ordinal == graph.operation_ordinals.end() ||
            block->second == 0U || block->second > graph.blocks.size() ||
            ordinal->second >= graph.blocks[static_cast<std::size_t>(block->second - 1U)].operations.size())
            return std::nullopt;
        const auto& block_operations = graph.blocks[static_cast<std::size_t>(block->second - 1U)].operations;
        if (block_operations[ordinal->second] != operation)
            return std::nullopt;
        return std::pair{block->second, ordinal->second};
    }

    /// Resolves the local state at a point through block definitions and individual predecessor edges.
    /// @param graph Immutable function graph owning the selected operation.
    /// @param point Operation and before/after state position.
    /// @param location Storage or memory state requested by the caller.
    /// @param policy Explicit visited-state, call-depth, and alias budgets.
    /// @param active_calls Call boundaries already expanding on this recursive resolution path.
    /// @param call_depth Current explicit interprocedural expansion depth.
    /// @return Guarded local value alternatives with unresolved state represented explicitly.
    /// @errors Returns invalid_argument for an operation absent from this graph revision.
    [[nodiscard]] Result<GlobalDfgResolutionResult> resolve_local_locked(
        const GlobalDfgLocalGraph& graph, GlobalDfgProgramPoint point, const GlobalDfgLocation& location,
        const GlobalDfgQueryPolicy& policy, std::set<std::string>& active_calls, std::size_t call_depth) const {
        const auto position = operation_position(graph, point.operation);
        if (!position)
            return std::unexpected(missing_operation_error());
        if (location.memory_contents)
            return resolve_memory_locked(graph, *position, location, policy,
                                         point.position == GlobalDfgPointPosition::after, active_calls, call_depth, 0U);
        GlobalDfgResolutionResult result;
        const auto& selected_block = graph.blocks[static_cast<std::size_t>(position->first - 1U)];
        const auto start_ordinal = position->second +
                                   (point.position == GlobalDfgPointPosition::after ? 1U : 0U);
        std::vector<LocalQueryPoint> pending{{position->first, start_ordinal,
                                               graph.operation_guards.contains(point.operation)
                                                   ? graph.operation_guards.at(point.operation).expression
                                                   : "unknown",
                                               call_depth}};
        std::set<std::string> visited;
        while (!pending.empty()) {
            if (result.visited_states >= policy.maximum_visited_states) {
                result.has_unresolved_remainder = true;
                result.incomplete_reason = "visited_state_budget";
                append_alternative(result, unknown_alternative(graph.function, location.storage,
                                                               "query budget stopped local reaching-definition search"));
                break;
            }
            const auto current = std::move(pending.back());
            pending.pop_back();
            const auto state_key = std::to_string(current.block) + "/" + std::to_string(current.operation_count) +
                                   "/" + storage_key(location.storage);
            if (!visited.insert(state_key).second) {
                result.has_unresolved_remainder = true;
                if (result.incomplete_reason.empty())
                    result.incomplete_reason = "loop_reaching_definition_cycle";
                continue;
            }
            ++result.visited_states;
            const auto& block = graph.blocks[static_cast<std::size_t>(current.block - 1U)];
            for (std::size_t ordinal = std::min(current.operation_count, block.operations.size()); ordinal > 0U; --ordinal) {
                const auto operation_id = block.operations[ordinal - 1U];
                const auto& operation = graph.operations[static_cast<std::size_t>(operation_id - 1U)];
                const auto call = std::ranges::find(graph.call_boundaries, operation_id,
                                                    &GlobalDfgCallBoundary::operation);
                if (call != graph.call_boundaries.end()) {
                    if (current.call_depth >= policy.maximum_call_depth || active_calls.contains(call->id)) {
                        result.has_unresolved_remainder = true;
                        result.incomplete_reason = "call_depth_or_cycle";
                        append_alternative(result, unknown_alternative(graph.function, location.storage,
                                                                       "call summary budget or recursion cycle"));
                        // A call boundary replaces the reaching state on this path even when its summary budget
                        // is exhausted; older definitions are not valid post-call alternatives.
                        goto value_found_on_path;
                    }
                    active_calls.insert(call->id);
                    // The service index supplies the shared owner handle while this graph's call ID stays portable.
                    const auto located = locate_call_locked(call->id);
                    std::optional<GlobalDfgResolutionResult> effect_result;
                    if (located.boundary)
                        effect_result = resolve_call_output_locked(located,
                                                                   GlobalDfgLocation{location.storage, false, {}},
                                                                   policy, active_calls, current.call_depth + 1U);
                    active_calls.erase(call->id);
                    if (located.boundary && effect_result) {
                        for (auto alternative : effect_result->alternatives) {
                            alternative.guard = current.guard == "true" ? alternative.guard
                                                                          : "(" + current.guard + " && " +
                                                                                alternative.guard + ")";
                            append_alternative(result, std::move(alternative));
                        }
                        result.has_unresolved_remainder =
                            result.has_unresolved_remainder || effect_result->has_unresolved_remainder;
                        result.summary_cache_hits += effect_result->summary_cache_hits;
                        if (result.incomplete_reason.empty() && !effect_result->incomplete_reason.empty())
                            result.incomplete_reason = effect_result->incomplete_reason;
                        if (effect_result->visited_states > policy.maximum_visited_states -
                                                               std::min(result.visited_states,
                                                                        policy.maximum_visited_states))
                            result.visited_states = policy.maximum_visited_states;
                        else
                            result.visited_states += effect_result->visited_states;
                    } else {
                        result.has_unresolved_remainder = true;
                        if (result.incomplete_reason.empty())
                            result.incomplete_reason = "call_effect_lookup_unavailable";
                        append_alternative(result, unknown_alternative(graph.function, location.storage,
                                                                       "call effect lookup is unavailable"));
                    }
                    // Do not continue to an older caller definition: the effect resolver already represents every
                    // proven preserving or clobbering branch that can reach this point.
                    goto value_found_on_path;
                }
                if (operation.output) {
                    const auto output = find_value(graph, *operation.output);
                    if (output != graph.values.end() && output->storage == location.storage) {
                        GlobalDfgResolutionAlternative alternative;
                        alternative.value = symbolic_value(graph, *output);
                        alternative.guard = current.guard;
                        alternative.certainty = current.guard.starts_with("unknown") ? GlobalDfgProofState::unknown
                                                                                       : GlobalDfgProofState::may;
                        alternative.provenance.push_back(
                            GlobalDfgNodeRef{graph.function, graph.graph_version, operation.id, true});
                        append_alternative(result, std::move(alternative));
                        goto value_found_on_path;
                    }
                    if (output != graph.values.end() && output->storage &&
                        storage_overlaps(*output->storage, location.storage)) {
                        const auto composition = std::ranges::find_if(
                            graph.values, [&](const auto& value) {
                                return value.kind == GlobalDfgValueKind::register_composition &&
                                       value.defining_operation == operation.id && value.storage == location.storage;
                            });
                        if (composition != graph.values.end()) {
                            GlobalDfgResolutionAlternative alternative;
                            alternative.value = symbolic_value(graph, *composition);
                            alternative.guard = current.guard;
                            alternative.certainty = current.guard.starts_with("unknown")
                                                        ? GlobalDfgProofState::unknown
                                                        : GlobalDfgProofState::may;
                            alternative.provenance.push_back(
                                GlobalDfgNodeRef{graph.function, graph.graph_version, operation.id, true});
                            append_alternative(result, std::move(alternative));
                        } else {
                            result.has_unresolved_remainder = true;
                            append_alternative(result, unknown_alternative(
                                                           graph.function, location.storage,
                                                           "overlapping storage write requires an explicit processor composition rule"));
                        }
                        goto value_found_on_path;
                    }
                }
            }
            for (const auto edge_id : block.predecessors) {
                const auto& edge = graph.cfg_edges[static_cast<std::size_t>(edge_id - 1U)];
                if (edge.source == 0U) {
                    GlobalDfgResolutionAlternative alternative;
                    alternative.value = implicit_entry(graph.function, location.storage);
                    alternative.guard = current.guard;
                    alternative.certainty = graph.cfg_incomplete ? GlobalDfgProofState::unknown
                                                                 : GlobalDfgProofState::may;
                    append_alternative(result, std::move(alternative));
                    continue;
                }
                const auto& source_block = graph.blocks[static_cast<std::size_t>(edge.source - 1U)];
                const auto guard = edge.guard_expression == "true"
                                       ? current.guard
                                       : "(" + current.guard + " && " + edge.guard_expression + ")";
                pending.push_back(LocalQueryPoint{edge.source, source_block.operations.size(), guard,
                                                  current.call_depth});
            }
            if (block.predecessors.empty()) {
                GlobalDfgResolutionAlternative alternative;
                alternative.value = implicit_entry(graph.function, location.storage);
                alternative.guard = current.guard;
                alternative.certainty = GlobalDfgProofState::unknown;
                append_alternative(result, std::move(alternative));
                result.has_unresolved_remainder = true;
            }
        value_found_on_path:
            continue;
        }
        result.has_unresolved_remainder = result.has_unresolved_remainder || graph.cfg_incomplete;
        if (graph.cfg_incomplete && result.incomplete_reason.empty())
            result.incomplete_reason = "incomplete_local_cfg";
        if (result.alternatives.empty()) {
            result.has_unresolved_remainder = true;
            result.incomplete_reason = "no_reaching_value";
            append_alternative(result, unknown_alternative(graph.function, location.storage,
                                                           "no reaching machine definition was found"));
        }
        static_cast<void>(selected_block);
        return result;
    }

    /// Carries the work and optional exact result of a bounded straight-line memory-fragment probe.
    struct MemoryCompositionProbe final {
        /// Exact or caller-composable byte fragments recognized before conservative fallback.
        std::optional<GlobalDfgResolutionResult> composed_result;
        /// Number of local operations inspected before completion or fallback.
        std::size_t visited_states{};
        /// True when the probe exhausted the caller's shared state budget before proving coverage.
        bool budget_exhausted{};
    };

    /// Resolves address-ordered fragments from unconditional stores to one constant or exact symbolic byte range.
    /// @param graph Immutable local graph owning candidate stores and their SSA content values.
    /// @param position Block and operation ordinal at the selected query point.
    /// @param location Absolute constant-space bytes or an exact object-relative base-plus-offset range.
    /// @param policy Shared per-query work and alias limits.
    /// @param include_selected_operation True when the query point is after its selected operation.
    /// @return Composed fragments when one straight-line path proves their sources; otherwise an empty probe asks
    ///         the ordinary memory resolver to preserve CFG, call, alias, or caller-entry uncertainty.
    [[nodiscard]] MemoryCompositionProbe probe_memory_composition_locked(
        const GlobalDfgLocalGraph& graph, std::pair<GlobalDfgId, std::size_t> position,
        const GlobalDfgLocation& location, const GlobalDfgQueryPolicy& policy,
        bool include_selected_operation) const {
        MemoryCompositionProbe probe;
        const bool absolute_query = location.memory_contents && !location.memory_base && !location.memory_offset &&
                                    location.storage.space.name() == "const";
        const bool symbolic_query = location.memory_contents && location.memory_base && location.memory_offset &&
                                    *location.memory_offset >= 0;
        if ((!absolute_query && !symbolic_query) || location.storage.size == 0U ||
            location.storage.size > 4096U || position.first == 0U || position.first > graph.blocks.size())
            return probe;

        const auto query_start = absolute_query ? location.storage.offset
                                                : static_cast<std::uint64_t>(*location.memory_offset);
        if (query_start > std::numeric_limits<std::uint64_t>::max() - location.storage.size)
            return probe;

        /// Records the latest store fragment assigned to one byte of the query interval.
        struct ByteSource final {
            /// SSA value whose STORE supplied this address-ordered byte range.
            GlobalDfgId value{};
            /// Byte displacement within the STORE address interval.
            std::uint32_t source_offset{};
            /// Store operation preserving write-site provenance for later value-flow reports.
            GlobalDfgId store_operation{};
        };
        const auto query_end = query_start + location.storage.size;
        std::vector<std::optional<ByteSource>> byte_sources(location.storage.size);
        const auto& block = graph.blocks[static_cast<std::size_t>(position.first - 1U)];
        auto operation_limit = std::min(position.second + (include_selected_operation ? 1U : 0U),
                                        block.operations.size());
        const auto fully_covered = [&] {
            return std::ranges::all_of(byte_sources, [](const auto& source) { return source.has_value(); });
        };

        while (operation_limit > 0U && !fully_covered()) {
            if (probe.visited_states >= policy.maximum_visited_states) {
                probe.budget_exhausted = true;
                return probe;
            }
            const auto operation_id = block.operations[--operation_limit];
            ++probe.visited_states;
            const auto& operation = graph.operations[static_cast<std::size_t>(operation_id - 1U)];
            if (operation.low_pcode.volatile_access &&
                (!operation.low_pcode.memory_space ||
                 operation.low_pcode.memory_space == location.memory_space))
                break;
            const auto call = std::ranges::find(graph.call_boundaries, operation_id,
                                                &GlobalDfgCallBoundary::operation);
            if (call != graph.call_boundaries.end())
                break;
            if (operation.low_pcode.opcode != PcodeOpcode::store ||
                operation.low_pcode.inputs.size() < 3U || operation.inputs.size() < 3U)
                continue;

            // A store in another address space is disjoint. Missing or mismatched space metadata is a boundary,
            // because the same numeric offset cannot prove which memory bytes it changes.
            if (location.memory_space && operation.low_pcode.memory_space &&
                location.memory_space != operation.low_pcode.memory_space)
                continue;
            if (location.memory_space != operation.low_pcode.memory_space)
                break;

            const auto write_size = operation.low_pcode.inputs[2].size;
            if (write_size == 0U)
                break;
            std::uint64_t write_start{};
            if (absolute_query) {
                const auto& address = operation.low_pcode.inputs[1];
                if (address.space.name() != "const")
                    break;
                write_start = address.offset;
            } else {
                // Symbolic composition is sound only when the STORE and requested range share the exact
                // normalized base expression; a different or opaque pointer remains a possible alias boundary.
                const auto access_index = operation.memory_access
                                              ? graph.memory_access_index.find(*operation.memory_access)
                                              : graph.memory_access_index.end();
                if (access_index == graph.memory_access_index.end() ||
                    access_index->second >= graph.memory_accesses.size())
                    break;
                const auto& access = graph.memory_accesses[access_index->second];
                if (access.normalized_base != location.memory_base || !access.normalized_offset ||
                    *access.normalized_offset < 0)
                    break;
                write_start = static_cast<std::uint64_t>(*access.normalized_offset);
            }
            if (write_start > std::numeric_limits<std::uint64_t>::max() - write_size)
                break;

            const auto guard = graph.operation_guards.find(operation_id);
            if (guard == graph.operation_guards.end() || !guard->second.complete ||
                guard->second.expression != "true")
                break;

            const auto write_end = write_start + write_size;
            const auto overlap_start = std::max(query_start, write_start);
            const auto overlap_end = std::min(query_end, write_end);
            if (overlap_start >= overlap_end)
                continue;
            const auto source = find_value(graph, operation.inputs[2]);
            if (source == graph.values.end())
                break;
            for (auto byte = overlap_start; byte < overlap_end; ++byte) {
                const auto destination_offset = static_cast<std::size_t>(byte - query_start);
                if (byte_sources[destination_offset])
                    continue;
                byte_sources[destination_offset] = ByteSource{
                    source->id, static_cast<std::uint32_t>(byte - write_start), operation.id};
            }
        }
        const bool complete_coverage = fully_covered();
        const bool reached_entry = operation_limit == 0U && !block.predecessors.empty() &&
            std::ranges::all_of(block.predecessors, [&](GlobalDfgId edge_id) {
                return graph.cfg_edges[static_cast<std::size_t>(edge_id - 1U)].source == 0U;
            });
        const bool has_known_fragment = std::ranges::any_of(byte_sources, [](const auto& source) {
            return source.has_value();
        });
        if (!complete_coverage && (!reached_entry || !has_known_fragment))
            return probe;

        GlobalDfgSymbolicValue composed;
        composed.kind = GlobalDfgValueKind::memory_result;
        composed.function = graph.function;
        composed.graph_version = graph.graph_version;
        composed.storage = location.storage;
        composed.memory_reaches_entry = !complete_coverage;
        composed.detail = complete_coverage
                              ? (absolute_query ? "address_ordered_byte_fragments; scalar endianness is not inferred"
                                                : "symbolic_base_address_ordered_byte_fragments; scalar endianness is not inferred")
                              : "partial_address_ordered_byte_fragments; uncovered bytes reach function entry";
        for (std::size_t start_offset = 0U; start_offset < byte_sources.size();) {
            if (!byte_sources[start_offset]) {
                ++start_offset;
                continue;
            }
            const auto source_value = byte_sources[start_offset]->value;
            const auto source_offset = byte_sources[start_offset]->source_offset;
            const auto store_operation = byte_sources[start_offset]->store_operation;
            std::size_t end_offset = start_offset + 1U;
            while (end_offset < byte_sources.size() && byte_sources[end_offset] &&
                   byte_sources[end_offset]->value == source_value &&
                   byte_sources[end_offset]->source_offset == source_offset + end_offset - start_offset &&
                   byte_sources[end_offset]->store_operation == store_operation)
                ++end_offset;
            composed.memory_components.push_back(GlobalDfgMemoryComponent{
                GlobalDfgNodeRef{graph.function, graph.graph_version, source_value, false},
                static_cast<std::uint32_t>(start_offset), source_offset,
                static_cast<std::uint32_t>(end_offset - start_offset),
                GlobalDfgNodeRef{graph.function, graph.graph_version, store_operation, true}});
            start_offset = end_offset;
        }
        if (complete_coverage && composed.memory_components.size() == 1U) {
            const auto& only = composed.memory_components.front();
            const auto source_graph = functions_.find(function_key(only.source_value.function));
            std::uint32_t source_size = 0U;
            if (source_graph != functions_.end() &&
                source_graph->second->graph_version == only.source_value.graph_version) {
                const auto source_value = find_value(*source_graph->second, only.source_value.id);
                if (source_value != source_graph->second->values.end() && source_value->storage)
                    source_size = source_value->storage->size;
            }
            // Preserve the legacy whole-value fast path; a single proper subrange still needs its byte projection.
            if (only.destination_byte_offset == 0U && only.source_byte_offset == 0U &&
                only.size_bytes == location.storage.size && only.size_bytes == source_size)
                return probe;
        }
        GlobalDfgResolutionResult result;
        result.visited_states = probe.visited_states;
        GlobalDfgResolutionAlternative alternative;
        alternative.value = std::move(composed);
        alternative.guard = "true";
        alternative.certainty = GlobalDfgProofState::must;
        for (const auto& component : alternative.value.memory_components) {
            alternative.provenance.push_back(component.source_value);
            if (component.source_store)
                alternative.provenance.push_back(*component.source_store);
            const auto source = find_value(graph, component.source_value.id);
            if (source != graph.values.end() && source->defining_operation)
                alternative.provenance.push_back(
                    GlobalDfgNodeRef{graph.function, graph.graph_version, *source->defining_operation, true});
        }
        result.alternatives.push_back(std::move(alternative));
        if (!complete_coverage) {
            result.has_unresolved_remainder = true;
            result.incomplete_reason = "partial_memory_byte_coverage";
            append_alternative(result, unknown_alternative(
                                           graph.function, location.storage,
                                           "uncovered memory bytes enter the function from caller state"));
        }
        probe.composed_result = std::move(result);
        return probe;
    }
    /// Resolves same-function reaching stores across CFG predecessors without assuming heap non-aliasing.
    /// @param graph Function graph that owns the queried memory program point.
    /// @param position Block and operation ordinal selected by the resolver.
    /// @param location Address expression and memory space requested by the query.
    /// @param policy Alias-candidate and state budgets.
    /// @param include_selected_operation True when the query is immediately after the selected operation.
    /// @return Guarded store alternatives and an explicit unknown for uncovered, aliased, or clobbered paths.
    [[nodiscard]] Result<GlobalDfgResolutionResult> resolve_memory_locked(
        const GlobalDfgLocalGraph& graph, std::pair<GlobalDfgId, std::size_t> position,
        const GlobalDfgLocation& location, const GlobalDfgQueryPolicy& policy,
        bool include_selected_operation, std::set<std::string>& active_calls, std::size_t call_depth,
        std::size_t pointer_depth) const {
        GlobalDfgResolutionResult result;
        if (location.memory_contents && !location.memory_space) {
            // Without an address-space identity, the same numeric pointer offset may refer to an unrelated region.
            // Preserve the query as explicit Unknown instead of selecting a store from an arbitrary space.
            result.has_unresolved_remainder = true;
            result.incomplete_reason = "memory_space_unknown";
            append_alternative(result, unknown_alternative(
                                           graph.function, location.storage,
                                           "memory contents cannot be matched without an address-space identity"));
            return result;
        }
        const auto& selected_block = graph.blocks[static_cast<std::size_t>(position.first - 1U)];
        if (!selected_block.operations.empty()) {
            const auto selected_ordinal = std::min(position.second, selected_block.operations.size() - 1U);
            const auto selected_operation_id = selected_block.operations[selected_ordinal];
            const auto& selected_operation = graph.operations[static_cast<std::size_t>(selected_operation_id - 1U)];
            if (location.memory_contents && selected_operation.low_pcode.volatile_access &&
                (!selected_operation.low_pcode.memory_space ||
                 selected_operation.low_pcode.memory_space == location.memory_space)) {
                // A volatile LOAD/STORE can observe or change device state outside the local memory chain.
                result.has_unresolved_remainder = true;
                result.incomplete_reason = "volatile_memory_access";
                append_alternative(result, unknown_alternative(
                                               graph.function, location.storage,
                                               "volatile memory cannot be treated as a stable local value"));
                return result;
            }
        }
        const auto composition_probe = probe_memory_composition_locked(
            graph, position, location, policy, include_selected_operation);
        if (composition_probe.composed_result)
            return *composition_probe.composed_result;
        if (composition_probe.budget_exhausted) {
            result.visited_states = composition_probe.visited_states;
            result.has_unresolved_remainder = true;
            result.incomplete_reason = "visited_state_budget";
            append_alternative(result, unknown_alternative(
                                           graph.function, location.storage,
                                           "query budget stopped overlapping-store byte composition"));
            return result;
        }
        result.visited_states = composition_probe.visited_states;
        struct MemoryPoint final {
            /// Block whose earlier memory operations can reach this query path.
            GlobalDfgId block{};
            /// Exclusive operation ordinal to inspect while walking backward.
            std::size_t operation_limit{};
            /// Edge predicates encountered between this point and the original query.
            std::string guard{"true"};
        };
        const auto& query_block = graph.blocks[static_cast<std::size_t>(position.first - 1U)];
        const auto initial_limit = std::min(position.second + (include_selected_operation ? 1U : 0U),
                                            query_block.operations.size());
        std::vector<MemoryPoint> pending{{position.first, initial_limit, "true"}};
        std::set<std::string> visited;
        std::size_t alias_candidates = 0U;
        bool reached_memory_entry = false;
        bool hit_state_budget = false;
        bool hit_alias_budget = false;
        bool saw_unresolved_call = false;

        // A LOAD result used as the base of another address represents a pointer value, not an object identity.
        // Resolve that first read, substitute only constant pointer alternatives, then query the resulting concrete
        // byte address. Unresolved pointer alternatives stay Unknown so this bounded chase cannot invent an alias.
        if (location.memory_contents && location.memory_base && location.memory_offset) {
            auto base_load = graph.operations.cend();
            const auto load_index = graph.load_operations_by_output_storage.find(storage_key(*location.memory_base));
            std::optional<std::size_t> latest_ordinal;
            if (load_index != graph.load_operations_by_output_storage.end()) {
                for (const auto load_id : load_index->second) {
                    const auto load_position = operation_position(graph, load_id);
                    if (!load_position || load_position->first != position.first ||
                        load_position->second > position.second ||
                        (load_position->second == position.second && !include_selected_operation) ||
                        (latest_ordinal && *latest_ordinal >= load_position->second))
                        continue;
                    latest_ordinal = load_position->second;
                    base_load = find_operation(graph, load_id);
                }
            }
            if (base_load != graph.operations.end() && base_load->memory_access &&
                base_load->low_pcode.inputs.size() > 1U) {
                if (pointer_depth >= policy.maximum_pointer_dereference_depth) {
                    result.has_unresolved_remainder = true;
                    result.incomplete_reason = "pointer_dereference_depth_budget";
                    append_alternative(result, unknown_alternative(
                                                   graph.function, location.storage,
                                                   "pointer-chase depth limit stopped address substitution"));
                    return result;
                }
                const auto access = find_memory_access(graph, *base_load->memory_access);
                const auto load_position = operation_position(graph, base_load->id);
                if (access != graph.memory_accesses.end() && access->normalized_base &&
                    access->normalized_offset && load_position) {
                    GlobalDfgLocation pointer_location{
                        StorageLocation{"const", 0U, base_load->low_pcode.output->size}, true,
                        base_load->low_pcode.memory_space};
                    pointer_location.memory_base = access->normalized_base;
                    pointer_location.memory_offset = access->normalized_offset;
                    auto pointer_policy = policy;
                    auto pointer_state = resolve_memory_locked(graph, *load_position, pointer_location,
                                                               pointer_policy, false, active_calls, call_depth,
                                                               pointer_depth + 1U);
                    if (!pointer_state)
                        return std::unexpected(pointer_state.error());
                    result.visited_states = pointer_state->visited_states;
                    result.has_unresolved_remainder = pointer_state->has_unresolved_remainder;
                    result.incomplete_reason = pointer_state->incomplete_reason;
                    for (const auto& pointer_alternative : pointer_state->alternatives) {
                        const auto pointer_bits = pointer_alternative.value.constant_value;
                        if (pointer_alternative.value.kind != GlobalDfgValueKind::constant || !pointer_bits) {
                            result.has_unresolved_remainder = true;
                            if (result.incomplete_reason.empty())
                                result.incomplete_reason = "pointer_value_not_constant";
                            auto unknown = unknown_alternative(
                                graph.function, location.storage,
                                "pointer-chase base did not resolve to an exact address");
                            unknown.guard = pointer_alternative.guard;
                            unknown.provenance.push_back(GlobalDfgNodeRef{
                                graph.function, graph.graph_version, base_load->id, true});
                            append_alternative(result, std::move(unknown));
                            continue;
                        }
                        std::optional<std::uint64_t> target_address;
                        if (*location.memory_offset >= 0) {
                            const auto delta = static_cast<std::uint64_t>(*location.memory_offset);
                            if (*pointer_bits <= std::numeric_limits<std::uint64_t>::max() - delta)
                                target_address = *pointer_bits + delta;
                        } else {
                            const auto magnitude = static_cast<std::uint64_t>(-(*location.memory_offset + 1)) + 1U;
                            if (*pointer_bits >= magnitude)
                                target_address = *pointer_bits - magnitude;
                        }
                        if (!target_address) {
                            result.has_unresolved_remainder = true;
                            if (result.incomplete_reason.empty())
                                result.incomplete_reason = "pointer_address_overflow";
                            append_alternative(result, unknown_alternative(
                                                           graph.function, location.storage,
                                                           "pointer offset overflowed the address width"));
                            continue;
                        }
                        const auto remaining_states = policy.maximum_visited_states -
                            std::min(result.visited_states, policy.maximum_visited_states);
                        if (remaining_states == 0U) {
                            result.has_unresolved_remainder = true;
                            result.incomplete_reason = "visited_state_budget";
                            append_alternative(result, unknown_alternative(
                                                           graph.function, location.storage,
                                                           "query budget stopped pointer-target lookup"));
                            break;
                        }
                        auto target_policy = policy;
                        target_policy.maximum_visited_states = remaining_states;
                        GlobalDfgLocation target_location{
                            StorageLocation{"const", *target_address, location.storage.size}, true,
                            location.memory_space};
                        auto target_state = resolve_memory_locked(graph, position, target_location, target_policy,
                                                                  include_selected_operation, active_calls,
                                                                  call_depth, pointer_depth + 1U);
                        if (!target_state)
                            return std::unexpected(target_state.error());
                        result.visited_states += target_state->visited_states;
                        result.has_unresolved_remainder = result.has_unresolved_remainder ||
                                                          target_state->has_unresolved_remainder;
                        if (result.incomplete_reason.empty() && !target_state->incomplete_reason.empty())
                            result.incomplete_reason = target_state->incomplete_reason;
                        for (auto target_alternative : target_state->alternatives) {
                            target_alternative.guard = pointer_alternative.guard == "true"
                                ? target_alternative.guard
                                : "(" + pointer_alternative.guard + " && " + target_alternative.guard + ")";
                            target_alternative.provenance.push_back(GlobalDfgNodeRef{
                                graph.function, graph.graph_version, base_load->id, true});
                            append_alternative(result, std::move(target_alternative));
                        }
                    }
                    return result;
                }
            }
        }

        // Resolve a pointer register when its current value is locally exact. The symbolic-address walk below stays
        // available for unknown pointers because identical Low P-code bases can still prove a same-object store.
        if (location.memory_contents && location.memory_base && location.memory_offset &&
            position.second < graph.blocks[static_cast<std::size_t>(position.first - 1U)].operations.size()) {
            const auto operation_id =
                graph.blocks[static_cast<std::size_t>(position.first - 1U)].operations[position.second];
            const GlobalDfgProgramPoint base_point{
                operation_id,
                include_selected_operation ? GlobalDfgPointPosition::after : GlobalDfgPointPosition::before,
                graph.graph_version};
            auto remaining_policy = policy;
            remaining_policy.maximum_visited_states = policy.maximum_visited_states;
            auto base_value = resolve_local_locked(
                graph, base_point, GlobalDfgLocation{*location.memory_base, false, {}}, remaining_policy,
                active_calls, call_depth);
            if (!base_value)
                return std::unexpected(base_value.error());
            result.visited_states = base_value->visited_states;
            std::vector<std::pair<const GlobalDfgResolutionAlternative*, std::uint64_t>> exact_pointers;
            bool exact_pointer = !base_value->has_unresolved_remainder && !base_value->alternatives.empty();
            for (const auto& alternative : base_value->alternatives) {
                std::optional<std::uint64_t> bits = alternative.value.constant_value;
                if (!bits && alternative.value.value_id && alternative.value.function == graph.function &&
                    alternative.value.graph_version == graph.graph_version) {
                    std::set<GlobalDfgId> active_values;
                    bits = evaluate_constant_value_locked(graph, *alternative.value.value_id, active_values);
                }
                if (!bits) {
                    exact_pointer = false;
                    break;
                }
                exact_pointers.emplace_back(&alternative, *bits);
            }
            if (exact_pointer) {
                for (const auto& [pointer_alternative, pointer_bits] : exact_pointers) {
                    std::optional<std::uint64_t> target_address;
                    if (*location.memory_offset >= 0) {
                        const auto delta = static_cast<std::uint64_t>(*location.memory_offset);
                        if (pointer_bits <= std::numeric_limits<std::uint64_t>::max() - delta)
                            target_address = pointer_bits + delta;
                    } else {
                        const auto magnitude = static_cast<std::uint64_t>(-(*location.memory_offset + 1)) + 1U;
                        if (pointer_bits >= magnitude)
                            target_address = pointer_bits - magnitude;
                    }
                    if (!target_address) {
                        result.has_unresolved_remainder = true;
                        result.incomplete_reason = "pointer_address_overflow";
                        append_alternative(result, unknown_alternative(
                            graph.function, location.storage, "resolved pointer plus field offset overflowed"));
                        continue;
                    }
                    const auto remaining_states = policy.maximum_visited_states -
                        std::min(result.visited_states, policy.maximum_visited_states);
                    if (remaining_states == 0U) {
                        result.has_unresolved_remainder = true;
                        result.incomplete_reason = "visited_state_budget";
                        append_alternative(result, unknown_alternative(
                            graph.function, location.storage, "query budget stopped concrete pointer lookup"));
                        break;
                    }
                    auto target_policy = policy;
                    target_policy.maximum_visited_states = remaining_states;
                    const GlobalDfgLocation absolute_location{
                        StorageLocation{"const", *target_address, location.storage.size}, true,
                        location.memory_space};
                    auto target_state = resolve_memory_locked(graph, position, absolute_location, target_policy,
                                                              include_selected_operation, active_calls, call_depth,
                                                              pointer_depth + 1U);
                    if (!target_state)
                        return std::unexpected(target_state.error());
                    result.visited_states += target_state->visited_states;
                    result.has_unresolved_remainder = result.has_unresolved_remainder ||
                                                      target_state->has_unresolved_remainder;
                    if (result.incomplete_reason.empty() && !target_state->incomplete_reason.empty())
                        result.incomplete_reason = target_state->incomplete_reason;
                    for (auto alternative : target_state->alternatives) {
                        if (pointer_alternative->guard != "true")
                            alternative.guard = alternative.guard == "true"
                                ? pointer_alternative->guard
                                : "(" + pointer_alternative->guard + " && " + alternative.guard + ")";
                        alternative.provenance.insert(alternative.provenance.end(),
                                                  pointer_alternative->provenance.begin(),
                                                  pointer_alternative->provenance.end());
                        append_alternative(result, std::move(alternative));
                    }
                }
                return result;
            }
        }

        /// Combines the query path with a local operation guard while avoiding repeated loop predicates.
        /// @param path Predicates collected while walking predecessor edges.
        /// @param operation Operation whose own block guard refines the candidate.
        /// @return Bounded conjunction, or explicit unknown when either source is incomplete.
        const auto guarded_by_operation = [&](std::string path, const GlobalDfgOperation& operation) {
            const auto guard = graph.operation_guards.find(operation.id);
            if (guard == graph.operation_guards.end() || !guard->second.complete ||
                guard->second.expression.starts_with("unknown"))
                return std::string{"unknown(memory_path)"};
            if (guard->second.expression == "true" || path == guard->second.expression ||
                path.find(guard->second.expression) != std::string::npos)
                return path;
            if (path == "true")
                return guard->second.expression;
            path = "(" + path + " && " + guard->second.expression + ")";
            return path.size() <= 512U ? path : std::string{"unknown(memory_guard_budget)"};
        };

        // One abstract address interval is compared at a time. Unknown addresses and arithmetic overflow stay in
        // the candidate set because dropping either could erase a genuine memory dependency.
        while (!pending.empty()) {
            if (result.visited_states >= policy.maximum_visited_states) {
                hit_state_budget = true;
                break;
            }
            auto point = std::move(pending.back());
            pending.pop_back();
            const auto state_key = std::to_string(point.block) + ":" + std::to_string(point.operation_limit) + ":" +
                                   point.guard;
            if (!visited.insert(state_key).second)
                continue;
            ++result.visited_states;
            const auto& block = graph.blocks[static_cast<std::size_t>(point.block - 1U)];
            bool path_stopped = false;
            while (point.operation_limit > 0U) {
                if (result.visited_states >= policy.maximum_visited_states) {
                    hit_state_budget = true;
                    break;
                }
                const auto operation_id = block.operations[--point.operation_limit];
                ++result.visited_states;
                const auto& operation = graph.operations[static_cast<std::size_t>(operation_id - 1U)];
                if (operation.low_pcode.volatile_access &&
                    (!operation.low_pcode.memory_space ||
                     operation.low_pcode.memory_space == location.memory_space)) {
                    result.has_unresolved_remainder = true;
                    result.incomplete_reason = "volatile_memory_access";
                    auto unknown = unknown_alternative(
                        graph.function, location.storage,
                        "volatile access interrupts the local memory-state proof");
                    unknown.guard = guarded_by_operation(point.guard, operation);
                    append_alternative(result, std::move(unknown));
                    path_stopped = true;
                    break;
                }
                const bool call_boundary = std::ranges::any_of(
                    graph.call_boundaries, [&](const GlobalDfgCallBoundary& boundary) {
                        return boundary.operation == operation_id;
                    });
                if (call_boundary) {
                    const auto boundary = std::ranges::find(graph.call_boundaries, operation_id,
                                                            &GlobalDfgCallBoundary::operation);
                    const auto located = boundary == graph.call_boundaries.end()
                                             ? LocatedCall{}
                                             : locate_call_locked(boundary->id);
                    if (!located.boundary || !located.graph || active_calls.contains(boundary->id) ||
                        call_depth >= policy.maximum_call_depth) {
                        saw_unresolved_call = true;
                        result.has_unresolved_remainder = true;
                        result.incomplete_reason = active_calls.contains(boundary == graph.call_boundaries.end()
                                                                             ? std::string{}
                                                                             : boundary->id)
                                                       ? "call_summary_cycle"
                                                       : call_depth >= policy.maximum_call_depth
                                                             ? "call_depth_budget"
                                                             : "call_boundary_unavailable";
                        auto alternative = unknown_alternative(
                            graph.function, location.storage,
                            "call memory effect could not be expanded within the query context and budget");
                        alternative.guard = guarded_by_operation(point.guard, operation);
                        append_alternative(result, std::move(alternative));
                    } else {
                        const auto remaining_states = policy.maximum_visited_states -
                            std::min(result.visited_states, policy.maximum_visited_states);
                        if (remaining_states == 0U) {
                            hit_state_budget = true;
                        } else {
                            auto nested_policy = policy;
                            nested_policy.maximum_visited_states = remaining_states;
                            active_calls.insert(boundary->id);
                            auto effect = resolve_call_output_locked(located, location, nested_policy,
                                                                     active_calls, call_depth + 1U);
                            active_calls.erase(boundary->id);
                            const auto call_guard = guarded_by_operation(point.guard, operation);
                            for (auto alternative : effect.alternatives) {
                                alternative.guard = call_guard == "true"
                                    ? alternative.guard
                                    : "(" + call_guard + " && " + alternative.guard + ")";
                                alternative.provenance.push_back(GlobalDfgNodeRef{
                                    graph.function, graph.graph_version, operation.id, true});
                                append_alternative(result, std::move(alternative));
                            }
                            const auto remaining_after_effect = policy.maximum_visited_states -
                                std::min(result.visited_states, policy.maximum_visited_states);
                            if (effect.visited_states > remaining_after_effect) {
                                hit_state_budget = true;
                            } else {
                                result.visited_states += effect.visited_states;
                            }
                            result.has_unresolved_remainder = result.has_unresolved_remainder ||
                                                              effect.has_unresolved_remainder;
                            result.summary_cache_hits += effect.summary_cache_hits;
                            if (result.incomplete_reason.empty() && !effect.incomplete_reason.empty())
                                result.incomplete_reason = effect.incomplete_reason;
                            saw_unresolved_call = saw_unresolved_call || effect.has_unresolved_remainder;
                        }
                    }
                    path_stopped = true;
                    break;
                }
                if (operation.low_pcode.opcode != PcodeOpcode::store || operation.low_pcode.inputs.size() < 3U)
                    continue;
                if (location.memory_space && operation.low_pcode.memory_space != location.memory_space)
                    continue;

                const auto& address = operation.low_pcode.inputs[1];
                const auto write_size = operation.low_pcode.inputs[2].size;
                // A query backed by register/unique storage is a symbolic pointer expression, not an absolute
                // address. Matching its register offset to a constant STORE address would confuse two namespaces.
                const bool symbolic_base_query = location.memory_base.has_value() && location.memory_offset.has_value();
                const bool absolute_query = !symbolic_base_query && location.storage.space.name() == "const";
                const bool stack_frame_query = symbolic_base_query && graph.effect_profile &&
                    graph.effect_profile->stack_pointer &&
                    location.memory_base == graph.effect_profile->stack_pointer;
                const bool stack_relative_query =
                    (!symbolic_base_query && location.storage.space.name() == "stack") || stack_frame_query;
                std::optional<std::int64_t> stack_write_offset;
                if (stack_relative_query && graph.effect_profile && graph.effect_profile->stack_pointer &&
                    operation.inputs.size() > 1U) {
                    std::set<GlobalDfgId> active_values;
                    std::size_t additional_states = result.visited_states;
                    stack_write_offset = stack_expression_delta_locked(
                        graph, operation.inputs[1], *graph.effect_profile->stack_pointer, active_values, policy,
                        active_calls, call_depth, additional_states);
                    if (additional_states > policy.maximum_visited_states) {
                        result.visited_states = policy.maximum_visited_states;
                        result.has_unresolved_remainder = true;
                        result.incomplete_reason = "visited_state_budget";
                        break;
                    }
                    result.visited_states = additional_states;
                }
                const bool exact_absolute_address = absolute_query && address.space.name() == "const" &&
                                                    address.offset == location.storage.offset &&
                                                    write_size == location.storage.size;
                const auto stack_query_offset = [&]() -> std::optional<std::int64_t> {
                    if (stack_frame_query)
                        return location.memory_offset;
                    if (location.storage.offset > static_cast<std::uint64_t>(
                                                       std::numeric_limits<std::int64_t>::max()))
                        return std::nullopt;
                    return static_cast<std::int64_t>(location.storage.offset);
                }();
                const bool exact_stack_address = stack_relative_query && stack_write_offset &&
                                                 stack_query_offset &&
                                                 *stack_write_offset == *stack_query_offset &&
                                                 write_size == location.storage.size;
                const auto access_index = operation.memory_access
                                              ? graph.memory_access_index.find(*operation.memory_access)
                                              : graph.memory_access_index.end();
                const GlobalDfgMemoryAccess* current_access =
                    access_index != graph.memory_access_index.end() &&
                            access_index->second < graph.memory_accesses.size()
                        ? &graph.memory_accesses[access_index->second]
                        : nullptr;
                const bool exact_symbolic_address = symbolic_base_query && current_access &&
                                                    current_access->normalized_base == location.memory_base &&
                                                    current_access->normalized_offset == location.memory_offset &&
                                                    write_size == location.storage.size;
                const bool exact_address = exact_absolute_address || exact_stack_address || exact_symbolic_address;
                const StorageLocation write_interval{address.space, address.offset, write_size};
                StorageLocation read_interval{address.space, location.storage.offset, location.storage.size};
                if (symbolic_base_query && *location.memory_offset >= 0 &&
                    location.memory_base->offset <= std::numeric_limits<std::uint64_t>::max() -
                                                        static_cast<std::uint64_t>(*location.memory_offset)) {
                    read_interval = StorageLocation{location.memory_base->space,
                                                    location.memory_base->offset +
                                                        static_cast<std::uint64_t>(*location.memory_offset),
                                                    location.storage.size};
                }
                const bool constant_address = address.space.name() == "const";
                bool may_overlap = symbolic_base_query || !absolute_query || !constant_address ||
                                   storage_overlaps(write_interval, read_interval);
                if (symbolic_base_query && current_access &&
                    current_access->normalized_base == location.memory_base &&
                    current_access->normalized_offset && *current_access->normalized_offset >= 0 &&
                    *location.memory_offset >= 0 &&
                    location.memory_base->offset <= std::numeric_limits<std::uint64_t>::max() -
                                                        static_cast<std::uint64_t>(*current_access->normalized_offset) &&
                    location.memory_base->offset <= std::numeric_limits<std::uint64_t>::max() -
                                                        static_cast<std::uint64_t>(*location.memory_offset)) {
                    const StorageLocation symbolic_write{
                        location.memory_base->space,
                        location.memory_base->offset +
                            static_cast<std::uint64_t>(*current_access->normalized_offset),
                        write_size};
                    may_overlap = storage_overlaps(symbolic_write, read_interval);
                }
                if (stack_relative_query) {
                    // Stack locations are frame-relative coordinates. Compare them only after proving the STORE
                    // address is an affine expression of the caller's entry SP; otherwise retain a may-alias path.
                    may_overlap = true;
                    if (stack_write_offset && stack_query_offset) {
                        const auto query_start = *stack_query_offset;
                        const auto write_end = checked_stack_add(*stack_write_offset,
                                                                 static_cast<std::int64_t>(write_size));
                        const auto query_end = checked_stack_add(query_start,
                                                                 static_cast<std::int64_t>(location.storage.size));
                        if (write_end && query_end)
                            may_overlap = *stack_write_offset < *query_end && query_start < *write_end;
                    }
                }
                if (exact_address) {
                    const auto value = find_value(graph, operation.inputs[2]);
                    if (value != graph.values.end()) {
                        GlobalDfgResolutionAlternative alternative;
                        alternative.value = symbolic_value(graph, *value);
                        alternative.guard = guarded_by_operation(point.guard, operation);
                        alternative.certainty = GlobalDfgProofState::may;
                        alternative.provenance.push_back(
                            GlobalDfgNodeRef{graph.function, graph.graph_version, operation.id, true});
                        append_alternative(result, std::move(alternative));
                    } else {
                        auto unknown = unknown_alternative(graph.function, location.storage,
                                                           "exact store value is absent from the local SSA snapshot");
                        unknown.guard = guarded_by_operation(point.guard, operation);
                        append_alternative(result, std::move(unknown));
                    }
                    path_stopped = true;
                    break;
                }
                if (!may_overlap)
                    continue;

                ++alias_candidates;
                if (alias_candidates > policy.maximum_alias_candidates) {
                    hit_alias_budget = true;
                    path_stopped = true;
                    break;
                }
                const auto reason = absolute_query
                                        ? (constant_address
                                               ? "overlapping store writes only part of the requested interval"
                                               : "store address may alias the requested memory region")
                                        : stack_relative_query
                                              ? (stack_write_offset
                                                     ? "overlapping stack store writes only part of the requested interval"
                                                     : "store address is not provably based on the entry stack pointer")
                                              : "symbolic query address cannot be matched to an absolute store";
                auto unknown = unknown_alternative(graph.function, location.storage, reason);
                unknown.guard = guarded_by_operation(point.guard, operation);
                append_alternative(result, std::move(unknown));
                if ((absolute_query && constant_address) || (stack_relative_query && stack_write_offset)) {
                    // A known partial overlap changes some requested bytes; byte composition is not represented by
                    // this memory query result, so older whole-value stores cannot be presented as exact values.
                    path_stopped = true;
                    break;
                }
                // A dynamic store might miss the requested location; keep walking to report the older value that
                // remains possible on the non-aliasing branch, alongside the explicit unknown alternative above.
            }
            if (hit_state_budget || hit_alias_budget)
                continue;
            if (path_stopped)
                continue;

            if (block.predecessors.empty()) {
                reached_memory_entry = true;
                append_alternative(result, unknown_alternative(graph.function, location.storage,
                                                                "memory state enters the function without a local store"));
                continue;
            }
            for (const auto edge_id : block.predecessors) {
                const auto& edge = graph.cfg_edges[static_cast<std::size_t>(edge_id - 1U)];
                if (edge.source == 0U) {
                    reached_memory_entry = true;
                    append_alternative(result, unknown_alternative(graph.function, location.storage,
                                                                    "memory state enters the function without a local store"));
                    continue;
                }
                std::string guard = point.guard;
                if (edge.guard_expression == "unknown" || edge.guard_expression.starts_with("unknown")) {
                    guard = "unknown(memory_path)";
                } else if (edge.guard_expression != "true" && guard.find(edge.guard_expression) == std::string::npos) {
                    guard = guard == "true" ? edge.guard_expression
                                              : "(" + guard + " && " + edge.guard_expression + ")";
                    if (guard.size() > 512U)
                        guard = "unknown(memory_guard_budget)";
                }
                pending.push_back(MemoryPoint{edge.source,
                                              graph.blocks[static_cast<std::size_t>(edge.source - 1U)].operations.size(),
                                              std::move(guard)});
            }
        }

        if (graph.cfg_incomplete) {
            append_alternative(result, unknown_alternative(graph.function, location.storage,
                                                            "an unresolved CFG route may supply memory contents"));
        }
        result.has_unresolved_remainder = graph.cfg_incomplete || reached_memory_entry || hit_state_budget ||
                                         hit_alias_budget || saw_unresolved_call ||
                                         std::ranges::any_of(result.alternatives, [](const auto& alternative) {
                                             return alternative.value.kind == GlobalDfgValueKind::unknown;
                                         });
        if (hit_state_budget)
            result.incomplete_reason = "visited_state_budget";
        else if (hit_alias_budget)
            result.incomplete_reason = "alias_candidate_budget";
        else if (saw_unresolved_call)
            result.incomplete_reason = "unknown_call_or_memory_history";
        else if (graph.cfg_incomplete)
            result.incomplete_reason = "incomplete_local_cfg";
        else if (reached_memory_entry && result.incomplete_reason.empty())
            result.incomplete_reason = graph.call_boundaries.empty() ? "no_dominating_exact_store"
                                                                     : "unknown_call_or_memory_history_across_blocks";
        else if (result.has_unresolved_remainder && result.incomplete_reason.empty())
            result.incomplete_reason = "may_alias_write";
        return result;
    }

    /// Resolves an SSA stack address or pointer value as an affine offset from the function-entry stack pointer.
    /// @param graph Immutable function graph owning the queried value and operations.
    /// @param value_id SSA identity currently being interpreted.
    /// @param stack_pointer Exact ABI stack-pointer storage slice that defines the expression's base.
    /// @param active_values SSA identities on the recursive evaluation path, used to reject cyclic expressions.
    /// @param policy Visited-state and call-depth limits for following preserved register values across calls.
    /// @param active_calls Call boundaries already expanded by the containing query.
    /// @param call_depth Current explicit interprocedural depth.
    /// @param additional_states Bounded work spent resolving pre-call values for preserved call effects.
    /// @return Exact signed byte displacement when the expression has one stack base and all PHI inputs agree.
    [[nodiscard]] std::optional<std::int64_t> stack_expression_delta_locked(
        const GlobalDfgLocalGraph& graph, GlobalDfgId value_id, const StorageLocation& stack_pointer,
        std::set<GlobalDfgId>& active_values, const GlobalDfgQueryPolicy& policy,
        std::set<std::string>& active_calls, std::size_t call_depth,
        std::size_t& additional_states) const {
        if (!active_values.insert(value_id).second)
            return std::nullopt;
        const auto value = find_value(graph, value_id);
        if (value == graph.values.end()) {
            active_values.erase(value_id);
            return std::nullopt;
        }
        if (value->kind == GlobalDfgValueKind::local_entry) {
            const auto result = value->storage == stack_pointer ? std::optional<std::int64_t>{0} : std::nullopt;
            active_values.erase(value_id);
            return result;
        }
        if (value->kind == GlobalDfgValueKind::phi) {
            std::optional<std::int64_t> common_delta;
            for (const auto input : value->inputs) {
                const auto input_delta = stack_expression_delta_locked(
                    graph, input, stack_pointer, active_values, policy, active_calls, call_depth, additional_states);
                if (!input_delta || (common_delta && *common_delta != *input_delta)) {
                    active_values.erase(value_id);
                    return std::nullopt;
                }
                common_delta = input_delta;
            }
            active_values.erase(value_id);
            return common_delta;
        }
        if (value->kind == GlobalDfgValueKind::call_effect && value->storage && value->call_site && graph.effect_profile &&
            graph.effect_profile->convention_is_established &&
            std::ranges::any_of(graph.effect_profile->preserved_storage, [&](const auto& preserved) {
                return storage_covers(preserved, *value->storage);
            }) &&
            !std::ranges::any_of(graph.effect_profile->volatile_storage, [&](const auto& volatile_slice) {
                return storage_overlaps(volatile_slice, *value->storage);
            })) {
            const auto boundary = std::ranges::find(graph.call_boundaries, *value->call_site,
                                                    &GlobalDfgCallBoundary::id);
            if (boundary == graph.call_boundaries.end() || active_calls.contains(boundary->id) ||
                call_depth >= policy.maximum_call_depth || additional_states >= policy.maximum_visited_states) {
                active_values.erase(value_id);
                return std::nullopt;
            }
            // The ABI profile makes this post-call register equal to its pre-call value, so derive its stack alias
            // from the caller's earlier Low P-code definition instead of treating the opaque effect as a new base.
            auto nested_policy = policy;
            nested_policy.maximum_visited_states -= additional_states;
            auto nested_calls = active_calls;
            const auto before_call = resolve_local_locked(
                graph, GlobalDfgProgramPoint{boundary->operation, GlobalDfgPointPosition::before,
                                             graph.graph_version},
                GlobalDfgLocation{*value->storage, false, {}}, nested_policy, nested_calls, call_depth);
            if (!before_call || before_call->has_unresolved_remainder || before_call->alternatives.empty() ||
                before_call->visited_states > nested_policy.maximum_visited_states) {
                active_values.erase(value_id);
                return std::nullopt;
            }
            additional_states += before_call->visited_states;
            std::optional<std::int64_t> common_delta;
            for (const auto& alternative : before_call->alternatives) {
                std::optional<std::int64_t> delta;
                if (alternative.value.kind == GlobalDfgValueKind::local_entry &&
                    alternative.value.storage == stack_pointer) {
                    delta = 0;
                } else if (alternative.value.value_id) {
                    delta = stack_expression_delta_locked(
                        graph, *alternative.value.value_id, stack_pointer, active_values, policy, active_calls,
                        call_depth, additional_states);
                }
                if (!delta || (common_delta && *common_delta != *delta)) {
                    active_values.erase(value_id);
                    return std::nullopt;
                }
                common_delta = delta;
            }
            active_values.erase(value_id);
            return common_delta;
        }
        if (value->kind != GlobalDfgValueKind::operation_output || !value->defining_operation) {
            active_values.erase(value_id);
            return std::nullopt;
        }

        const auto operation = find_operation(graph, *value->defining_operation);
        std::optional<std::int64_t> result;
        if (operation != graph.operations.end() && operation->low_pcode.opcode == PcodeOpcode::copy &&
            operation->inputs.size() == 1U) {
            result = stack_expression_delta_locked(graph, operation->inputs.front(), stack_pointer, active_values,
                                                   policy, active_calls, call_depth, additional_states);
        } else if (operation != graph.operations.end() &&
                   (operation->low_pcode.opcode == PcodeOpcode::int_add ||
                    operation->low_pcode.opcode == PcodeOpcode::int_sub) &&
                   operation->inputs.size() == 2U) {
            const auto left = find_value(graph, operation->inputs[0]);
            const auto right = find_value(graph, operation->inputs[1]);
            if (left != graph.values.end() && right != graph.values.end()) {
                const auto left_constant = signed_constant(*left);
                const auto right_constant = signed_constant(*right);
                if (right_constant) {
                    const auto base_delta = stack_expression_delta_locked(
                        graph, left->id, stack_pointer, active_values, policy, active_calls, call_depth,
                        additional_states);
                    if (base_delta) {
                        result = operation->low_pcode.opcode == PcodeOpcode::int_add
                                     ? checked_stack_add(*base_delta, *right_constant)
                                     : checked_stack_subtract(*base_delta, *right_constant);
                    }
                }
                if (!result && operation->low_pcode.opcode == PcodeOpcode::int_add && left_constant) {
                    const auto base_delta = stack_expression_delta_locked(
                        graph, right->id, stack_pointer, active_values, policy, active_calls, call_depth,
                        additional_states);
                    if (base_delta)
                        result = checked_stack_add(*base_delta, *left_constant);
                }
            }
        }
        active_values.erase(value_id);
        return result;
    }

    /// Resolves a stack-pointer value visible immediately before a call to one exact frame displacement.
    /// @param call Installed call boundary whose caller state supplies the stack pointer.
    /// @param policy State, call-depth, and alias limits inherited from the public query.
    /// @param active_calls Call boundaries already active on the resolution path.
    /// @param call_depth Number of nested call links already composed.
    /// @return Exact offset from entry SP, or no result when control, calls, or arithmetic make it ambiguous.
    [[nodiscard]] std::optional<std::int64_t> current_stack_delta_locked(
        const LocatedCall& call, const GlobalDfgQueryPolicy& policy, std::set<std::string>& active_calls,
        std::size_t call_depth, std::size_t& stack_resolution_states) const {
        if (!call.graph || !call.boundary || !call.graph->effect_profile ||
            !call.graph->effect_profile->stack_pointer)
            return std::nullopt;
        const auto& stack_pointer = *call.graph->effect_profile->stack_pointer;
        auto state = resolve_local_locked(*call.graph,
                                          GlobalDfgProgramPoint{call.boundary->operation,
                                                               GlobalDfgPointPosition::before},
                                          GlobalDfgLocation{stack_pointer, false, {}}, policy, active_calls,
                                          call_depth);
        if (state)
            stack_resolution_states += state->visited_states;
        if (!state || state->has_unresolved_remainder || state->alternatives.empty())
            return std::nullopt;
        if (stack_resolution_states > policy.maximum_visited_states)
            return std::nullopt;
        std::optional<std::int64_t> common_delta;
        for (const auto& alternative : state->alternatives) {
            std::optional<std::int64_t> delta;
            if (alternative.value.kind == GlobalDfgValueKind::local_entry &&
                alternative.value.storage == stack_pointer) {
                // Demand-only stack queries may return a stable symbolic entry without allocating a local SSA ID.
                delta = 0;
            } else if (alternative.value.value_id) {
                std::set<GlobalDfgId> active_values;
                delta = stack_expression_delta_locked(*call.graph, *alternative.value.value_id, stack_pointer,
                                                      active_values, policy, active_calls, call_depth,
                                                      stack_resolution_states);
            }
            if (!delta || (common_delta && *common_delta != *delta))
                return std::nullopt;
            common_delta = delta;
        }
        return common_delta;
    }

    /// Resolves caller pre-call state, applying only established and statically proven stack transforms.
    /// @param call Located immutable owner and exact call boundary.
    /// @param callee_location Storage demanded at the target function entry.
    /// @param policy Bounded resolver policy.
    /// @param active_calls Call boundaries already active on this query path.
    /// @param call_depth Current nested summary depth.
    /// @return Caller-state alternatives with the call-site provenance attached.
    [[nodiscard]] Result<GlobalDfgResolutionResult> resolve_call_input_locked(
        const LocatedCall& call, GlobalDfgLocation callee_location, const GlobalDfgQueryPolicy& policy,
        std::set<std::string>& active_calls, std::size_t call_depth) const {
        if (!call.boundary || !call.graph)
            return std::unexpected(missing_call_error());
        const auto [candidate_keys, residual_target, target_revision] =
            target_keys_locked(call.boundary->id, *call.boundary);
        static_cast<void>(target_revision);
        bool every_candidate_rejects_input = !candidate_keys.empty() && !residual_target;
        for (const auto& candidate_key : candidate_keys) {
            const auto candidate = functions_.find(candidate_key);
            if (candidate == functions_.end() || !candidate->second->calling_convention_profile ||
                convention_allows_argument(*candidate->second->calling_convention_profile, callee_location)) {
                every_candidate_rejects_input = false;
                break;
            }
        }
        if (every_candidate_rejects_input) {
            // A known convention proves that the requested register is not an argument. Keep an explicit unknown
            // boundary value because hand-written code may still observe machine state outside the formal ABI.
            GlobalDfgResolutionResult rejected;
            rejected.has_unresolved_remainder = true;
            rejected.incomplete_reason = "storage_not_an_argument_for_calling_convention";
            rejected.target_snapshot_version = target_snapshot_version_;
            for (const auto& candidate_key : candidate_keys) {
                auto alternative = unknown_alternative(
                    call.graph->function, callee_location.storage,
                    "target calling convention does not assign this storage to an argument");
                alternative.guard = "target(" + candidate_key + ")";
                append_alternative(rejected, std::move(alternative));
            }
            return rejected;
        }
        auto mapped = callee_location;
        std::size_t stack_resolution_states = 0U;
        if (callee_location.storage.space.name() == "stack") {
            const auto& profile = call.graph->effect_profile;
            const bool tail_transfer = call.boundary->kind == GlobalDfgCallKind::tail;
            if (!profile || !profile->convention_is_established || !profile->stack_pointer ||
                (!tail_transfer && !profile->return_address_size)) {
                GlobalDfgResolutionResult unknown;
                unknown.has_unresolved_remainder = true;
                unknown.incomplete_reason = "unknown_stack_frame_transform";
                append_alternative(unknown, unknown_alternative(call.graph->function, callee_location.storage,
                                                                 "stack correspondence requires an established call profile"));
                return unknown;
            }
            const auto delta = current_stack_delta_locked(call, policy, active_calls, call_depth,
                                                          stack_resolution_states);
            if (!delta) {
                GlobalDfgResolutionResult unknown;
                unknown.visited_states = stack_resolution_states;
                unknown.has_unresolved_remainder = true;
                unknown.incomplete_reason = stack_resolution_states >= policy.maximum_visited_states
                                                ? "visited_state_budget"
                                                : "unknown_stack_pointer_transform";
                append_alternative(unknown, unknown_alternative(
                                                call.graph->function, callee_location.storage,
                                                "dynamic or path-dependent stack-pointer state cannot map this slot"));
                return unknown;
            }
            if (mapped.storage.offset >
                static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())) {
                GlobalDfgResolutionResult unknown;
                unknown.has_unresolved_remainder = true;
                unknown.incomplete_reason = "unknown_stack_pointer_transform";
                append_alternative(unknown, unknown_alternative(
                                                call.graph->function, callee_location.storage,
                                                "stack location offset exceeds the signed frame-coordinate range"));
                return unknown;
            }
            // A normal CALL pushes a return address before callee entry. A tail transfer reuses the existing
            // continuation and must not shift the requested stack slot by another return-address width.
            if (!tail_transfer && mapped.storage.offset < *profile->return_address_size) {
                GlobalDfgResolutionResult return_address;
                return_address.has_unresolved_remainder = true;
                return_address.incomplete_reason = "callee_return_address_slot";
                append_alternative(return_address, unknown_alternative(
                                                        call.graph->function, callee_location.storage,
                                                        "requested callee stack bytes overlap the architectural return address"));
                return return_address;
            }
            auto entry_relative_offset = *delta;
            if (!tail_transfer) {
                const auto without_return_address = checked_stack_subtract(
                    static_cast<std::int64_t>(mapped.storage.offset),
                    static_cast<std::int64_t>(*profile->return_address_size));
                if (!without_return_address) {
                    GlobalDfgResolutionResult unknown;
                    unknown.has_unresolved_remainder = true;
                    unknown.incomplete_reason = "unknown_stack_pointer_transform";
                    append_alternative(unknown, unknown_alternative(
                                                    call.graph->function, callee_location.storage,
                                                    "stack slot arithmetic overflowed the frame coordinate"));
                    return unknown;
                }
                const auto combined = checked_stack_add(*without_return_address, entry_relative_offset);
                if (!combined) {
                    GlobalDfgResolutionResult unknown;
                    unknown.has_unresolved_remainder = true;
                    unknown.incomplete_reason = "unknown_stack_pointer_transform";
                    append_alternative(unknown, unknown_alternative(
                                                    call.graph->function, callee_location.storage,
                                                    "stack frame displacement overflowed the caller coordinate"));
                    return unknown;
                }
                entry_relative_offset = *combined;
            } else {
                const auto combined = checked_stack_add(static_cast<std::int64_t>(mapped.storage.offset),
                                                        entry_relative_offset);
                if (!combined) {
                    GlobalDfgResolutionResult unknown;
                    unknown.has_unresolved_remainder = true;
                    unknown.incomplete_reason = "unknown_stack_pointer_transform";
                    append_alternative(unknown, unknown_alternative(
                                                    call.graph->function, callee_location.storage,
                                                    "tail-transfer stack frame displacement overflowed"));
                    return unknown;
                }
                entry_relative_offset = *combined;
            }
            if (entry_relative_offset < 0) {
                // Local outgoing arguments commonly live below the caller's entry RSP after a stack reservation.
                // Keep that signed coordinate as a stack-pointer-relative memory query instead of wrapping it into
                // the unsigned StorageLocation offset and accidentally reading an unrelated upper-frame slot.
                mapped.memory_contents = true;
                mapped.memory_base = *profile->stack_pointer;
                mapped.memory_offset = entry_relative_offset;
                std::set<std::string> observed_memory_spaces;
                bool has_unqualified_store = false;
                bool has_relevant_store = false;
                for (const auto& operation : call.graph->operations) {
                    if (operation.low_pcode.opcode != PcodeOpcode::store)
                        continue;
                    has_relevant_store = true;
                    if (!operation.low_pcode.memory_space) {
                        has_unqualified_store = true;
                        continue;
                    }
                    if (!callee_location.memory_space ||
                        *callee_location.memory_space == *operation.low_pcode.memory_space)
                        observed_memory_spaces.insert(operation.low_pcode.memory_space->name());
                }
                if (callee_location.memory_space) {
                    mapped.memory_space = callee_location.memory_space;
                } else if (observed_memory_spaces.size() == 1U && !has_unqualified_store) {
                    mapped.memory_space = AddressSpaceId{*observed_memory_spaces.begin()};
                } else if (has_relevant_store) {
                    GlobalDfgResolutionResult unknown;
                    unknown.has_unresolved_remainder = true;
                    unknown.incomplete_reason = "stack_memory_space_ambiguous";
                    append_alternative(unknown, unknown_alternative(
                        call.graph->function, callee_location.storage,
                        "negative stack argument coordinates require one known STORE address space"));
                    return unknown;
                }
            } else {
                mapped.storage.offset = static_cast<std::uint64_t>(entry_relative_offset);
            }
            if (mapped.storage.space.name() == "stack") {
                std::set<std::string> observed_memory_spaces;
                bool has_unqualified_store = false;
                bool has_store = false;
                for (const auto& operation : call.graph->operations) {
                    if (operation.low_pcode.opcode != PcodeOpcode::store)
                        continue;
                    has_store = true;
                    if (!operation.low_pcode.memory_space) {
                        has_unqualified_store = true;
                        continue;
                    }
                    if (!callee_location.memory_space ||
                        *callee_location.memory_space == *operation.low_pcode.memory_space)
                        observed_memory_spaces.insert(operation.low_pcode.memory_space->name());
                }
                if (callee_location.memory_contents) {
                    // Explicit memory-content queries keep the caller-selected address space and use real STOREs.
                    mapped.memory_contents = true;
                } else if (callee_location.memory_space) {
                    // An explicitly selected memory space means the caller asks about bytes, not a normalized slot.
                    mapped.memory_contents = true;
                } else if (observed_memory_spaces.size() == 1U && !has_unqualified_store) {
                    // Raw Low P-code carries stack arguments through STORE addresses, while hand-normalized fixtures
                    // may still use stack-space COPYs; infer the memory path only when its space is unambiguous.
                    mapped.memory_contents = true;
                    if (!mapped.memory_space)
                        mapped.memory_space = AddressSpaceId{*observed_memory_spaces.begin()};
                } else if (observed_memory_spaces.size() > 1U || has_unqualified_store || has_store) {
                    GlobalDfgResolutionResult unknown;
                    unknown.has_unresolved_remainder = true;
                    unknown.incomplete_reason = "stack_memory_space_ambiguous";
                    append_alternative(unknown, unknown_alternative(
                                                    call.graph->function, mapped.storage,
                                                    "stack argument STOREs do not identify one memory space"));
                    return unknown;
                }
            }
        }
        auto input_policy = policy;
        std::size_t prior_stack_states = 0U;
        if (callee_location.storage.space.name() == "stack") {
            // Reuse the stack work already spent on frame mapping so the nested LOAD resolution stays inside the
            // caller's original per-query budget rather than receiving a second full allowance.
            prior_stack_states = stack_resolution_states;
            input_policy.maximum_visited_states -= std::min(input_policy.maximum_visited_states, prior_stack_states);
        }
        auto result = resolve_local_locked(*call.graph,
                                           GlobalDfgProgramPoint{call.boundary->operation,
                                                                GlobalDfgPointPosition::before},
                                           mapped, input_policy, active_calls, call_depth);
        if (!result)
            return std::unexpected(result.error());
        result->visited_states += prior_stack_states;
        if (call.boundary->kind == GlobalDfgCallKind::tail &&
            callee_location.storage.space.name() == "stack") {
            const auto callers = incoming_calls_.find(function_key(call.graph->function));
            if (callers != incoming_calls_.end()) {
                auto expanded = *result;
                expanded.alternatives.clear();
                for (const auto& alternative : result->alternatives) {
                    const bool is_transit_entry = alternative.value.kind == GlobalDfgValueKind::local_entry &&
                                                  alternative.value.storage == mapped.storage;
                    if (!is_transit_entry) {
                        append_alternative(expanded, alternative);
                        continue;
                    }
                    bool found_caller = false;
                    for (const auto& caller_site : callers->second) {
                        const auto caller = locate_call_locked(caller_site);
                        if (!caller.boundary || !caller.graph)
                            continue;
                        const auto [caller_targets, caller_residual, caller_target_version] =
                            target_keys_locked(caller_site, *caller.boundary);
                        static_cast<void>(caller_target_version);
                        if (std::ranges::find(caller_targets, function_key(call.graph->function)) ==
                            caller_targets.end())
                            continue;
                        found_caller = true;
                        if (call_depth + 1U >= policy.maximum_call_depth || active_calls.contains(caller_site)) {
                            expanded.has_unresolved_remainder = true;
                            expanded.incomplete_reason = call_depth + 1U >= policy.maximum_call_depth
                                                             ? "call_depth_budget"
                                                             : "tail_input_caller_cycle";
                            append_alternative(expanded, unknown_alternative(
                                caller.graph->function, callee_location.storage,
                                "tail input reached a repeated or depth-limited caller frame"));
                            continue;
                        }
                        auto caller_calls = active_calls;
                        caller_calls.insert(caller_site);
                        auto caller_input = resolve_call_input_locked(
                            caller, GlobalDfgLocation{mapped.storage, false, {}}, policy, caller_calls,
                            call_depth + 1U);
                        if (!caller_input) {
                            expanded.has_unresolved_remainder = true;
                            if (expanded.incomplete_reason.empty())
                                expanded.incomplete_reason = "tail_input_caller_resolution_failed";
                            append_alternative(expanded, unknown_alternative(
                                caller.graph->function, callee_location.storage,
                                "tail input could not be mapped through its installed caller"));
                            continue;
                        }
                        expanded.visited_states = std::min(
                            policy.maximum_visited_states,
                            expanded.visited_states + std::min(caller_input->visited_states,
                                policy.maximum_visited_states -
                                    std::min(expanded.visited_states, policy.maximum_visited_states)));
                        expanded.summary_cache_hits += caller_input->summary_cache_hits;
                        const auto target_guard = "target(" + function_key(call.graph->function) + ")";
                        for (auto caller_alternative : caller_input->alternatives) {
                            caller_alternative.guard = alternative.guard == "true"
                                ? caller_alternative.guard
                                : "(" + alternative.guard + " && " + caller_alternative.guard + ")";
                            if (!caller_residual)
                                caller_alternative.guard = caller_alternative.guard == "true"
                                    ? target_guard
                                    : "(" + target_guard + " && " + caller_alternative.guard + ")";
                            append_alternative(expanded, std::move(caller_alternative));
                        }
                        expanded.has_unresolved_remainder = expanded.has_unresolved_remainder ||
                                                            caller_residual ||
                                                            caller_input->has_unresolved_remainder;
                        if (expanded.incomplete_reason.empty() && !caller_input->incomplete_reason.empty())
                            expanded.incomplete_reason = caller_input->incomplete_reason;
                    }
                    if (!found_caller)
                        append_alternative(expanded, alternative);
                }
                *result = std::move(expanded);
            }
        }
        for (auto& alternative : result->alternatives) {
            alternative.provenance.push_back(GlobalDfgNodeRef{call.graph->function, call.graph->graph_version,
                                                              call.boundary->operation, true});
        }
        return result;
    }

    /// Reports one finite-domain result from the reachable call-graph storage-preservation analysis.
    struct TargetPreservationSummary final {
        /// True only when every reachable candidate and modeled path preserves the requested slice.
        bool preserves{};
        /// Number of distinct function summaries examined for this query or zero on a cache hit.
        std::size_t visited_functions{};
        /// True when the versioned summary cache supplied the result.
        bool cache_hit{};
        /// Stable reason when the analysis could not prove preservation within its state budget.
        std::string incomplete_reason;
    };

    /// Solves call-target storage preservation with a finite descending worklist over its reachable call graph.
    /// Starting from locally safe functions lets a pure recursive SCC reach the preserving fixed point; any local
    /// write, incomplete target, or unsafe callee removes preservation and propagates that fact to its callers.
    /// @param function Candidate callee identity whose output relation is being summarized.
    /// @param storage Exact caller/callee storage slice queried; empty slices cannot establish preservation.
    /// @param maximum_visited_functions Shared query-state allowance for distinct reachable function summaries.
    /// @return Revision-keyed preservation fact, bounded work cost, cache status, and any incompleteness reason.
    [[nodiscard]] TargetPreservationSummary target_preserves_storage_locked(
        const FunctionKey& function, const StorageLocation& storage,
        std::size_t maximum_visited_functions) const {
        struct FunctionSummary final {
            /// Whether this graph's local operations and declared machine effects preserve the requested bytes.
            bool locally_preserving{};
            /// Every installed callee target that must also preserve the same storage slice.
            std::vector<std::string> callees;
        };
        TargetPreservationSummary result;
        const auto root_key = function_key(function);
        const auto root = functions_.find(root_key);
        if (root == functions_.end()) {
            result.incomplete_reason = "candidate_graph_unavailable";
            return result;
        }
        if (storage.size == 0U) {
            result.incomplete_reason = "empty_storage_slice";
            return result;
        }

        // The signature pins body revisions and only reachable target sets, so a changed SCC cannot reuse stale
        // preservation facts while edits to a disconnected component keep this bounded cache entry valid.
        const auto dependency_signature = target_dependency_signature_locked(*root->second);
        const auto cache_key = root_key + "/" + storage_key(storage) + "/" + dependency_signature;
        {
            std::lock_guard cache_lock{target_preservation_cache_mutex_};
            const auto cached = target_preservation_cache_.find(cache_key);
            if (cached != target_preservation_cache_.end()) {
                if (maximum_visited_functions == 0U) {
                    result.incomplete_reason = "call_summary_state_budget";
                    return result;
                }
                result.preserves = cached->second;
                result.visited_functions = 1U;
                result.cache_hit = true;
                return result;
            }
        }

        std::unordered_map<std::string, FunctionSummary> summaries;
        std::deque<std::string> pending{root_key};
        while (!pending.empty()) {
            auto current_key = std::move(pending.front());
            pending.pop_front();
            if (summaries.contains(current_key))
                continue;
            if (result.visited_functions >= maximum_visited_functions) {
                result.incomplete_reason = "call_summary_state_budget";
                return result;
            }
            ++result.visited_functions;
            const auto graph = functions_.find(current_key);
            if (graph == functions_.end()) {
                summaries.emplace(std::move(current_key), FunctionSummary{false, {}});
                continue;
            }

            const auto& local = *graph->second;
            FunctionSummary summary;
            summary.locally_preserving = !local.cfg_incomplete && !local.has_unmodeled_control_flow &&
                !std::ranges::any_of(local.operations, [&](const GlobalDfgOperation& operation) {
                    return operation.low_pcode.output && storage_overlaps(*operation.low_pcode.output, storage);
                });
            if (local.effect_profile && local.effect_profile->convention_is_established &&
                std::ranges::any_of(local.effect_profile->volatile_storage, [&](const StorageLocation& volatile_slice) {
                    return storage_overlaps(volatile_slice, storage);
                }))
                summary.locally_preserving = false;

            if (!local.call_boundaries.empty()) {
                const bool profile_preserves_calls = local.effect_profile &&
                    local.effect_profile->convention_is_established &&
                    std::ranges::any_of(local.effect_profile->preserved_storage,
                                        [&](const StorageLocation& preserved_slice) {
                                            return storage_covers(preserved_slice, storage);
                                        }) &&
                    !std::ranges::any_of(local.effect_profile->volatile_storage,
                                         [&](const StorageLocation& volatile_slice) {
                                             return storage_overlaps(volatile_slice, storage);
                                         });
                summary.locally_preserving = summary.locally_preserving && profile_preserves_calls;
            }

            for (const auto& nested_call : local.call_boundaries) {
                const auto [nested_targets, residual, revision] = target_keys_locked(nested_call.id, nested_call);
                static_cast<void>(revision);
                if (nested_targets.empty() || residual)
                    summary.locally_preserving = false;
                for (const auto& nested_target_key : nested_targets) {
                    if (!functions_.contains(nested_target_key)) {
                        summary.locally_preserving = false;
                        continue;
                    }
                    summary.callees.push_back(nested_target_key);
                    pending.push_back(nested_target_key);
                }
            }
            summaries.emplace(std::move(current_key), std::move(summary));
        }

        // This is a descending finite lattice: every function begins at its local upper bound, and an unsafe callee
        // can only remove preservation from its callers. A cycle without a base clobber therefore terminates safely.
        std::unordered_map<std::string, bool> preserves;
        std::unordered_map<std::string, std::vector<std::string>> callers_by_callee;
        std::deque<std::string> unsafe_functions;
        for (const auto& [current_key, summary] : summaries) {
            preserves.emplace(current_key, summary.locally_preserving);
            if (!summary.locally_preserving)
                unsafe_functions.push_back(current_key);
            for (const auto& callee_key : summary.callees)
                callers_by_callee[callee_key].push_back(current_key);
        }
        while (!unsafe_functions.empty()) {
            auto unsafe_key = std::move(unsafe_functions.front());
            unsafe_functions.pop_front();
            const auto callers = callers_by_callee.find(unsafe_key);
            if (callers == callers_by_callee.end())
                continue;
            for (const auto& caller_key : callers->second) {
                auto caller_state = preserves.find(caller_key);
                if (caller_state == preserves.end() || !caller_state->second)
                    continue;
                caller_state->second = false;
                unsafe_functions.push_back(caller_key);
            }
        }
        const auto root_state = preserves.find(root_key);
        result.preserves = root_state != preserves.end() && root_state->second;

        // Only completed facts enter the fixed-size cache; a query stopped by its state budget cannot poison a
        // later query with a larger allowance.
        constexpr std::size_t maximum_preservation_cache_entries = 512U;
        {
            std::lock_guard cache_lock{target_preservation_cache_mutex_};
            if (!target_preservation_cache_.contains(cache_key)) {
                if (target_preservation_cache_order_.size() >= maximum_preservation_cache_entries) {
                    target_preservation_cache_.erase(target_preservation_cache_order_.front());
                    target_preservation_cache_order_.pop_front();
                }
                target_preservation_cache_order_.push_back(cache_key);
            }
            target_preservation_cache_.insert_or_assign(cache_key, result.preserves);
        }
        return result;
    }

    /// Resolves a requested storage slice at every modeled terminating exit of one known function.
    /// @param graph Immutable callee graph whose exit state is queried.
    /// @param location Exact register or memory location whose state is requested.
    /// @param policy Shared state, depth, and alias budgets for nested resolution.
    /// @param active_calls Call boundaries already active on the current resolution path.
    /// @param call_depth Current explicit summary depth.
    /// @return Joined exit alternatives, retaining uncertainty from missing exits and incomplete local control flow.
    [[nodiscard]] GlobalDfgResolutionResult resolve_function_exit_locked(
        const GlobalDfgLocalGraph& graph, const GlobalDfgLocation& location, const GlobalDfgQueryPolicy& policy,
        const std::set<std::string>& active_calls, std::size_t call_depth) const {
        GlobalDfgResolutionResult result;
        result.graph_version = graph.graph_version;
        result.target_snapshot_version = target_snapshot_version_;
        if (graph.cfg_incomplete || graph.has_unmodeled_control_flow) {
            result.has_unresolved_remainder = true;
            result.incomplete_reason = graph.has_unmodeled_control_flow ? "unmodeled_local_control_flow"
                                                                        : "incomplete_local_cfg";
        }

        const auto reachable_blocks = reachable_block_ids(graph);
        bool saw_exit = false;
        for (const auto& block : graph.blocks) {
            if (!reachable_blocks.contains(block.id))
                continue;
            if (!block.successors.empty()) {
                const auto tail_boundary = std::ranges::find_if(
                    graph.call_boundaries, [&](const auto& boundary) {
                        return boundary.block == block.id && boundary.kind == GlobalDfgCallKind::tail;
                    });
                if (tail_boundary == graph.call_boundaries.end())
                    continue;
                saw_exit = true;
                if (call_depth >= policy.maximum_call_depth || active_calls.contains(tail_boundary->id)) {
                    result.has_unresolved_remainder = true;
                    if (result.incomplete_reason.empty())
                        result.incomplete_reason = call_depth >= policy.maximum_call_depth
                                                       ? "call_depth_budget"
                                                       : "recursive_tail_transfer_cycle";
                    append_alternative(result, unknown_alternative(
                        graph.function, location.storage,
                        "tail-transfer exit could not be followed within the active call bounds"));
                    continue;
                }
                const auto remaining_states = policy.maximum_visited_states -
                    std::min(result.visited_states, policy.maximum_visited_states);
                if (remaining_states == 0U) {
                    result.has_unresolved_remainder = true;
                    result.incomplete_reason = "visited_state_budget";
                    append_alternative(result, unknown_alternative(
                        graph.function, location.storage, "query budget stopped tail-transfer output resolution"));
                    break;
                }
                auto tail_policy = policy;
                tail_policy.maximum_visited_states = remaining_states;
                auto tail_calls = active_calls;
                tail_calls.insert(tail_boundary->id);
                const auto tail_call = locate_call_locked(tail_boundary->id);
                const auto tail_result = resolve_call_output_locked(
                    tail_call, location, tail_policy, tail_calls, call_depth + 1U);
                if (!tail_call.boundary || !tail_call.graph) {
                    result.has_unresolved_remainder = true;
                    if (result.incomplete_reason.empty())
                        result.incomplete_reason = "tail_transfer_target_unavailable";
                    append_alternative(result, unknown_alternative(
                        graph.function, location.storage, "tail-transfer call owner was not installed"));
                    continue;
                }
                result.visited_states += std::min(tail_result.visited_states, remaining_states);
                result.summary_cache_hits += tail_result.summary_cache_hits;
                for (auto alternative : tail_result.alternatives)
                    append_alternative(result, std::move(alternative));
                result.has_unresolved_remainder = result.has_unresolved_remainder ||
                                                  tail_result.has_unresolved_remainder;
                if (result.incomplete_reason.empty() && !tail_result.incomplete_reason.empty())
                    result.incomplete_reason = tail_result.incomplete_reason;
                continue;
            }
            saw_exit = true;
            if (block.operations.empty()) {
                result.has_unresolved_remainder = true;
                if (result.incomplete_reason.empty())
                    result.incomplete_reason = "empty_callee_exit";
                append_alternative(result, unknown_alternative(graph.function, location.storage,
                                                               "callee has an empty modeled exit block"));
                continue;
            }

            const auto remaining_states = policy.maximum_visited_states -
                std::min(result.visited_states, policy.maximum_visited_states);
            if (remaining_states == 0U) {
                result.has_unresolved_remainder = true;
                result.incomplete_reason = "visited_state_budget";
                break;
            }
            auto exit_policy = policy;
            exit_policy.maximum_visited_states = remaining_states;
            auto nested_calls = active_calls;
            const auto exit = resolve_local_locked(
                graph,
                GlobalDfgProgramPoint{block.operations.back(), GlobalDfgPointPosition::after, graph.graph_version},
                location, exit_policy, nested_calls, call_depth);
            if (!exit) {
                result.has_unresolved_remainder = true;
                if (result.incomplete_reason.empty())
                    result.incomplete_reason = "callee_exit_resolution_failed";
                append_alternative(result, unknown_alternative(graph.function, location.storage,
                                                               "callee exit state could not be resolved"));
                continue;
            }
            result.visited_states += std::min(exit->visited_states, remaining_states);
            result.summary_cache_hits += exit->summary_cache_hits;
            for (const auto& alternative : exit->alternatives)
                append_alternative(result, alternative);
            result.has_unresolved_remainder = result.has_unresolved_remainder || exit->has_unresolved_remainder;
            if (result.incomplete_reason.empty() && !exit->incomplete_reason.empty())
                result.incomplete_reason = exit->incomplete_reason;
        }

        if (!saw_exit) {
            result.has_unresolved_remainder = true;
            if (result.incomplete_reason.empty())
                result.incomplete_reason = "callee_has_no_reachable_exit";
            append_alternative(result, unknown_alternative(graph.function, location.storage,
                                                           "callee has no modeled terminating exit"));
        } else if (result.alternatives.empty()) {
            result.has_unresolved_remainder = true;
            if (result.incomplete_reason.empty())
                result.incomplete_reason = "callee_exit_has_no_value_alternative";
            append_alternative(result, unknown_alternative(graph.function, location.storage,
                                                           "callee exit produced no value alternative"));
        }
        return result;
    }

    /// Produces call-output alternatives from the current target-set snapshot and established preservation facts.
    /// @param call Exact call boundary and immutable caller graph.
    /// @param location Caller storage slice requested after the operation.
    /// @param policy Bounded resolver policy.
    /// @param active_calls Call boundaries already active on the current query path.
    /// @param call_depth Current explicit summary depth.
    /// @return Candidate-specific register or memory values with unresolved target and path effects retained.
    [[nodiscard]] GlobalDfgResolutionResult resolve_call_output_locked(
        const LocatedCall& call, const GlobalDfgLocation& location, const GlobalDfgQueryPolicy& policy,
        std::set<std::string>& active_calls, std::size_t call_depth) const {
        GlobalDfgResolutionResult result;
        if (!call.boundary || !call.graph) {
            result.has_unresolved_remainder = true;
            result.incomplete_reason = "missing_call_owner";
            return result;
        }
        const auto [target_keys, residual, target_version] =
            target_keys_locked(call.boundary->id, *call.boundary);
        static_cast<void>(target_version);

        /// Adds nested resolver work without allowing a composed call query to exceed its public state budget.
        /// @param nested_states Visited states reported by one candidate's caller-side preservation lookup.
        /// @return No value; saturates the aggregate count at the same explicit policy limit.
        const auto accumulate_nested_cost = [&](std::size_t nested_states) {
            const auto bounded_total = std::min(result.visited_states, policy.maximum_visited_states);
            const auto remaining = policy.maximum_visited_states - bounded_total;
            result.visited_states = nested_states > remaining ? policy.maximum_visited_states
                                                               : bounded_total + nested_states;
        };

        if (location.memory_contents) {
            if (call_depth >= policy.maximum_call_depth) {
                result.has_unresolved_remainder = true;
                result.incomplete_reason = "call_depth_budget";
                append_alternative(result, unknown_alternative(call.graph->function, location.storage,
                                                               "memory summary call-depth budget was exhausted"));
                return result;
            }
            /// Combines one callee's known write fragments with the pre-call bytes they leave untouched.
            /// @param callee_alternative Partial fragment map that reaches the callee's incoming memory.
            /// @param caller_alternative Exact caller-side value or complete fragment map before the call.
            /// @param target_guard Predicate identifying the candidate target that supplied the writes.
            /// @return Complete composed alternative, or no value when either side lacks exact bytes.
            const auto compose_entry_fragments = [&](const GlobalDfgResolutionAlternative& callee_alternative,
                                                     const GlobalDfgResolutionAlternative& caller_alternative,
                                                     std::string_view target_guard)
                -> std::optional<GlobalDfgResolutionAlternative> {
                constexpr std::uint32_t maximum_composed_memory_bytes = 4096U;
                const auto width = location.storage.size;
                if (width == 0U || width > maximum_composed_memory_bytes ||
                    caller_alternative.value.kind == GlobalDfgValueKind::unknown ||
                    caller_alternative.value.memory_reaches_entry)
                    return std::nullopt;
                std::vector<std::optional<GlobalDfgMemoryComponent>> bytes(width);
                if (!caller_alternative.value.memory_components.empty()) {
                    for (const auto& component : caller_alternative.value.memory_components) {
                        const auto component_end = static_cast<std::uint64_t>(component.destination_byte_offset) +
                                                   component.size_bytes;
                        if (component_end > width || component.size_bytes == 0U)
                            return std::nullopt;
                        for (std::uint32_t offset = 0U; offset < component.size_bytes; ++offset) {
                            const auto destination = component.destination_byte_offset + offset;
                            bytes[destination] = GlobalDfgMemoryComponent{
                                component.source_value, destination, component.source_byte_offset + offset, 1U,
                                component.source_store};
                        }
                    }
                } else if (caller_alternative.value.value_id && caller_alternative.value.function &&
                           caller_alternative.value.graph_version && caller_alternative.value.storage &&
                           caller_alternative.value.storage->size >= width) {
                    const GlobalDfgMemoryComponent caller_source{
                        GlobalDfgNodeRef{*caller_alternative.value.function,
                                         *caller_alternative.value.graph_version,
                                         *caller_alternative.value.value_id, false},
                        0U, 0U, width};
                    for (std::uint32_t offset = 0U; offset < width; ++offset)
                        bytes[offset] = GlobalDfgMemoryComponent{caller_source.source_value, offset, offset, 1U,
                                                                caller_source.source_store};
                } else {
                    return std::nullopt;
                }

                for (const auto& component : callee_alternative.value.memory_components) {
                    const auto component_end = static_cast<std::uint64_t>(component.destination_byte_offset) +
                                               component.size_bytes;
                    if (component_end > width || component.size_bytes == 0U)
                        return std::nullopt;
                    for (std::uint32_t offset = 0U; offset < component.size_bytes; ++offset) {
                        const auto destination = component.destination_byte_offset + offset;
                        bytes[destination] = GlobalDfgMemoryComponent{
                            component.source_value, destination, component.source_byte_offset + offset, 1U,
                            component.source_store};
                    }
                }
                if (!std::ranges::all_of(bytes, [](const auto& byte) { return byte.has_value(); }))
                    return std::nullopt;

                GlobalDfgResolutionAlternative composed;
                composed.value.kind = GlobalDfgValueKind::memory_result;
                composed.value.function = call.graph->function;
                composed.value.graph_version = call.graph->graph_version;
                composed.value.storage = location.storage;
                composed.value.detail =
                    "interprocedural_address_ordered_byte_fragments; scalar endianness is not inferred";
                composed.guard = target_guard == "true" ? caller_alternative.guard
                    : caller_alternative.guard == "true" ? std::string{target_guard}
                    : "(" + std::string{target_guard} + " && " + caller_alternative.guard + ")";
                if (callee_alternative.guard != "true")
                    composed.guard = composed.guard == "true" ? callee_alternative.guard
                        : "(" + composed.guard + " && " + callee_alternative.guard + ")";
                composed.certainty = caller_alternative.certainty;
                composed.provenance = caller_alternative.provenance;
                composed.provenance.insert(composed.provenance.end(), callee_alternative.provenance.begin(),
                                           callee_alternative.provenance.end());
                composed.provenance.push_back(
                    GlobalDfgNodeRef{call.graph->function, call.graph->graph_version,
                                     call.boundary->operation, true});
                for (std::uint32_t start = 0U; start < width;) {
                    const auto source = bytes[start]->source_value;
                    const auto source_offset = bytes[start]->source_byte_offset;
                    const auto source_store = bytes[start]->source_store;
                    std::uint32_t end = start + 1U;
                    while (end < width && bytes[end]->source_value == source &&
                           bytes[end]->source_byte_offset == source_offset + end - start &&
                           bytes[end]->source_store == source_store)
                        ++end;
                    composed.value.memory_components.push_back(
                        GlobalDfgMemoryComponent{source, start, source_offset, end - start, source_store});
                    start = end;
                }
                return composed;
            };

            for (const auto& target_key : target_keys) {
                const auto target = functions_.find(target_key);
                if (target == functions_.end()) {
                    result.has_unresolved_remainder = true;
                    if (result.incomplete_reason.empty())
                        result.incomplete_reason = "candidate_graph_unavailable";
                    append_alternative(result, unknown_alternative(call.graph->function, location.storage,
                                                                   "callee graph is unavailable for memory summary"));
                    continue;
                }
                const auto reachable_blocks = reachable_block_ids(*target->second);
                auto target_memory_location = location;
                bool target_stores_proven_disjoint = false;
                if (location.storage.space.name() == "const" && target->second->call_boundaries.empty()) {
                    bool saw_reachable_store = false;
                    bool every_store_address_known = true;
                    bool saw_overlapping_store = false;
                    std::optional<std::pair<StorageLocation, std::int64_t>> matching_symbolic_address;
                    const auto query_end = location.storage.offset <=
                                                   std::numeric_limits<std::uint64_t>::max() - location.storage.size
                                               ? std::optional<std::uint64_t>{location.storage.offset +
                                                                             location.storage.size}
                                               : std::nullopt;
                    for (const auto& access : target->second->memory_accesses) {
                        if (!access.is_write || !target->second->operation_blocks.contains(access.operation) ||
                            !reachable_blocks.contains(target->second->operation_blocks.at(access.operation)))
                            continue;
                        const auto operation = find_operation(*target->second, access.operation);
                        if (operation == target->second->operations.end() ||
                            operation->low_pcode.opcode != PcodeOpcode::store)
                            continue;
                        saw_reachable_store = true;
                        if (!location.memory_space || operation->low_pcode.memory_space != location.memory_space ||
                            !access.normalized_base || !access.normalized_offset || access.size_bytes == 0U) {
                            every_store_address_known = false;
                            continue;
                        }

                        std::optional<std::uint64_t> base_address;
                        if (access.normalized_base->space.name() == "const") {
                            base_address = access.normalized_base->offset;
                        } else {
                            std::set<std::string> input_calls = active_calls;
                            auto input = resolve_call_input_locked(
                                call, GlobalDfgLocation{*access.normalized_base, false, {}}, policy, input_calls,
                                call_depth);
                            if (!input || input->has_unresolved_remainder || input->alternatives.size() != 1U) {
                                every_store_address_known = false;
                                continue;
                            }
                            accumulate_nested_cost(input->visited_states);
                            result.summary_cache_hits += input->summary_cache_hits;
                            const auto& pointer = input->alternatives.front().value;
                            base_address = pointer.constant_value;
                            if (!base_address && pointer.function == call.graph->function && pointer.value_id &&
                                pointer.graph_version == call.graph->graph_version) {
                                std::set<GlobalDfgId> active_values;
                                base_address = evaluate_constant_value_locked(*call.graph, *pointer.value_id,
                                                                              active_values);
                            }
                        }
                        if (!base_address) {
                            every_store_address_known = false;
                            continue;
                        }
                        std::optional<std::uint64_t> store_address;
                        if (*access.normalized_offset >= 0) {
                            const auto displacement = static_cast<std::uint64_t>(*access.normalized_offset);
                            if (*base_address <= std::numeric_limits<std::uint64_t>::max() - displacement)
                                store_address = *base_address + displacement;
                        } else {
                            const auto displacement = static_cast<std::uint64_t>(
                                -(*access.normalized_offset + 1)) + 1U;
                            if (*base_address >= displacement)
                                store_address = *base_address - displacement;
                        }
                        if (!store_address || !query_end ||
                            *store_address > std::numeric_limits<std::uint64_t>::max() - access.size_bytes) {
                            every_store_address_known = false;
                            continue;
                        }
                        const auto store_end = *store_address + access.size_bytes;
                        const bool overlaps = *store_address < *query_end && location.storage.offset < store_end;
                        if (!overlaps)
                            continue;
                        saw_overlapping_store = true;
                        if (*store_address != location.storage.offset || access.size_bytes != location.storage.size ||
                            (matching_symbolic_address &&
                             *matching_symbolic_address !=
                                 std::pair{*access.normalized_base, *access.normalized_offset})) {
                            every_store_address_known = false;
                            continue;
                        }
                        matching_symbolic_address = std::pair{*access.normalized_base, *access.normalized_offset};
                    }
                    if (saw_reachable_store && every_store_address_known && !saw_overlapping_store)
                        target_stores_proven_disjoint = true;
                    else if (saw_reachable_store && every_store_address_known && saw_overlapping_store &&
                             matching_symbolic_address) {
                        target_memory_location.memory_base = matching_symbolic_address->first;
                        target_memory_location.memory_offset = matching_symbolic_address->second;
                    }
                }
                if (target_stores_proven_disjoint) {
                    std::set<std::string> caller_calls = active_calls;
                    auto caller_state = resolve_local_locked(
                        *call.graph,
                        GlobalDfgProgramPoint{call.boundary->operation, GlobalDfgPointPosition::before,
                                              call.graph->graph_version},
                        location, policy, caller_calls, call_depth);
                    if (!caller_state) {
                        result.has_unresolved_remainder = true;
                        if (result.incomplete_reason.empty())
                            result.incomplete_reason = "caller_memory_base_resolution_failed";
                        append_alternative(result, unknown_alternative(
                            call.graph->function, location.storage,
                            "caller memory before a proven-disjoint callee store could not be resolved"));
                        continue;
                    }
                    accumulate_nested_cost(caller_state->visited_states);
                    result.summary_cache_hits += caller_state->summary_cache_hits;
                    const auto target_guard = "target(" + target_key + ")";
                    for (auto alternative : caller_state->alternatives) {
                        alternative.guard = target_guard + " && " + alternative.guard;
                        alternative.provenance.push_back(GlobalDfgNodeRef{
                            call.graph->function, call.graph->graph_version, call.boundary->operation, true});
                        append_alternative(result, std::move(alternative));
                    }
                    result.has_unresolved_remainder = result.has_unresolved_remainder ||
                                                      caller_state->has_unresolved_remainder;
                    if (result.incomplete_reason.empty() && !caller_state->incomplete_reason.empty())
                        result.incomplete_reason = caller_state->incomplete_reason;
                    continue;
                }
                bool saw_exit = false;
                for (const auto& block : target->second->blocks) {
                    if (!reachable_blocks.contains(block.id) || !block.successors.empty())
                        continue;
                    saw_exit = true;
                    if (block.operations.empty()) {
                        result.has_unresolved_remainder = true;
                        if (result.incomplete_reason.empty())
                            result.incomplete_reason = "empty_callee_exit";
                        continue;
                    }
                    std::set<std::string> nested_calls = active_calls;
                    auto exit_state = resolve_local_locked(
                        *target->second,
                        GlobalDfgProgramPoint{block.operations.back(), GlobalDfgPointPosition::after,
                                               target->second->graph_version},
                        target_memory_location, policy, nested_calls, call_depth + 1U);
                    if (!exit_state) {
                        result.has_unresolved_remainder = true;
                        if (result.incomplete_reason.empty())
                            result.incomplete_reason = "callee_memory_exit_resolution_failed";
                        continue;
                    }
                    accumulate_nested_cost(exit_state->visited_states);
                    result.summary_cache_hits += exit_state->summary_cache_hits;
                    const auto target_guard = "target(" + target_key + ")";
                    const bool has_entry_fragments = std::ranges::any_of(
                        exit_state->alternatives, [](const auto& alternative) {
                            return alternative.value.kind == GlobalDfgValueKind::memory_result &&
                                   alternative.value.memory_reaches_entry &&
                                   !alternative.value.memory_components.empty();
                        });
                    bool composition_incomplete = false;
                    for (const auto& alternative : exit_state->alternatives) {
                        if (has_entry_fragments && alternative.value.kind == GlobalDfgValueKind::unknown &&
                            alternative.value.detail ==
                                "uncovered memory bytes enter the function from caller state")
                            continue;
                        if (alternative.value.kind == GlobalDfgValueKind::memory_result &&
                            alternative.value.memory_reaches_entry &&
                            !alternative.value.memory_components.empty()) {
                            auto caller_policy = policy;
                            caller_policy.maximum_visited_states =
                                policy.maximum_visited_states -
                                std::min(result.visited_states, policy.maximum_visited_states);
                            if (caller_policy.maximum_visited_states == 0U) {
                                composition_incomplete = true;
                                result.incomplete_reason = "visited_state_budget";
                                append_alternative(result, unknown_alternative(
                                    call.graph->function, location.storage,
                                    "query budget stopped caller-byte composition"));
                                continue;
                            }
                            std::set<std::string> caller_calls = active_calls;
                            auto caller_input = resolve_local_locked(
                                *call.graph,
                                GlobalDfgProgramPoint{call.boundary->operation, GlobalDfgPointPosition::before,
                                                      call.graph->graph_version},
                                location, caller_policy, caller_calls, call_depth);
                            if (!caller_input) {
                                composition_incomplete = true;
                                if (result.incomplete_reason.empty())
                                    result.incomplete_reason = "caller_memory_base_resolution_failed";
                                append_alternative(result, unknown_alternative(
                                    call.graph->function, location.storage,
                                    "caller bytes could not be resolved for partial callee stores"));
                                continue;
                            }
                            accumulate_nested_cost(caller_input->visited_states);
                            result.summary_cache_hits += caller_input->summary_cache_hits;
                            for (const auto& caller_alternative : caller_input->alternatives) {
                                const auto composed = compose_entry_fragments(alternative, caller_alternative,
                                                                              target_guard);
                                if (!composed) {
                                    composition_incomplete = true;
                                    auto unknown = unknown_alternative(
                                        call.graph->function, location.storage,
                                        "partial callee stores cannot cover unknown caller bytes");
                                    unknown.guard = target_guard + " && " + caller_alternative.guard;
                                    append_alternative(result, std::move(unknown));
                                    continue;
                                }
                                append_alternative(result, *composed);
                            }
                            composition_incomplete = composition_incomplete ||
                                                     caller_input->has_unresolved_remainder;
                            continue;
                        }
                        // A callee memory-entry alternative is a preserved caller-memory route only when the
                        // resolver says it reached entry without a local store. Unknown calls and alias writes keep
                        // their own Unknown alternative because they may have changed the requested bytes.
                        if (alternative.value.kind == GlobalDfgValueKind::unknown &&
                            alternative.value.detail == "memory state enters the function without a local store") {
                            if (has_entry_fragments)
                                continue;
                            std::set<std::string> caller_calls = active_calls;
                            auto caller_input = resolve_local_locked(
                                *call.graph,
                                GlobalDfgProgramPoint{call.boundary->operation, GlobalDfgPointPosition::before,
                                                      call.graph->graph_version},
                                location, policy, caller_calls, call_depth);
                            if (caller_input) {
                                accumulate_nested_cost(caller_input->visited_states);
                                result.summary_cache_hits += caller_input->summary_cache_hits;
                                for (auto preserved : caller_input->alternatives) {
                                    preserved.guard = target_guard + " && " + preserved.guard;
                                    preserved.provenance.push_back(GlobalDfgNodeRef{
                                        call.graph->function, call.graph->graph_version, call.boundary->operation,
                                        true});
                                    append_alternative(result, std::move(preserved));
                                }
                                result.has_unresolved_remainder = result.has_unresolved_remainder ||
                                                                  caller_input->has_unresolved_remainder;
                                if (result.incomplete_reason.empty() && !caller_input->incomplete_reason.empty())
                                    result.incomplete_reason = caller_input->incomplete_reason;
                                continue;
                            }
                        }
                        auto guarded = alternative;
                        guarded.guard = target_guard + " && " + guarded.guard;
                        guarded.provenance.push_back(GlobalDfgNodeRef{
                            call.graph->function, call.graph->graph_version, call.boundary->operation, true});
                        append_alternative(result, std::move(guarded));
                    }
                    result.has_unresolved_remainder = result.has_unresolved_remainder || composition_incomplete ||
                        (has_entry_fragments ? false : exit_state->has_unresolved_remainder);
                    if (!has_entry_fragments && result.incomplete_reason.empty() &&
                        !exit_state->incomplete_reason.empty())
                        result.incomplete_reason = exit_state->incomplete_reason;
                }
                if (!saw_exit) {
                    result.has_unresolved_remainder = true;
                    if (result.incomplete_reason.empty())
                        result.incomplete_reason = "callee_has_no_reachable_exit";
                    append_alternative(result, unknown_alternative(call.graph->function, location.storage,
                                                                   "callee has no modeled terminating exit"));
                }
            }
            if (residual || target_keys.empty()) {
                result.has_unresolved_remainder = true;
                result.incomplete_reason = residual ? "residual_unknown_call_target" : "unresolved_call_target";
                append_alternative(result, unknown_alternative(call.graph->function, location.storage,
                                                               "an unresolved target may modify memory"));
            }
            return result;
        }

        /// Conjoins call-target and local-path predicates without adding redundant true terms.
        /// @param first Existing guard accumulated from an outer boundary or CFG edge.
        /// @param second New guard contributed by this callee exit or caller binding.
        /// @return Bounded readable conjunction preserving both path conditions.
        const auto combine_call_guard = [](std::string_view first, std::string_view second) {
            if (first.empty() || first == "true")
                return std::string{second.empty() ? "true" : second};
            if (second.empty() || second == "true")
                return std::string{first};
            return "(" + std::string{first} + " && " + std::string{second} + ")";
        };

        bool every_candidate_preserves = !target_keys.empty();
        for (const auto& target_key : target_keys) {
            const auto target = functions_.find(target_key);
            TargetPreservationSummary preservation;
            if (target != functions_.end()) {
                const auto remaining_states = policy.maximum_visited_states -
                    std::min(result.visited_states, policy.maximum_visited_states);
                preservation = target_preserves_storage_locked(target->second->function, location.storage,
                                                               remaining_states);
                accumulate_nested_cost(preservation.visited_functions);
                if (preservation.cache_hit)
                    ++result.summary_cache_hits;
            }
            if (target == functions_.end()) {
                every_candidate_preserves = false;
                result.has_unresolved_remainder = true;
                if (result.incomplete_reason.empty())
                    result.incomplete_reason = "candidate_graph_unavailable";
                append_alternative(result, unknown_alternative(call.graph->function, location.storage,
                                                               "callee graph is unavailable for storage resolution"));
                continue;
            }
            if (target->second->calling_convention_profile && location.storage.space.name() == "register") {
                const auto [is_return_register, is_preserved_register] = convention_register_effect(
                    *target->second->calling_convention_profile, location.storage);
                if (!is_return_register && !is_preserved_register) {
                    // A volatile non-return register has no ABI value relation to the callee's same-named write.
                    // Preserve uncertainty instead of presenting an arbitrary register write as a function result.
                    every_candidate_preserves = false;
                    result.has_unresolved_remainder = true;
                    if (result.incomplete_reason.empty())
                        result.incomplete_reason = "storage_is_not_a_return_register";
                    auto alternative = unknown_alternative(
                        call.graph->function, location.storage,
                        "target calling convention does not return this register and does not preserve it");
                    alternative.guard = "target(" + target_key + ")";
                    append_alternative(result, std::move(alternative));
                    continue;
                }
                if (!is_return_register && is_preserved_register) {
                    // Callee-preserved registers carry the caller's prior state; their callee-local writes are not
                    // legitimate ABI outputs even if malformed or hand-authored Low P-code contains one.
                    every_candidate_preserves = every_candidate_preserves && !residual;
                    const auto remaining_states = policy.maximum_visited_states -
                        std::min(result.visited_states, policy.maximum_visited_states);
                    if (remaining_states == 0U) {
                        result.has_unresolved_remainder = true;
                        if (result.incomplete_reason.empty())
                            result.incomplete_reason = "visited_state_budget";
                        append_alternative(result, unknown_alternative(
                            call.graph->function, location.storage,
                            "query budget stopped reading the caller value of a preserved register"));
                        continue;
                    }
                    auto caller_policy = policy;
                    caller_policy.maximum_visited_states = remaining_states;
                    auto caller_state = resolve_local_locked(
                        *call.graph,
                        GlobalDfgProgramPoint{call.boundary->operation, GlobalDfgPointPosition::before,
                                              call.graph->graph_version},
                        location, caller_policy, active_calls, call_depth);
                    if (!caller_state || caller_state->alternatives.empty()) {
                        result.has_unresolved_remainder = true;
                        if (result.incomplete_reason.empty())
                            result.incomplete_reason = "preserved_input_lookup_failed";
                        append_alternative(result, unknown_alternative(
                            call.graph->function, location.storage,
                            "caller state for a preserved register could not be resolved"));
                        continue;
                    }
                    accumulate_nested_cost(caller_state->visited_states);
                    result.summary_cache_hits += caller_state->summary_cache_hits;
                    for (auto alternative : caller_state->alternatives) {
                        alternative.guard = "target(" + target_key + ") && " + alternative.guard;
                        alternative.provenance.push_back(GlobalDfgNodeRef{
                            call.graph->function, call.graph->graph_version, call.boundary->operation, true});
                        append_alternative(result, std::move(alternative));
                    }
                    result.has_unresolved_remainder = result.has_unresolved_remainder ||
                                                      caller_state->has_unresolved_remainder;
                    if (result.incomplete_reason.empty() && !caller_state->incomplete_reason.empty())
                        result.incomplete_reason = caller_state->incomplete_reason;
                    continue;
                }
            }
            if (!preservation.preserves) {
                every_candidate_preserves = false;
                const auto remaining_exit_states = policy.maximum_visited_states -
                    std::min(result.visited_states, policy.maximum_visited_states);
                if (remaining_exit_states == 0U) {
                    result.has_unresolved_remainder = true;
                    if (result.incomplete_reason.empty())
                        result.incomplete_reason = "visited_state_budget";
                    append_alternative(result, unknown_alternative(
                        call.graph->function, location.storage,
                        "query budget stopped callee exit-state resolution"));
                    continue;
                }

                // A clobber summary only says that the callee may change this slice. Inspecting its actual exits can
                // still prove a return value, including a nested call's value, without manufacturing a local read.
                auto exit_policy = policy;
                exit_policy.maximum_visited_states = remaining_exit_states;
                const auto exit_state = resolve_function_exit_locked(
                    *target->second, location, exit_policy, active_calls, call_depth + 1U);
                accumulate_nested_cost(exit_state.visited_states);
                result.summary_cache_hits += exit_state.summary_cache_hits;
                bool every_exit_value_is_known = !exit_state.has_unresolved_remainder &&
                                                 !exit_state.alternatives.empty();
                for (auto alternative : exit_state.alternatives) {
                    if (alternative.value.kind == GlobalDfgValueKind::local_entry &&
                        alternative.value.storage == location.storage) {
                        const auto remaining_input_states = policy.maximum_visited_states -
                            std::min(result.visited_states, policy.maximum_visited_states);
                        if (remaining_input_states == 0U) {
                            every_exit_value_is_known = false;
                            result.incomplete_reason = "visited_state_budget";
                            continue;
                        }
                        auto caller_policy = policy;
                        caller_policy.maximum_visited_states = remaining_input_states;
                        std::set<std::string> caller_calls = active_calls;
                        auto caller_state = resolve_local_locked(
                            *call.graph,
                            GlobalDfgProgramPoint{call.boundary->operation, GlobalDfgPointPosition::before,
                                                  call.graph->graph_version},
                            GlobalDfgLocation{location.storage, false, {}}, caller_policy, caller_calls,
                            call_depth);
                        if (!caller_state || caller_state->alternatives.empty()) {
                            every_exit_value_is_known = false;
                            continue;
                        }
                        accumulate_nested_cost(caller_state->visited_states);
                        result.summary_cache_hits += caller_state->summary_cache_hits;
                        every_exit_value_is_known = every_exit_value_is_known &&
                                                    !caller_state->has_unresolved_remainder;
                        const auto target_guard = "target(" + target_key + ")";
                        for (auto preserved : caller_state->alternatives) {
                            preserved.guard = combine_call_guard(
                                target_guard, combine_call_guard(alternative.guard, preserved.guard));
                            preserved.provenance.push_back(GlobalDfgNodeRef{
                                call.graph->function, call.graph->graph_version, call.boundary->operation, true});
                            append_alternative(result, std::move(preserved));
                        }
                        result.has_unresolved_remainder = result.has_unresolved_remainder ||
                                                          caller_state->has_unresolved_remainder;
                        if (result.incomplete_reason.empty() && !caller_state->incomplete_reason.empty())
                            result.incomplete_reason = caller_state->incomplete_reason;
                        continue;
                    }
                    const bool is_resolved_definition = alternative.value.kind != GlobalDfgValueKind::unknown &&
                                                        alternative.value.kind != GlobalDfgValueKind::local_entry &&
                                                        alternative.value.function && alternative.value.value_id;
                    if (!is_resolved_definition) {
                        every_exit_value_is_known = false;
                        continue;
                    }
                    const auto target_guard = "target(" + target_key + ")";
                    alternative.guard = alternative.guard == "true"
                                            ? target_guard
                                            : "(" + target_guard + " && " + alternative.guard + ")";
                    // Provenance follows the value toward the caller: nested call relays precede this boundary.
                    alternative.provenance.push_back(GlobalDfgNodeRef{
                        call.graph->function, call.graph->graph_version, call.boundary->operation, true});
                    append_alternative(result, std::move(alternative));
                }
                result.has_unresolved_remainder = result.has_unresolved_remainder ||
                                                  exit_state.has_unresolved_remainder;
                if (!every_exit_value_is_known) {
                    result.has_unresolved_remainder = true;
                    if (result.incomplete_reason.empty())
                        result.incomplete_reason = !preservation.incomplete_reason.empty()
                                                       ? preservation.incomplete_reason
                                                       : !exit_state.incomplete_reason.empty()
                                                             ? exit_state.incomplete_reason
                                                             : "candidate_may_modify_storage";
                    append_alternative(result, unknown_alternative(
                        call.graph->function, location.storage,
                        "callee may change the requested storage without a proven exit value"));
                } else if (result.incomplete_reason.empty() && !exit_state.incomplete_reason.empty()) {
                    result.incomplete_reason = exit_state.incomplete_reason;
                }
                continue;
            }
            const auto remaining_input_states = policy.maximum_visited_states -
                std::min(result.visited_states, policy.maximum_visited_states);
            if (remaining_input_states == 0U) {
                every_candidate_preserves = false;
                result.has_unresolved_remainder = true;
                if (result.incomplete_reason.empty())
                    result.incomplete_reason = "visited_state_budget";
                append_alternative(result, unknown_alternative(
                    call.graph->function, location.storage,
                    "query budget stopped caller state resolution after the callee summary"));
                continue;
            }
            auto caller_policy = policy;
            caller_policy.maximum_visited_states = remaining_input_states;
            auto input = resolve_local_locked(*call.graph,
                                              GlobalDfgProgramPoint{call.boundary->operation,
                                                                   GlobalDfgPointPosition::before},
                                              location, caller_policy, active_calls, call_depth);
            if (!input) {
                every_candidate_preserves = false;
                result.has_unresolved_remainder = true;
                if (result.incomplete_reason.empty())
                    result.incomplete_reason = "preserved_input_lookup_failed";
                continue;
            }
            accumulate_nested_cost(input->visited_states);
            result.summary_cache_hits += input->summary_cache_hits;
            for (auto alternative : input->alternatives) {
                alternative.guard = "target(" + target_key + ") && " + alternative.guard;
                alternative.provenance.push_back(GlobalDfgNodeRef{call.graph->function, call.graph->graph_version,
                                                                  call.boundary->operation, true});
                append_alternative(result, std::move(alternative));
            }
            result.has_unresolved_remainder = result.has_unresolved_remainder || input->has_unresolved_remainder;
            if (result.incomplete_reason.empty() && !input->incomplete_reason.empty())
                result.incomplete_reason = input->incomplete_reason;
        }
        if (residual || target_keys.empty()) {
            result.has_unresolved_remainder = true;
            result.incomplete_reason = residual ? "residual_unknown_call_target" : "unresolved_call_target";
            append_alternative(result, unknown_alternative(call.graph->function, location.storage,
                                                           "call may change the requested state through an unresolved target"));
        }
        if (result.alternatives.empty()) {
            result.has_unresolved_remainder = true;
            append_alternative(result, unknown_alternative(call.graph->function, location.storage,
                                                           "call effect summary is unavailable"));
        }
        if (every_candidate_preserves && !residual && !result.has_unresolved_remainder)
            result.incomplete_reason.clear();
        return result;
    }

    /// Computes a finite-domain input summary with a monotone worklist over reachable call targets.
    /// @param function Function whose incoming storage is being summarized.
    /// @param storage Exact storage slice whose original bits must reach a consumer.
    /// @param policy Shared state, depth, and snapshot preconditions for every nested call expansion.
    /// @return Revision-pinned May, ProvenNo, or Unknown summary with aggregate visited-state accounting.
    [[nodiscard]] GlobalDfgInputSummaryResult effective_input_locked(
        const FunctionKey& function, const StorageLocation& storage, const GlobalDfgQueryPolicy& policy) const {
        struct PendingSummary final {
            /// Function graph whose input relation is being joined into the root fact.
            FunctionKey function;
            /// Shortest call depth from the requested root, used to apply the explicit expansion limit.
            std::size_t depth{};
        };
        GlobalDfgInputSummaryResult result;
        const auto root = functions_.find(function_key(function));
        if (root == functions_.end()) {
            result.incomplete_reason = "root_graph_unavailable";
            return result;
        }
        result.graph_version = root->second->graph_version;
        result.target_snapshot_version = target_snapshot_version_;
        result.exit_policy = policy.exit_policy;
        std::vector<PendingSummary> pending{{function, 0U}};
        std::unordered_map<std::string, std::size_t> shallowest_depth;
        bool saw_uncertain_fact = false;

        // Revisited functions are a fixed point in this finite existential domain: their local and outgoing
        // relations were already examined, so a recursive cycle cannot create a new positive-use fact.
        while (!pending.empty()) {
            if (result.visited_states >= policy.maximum_visited_states) {
                saw_uncertain_fact = true;
                result.incomplete_reason = "visited_state_budget";
                break;
            }
            auto current = std::move(pending.back());
            pending.pop_back();
            const auto key = function_key(current.function);
            const auto previous = shallowest_depth.find(key);
            if (previous != shallowest_depth.end() && previous->second <= current.depth)
                continue;
            shallowest_depth.insert_or_assign(key, current.depth);
            ++result.visited_states;
            const auto graph_iterator = functions_.find(key);
            if (graph_iterator == functions_.end()) {
                saw_uncertain_fact = true;
                if (result.incomplete_reason.empty())
                    result.incomplete_reason = "candidate_graph_unavailable";
                continue;
            }
            const auto& graph = *graph_iterator->second;
            const auto local_state = local_input_state(graph, storage);
            if (local_state == GlobalDfgProofState::may || local_state == GlobalDfgProofState::must) {
                result.state = GlobalDfgProofState::may;
                result.incomplete_reason.clear();
                return result;
            }
            saw_uncertain_fact = saw_uncertain_fact || local_state == GlobalDfgProofState::unknown;
            if (graph.cfg_incomplete || graph.has_unmodeled_control_flow)
                saw_uncertain_fact = true;

            for (const auto& boundary : graph.call_boundaries) {
                if (result.visited_states >= policy.maximum_visited_states) {
                    saw_uncertain_fact = true;
                    if (result.incomplete_reason.empty())
                        result.incomplete_reason = "visited_state_budget";
                    break;
                }
                ++result.visited_states;
                auto nested_policy = policy;
                nested_policy.maximum_visited_states = policy.maximum_visited_states - result.visited_states;
                std::set<std::string> active_calls;
                auto incoming = resolve_local_locked(
                    graph, GlobalDfgProgramPoint{boundary.operation, GlobalDfgPointPosition::before},
                    GlobalDfgLocation{storage, false, {}}, nested_policy, active_calls, current.depth);
                if (!incoming) {
                    saw_uncertain_fact = true;
                    if (result.incomplete_reason.empty())
                        result.incomplete_reason = "call_input_summary_resolution_failed";
                    continue;
                }
                if (incoming->visited_states > policy.maximum_visited_states - result.visited_states) {
                    result.visited_states = policy.maximum_visited_states;
                    saw_uncertain_fact = true;
                    result.incomplete_reason = "visited_state_budget";
                } else {
                    result.visited_states += incoming->visited_states;
                }
                saw_uncertain_fact = saw_uncertain_fact || incoming->has_unresolved_remainder;
                const bool carries_original_input = std::ranges::any_of(
                    incoming->alternatives, [&](const auto& alternative) {
                        return alternative.value.kind == GlobalDfgValueKind::local_entry &&
                               alternative.value.function && function_key(*alternative.value.function) == key;
                    });
                if (!carries_original_input)
                    continue;
                const auto [targets, residual, target_revision] = target_keys_locked(boundary.id, boundary);
                static_cast<void>(target_revision);
                saw_uncertain_fact = saw_uncertain_fact || residual || targets.empty();
                for (const auto& target_key : targets) {
                    if (current.depth >= policy.maximum_call_depth) {
                        saw_uncertain_fact = true;
                        if (result.incomplete_reason.empty())
                            result.incomplete_reason = "call_depth_budget";
                        continue;
                    }
                    const auto target = functions_.find(target_key);
                    if (target == functions_.end()) {
                        saw_uncertain_fact = true;
                        if (result.incomplete_reason.empty())
                            result.incomplete_reason = "candidate_graph_unavailable";
                        continue;
                    }
                    pending.push_back(PendingSummary{target->second->function, current.depth + 1U});
                }
            }
        }
        result.state = saw_uncertain_fact ? GlobalDfgProofState::unknown : GlobalDfgProofState::proven_no;
        if (result.state == GlobalDfgProofState::proven_no)
            result.incomplete_reason.clear();
        else if (result.incomplete_reason.empty())
            result.incomplete_reason = "unresolved_input_summary_fact";
        return result;
    }

    /// Traverses local SSA and indexed call links in one direction under a normalized state budget.
    /// @param origin Starting operation or value identity.
    /// @param policy State, alias, and context limits.
    /// @param forward True for consumers, false for origins.
    /// @return Stable graph nodes reachable in the selected direction and a completeness marker.
    [[nodiscard]] GlobalDfgSliceResult slice_locked(GlobalDfgSliceOrigin origin, const GlobalDfgQueryPolicy& policy,
                                                    bool forward) const {
        /// Identifies one call edge that must be unwound when a slice reaches the callee's entry state.
        struct SliceCallFrame final {
            /// Call-site identity in the caller graph.
            std::string call_site;
            /// Canonical callee key selected for this edge.
            std::string callee_key;
        };
        struct SliceState final {
            /// Function containing the local graph node or symbolic entry.
            FunctionKey function;
            /// Local operation or value identity, unused for an implicit entry.
            GlobalDfgId node{};
            /// Indicates that the state is a call-context-only entry with no persistent local ID.
            bool implicit{};
            /// Whether node names an operation rather than an SSA value.
            bool is_operation{};
            /// Storage needed to resolve an implicit entry across the next caller boundary.
            std::optional<StorageLocation> storage;
            /// Number of nested call links already followed.
            std::size_t call_depth{};
            /// Ordered call chain used to match callee entry/exit dependencies to their caller continuation.
            std::vector<SliceCallFrame> call_context;
            /// Bounded conjunction of local edge predicates accumulated for this dependency route.
            std::string guard{"true"};
            /// Concrete relay node used only to draw and preserve paths through transit-only entries.
            std::optional<GlobalDfgNodeRef> linkage_anchor;
            /// Shared absolute-memory vertex when this state represents a global rather than local node.
            std::optional<GlobalDfgGlobalMemoryLocation> global_memory_location;
            /// Function already represented by the incoming side of a global vertex; prevents local self-aliasing.
            std::optional<std::string> global_memory_excluded_function;
        };
        GlobalDfgSliceResult result;
        result.target_snapshot_version = target_snapshot_version_;
        const bool starts_at_global_memory = origin.global_memory_location.has_value();
        if (starts_at_global_memory &&
            (origin.global_memory_location->memory_space.empty() || origin.global_memory_location->size_bytes == 0U ||
             origin.global_memory_location->start_address >
                 std::numeric_limits<std::uint64_t>::max() - origin.global_memory_location->size_bytes)) {
            result.incomplete = true;
            result.incomplete_reason = "invalid_global_memory_origin";
            return result;
        }
        const auto root = starts_at_global_memory
                              ? (functions_.empty() ? functions_.end() : functions_.begin())
                              : functions_.find(function_key(origin.function));
        if (root == functions_.end()) {
            result.incomplete = true;
            result.incomplete_reason = "missing_function_graph";
            return result;
        }
        if (!starts_at_global_memory &&
            ((origin.graph_version && *origin.graph_version != root->second->graph_version) ||
             (policy.expected_graph_version && *policy.expected_graph_version != root->second->graph_version))) {
            result.incomplete = true;
            result.incomplete_reason = "stale_graph_reference";
            return result;
        }
        if (policy.expected_target_snapshot_version &&
            *policy.expected_target_snapshot_version != result.target_snapshot_version) {
            result.incomplete = true;
            result.incomplete_reason = "stale_target_snapshot";
            return result;
        }
        // A global range has no owning function revision; keep a graph only as a neutral worklist host for this state.
        // Global-node expansion consults the address index and never treats this host graph as memory provenance.
        SliceState initial{starts_at_global_memory ? root->second->function : origin.function,
                           origin.node, false, origin.is_operation, {}, 0U};
        initial.global_memory_location = origin.global_memory_location;
        std::vector<SliceState> pending{std::move(initial)};
        std::set<std::string> visited;
        /// Pushes one selected target onto a path so later entry and return edges remain call-site matched.
        /// @param state Current traversal state whose outer call frames are preserved.
        /// @param site Stable call-site identity in the current function.
        /// @param callee Canonical function key selected by the current target snapshot.
        /// @return Copy of the current call chain with one selected call edge appended.
        const auto enter_call = [](const SliceState& state, std::string site, std::string callee) {
            auto context = state.call_context;
            context.push_back(SliceCallFrame{std::move(site), std::move(callee)});
            return context;
        };
        /// Projects the internal callee-matching frames into the public provenance route for one dependency edge.
        /// @param context Ordered call frames accumulated while resolving this exact traversal path.
        /// @return Stable call-site IDs in outer-to-inner order, or an empty list for local-only evidence.
        const auto public_call_chain = [](const std::vector<SliceCallFrame>& context) {
            std::vector<GlobalDfgCallSiteId> call_chain;
            call_chain.reserve(context.size());
            for (const auto& frame : context)
                call_chain.push_back(frame.call_site);
            return call_chain;
        };
        /// Combines two route predicates without letting an already widened condition grow further.
        /// @param existing Predicate accumulated by the current traversal state.
        /// @param added Predicate introduced by one CFG or caller edge.
        /// @return Bounded conjunction or a stable unknown marker after widening.
        const auto combine_guard = [](std::string_view existing, std::string_view added) {
            if (added.empty() || added == "true" || existing == added)
                return std::string{existing};
            if (existing.starts_with("unknown"))
                return std::string{existing};
            if (added.starts_with("unknown"))
                return std::string{added};
            if (existing == "true")
                return std::string{added};
            auto combined = "(" + std::string{existing} + " && " + std::string{added} + ")";
            return combined.size() <= 512U ? combined : std::string{"unknown(slice_guard_budget)"};
        };
        /// Extends one route guard while collapsing loop predicates before they can grow without bound.
        /// @param graph Local graph that owns the selected CFG edge.
        /// @param state Existing traversal state whose guard describes the path so far.
        /// @param edge_id CFG edge whose predicate is crossed by this dependency relation.
        /// @return Combined predicate, or a stable unknown for missing edges and loops.
        const auto guard_through_edge = [&](const GlobalDfgLocalGraph& graph, const SliceState& state,
                                            GlobalDfgId edge_id) {
            const auto edge = std::ranges::find(graph.cfg_edges, edge_id, &GlobalDfgCfgEdge::id);
            if (edge == graph.cfg_edges.end())
                return std::string{"unknown(missing_slice_edge)"};
            if (edge->is_back_edge)
                return std::string{"unknown(slice_loop_guard)"};
            return combine_guard(state.guard, edge->guard_expression);
        };
        /// Resolves an explicit or symbolic traversal state to a stable node in its owning graph revision.
        /// @param state Local state whose node identity should be exposed in the public slice relation list.
        /// @return Node reference when the graph contains the node, otherwise no reference for virtual states.
        const auto slice_node_ref = [&](const SliceState& state) -> std::optional<GlobalDfgNodeRef> {
            if (state.global_memory_location)
                return GlobalDfgNodeRef{FunctionKey{}, 0U, 0U, false, state.global_memory_location};
            const auto owner = functions_.find(function_key(state.function));
            if (owner == functions_.end())
                return std::nullopt;
            auto node_id = state.node;
            auto is_operation = state.is_operation;
            if (state.implicit && node_id == 0U && state.storage) {
                const auto entry = std::ranges::find_if(owner->second->values, [&](const GlobalDfgValue& value) {
                    return value.kind == GlobalDfgValueKind::local_entry && value.storage == state.storage;
                });
                if (entry == owner->second->values.end())
                    return state.linkage_anchor;
                node_id = entry->id;
                is_operation = false;
            }
            if (node_id == 0U)
                return state.linkage_anchor;
            const bool exists = is_operation
                                    ? std::ranges::any_of(owner->second->operations, [&](const auto& operation) {
                                          return operation.id == node_id;
                                      })
                                    : std::ranges::any_of(owner->second->values, [&](const auto& value) {
                                          return value.id == node_id;
                                      });
            if (!exists)
                return state.linkage_anchor;
            return GlobalDfgNodeRef{owner->second->function, owner->second->graph_version, node_id,
                                    is_operation};
        };
        /// Classifies a raw operand edge so pointer and branch roles do not collapse into ordinary value flow.
        /// @param opcode Low P-code consumer that owns the operand.
        /// @param ordinal Zero-based input position in the consumer operation.
        /// @return Semantic relationship carried by this exact operand position.
        const auto operation_input_kind = [](PcodeOpcode opcode, std::size_t ordinal) {
            if ((opcode == PcodeOpcode::load || opcode == PcodeOpcode::store) && ordinal == 1U)
                return GlobalDfgEdgeKind::address_dependence;
            if (opcode == PcodeOpcode::cbranch && ordinal == 1U)
                return GlobalDfgEdgeKind::control_dependence;
            return GlobalDfgEdgeKind::value_def_use;
        };
        while (!pending.empty()) {
            if (result.visited_states >= policy.maximum_visited_states) {
                result.incomplete = true;
                result.incomplete_reason = "visited_state_budget";
                break;
            }
            auto current = std::move(pending.back());
            pending.pop_back();
            const auto graph_iterator = functions_.find(function_key(current.function));
            if (graph_iterator == functions_.end()) {
                result.incomplete = true;
                result.incomplete_reason = "missing_function_graph";
                continue;
            }
            const auto& graph = *graph_iterator->second;
            /// Queues one neighbor and records the typed semantic edge independent of traversal direction.
            /// @param next Neighbor state selected by the current local or interprocedural relation.
            /// @param kind Dependency category that explains why the neighbor is reachable.
            /// @param certainty Confidence that this relation holds under its guard.
            /// @return No value; appends the neighbor and any materialized node-to-node relation.
            const auto enqueue = [&](SliceState next, GlobalDfgEdgeKind kind,
                                     GlobalDfgProofState certainty,
                                     std::optional<GlobalDfgLocation> global_memory_location = std::nullopt) {
                const auto current_node = slice_node_ref(current);
                const auto next_node = slice_node_ref(next);
                if (current_node && next_node && *current_node != *next_node) {
                    // Keep the public node set closed over every edge endpoint, including virtual entry relays that
                    // resolve to an existing call operation instead of a persistent local-entry value.
                    result.nodes.push_back(*current_node);
                    result.nodes.push_back(*next_node);
                    GlobalDfgSliceEdge edge;
                    edge.dependency = forward ? *current_node : *next_node;
                    edge.dependent = forward ? *next_node : *current_node;
                    edge.kind = kind;
                    edge.guard = next.guard;
                    edge.certainty = certainty;
                    edge.global_memory_location = std::move(global_memory_location);
                    // Entry bindings are selected by the newly entered frame; local and return edges retain the
                    // active context so identical static endpoints do not erase distinct call-site provenance.
                    const auto& edge_context = kind == GlobalDfgEdgeKind::call_argument_binding ||
                                                       next.call_context.size() > current.call_context.size()
                                                   ? next.call_context
                                                   : current.call_context;
                    edge.call_chain = public_call_chain(edge_context);
                    result.edges.push_back(std::move(edge));
                }
                pending.push_back(std::move(next));
            };
            /// Detects a known direct call route so global-memory edges do not bypass matched call-site context.
            /// @param caller_key Function key owning a call boundary.
            /// @param callee_key Function key selected by that boundary.
            /// @return True when the installed target snapshot connects this exact caller and callee.
            const auto directly_calls = [&](const std::string& caller_key, const std::string& callee_key) {
                const auto call_sites = incoming_calls_.find(callee_key);
                if (call_sites == incoming_calls_.end())
                    return false;
                return std::ranges::any_of(call_sites->second, [&](const auto& call_site) {
                    const auto owner = call_site_owners_.find(call_site);
                    return owner != call_site_owners_.end() && owner->second == caller_key;
                });
            };
            /// Connects a local absolute-memory access to its shared overlap-component vertex when a peer exists.
            /// @param access Current operation's exact LOAD or STORE record.
            /// @return No value; queues one global-memory state after a bounded opposite-kind access is confirmed.
            const auto traverse_global_memory = [&](const GlobalDfgMemoryAccess& access) {
                const auto current_interval = absolute_memory_interval(access);
                if (!current_interval || !access.memory_space)
                    return;
                const auto indexed_space = global_memory_accesses_by_space_.find(access.memory_space->name());
                if (indexed_space == global_memory_accesses_by_space_.end())
                    return;

                const auto& indexed_accesses = indexed_space->second;
                // Prefix maximum ends allow interval lookup to skip the unrelated history before this range.
                auto candidate = std::lower_bound(
                    indexed_accesses.begin(), indexed_accesses.end(), current_interval->first,
                    [](const GlobalMemoryAccessIndexEntry& entry, std::uint64_t query_start) {
                        return entry.prefix_max_end <= query_start;
                    });
                const auto current_function_key = function_key(graph.function);
                // Close overlapping intervals transitively so differently sized accesses share one stable vertex.
                auto component_start = current_interval->first;
                auto component_end = current_interval->second;
                std::set<std::string> examined_component_accesses;
                bool component_grew = true;
                while (component_grew) {
                    component_grew = false;
                    auto component_candidate = std::lower_bound(
                        indexed_accesses.begin(), indexed_accesses.end(), component_start,
                        [](const GlobalMemoryAccessIndexEntry& entry, std::uint64_t query_start) {
                            return entry.prefix_max_end <= query_start;
                        });
                    for (; component_candidate != indexed_accesses.end() &&
                           component_candidate->first_byte < component_end; ++component_candidate) {
                        const auto access_identity = component_candidate->function_key + "/" +
                                                     std::to_string(component_candidate->access_id);
                        if (!examined_component_accesses.insert(access_identity).second)
                            continue;
                        if (examined_component_accesses.size() > policy.maximum_alias_candidates) {
                            result.incomplete = true;
                            result.incomplete_reason = "memory_slice_candidate_budget";
                            return;
                        }
                        if (component_candidate->end_byte <= component_start)
                            continue;
                        const auto expanded_start = std::min(component_start, component_candidate->first_byte);
                        const auto expanded_end = std::max(component_end, component_candidate->end_byte);
                        component_grew = component_grew || expanded_start != component_start ||
                                         expanded_end != component_end;
                        component_start = expanded_start;
                        component_end = expanded_end;
                    }
                }

                std::size_t inspected_candidates = 0U;
                bool has_cross_function_peer = false;
                candidate = std::lower_bound(
                    indexed_accesses.begin(), indexed_accesses.end(), component_start,
                    [](const GlobalMemoryAccessIndexEntry& entry, std::uint64_t query_start) {
                        return entry.prefix_max_end <= query_start;
                    });
                for (; candidate != indexed_accesses.end() && candidate->first_byte < component_end;
                     ++candidate) {
                    // Bound interval records inspected as well as edges emitted; many expired ranges can sit behind
                    // an older long interval in the prefix-maximum index.
                    if (inspected_candidates >= policy.maximum_alias_candidates) {
                        result.incomplete = true;
                        result.incomplete_reason = "memory_slice_candidate_budget";
                        break;
                    }
                    ++inspected_candidates;
                    if (candidate->end_byte <= component_start || candidate->function_key == current_function_key ||
                        candidate->is_write == access.is_write)
                        continue;
                    // Matched caller/callee memory effects use the existing call resolver and must not bypass its
                    // exact target, guard, and stack/object binding with an unscoped program-wide may edge.
                    if (directly_calls(current_function_key, candidate->function_key) ||
                        directly_calls(candidate->function_key, current_function_key))
                        continue;
                    const auto candidate_graph = functions_.find(candidate->function_key);
                    if (candidate_graph == functions_.end()) {
                        result.incomplete = true;
                        if (result.incomplete_reason.empty())
                            result.incomplete_reason = "global_memory_index_stale";
                        continue;
                    }
                    const auto& other_graph = *candidate_graph->second;
                    const auto other_access = find_memory_access(other_graph, candidate->access_id);
                    const auto other_operation = find_operation(other_graph, candidate->operation);
                    if (other_access == other_graph.memory_accesses.end() ||
                        other_operation == other_graph.operations.end()) {
                        result.incomplete = true;
                        if (result.incomplete_reason.empty())
                            result.incomplete_reason = "global_memory_index_stale";
                        continue;
                    }
                    const auto other_interval = absolute_memory_interval(*other_access);
                    if (!other_interval)
                        continue;
                    if (access.is_write == other_access->is_write ||
                        std::max(current_interval->first, other_interval->first) >=
                            std::min(current_interval->second, other_interval->second))
                        continue;
                    has_cross_function_peer = true;
                    break;
                }
                if (!has_cross_function_peer)
                    return;

                SliceState global_state{graph.function, 0U, false, false, {}, current.call_depth,
                                        current.call_context, "unknown(global_memory_execution_context)"};
                global_state.global_memory_location = GlobalDfgGlobalMemoryLocation{
                    access.memory_space->name(), component_start, component_end - component_start};
                global_state.global_memory_excluded_function = current_function_key;
                const auto edge_location = GlobalDfgLocation{
                    StorageLocation{"const", current_interval->first,
                                    static_cast<std::uint32_t>(current_interval->second - current_interval->first)},
                    true, access.memory_space};
                enqueue(std::move(global_state), GlobalDfgEdgeKind::global_memory_content,
                        GlobalDfgProofState::may, edge_location);
            };
            /// Expands a shared global-memory vertex to reachable reads or writes in the requested direction.
            /// @param location Canonical address-space range represented by the current synthetic DFG node.
            /// @return No value; queues matching local operations and attaches exact intersecting byte ranges.
            const auto traverse_global_memory_node = [&](const GlobalDfgGlobalMemoryLocation& location) {
                if (location.memory_space.empty() || location.size_bytes == 0U ||
                    location.start_address > std::numeric_limits<std::uint64_t>::max() - location.size_bytes) {
                    result.incomplete = true;
                    result.incomplete_reason = "invalid_global_memory_node";
                    return;
                }
                const auto indexed_space = global_memory_accesses_by_space_.find(location.memory_space);
                if (indexed_space == global_memory_accesses_by_space_.end())
                    return;
                const auto range_end = location.start_address + location.size_bytes;
                const auto& indexed_accesses = indexed_space->second;
                auto candidate = std::lower_bound(
                    indexed_accesses.begin(), indexed_accesses.end(), location.start_address,
                    [](const GlobalMemoryAccessIndexEntry& entry, std::uint64_t query_start) {
                        return entry.prefix_max_end <= query_start;
                    });
                std::size_t inspected_candidates = 0U;
                for (; candidate != indexed_accesses.end() && candidate->first_byte < range_end; ++candidate) {
                    if (candidate->end_byte <= location.start_address)
                        continue;
                    if (inspected_candidates++ >= policy.maximum_alias_candidates) {
                        result.incomplete = true;
                        result.incomplete_reason = "memory_slice_candidate_budget";
                        break;
                    }
                    if ((forward && candidate->is_write) || (!forward && !candidate->is_write) ||
                        (current.global_memory_excluded_function &&
                         candidate->function_key == *current.global_memory_excluded_function))
                        continue;
                    // Same-function ordering belongs to local memory SSA; matched direct calls retain their own
                    // context-bound resolver edges instead of being widened into a program-wide memory relation.
                    if (current.global_memory_excluded_function &&
                        (directly_calls(*current.global_memory_excluded_function, candidate->function_key) ||
                         directly_calls(candidate->function_key, *current.global_memory_excluded_function)))
                        continue;

                    const auto candidate_graph = functions_.find(candidate->function_key);
                    if (candidate_graph == functions_.end()) {
                        result.incomplete = true;
                        if (result.incomplete_reason.empty())
                            result.incomplete_reason = "global_memory_index_stale";
                        continue;
                    }
                    const auto& neighbor_graph = *candidate_graph->second;
                    const auto access = find_memory_access(neighbor_graph, candidate->access_id);
                    const auto operation = find_operation(neighbor_graph, candidate->operation);
                    if (access == neighbor_graph.memory_accesses.end() || operation == neighbor_graph.operations.end()) {
                        result.incomplete = true;
                        if (result.incomplete_reason.empty())
                            result.incomplete_reason = "global_memory_index_stale";
                        continue;
                    }
                    const auto interval = absolute_memory_interval(*access);
                    if (!interval)
                        continue;
                    const auto overlap_start = std::max(location.start_address, interval->first);
                    const auto overlap_end = std::min(range_end, interval->second);
                    if (overlap_start >= overlap_end)
                        continue;
                    const auto overlap_size = overlap_end - overlap_start;
                    if (overlap_size > std::numeric_limits<std::uint32_t>::max()) {
                        result.incomplete = true;
                        result.incomplete_reason = "global_memory_range_too_wide";
                        continue;
                    }
                    SliceState neighbor{neighbor_graph.function, operation->id, false, true, {},
                                        current.call_depth, current.call_context,
                                        "unknown(global_memory_execution_context)"};
                    const auto exact_location = GlobalDfgLocation{
                        StorageLocation{"const", overlap_start, static_cast<std::uint32_t>(overlap_size)},
                        true, access->memory_space};
                    enqueue(std::move(neighbor), GlobalDfgEdgeKind::global_memory_content,
                            GlobalDfgProofState::may, exact_location);

                    if (!forward && access->content_value) {
                        const auto stored_value = find_value(neighbor_graph, *access->content_value);
                        if (stored_value != neighbor_graph.values.end()) {
                            GlobalDfgResolutionAlternative alternative;
                            alternative.value.kind = stored_value->kind;
                            alternative.value.function = neighbor_graph.function;
                            alternative.value.graph_version = neighbor_graph.graph_version;
                            alternative.value.value_id = stored_value->id;
                            alternative.value.storage = stored_value->storage;
                            alternative.value.constant_value = stored_value->constant_value;
                            alternative.value.detail =
                                "Possible value from a global STORE; execution order is unknown";
                            alternative.guard = "unknown(global_memory_execution_context)";
                            alternative.certainty = GlobalDfgProofState::may;
                            alternative.provenance.push_back(GlobalDfgNodeRef{
                                neighbor_graph.function, neighbor_graph.graph_version, operation->id, true});
                            result.alternatives.push_back(std::move(alternative));
                        }
                    }
                    result.incomplete = true;
                    if (result.incomplete_reason.empty())
                        result.incomplete_reason = "global_memory_order_unknown";
                }
            };
            /// Appends one interprocedural return edge and keeps both endpoints in the public node set.
            /// @param dependency Value or operation that supplies the returned bits.
            /// @param dependent Value or operation whose result receives those bits.
            /// @param guard Predicate under which this return relation holds.
            /// @param certainty Proof strength attached to the modeled call-target path.
            /// @return No value; records the semantic edge unless it would be a self-loop.
            const auto append_return_edge = [&](const GlobalDfgNodeRef& dependency,
                                                const GlobalDfgNodeRef& dependent, std::string guard,
                                                GlobalDfgProofState certainty) {
                if (dependency == dependent)
                    return;
                result.nodes.push_back(dependency);
                result.nodes.push_back(dependent);
                result.edges.push_back(GlobalDfgSliceEdge{dependency, dependent,
                                                         GlobalDfgEdgeKind::call_effect,
                                                         std::move(guard), certainty});
                result.edges.back().call_chain = public_call_chain(current.call_context);
            };
            /// Selects call-boundary operations in provenance order for interprocedural value and argument routes.
            /// @param provenance Ordered resolver evidence attached to one symbolic result alternative.
            /// @return Existing call-boundary operations in the order data flows along the resolved path.
            const auto call_boundary_relays = [&](const std::vector<GlobalDfgNodeRef>& provenance) {
                std::vector<GlobalDfgNodeRef> relays;
                for (const auto& reference : provenance) {
                    if (!reference.is_operation)
                        continue;
                    const auto owner = functions_.find(function_key(reference.function));
                    if (owner == functions_.end() || owner->second->graph_version != reference.graph_version)
                        continue;
                    const auto boundary = std::ranges::find(owner->second->call_boundaries, reference.id,
                                                            &GlobalDfgCallBoundary::operation);
                    if (boundary != owner->second->call_boundaries.end())
                        relays.push_back(reference);
                }
                return relays;
            };
            /// Draws a resolved return-value route through call instructions and into its consumer effect.
            /// @param source Exact SSA value returned from the deepest known callee.
            /// @param relays Call operations traversed from that value toward the caller.
            /// @param destination Final call-effect value or local consumer node.
            /// @param guard Conjunction explaining the selected target and local path.
            /// @param certainty Confidence that the complete route exists under the guard.
            /// @return No value; records every route edge without scheduling relay calls as ordinary operands.
            const auto append_return_route = [&](const GlobalDfgNodeRef& source,
                                                 const std::vector<GlobalDfgNodeRef>& relays,
                                                 const GlobalDfgNodeRef& destination, std::string guard,
                                                 GlobalDfgProofState certainty) {
                auto dependency = source;
                for (const auto& relay : relays) {
                    append_return_edge(dependency, relay, guard, certainty);
                    dependency = relay;
                }
                append_return_edge(dependency, destination, std::move(guard), certainty);
            };
            /// Maps a local stack LOAD address to the corresponding callee-entry stack slot when its ABI frame is exact.
            /// @param graph Function graph that owns the memory access and established stack-pointer description.
            /// @param access Read access whose address may be based on the function-entry stack pointer.
            /// @return Stack-space location for a caller-provided slot, or no value for locals and ambiguous frames.
            const auto stack_argument_location = [&](const GlobalDfgLocalGraph& graph,
                                                     const GlobalDfgMemoryAccess& access)
                -> std::optional<StorageLocation> {
                if (access.is_write || !access.address_value || access.size_bytes == 0U || !graph.effect_profile ||
                    !graph.effect_profile->convention_is_established || !graph.effect_profile->stack_pointer ||
                    !graph.effect_profile->return_address_size)
                    return std::nullopt;
                std::set<GlobalDfgId> active_values;
                std::set<std::string> active_stack_calls;
                std::size_t stack_resolution_states = result.visited_states;
                const auto entry_offset = stack_expression_delta_locked(
                    graph, *access.address_value, *graph.effect_profile->stack_pointer, active_values, policy,
                    active_stack_calls, 0U, stack_resolution_states);
                if (stack_resolution_states > policy.maximum_visited_states) {
                    result.visited_states = policy.maximum_visited_states;
                    result.incomplete = true;
                    result.incomplete_reason = "visited_state_budget";
                    return std::nullopt;
                }
                result.visited_states = stack_resolution_states;
                if (!entry_offset || *entry_offset < 0 ||
                    *entry_offset < static_cast<std::int64_t>(*graph.effect_profile->return_address_size) ||
                    static_cast<std::uint64_t>(*entry_offset) >
                        std::numeric_limits<std::uint64_t>::max() - access.size_bytes)
                    return std::nullopt;
                return StorageLocation{"stack", static_cast<std::uint64_t>(*entry_offset), access.size_bytes};
            };
            /// Rejects an incoming stack binding when a local store or unknown effect may already replace its bytes.
            /// @param graph Function graph whose compact memory predecessor chain is inspected.
            /// @param access Current LOAD whose caller-provided stack contents are being considered.
            /// @return True when earlier local state prevents an exact caller-to-load relation.
            const auto has_prior_stack_write = [&](const GlobalDfgLocalGraph& graph,
                                                   const GlobalDfgMemoryAccess& access) {
                if (access.has_unknown_effect)
                    return true;
                std::vector<GlobalDfgId> frontier = access.may_reach_accesses;
                std::unordered_set<GlobalDfgId> examined;
                while (!frontier.empty()) {
                    if (result.visited_states >= policy.maximum_visited_states) {
                        result.incomplete = true;
                        result.incomplete_reason = "memory_slice_candidate_budget";
                        return true;
                    }
                    const auto prior_id = frontier.back();
                    frontier.pop_back();
                    if (!examined.insert(prior_id).second)
                        continue;
                    ++result.visited_states;
                    const auto prior_index = graph.memory_access_index.find(prior_id);
                    if (prior_index == graph.memory_access_index.end()) {
                        result.incomplete = true;
                        return true;
                    }
                    const auto& prior = graph.memory_accesses[prior_index->second];
                    if (prior.is_write && memory_accesses_may_alias(access, prior))
                        return true;
                    frontier.insert(frontier.end(), prior.may_reach_accesses.begin(), prior.may_reach_accesses.end());
                }
                return false;
            };
            /// Records a stack argument's source, every call/tail relay, and its callee LOAD as one ABI-proven route.
            /// @param source Caller-side value or STORE that supplies the argument bytes.
            /// @param call_relays Ordered call operations that carry the stack bytes across function boundaries.
            /// @param destination Callee LOAD that reads the entry-frame slot.
            /// @param guard Bounded path predicate for the source, caller, and selected call target.
            /// @param certainty Proof state reported by the caller-input resolver.
            /// @return No value; keeps the visible route oriented in actual caller-to-callee data-flow order.
            const auto append_stack_argument_route = [&](const GlobalDfgNodeRef& source,
                                                         const std::vector<GlobalDfgNodeRef>& call_relays,
                                                         const GlobalDfgNodeRef& destination,
                                                         std::string guard,
                                                         GlobalDfgProofState certainty) {
                if (source == destination)
                    return;
                std::vector<GlobalDfgNodeRef> route{source};
                auto route_call_chain = public_call_chain(current.call_context);
                for (const auto& relay : call_relays)
                    if (route.back() != relay)
                        route.push_back(relay);
                if (route.back() != destination)
                    route.push_back(destination);
                // Transit-only stack arguments can cross calls without an SSA argument binding, so recover each
                // relay's exact boundary identity from the immutable caller graph before recording the edge path.
                for (const auto& relay : call_relays) {
                    const auto owner = functions_.find(function_key(relay.function));
                    if (owner == functions_.end() || owner->second->graph_version != relay.graph_version)
                        continue;
                    const auto boundary = std::ranges::find(owner->second->call_boundaries, relay.id,
                                                            &GlobalDfgCallBoundary::operation);
                    if (boundary != owner->second->call_boundaries.end() &&
                        std::ranges::find(route_call_chain, boundary->id) == route_call_chain.end())
                        route_call_chain.push_back(boundary->id);
                }
                for (std::size_t index = 1U; index < route.size(); ++index) {
                    const auto& dependency = route[index - 1U];
                    const auto& dependent = route[index];
                    if (dependency == dependent)
                        continue;
                    result.nodes.push_back(dependency);
                    result.nodes.push_back(dependent);
                    result.edges.push_back(GlobalDfgSliceEdge{dependency, dependent,
                                                             GlobalDfgEdgeKind::call_argument_binding,
                                                             guard, certainty, route_call_chain});
                }
            };
            std::string serialized_call_context;
            for (const auto& frame : current.call_context)
                serialized_call_context += std::to_string(frame.call_site.size()) + ":" + frame.call_site +
                                           std::to_string(frame.callee_key.size()) + ":" + frame.callee_key + ";";
            const auto visit_key = function_key(current.function) + "/" + std::to_string(current.node) + "/" +
                                   std::to_string(current.implicit) + "/" + std::to_string(current.is_operation) +
                                   "/" + (current.storage ? storage_key(*current.storage) : std::string{"-"}) + "/" +
                                   std::to_string(current.call_depth) + "/" + serialized_call_context + "/" +
                                   current.guard + "/" +
                                   (current.linkage_anchor
                                        ? function_key(current.linkage_anchor->function) + "/" +
                                              std::to_string(current.linkage_anchor->graph_version) + "/" +
                                              std::to_string(current.linkage_anchor->id) + "/" +
                                              std::to_string(current.linkage_anchor->is_operation)
                                        : std::string{"-"}) + "/" +
                                   (current.global_memory_location
                                        ? current.global_memory_location->memory_space + "/" +
                                              std::to_string(current.global_memory_location->start_address) + "/" +
                                              std::to_string(current.global_memory_location->size_bytes)
                                        : std::string{"-"}) + "/" +
                                   current.global_memory_excluded_function.value_or("-");
            if (!visited.insert(visit_key).second)
                continue;
            ++result.visited_states;
            if (!current.global_memory_location && (graph.cfg_incomplete || graph.has_unmodeled_control_flow)) {
                result.incomplete = true;
                if (result.incomplete_reason.empty())
                    result.incomplete_reason = graph.has_unmodeled_control_flow ? "unmodeled_local_control_flow"
                                                                                 : "incomplete_local_cfg";
            }
            if (current.global_memory_location) {
                result.nodes.push_back(GlobalDfgNodeRef{FunctionKey{}, 0U, 0U, false,
                                                        current.global_memory_location});
            } else if (!current.implicit) {
                result.nodes.push_back(GlobalDfgNodeRef{graph.function, graph.graph_version, current.node,
                                                        current.is_operation});
            }
            if (current.global_memory_location) {
                traverse_global_memory_node(*current.global_memory_location);
                continue;
            }
            if (current.implicit) {
                if (forward) {
                    if (!current.storage || current.call_depth >= policy.maximum_call_depth) {
                        result.incomplete = true;
                        result.incomplete_reason = current.storage ? "call_depth_budget" :
                                                                     "missing_transit_storage";
                        continue;
                    }
                    // A transit-only input has no SSA value to follow locally. Find nested calls that preserve
                    // this exact incoming slice and enter their targets whose effective summary consumes it.
                    for (const auto& boundary : graph.call_boundaries) {
                        LocatedCall nested_call{graph_iterator->second, &boundary};
                        const auto [targets, residual, target_revision] =
                            target_keys_locked(boundary.id, boundary);
                        static_cast<void>(target_revision);
                        if (targets.empty() || residual)
                            result.incomplete = true;
                        std::set<std::string> active_calls;
                        auto incoming = resolve_call_input_locked(
                            nested_call, GlobalDfgLocation{*current.storage, false, {}}, policy, active_calls,
                            current.call_depth + 1U);
                        if (!incoming) {
                            result.incomplete = true;
                            continue;
                        }
                        result.alternatives.insert(result.alternatives.end(), incoming->alternatives.begin(),
                                                   incoming->alternatives.end());
                        for (const auto& binding : incoming->alternatives) {
                            const bool carries_transit_input =
                                binding.value.kind == GlobalDfgValueKind::local_entry &&
                                binding.value.function &&
                                function_key(*binding.value.function) == function_key(graph.function) &&
                                !binding.value.value_id;
                            if (!carries_transit_input)
                                continue;
                            auto call_guard = combine_guard(current.guard, binding.guard);
                            const auto local_guard = graph.operation_guards.find(boundary.operation);
                            if (local_guard == graph.operation_guards.end() || !local_guard->second.complete ||
                                local_guard->second.expression.starts_with("unknown")) {
                                call_guard = "unknown(call_context_guard)";
                                result.incomplete = true;
                            } else {
                                call_guard = combine_guard(call_guard, local_guard->second.expression);
                            }
                            for (const auto& target_key : targets) {
                                const auto target = functions_.find(target_key);
                                if (target == functions_.end()) {
                                    result.incomplete = true;
                                    continue;
                                }
                                auto summary_policy = policy;
                                summary_policy.maximum_visited_states =
                                    policy.maximum_visited_states -
                                    std::min(result.visited_states, policy.maximum_visited_states);
                                auto summary = effective_input_locked(target->second->function, *current.storage,
                                                                      summary_policy);
                                const auto remaining_states = policy.maximum_visited_states -
                                    std::min(result.visited_states, policy.maximum_visited_states);
                                if (summary.visited_states > remaining_states) {
                                    result.visited_states = policy.maximum_visited_states;
                                    result.incomplete = true;
                                    result.incomplete_reason = "visited_state_budget";
                                    continue;
                                }
                                result.visited_states += summary.visited_states;
                                if (summary.state == GlobalDfgProofState::proven_no)
                                    continue;
                                if (summary.state == GlobalDfgProofState::unknown) {
                                    result.incomplete = true;
                                    if (result.incomplete_reason.empty())
                                        result.incomplete_reason = summary.incomplete_reason;
                                }
                                enqueue(SliceState{graph.function, boundary.operation, false, true,
                                                   current.storage, current.call_depth,
                                                   current.call_context, call_guard},
                                        GlobalDfgEdgeKind::call_argument_binding, binding.certainty);
                            }
                        }
                        result.incomplete = result.incomplete || incoming->has_unresolved_remainder;
                    }
                    continue;
                }
                if (current.call_depth >= policy.maximum_call_depth) {
                    result.incomplete = true;
                    result.incomplete_reason = "call_depth_budget";
                    continue;
                }
                const auto callers = incoming_calls_.find(function_key(current.function));
                if (callers == incoming_calls_.end()) {
                    result.incomplete = true;
                    if (result.incomplete_reason.empty())
                        result.incomplete_reason = "no_caller_for_implicit_entry";
                    continue;
                }
                std::vector<std::string> matching_callers;
                auto caller_context = current.call_context;
                if (caller_context.empty()) {
                    matching_callers = callers->second;
                } else if (caller_context.back().callee_key == function_key(current.function)) {
                    matching_callers.push_back(caller_context.back().call_site);
                    caller_context.pop_back();
                } else {
                    result.incomplete = true;
                    if (result.incomplete_reason.empty())
                        result.incomplete_reason = "call_context_mismatch";
                    continue;
                }
                for (const auto& site : matching_callers) {
                    const auto call = locate_call_locked(site);
                    if (!call.boundary || !current.storage) {
                        result.incomplete = true;
                        continue;
                    }
                    std::set<std::string> active_calls;
                    auto inputs = resolve_call_input_locked(call, GlobalDfgLocation{*current.storage, false, {}},
                                                            policy, active_calls, current.call_depth + 1U);
                    if (!inputs) {
                        result.incomplete = true;
                        continue;
                    }
                    for (const auto& alternative : inputs->alternatives) {
                        result.alternatives.push_back(alternative);
                        const auto caller_guard = combine_guard(current.guard, alternative.guard);
                        if (caller_guard.starts_with("unknown"))
                            result.incomplete = true;
                        if (alternative.value.kind == GlobalDfgValueKind::local_entry &&
                            alternative.value.function && !alternative.value.value_id) {
                            SliceState caller_entry{*alternative.value.function, 0U, true, false,
                                                    current.storage, current.call_depth + 1U,
                                                    caller_context, caller_guard};
                            const auto caller_graph = functions_.find(function_key(*alternative.value.function));
                            const bool has_persistent_entry = caller_graph != functions_.end() &&
                                std::ranges::any_of(caller_graph->second->values, [&](const GlobalDfgValue& value) {
                                    return value.kind == GlobalDfgValueKind::local_entry &&
                                           value.storage == current.storage;
                                });
                            if (!has_persistent_entry && call.graph && call.boundary) {
                                // The caller's call operation is the visible relay when its untouched input was
                                // intentionally kept virtual in the local graph.
                                caller_entry.linkage_anchor = GlobalDfgNodeRef{
                                    call.graph->function, call.graph->graph_version, call.boundary->operation, true};
                            }
                            enqueue(std::move(caller_entry),
                                    GlobalDfgEdgeKind::call_argument_binding, alternative.certainty);
                        } else if (alternative.value.function && alternative.value.value_id) {
                            enqueue(SliceState{*alternative.value.function, *alternative.value.value_id,
                                               false, false, {}, current.call_depth + 1U,
                                               caller_context, caller_guard},
                                    GlobalDfgEdgeKind::call_argument_binding, alternative.certainty);
                        }
                    }
                    result.incomplete = result.incomplete || inputs->has_unresolved_remainder;
                }
                continue;
            }
            if (current.is_operation) {
                const auto operation = find_operation(graph, current.node);
                if (operation == graph.operations.end()) {
                    result.incomplete = true;
                    continue;
                }
                if (operation->memory_access) {
                    const auto access = find_memory_access(graph, *operation->memory_access);
                    if (access == graph.memory_accesses.end()) {
                        result.incomplete = true;
                    } else if (!forward && operation->low_pcode.opcode == PcodeOpcode::load) {
                        if (access->has_unknown_effect) {
                            result.incomplete = true;
                            if (result.incomplete_reason.empty())
                                result.incomplete_reason = "unknown_memory_effect";
                        }
                        if (operation->low_pcode.inputs.size() < 2U) {
                            result.incomplete = true;
                        } else {
                            auto address = operation->low_pcode.inputs[1];
                            address.size = access->size_bytes;
                            GlobalDfgLocation memory_location{address, true, access->memory_space};
                            if (access->normalized_base && access->normalized_offset) {
                                // Keep the same affine base/offset key used by the memory index so an exact later
                                // STORE can kill older writes instead of treating every historical alias as live.
                                const auto& base = *access->normalized_base;
                                const auto displacement = *access->normalized_offset;
                                std::optional<std::uint64_t> absolute_address;
                                if (base.space.name() == "const") {
                                    if (displacement >= 0) {
                                        const auto delta = static_cast<std::uint64_t>(displacement);
                                        if (base.offset <= std::numeric_limits<std::uint64_t>::max() - delta)
                                            absolute_address = base.offset + delta;
                                    } else {
                                        const auto magnitude =
                                            static_cast<std::uint64_t>(-(displacement + 1)) + 1U;
                                        if (base.offset >= magnitude)
                                            absolute_address = base.offset - magnitude;
                                    }
                                }
                                if (absolute_address) {
                                    // Canonicalize constant-base expressions to absolute memory so equivalent
                                    // `base + offset` and direct-constant addresses share one query identity.
                                    memory_location.storage =
                                        StorageLocation{"const", *absolute_address, access->size_bytes};
                                } else {
                                    memory_location.storage = StorageLocation{"const", 0U, access->size_bytes};
                                    memory_location.memory_base = base;
                                    memory_location.memory_offset = displacement;
                                }
                            }
                            std::set<std::string> active_calls;
                            auto contents = resolve_local_locked(
                                graph, GlobalDfgProgramPoint{operation->id, GlobalDfgPointPosition::before},
                                memory_location, policy, active_calls,
                                current.call_depth);
                            if (!contents) {
                                result.incomplete = true;
                            } else {
                                // Query-point resolution removes stores killed by later exact writes and retains
                                // only the producer provenance for each byte-level memory alternative.
                                result.alternatives.insert(result.alternatives.end(), contents->alternatives.begin(),
                                                           contents->alternatives.end());
                                result.incomplete = result.incomplete || contents->has_unresolved_remainder;
                                for (const auto& alternative : contents->alternatives) {
                                    for (const auto& source : alternative.provenance) {
                                        if (source.function == graph.function && source.is_operation)
                                            enqueue(SliceState{graph.function, source.id, false, true, {},
                                                               current.call_depth, current.call_context,
                                                               current.guard},
                                                    GlobalDfgEdgeKind::memory_content, alternative.certainty);
                                    }
                                }
                            }
                        }
                        traverse_global_memory(*access);
                        const auto stack_location = stack_argument_location(graph, *access);
                        if (stack_location && !has_prior_stack_write(graph, *access)) {
                            const auto callers = incoming_calls_.find(function_key(graph.function));
                            if (callers == incoming_calls_.end()) {
                                result.incomplete = true;
                                if (result.incomplete_reason.empty())
                                    result.incomplete_reason = "no_caller_for_implicit_entry";
                            } else if (current.call_depth >= policy.maximum_call_depth) {
                                result.incomplete = true;
                                result.incomplete_reason = "call_depth_budget";
                            } else {
                                auto caller_context = current.call_context;
                                std::vector<std::string> matching_callers;
                                if (caller_context.empty()) {
                                    matching_callers = callers->second;
                                } else if (caller_context.back().callee_key == function_key(graph.function)) {
                                    matching_callers.push_back(caller_context.back().call_site);
                                    caller_context.pop_back();
                                } else {
                                    result.incomplete = true;
                                    if (result.incomplete_reason.empty())
                                        result.incomplete_reason = "call_context_mismatch";
                                }
                                const GlobalDfgNodeRef load_reference{
                                    graph.function, graph.graph_version, operation->id, true};
                                for (const auto& site : matching_callers) {
                                    const auto caller = locate_call_locked(site);
                                    if (!caller.boundary || !caller.graph) {
                                        result.incomplete = true;
                                        continue;
                                    }
                                    const auto [targets, residual, target_revision] =
                                        target_keys_locked(site, *caller.boundary);
                                    static_cast<void>(target_revision);
                                    if (residual) {
                                        result.incomplete = true;
                                        if (result.incomplete_reason.empty())
                                            result.incomplete_reason = "residual_call_target";
                                    }
                                    if (std::ranges::find(targets, function_key(graph.function)) == targets.end())
                                        continue;
                                    std::set<std::string> active_calls;
                                    auto inputs = resolve_call_input_locked(
                                        caller, GlobalDfgLocation{*stack_location, false, {}}, policy,
                                        active_calls, current.call_depth + 1U);
                                    if (!inputs) {
                                        result.incomplete = true;
                                        continue;
                                    }
                                    result.alternatives.insert(result.alternatives.end(), inputs->alternatives.begin(),
                                                               inputs->alternatives.end());
                                    for (const auto& alternative : inputs->alternatives) {
                                        auto route_guard = combine_guard(current.guard, alternative.guard);
                                        const auto call_guard = caller.graph->operation_guards.find(
                                            caller.boundary->operation);
                                        if (call_guard == caller.graph->operation_guards.end() ||
                                            !call_guard->second.complete ||
                                            call_guard->second.expression.starts_with("unknown")) {
                                            route_guard = "unknown(call_context_guard)";
                                            result.incomplete = true;
                                        } else {
                                            route_guard = combine_guard(route_guard,
                                                                         call_guard->second.expression);
                                        }
                                        const GlobalDfgNodeRef call_reference{
                                            caller.graph->function, caller.graph->graph_version,
                                            caller.boundary->operation, true};
                                        auto argument_relays = call_boundary_relays(alternative.provenance);
                                        if (std::ranges::find(argument_relays, call_reference) ==
                                            argument_relays.end())
                                            argument_relays.push_back(call_reference);
                                        bool linked_source = false;
                                        for (const auto& source : alternative.provenance) {
                                            if (!source.is_operation)
                                                continue;
                                            const auto source_graph = functions_.find(function_key(source.function));
                                            if (source_graph == functions_.end() ||
                                                source_graph->second->graph_version != source.graph_version)
                                                continue;
                                            const auto source_operation = find_operation(*source_graph->second,
                                                                                         source.id);
                                            if (source_operation == source_graph->second->operations.end() ||
                                                source_operation->low_pcode.opcode != PcodeOpcode::store)
                                                continue;
                                            append_stack_argument_route(source, argument_relays, load_reference,
                                                                        route_guard, alternative.certainty);
                                            pending.push_back(SliceState{
                                                source.function, source.id, false, true, {},
                                                current.call_depth + argument_relays.size(), caller_context,
                                                route_guard});
                                            linked_source = true;
                                        }
                                        const auto value_source_graph = alternative.value.function
                                            ? functions_.find(function_key(*alternative.value.function))
                                            : functions_.end();
                                        if (!linked_source && alternative.value.function &&
                                            alternative.value.graph_version && alternative.value.value_id &&
                                            value_source_graph != functions_.end() &&
                                            value_source_graph->second->graph_version ==
                                                *alternative.value.graph_version &&
                                            alternative.value.kind != GlobalDfgValueKind::unknown) {
                                            const GlobalDfgNodeRef source_reference{
                                                *alternative.value.function, *alternative.value.graph_version,
                                                *alternative.value.value_id, false};
                                            append_stack_argument_route(source_reference, argument_relays,
                                                                        load_reference, route_guard,
                                                                        alternative.certainty);
                                            pending.push_back(SliceState{
                                                *alternative.value.function, *alternative.value.value_id,
                                                false, false, {},
                                                current.call_depth + argument_relays.size(), caller_context,
                                                route_guard});
                                        }
                                    }
                                    result.incomplete = result.incomplete || inputs->has_unresolved_remainder;
                                }
                            }
                        }
                    } else if (forward && operation->low_pcode.opcode == PcodeOpcode::store) {
                        traverse_global_memory(*access);
                        if (access->has_unknown_effect) {
                            // Preserve an explicit frontier reason when an imprecise STORE may also affect aliases
                            // outside the call-site-specific stack binding shown by the traversal.
                            result.incomplete = true;
                            if (result.incomplete_reason.empty())
                                result.incomplete_reason = "unknown_store_aliases";
                        }
                        std::size_t inspected_loads = 0U;
                        for (const auto& later : graph.memory_accesses) {
                            if (later.is_write || !memory_accesses_may_alias(*access, later))
                                continue;
                            if (inspected_loads++ >= policy.maximum_visited_states) {
                                result.incomplete = true;
                                result.incomplete_reason = "memory_slice_candidate_budget";
                                break;
                            }
                            const auto load = find_operation(graph, later.operation);
                            if (load == graph.operations.end() || load->low_pcode.inputs.size() < 2U) {
                                result.incomplete = true;
                                continue;
                            }
                            auto load_address = load->low_pcode.inputs[1];
                            load_address.size = later.size_bytes;
                            std::set<std::string> active_calls;
                            auto contents = resolve_local_locked(
                                graph, GlobalDfgProgramPoint{load->id, GlobalDfgPointPosition::before},
                                GlobalDfgLocation{load_address, true, later.memory_space}, policy, active_calls,
                                current.call_depth);
                            if (!contents) {
                                result.incomplete = true;
                                continue;
                            }
                            result.alternatives.insert(result.alternatives.end(), contents->alternatives.begin(),
                                                       contents->alternatives.end());
                            const bool reaches_store = std::ranges::any_of(
                                contents->alternatives, [&](const GlobalDfgResolutionAlternative& alternative) {
                                    return std::ranges::any_of(alternative.provenance,
                                                               [&](const GlobalDfgNodeRef& source) {
                                        return source.function == graph.function && source.is_operation &&
                                               source.id == operation->id;
                                    });
                                });
                            if (reaches_store)
                                enqueue(SliceState{graph.function, load->id, false, true, {},
                                                   current.call_depth, current.call_context, current.guard},
                                        GlobalDfgEdgeKind::memory_content, GlobalDfgProofState::may);
                            else if (contents->has_unresolved_remainder)
                                result.incomplete = true;
                        }
                        if (current.call_depth >= policy.maximum_call_depth) {
                            result.incomplete = true;
                            if (result.incomplete_reason.empty())
                                result.incomplete_reason = "call_depth_budget";
                        } else {
                            for (const auto& boundary : graph.call_boundaries) {
                                LocatedCall outgoing_call{graph_iterator->second, &boundary};
                                const auto [targets, residual, target_revision] =
                                    target_keys_locked(boundary.id, boundary);
                                static_cast<void>(target_revision);
                                if (targets.empty() || residual) {
                                    result.incomplete = true;
                                    if (result.incomplete_reason.empty())
                                        result.incomplete_reason = "residual_call_target";
                                }
                                for (const auto& target_key : targets) {
                                    const auto target = functions_.find(target_key);
                                    if (target == functions_.end()) {
                                        result.incomplete = true;
                                        continue;
                                    }
                                    for (const auto& target_access : target->second->memory_accesses) {
                                        const auto stack_location =
                                            stack_argument_location(*target->second, target_access);
                                        if (!stack_location || has_prior_stack_write(*target->second, target_access))
                                            continue;
                                        std::set<std::string> active_calls;
                                        auto inputs = resolve_call_input_locked(
                                            outgoing_call, GlobalDfgLocation{*stack_location, false, {}}, policy,
                                            active_calls, current.call_depth + 1U);
                                        if (!inputs) {
                                            result.incomplete = true;
                                            continue;
                                        }
                                        for (const auto& alternative : inputs->alternatives) {
                                            const bool current_store_supplies_slot =
                                                std::ranges::any_of(alternative.provenance,
                                                                    [&](const GlobalDfgNodeRef& source) {
                                                return source.function == graph.function &&
                                                       source.graph_version == graph.graph_version &&
                                                       source.is_operation && source.id == operation->id;
                                            });
                                            if (!current_store_supplies_slot)
                                                continue;
                                            auto route_guard = combine_guard(current.guard, alternative.guard);
                                            const auto caller_guard = graph.operation_guards.find(boundary.operation);
                                            if (caller_guard == graph.operation_guards.end() ||
                                                !caller_guard->second.complete ||
                                                caller_guard->second.expression.starts_with("unknown")) {
                                                route_guard = "unknown(call_context_guard)";
                                                result.incomplete = true;
                                            } else {
                                                route_guard = combine_guard(route_guard,
                                                                             caller_guard->second.expression);
                                            }
                                            const auto callee_guard =
                                                target->second->operation_guards.find(target_access.operation);
                                            if (callee_guard == target->second->operation_guards.end() ||
                                                !callee_guard->second.complete ||
                                                callee_guard->second.expression.starts_with("unknown")) {
                                                route_guard = "unknown(call_context_guard)";
                                                result.incomplete = true;
                                            } else {
                                                route_guard = combine_guard(route_guard,
                                                                             callee_guard->second.expression);
                                            }
                                            const GlobalDfgNodeRef store_reference{
                                                graph.function, graph.graph_version, operation->id, true};
                                            const GlobalDfgNodeRef call_reference{
                                                graph.function, graph.graph_version, boundary.operation, true};
                                            const GlobalDfgNodeRef load_reference{
                                                target->second->function, target->second->graph_version,
                                                target_access.operation, true};
                                            append_stack_argument_route(store_reference,
                                                                        std::vector<GlobalDfgNodeRef>{call_reference},
                                                                        load_reference, route_guard,
                                                                        alternative.certainty);
                                            result.alternatives.push_back(alternative);
                                            pending.push_back(SliceState{
                                                target->second->function, target_access.operation, false, true, {},
                                                current.call_depth + 1U,
                                                enter_call(current, boundary.id, target_key), route_guard});
                                        }
                                        if (inputs->has_unresolved_remainder &&
                                            std::ranges::any_of(inputs->alternatives,
                                                                [&](const GlobalDfgResolutionAlternative& alt) {
                                                return std::ranges::any_of(alt.provenance,
                                                                           [&](const GlobalDfgNodeRef& source) {
                                                    return source.function == graph.function &&
                                                           source.graph_version == graph.graph_version &&
                                                           source.is_operation && source.id == operation->id;
                                                });
                                            }))
                                            result.incomplete = true;
                                    }
                                }
                            }
                        }
                    }
                }
                if (!forward) {
                    for (std::size_t ordinal = 0; ordinal < operation->inputs.size(); ++ordinal)
                        enqueue(SliceState{graph.function, operation->inputs[ordinal], false, false, {},
                                           current.call_depth, current.call_context, current.guard},
                                operation_input_kind(operation->low_pcode.opcode, ordinal),
                                GlobalDfgProofState::must);
                } else if (operation->output) {
                    enqueue(SliceState{graph.function, *operation->output, false, false, {},
                                       current.call_depth, current.call_context, current.guard},
                            GlobalDfgEdgeKind::value_def_use, GlobalDfgProofState::must);
                }
            } else {
                const auto value = find_value(graph, current.node);
                if (value == graph.values.end()) {
                    result.incomplete = true;
                    continue;
                }
                if (forward) {
                    for (const auto& use : value->uses) {
                        if (use.consumer_is_value) {
                            auto use_guard = current.guard;
                            const auto consumer_value = find_value(graph, use.consumer);
                            if (consumer_value != graph.values.end() &&
                                consumer_value->kind == GlobalDfgValueKind::phi &&
                                use.input_ordinal < consumer_value->phi_incoming_edges.size()) {
                                use_guard = guard_through_edge(graph, current,
                                                               consumer_value->phi_incoming_edges[use.input_ordinal]);
                                if (use_guard.starts_with("unknown"))
                                    result.incomplete = true;
                            }
                            const auto relation = consumer_value != graph.values.end() &&
                                                          consumer_value->kind == GlobalDfgValueKind::phi
                                                      ? GlobalDfgEdgeKind::phi_incoming
                                                      : GlobalDfgEdgeKind::value_def_use;
                            enqueue(SliceState{graph.function, use.consumer, false, false, {},
                                               current.call_depth, current.call_context,
                                               std::move(use_guard)},
                                    relation, relation == GlobalDfgEdgeKind::phi_incoming
                                                 ? GlobalDfgProofState::may
                                                 : GlobalDfgProofState::must);
                        } else {
                            const auto consumer = find_operation(graph, use.consumer);
                            const auto relation = consumer == graph.operations.end()
                                                      ? GlobalDfgEdgeKind::unknown_external
                                                      : operation_input_kind(consumer->low_pcode.opcode,
                                                                             use.input_ordinal);
                            enqueue(SliceState{graph.function, use.consumer, false, true, {},
                                               current.call_depth, current.call_context, current.guard},
                                    relation, relation == GlobalDfgEdgeKind::unknown_external
                                                 ? GlobalDfgProofState::unknown
                                                 : GlobalDfgProofState::must);
                        }
                    }
                    if (value->storage && current.call_depth < policy.maximum_call_depth) {
                        for (const auto& boundary : graph.call_boundaries) {
                            // Interprocedural input queries are anchored before their CALL. A value defined at or
                            // after that program point cannot feed this boundary, even if its storage overlaps a
                            // candidate argument register; scanning it would create a backward-in-time data edge.
                            const auto call_position = graph.operation_index.find(boundary.operation);
                            const auto definition_position = value->defining_operation
                                ? graph.operation_index.find(*value->defining_operation)
                                : graph.operation_index.end();
                            if (call_position != graph.operation_index.end() &&
                                definition_position != graph.operation_index.end() &&
                                call_position->second <= definition_position->second)
                                continue;
                            LocatedCall caller_call{graph_iterator->second, &boundary};
                            const auto [targets, residual, version] = target_keys_locked(boundary.id, boundary);
                            static_cast<void>(version);
                            if (targets.empty() || residual)
                                result.incomplete = true;
                            for (const auto& target_key : targets) {
                                const auto target = functions_.find(target_key);
                                if (target == functions_.end()) {
                                    result.incomplete = true;
                                    continue;
                                }
                                // Local read rows omit transit-only storage, so effective summaries supply the
                                // additional exact register range needed to enter a virtual callee state.
                                std::vector<StorageLocation> candidate_reads;
                                for (const auto& read : target->second->local_input_reads) {
                                    if (read.storage.space.name() == "unique" || read.storage.space.name() == "const")
                                        continue;
                                    if (std::ranges::find(candidate_reads, read.storage) == candidate_reads.end())
                                        candidate_reads.push_back(read.storage);
                                }
                                std::optional<GlobalDfgInputSummaryResult> transit_summary;
                                if (value->storage && value->storage->space.name() != "unique" &&
                                    value->storage->space.name() != "const") {
                                    auto summary_policy = policy;
                                    summary_policy.maximum_visited_states =
                                        policy.maximum_visited_states -
                                        std::min(result.visited_states, policy.maximum_visited_states);
                                    transit_summary = effective_input_locked(target->second->function,
                                                                             *value->storage, summary_policy);
                                    const auto remaining_states = policy.maximum_visited_states -
                                        std::min(result.visited_states, policy.maximum_visited_states);
                                    if (transit_summary->visited_states > remaining_states) {
                                        result.visited_states = policy.maximum_visited_states;
                                        result.incomplete = true;
                                        result.incomplete_reason = "visited_state_budget";
                                    } else {
                                        result.visited_states += transit_summary->visited_states;
                                    }
                                    if (transit_summary->state == GlobalDfgProofState::unknown) {
                                        result.incomplete = true;
                                        if (result.incomplete_reason.empty())
                                            result.incomplete_reason = transit_summary->incomplete_reason;
                                    }
                                    if (transit_summary->state != GlobalDfgProofState::proven_no &&
                                        std::ranges::find(candidate_reads, *value->storage) == candidate_reads.end())
                                        candidate_reads.push_back(*value->storage);
                                }
                                for (const auto& read_storage : candidate_reads) {
                                    std::set<std::string> input_calls;
                                    auto mapped = resolve_call_input_locked(
                                        caller_call, GlobalDfgLocation{read_storage, false, {}}, policy, input_calls,
                                        current.call_depth + 1U);
                                    if (!mapped) {
                                        result.incomplete = true;
                                        continue;
                                    }
                                    const auto entry = std::ranges::find_if(
                                        target->second->values, [&](const GlobalDfgValue& candidate) {
                                            return candidate.kind == GlobalDfgValueKind::local_entry &&
                                                   candidate.storage == read_storage;
                                        });
                                    const bool transit_only = value->storage == read_storage && transit_summary &&
                                        transit_summary->state != GlobalDfgProofState::proven_no;
                                    for (const auto& binding : mapped->alternatives) {
                                        const bool same_graph = binding.value.function &&
                                            function_key(*binding.value.function) == function_key(graph.function);
                                        const bool exact_local_value = binding.value.value_id == current.node;
                                        // Invocation resolution intentionally keeps unchanged ABI inputs symbolic;
                                        // reconnect that local-entry abstraction only to the exact same storage slice.
                                        const bool same_implicit_entry =
                                            binding.value.kind == GlobalDfgValueKind::local_entry &&
                                            !binding.value.value_id && binding.value.storage &&
                                            *binding.value.storage == read_storage &&
                                            value->kind == GlobalDfgValueKind::local_entry &&
                                            value->storage == read_storage;
                                        if (!same_graph || (!exact_local_value && !same_implicit_entry))
                                            continue;
                                        const auto bound_guard = combine_guard(current.guard, binding.guard);
                                        if (bound_guard.starts_with("unknown"))
                                            result.incomplete = true;
                                        if (entry != target->second->values.end()) {
                                            enqueue(SliceState{target->second->function, entry->id, false, false,
                                                               {}, current.call_depth + 1U,
                                                               enter_call(current, boundary.id, target_key),
                                                               bound_guard},
                                                    GlobalDfgEdgeKind::call_argument_binding, binding.certainty);
                                        } else if (transit_only) {
                                            SliceState transit_entry{target->second->function, 0U, true, false,
                                                                     read_storage, current.call_depth + 1U,
                                                                     enter_call(current, boundary.id, target_key),
                                                                     bound_guard};
                                            transit_entry.linkage_anchor = GlobalDfgNodeRef{
                                                graph.function, graph.graph_version, current.node, false};
                                            enqueue(std::move(transit_entry),
                                                    GlobalDfgEdgeKind::call_argument_binding, binding.certainty);
                                        } else {
                                            result.incomplete = true;
                                        }
                                    }
                                    result.incomplete = result.incomplete || mapped->has_unresolved_remainder;
                                }
                            }
                        }
                    } else if (value->storage && current.call_depth >= policy.maximum_call_depth) {
                        result.incomplete = true;
                        result.incomplete_reason = "call_depth_budget";
                    }
                    const auto storage_space = value->storage ? value->storage->space.name() : std::string{};
                    bool may_escape_through_function_exit = true;
                    if (value->storage && storage_space == "register" && graph.calling_convention_profile) {
                        const auto [is_return_register, is_preserved_register] = convention_register_effect(
                            *graph.calling_convention_profile, *value->storage);
                        // A volatile, non-return input has no ABI relation to a caller after this function exits.
                        // Avoid probing a fictitious result path, which otherwise makes a useful local slice partial.
                        may_escape_through_function_exit = is_return_register || is_preserved_register;
                    }
                    if (value->storage && may_escape_through_function_exit &&
                        storage_space != "const" && storage_space != "unique") {
                        const auto reachable_blocks = reachable_block_ids(graph);
                        bool reaches_function_exit = false;
                        bool saw_function_exit = false;
                        for (const auto& block : graph.blocks) {
                            if (!reachable_blocks.contains(block.id) || !block.successors.empty())
                                continue;
                            saw_function_exit = true;
                            if (block.operations.empty()) {
                                result.incomplete = true;
                                continue;
                            }
                            std::set<std::string> active_calls;
                            const auto last_operation = block.operations.back();
                            auto exit_state = resolve_local_locked(
                                graph, GlobalDfgProgramPoint{last_operation, GlobalDfgPointPosition::after},
                                GlobalDfgLocation{*value->storage, false, {}}, policy, active_calls,
                                current.call_depth);
                            if (!exit_state) {
                                result.incomplete = true;
                                continue;
                            }
                            const bool exits_with_current_value =
                                std::ranges::any_of(exit_state->alternatives,
                                                    [&](const GlobalDfgResolutionAlternative& alternative) {
                                    if (!alternative.value.function ||
                                        function_key(*alternative.value.function) != function_key(graph.function))
                                        return false;
                                    if (alternative.value.value_id == current.node)
                                        return true;
                                    return !alternative.value.value_id &&
                                           value->kind == GlobalDfgValueKind::local_entry &&
                                           alternative.value.kind == GlobalDfgValueKind::local_entry &&
                                           alternative.value.storage == value->storage;
                                });
                            reaches_function_exit = reaches_function_exit || exits_with_current_value;
                            const auto known_callers = incoming_calls_.find(function_key(graph.function));
                            if (exit_state->has_unresolved_remainder &&
                                (exits_with_current_value ||
                                 (known_callers != incoming_calls_.end() && !known_callers->second.empty()))) {
                                result.incomplete = true;
                                if (result.incomplete_reason.empty())
                                    result.incomplete_reason = exit_state->incomplete_reason.empty()
                                                                   ? "incomplete_exit_state"
                                                                   : exit_state->incomplete_reason;
                            }
                        }
                        if (!saw_function_exit)
                            result.incomplete = true;
                        if (reaches_function_exit) {
                            const auto callers = incoming_calls_.find(function_key(graph.function));
                            if (callers != incoming_calls_.end()) {
                                std::vector<std::string> matching_callers;
                                auto caller_context = current.call_context;
                                if (caller_context.empty()) {
                                    matching_callers = callers->second;
                                } else if (caller_context.back().callee_key == function_key(graph.function)) {
                                    matching_callers.push_back(caller_context.back().call_site);
                                    caller_context.pop_back();
                                } else {
                                    result.incomplete = true;
                                    result.incomplete_reason = "call_context_mismatch";
                                }
                                for (const auto& site : matching_callers) {
                                    const auto located = locate_call_locked(site);
                                    if (!located.boundary || !located.graph) {
                                        result.incomplete = true;
                                        continue;
                                    }
                                    const auto [targets, residual, version] =
                                        target_keys_locked(site, *located.boundary);
                                    static_cast<void>(version);
                                    if (residual) {
                                        result.incomplete = true;
                                        if (result.incomplete_reason.empty())
                                            result.incomplete_reason = "residual_return_target";
                                    }
                                    if (std::ranges::find(targets, function_key(graph.function)) == targets.end())
                                        continue;
                                    const auto returned = std::ranges::find_if(
                                        located.graph->values, [&](const GlobalDfgValue& candidate) {
                                            return candidate.kind == GlobalDfgValueKind::call_effect &&
                                                   candidate.call_site == site &&
                                                   candidate.storage == value->storage;
                                        });
                                    if (returned != located.graph->values.end()) {
                                        auto return_guard = current.guard;
                                        const auto call_guard =
                                            located.graph->operation_guards.find(located.boundary->operation);
                                        if (call_guard == located.graph->operation_guards.end() ||
                                            !call_guard->second.complete ||
                                            call_guard->second.expression.starts_with("unknown")) {
                                            return_guard = "unknown(return_context_guard)";
                                            result.incomplete = true;
                                            if (result.incomplete_reason.empty())
                                                result.incomplete_reason = "incomplete_return_context_guard";
                                        } else {
                                            return_guard = combine_guard(return_guard,
                                                                         call_guard->second.expression);
                                        }
                                        enqueue(SliceState{located.graph->function, returned->id, false, false,
                                                           {}, current.call_depth + 1U, caller_context,
                                                           std::move(return_guard)},
                                                GlobalDfgEdgeKind::call_effect, GlobalDfgProofState::may);
                                        continue;
                                    }

                                    // No local read means the builder correctly omitted B's opaque call-effect
                                    // value. Prove that B's exit still carries this exact child result, then relay
                                    // it through B's CALL operation to any callers that do observe the result.
                                    struct PendingReturnRelay final {
                                        /// Transit-only function whose returned storage is the original source value.
                                        FunctionKey function;
                                        /// Call operations from the source value toward this function's exit.
                                        std::vector<GlobalDfgNodeRef> relays;
                                        /// Guard accumulated across the child return and this transit function.
                                        std::string guard;
                                        /// Remaining outer call frames after the source function's caller was matched.
                                        std::vector<SliceCallFrame> call_context;
                                        /// Interprocedural depth already spent before this relay is expanded.
                                        std::size_t depth{};
                                    };
                                    std::vector<PendingReturnRelay> relay_pending;
                                    const GlobalDfgNodeRef source{
                                        graph.function, graph.graph_version, current.node, false};
                                    const GlobalDfgLocation returned_location{*value->storage, false, {}};
                                    std::set<std::string> active_return_calls;
                                    const auto relay_exit = resolve_function_exit_locked(
                                        *located.graph, returned_location, policy, active_return_calls,
                                        current.call_depth + 1U);
                                    if (relay_exit.visited_states >
                                        policy.maximum_visited_states -
                                            std::min(result.visited_states, policy.maximum_visited_states)) {
                                        result.visited_states = policy.maximum_visited_states;
                                        result.incomplete = true;
                                        result.incomplete_reason = "visited_state_budget";
                                    } else {
                                        result.visited_states += relay_exit.visited_states;
                                    }
                                    if (relay_exit.has_unresolved_remainder) {
                                        result.incomplete = true;
                                        if (result.incomplete_reason.empty())
                                            result.incomplete_reason = relay_exit.incomplete_reason.empty()
                                                                           ? "incomplete_transit_return_exit"
                                                                           : relay_exit.incomplete_reason;
                                    }
                                    for (const auto& alternative : relay_exit.alternatives) {
                                        if (!alternative.value.function || !alternative.value.graph_version ||
                                            !alternative.value.value_id ||
                                            function_key(*alternative.value.function) !=
                                                function_key(source.function) ||
                                            *alternative.value.graph_version != source.graph_version ||
                                            *alternative.value.value_id != source.id)
                                            continue;
                                        auto relays = call_boundary_relays(alternative.provenance);
                                        const GlobalDfgNodeRef child_call_operation{
                                            located.graph->function, located.graph->graph_version,
                                            located.boundary->operation, true};
                                        if (std::ranges::find(relays, child_call_operation) == relays.end())
                                            relays.push_back(child_call_operation);
                                        if (relays.empty()) {
                                            result.incomplete = true;
                                            if (result.incomplete_reason.empty())
                                                result.incomplete_reason = "missing_transitive_return_provenance";
                                            continue;
                                        }
                                        relay_pending.push_back(PendingReturnRelay{
                                            located.graph->function, std::move(relays),
                                            combine_guard(current.guard, alternative.guard),
                                            caller_context,
                                            current.call_depth + 1U});
                                    }
                                    if (relay_pending.empty()) {
                                        // A completed exit query with no matching source proves that this value is
                                        // not returned through the caller. Absence of a return relay is a valid
                                        // stopping point; only an unresolved exit state above makes it partial.
                                        continue;
                                    }

                                    std::set<std::string> expanded_return_relays;
                                    while (!relay_pending.empty()) {
                                        if (result.visited_states >= policy.maximum_visited_states) {
                                            result.incomplete = true;
                                            result.incomplete_reason = "visited_state_budget";
                                            break;
                                        }
                                        auto relay = std::move(relay_pending.back());
                                        relay_pending.pop_back();
                                        std::string relay_key = function_key(relay.function) + "/" + relay.guard;
                                        for (const auto& reference : relay.relays)
                                            relay_key += "/" + function_key(reference.function) + ":" +
                                                         std::to_string(reference.id);
                                        for (const auto& frame : relay.call_context)
                                            relay_key += "/ctx:" + std::to_string(frame.call_site.size()) + ":" +
                                                         frame.call_site + ":" + frame.callee_key;
                                        if (!expanded_return_relays.insert(relay_key).second)
                                            continue;
                                        ++result.visited_states;
                                        if (relay.depth >= policy.maximum_call_depth) {
                                            result.incomplete = true;
                                            if (result.incomplete_reason.empty())
                                                result.incomplete_reason = "call_depth_budget";
                                            continue;
                                        }
                                        const auto outer_callers = incoming_calls_.find(function_key(relay.function));
                                        if (outer_callers == incoming_calls_.end())
                                            continue;
                                        auto caller_context = relay.call_context;
                                        std::vector<std::string> matching_outer_sites;
                                        if (caller_context.empty()) {
                                            matching_outer_sites = outer_callers->second;
                                        } else if (caller_context.back().callee_key ==
                                                   function_key(relay.function)) {
                                            matching_outer_sites.push_back(caller_context.back().call_site);
                                            caller_context.pop_back();
                                        } else {
                                            result.incomplete = true;
                                            if (result.incomplete_reason.empty())
                                                result.incomplete_reason = "call_context_mismatch";
                                            continue;
                                        }
                                        for (const auto& outer_site : matching_outer_sites) {
                                            const auto outer_call = locate_call_locked(outer_site);
                                            if (!outer_call.graph || !outer_call.boundary) {
                                                result.incomplete = true;
                                                continue;
                                            }
                                            const auto [outer_targets, outer_residual, outer_revision] =
                                                target_keys_locked(outer_site, *outer_call.boundary);
                                            static_cast<void>(outer_revision);
                                            if (std::ranges::find(outer_targets, function_key(relay.function)) ==
                                                outer_targets.end())
                                                continue;
                                            if (outer_residual) {
                                                result.incomplete = true;
                                                if (result.incomplete_reason.empty())
                                                    result.incomplete_reason = "residual_return_target";
                                            }
                                            auto outer_guard = combine_guard(
                                                relay.guard, "target(" + function_key(relay.function) + ")");
                                            const auto outer_operation_guard =
                                                outer_call.graph->operation_guards.find(outer_call.boundary->operation);
                                            if (outer_operation_guard == outer_call.graph->operation_guards.end() ||
                                                !outer_operation_guard->second.complete ||
                                                outer_operation_guard->second.expression.starts_with("unknown")) {
                                                outer_guard = "unknown(return_context_guard)";
                                                result.incomplete = true;
                                                if (result.incomplete_reason.empty())
                                                    result.incomplete_reason = "incomplete_return_context_guard";
                                            } else {
                                                outer_guard = combine_guard(
                                                    outer_guard, outer_operation_guard->second.expression);
                                            }
                                            const auto outer_effect = std::ranges::find_if(
                                                outer_call.graph->values, [&](const GlobalDfgValue& candidate) {
                                                    return candidate.kind == GlobalDfgValueKind::call_effect &&
                                                           candidate.call_site == outer_site &&
                                                           candidate.storage == value->storage;
                                                });
                                            auto outer_relays = relay.relays;
                                            outer_relays.push_back(GlobalDfgNodeRef{
                                                outer_call.graph->function, outer_call.graph->graph_version,
                                                outer_call.boundary->operation, true});
                                            if (outer_effect != outer_call.graph->values.end()) {
                                                append_return_route(
                                                    source, outer_relays,
                                                    GlobalDfgNodeRef{outer_call.graph->function,
                                                                     outer_call.graph->graph_version,
                                                                     outer_effect->id, false},
                                                    outer_guard, GlobalDfgProofState::may);
                                                pending.push_back(SliceState{
                                                    outer_call.graph->function, outer_effect->id, false, false, {},
                                                    relay.depth + 1U, caller_context, outer_guard});
                                                continue;
                                            }

                                            // A second transit-only caller is followed only when its complete
                                            // exit-state query confirms the same originating SSA value.
                                            std::set<std::string> outer_active_calls;
                                            const auto outer_exit = resolve_function_exit_locked(
                                                *outer_call.graph, returned_location, policy, outer_active_calls,
                                                relay.depth + 1U);
                                            if (outer_exit.visited_states >
                                                policy.maximum_visited_states -
                                                    std::min(result.visited_states,
                                                             policy.maximum_visited_states)) {
                                                result.visited_states = policy.maximum_visited_states;
                                                result.incomplete = true;
                                                result.incomplete_reason = "visited_state_budget";
                                            } else {
                                                result.visited_states += outer_exit.visited_states;
                                            }
                                            if (outer_exit.has_unresolved_remainder) {
                                                result.incomplete = true;
                                                if (result.incomplete_reason.empty())
                                                    result.incomplete_reason = outer_exit.incomplete_reason.empty()
                                                                                   ? "incomplete_transit_return_exit"
                                                                                   : outer_exit.incomplete_reason;
                                            }
                                            for (const auto& alternative : outer_exit.alternatives) {
                                                const bool carries_source = alternative.value.function &&
                                                                            alternative.value.graph_version &&
                                                                            alternative.value.value_id &&
                                                                            function_key(*alternative.value.function) ==
                                                                                function_key(source.function) &&
                                                                            *alternative.value.graph_version ==
                                                                                source.graph_version &&
                                                                            *alternative.value.value_id == source.id;
                                                if (!carries_source)
                                                    continue;
                                                relay_pending.push_back(PendingReturnRelay{
                                                    outer_call.graph->function, outer_relays,
                                                    combine_guard(outer_guard, alternative.guard),
                                                    caller_context,
                                                    relay.depth + 1U});
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                } else if (value->kind == GlobalDfgValueKind::local_entry && value->storage) {
                    // This virtual state performs caller lookup; it does not add a second semantic node edge.
                    pending.push_back(SliceState{graph.function, 0U, true, false, value->storage, current.call_depth,
                                                 current.call_context, current.guard});
                } else if (value->kind == GlobalDfgValueKind::phi ||
                           value->kind == GlobalDfgValueKind::register_composition) {
                    for (std::size_t ordinal = 0; ordinal < value->inputs.size(); ++ordinal) {
                        auto input_guard = current.guard;
                        if (value->kind == GlobalDfgValueKind::phi &&
                            ordinal < value->phi_incoming_edges.size()) {
                            input_guard = guard_through_edge(graph, current, value->phi_incoming_edges[ordinal]);
                            if (input_guard.starts_with("unknown"))
                                result.incomplete = true;
                        }
                        enqueue(SliceState{graph.function, value->inputs[ordinal], false, false, {},
                                           current.call_depth, current.call_context,
                                           std::move(input_guard)},
                                value->kind == GlobalDfgValueKind::phi ? GlobalDfgEdgeKind::phi_incoming
                                                                       : GlobalDfgEdgeKind::value_def_use,
                                value->kind == GlobalDfgValueKind::phi ? GlobalDfgProofState::may
                                                                       : GlobalDfgProofState::must);
                    }
                } else if (value->kind == GlobalDfgValueKind::operation_output && value->defining_operation) {
                    enqueue(SliceState{graph.function, *value->defining_operation, false, true, {},
                                       current.call_depth, current.call_context, current.guard},
                            GlobalDfgEdgeKind::value_def_use, GlobalDfgProofState::must);
                } else if (value->kind == GlobalDfgValueKind::call_effect && value->storage && value->call_site) {
                    const auto call = locate_call_locked(*value->call_site);
                    if (forward) {
                        // Local value uses were already queued above. A call result flows from the callee to this
                        // caller-side effect, so following it forward back into the callee would reverse causality.
                        if (!call.boundary || !call.graph) {
                            result.incomplete = true;
                            if (result.incomplete_reason.empty())
                                result.incomplete_reason = "missing_call_owner";
                            continue;
                        }
                        const auto [forward_targets, forward_residual, forward_version] =
                            target_keys_locked(*value->call_site, *call.boundary);
                        static_cast<void>(forward_version);
                        bool every_target_rejects_result = !forward_targets.empty() && !forward_residual;
                        for (const auto& target_key : forward_targets) {
                            const auto target = functions_.find(target_key);
                            if (target == functions_.end() || !target->second->calling_convention_profile) {
                                every_target_rejects_result = false;
                                break;
                            }
                            const auto [is_return_register, is_preserved_register] = convention_register_effect(
                                *target->second->calling_convention_profile, *value->storage);
                            if (is_return_register || is_preserved_register) {
                                every_target_rejects_result = false;
                                break;
                            }
                        }
                        if (every_target_rejects_result) {
                            result.incomplete = true;
                            if (result.incomplete_reason.empty())
                                result.incomplete_reason = "storage_is_not_a_return_register";
                        }
                        // A forward slice ends at local consumers; backward slices own callee-result lookup.
                        continue;
                    }
                    const auto [targets, residual, version] =
                        call.boundary ? target_keys_locked(*value->call_site, *call.boundary)
                                      : std::tuple<std::vector<std::string>, bool, std::uint64_t>{{}, true, 0U};
                    static_cast<void>(version);
                    if (targets.empty() || residual)
                        result.incomplete = true;
                    if (current.call_depth >= policy.maximum_call_depth) {
                        result.incomplete = true;
                        result.incomplete_reason = "call_depth_budget";
                        continue;
                    }
                    if (!call.boundary || !call.graph) {
                        result.incomplete = true;
                        continue;
                    }
                    for (const auto& target_key : targets) {
                        const auto target = functions_.find(target_key);
                        if (target == functions_.end()) {
                            result.incomplete = true;
                            continue;
                        }
                        if (target->second->calling_convention_profile &&
                            value->storage->space.name() == "register") {
                            const auto [is_return_register, is_preserved_register] = convention_register_effect(
                                *target->second->calling_convention_profile, *value->storage);
                            if (!is_return_register && !is_preserved_register) {
                                // Do not turn a same-named volatile callee write into a caller result without an ABI slot.
                                result.incomplete = true;
                                if (result.incomplete_reason.empty())
                                    result.incomplete_reason = "storage_is_not_a_return_register";
                                continue;
                            }
                            if (!is_return_register && is_preserved_register) {
                                // Nonvolatile state comes from the caller's pre-call value, not a malformed callee write.
                                const auto remaining_states = policy.maximum_visited_states -
                                    std::min(result.visited_states, policy.maximum_visited_states);
                                if (remaining_states == 0U) {
                                    result.incomplete = true;
                                    result.incomplete_reason = "visited_state_budget";
                                    continue;
                                }
                                auto caller_policy = policy;
                                caller_policy.maximum_visited_states = remaining_states;
                                std::set<std::string> active_calls;
                                const auto caller_state = resolve_local_locked(
                                    *call.graph,
                                    GlobalDfgProgramPoint{call.boundary->operation,
                                                          GlobalDfgPointPosition::before,
                                                          call.graph->graph_version},
                                    GlobalDfgLocation{*value->storage, false, {}}, caller_policy,
                                    active_calls, current.call_depth);
                                if (!caller_state) {
                                    result.incomplete = true;
                                    if (result.incomplete_reason.empty())
                                        result.incomplete_reason = "preserved_input_lookup_failed";
                                    continue;
                                }
                                result.visited_states +=
                                    std::min(caller_state->visited_states, remaining_states);
                                for (const auto& alternative : caller_state->alternatives) {
                                    if (!alternative.value.function || !alternative.value.value_id ||
                                        alternative.value.kind == GlobalDfgValueKind::unknown) {
                                        result.incomplete = true;
                                        if (result.incomplete_reason.empty())
                                            result.incomplete_reason = "preserved_input_lookup_incomplete";
                                        continue;
                                    }
                                    auto return_guard = combine_guard(current.guard,
                                                                      "target(" + target_key + ")");
                                    return_guard = combine_guard(return_guard, alternative.guard);
                                    enqueue(SliceState{*alternative.value.function,
                                                       *alternative.value.value_id, false, false, {},
                                                       current.call_depth, current.call_context,
                                                       std::move(return_guard)},
                                            GlobalDfgEdgeKind::call_effect, alternative.certainty);
                                }
                                result.incomplete = result.incomplete || caller_state->has_unresolved_remainder;
                                if (result.incomplete_reason.empty() &&
                                    !caller_state->incomplete_reason.empty())
                                    result.incomplete_reason = caller_state->incomplete_reason;
                                continue;
                            }
                        }
                        const auto reachable_blocks = reachable_block_ids(*target->second);
                        bool found_exit = false;
                        for (const auto& block : target->second->blocks) {
                            if (!reachable_blocks.contains(block.id) || !block.successors.empty())
                                continue;
                            found_exit = true;
                            if (block.operations.empty()) {
                                result.incomplete = true;
                                continue;
                            }
                            const auto last_operation = block.operations.back();
                            std::set<std::string> active_calls;
                            auto exit_state = resolve_local_locked(
                                *target->second, GlobalDfgProgramPoint{last_operation, GlobalDfgPointPosition::after},
                                GlobalDfgLocation{*value->storage, false, {}}, policy, active_calls,
                                current.call_depth + 1U);
                            if (!exit_state) {
                                result.incomplete = true;
                                continue;
                            }
                            const auto context = enter_call(current, *value->call_site, target_key);
                            for (const auto& alternative : exit_state->alternatives) {
                                result.alternatives.push_back(alternative);
                                // Preserve both the caller's selected callee and any nested target guards returned
                                // while resolving that callee's exit state.
                                auto return_guard = combine_guard(current.guard, "target(" + target_key + ")");
                                return_guard = combine_guard(return_guard, alternative.guard);
                                if (alternative.value.function &&
                                    function_key(*alternative.value.function) == target_key &&
                                    alternative.value.value_id) {
                                    enqueue(SliceState{target->second->function,
                                                       *alternative.value.value_id, false, false, {},
                                                       current.call_depth + 1U, context, return_guard},
                                            GlobalDfgEdgeKind::call_effect, alternative.certainty);
                                } else if (alternative.value.function &&
                                           alternative.value.kind == GlobalDfgValueKind::local_entry) {
                                    // A transit-only exit still returns its entry state; keep the call frame so the
                                    // next implicit-entry expansion unwinds only this exact caller site. If the
                                    // target has no persistent entry SSA node, anchor its virtual state at this CALL
                                    // so the returned value remains connected to the caller-visible traversal.
                                    SliceState transit_entry{target->second->function, 0U, true, false,
                                                             value->storage, current.call_depth + 1U, context,
                                                             return_guard};
                                    transit_entry.linkage_anchor = GlobalDfgNodeRef{
                                        graph.function, graph.graph_version, call.boundary->operation, true};
                                    enqueue(std::move(transit_entry),
                                            GlobalDfgEdgeKind::call_effect, alternative.certainty);
                                } else if (alternative.value.function && alternative.value.graph_version &&
                                           alternative.value.value_id &&
                                           alternative.value.kind != GlobalDfgValueKind::unknown) {
                                    auto relays = call_boundary_relays(alternative.provenance);
                                    const auto call_operation = std::ranges::find(
                                        graph.operations, value->defining_operation.value_or(0U),
                                        &GlobalDfgOperation::id);
                                    if (value->defining_operation && call_operation != graph.operations.end() &&
                                        std::ranges::any_of(graph.call_boundaries, [&](const auto& boundary) {
                                            return boundary.operation == call_operation->id;
                                        }))
                                        relays.push_back(GlobalDfgNodeRef{
                                            graph.function, graph.graph_version, call_operation->id, true});
                                    if (relays.empty()) {
                                        result.incomplete = true;
                                        if (result.incomplete_reason.empty())
                                            result.incomplete_reason = "missing_transitive_return_provenance";
                                        continue;
                                    }

                                    // A callee may return a nested call's value without creating any local RAX SSA
                                    // node. Keep its CALL operation as the explicit relay instead of inventing a
                                    // COPY or attributing the source to the callee's uncertain entry register.
                                    const GlobalDfgNodeRef source{
                                        *alternative.value.function, *alternative.value.graph_version,
                                        *alternative.value.value_id, false};
                                    const GlobalDfgNodeRef dependent{
                                        graph.function, graph.graph_version, current.node, false};
                                    append_return_route(source, relays, dependent, return_guard,
                                                        alternative.certainty);

                                    auto source_context = context;
                                    auto context_state = current;
                                    context_state.call_context = source_context;
                                    // The current call frame already covers the outermost call effect; only nested
                                    // relay calls need to be appended before the source value is expanded.
                                    for (std::size_t relay_index = relays.size(); relay_index > 0U; --relay_index) {
                                        const auto& relay = relays[relay_index - 1U];
                                        const auto relay_owner = functions_.find(function_key(relay.function));
                                        if (relay_owner == functions_.end())
                                            continue;
                                        const auto relay_call = std::ranges::find(
                                            relay_owner->second->call_boundaries, relay.id,
                                            &GlobalDfgCallBoundary::operation);
                                        if (relay_call == relay_owner->second->call_boundaries.end() ||
                                            relay_call->id == *value->call_site)
                                            continue;
                                        const auto callee_key = relay_index > 1U
                                                                    ? function_key(relays[relay_index - 2U].function)
                                                                    : function_key(*alternative.value.function);
                                        context_state.call_context = source_context;
                                        source_context = enter_call(context_state, relay_call->id, callee_key);
                                        context_state.call_context = source_context;
                                    }
                                    pending.push_back(SliceState{
                                        *alternative.value.function, *alternative.value.value_id, false, false, {},
                                        current.call_depth + relays.size(), std::move(source_context), return_guard});
                                } else {
                                    result.incomplete = true;
                                }
                            }
                            result.incomplete = result.incomplete || exit_state->has_unresolved_remainder;
                        }
                        result.incomplete = result.incomplete || !found_exit;
                    }
                }
            }
            if (current.is_operation && forward) {
                const auto operation = find_operation(graph, current.node);
                if (operation != graph.operations.end()) {
                    const auto call = std::ranges::find(graph.call_boundaries, operation->id,
                                                        &GlobalDfgCallBoundary::operation);
                    if (call != graph.call_boundaries.end()) {
                        const auto [targets, residual, version] = target_keys_locked(call->id, *call);
                        static_cast<void>(version);
                        if (targets.empty() || residual)
                            result.incomplete = true;
                        auto call_guard = current.guard;
                        const auto guard = graph.operation_guards.find(call->operation);
                        if (guard == graph.operation_guards.end() || !guard->second.complete ||
                            guard->second.expression.starts_with("unknown")) {
                            call_guard = "unknown(call_context_guard)";
                            result.incomplete = true;
                        } else {
                            call_guard = combine_guard(current.guard, guard->second.expression);
                        }
                        for (const auto& target_key : targets) {
                            const auto target = functions_.find(target_key);
                            if (target == functions_.end()) {
                                result.incomplete = true;
                                continue;
                            }
                            // A relay call carries one requested entry slice; ordinary call-operation visits keep
                            // the previous behavior of following every locally consumed target input.
                            std::vector<StorageLocation> candidate_reads;
                            for (const auto& read : target->second->local_input_reads) {
                                if (std::ranges::find(candidate_reads, read.storage) == candidate_reads.end())
                                    candidate_reads.push_back(read.storage);
                            }
                            if (current.storage &&
                                std::ranges::find(candidate_reads, *current.storage) == candidate_reads.end())
                                candidate_reads.push_back(*current.storage);
                            for (const auto& read_storage : candidate_reads) {
                                const bool transit_candidate = current.storage == read_storage;
                                if (transit_candidate) {
                                    auto summary_policy = policy;
                                    summary_policy.maximum_visited_states =
                                        policy.maximum_visited_states -
                                        std::min(result.visited_states, policy.maximum_visited_states);
                                    const auto summary = effective_input_locked(target->second->function,
                                                                                read_storage, summary_policy);
                                    const auto remaining_states = policy.maximum_visited_states -
                                        std::min(result.visited_states, policy.maximum_visited_states);
                                    if (summary.visited_states > remaining_states) {
                                        result.visited_states = policy.maximum_visited_states;
                                        result.incomplete = true;
                                        result.incomplete_reason = "visited_state_budget";
                                        continue;
                                    }
                                    result.visited_states += summary.visited_states;
                                    if (summary.state == GlobalDfgProofState::proven_no)
                                        continue;
                                    if (summary.state == GlobalDfgProofState::unknown) {
                                        result.incomplete = true;
                                        if (result.incomplete_reason.empty())
                                            result.incomplete_reason = summary.incomplete_reason;
                                    }
                                }
                                const auto entry = std::ranges::find_if(target->second->values, [&](const auto& item) {
                                    return item.kind == GlobalDfgValueKind::local_entry &&
                                           item.storage == read_storage;
                                });
                                if (entry != target->second->values.end())
                                    enqueue(SliceState{target->second->function, entry->id, false, false, {},
                                                       current.call_depth + 1U,
                                                       enter_call(current, call->id, target_key),
                                                       call_guard},
                                            GlobalDfgEdgeKind::call_argument_binding,
                                            GlobalDfgProofState::may);
                                else if (transit_candidate) {
                                    SliceState transit_entry{target->second->function, 0U, true, false,
                                                             read_storage, current.call_depth + 1U,
                                                             enter_call(current, call->id, target_key),
                                                             call_guard};
                                    transit_entry.linkage_anchor = GlobalDfgNodeRef{
                                        graph.function, graph.graph_version, operation->id, true};
                                    enqueue(std::move(transit_entry),
                                            GlobalDfgEdgeKind::call_argument_binding,
                                            GlobalDfgProofState::may);
                                }
                                else
                                    result.incomplete = true;
                            }
                        }
                    }
                }
            }
        }
        // Keep the public slice contract actionable even when a local fallback only knows that a dependency edge
        // was omitted; callers must never receive an incomplete result with a blank explanation.
        if (result.incomplete && result.incomplete_reason.empty())
            result.incomplete_reason = "unmodeled_dependency_relation";
        std::ranges::sort(result.nodes, [](const auto& left, const auto& right) {
            if (function_key(left.function) != function_key(right.function))
                return function_key(left.function) < function_key(right.function);
            if (left.is_operation != right.is_operation)
                return left.is_operation < right.is_operation;
            return left.id < right.id;
        });
        result.nodes.erase(std::unique(result.nodes.begin(), result.nodes.end(), [](const auto& left, const auto& right) {
                               return function_key(left.function) == function_key(right.function) &&
                                      left.graph_version == right.graph_version && left.id == right.id &&
                                      left.is_operation == right.is_operation;
                           }),
                           result.nodes.end());
        const auto node_less = [](const GlobalDfgNodeRef& left, const GlobalDfgNodeRef& right) {
            if (function_key(left.function) != function_key(right.function))
                return function_key(left.function) < function_key(right.function);
            if (left.graph_version != right.graph_version)
                return left.graph_version < right.graph_version;
            if (left.is_operation != right.is_operation)
                return left.is_operation < right.is_operation;
            return left.id < right.id;
        };
        std::ranges::sort(result.edges, [&](const GlobalDfgSliceEdge& left, const GlobalDfgSliceEdge& right) {
            if (node_less(left.dependency, right.dependency))
                return true;
            if (node_less(right.dependency, left.dependency))
                return false;
            if (node_less(left.dependent, right.dependent))
                return true;
            if (node_less(right.dependent, left.dependent))
                return false;
            if (left.kind != right.kind)
                return left.kind < right.kind;
            if (left.guard != right.guard)
                return left.guard < right.guard;
            if (left.certainty != right.certainty)
                return left.certainty < right.certainty;
            return left.call_chain < right.call_chain;
        });
        result.edges.erase(std::unique(result.edges.begin(), result.edges.end(), [](const auto& left, const auto& right) {
                               return function_key(left.dependency.function) ==
                                          function_key(right.dependency.function) &&
                                      left.dependency.graph_version == right.dependency.graph_version &&
                                      left.dependency.id == right.dependency.id &&
                                      left.dependency.is_operation == right.dependency.is_operation &&
                                      function_key(left.dependent.function) == function_key(right.dependent.function) &&
                                      left.dependent.graph_version == right.dependent.graph_version &&
                                      left.dependent.id == right.dependent.id &&
                                      left.dependent.is_operation == right.dependent.is_operation &&
                                      left.kind == right.kind && left.guard == right.guard &&
                                      left.certainty == right.certainty && left.call_chain == right.call_chain;
                           }),
                           result.edges.end());
        apply_unknown_remainder_policy(result, policy);
        return result;
    }

    /// Serializes multi-step publication and replacement operations before they acquire the graph-state lock.
    /// This keeps staged persistence reloads and ordinary mutations from publishing over one another.
    mutable std::mutex publication_mutex_;
    /// Immutable service defaults except during an atomic portable-snapshot replacement under mutex_.
    GlobalDfgServiceOptions options_;
    /// Lock protecting graph publication, target snapshots, and all cross-function indexes.
    mutable std::shared_mutex mutex_;
    /// Immutable function graphs indexed by canonical function identity.
    std::map<std::string, std::shared_ptr<const GlobalDfgLocalGraph>> functions_;
    /// Original inputs retained so snapshots can rebuild graphs without serializing derived IDs or pointers.
    std::map<std::string, GlobalDfgFunctionInput> source_inputs_;
    /// Call-specific candidate sets whose revisions are independent from local graph IDs.
    std::unordered_map<std::string, CallTargetSet> target_sets_;
    /// Function identities grouped by exact entry address for direct-target resolution.
    std::unordered_map<std::string, std::vector<std::string>> functions_by_entry_;
    /// Call-site identities mapped to their owning function graph key.
    std::unordered_map<std::string, std::string> call_site_owners_;
    /// Callee function keys mapped to only their indexed incoming call-site IDs.
    std::unordered_map<std::string, std::vector<std::string>> incoming_calls_;
    /// Current target keys per call site, used to apply one-row reverse-index deltas.
    std::unordered_map<std::string, std::vector<std::string>> incoming_targets_by_site_;
    /// Absolute constant-address memory accesses, grouped by P-code memory space and interval-sorted for range lookup.
    std::unordered_map<std::string, std::vector<GlobalMemoryAccessIndexEntry>> global_memory_accesses_by_space_;
    /// Serializes a fixed-size point-resolution cache independently of immutable graph reads.
    mutable std::mutex resolution_cache_mutex_;
    /// Completed point resolutions keyed by graph, target snapshot, query arguments, and policy.
    mutable std::unordered_map<std::string, GlobalDfgResolutionResult> resolution_cache_;
    /// FIFO eviction order bounds cached result memory under varied client queries.
    mutable std::deque<std::string> resolution_cache_order_;
    /// Serializes access to completed call-graph storage-preservation summaries.
    mutable std::mutex target_preservation_cache_mutex_;
    /// Bounded facts keyed by exact storage and the reachable graph/target revision closure.
    mutable std::unordered_map<std::string, bool> target_preservation_cache_;
    /// FIFO eviction order for preservation facts whose dependency signatures are no longer queried.
    mutable std::deque<std::string> target_preservation_cache_order_;
    /// Process-local monotonically increasing graph revision allocator.
    std::atomic<std::uint64_t> next_graph_version_{1U};
    /// Monotonic target-set revision source independent from graph revisions.
    std::uint64_t next_target_revision_{};
    /// Monotonic coherent target snapshot revision used in query cache keys and result contracts.
    std::uint64_t target_snapshot_version_{};
};

} // namespace recode::services::global_dfg::detail

namespace recode::services::global_dfg::detail {

/// Computes transparent value-flow paths while preserving the original graph as the sole operation inventory.
/// @param origin Persistent SSA value and optional selected bit intervals.
/// @param policy Shared budgets and switches for address, selector, and control dependencies.
/// @param forward True to follow consumers; false to follow value origins.
/// @return Range-labelled transitions, bounded traversal states, and any inherited slice frontier.
GlobalDfgValueFlowResult GlobalDataFlowService::value_flow_locked(GlobalDfgValueFlowOrigin origin,
                                                                  const GlobalDfgValueFlowPolicy& policy,
                                                                  bool forward) const {
    struct Mapping final {
        /// Source interval in the canonical input-to-output direction; empty for a generated constant.
        GlobalDfgBitRange source;
        /// Destination interval in the canonical input-to-output direction.
        GlobalDfgBitRange destination;
        /// Semantic transform applied to these intervals.
        GlobalDfgValueFlowSemantics semantics{GlobalDfgValueFlowSemantics::unresolved_dependency};
        /// Soundness of the interval relation, independent from path certainty.
        GlobalDfgValueFlowPrecision precision{GlobalDfgValueFlowPrecision::unresolved};
        /// Human-readable explanation retained for report edges.
        std::string detail;
        /// Constant bit repeated throughout destination when semantics is constant_fill.
        std::optional<bool> constant_bit_value;
    };
    struct KnownBits final {
        std::uint32_t width{};
        std::uint64_t zero{};
        std::uint64_t one{};
    };
    struct State final {
        GlobalDfgNodeRef value;
        std::vector<GlobalDfgBitRange> ranges;
        std::string guard{"true"};
        GlobalDfgProofState certainty{GlobalDfgProofState::must};
        std::vector<GlobalDfgCallSiteId> call_chain;
    };

    GlobalDfgValueFlowResult result;
    result.target_snapshot_version = target_snapshot_version_;
    const auto root = functions_.find(function_key(origin.function));
    if (root == functions_.end()) {
        result.incomplete = true;
        result.incomplete_reason = "missing_function_graph";
        return result;
    }
    if ((origin.graph_version && *origin.graph_version != root->second->graph_version) ||
        (policy.query.expected_graph_version && *policy.query.expected_graph_version != root->second->graph_version)) {
        result.incomplete = true;
        result.incomplete_reason = "stale_graph_reference";
        return result;
    }
    if (policy.query.expected_target_snapshot_version &&
        *policy.query.expected_target_snapshot_version != result.target_snapshot_version) {
        result.incomplete = true;
        result.incomplete_reason = "stale_target_snapshot";
        return result;
    }
    const auto root_value = find_value(*root->second, origin.value);
    if (root_value == root->second->values.end()) {
        result.incomplete = true;
        result.incomplete_reason = "missing_value";
        return result;
    }
    const auto checked_width = [](const std::optional<StorageLocation>& storage) -> std::optional<std::uint32_t> {
        if (!storage || storage->size == 0U ||
            static_cast<std::uint64_t>(storage->size) * 8U > std::numeric_limits<std::uint32_t>::max())
            return std::nullopt;
        return static_cast<std::uint32_t>(storage->size * 8U);
    };
    const auto root_width = checked_width(root_value->storage);
    if (!root_width) {
        result.incomplete = true;
        result.incomplete_reason = "value_has_no_supported_bit_width";
        return result;
    }
    if (origin.ranges.empty())
        origin.ranges.push_back(GlobalDfgBitRange{0U, *root_width});
    std::ranges::sort(origin.ranges, [](const auto& left, const auto& right) {
        return left.begin_bit < right.begin_bit ||
               (left.begin_bit == right.begin_bit && left.end_bit < right.end_bit);
    });
    std::vector<GlobalDfgBitRange> initial_ranges;
    for (const auto& range : origin.ranges) {
        if (range.begin_bit >= range.end_bit || range.end_bit > *root_width) {
            result.incomplete = true;
            result.incomplete_reason = "invalid_bit_range";
            return result;
        }
        if (!initial_ranges.empty() && range.begin_bit <= initial_ranges.back().end_bit)
            initial_ranges.back().end_bit = std::max(initial_ranges.back().end_bit, range.end_bit);
        else
            initial_ranges.push_back(range);
    }

    // The existing dependency slice supplies matched call frames, CFG guards, and conservative boundary reasons.
    const auto raw_slice = slice_locked(
        GlobalDfgSliceOrigin{origin.function, origin.value, false, root->second->graph_version}, policy.query, forward);
    // Slice completeness is coarser than the selected bit ranges. Defer a callerless-entry warning until the
    // range-aware worklist actually reaches that input; masked-out parameters must not make an unrelated route partial.
    result.incomplete = raw_slice.incomplete && raw_slice.incomplete_reason != "no_caller_for_implicit_entry";
    if (result.incomplete)
        result.incomplete_reason = raw_slice.incomplete_reason;
    result.target_snapshot_version = raw_slice.target_snapshot_version;

    /// Evaluates constant/known bits only through transformations whose bit behavior is locally explicit.
    /// @param graph Immutable owner of the recursively inspected SSA values and operations.
    /// @param value_id Value whose known-zero/known-one facts are requested.
    /// @param active Recursion guard for malformed cycles and loop-carried PHIs.
    /// @return Exact known masks for values at most 64 bits wide; unsupported portions stay unknown.
    std::function<KnownBits(const GlobalDfgLocalGraph&, GlobalDfgId, std::set<GlobalDfgId>&)> known_bits;
    std::map<std::string, KnownBits> known_bits_cache;
    known_bits = [&](const GlobalDfgLocalGraph& graph, GlobalDfgId value_id,
                     std::set<GlobalDfgId>& active) -> KnownBits {
        const auto cache_key = function_key(graph.function) + "/" + std::to_string(graph.graph_version) + "/" +
                               std::to_string(value_id);
        if (const auto cached = known_bits_cache.find(cache_key); cached != known_bits_cache.end())
            return cached->second;
        const auto value = find_value(graph, value_id);
        const auto width = value == graph.values.end() ? std::nullopt : checked_width(value->storage);
        if (!width || *width > 64U) {
            known_bits_cache.emplace(cache_key, KnownBits{});
            return {};
        }
        if (!active.insert(value_id).second)
            return {};
        const auto mask = *width == 64U ? std::numeric_limits<std::uint64_t>::max()
                                        : ((std::uint64_t{1U} << *width) - 1U);
        KnownBits facts{*width, 0U, 0U};
        if (value->kind == GlobalDfgValueKind::constant && value->constant_value) {
            facts.one = *value->constant_value & mask;
            facts.zero = (~*value->constant_value) & mask;
        } else if (value->kind == GlobalDfgValueKind::operation_output && value->defining_operation) {
            const auto operation = find_operation(graph, *value->defining_operation);
            if (operation != graph.operations.end() && !operation->inputs.empty()) {
                const auto input_facts = [&](std::size_t ordinal) {
                    return ordinal < operation->inputs.size()
                               ? known_bits(graph, operation->inputs[ordinal], active)
                               : KnownBits{};
                };
                if (operation->low_pcode.opcode == PcodeOpcode::copy ||
                    operation->low_pcode.opcode == PcodeOpcode::cast) {
                    facts = input_facts(0U);
                    facts.width = *width;
                    facts.zero &= mask;
                    facts.one &= mask;
                } else if (operation->low_pcode.opcode == PcodeOpcode::int_negate) {
                    // INT_NEGATE is bitwise NOT in P-code; carrying exact facts here lets later masks prune bits
                    // without confusing it with arithmetic INT_2COMP.
                    const auto input = input_facts(0U);
                    facts.zero = input.one & mask;
                    facts.one = input.zero & mask;
                } else if (operation->low_pcode.opcode == PcodeOpcode::int_zext &&
                           !operation->low_pcode.inputs.empty()) {
                    const auto input = input_facts(0U);
                    const auto input_width = checked_width(
                        std::optional<StorageLocation>{operation->low_pcode.inputs.front()});
                    if (input_width) {
                        const auto input_mask = *input_width >= 64U
                                                    ? std::numeric_limits<std::uint64_t>::max()
                                                    : ((std::uint64_t{1U} << *input_width) - 1U);
                        facts.zero = (input.zero | (mask & ~input_mask)) & mask;
                    }
                    facts.one = input.one & mask;
                } else if (operation->low_pcode.opcode == PcodeOpcode::int_and ||
                           operation->low_pcode.opcode == PcodeOpcode::int_or ||
                           operation->low_pcode.opcode == PcodeOpcode::int_xor) {
                    const auto left = input_facts(0U);
                    const auto right = input_facts(1U);
                    if (left.width == *width && right.width == *width) {
                        if (operation->low_pcode.opcode == PcodeOpcode::int_and) {
                            facts.zero = (left.zero | right.zero) & mask;
                            facts.one = left.one & right.one;
                        } else if (operation->low_pcode.opcode == PcodeOpcode::int_or) {
                            facts.zero = left.zero & right.zero;
                            facts.one = (left.one | right.one) & mask;
                        } else {
                            facts.zero = ((left.zero & right.zero) | (left.one & right.one)) & mask;
                            facts.one = ((left.one & right.zero) | (left.zero & right.one)) & mask;
                        }
                    }
                } else if ((operation->low_pcode.opcode == PcodeOpcode::int_left ||
                            operation->low_pcode.opcode == PcodeOpcode::int_right) &&
                           operation->inputs.size() >= 2U) {
                    const auto input = input_facts(0U);
                    const auto shift_value = find_value(graph, operation->inputs[1]);
                    if (shift_value != graph.values.end() && shift_value->constant_value && input.width != 0U) {
                        const auto amount = *shift_value->constant_value;
                        if (amount >= input.width) {
                            facts.zero = mask;
                        } else {
                            const auto shift = static_cast<unsigned>(amount);
                            if (operation->low_pcode.opcode == PcodeOpcode::int_left) {
                                const auto low_fill = shift == 0U ? 0U : ((std::uint64_t{1U} << shift) - 1U);
                                facts.zero = ((input.zero << shift) | low_fill) & mask;
                                facts.one = (input.one << shift) & mask;
                            } else {
                                const auto top_fill = shift == 0U
                                                          ? 0U
                                                          : (mask & ~((std::uint64_t{1U} << (*width - shift)) - 1U));
                                facts.zero = (input.zero >> shift) | top_fill;
                                facts.one = input.one >> shift;
                            }
                        }
                    }
                }
            }
        }
        active.erase(value_id);
        known_bits_cache.emplace(cache_key, facts);
        return facts;
    };

    /// Returns whether one selected interval contains an individual bit coordinate.
    /// @param ranges Normalized intervals for a value.
    /// @param bit Candidate bit index.
    /// @return True when the bit is selected.
    const auto selected_bit = [](const std::vector<GlobalDfgBitRange>& ranges, std::uint32_t bit) {
        return std::ranges::any_of(ranges, [bit](const auto& range) {
            return range.begin_bit <= bit && bit < range.end_bit;
        });
    };
    /// Clips one exact linear mapping to selected source bits or selected destination bits.
    /// @param selected Current ranges interpreted according to is_forward.
    /// @param source_start First bit in the full source mapping.
    /// @param destination_start First bit in the full destination mapping.
    /// @param length Mapping width before clipping.
    /// @param semantics Content transform carried by the mapping.
    /// @param detail Human-readable explanation of the operation semantics.
    /// @param is_forward True maps selected input bits to outputs; false maps output bits back to inputs.
    /// @return Clipped intervals in source-to-destination orientation.
    const auto linear_mappings = [](const std::vector<GlobalDfgBitRange>& selected,
                                    std::uint32_t source_start, std::uint32_t destination_start,
                                    std::uint32_t length, GlobalDfgValueFlowSemantics semantics,
                                    std::string detail, bool is_forward) {
        std::vector<Mapping> output;
        const auto selected_start = is_forward ? source_start : destination_start;
        const auto mapped_end = static_cast<std::uint32_t>(std::min<std::uint64_t>(
            static_cast<std::uint64_t>(selected_start) + length,
            std::numeric_limits<std::uint32_t>::max()));
        for (const auto& range : selected) {
            const auto begin = std::max(range.begin_bit, selected_start);
            const auto end = std::min(range.end_bit, mapped_end);
            if (begin >= end)
                continue;
            const auto delta = begin - selected_start;
            const auto target_start = (is_forward ? destination_start : source_start) + delta;
            const GlobalDfgBitRange target{target_start, target_start + (end - begin)};
            const bool exact = semantics == GlobalDfgValueFlowSemantics::exact_identity ||
                               semantics == GlobalDfgValueFlowSemantics::extraction_or_composition ||
                               semantics == GlobalDfgValueFlowSemantics::inversion;
            output.push_back(Mapping{is_forward ? GlobalDfgBitRange{begin, end} : target,
                                     is_forward ? target : GlobalDfgBitRange{begin, end}, semantics,
                                     exact ? GlobalDfgValueFlowPrecision::exact_mapping
                                           : GlobalDfgValueFlowPrecision::conservative_support,
                                     detail});
        }
        return output;
    };
    /// Assigns non-payload P-code operands their explicit query role.
    /// @param opcode Operation owning the operand.
    /// @param ordinal Zero-based Low P-code input position.
    /// @return Address, selector, control, or ordinary payload role for this operand.
    const auto operation_role = [](PcodeOpcode opcode, std::size_t ordinal) {
        if ((opcode == PcodeOpcode::load || opcode == PcodeOpcode::store) && ordinal == 1U)
            return GlobalDfgValueFlowRole::address;
        if (opcode == PcodeOpcode::cbranch || opcode == PcodeOpcode::branch_ind)
            return GlobalDfgValueFlowRole::control;
        if ((opcode == PcodeOpcode::int_left || opcode == PcodeOpcode::int_right ||
             opcode == PcodeOpcode::int_sright || opcode == PcodeOpcode::subpiece) && ordinal == 1U)
            return GlobalDfgValueFlowRole::selector;
        return GlobalDfgValueFlowRole::payload;
    };

    /// Maps one operation operand to or from its result using conservative, opcode-specific range rules.
    /// @param graph Immutable owner of operation operands and constants.
    /// @param operation Low P-code operation whose transfer is being followed.
    /// @param ordinal Operand position whose influence is queried.
    /// @param selected Input ranges in forward mode or result ranges in backward mode.
    /// @param is_forward Select image versus preimage of the same semantic rule.
    /// @return Zero or more clipped semantic mappings; unsupported operations are explicitly unresolved.
    const auto map_operation = [&](const GlobalDfgLocalGraph& graph, const GlobalDfgOperation& operation,
                                   std::size_t ordinal, const std::vector<GlobalDfgBitRange>& selected,
                                   bool is_forward) {
        std::vector<Mapping> mappings;
        if (ordinal >= operation.inputs.size() || ordinal >= operation.low_pcode.inputs.size())
            return mappings;
        const auto output_width = checked_width(operation.low_pcode.output);
        const auto input_width = checked_width(std::optional<StorageLocation>{operation.low_pcode.inputs[ordinal]});
        if (!output_width || !input_width)
            return mappings;
        const auto opcode = operation.low_pcode.opcode;
        const auto role = operation_role(opcode, ordinal);
        if ((role == GlobalDfgValueFlowRole::address && !policy.include_address_dependencies) ||
            (role == GlobalDfgValueFlowRole::selector && !policy.include_selector_dependencies) ||
            (role == GlobalDfgValueFlowRole::control && !policy.include_control_dependencies))
            return mappings;

        if (opcode == PcodeOpcode::copy || opcode == PcodeOpcode::cast) {
            return linear_mappings(selected, 0U, 0U, std::min(*input_width, *output_width),
                                   opcode == PcodeOpcode::copy ? GlobalDfgValueFlowSemantics::exact_identity
                                                              : GlobalDfgValueFlowSemantics::extraction_or_composition,
                                   std::string{recode::core::pcode_opcode_name(opcode)}, is_forward);
        }
        if (opcode == PcodeOpcode::subpiece && ordinal == 0U && operation.low_pcode.inputs.size() > 1U &&
            operation.low_pcode.inputs[1].space.name() == "const") {
            const auto offset = operation.low_pcode.inputs[1].offset;
            if (offset <= std::numeric_limits<std::uint32_t>::max() / 8U) {
                const auto start = static_cast<std::uint32_t>(offset * 8U);
                if (start < *input_width)
                    return linear_mappings(selected, start, 0U,
                                           std::min(*output_width, *input_width - start),
                                           GlobalDfgValueFlowSemantics::extraction_or_composition,
                                           "SUBPIECE selects byte offset 0x" + std::format("{:x}", offset),
                                           is_forward);
            }
            return mappings;
        }
        if (opcode == PcodeOpcode::subpiece && ordinal == 1U) {
            for (const auto& range : selected)
                mappings.push_back(Mapping{is_forward ? GlobalDfgBitRange{range.begin_bit,
                                                                          std::min(range.end_bit, *input_width)}
                                                       : GlobalDfgBitRange{0U, *input_width},
                                           is_forward ? GlobalDfgBitRange{0U, *output_width} : range,
                                           GlobalDfgValueFlowSemantics::computed_dependency,
                                           GlobalDfgValueFlowPrecision::conservative_support,
                                           "SUBPIECE byte selector chooses the extracted source range"});
            return mappings;
        }
        if (opcode == PcodeOpcode::piece && operation.low_pcode.inputs.size() > 1U) {
            const auto low_width = static_cast<std::uint32_t>(operation.low_pcode.inputs[1].size * 8U);
            if (ordinal == 1U)
                return linear_mappings(selected, 0U, 0U, std::min(*input_width, low_width),
                                       GlobalDfgValueFlowSemantics::extraction_or_composition,
                                       "PIECE places the low operand", is_forward);
            if (ordinal == 0U)
                return linear_mappings(selected, 0U, low_width,
                                       std::min(*input_width, *output_width - std::min(*output_width, low_width)),
                                       GlobalDfgValueFlowSemantics::extraction_or_composition,
                                       "PIECE places the high operand", is_forward);
            return mappings;
        }
        if ((opcode == PcodeOpcode::int_zext || opcode == PcodeOpcode::int_sext) && ordinal == 0U) {
            mappings = linear_mappings(selected, 0U, 0U, std::min(*input_width, *output_width),
                                       GlobalDfgValueFlowSemantics::exact_identity,
                                       std::string{recode::core::pcode_opcode_name(opcode)} + " preserves low bits",
                                       is_forward);
            if (*output_width <= *input_width)
                return mappings;
            if (opcode == PcodeOpcode::int_zext) {
                if (!is_forward) {
                    for (const auto& range : selected) {
                        const auto begin = std::max(range.begin_bit, *input_width);
                        if (begin < range.end_bit)
                            mappings.push_back(Mapping{{0U, 0U}, {begin, range.end_bit},
                                                       GlobalDfgValueFlowSemantics::constant_fill,
                                                       GlobalDfgValueFlowPrecision::exact_mapping,
                                                       "INT_ZEXT fills selected high bits with zero", false});
                    }
                }
            } else if (is_forward) {
                if (selected_bit(selected, *input_width - 1U))
                    mappings.push_back(Mapping{{*input_width - 1U, *input_width},
                                               {*input_width, *output_width},
                                               GlobalDfgValueFlowSemantics::sign_replication,
                                               GlobalDfgValueFlowPrecision::conservative_support,
                                               "INT_SEXT replicates the source sign bit"});
            } else {
                for (const auto& range : selected) {
                    const auto begin = std::max(range.begin_bit, *input_width);
                    if (begin < range.end_bit)
                        mappings.push_back(Mapping{{*input_width - 1U, *input_width}, {begin, range.end_bit},
                                                   GlobalDfgValueFlowSemantics::sign_replication,
                                                   GlobalDfgValueFlowPrecision::conservative_support,
                                                   "INT_SEXT high bits depend on the source sign bit"});
                }
            }
            return mappings;
        }
        if (opcode == PcodeOpcode::int_and || opcode == PcodeOpcode::int_or || opcode == PcodeOpcode::int_xor) {
            if (*input_width > 4096U || *output_width > 4096U || operation.inputs.size() < 2U)
                return mappings;
            if (!is_forward && ordinal == 0U && operation.output) {
                // Backward queries need an explicit source-free edge for output bits proven constant by the bitwise
                // operation. Emitting it once per operation keeps masks visible without making a masked-out data
                // operand appear to contribute those bits.
                std::set<GlobalDfgId> output_active;
                const auto output_facts = known_bits(graph, *operation.output, output_active);
                const auto output_fact_width = std::min(output_facts.width, 64U);
                std::optional<Mapping> constant_run;
                const auto flush_constant_run = [&]() {
                    if (constant_run) {
                        mappings.push_back(std::move(*constant_run));
                        constant_run.reset();
                    }
                };
                for (std::uint32_t bit = 0U; bit < output_fact_width; ++bit) {
                    if (!selected_bit(selected, bit)) {
                        flush_constant_run();
                        continue;
                    }
                    const auto bit_mask = std::uint64_t{1U} << bit;
                    const bool known_zero = (output_facts.zero & bit_mask) != 0U;
                    const bool known_one = (output_facts.one & bit_mask) != 0U;
                    if (!known_zero && !known_one) {
                        flush_constant_run();
                        continue;
                    }
                    const bool fill_value = known_one;
                    if (constant_run && constant_run->constant_bit_value == fill_value &&
                        constant_run->destination.end_bit == bit) {
                        ++constant_run->destination.end_bit;
                    } else {
                        flush_constant_run();
                        constant_run = Mapping{{0U, 0U}, {bit, bit + 1U},
                                               GlobalDfgValueFlowSemantics::constant_fill,
                                               GlobalDfgValueFlowPrecision::exact_mapping,
                                               std::string{recode::core::pcode_opcode_name(opcode)} +
                                                   (fill_value ? " produces a known one bit"
                                                               : " produces a known zero bit"),
                                               fill_value};
                    }
                }
                flush_constant_run();
            }
            const auto other_ordinal = ordinal == 0U ? 1U : 0U;
            std::set<GlobalDfgId> active;
            const auto other = known_bits(graph, operation.inputs[other_ordinal], active);
            std::set<GlobalDfgId> current_active;
            const auto current_facts = known_bits(graph, operation.inputs[ordinal], current_active);
            const auto width = std::min(*input_width, *output_width);
            std::optional<Mapping> run;
            for (std::uint32_t bit = 0U; bit < width; ++bit) {
                if (!selected_bit(selected, bit)) {
                    if (run) {
                        mappings.push_back(std::move(*run));
                        run.reset();
                    }
                    continue;
                }
                // Known-bit facts cover only the low 64 bits; wide lanes stay conservative without undefined shifts.
                const auto bit_mask = bit < 64U ? (std::uint64_t{1U} << bit) : 0U;
                const bool current_known = bit_mask != 0U &&
                                           ((current_facts.zero | current_facts.one) & bit_mask) != 0U;
                if (current_known) {
                    if (run) {
                        mappings.push_back(std::move(*run));
                        run.reset();
                    }
                    continue;
                }
                const bool other_zero = (other.zero & bit_mask) != 0U;
                const bool other_one = (other.one & bit_mask) != 0U;
                bool no_dependency{};
                auto semantics = GlobalDfgValueFlowSemantics::computed_dependency;
                auto precision = GlobalDfgValueFlowPrecision::conservative_support;
                if (opcode == PcodeOpcode::int_and) {
                    no_dependency = other_zero;
                    if (other_one) {
                        semantics = GlobalDfgValueFlowSemantics::exact_identity;
                        precision = GlobalDfgValueFlowPrecision::exact_mapping;
                    }
                } else if (opcode == PcodeOpcode::int_or) {
                    no_dependency = other_one;
                    if (other_zero) {
                        semantics = GlobalDfgValueFlowSemantics::exact_identity;
                        precision = GlobalDfgValueFlowPrecision::exact_mapping;
                    }
                } else if (other_zero || other_one) {
                    semantics = other_one ? GlobalDfgValueFlowSemantics::inversion
                                          : GlobalDfgValueFlowSemantics::exact_identity;
                    precision = GlobalDfgValueFlowPrecision::exact_mapping;
                }
                if (no_dependency) {
                    if (run) {
                        mappings.push_back(std::move(*run));
                        run.reset();
                    }
                    continue;
                }
                if (run && run->semantics == semantics && run->precision == precision &&
                    run->source.end_bit == bit && run->destination.end_bit == bit) {
                    ++run->source.end_bit;
                    ++run->destination.end_bit;
                } else {
                    if (run)
                        mappings.push_back(std::move(*run));
                    run = Mapping{{bit, bit + 1U}, {bit, bit + 1U}, semantics, precision,
                                  std::string{recode::core::pcode_opcode_name(opcode)} +
                                      (semantics == GlobalDfgValueFlowSemantics::computed_dependency
                                           ? " same-bit computed support"
                                           : " constant-bit mapping")};
                }
            }
            if (run)
                mappings.push_back(std::move(*run));
            return mappings;
        }
        if (opcode == PcodeOpcode::int_left || opcode == PcodeOpcode::int_right ||
            opcode == PcodeOpcode::int_sright) {
            if (ordinal == 1U) {
                if (policy.include_selector_dependencies && !selected.empty()) {
                    for (const auto& range : selected) {
                        const auto source = is_forward ? range : GlobalDfgBitRange{0U, *input_width};
                        const auto destination = is_forward ? GlobalDfgBitRange{0U, *output_width} : range;
                        mappings.push_back(Mapping{source, destination,
                                                   GlobalDfgValueFlowSemantics::computed_dependency,
                                                   GlobalDfgValueFlowPrecision::conservative_support,
                                                   "shift count selects the output bit positions"});
                    }
                }
                return mappings;
            }
            const auto shift_value = operation.inputs.size() > 1U
                                         ? find_value(graph, operation.inputs[1]) : graph.values.end();
            if (shift_value == graph.values.end() || !shift_value->constant_value) {
                for (const auto& range : selected)
                    mappings.push_back(Mapping{is_forward ? range : GlobalDfgBitRange{0U, *input_width},
                                               is_forward ? GlobalDfgBitRange{0U, *output_width} : range,
                                               GlobalDfgValueFlowSemantics::computed_dependency,
                                               GlobalDfgValueFlowPrecision::conservative_support,
                                               "dynamic shift conservatively selects value-bit positions"});
                return mappings;
            }
            const auto amount = *shift_value->constant_value;
            if (opcode == PcodeOpcode::int_left) {
                const auto shift = static_cast<std::uint32_t>(std::min<std::uint64_t>(amount, *output_width));
                if (is_forward) {
                    const auto source_limit = shift < *output_width ? *output_width - shift : 0U;
                    mappings = linear_mappings(selected, 0U, shift, std::min(*input_width, source_limit),
                                               GlobalDfgValueFlowSemantics::extraction_or_composition,
                                               "INT_LEFT moves bits toward more significant positions", true);
                    return mappings;
                }
                std::vector<GlobalDfgBitRange> translated;
                for (const auto& range : selected) {
                    if (range.end_bit > shift)
                        translated.push_back(GlobalDfgBitRange{range.begin_bit > shift ? range.begin_bit - shift : 0U,
                                                               range.end_bit - shift});
                    const auto fill_end = std::min(range.end_bit, shift);
                    if (range.begin_bit < fill_end)
                        mappings.push_back(Mapping{{0U, 0U}, {range.begin_bit, fill_end},
                                                   GlobalDfgValueFlowSemantics::constant_fill,
                                                   GlobalDfgValueFlowPrecision::exact_mapping,
                                                   "INT_LEFT fills vacated low bits with zero", false});
                }
                auto inputs = linear_mappings(translated, 0U, shift,
                                              shift < *output_width ? std::min(*input_width, *output_width - shift) : 0U,
                                              GlobalDfgValueFlowSemantics::extraction_or_composition, "INT_LEFT preimage",
                                              true);
                mappings.insert(mappings.end(), std::make_move_iterator(inputs.begin()),
                                std::make_move_iterator(inputs.end()));
                return mappings;
            }
            const auto shift = static_cast<std::uint32_t>(std::min<std::uint64_t>(amount, *input_width));
            const auto data_width = amount < *input_width
                                        ? std::min(*output_width, *input_width - shift) : 0U;
            if (data_width != 0U)
                mappings = linear_mappings(selected, shift, 0U, data_width,
                                           GlobalDfgValueFlowSemantics::extraction_or_composition,
                                           opcode == PcodeOpcode::int_sright
                                               ? "INT_SRIGHT shifts data bits toward less significant positions"
                                               : "INT_RIGHT selects the source bit positions",
                                           is_forward);
            if (opcode == PcodeOpcode::int_right) {
                if (!is_forward) {
                    for (const auto& range : selected) {
                        const auto begin = std::max(range.begin_bit, data_width);
                        const auto end = std::min(range.end_bit, *output_width);
                        if (begin < end)
                            mappings.push_back(Mapping{{0U, 0U}, {begin, end},
                                                       GlobalDfgValueFlowSemantics::constant_fill,
                                                       GlobalDfgValueFlowPrecision::exact_mapping,
                                                       "INT_RIGHT fills vacated high bits with zero", false});
                    }
                }
            } else {
                const auto replicated_begin = std::min(data_width, *output_width);
                if (is_forward) {
                    if (selected_bit(selected, *input_width - 1U) && replicated_begin < *output_width)
                        mappings.push_back(Mapping{{*input_width - 1U, *input_width},
                                                   {replicated_begin, *output_width},
                                                   GlobalDfgValueFlowSemantics::sign_replication,
                                                   GlobalDfgValueFlowPrecision::conservative_support,
                                                   "INT_SRIGHT replicates the source sign bit into vacated high bits"});
                } else {
                    for (const auto& range : selected) {
                        const auto begin = std::max(range.begin_bit, replicated_begin);
                        const auto end = std::min(range.end_bit, *output_width);
                        if (begin < end)
                            mappings.push_back(Mapping{{*input_width - 1U, *input_width}, {begin, end},
                                                       GlobalDfgValueFlowSemantics::sign_replication,
                                                       GlobalDfgValueFlowPrecision::conservative_support,
                                                       "INT_SRIGHT high bits depend on the source sign bit"});
                    }
                }
            }
            return mappings;
        }
        if (opcode == PcodeOpcode::int_negate && ordinal == 0U) {
            if (*input_width == *output_width)
                return linear_mappings(selected, 0U, 0U, *input_width,
                                       GlobalDfgValueFlowSemantics::inversion,
                                       "INT_NEGATE inverts each selected bit", is_forward);
            for (const auto& range : selected)
                mappings.push_back(Mapping{is_forward ? range : GlobalDfgBitRange{0U, *input_width},
                                           is_forward ? GlobalDfgBitRange{0U, *output_width} : range,
                                           GlobalDfgValueFlowSemantics::unresolved_dependency,
                                           GlobalDfgValueFlowPrecision::unresolved,
                                           "INT_NEGATE requires equal input and output widths for exact inversion"});
            return mappings;
        }
        if (opcode == PcodeOpcode::int_add || opcode == PcodeOpcode::int_sub ||
            opcode == PcodeOpcode::int_two_comp) {
            for (const auto& range : selected) {
                if (is_forward) {
                    const auto begin = std::min(range.begin_bit, *output_width);
                    if (begin < *output_width)
                        mappings.push_back(Mapping{range, {begin, *output_width},
                                                   GlobalDfgValueFlowSemantics::computed_dependency,
                                                   GlobalDfgValueFlowPrecision::conservative_support,
                                                   std::string{recode::core::pcode_opcode_name(opcode)} +
                                                       " carry/borrow support; destination bits are computed"});
                } else if (range.end_bit != 0U) {
                    mappings.push_back(Mapping{{0U, std::min(range.end_bit, *input_width)}, range,
                                               GlobalDfgValueFlowSemantics::computed_dependency,
                                               GlobalDfgValueFlowPrecision::conservative_support,
                                               std::string{recode::core::pcode_opcode_name(opcode)} +
                                                   " output may depend on all lower input bits"});
                }
            }
            return mappings;
        }
        if (opcode == PcodeOpcode::float_add || opcode == PcodeOpcode::float_sub ||
            opcode == PcodeOpcode::float_mult || opcode == PcodeOpcode::float_div ||
            opcode == PcodeOpcode::int_mult || opcode == PcodeOpcode::int_div ||
            opcode == PcodeOpcode::int_sdiv || opcode == PcodeOpcode::insert) {
            for (const auto& range : selected)
                mappings.push_back(Mapping{is_forward ? range : GlobalDfgBitRange{0U, *input_width},
                                           is_forward ? GlobalDfgBitRange{0U, *output_width} : range,
                                           GlobalDfgValueFlowSemantics::computed_dependency,
                                           GlobalDfgValueFlowPrecision::conservative_support,
                                           std::string{recode::core::pcode_opcode_name(opcode)} +
                                               " computes result bits from the selected input"});
            return mappings;
        }
        for (const auto& range : selected)
            mappings.push_back(Mapping{is_forward ? range : GlobalDfgBitRange{0U, *input_width},
                                       is_forward ? GlobalDfgBitRange{0U, *output_width} : range,
                                       GlobalDfgValueFlowSemantics::unresolved_dependency,
                                       GlobalDfgValueFlowPrecision::unresolved,
                                       std::string{"No reviewed bit-transfer model for "} +
                                           std::string{recode::core::pcode_opcode_name(opcode)}});
        return mappings;
    };

    /// Combines bounded local and outer guards without turning an unknown route into a true predicate.
    /// @param outer Guard accumulated before this transition.
    /// @param inner Guard introduced by an operation or CFG/call edge.
    /// @return Exact conjunction when bounded, or a stable unknown marker after widening.
    const auto join_guard = [](std::string_view outer, std::string_view inner) {
        if (inner.empty() || inner == "true" || outer == inner)
            return std::string{outer};
        if (outer == "true")
            return std::string{inner};
        if (outer.starts_with("unknown") || inner.starts_with("unknown"))
            return std::string{"unknown(value_flow_guard)"};
        auto joined = "(" + std::string{outer} + " && " + std::string{inner} + ")";
        return joined.size() <= 512U ? joined : std::string{"unknown(value_flow_guard_budget)"};
    };

    /// Adds one operation-hidden edge and queues its next selected data range.
    /// @param source Source value or no value for an explicit constant/memory frontier.
    /// @param destination Destination SSA value or sink operation.
    /// @param mapping Clipped bit mapping emitted by the semantic transfer rule.
    /// @param operation Canonical P-code operation retained as a witness, when present.
    /// @param ordinal Operation input ordinal responsible for this dependency.
    /// @param guard Predicate for this exact path.
    /// @param certainty Confidence in the path relation, distinct from bit-map precision.
    /// @param call_chain Matched call-site route for global edges.
    /// @param pending Shared worklist receiving data-valued destinations.
    /// @param additional_witnesses Other canonical nodes that establish a composed relation.
    /// @return No value; records one semantic transition and its continuation state.
    const auto add_transition = [&](std::optional<GlobalDfgNodeRef> source, GlobalDfgNodeRef destination,
                                   Mapping mapping, std::optional<GlobalDfgNodeRef> operation,
                                   std::optional<std::uint32_t> ordinal, GlobalDfgValueFlowRole role,
                                   std::string guard, GlobalDfgProofState certainty,
                                   std::vector<GlobalDfgCallSiteId> call_chain, std::vector<State>& pending,
                                   std::vector<GlobalDfgNodeRef> additional_witnesses = {}) {
        GlobalDfgValueFlowTransition transition;
        transition.source = source;
        transition.destination = destination;
        if (source && mapping.source.begin_bit < mapping.source.end_bit)
            transition.source_ranges.push_back(mapping.source);
        if (mapping.destination.begin_bit < mapping.destination.end_bit)
            transition.destination_ranges.push_back(mapping.destination);
        transition.semantics = mapping.semantics;
        transition.precision = mapping.precision;
        transition.constant_bit_value = mapping.constant_bit_value;
        transition.role = role;
        transition.input_ordinal = ordinal;
        transition.guard = std::move(guard);
        transition.certainty = certainty;
        transition.call_chain = std::move(call_chain);
        transition.detail = std::move(mapping.detail);
        if (operation) {
            transition.witnesses.push_back(*operation);
            const auto owner = functions_.find(function_key(operation->function));
            if (owner != functions_.end()) {
                const auto found = find_operation(*owner->second, operation->id);
                if (found != owner->second->operations.end())
                    transition.operation = found->low_pcode.opcode;
            }
        }
        for (const auto& witness : additional_witnesses)
            if (std::ranges::find(transition.witnesses, witness) == transition.witnesses.end())
                transition.witnesses.push_back(witness);
        const auto same_transition = [&](const auto& existing) {
            return existing.source == transition.source && existing.destination == transition.destination &&
                   existing.source_ranges == transition.source_ranges &&
                   existing.destination_ranges == transition.destination_ranges &&
                   existing.semantics == transition.semantics && existing.precision == transition.precision &&
                   existing.constant_bit_value == transition.constant_bit_value &&
                   existing.role == transition.role && existing.operation == transition.operation &&
                   existing.input_ordinal == transition.input_ordinal && existing.guard == transition.guard &&
                   existing.call_chain == transition.call_chain && existing.witnesses == transition.witnesses &&
                   existing.detail == transition.detail;
        };
        const auto duplicate = std::ranges::any_of(result.transitions, same_transition);
        const auto next = forward ? std::optional<GlobalDfgNodeRef>{destination} : source;
        const auto next_ranges = forward ? std::vector<GlobalDfgBitRange>{mapping.destination}
                                         : std::vector<GlobalDfgBitRange>{mapping.source};
        if (next && !next->is_operation && next_ranges.front().begin_bit < next_ranges.front().end_bit)
            pending.push_back(State{*next, next_ranges, transition.guard, certainty, transition.call_chain});
        if (!duplicate)
            result.transitions.push_back(std::move(transition));
        if (!destination.is_operation)
            result.nodes.push_back(destination);
        if (source && !source->is_operation)
            result.nodes.push_back(*source);
    };

    struct MemoryLoadFlow final {
        GlobalDfgNodeRef operation;
        GlobalDfgNodeRef output;
        GlobalDfgResolutionResult resolution;
        std::vector<GlobalDfgSliceEdge> routes;
        bool resolved{};
    };
    /// Creates one stable key for a graph-qualified canonical node reference.
    /// @param reference Local operation or value whose owner revision must remain part of its identity.
    /// @return Deterministic key used only to deduplicate candidate memory-load queries.
    const auto node_key = [](const GlobalDfgNodeRef& reference) {
        return function_key(reference.function) + "/" + std::to_string(reference.graph_version) + "/" +
               (reference.is_operation ? "op/" : "value/") + std::to_string(reference.id);
    };
    std::map<std::string, MemoryLoadFlow> memory_load_flows;
    for (const auto& edge : raw_slice.edges) {
        if (edge.kind != GlobalDfgEdgeKind::memory_content || !edge.dependent.is_operation)
            continue;
        const auto owner = functions_.find(function_key(edge.dependent.function));
        if (owner == functions_.end() || owner->second->graph_version != edge.dependent.graph_version)
            continue;
        const auto operation = find_operation(*owner->second, edge.dependent.id);
        if (operation == owner->second->operations.end() || operation->low_pcode.opcode != PcodeOpcode::load ||
            !operation->output || !operation->memory_access || operation->low_pcode.inputs.size() < 2U)
            continue;
        const auto key = node_key(edge.dependent);
        auto [flow, inserted] = memory_load_flows.try_emplace(key);
        if (!inserted) {
            flow->second.routes.push_back(edge);
            continue;
        }
        flow->second.operation = edge.dependent;
        flow->second.output = GlobalDfgNodeRef{owner->second->function, owner->second->graph_version,
                                               *operation->output, false};
        flow->second.routes.push_back(edge);
        const auto access = find_memory_access(*owner->second, *operation->memory_access);
        if (access == owner->second->memory_accesses.end() || access->size_bytes == 0U)
            continue;

        // The resolver owns alias, write-kill, and incoming-memory semantics; value flow only projects its fragments.
        auto address = operation->low_pcode.inputs[1];
        address.size = access->size_bytes;
        GlobalDfgLocation location{address, true, access->memory_space};
        if (access->normalized_base && access->normalized_offset) {
            const auto& base = *access->normalized_base;
            const auto displacement = *access->normalized_offset;
            std::optional<std::uint64_t> absolute_address;
            if (base.space.name() == "const") {
                if (displacement >= 0) {
                    const auto delta = static_cast<std::uint64_t>(displacement);
                    if (base.offset <= std::numeric_limits<std::uint64_t>::max() - delta)
                        absolute_address = base.offset + delta;
                } else {
                    const auto magnitude = static_cast<std::uint64_t>(-(displacement + 1)) + 1U;
                    if (base.offset >= magnitude)
                        absolute_address = base.offset - magnitude;
                }
            }
            if (absolute_address) {
                location.storage = StorageLocation{"const", *absolute_address, access->size_bytes};
            } else {
                location.storage = StorageLocation{"const", 0U, access->size_bytes};
                location.memory_base = base;
                location.memory_offset = displacement;
            }
        }
        std::set<std::string> active_calls;
        auto resolution = resolve_local_locked(
            *owner->second, GlobalDfgProgramPoint{operation->id, GlobalDfgPointPosition::before,
                                                  owner->second->graph_version},
            location, policy.query, active_calls, 0U);
        if (resolution) {
            flow->second.resolution = std::move(*resolution);
            flow->second.resolved = true;
        } else {
            result.incomplete = true;
            if (result.incomplete_reason.empty())
                result.incomplete_reason = "memory_route_resolution_failed";
        }
    }

    const GlobalDfgNodeRef root_ref{root->second->function, root->second->graph_version, origin.value, false};
    std::vector<State> pending{State{root_ref, std::move(initial_ranges)}};
    std::set<std::string> visited;
    /// Creates deterministic worklist identity without merging distinct ranges, guards, or call routes.
    /// @param state State whose contextual identity is serialized.
    /// @return Stable key for visited-state suppression.
    const auto state_key = [](const State& state) {
        std::string key = function_key(state.value.function) + "/" + std::to_string(state.value.graph_version) +
                          "/" + std::to_string(state.value.id) + "/" + state.guard + "/";
        for (const auto& range : state.ranges)
            key += std::to_string(range.begin_bit) + "-" + std::to_string(range.end_bit) + ",";
        for (const auto& site : state.call_chain)
            key += "/" + std::to_string(site.size()) + ":" + site;
        return key;
    };

    while (!pending.empty()) {
        if (result.visited_states >= policy.query.maximum_visited_states) {
            result.incomplete = true;
            if (result.incomplete_reason.empty())
                result.incomplete_reason = "value_flow_state_budget";
            break;
        }
        auto current = std::move(pending.back());
        pending.pop_back();
        if (!visited.insert(state_key(current)).second)
            continue;
        ++result.visited_states;
        const auto owner = functions_.find(function_key(current.value.function));
        if (owner == functions_.end() || owner->second->graph_version != current.value.graph_version) {
            result.incomplete = true;
            if (result.incomplete_reason.empty())
                result.incomplete_reason = "stale_cross_function_graph";
            continue;
        }
        const auto& graph = *owner->second;
        const auto value = find_value(graph, current.value.id);
        if (value == graph.values.end()) {
            result.incomplete = true;
            if (result.incomplete_reason.empty())
                result.incomplete_reason = "missing_cross_function_value";
            continue;
        }
        const auto current_width = checked_width(value->storage);
        if (!current_width) {
            result.incomplete = true;
            if (result.incomplete_reason.empty())
                result.incomplete_reason = "value_has_no_supported_bit_width";
            continue;
        }
        result.nodes.push_back(current.value);

        if (!forward && value->kind == GlobalDfgValueKind::local_entry) {
            const bool has_matched_caller = std::ranges::any_of(raw_slice.edges, [&](const auto& edge) {
                return edge.kind == GlobalDfgEdgeKind::call_argument_binding && edge.dependent == current.value;
            });
            if (!has_matched_caller) {
                // A standalone function input is a real traversal endpoint, but its unavailable caller is an
                // explicit frontier rather than a fabricated source node or an empty report diagram.
                Mapping external_input{{0U, 0U}, current.ranges.front(),
                                       GlobalDfgValueFlowSemantics::unresolved_dependency,
                                       GlobalDfgValueFlowPrecision::unresolved,
                                       "Function-entry value has no matched caller binding in the installed graph set"};
                add_transition({}, current.value, std::move(external_input), {}, {},
                               GlobalDfgValueFlowRole::payload, current.guard, GlobalDfgProofState::unknown,
                               current.call_chain, pending);
                result.incomplete = true;
                if (result.incomplete_reason.empty())
                    result.incomplete_reason = "no_caller_for_implicit_entry";
            }
        }

        /// Traverses one Low P-code input to output mapping and retains the operation as provenance.
        /// @param source Value at the current operation input.
        /// @param destination Value defined by the operation.
        /// @param operation Original operation connecting the endpoints.
        /// @param ordinal Selected input port.
        /// @param selected Bit ranges at the direction's starting endpoint.
        /// @param is_forward True when the selected value is the source endpoint.
        /// @param pending Shared state queue.
        /// @return No value; maps all soundly modeled ranges into the result graph.
        const auto cross_operation = [&](const GlobalDfgNodeRef& source, const GlobalDfgNodeRef& destination,
                                         const GlobalDfgOperation& operation, std::size_t ordinal,
                                         const std::vector<GlobalDfgBitRange>& selected, bool is_forward,
                                         std::vector<State>& pending_states) {
            const auto mappings = map_operation(graph, operation, ordinal, selected, is_forward);
            auto guard = current.guard;
            auto certainty = current.certainty;
            if (const auto found = graph.operation_guards.find(operation.id); found != graph.operation_guards.end()) {
                guard = join_guard(guard, found->second.expression);
                if (!found->second.complete)
                    certainty = GlobalDfgProofState::unknown;
            }
            const auto operation_ref = GlobalDfgNodeRef{graph.function, graph.graph_version, operation.id, true};
            for (const auto& mapping : mappings) {
                if (mapping.precision == GlobalDfgValueFlowPrecision::unresolved) {
                    result.incomplete = true;
                    if (result.incomplete_reason.empty())
                        result.incomplete_reason = "unsupported_value_transfer";
                }
                const auto flow_source = mapping.semantics == GlobalDfgValueFlowSemantics::constant_fill
                                             ? std::optional<GlobalDfgNodeRef>{}
                                             : std::optional<GlobalDfgNodeRef>{source};
                add_transition(flow_source, destination, mapping, operation_ref,
                               static_cast<std::uint32_t>(ordinal),
                               operation_role(operation.low_pcode.opcode, ordinal),
                               guard, certainty, current.call_chain, pending_states);
            }
        };

        if (forward) {
            for (const auto& use : value->uses) {
                if (use.consumer_is_value) {
                    const auto consumer = find_value(graph, use.consumer);
                    if (consumer == graph.values.end() || use.input_ordinal >= consumer->inputs.size())
                        continue;
                    if (consumer->kind == GlobalDfgValueKind::phi) {
                        if (use.input_ordinal >= consumer->phi_incoming_edges.size())
                            continue;
                        const auto edge = std::ranges::find(graph.cfg_edges,
                                                            consumer->phi_incoming_edges[use.input_ordinal],
                                                            &GlobalDfgCfgEdge::id);
                        if (edge == graph.cfg_edges.end()) {
                            result.incomplete = true;
                            if (result.incomplete_reason.empty())
                                result.incomplete_reason = "missing_phi_edge";
                            continue;
                        }
                        auto guard = join_guard(current.guard, edge->guard_expression);
                        if (edge->is_back_edge || edge->predicate == GlobalDfgEdgePredicate::unknown) {
                            guard = "unknown(phi_edge_guard)";
                            result.incomplete = true;
                        }
                        const GlobalDfgNodeRef destination{graph.function, graph.graph_version, consumer->id, false};
                        const auto width = checked_width(consumer->storage);
                        if (!width)
                            continue;
                        for (const auto& range : current.ranges) {
                            const auto end = std::min(range.end_bit, *width);
                            const auto begin = std::min(range.begin_bit, end);
                            if (begin < end)
                                add_transition(current.value, destination,
                                               Mapping{{begin, end}, {begin, end},
                                                       GlobalDfgValueFlowSemantics::exact_identity,
                                                       GlobalDfgValueFlowPrecision::exact_mapping,
                                                       "MULTIEQUAL selects this value on its incoming CFG edge"},
                                               {}, static_cast<std::uint32_t>(use.input_ordinal),
                                               GlobalDfgValueFlowRole::payload, guard,
                                               edge->predicate == GlobalDfgEdgePredicate::unconditional
                                                   ? GlobalDfgProofState::must : GlobalDfgProofState::may,
                                               current.call_chain, pending);
                        }
                    } else if (consumer->kind == GlobalDfgValueKind::register_composition &&
                               consumer->register_composition && consumer->storage) {
                        const auto full = *consumer->storage;
                        const auto write = *consumer->register_composition;
                        if (write.written_storage.space != full.space || write.written_storage.offset < full.offset)
                            continue;
                        const auto relative = write.written_storage.offset - full.offset;
                        if (relative > std::numeric_limits<std::uint32_t>::max() / 8U ||
                            write.written_storage.size > std::numeric_limits<std::uint32_t>::max() / 8U)
                            continue;
                        const auto changed_begin = static_cast<std::uint32_t>(relative * 8U);
                        const auto changed_end = changed_begin + write.written_storage.size * 8U;
                        const GlobalDfgNodeRef destination{graph.function, graph.graph_version, consumer->id, false};
                        const bool is_written_input = use.input_ordinal + 1U == consumer->inputs.size();
                        for (const auto& range : current.ranges) {
                            if (is_written_input) {
                                const auto begin = std::max(range.begin_bit, changed_begin);
                                const auto end = std::min(range.end_bit, changed_end);
                                if (begin < end)
                                    add_transition(current.value, destination,
                                                   Mapping{{begin - changed_begin, end - changed_begin}, {begin, end},
                                                           GlobalDfgValueFlowSemantics::extraction_or_composition,
                                                           GlobalDfgValueFlowPrecision::exact_mapping,
                                                           "Register write replaces only the declared storage range"},
                                                   {}, static_cast<std::uint32_t>(use.input_ordinal),
                                                   GlobalDfgValueFlowRole::payload, current.guard, current.certainty,
                                                   current.call_chain, pending);
                            } else if (write.mode == GlobalDfgRegisterWriteMode::preserve_unwritten_bits) {
                                const std::array<GlobalDfgBitRange, 2> preserved{
                                    GlobalDfgBitRange{range.begin_bit, std::min(range.end_bit, changed_begin)},
                                    GlobalDfgBitRange{std::max(range.begin_bit, changed_end), range.end_bit}};
                                for (const auto& part : preserved)
                                    if (part.begin_bit < part.end_bit)
                                        add_transition(current.value, destination,
                                                       Mapping{part, part, GlobalDfgValueFlowSemantics::exact_identity,
                                                               GlobalDfgValueFlowPrecision::exact_mapping,
                                                               "Register composition preserves bits outside its write"},
                                                       {}, static_cast<std::uint32_t>(use.input_ordinal),
                                                       GlobalDfgValueFlowRole::payload, current.guard,
                                                       current.certainty, current.call_chain, pending);
                            }
                        }
                    }
                    continue;
                }
                const auto operation = find_operation(graph, use.consumer);
                if (operation == graph.operations.end())
                    continue;
                if (operation->low_pcode.opcode == PcodeOpcode::store && use.input_ordinal == 2U) {
                    const auto width = checked_width(std::optional<StorageLocation>{operation->low_pcode.inputs[2]});
                    if (!width)
                        continue;
                    const GlobalDfgNodeRef operation_ref{graph.function, graph.graph_version, operation->id, true};
                    for (const auto& range : current.ranges)
                        if (range.end_bit <= *width)
                            add_transition(current.value, operation_ref,
                                           Mapping{range, range, GlobalDfgValueFlowSemantics::exact_identity,
                                                   GlobalDfgValueFlowPrecision::exact_mapping,
                                                   "STORE consumes these payload bits; the address is a separate role"},
                                           operation_ref, static_cast<std::uint32_t>(use.input_ordinal),
                                           GlobalDfgValueFlowRole::payload, current.guard, current.certainty,
                                           current.call_chain, pending);
                    continue;
                }
                if (!operation->output)
                    continue;
                const auto output = find_value(graph, *operation->output);
                if (output == graph.values.end())
                    continue;
                cross_operation(current.value, GlobalDfgNodeRef{graph.function, graph.graph_version, output->id, false},
                                *operation, use.input_ordinal, current.ranges, true, pending);
            }
        } else {
            if (value->kind == GlobalDfgValueKind::operation_output && value->defining_operation) {
                const auto operation = find_operation(graph, *value->defining_operation);
                if (operation != graph.operations.end()) {
                    if (operation->low_pcode.opcode == PcodeOpcode::load) {
                        const GlobalDfgNodeRef load_ref{graph.function, graph.graph_version, operation->id, true};
                        const bool has_memory_predecessor = std::ranges::any_of(raw_slice.edges, [&](const auto& edge) {
                            return edge.kind == GlobalDfgEdgeKind::memory_content && edge.dependent == load_ref;
                        });
                        if (!has_memory_predecessor) {
                            GlobalDfgValueFlowTransition frontier;
                            frontier.destination = current.value;
                            frontier.destination_ranges = current.ranges;
                            frontier.semantics = GlobalDfgValueFlowSemantics::unresolved_dependency;
                            frontier.precision = GlobalDfgValueFlowPrecision::unresolved;
                            frontier.role = GlobalDfgValueFlowRole::payload;
                            frontier.operation = PcodeOpcode::load;
                            frontier.guard = current.guard;
                            frontier.certainty = GlobalDfgProofState::unknown;
                            frontier.call_chain = current.call_chain;
                            frontier.witnesses.push_back(load_ref);
                            frontier.detail = "LOAD is a memory-content frontier until a range-aware predecessor is proven";
                            if (std::ranges::none_of(result.transitions, [&](const auto& existing) {
                                    return !existing.source && existing.destination == frontier.destination &&
                                           existing.destination_ranges == frontier.destination_ranges &&
                                           existing.operation == frontier.operation;
                                }))
                                result.transitions.push_back(std::move(frontier));
                            result.incomplete = true;
                            if (result.incomplete_reason.empty())
                                result.incomplete_reason = "unresolved_memory_content_range";
                        }
                    } else {
                        for (std::size_t ordinal = 0; ordinal < operation->inputs.size(); ++ordinal) {
                            const auto input = find_value(graph, operation->inputs[ordinal]);
                            if (input == graph.values.end())
                                continue;
                            const bool selector_input =
                                ((operation->low_pcode.opcode == PcodeOpcode::int_left ||
                                  operation->low_pcode.opcode == PcodeOpcode::int_right ||
                                  operation->low_pcode.opcode == PcodeOpcode::int_sright ||
                                  operation->low_pcode.opcode == PcodeOpcode::subpiece) && ordinal == 1U);
                            if (selector_input && !policy.include_selector_dependencies)
                                continue;
                            cross_operation(GlobalDfgNodeRef{graph.function, graph.graph_version, input->id, false},
                                            current.value, *operation, ordinal, current.ranges, false, pending);
                        }
                    }
                }
            } else if (value->kind == GlobalDfgValueKind::phi) {
                for (std::size_t ordinal = 0; ordinal < value->inputs.size(); ++ordinal) {
                    const auto input = find_value(graph, value->inputs[ordinal]);
                    if (input == graph.values.end())
                        continue;
                    auto guard = current.guard;
                    auto certainty = GlobalDfgProofState::may;
                    if (ordinal < value->phi_incoming_edges.size()) {
                        const auto edge = std::ranges::find(graph.cfg_edges, value->phi_incoming_edges[ordinal],
                                                            &GlobalDfgCfgEdge::id);
                        if (edge == graph.cfg_edges.end()) {
                            result.incomplete = true;
                            if (result.incomplete_reason.empty())
                                result.incomplete_reason = "missing_phi_edge";
                            continue;
                        }
                        guard = join_guard(guard, edge->guard_expression);
                        certainty = edge->predicate == GlobalDfgEdgePredicate::unconditional
                                        ? GlobalDfgProofState::must : GlobalDfgProofState::may;
                        if (edge->is_back_edge || edge->predicate == GlobalDfgEdgePredicate::unknown) {
                            guard = "unknown(phi_edge_guard)";
                            result.incomplete = true;
                        }
                    }
                    const auto width = checked_width(input->storage);
                    if (!width)
                        continue;
                    for (const auto& range : current.ranges) {
                        const auto end = std::min(range.end_bit, *width);
                        const auto begin = std::min(range.begin_bit, end);
                        if (begin < end)
                            add_transition(GlobalDfgNodeRef{graph.function, graph.graph_version, input->id, false},
                                           current.value,
                                           Mapping{{begin, end}, {begin, end},
                                                   GlobalDfgValueFlowSemantics::exact_identity,
                                                   GlobalDfgValueFlowPrecision::exact_mapping,
                                                   "MULTIEQUAL input is selected on this exact CFG edge"},
                                           {}, static_cast<std::uint32_t>(ordinal),
                                           GlobalDfgValueFlowRole::payload, guard, certainty,
                                           current.call_chain, pending);
                    }
                }
            } else if (value->kind == GlobalDfgValueKind::register_composition &&
                       value->register_composition && value->storage) {
                const auto full = *value->storage;
                const auto write = *value->register_composition;
                if (write.written_storage.space == full.space && write.written_storage.offset >= full.offset) {
                    const auto relative = write.written_storage.offset - full.offset;
                    if (relative <= std::numeric_limits<std::uint32_t>::max() / 8U &&
                        write.written_storage.size <= std::numeric_limits<std::uint32_t>::max() / 8U) {
                        const auto changed_begin = static_cast<std::uint32_t>(relative * 8U);
                        const auto changed_end = changed_begin + write.written_storage.size * 8U;
                        for (std::size_t ordinal = 0; ordinal < value->inputs.size(); ++ordinal) {
                            const auto input = find_value(graph, value->inputs[ordinal]);
                            if (input == graph.values.end())
                                continue;
                            if (ordinal + 1U == value->inputs.size()) {
                                for (const auto& range : current.ranges) {
                                    const auto begin = std::max(range.begin_bit, changed_begin);
                                    const auto end = std::min(range.end_bit, changed_end);
                                    if (begin < end)
                                        add_transition(GlobalDfgNodeRef{graph.function, graph.graph_version,
                                                                       input->id, false},
                                                       current.value,
                                                       Mapping{{begin - changed_begin, end - changed_begin}, {begin, end},
                                                               GlobalDfgValueFlowSemantics::extraction_or_composition,
                                                               GlobalDfgValueFlowPrecision::exact_mapping,
                                                               "Narrow write supplies only its declared destination slice"},
                                                       {}, static_cast<std::uint32_t>(ordinal),
                                                       GlobalDfgValueFlowRole::payload, current.guard,
                                                       current.certainty, current.call_chain, pending);
                                }
                            } else if (write.mode == GlobalDfgRegisterWriteMode::preserve_unwritten_bits) {
                                for (const auto& range : current.ranges) {
                                    const std::array<GlobalDfgBitRange, 2> preserved{
                                        GlobalDfgBitRange{range.begin_bit, std::min(range.end_bit, changed_begin)},
                                        GlobalDfgBitRange{std::max(range.begin_bit, changed_end), range.end_bit}};
                                    for (const auto& part : preserved)
                                        if (part.begin_bit < part.end_bit)
                                            add_transition(GlobalDfgNodeRef{graph.function, graph.graph_version,
                                                                           input->id, false},
                                                           current.value,
                                                           Mapping{part, part,
                                                                   GlobalDfgValueFlowSemantics::exact_identity,
                                                                   GlobalDfgValueFlowPrecision::exact_mapping,
                                                                   "Unwritten register bits remain from the previous value"},
                                                           {}, static_cast<std::uint32_t>(ordinal),
                                                           GlobalDfgValueFlowRole::payload, current.guard,
                                                           current.certainty, current.call_chain, pending);
                                }
                            }
                        }
                    }
                }
            }
        }

        for (const auto& [key, load_flow] : memory_load_flows) {
            static_cast<void>(key);
            const bool is_selected_load_output = !forward && load_flow.output == current.value;
            if (!is_selected_load_output && !forward)
                continue;
            if (!load_flow.resolved) {
                if (is_selected_load_output) {
                    for (const auto& range : current.ranges) {
                        Mapping unresolved{{0U, 0U}, range,
                                           GlobalDfgValueFlowSemantics::unresolved_dependency,
                                           GlobalDfgValueFlowPrecision::unresolved,
                                           "LOAD memory fragments could not be resolved to a scalar bit layout"};
                        add_transition({}, current.value, std::move(unresolved), load_flow.operation, {},
                                       GlobalDfgValueFlowRole::payload, current.guard,
                                       GlobalDfgProofState::unknown, current.call_chain, pending);
                    }
                    result.incomplete = true;
                    if (result.incomplete_reason.empty())
                        result.incomplete_reason = "unresolved_memory_content_range";
                }
                continue;
            }
            const auto load_owner = functions_.find(function_key(load_flow.output.function));
            if (load_owner == functions_.end() ||
                load_owner->second->graph_version != load_flow.output.graph_version)
                continue;
            const auto load_value = find_value(*load_owner->second, load_flow.output.id);
            const auto load_operation = find_operation(*load_owner->second, load_flow.operation.id);
            if (load_value == load_owner->second->values.end() || load_operation == load_owner->second->operations.end() ||
                !load_value->storage || !load_operation->memory_access)
                continue;
            const auto load_access = find_memory_access(*load_owner->second, *load_operation->memory_access);
            const auto load_width = checked_width(load_value->storage);
            if (load_access == load_owner->second->memory_accesses.end() || !load_width)
                continue;

            for (const auto& alternative : load_flow.resolution.alternatives) {
                if (alternative.value.memory_components.empty() && alternative.value.value_id &&
                    alternative.value.function && alternative.value.graph_version) {
                    const GlobalDfgNodeRef source_ref{*alternative.value.function,
                                                      *alternative.value.graph_version,
                                                      *alternative.value.value_id, false};
                    const auto source_graph = functions_.find(function_key(source_ref.function));
                    if (source_graph != functions_.end() &&
                        source_graph->second->graph_version == source_ref.graph_version) {
                        const auto source_value = find_value(*source_graph->second, source_ref.id);
                        const auto source_width = source_value == source_graph->second->values.end()
                                                      ? std::nullopt : checked_width(source_value->storage);
                        if (source_width && *source_width == *load_width &&
                            (is_selected_load_output || source_ref == current.value)) {
                            auto identities = linear_mappings(
                                current.ranges, 0U, 0U, *load_width,
                                GlobalDfgValueFlowSemantics::exact_identity,
                                "Equal-width whole memory transfer preserves scalar value bits", forward);
                            for (auto& identity : identities) {
                                const auto route_iterator = std::ranges::find_if(
                                    load_flow.routes, [&](const auto& candidate) {
                                        return std::ranges::find(alternative.provenance, candidate.dependency) !=
                                               alternative.provenance.end();
                                    });
                                const auto route = route_iterator == load_flow.routes.end()
                                                       ? std::optional<GlobalDfgSliceEdge>{}
                                                       : std::optional<GlobalDfgSliceEdge>{*route_iterator};
                                const auto certainty = route && route->certainty == GlobalDfgProofState::must &&
                                                               alternative.certainty == GlobalDfgProofState::must
                                                           ? current.certainty
                                                           : GlobalDfgProofState::may;
                                auto guard = join_guard(current.guard, alternative.guard);
                                if (route)
                                    guard = join_guard(guard, route->guard);
                                add_transition(source_ref, load_flow.output, std::move(identity),
                                               load_flow.operation, {}, GlobalDfgValueFlowRole::payload,
                                               std::move(guard), certainty,
                                               route ? route->call_chain : current.call_chain, pending,
                                               route ? std::vector<GlobalDfgNodeRef>{route->dependency}
                                                     : std::vector<GlobalDfgNodeRef>{});
                            }
                        }
                    }
                }
                for (const auto& component : alternative.value.memory_components) {
                    const auto source_graph = functions_.find(function_key(component.source_value.function));
                    if (source_graph == functions_.end() ||
                        source_graph->second->graph_version != component.source_value.graph_version)
                        continue;
                    const auto source_value = find_value(*source_graph->second, component.source_value.id);
                    const auto source_width = source_value == source_graph->second->values.end()
                                                  ? std::nullopt : checked_width(source_value->storage);
                    if (!source_width)
                        continue;
                    if (component.source_byte_offset > source_value->storage->size ||
                        component.destination_byte_offset > load_access->size_bytes ||
                        component.size_bytes > source_value->storage->size - component.source_byte_offset ||
                        component.size_bytes > load_access->size_bytes - component.destination_byte_offset ||
                        component.size_bytes == 0U)
                        continue;

                    std::vector<GlobalDfgNodeRef> store_witnesses;
                    std::optional<GlobalDfgSliceEdge> selected_route;
                    if (component.source_store)
                        store_witnesses.push_back(*component.source_store);
                    for (const auto& route : load_flow.routes) {
                        if (!route.dependency.is_operation)
                            continue;
                        if (component.source_store && route.dependency != *component.source_store)
                            continue;
                        const auto store_graph = functions_.find(function_key(route.dependency.function));
                        if (store_graph == functions_.end() ||
                            store_graph->second->graph_version != route.dependency.graph_version)
                            continue;
                        const auto store_operation = find_operation(*store_graph->second, route.dependency.id);
                        if (store_operation == store_graph->second->operations.end() ||
                            store_operation->low_pcode.opcode != PcodeOpcode::store ||
                            store_operation->inputs.size() < 3U ||
                            store_operation->inputs[2] != component.source_value.id ||
                            route.dependency.function != component.source_value.function ||
                            route.dependency.graph_version != component.source_value.graph_version)
                            continue;
                        if (std::ranges::find(store_witnesses, route.dependency) == store_witnesses.end())
                            store_witnesses.push_back(route.dependency);
                        if (std::ranges::find(alternative.provenance, route.dependency) !=
                            alternative.provenance.end()) {
                            selected_route = route;
                            break;
                        }
                    }
                    if (!selected_route && !load_flow.routes.empty())
                        continue;
                    if (forward && component.source_value != current.value)
                        continue;
                    if (!forward && !is_selected_load_output)
                        continue;

                    const auto source_bytes = source_value->storage->size;
                    const auto destination_bytes = load_access->size_bytes;
                    const bool whole_transfer = component.source_byte_offset == 0U &&
                                                component.destination_byte_offset == 0U &&
                                                component.size_bytes == source_bytes &&
                                                component.size_bytes == destination_bytes &&
                                                *source_width == *load_width;
                    const bool byte_order_known = source_graph->second->memory_big_endian &&
                                                  load_owner->second->memory_big_endian &&
                                                  source_graph->second->memory_big_endian ==
                                                      load_owner->second->memory_big_endian;
                    std::vector<Mapping> mappings;
                    if (whole_transfer || byte_order_known) {
                        const bool big_endian = whole_transfer
                                                    ? false
                                                    : *load_owner->second->memory_big_endian;
                        const auto source_byte_offset = big_endian
                                                            ? source_bytes - component.source_byte_offset -
                                                                  component.size_bytes
                                                            : component.source_byte_offset;
                        const auto destination_byte_offset = big_endian
                                                                 ? destination_bytes -
                                                                       component.destination_byte_offset -
                                                                       component.size_bytes
                                                                 : component.destination_byte_offset;
                        mappings = linear_mappings(current.ranges, source_byte_offset * 8U,
                                                   destination_byte_offset * 8U, component.size_bytes * 8U,
                                                   whole_transfer
                                                       ? GlobalDfgValueFlowSemantics::exact_identity
                                                       : GlobalDfgValueFlowSemantics::extraction_or_composition,
                                                   whole_transfer
                                                       ? "Equal-width whole memory transfer preserves scalar bit identity"
                                                       : "Memory fragment projected through explicit byte order",
                                                   forward);
                    } else {
                        for (const auto& range : current.ranges) {
                            if (forward) {
                                const auto begin = std::min(range.begin_bit, *source_width);
                                const auto end = std::min(range.end_bit, *source_width);
                                if (begin < end)
                                    mappings.push_back(Mapping{{begin, end}, {0U, *load_width},
                                                               GlobalDfgValueFlowSemantics::unresolved_dependency,
                                                               GlobalDfgValueFlowPrecision::unresolved,
                                                               "Partial memory projection needs explicit target byte order"});
                            } else {
                                const auto begin = std::min(range.begin_bit, *load_width);
                                const auto end = std::min(range.end_bit, *load_width);
                                if (begin < end)
                                    mappings.push_back(Mapping{{0U, *source_width}, {begin, end},
                                                               GlobalDfgValueFlowSemantics::unresolved_dependency,
                                                               GlobalDfgValueFlowPrecision::unresolved,
                                                               "Partial memory projection needs explicit target byte order"});
                            }
                        }
                    }
                    if (mappings.empty())
                        continue;
                    auto witnesses = store_witnesses;
                    if (alternative.value.memory_components.size() > 1U && !selected_route)
                        witnesses.clear();
                    auto guard = join_guard(current.guard, alternative.guard);
                    if (selected_route)
                        guard = join_guard(guard, selected_route->guard);
                    // Memory resolution has exact reaching-store provenance; the coarser dependency slice may mark
                    // that same known-address edge as May, so retain the resolver's Must fact only when it names it.
                    const bool exact_store_is_in_resolver_provenance =
                        component.source_store && alternative.certainty == GlobalDfgProofState::must &&
                        std::ranges::find(alternative.provenance, *component.source_store) !=
                            alternative.provenance.end();
                    const bool route_is_proven = !selected_route ||
                                                 selected_route->certainty == GlobalDfgProofState::must ||
                                                 exact_store_is_in_resolver_provenance;
                    const auto certainty = alternative.certainty == GlobalDfgProofState::must && route_is_proven
                                               ? current.certainty
                                               : GlobalDfgProofState::may;
                    for (auto& mapping : mappings) {
                        if (mapping.precision == GlobalDfgValueFlowPrecision::unresolved) {
                            result.incomplete = true;
                            if (result.incomplete_reason.empty())
                                result.incomplete_reason = "memory_byte_order_unavailable";
                        }
                        add_transition(component.source_value, load_flow.output, std::move(mapping),
                                      load_flow.operation, {}, GlobalDfgValueFlowRole::payload, guard, certainty,
                                      selected_route ? selected_route->call_chain : current.call_chain, pending,
                                      witnesses);
                    }
                }
                if (is_selected_load_output && alternative.value.memory_reaches_entry) {
                    for (const auto& range : current.ranges) {
                        Mapping unknown{{0U, 0U}, range,
                                        GlobalDfgValueFlowSemantics::unresolved_dependency,
                                        GlobalDfgValueFlowPrecision::unresolved,
                                        "Uncovered memory bytes retain the incoming function memory state"};
                        add_transition({}, load_flow.output, std::move(unknown), load_flow.operation, {},
                                       GlobalDfgValueFlowRole::payload,
                                       join_guard(current.guard, alternative.guard), GlobalDfgProofState::unknown,
                                       current.call_chain, pending);
                    }
                    result.incomplete = true;
                    if (result.incomplete_reason.empty())
                        result.incomplete_reason = load_flow.resolution.incomplete_reason.empty()
                                                       ? "unresolved_memory_content_range"
                                                       : load_flow.resolution.incomplete_reason;
                }
            }
            if (is_selected_load_output && load_flow.resolution.has_unresolved_remainder) {
                result.incomplete = true;
                if (result.incomplete_reason.empty())
                    result.incomplete_reason = load_flow.resolution.incomplete_reason.empty()
                                                   ? "unresolved_memory_content_range"
                                                   : load_flow.resolution.incomplete_reason;
                for (const auto& range : current.ranges) {
                    Mapping unresolved{{0U, 0U}, range,
                                       GlobalDfgValueFlowSemantics::unresolved_dependency,
                                       GlobalDfgValueFlowPrecision::unresolved,
                                       "The load has an unresolved memory alternative"};
                    add_transition({}, load_flow.output, std::move(unresolved), load_flow.operation, {},
                                   GlobalDfgValueFlowRole::payload, current.guard,
                                   GlobalDfgProofState::unknown, current.call_chain, pending);
                }
            }
        }

        /// Represents one still-hidden operation point while composing a CALL/RETURN relation path.
        /// @param endpoint Next canonical operation or value reached along one resolver-produced path.
        /// @param guard Conjunction of the guards seen along the path so far.
        /// @param certainty Least proof state among the path's call-boundary edges.
        /// @param call_chain Ordered, deduplicated invocation identities carried by those edges.
        /// @param witnesses Canonical operation nodes retained as evidence for the collapsed relation.
        struct CallBoundaryTrace final {
            /// Current path endpoint; operation endpoints are traversal-only and never become synthetic values.
            GlobalDfgNodeRef endpoint;
            /// Path predicate accumulated without discarding unknown guard information.
            std::string guard;
            /// Path confidence accumulated independently from range-map precision.
            GlobalDfgProofState certainty{GlobalDfgProofState::must};
            /// Call-site route identifying which invocation chain established the relation.
            std::vector<GlobalDfgCallSiteId> call_chain;
            /// CALL, CALLIND, or tail-call operations explaining this transparent boundary transition.
            std::vector<GlobalDfgNodeRef> witnesses;
        };
        /// Accepts only graph edges whose contracts represent an interprocedural machine-state relation.
        /// @param kind Canonical dependency edge category being considered for a hidden call relay.
        /// @return True for argument, call-effect, or return-continuation edges only.
        const auto is_call_relation = [](GlobalDfgEdgeKind kind) {
            return kind == GlobalDfgEdgeKind::call_argument_binding || kind == GlobalDfgEdgeKind::call_effect ||
                   kind == GlobalDfgEdgeKind::return_continuation;
        };
        /// Combines certainty while preserving the distinction between a possible path and unknown proof.
        /// @param left Certainty accumulated before the edge.
        /// @param right Certainty attached to the new edge.
        /// @return Must only when both pieces are Must; otherwise May or Unknown as appropriate.
        const auto join_certainty = [](GlobalDfgProofState left, GlobalDfgProofState right) {
            using recode::core::contracts::GlobalDfgProofState;
            if (left == GlobalDfgProofState::unknown || right == GlobalDfgProofState::unknown)
                return GlobalDfgProofState::unknown;
            if (left == GlobalDfgProofState::may || right == GlobalDfgProofState::may)
                return GlobalDfgProofState::may;
            if (left == GlobalDfgProofState::proven_no || right == GlobalDfgProofState::proven_no)
                return GlobalDfgProofState::proven_no;
            return GlobalDfgProofState::must;
        };
        /// Adds one edge's guard, call-site path, confidence, and operation evidence to a bounded trace.
        /// @param trace Current partial interprocedural relation path.
        /// @param edge Canonical slice edge being appended.
        /// @return Updated path state with all non-value evidence retained.
        const auto append_call_evidence = [&](CallBoundaryTrace trace, const GlobalDfgSliceEdge& edge) {
            trace.guard = join_guard(trace.guard, edge.guard);
            trace.certainty = join_certainty(trace.certainty, edge.certainty);
            for (const auto& site : edge.call_chain)
                if (std::ranges::find(trace.call_chain, site) == trace.call_chain.end())
                    trace.call_chain.push_back(site);
            for (const auto* endpoint : {&edge.dependency, &edge.dependent})
                if (endpoint->is_operation &&
                    std::ranges::find(trace.witnesses, *endpoint) == trace.witnesses.end())
                    trace.witnesses.push_back(*endpoint);
            return trace;
        };

        // The slice may route a return through one or more CALL operation nodes, especially through transit-only
        // functions. Collapse only those resolver-labeled edges into one value-to-value transition; retain every
        // original CALL operation as a witness and never invent an operation-output SSA value for the relay.
        std::vector<CallBoundaryTrace> boundary_pending;
        for (const auto& edge : raw_slice.edges) {
            if (!is_call_relation(edge.kind))
                continue;
            const auto& from = forward ? edge.dependency : edge.dependent;
            const auto& to = forward ? edge.dependent : edge.dependency;
            if (from == current.value && to != current.value)
                boundary_pending.push_back(append_call_evidence(
                    CallBoundaryTrace{to, current.guard, current.certainty, current.call_chain, {}}, edge));
        }
        std::set<std::string> boundary_visited;
        while (!boundary_pending.empty()) {
            auto trace = std::move(boundary_pending.back());
            boundary_pending.pop_back();
            std::string trace_key = function_key(trace.endpoint.function) + "/" +
                                    std::to_string(trace.endpoint.graph_version) + "/" +
                                    std::to_string(trace.endpoint.id) + "/" +
                                    (trace.endpoint.is_operation ? "op/" : "value/") + trace.guard + "/" +
                                    std::to_string(static_cast<unsigned>(trace.certainty));
            for (const auto& site : trace.call_chain)
                trace_key += "/c" + std::to_string(site.size()) + ":" + site;
            for (const auto& witness : trace.witnesses)
                trace_key += "/w" + function_key(witness.function) + ":" + std::to_string(witness.id);
            if (!boundary_visited.insert(std::move(trace_key)).second)
                continue;
            if (boundary_visited.size() > policy.query.maximum_visited_states) {
                result.incomplete = true;
                if (result.incomplete_reason.empty())
                    result.incomplete_reason = "value_flow_call_boundary_budget";
                break;
            }
            if (trace.endpoint.is_operation) {
                for (const auto& edge : raw_slice.edges) {
                    if (!is_call_relation(edge.kind))
                        continue;
                    const auto& from = forward ? edge.dependency : edge.dependent;
                    const auto& to = forward ? edge.dependent : edge.dependency;
                    if (from == trace.endpoint && to != trace.endpoint)
                        boundary_pending.push_back(append_call_evidence(
                            CallBoundaryTrace{to, trace.guard, trace.certainty, trace.call_chain,
                                              trace.witnesses}, edge));
                }
                continue;
            }

            const auto& source = forward ? current.value : trace.endpoint;
            const auto& destination = forward ? trace.endpoint : current.value;
            if (source == destination)
                continue;
            const auto source_graph = functions_.find(function_key(source.function));
            const auto destination_graph = functions_.find(function_key(destination.function));
            if (source_graph == functions_.end() || destination_graph == functions_.end())
                continue;
            const auto source_value = find_value(*source_graph->second, source.id);
            const auto destination_value = find_value(*destination_graph->second, destination.id);
            const auto source_width = source_value == source_graph->second->values.end()
                                          ? std::nullopt : checked_width(source_value->storage);
            const auto destination_width = destination_value == destination_graph->second->values.end()
                                               ? std::nullopt : checked_width(destination_value->storage);
            if (!source_width || !destination_width)
                continue;
            // Direct call-effect edges can already connect a callee value to its caller result without carrying an
            // explicit slice frame. Recover the owning CALL from the persistent call-effect value so the compact
            // transition still has an auditable call-site route and canonical P-code witness.
            const auto remember_call_site = [&](const std::optional<GlobalDfgCallSiteId>& site) {
                if (!site)
                    return;
                if (std::ranges::find(trace.call_chain, *site) == trace.call_chain.end())
                    trace.call_chain.push_back(*site);
                const auto located = locate_call_locked(*site);
                if (located.boundary && located.graph) {
                    const GlobalDfgNodeRef call_witness{located.graph->function, located.graph->graph_version,
                                                        located.boundary->operation, true};
                    if (std::ranges::find(trace.witnesses, call_witness) == trace.witnesses.end())
                        trace.witnesses.push_back(call_witness);
                }
            };
            const auto call_site_candidates = trace.call_chain;
            for (const auto& site : call_site_candidates)
                remember_call_site(std::optional<GlobalDfgCallSiteId>{site});
            remember_call_site(destination_value->call_site);
            remember_call_site(source_value->call_site);
            const auto boundary_candidates = trace.witnesses;
            for (const auto& witness : boundary_candidates) {
                if (!witness.is_operation)
                    continue;
                const auto call_owner = functions_.find(function_key(witness.function));
                if (call_owner == functions_.end() || call_owner->second->graph_version != witness.graph_version)
                    continue;
                const auto boundary = std::ranges::find(call_owner->second->call_boundaries, witness.id,
                                                        &GlobalDfgCallBoundary::operation);
                if (boundary != call_owner->second->call_boundaries.end())
                    remember_call_site(std::optional<GlobalDfgCallSiteId>{boundary->id});
            }
            if (*source_width == *destination_width) {
                auto mappings = linear_mappings(current.ranges, 0U, 0U, *source_width,
                                                GlobalDfgValueFlowSemantics::exact_identity,
                                                "Resolved interprocedural path carries selected value bits unchanged",
                                                forward);
                for (auto& mapping : mappings)
                    add_transition(source, destination, std::move(mapping), {}, {},
                                   GlobalDfgValueFlowRole::payload, trace.guard, trace.certainty,
                                   trace.call_chain, pending, trace.witnesses);
            } else {
                for (const auto& range : current.ranges) {
                    Mapping mapping{forward ? GlobalDfgBitRange{std::min(range.begin_bit, *source_width),
                                                                std::min(range.end_bit, *source_width)}
                                            : GlobalDfgBitRange{0U, *source_width},
                                    forward ? GlobalDfgBitRange{0U, *destination_width}
                                            : GlobalDfgBitRange{std::min(range.begin_bit, *destination_width),
                                                                std::min(range.end_bit, *destination_width)},
                                    GlobalDfgValueFlowSemantics::unresolved_dependency,
                                    GlobalDfgValueFlowPrecision::unresolved,
                                    "Call boundary widths differ; no reviewed subrange map is available"};
                    add_transition(source, destination, std::move(mapping), {}, {},
                                   GlobalDfgValueFlowRole::payload, trace.guard, trace.certainty,
                                   trace.call_chain, pending, trace.witnesses);
                }
                result.incomplete = true;
                if (result.incomplete_reason.empty())
                    result.incomplete_reason = "unmapped_call_range";
            }
        }
    }

    /// Orders data references deterministically across function revisions and operation/value namespaces.
    /// @param left First stable graph node.
    /// @param right Second stable graph node.
    /// @return True when left sorts before right.
    const auto node_less = [](const GlobalDfgNodeRef& left, const GlobalDfgNodeRef& right) {
        const auto left_function = function_key(left.function);
        const auto right_function = function_key(right.function);
        if (left_function != right_function)
            return left_function < right_function;
        if (left.graph_version != right.graph_version)
            return left.graph_version < right.graph_version;
        if (left.is_operation != right.is_operation)
            return left.is_operation < right.is_operation;
        return left.id < right.id;
    };
    std::ranges::sort(result.nodes, node_less);
    result.nodes.erase(std::unique(result.nodes.begin(), result.nodes.end()), result.nodes.end());
    std::ranges::sort(result.transitions, [&](const auto& left, const auto& right) {
        if (left.source && right.source && *left.source != *right.source)
            return node_less(*left.source, *right.source);
        if (left.source.has_value() != right.source.has_value())
            return left.source.has_value();
        if (left.destination != right.destination)
            return node_less(left.destination, right.destination);
        const auto range_key = [](const auto& ranges) {
            std::string key;
            for (const auto& range : ranges)
                key += std::to_string(range.begin_bit) + ":" + std::to_string(range.end_bit) + ";";
            return key;
        };
        if (range_key(left.destination_ranges) != range_key(right.destination_ranges))
            return range_key(left.destination_ranges) < range_key(right.destination_ranges);
        if (left.semantics != right.semantics)
            return left.semantics < right.semantics;
        return left.guard < right.guard;
    });
    return result;
}

} // namespace recode::services::global_dfg::detail

export namespace recode::services::global_dfg {

/// Implements the standalone type-independent interprocedural Low P-code graph service.
/// @param options Optional service-wide ABI defaults; per-function inputs may override them.
/// @return One service instance with project-local graph, target, and reverse-caller indexes.
[[nodiscard]] std::shared_ptr<recode::core::contracts::IGlobalDataFlowService> make_global_dfg_service(
    recode::core::contracts::GlobalDfgServiceOptions options = {}) {
    return std::make_shared<recode::services::global_dfg::detail::GlobalDataFlowService>(std::move(options));
}

/// Provides a concrete service type for stack allocation and focused service tests.
using GlobalDataFlowService = recode::services::global_dfg::detail::GlobalDataFlowService;

} // namespace recode::services::global_dfg
