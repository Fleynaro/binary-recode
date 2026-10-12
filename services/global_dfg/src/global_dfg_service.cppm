// Module purpose: This module owns immutable function-local Low P-code graphs and mutable virtual call-target links.
// It supplies thread-safe demand-driven register, stack, memory, guard, slice, context, and discriminator queries
// while keeping late target discovery out of the canonical per-function DFG and CFG.
export module recode.service.global_dfg;

import std;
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
    /// True while a target or effect alternative remains outside the listed candidates.
    bool residual_unknown{true};
    /// Revision incremented whenever candidate membership or completeness changes.
    std::uint64_t version{};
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
    /// Constructs an empty project-scoped analysis service with no native decompiler dependency.
    GlobalDataFlowService() = default;

    /// Builds and publishes one immutable local graph from the supplied Low P-code snapshot.
    /// @param input Function metadata, decoded instruction flow, and raw Low P-code machine facts.
    /// @return Immutable graph handle or a typed input/build diagnostic.
    [[nodiscard]] Result<std::shared_ptr<const GlobalDfgLocalGraph>>
    build_function(const GlobalDfgFunctionInput& input) override {
        telemetry::Span span{"global_dfg.service.build_function", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        const auto graph_version = reserve_graph_version(input.body_revision);
        auto revision_input = input;
        revision_input.body_revision = graph_version;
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
            discard_orphaned_target_sets_locked();
            rebuild_reverse_callers_locked();
        }
        span.attribute("recode.global_dfg.graph_version", static_cast<std::int64_t>(graph->graph_version));
        span.attribute("recode.global_dfg.function_operation_count",
                       static_cast<std::int64_t>(graph->operations.size()));
        span.attribute("recode.global_dfg.function_call_count",
                       static_cast<std::int64_t>(graph->call_boundaries.size()));
        span.attribute("recode.global_dfg.invalidated_call_target_set_count",
                       static_cast<std::int64_t>(invalidated_target_set_count));
        span.result("ok");
        telemetry::log(telemetry::Severity::info, "global_dfg", "Function-local graph published",
                       std::array{telemetry::Field{"recode.global_dfg.graph_version",
                                                   static_cast<std::int64_t>(graph->graph_version)},
                                  telemetry::Field{"recode.global_dfg.operation_count",
                                                   static_cast<std::int64_t>(graph->operations.size())},
                                  telemetry::Field{"recode.global_dfg.call_count",
                                                   static_cast<std::int64_t>(graph->call_boundaries.size())},
                                  telemetry::Field{"recode.global_dfg.invalidated_call_target_set_count",
                                                   static_cast<std::int64_t>(invalidated_target_set_count)}});
        return graph;
    }

    /// Removes one graph and its call links from the project-local service index.
    /// @param function Stable identity of the local graph to remove.
    /// @return Success when the graph existed and its links were removed.
    /// @errors Returns resource_unavailable when no graph with this exact identity is installed.
    [[nodiscard]] Result<void> remove_function(const FunctionKey& function) override {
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
        discard_orphaned_target_sets_locked();
        rebuild_reverse_callers_locked();
        span.result("ok");
        return {};
    }

    /// Returns one immutable local graph by stable function identity.
    /// @param function Stable identity of the graph to find.
    /// @return Immutable graph handle or a typed missing-resource diagnostic.
    [[nodiscard]] Result<std::shared_ptr<const GlobalDfgLocalGraph>>
    get_local_graph(const FunctionKey& function) const override {
        telemetry::Span span{"global_dfg.service.get_local_graph", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        std::shared_lock lock{mutex_};
        const auto found = functions_.find(function_key(function));
        if (found == functions_.end()) {
            auto error = Error::make(DiagnosticCode::resource_unavailable,
                                     "Global DFG function graph is not installed",
                                     "Build the function from its Low P-code snapshot before querying it.");
            span.fail(error, "get_local_graph");
            return std::unexpected(std::move(error));
        }
        span.attribute("recode.global_dfg.graph_version", static_cast<std::int64_t>(found->second->graph_version));
        span.result("ok");
        return found->second;
    }

    /// Publishes a candidate set for one call without rebuilding its owning local graph.
    /// @param call_site Stable call-boundary identity returned by the local graph.
    /// @param candidates Candidate target functions, retained as one coherent target-set revision.
    /// @param residual_unknown_target True unless the supplied target set is proven exhaustive.
    /// @return New call-specific target-set revision.
    /// @errors Returns resource_unavailable when the call site is not installed.
    [[nodiscard]] Result<std::uint64_t>
    update_call_targets(std::string_view call_site, std::vector<FunctionKey> candidates,
                        bool residual_unknown_target) override {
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
        auto& target_set = target_sets_[std::string{call_site}];
        target_set.candidates = std::move(unique_candidates);
        target_set.residual_unknown = residual_unknown_target;
        target_set.version = ++next_target_revision_;
        rebuild_reverse_callers_locked();
        span.attribute("recode.global_dfg.candidate_count",
                       static_cast<std::int64_t>(target_set.candidates.size()));
        span.attribute("recode.global_dfg.residual_unknown_target", target_set.residual_unknown);
        span.attribute("recode.global_dfg.target_set_version", static_cast<std::int64_t>(target_set.version));
        span.event("global_dfg.call_targets_published");
        span.result("ok");
        telemetry::log(telemetry::Severity::info, "global_dfg", "Call target relation was published",
                       std::array{telemetry::Field{"recode.global_dfg.candidate_count",
                                                   static_cast<std::int64_t>(target_set.candidates.size())},
                                  telemetry::Field{"recode.global_dfg.residual_unknown_target",
                                                   target_set.residual_unknown},
                                  telemetry::Field{"recode.global_dfg.target_set_version",
                                                   static_cast<std::int64_t>(target_set.version)}});
        return target_set.version;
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
        std::set<std::string> active_calls;
        auto result = resolve_local_locked(*found->second, point, location, policy, active_calls, 0U);
        if (!result) {
            span.fail(result.error(), "resolve_value_at");
            return std::unexpected(result.error());
        }
        span.attribute("recode.global_dfg.alternative_count",
                       static_cast<std::int64_t>(result->alternatives.size()));
        span.attribute("recode.global_dfg.visited_states", static_cast<std::int64_t>(result->visited_states));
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
        std::shared_lock lock{mutex_};
        const auto call = locate_call_locked(call_site);
        if (!call.boundary) {
            auto error = missing_call_error();
            span.fail(error, "resolve_call_input");
            return std::unexpected(std::move(error));
        }
        std::set<std::string> active_calls;
        auto result = resolve_call_input_locked(call, callee_location, policy, active_calls, 0U);
        if (!result) {
            span.fail(result.error(), "resolve_call_input");
            return std::unexpected(result.error());
        }
        span.attribute("recode.global_dfg.alternative_count",
                       static_cast<std::int64_t>(result->alternatives.size()));
        span.attribute("recode.global_dfg.unresolved", result->has_unresolved_remainder);
        span.result(result->has_unresolved_remainder ? "partial" : "ok");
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
        std::shared_lock lock{mutex_};
        const auto call = locate_call_locked(call_site);
        if (!call.boundary) {
            auto error = missing_call_error();
            span.fail(error, "resolve_call_output");
            return std::unexpected(std::move(error));
        }
        std::set<std::string> active_calls;
        auto result = resolve_call_output_locked(call, caller_location, policy, active_calls, 0U);
        span.attribute("recode.global_dfg.alternative_count",
                       static_cast<std::int64_t>(result.alternatives.size()));
        span.attribute("recode.global_dfg.unresolved", result.has_unresolved_remainder);
        span.result(result.has_unresolved_remainder ? "partial" : "ok");
        return result;
    }

    /// Queries whether raw local operations consume a function's incoming storage bits.
    /// @param function Function whose local input behavior is summarized.
    /// @param storage Exact storage slice being classified.
    /// @return Conservative local May/Must/Unknown classification independent of call targets.
    [[nodiscard]] Result<GlobalDfgProofState>
    local_may_read_input(const FunctionKey& function, StorageLocation storage) const override {
        telemetry::Span span{"global_dfg.query.local_input_summary", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        std::shared_lock lock{mutex_};
        const auto found = functions_.find(function_key(function));
        if (found == functions_.end()) {
            auto error = missing_function_error();
            span.fail(error, "local_input_summary");
            return std::unexpected(std::move(error));
        }
        const auto state = local_input_state(*found->second, storage);
        span.attribute("recode.global_dfg.input_proof", proof_name(state));
        span.result("ok");
        return state;
    }

    /// Queries local and transit consumers through the current call-target snapshot.
    /// @param function Function whose effective input behavior is summarized.
    /// @param storage Exact storage slice being classified.
    /// @param policy Explicit call-depth and state budgets.
    /// @return May, proven-no, or unknown without creating transit-only local entries.
    [[nodiscard]] Result<GlobalDfgProofState>
    effective_may_read_input(const FunctionKey& function, StorageLocation storage,
                             GlobalDfgQueryPolicy policy = {}) const override {
        telemetry::Span span{"global_dfg.query.effective_input_summary", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        std::shared_lock lock{mutex_};
        if (!functions_.contains(function_key(function))) {
            auto error = missing_function_error();
            span.fail(error, "effective_input_summary");
            return std::unexpected(std::move(error));
        }
        std::set<std::string> active_functions;
        const auto result = effective_input_locked(function, storage, policy, active_functions, 0U);
        span.attribute("recode.global_dfg.input_proof", proof_name(result));
        span.result(result == GlobalDfgProofState::unknown ? "partial" : "ok");
        return result;
    }

    /// Returns the local CFG condition for one machine operation.
    /// @param function Function graph containing the operation.
    /// @param operation Stable local operation identity.
    /// @return Local guard kept separate from every caller-specific path condition.
    [[nodiscard]] Result<GlobalDfgGuardResult>
    get_local_guard(const FunctionKey& function, GlobalDfgId operation) const override {
        telemetry::Span span{"global_dfg.query.local_guard", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        std::shared_lock lock{mutex_};
        const auto found = functions_.find(function_key(function));
        if (found == functions_.end()) {
            auto error = missing_function_error();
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

    /// Traverses local definitions and matched incoming call boundaries to dependency origins.
    /// @param origin Local node from which dependency origins are requested.
    /// @param policy Explicit state, call-depth, and alias budgets.
    /// @return Matched-context nodes with a truncation marker when the query budget is exhausted.
    [[nodiscard]] GlobalDfgSliceResult
    backward_slice(GlobalDfgSliceOrigin origin, GlobalDfgQueryPolicy policy = {}) const override {
        telemetry::Span span{"global_dfg.query.backward_slice", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        std::shared_lock lock{mutex_};
        auto result = slice_locked(std::move(origin), policy, false);
        span.attribute("recode.global_dfg.slice_node_count", static_cast<std::int64_t>(result.nodes.size()));
        span.attribute("recode.global_dfg.slice_edge_count", static_cast<std::int64_t>(result.edges.size()));
        span.attribute("recode.global_dfg.visited_states", static_cast<std::int64_t>(result.visited_states));
        span.attribute("recode.global_dfg.incomplete", result.incomplete);
        span.result(result.incomplete ? "partial" : "ok");
        return result;
    }

    /// Traverses local SSA uses and known call targets to possible consumers.
    /// @param origin Local node from which dependent consumers are requested.
    /// @param policy Explicit state, call-depth, and alias budgets.
    /// @return Matched-context nodes with a truncation marker when the query budget is exhausted.
    [[nodiscard]] GlobalDfgSliceResult
    forward_slice(GlobalDfgSliceOrigin origin, GlobalDfgQueryPolicy policy = {}) const override {
        telemetry::Span span{"global_dfg.query.forward_slice", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        std::shared_lock lock{mutex_};
        auto result = slice_locked(std::move(origin), policy, true);
        span.attribute("recode.global_dfg.slice_node_count", static_cast<std::int64_t>(result.nodes.size()));
        span.attribute("recode.global_dfg.slice_edge_count", static_cast<std::int64_t>(result.edges.size()));
        span.attribute("recode.global_dfg.visited_states", static_cast<std::int64_t>(result.visited_states));
        span.attribute("recode.global_dfg.incomplete", result.incomplete);
        span.result(result.incomplete ? "partial" : "ok");
        return result;
    }

    /// Finds reverse-indexed caller contexts while retaining the callee's local guard.
    /// @param function Function containing the queried access.
    /// @param memory_access Stable local memory access identity.
    /// @param policy Context count and call traversal budgets.
    /// @return Context-specific caller predicates and conservative object-binding status.
    [[nodiscard]] Result<std::vector<GlobalDfgContextualAccess>>
    find_contexts_of_access(const FunctionKey& function, GlobalDfgId memory_access,
                            GlobalDfgContextSearchPolicy policy = {}) const override {
        telemetry::Span span{"global_dfg.query.contextual_access", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        std::shared_lock lock{mutex_};
        const auto found = functions_.find(function_key(function));
        if (found == functions_.end()) {
            auto error = missing_function_error();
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
        const auto local_guard = found->second->operation_guards.find(access->operation);
        std::vector<GlobalDfgContextualAccess> results;
        std::vector<std::pair<std::string, std::vector<GlobalDfgCallSiteId>>> pending{{function_key(function), {}}};
        std::set<std::string> visited;
        while (!pending.empty() && results.size() < policy.maximum_contexts) {
            auto [callee_key, chain] = std::move(pending.back());
            pending.pop_back();
            if (chain.size() >= policy.query.maximum_call_depth)
                continue;
            const auto incoming = incoming_calls_.find(callee_key);
            if (incoming == incoming_calls_.end())
                continue;
            for (const auto& site : incoming->second) {
                const auto owner = locate_call_locked(site);
                if (!owner.boundary)
                    continue;
                const auto [candidate_targets, residual_target, target_revision] =
                    target_keys_locked(site, *owner.boundary);
                static_cast<void>(target_revision);
                if (std::ranges::find(candidate_targets, callee_key) == candidate_targets.end())
                    continue;
                const auto state_key = callee_key + "/" + site;
                if (!visited.insert(state_key).second)
                    continue;
                auto context_chain = chain;
                context_chain.push_back(site);
                const auto guard = owner.graph->operation_guards.find(owner.boundary->operation);
                std::string caller_guard = guard == owner.graph->operation_guards.end()
                                               ? "unknown"
                                               : guard->second.expression;
                bool binding_unresolved = residual_target || guard == owner.graph->operation_guards.end() ||
                                          !guard->second.complete;
                bool object_binding_proven = false;
                if (access->normalized_base) {
                    std::set<std::string> active_calls;
                    const auto mapped_base = resolve_call_input_locked(
                        owner, GlobalDfgLocation{*access->normalized_base, false, {}}, policy.query, active_calls,
                        context_chain.size());
                    if (!mapped_base) {
                        binding_unresolved = true;
                    } else {
                        binding_unresolved = binding_unresolved || mapped_base->has_unresolved_remainder;
                        for (const auto& alternative : mapped_base->alternatives) {
                            if (!alternative.value.storage)
                                continue;
                            const auto& caller_base = *alternative.value.storage;
                            bool guarded_tag_read = false;
                            for (const auto& candidate_access : owner.graph->memory_accesses) {
                                if (candidate_access.is_write || !candidate_access.normalized_base ||
                                    *candidate_access.normalized_base != caller_base ||
                                    !candidate_access.content_value)
                                    continue;
                                const auto loaded_value = std::ranges::find(
                                    owner.graph->values, *candidate_access.content_value, &GlobalDfgValue::id);
                                if (loaded_value == owner.graph->values.end() || !loaded_value->storage ||
                                    caller_guard.find(storage_key(*loaded_value->storage)) == std::string::npos)
                                    continue;
                                guarded_tag_read = true;
                                binding_unresolved = binding_unresolved ||
                                    memory_observation_may_be_stale(*owner.graph, candidate_access,
                                                                    owner.boundary->operation);
                            }
                            object_binding_proven = object_binding_proven ||
                                                    (caller_base == *access->normalized_base && guarded_tag_read);
                        }
                    }
                }
                results.push_back(GlobalDfgContextualAccess{
                    function, memory_access, context_chain, caller_guard,
                    local_guard == found->second->operation_guards.end() ? GlobalDfgGuardResult{}
                                                                          : local_guard->second,
                    object_binding_proven, binding_unresolved});
                if (results.size() >= policy.maximum_contexts)
                    break;
                pending.emplace_back(function_key(owner.graph->function), std::move(context_chain));
            }
        }
        const bool context_budget = !pending.empty();
        span.attribute("recode.global_dfg.context_count", static_cast<std::int64_t>(results.size()));
        span.attribute("recode.global_dfg.context_budget_hit", context_budget);
        span.result(context_budget ? "partial" : "ok");
        return results;
    }

    /// Finds local tag comparisons that guard field accesses through the same machine-derived base expression.
    /// @param candidate Base storage and byte range defining the object-family search.
    /// @param policy Explicit state, context, and alias budgets.
    /// @return Evidence with operation provenance; shared field layout remains a hypothesis only.
    [[nodiscard]] GlobalDfgDiscriminatorEvidenceResult
    analyze_discriminator(GlobalDfgObjectFamilyCandidate candidate, GlobalDfgQueryPolicy policy = {}) const override {
        telemetry::Span span{"global_dfg.query.analyze_discriminator", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        std::shared_lock lock{mutex_};
        GlobalDfgDiscriminatorEvidenceResult result;
        const auto found = functions_.find(function_key(candidate.function));
        if (found == functions_.end() || candidate.end_field_offset <= candidate.first_field_offset) {
            result.incomplete = true;
            span.result("partial");
            return result;
        }
        const auto& graph = *found->second;
        std::size_t examined = 0U;
        for (const auto& field_access : graph.memory_accesses) {
            if (examined++ >= policy.maximum_visited_states) {
                result.incomplete = true;
                break;
            }
            if (!field_access.normalized_base || *field_access.normalized_base != candidate.base_storage ||
                !field_access.normalized_offset || *field_access.normalized_offset < candidate.first_field_offset ||
                *field_access.normalized_offset >= candidate.end_field_offset)
                continue;
            const auto field_guard = graph.operation_guards.find(field_access.operation);
            if (field_guard == graph.operation_guards.end())
                continue;
            for (const auto& branch : graph.operations) {
                if (branch.low_pcode.opcode != PcodeOpcode::cbranch || branch.low_pcode.inputs.size() < 2U)
                    continue;
                const auto condition = branch.low_pcode.inputs[1];
                const auto comparison = std::ranges::find_if(graph.operations, [&](const GlobalDfgOperation& operation) {
                    return operation.low_pcode.output && *operation.low_pcode.output == condition &&
                           (operation.low_pcode.opcode == PcodeOpcode::int_equal ||
                            operation.low_pcode.opcode == PcodeOpcode::int_not_equal ||
                            operation.low_pcode.opcode == PcodeOpcode::int_sless ||
                            operation.low_pcode.opcode == PcodeOpcode::int_less);
                });
                if (comparison == graph.operations.end() || comparison->low_pcode.inputs.size() < 2U)
                    continue;
                const auto& left = comparison->low_pcode.inputs[0];
                const auto& right = comparison->low_pcode.inputs[1];
                const StorageLocation* tag_value = nullptr;
                std::optional<std::uint64_t> constant;
                if (left.space.name() == "const") {
                    constant = left.offset;
                    tag_value = &right;
                } else if (right.space.name() == "const") {
                    constant = right.offset;
                    tag_value = &left;
                }
                if (!tag_value)
                    continue;
                const auto tag_load = std::ranges::find_if(graph.operations, [&](const GlobalDfgOperation& operation) {
                    return operation.low_pcode.opcode == PcodeOpcode::load && operation.low_pcode.output &&
                           *operation.low_pcode.output == *tag_value;
                });
                if (tag_load == graph.operations.end())
                    continue;
                const auto tag_access = std::ranges::find_if(graph.memory_accesses, [&](const auto& access) {
                    return access.operation == tag_load->id;
                });
                if (tag_access == graph.memory_accesses.end() || !tag_access->normalized_base ||
                    *tag_access->normalized_base != candidate.base_storage)
                    continue;
                const auto tag_token = storage_key(*tag_value);
                if (field_guard->second.expression.find(tag_token) == std::string::npos)
                    continue;
                if (memory_observation_may_be_stale(graph, *tag_access, field_access.operation)) {
                    // Keep the historical branch fact available in the CFG, but do not interpret a later field
                    // read as evidence that the old discriminator value still occupies memory.
                    result.incomplete = true;
                    continue;
                }
                const auto constant_text = "const:" + std::to_string(*constant) + ":";
                const auto relation = comparison->low_pcode.opcode == PcodeOpcode::int_not_equal ? " != "
                                      : comparison->low_pcode.opcode == PcodeOpcode::int_sless ? " <s "
                                      : comparison->low_pcode.opcode == PcodeOpcode::int_less  ? " <u "
                                                                                              : " == ";
                const auto guard = tag_token + relation + constant_text;
                GlobalDfgDiscriminatorEvidence evidence;
                evidence.function = graph.function;
                evidence.field_access = field_access.id;
                evidence.discriminator_access = tag_access->id;
                evidence.discriminator_function = graph.function;
                evidence.discriminator_value = constant;
                evidence.discriminator_offset = tag_access->normalized_offset;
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
                static_cast<void>(guard);
                result.evidence.push_back(std::move(evidence));
            }

            // A locally unconditional access may still have caller-specific tag evidence. Translate only when the
            // callee's base register resolves to the exact caller storage that its guarded tag LOAD used.
            if (field_access.normalized_base) {
                const auto callers = incoming_calls_.find(function_key(graph.function));
                if (callers != incoming_calls_.end()) {
                    for (const auto& site : callers->second) {
                        if (examined++ >= policy.maximum_visited_states) {
                            result.incomplete = true;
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
                                    const bool reads_tag = inputs[0] == *tag_value->storage ||
                                                           inputs[1] == *tag_value->storage;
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
                                    const auto comparison_text = storage_key(inputs[0]) + relation +
                                                                 storage_key(inputs[1]);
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
            const auto access = std::ranges::find(graph.memory_accesses, evidence.field_access,
                                                  &GlobalDfgMemoryAccess::id);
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
        span.attribute("recode.global_dfg.evidence_incomplete", result.incomplete);
        span.result(result.incomplete ? "partial" : "ok");
        return result;
    }

private:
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

    /// Computes candidate keys and residual status from explicit target updates or direct machine targets.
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
            return {std::move(keys), residual, version};
        }
        if (boundary.direct_target) {
            const auto target_space = boundary_target_space_locked(site);
            for (const auto& [key, graph] : functions_) {
                if (graph->function.entry.space.name() == target_space &&
                    graph->function.entry.offset == *boundary.direct_target)
                    keys.push_back(key);
            }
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

    /// Rebuilds reverse caller indexes from direct targets and the current target-set snapshot.
    /// @return No value; all callers observe one lock-protected index revision after publication.
    void rebuild_reverse_callers_locked() {
        call_site_owners_.clear();
        incoming_calls_.clear();
        for (const auto& [caller_key, graph] : functions_) {
            static_cast<void>(caller_key);
            for (const auto& boundary : graph->call_boundaries) {
                call_site_owners_.insert_or_assign(boundary.id, function_key(graph->function));
                auto [targets, residual, version] = target_keys_locked(boundary.id, boundary);
                static_cast<void>(residual);
                static_cast<void>(version);
                for (const auto& target : targets)
                    incoming_calls_[target].push_back(boundary.id);
            }
        }
        for (auto& [target, sites] : incoming_calls_) {
            static_cast<void>(target);
            std::ranges::sort(sites);
            sites.erase(std::unique(sites.begin(), sites.end()), sites.end());
        }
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
                   current.value.detail == alternative.value.detail;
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
        for (const auto& block : graph.blocks) {
            const auto found = std::ranges::find(block.operations, operation);
            if (found != block.operations.end())
                return std::pair{block.id, static_cast<std::size_t>(std::distance(block.operations.begin(), found))};
        }
        return std::nullopt;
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
                                         point.position == GlobalDfgPointPosition::after);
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
                    const auto output = std::ranges::find(graph.values, *operation.output, &GlobalDfgValue::id);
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
        bool include_selected_operation) const {
        GlobalDfgResolutionResult result;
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
                const bool call_boundary = std::ranges::any_of(
                    graph.call_boundaries, [&](const GlobalDfgCallBoundary& boundary) {
                        return boundary.operation == operation_id;
                    });
                if (call_boundary) {
                    saw_unresolved_call = true;
                    auto alternative = unknown_alternative(graph.function, location.storage,
                                                           "call may modify the requested memory region");
                    alternative.guard = guarded_by_operation(point.guard, operation);
                    append_alternative(result, std::move(alternative));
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
                const bool absolute_query = location.storage.space.name() == "const";
                const bool stack_relative_query = location.storage.space.name() == "stack";
                std::optional<std::int64_t> stack_write_offset;
                if (stack_relative_query && graph.effect_profile && graph.effect_profile->stack_pointer &&
                    operation.inputs.size() > 1U) {
                    std::set<GlobalDfgId> active_values;
                    stack_write_offset = stack_expression_delta_locked(
                        graph, operation.inputs[1], *graph.effect_profile->stack_pointer, active_values);
                }
                const bool exact_absolute_address = absolute_query && address.space.name() == "const" &&
                                                    address.offset == location.storage.offset &&
                                                    write_size == location.storage.size;
                const bool exact_stack_address = stack_relative_query && stack_write_offset &&
                                                 location.storage.offset <= static_cast<std::uint64_t>(
                                                                                std::numeric_limits<std::int64_t>::max()) &&
                                                 *stack_write_offset ==
                                                     static_cast<std::int64_t>(location.storage.offset) &&
                                                 write_size == location.storage.size;
                const bool exact_address = exact_absolute_address || exact_stack_address;
                const StorageLocation write_interval{address.space, address.offset, write_size};
                const StorageLocation read_interval{address.space, location.storage.offset, location.storage.size};
                const bool constant_address = address.space.name() == "const";
                bool may_overlap = !absolute_query || !constant_address ||
                                   storage_overlaps(write_interval, read_interval);
                if (stack_relative_query) {
                    // Stack locations are frame-relative coordinates. Compare them only after proving the STORE
                    // address is an affine expression of the caller's entry SP; otherwise retain a may-alias path.
                    may_overlap = true;
                    if (stack_write_offset &&
                        location.storage.offset <= static_cast<std::uint64_t>(
                                                       std::numeric_limits<std::int64_t>::max())) {
                        const auto query_start = static_cast<std::int64_t>(location.storage.offset);
                        const auto write_end = checked_stack_add(*stack_write_offset,
                                                                 static_cast<std::int64_t>(write_size));
                        const auto query_end = checked_stack_add(query_start,
                                                                 static_cast<std::int64_t>(location.storage.size));
                        if (write_end && query_end)
                            may_overlap = *stack_write_offset < *query_end && query_start < *write_end;
                    }
                }
                if (exact_address) {
                    const auto value = std::ranges::find(graph.values, operation.inputs[2], &GlobalDfgValue::id);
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
    /// @return Exact signed byte displacement when the expression has one stack base and all PHI inputs agree.
    [[nodiscard]] std::optional<std::int64_t> stack_expression_delta_locked(
        const GlobalDfgLocalGraph& graph, GlobalDfgId value_id, const StorageLocation& stack_pointer,
        std::set<GlobalDfgId>& active_values) const {
        if (!active_values.insert(value_id).second)
            return std::nullopt;
        const auto value = std::ranges::find(graph.values, value_id, &GlobalDfgValue::id);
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
                const auto input_delta = stack_expression_delta_locked(graph, input, stack_pointer, active_values);
                if (!input_delta || (common_delta && *common_delta != *input_delta)) {
                    active_values.erase(value_id);
                    return std::nullopt;
                }
                common_delta = input_delta;
            }
            active_values.erase(value_id);
            return common_delta;
        }
        if (value->kind != GlobalDfgValueKind::operation_output || !value->defining_operation) {
            active_values.erase(value_id);
            return std::nullopt;
        }

        const auto operation = std::ranges::find(graph.operations, *value->defining_operation,
                                                 &GlobalDfgOperation::id);
        std::optional<std::int64_t> result;
        if (operation != graph.operations.end() && operation->low_pcode.opcode == PcodeOpcode::copy &&
            operation->inputs.size() == 1U) {
            result = stack_expression_delta_locked(graph, operation->inputs.front(), stack_pointer, active_values);
        } else if (operation != graph.operations.end() &&
                   (operation->low_pcode.opcode == PcodeOpcode::int_add ||
                    operation->low_pcode.opcode == PcodeOpcode::int_sub) &&
                   operation->inputs.size() == 2U) {
            const auto left = std::ranges::find(graph.values, operation->inputs[0], &GlobalDfgValue::id);
            const auto right = std::ranges::find(graph.values, operation->inputs[1], &GlobalDfgValue::id);
            if (left != graph.values.end() && right != graph.values.end()) {
                const auto left_constant = signed_constant(*left);
                const auto right_constant = signed_constant(*right);
                if (right_constant) {
                    const auto base_delta = stack_expression_delta_locked(graph, left->id, stack_pointer,
                                                                          active_values);
                    if (base_delta) {
                        result = operation->low_pcode.opcode == PcodeOpcode::int_add
                                     ? checked_stack_add(*base_delta, *right_constant)
                                     : checked_stack_subtract(*base_delta, *right_constant);
                    }
                }
                if (!result && operation->low_pcode.opcode == PcodeOpcode::int_add && left_constant) {
                    const auto base_delta = stack_expression_delta_locked(graph, right->id, stack_pointer,
                                                                           active_values);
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
        std::size_t call_depth) const {
        if (!call.graph || !call.boundary || !call.graph->effect_profile ||
            !call.graph->effect_profile->stack_pointer)
            return std::nullopt;
        const auto& stack_pointer = *call.graph->effect_profile->stack_pointer;
        auto state = resolve_local_locked(*call.graph,
                                          GlobalDfgProgramPoint{call.boundary->operation,
                                                               GlobalDfgPointPosition::before},
                                          GlobalDfgLocation{stack_pointer, false, {}}, policy, active_calls,
                                          call_depth);
        if (!state || state->has_unresolved_remainder || state->alternatives.empty())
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
                                                      active_values);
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
        auto mapped = callee_location;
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
            const auto delta = current_stack_delta_locked(call, policy, active_calls, call_depth);
            if (!delta) {
                GlobalDfgResolutionResult unknown;
                unknown.has_unresolved_remainder = true;
                unknown.incomplete_reason = "unknown_stack_pointer_transform";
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
                GlobalDfgResolutionResult unknown;
                unknown.has_unresolved_remainder = true;
                unknown.incomplete_reason = "unknown_stack_pointer_transform";
                append_alternative(unknown, unknown_alternative(
                                                call.graph->function, callee_location.storage,
                                                "mapped stack slot lies below the supported entry-frame range"));
                return unknown;
            }
            mapped.storage.offset = static_cast<std::uint64_t>(entry_relative_offset);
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
        auto result = resolve_local_locked(*call.graph,
                                           GlobalDfgProgramPoint{call.boundary->operation,
                                                                GlobalDfgPointPosition::before},
                                           mapped, policy, active_calls, call_depth);
        if (!result)
            return std::unexpected(result.error());
        for (auto& alternative : result->alternatives) {
            alternative.provenance.push_back(GlobalDfgNodeRef{call.graph->function, call.graph->graph_version,
                                                              call.boundary->operation, true});
        }
        return result;
    }

    /// Determines whether a known target leaves a requested storage slice untouched on modeled exits.
    /// @param function Candidate callee identity.
    /// @param storage Exact caller/callee storage slice queried.
    /// @return True only when complete local control flow contains no matching write or unknown nested call.
    [[nodiscard]] bool target_preserves_storage_locked(const FunctionKey& function,
                                                       const StorageLocation& storage) const {
        std::set<std::string> active_functions;
        return target_preserves_storage_locked(function, storage, active_functions);
    }

    /// Proves storage preservation through a bounded acyclic chain of complete nested call summaries.
    /// @param function Candidate callee identity.
    /// @param storage Exact caller/callee storage slice queried.
    /// @param active_functions Function identities currently being summarized recursively.
    /// @return True only when local writes and every nested target are proven to preserve the requested slice.
    [[nodiscard]] bool target_preserves_storage_locked(const FunctionKey& function, const StorageLocation& storage,
                                                       std::set<std::string>& active_functions) const {
        const auto key = function_key(function);
        if (!active_functions.insert(key).second)
            return false;
        const auto graph = functions_.find(function_key(function));
        if (graph == functions_.end() || graph->second->cfg_incomplete) {
            active_functions.erase(key);
            return false;
        }
        const auto& local = *graph->second;
        if (std::ranges::any_of(local.operations, [&](const GlobalDfgOperation& operation) {
                return operation.low_pcode.output && storage_overlaps(*operation.low_pcode.output, storage);
            })) {
            active_functions.erase(key);
            return false;
        }
        if (!local.call_boundaries.empty()) {
            if (!local.effect_profile || !local.effect_profile->convention_is_established ||
                !std::ranges::any_of(local.effect_profile->preserved_storage,
                                     [&](const StorageLocation& preserved_slice) {
                                         return storage_covers(preserved_slice, storage);
                                     }) ||
                std::ranges::any_of(local.effect_profile->volatile_storage,
                                    [&](const StorageLocation& volatile_slice) {
                                        return storage_overlaps(volatile_slice, storage);
                                    })) {
                active_functions.erase(key);
                return false;
            }
        }
        if (local.effect_profile && local.effect_profile->convention_is_established &&
            std::ranges::any_of(local.effect_profile->volatile_storage, [&](const StorageLocation& volatile_slice) {
                return storage_overlaps(volatile_slice, storage);
            })) {
            active_functions.erase(key);
            return false;
        }
        for (const auto& nested_call : local.call_boundaries) {
            const auto [nested_targets, residual, revision] = target_keys_locked(nested_call.id, nested_call);
            static_cast<void>(revision);
            if (nested_targets.empty() || residual) {
                active_functions.erase(key);
                return false;
            }
            for (const auto& nested_target_key : nested_targets) {
                const auto nested_target = functions_.find(nested_target_key);
                if (nested_target == functions_.end() ||
                    !target_preserves_storage_locked(nested_target->second->function, storage, active_functions)) {
                    active_functions.erase(key);
                    return false;
                }
            }
        }
        active_functions.erase(key);
        return true;
    }

    /// Produces call-output alternatives from the current target-set snapshot and established preservation facts.
    /// @param call Exact call boundary and immutable caller graph.
    /// @param location Caller storage slice requested after the operation.
    /// @param policy Bounded resolver policy.
    /// @param active_calls Call boundaries already active on the current query path.
    /// @param call_depth Current explicit summary depth.
    /// @return Candidate-specific register values, or conservative unknown memory effects until memory summaries exist.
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

        // Register clobber profiles do not describe Low P-code STORE effects. Reusing them for memory can return
        // an old caller constant after a known callee writes that address, so memory exits stay explicitly unknown
        // until a candidate-specific memory summary proves each reachable write or preservation path.
        if (location.memory_contents) {
            result.has_unresolved_remainder = true;
            result.incomplete_reason = "memory_effect_summary_unavailable";
            auto unknown = unknown_alternative(call.graph->function, location.storage,
                                               "callee memory effects are not summarized for this address");
            unknown.provenance.push_back(GlobalDfgNodeRef{call.graph->function, call.graph->graph_version,
                                                          call.boundary->operation, true});
            append_alternative(result, std::move(unknown));
            return result;
        }

        bool every_candidate_preserves = !target_keys.empty();
        for (const auto& target_key : target_keys) {
            const auto target = functions_.find(target_key);
            if (target == functions_.end() || !target_preserves_storage_locked(target->second->function,
                                                                                location.storage)) {
                every_candidate_preserves = false;
                result.has_unresolved_remainder = true;
                if (result.incomplete_reason.empty())
                    result.incomplete_reason = target == functions_.end() ? "candidate_graph_unavailable"
                                                                          : "candidate_may_modify_storage";
                append_alternative(result, unknown_alternative(call.graph->function, location.storage,
                                                               "candidate callee may overwrite requested storage"));
                continue;
            }
            auto input = resolve_local_locked(*call.graph,
                                              GlobalDfgProgramPoint{call.boundary->operation,
                                                                   GlobalDfgPointPosition::before},
                                              location, policy, active_calls, call_depth);
            if (!input) {
                every_candidate_preserves = false;
                result.has_unresolved_remainder = true;
                if (result.incomplete_reason.empty())
                    result.incomplete_reason = "preserved_input_lookup_failed";
                continue;
            }
            accumulate_nested_cost(input->visited_states);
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

    /// Computes local-plus-transit input consumption through a bounded, cycle-safe call-target dependency walk.
    /// @param function Function whose incoming storage is being summarized.
    /// @param storage Exact storage slice whose original bits must reach a consumer.
    /// @param policy State and call-depth budgets.
    /// @param active_functions Call graph nodes already on the recursion stack.
    /// @param depth Number of call boundaries already composed.
    /// @return May when a consumer is possible, ProvenNo when complete local and target facts exclude one, otherwise Unknown.
    [[nodiscard]] GlobalDfgProofState effective_input_locked(
        const FunctionKey& function, const StorageLocation& storage, const GlobalDfgQueryPolicy& policy,
        std::set<std::string>& active_functions, std::size_t depth) const {
        if (depth > policy.maximum_call_depth)
            return GlobalDfgProofState::unknown;
        const auto key = function_key(function);
        const auto graph_iterator = functions_.find(key);
        if (graph_iterator == functions_.end())
            return GlobalDfgProofState::unknown;
        const auto& graph = *graph_iterator->second;
        const auto local_state = local_input_state(graph, storage);
        if (!active_functions.insert(key).second)
            // A closed, fully known recursion cycle contributes no new positive input-consumption fact by itself.
            // Treating the active revisit as the least fixed-point value lets callers continue exploring other SCC
            // members for base consumers, while missing graphs, residual targets, and depth limits remain Unknown.
            return local_state == GlobalDfgProofState::must ? GlobalDfgProofState::may : local_state;
        if (local_state == GlobalDfgProofState::may || local_state == GlobalDfgProofState::must) {
            active_functions.erase(key);
            return GlobalDfgProofState::may;
        }
        bool saw_uncertain_call = local_state == GlobalDfgProofState::unknown;
        for (const auto& boundary : graph.call_boundaries) {
            std::set<std::string> active_calls;
            auto incoming = resolve_local_locked(graph,
                                                 GlobalDfgProgramPoint{boundary.operation,
                                                                      GlobalDfgPointPosition::before},
                                                 GlobalDfgLocation{storage, false, {}}, policy, active_calls, depth);
            if (!incoming || !std::ranges::any_of(incoming->alternatives, [&](const auto& alternative) {
                    return alternative.value.kind == GlobalDfgValueKind::local_entry &&
                           alternative.value.function && function_key(*alternative.value.function) == key;
                }))
                continue;
            const auto [targets, residual, version] = target_keys_locked(boundary.id, boundary);
            static_cast<void>(version);
            if (targets.empty() || residual)
                saw_uncertain_call = true;
            for (const auto& target_key : targets) {
                const auto target = functions_.find(target_key);
                if (target == functions_.end()) {
                    saw_uncertain_call = true;
                    continue;
                }
                const auto target_summary =
                    effective_input_locked(target->second->function, storage, policy, active_functions, depth + 1U);
                if (target_summary == GlobalDfgProofState::may || target_summary == GlobalDfgProofState::must) {
                    active_functions.erase(key);
                    return GlobalDfgProofState::may;
                }
                saw_uncertain_call = saw_uncertain_call || target_summary == GlobalDfgProofState::unknown;
            }
        }
        active_functions.erase(key);
        return saw_uncertain_call ? GlobalDfgProofState::unknown : GlobalDfgProofState::proven_no;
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
        };
        GlobalDfgSliceResult result;
        std::vector<SliceState> pending{{origin.function, origin.node, false, origin.is_operation, {}, 0U}};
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
                    return std::nullopt;
                node_id = entry->id;
                is_operation = false;
            }
            if (node_id == 0U)
                return std::nullopt;
            const bool exists = is_operation
                                    ? std::ranges::any_of(owner->second->operations, [&](const auto& operation) {
                                          return operation.id == node_id;
                                      })
                                    : std::ranges::any_of(owner->second->values, [&](const auto& value) {
                                          return value.id == node_id;
                                      });
            if (!exists)
                return std::nullopt;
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
                                     GlobalDfgProofState certainty) {
                const auto current_node = slice_node_ref(current);
                const auto next_node = slice_node_ref(next);
                if (current_node && next_node) {
                    GlobalDfgSliceEdge edge;
                    edge.dependency = forward ? *current_node : *next_node;
                    edge.dependent = forward ? *next_node : *current_node;
                    edge.kind = kind;
                    edge.guard = next.guard;
                    edge.certainty = certainty;
                    result.edges.push_back(std::move(edge));
                }
                pending.push_back(std::move(next));
            };
            std::string serialized_call_context;
            for (const auto& frame : current.call_context)
                serialized_call_context += std::to_string(frame.call_site.size()) + ":" + frame.call_site +
                                           std::to_string(frame.callee_key.size()) + ":" + frame.callee_key + ";";
            const auto visit_key = function_key(current.function) + "/" + std::to_string(current.node) + "/" +
                                   std::to_string(current.implicit) + "/" + std::to_string(current.is_operation) +
                                   "/" + (current.storage ? storage_key(*current.storage) : std::string{"-"}) + "/" +
                                   std::to_string(current.call_depth) + "/" + serialized_call_context + "/" +
                                   current.guard;
            if (!visited.insert(visit_key).second)
                continue;
            ++result.visited_states;
            if (graph.cfg_incomplete || graph.has_unmodeled_control_flow) {
                result.incomplete = true;
                if (result.incomplete_reason.empty())
                    result.incomplete_reason = graph.has_unmodeled_control_flow ? "unmodeled_local_control_flow"
                                                                                 : "incomplete_local_cfg";
            }
            if (!current.implicit)
                result.nodes.push_back(GlobalDfgNodeRef{graph.function, graph.graph_version, current.node,
                                                        current.is_operation});
            if (current.implicit) {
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
                            enqueue(SliceState{*alternative.value.function, 0U, true, false,
                                               current.storage, current.call_depth + 1U,
                                               caller_context, caller_guard},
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
                const auto operation = std::ranges::find(graph.operations, current.node, &GlobalDfgOperation::id);
                if (operation == graph.operations.end()) {
                    result.incomplete = true;
                    continue;
                }
                if (operation->memory_access) {
                    const auto access = std::ranges::find(graph.memory_accesses, *operation->memory_access,
                                                          &GlobalDfgMemoryAccess::id);
                    if (access == graph.memory_accesses.end()) {
                        result.incomplete = true;
                    } else if (!forward && operation->low_pcode.opcode == PcodeOpcode::load) {
                        // The ordered memory index is a may-dependence relation: retaining all prior writes avoids
                        // dropping a real store origin before a later alias or path refinement is available.
                        result.incomplete = result.incomplete || access->has_unknown_effect;
                        for (const auto prior_id : access->may_reach_accesses) {
                            const auto prior = std::ranges::find(graph.memory_accesses, prior_id,
                                                                 &GlobalDfgMemoryAccess::id);
                            if (prior != graph.memory_accesses.end() && prior->is_write)
                                enqueue(SliceState{graph.function, prior->operation, false, true, {},
                                                   current.call_depth, current.call_context, current.guard},
                                        GlobalDfgEdgeKind::memory_content, GlobalDfgProofState::may);
                        }
                        if (operation->low_pcode.inputs.size() < 2U) {
                            result.incomplete = true;
                        } else {
                            auto address = operation->low_pcode.inputs[1];
                            address.size = access->size_bytes;
                            std::set<std::string> active_calls;
                            auto contents = resolve_local_locked(
                                graph, GlobalDfgProgramPoint{operation->id, GlobalDfgPointPosition::before},
                                GlobalDfgLocation{address, true, access->memory_space}, policy, active_calls,
                                current.call_depth);
                            if (!contents) {
                                result.incomplete = true;
                            } else {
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
                    } else if (forward && operation->low_pcode.opcode == PcodeOpcode::store) {
                        result.incomplete = result.incomplete || access->has_unknown_effect;
                        for (const auto& later : graph.memory_accesses) {
                            if (!later.is_write &&
                                std::ranges::find(later.may_reach_accesses, access->id) !=
                                    later.may_reach_accesses.end())
                                enqueue(SliceState{graph.function, later.operation, false, true, {},
                                                   current.call_depth, current.call_context, current.guard},
                                        GlobalDfgEdgeKind::memory_content, GlobalDfgProofState::may);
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
                            const auto load = std::ranges::find(graph.operations, later.operation,
                                                                &GlobalDfgOperation::id);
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
                const auto value = std::ranges::find(graph.values, current.node, &GlobalDfgValue::id);
                if (value == graph.values.end()) {
                    result.incomplete = true;
                    continue;
                }
                if (forward) {
                    for (const auto& use : value->uses) {
                        if (use.consumer_is_value) {
                            auto use_guard = current.guard;
                            const auto consumer_value = std::ranges::find(graph.values, use.consumer,
                                                                          &GlobalDfgValue::id);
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
                            const auto consumer = std::ranges::find(graph.operations, use.consumer,
                                                                     &GlobalDfgOperation::id);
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
                                for (const auto& read : target->second->local_input_reads) {
                                    if (read.storage.space.name() == "unique" || read.storage.space.name() == "const")
                                        continue;
                                    std::set<std::string> input_calls;
                                    auto mapped = resolve_call_input_locked(
                                        caller_call, GlobalDfgLocation{read.storage, false, {}}, policy, input_calls,
                                        current.call_depth + 1U);
                                    if (!mapped) {
                                        result.incomplete = true;
                                        continue;
                                    }
                                    const auto entry = std::ranges::find_if(
                                        target->second->values, [&](const GlobalDfgValue& candidate) {
                                            return candidate.kind == GlobalDfgValueKind::local_entry &&
                                                   candidate.storage == read.storage;
                                        });
                                    if (entry == target->second->values.end()) {
                                        result.incomplete = true;
                                        continue;
                                    }
                                    for (const auto& binding : mapped->alternatives) {
                                        if (!binding.value.function ||
                                            function_key(*binding.value.function) != function_key(graph.function) ||
                                            binding.value.value_id != current.node)
                                            continue;
                                        const auto bound_guard = combine_guard(current.guard, binding.guard);
                                        if (bound_guard.starts_with("unknown"))
                                            result.incomplete = true;
                                        enqueue(SliceState{target->second->function, entry->id, false, false,
                                                           {}, current.call_depth + 1U,
                                                           enter_call(current, boundary.id, target_key),
                                                           bound_guard},
                                                GlobalDfgEdgeKind::call_argument_binding, binding.certainty);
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
                    if (value->storage && storage_space != "const" && storage_space != "unique") {
                        bool reaches_function_exit = false;
                        bool saw_function_exit = false;
                        for (const auto& block : graph.blocks) {
                            if (!block.successors.empty())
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
                                    if (returned == located.graph->values.end())
                                        continue;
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
                                        return_guard = combine_guard(return_guard, call_guard->second.expression);
                                    }
                                    enqueue(SliceState{located.graph->function, returned->id, false, false,
                                                       {}, current.call_depth + 1U, caller_context,
                                                       std::move(return_guard)},
                                            GlobalDfgEdgeKind::call_effect, GlobalDfgProofState::may);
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
                        bool found_exit = false;
                        for (const auto& block : target->second->blocks) {
                            if (!block.successors.empty())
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
                                const auto return_guard = combine_guard(current.guard, alternative.guard);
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
                                    // next implicit-entry expansion unwinds only this exact caller site.
                                    enqueue(SliceState{target->second->function, 0U, true, false,
                                                       value->storage, current.call_depth + 1U, context,
                                                       return_guard},
                                            GlobalDfgEdgeKind::call_effect, alternative.certainty);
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
                const auto operation = std::ranges::find(graph.operations, current.node, &GlobalDfgOperation::id);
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
                            for (const auto& read : target->second->local_input_reads) {
                                const auto entry = std::ranges::find_if(target->second->values, [&](const auto& item) {
                                    return item.kind == GlobalDfgValueKind::local_entry &&
                                           item.storage == read.storage;
                                });
                                if (entry != target->second->values.end())
                                    enqueue(SliceState{target->second->function, entry->id, false, false, {},
                                                       current.call_depth + 1U,
                                                       enter_call(current, call->id, target_key),
                                                       call_guard},
                                            GlobalDfgEdgeKind::call_argument_binding,
                                            GlobalDfgProofState::may);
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
            return left.certainty < right.certainty;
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
                                      left.certainty == right.certainty;
                           }),
                           result.edges.end());
        return result;
    }

    /// Lock protecting graph publication, target snapshots, and all cross-function indexes.
    mutable std::shared_mutex mutex_;
    /// Immutable function graphs indexed by canonical function identity.
    std::map<std::string, std::shared_ptr<const GlobalDfgLocalGraph>> functions_;
    /// Call-specific candidate sets whose revisions are independent from local graph IDs.
    std::unordered_map<std::string, CallTargetSet> target_sets_;
    /// Call-site identities mapped to their owning function graph key.
    std::unordered_map<std::string, std::string> call_site_owners_;
    /// Callee function keys mapped to only their indexed incoming call-site IDs.
    std::unordered_map<std::string, std::vector<std::string>> incoming_calls_;
    /// Process-local monotonically increasing graph revision allocator.
    std::atomic<std::uint64_t> next_graph_version_{1U};
    /// Monotonic target-set revision source independent from graph revisions.
    std::uint64_t next_target_revision_{};
};

} // namespace recode::services::global_dfg::detail

export namespace recode::services::global_dfg {

/// Implements the standalone type-independent interprocedural Low P-code graph service.
/// @return One service instance with project-local graph, target, and reverse-caller indexes.
[[nodiscard]] std::shared_ptr<recode::core::contracts::IGlobalDataFlowService> make_global_dfg_service() {
    return std::make_shared<recode::services::global_dfg::detail::GlobalDataFlowService>();
}

/// Provides a concrete service type for stack allocation and focused service tests.
using GlobalDataFlowService = recode::services::global_dfg::detail::GlobalDataFlowService;

} // namespace recode::services::global_dfg
