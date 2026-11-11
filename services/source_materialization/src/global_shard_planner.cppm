// Module purpose: Assigns new global declarations to stable append-only generated source header shards.
// It consumes a bounded symbol/layout snapshot and performs no project query, persistence, or source publication.
export module recode.services.source_materialization.global_shard_planner;

import recode.core;
import std;

export namespace recode::services::source_materialization {

namespace core = recode::core;

/// Plans stable assignments for canonical globals not already owned by project or legacy file state.
class GlobalShardPlanner final {
public:
    /// Keeps existing ownership fixed and appends new declarations in address/name order.
    [[nodiscard]] static core::Result<core::SourceMaterializationGlobalShardPlan>
    plan(core::SourceMaterializationGlobalShardPlanRequest request) {
        constexpr std::size_t maximum_candidates = 1000000U;
        if (request.maximum_candidates == 0U || request.maximum_candidates > maximum_candidates ||
            request.candidate_count > request.maximum_candidates || request.maximum_members_per_shard == 0U ||
            (request.candidate_count != 0U && !request.visit_candidates))
            return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                               "Global shard candidates exceed the configured budget", {}});

        if (request.existing_member_counts.empty())
            request.existing_member_counts.emplace(0U, 0U);
        for (const auto& [shard, count] : request.existing_member_counts) {
            static_cast<void>(shard);
            if (count > request.maximum_members_per_shard)
                return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                                   "Existing global shard exceeds its configured capacity", {}});
        }

        std::vector<const core::GeneratedGlobalSymbol*> unassigned_candidates;
        unassigned_candidates.reserve(request.candidate_count);
        std::size_t visited_candidates{};
        bool invalid_candidate{};
        if (request.visit_candidates)
            request.visit_candidates([&](const core::GeneratedGlobalSymbol& symbol) {
                ++visited_candidates;
                if (symbol.id.empty()) {
                    invalid_candidate = true;
                    return;
                }
                if ((request.is_alias && request.is_alias(symbol.id)) ||
                    (request.has_indexed_owner && request.has_indexed_owner(symbol.id)) ||
                    (request.has_legacy_file_owner && request.has_legacy_file_owner(symbol.id)))
                    return;
                unassigned_candidates.push_back(std::addressof(symbol));
            });
        if (invalid_candidate || visited_candidates != request.candidate_count)
            return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                               "Global shard candidate snapshot is incomplete or invalid", {}});

        std::ranges::sort(unassigned_candidates, [](const auto* left, const auto* right) {
            return std::tie(left->space, left->address, left->name, left->id) <
                   std::tie(right->space, right->address, right->name, right->id);
        });

        auto active_shard = request.existing_member_counts.rbegin()->first;
        if (active_shard == std::numeric_limits<std::size_t>::max() && !unassigned_candidates.empty())
            return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                               "No additional global shard index is available", {}});
        auto next_shard = active_shard + 1U;

        core::SourceMaterializationGlobalShardPlan result;
        result.assignments.reserve(unassigned_candidates.size());
        for (const auto* symbol : unassigned_candidates) {
            if (request.existing_member_counts[active_shard] >= request.maximum_members_per_shard) {
                if (next_shard == std::numeric_limits<std::size_t>::max())
                    return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                                       "No additional global shard index is available", {}});
                active_shard = next_shard++;
            }
            result.assignments.push_back({symbol, active_shard});
            ++request.existing_member_counts[active_shard];
        }
        return result;
    }
};

} // namespace recode::services::source_materialization
