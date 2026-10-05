// Module purpose: This module turns the registry's supported alternatives into a deterministic, explainable local
// selection. It enforces one candidate per stable subject, required-reference and recipe closure, hard user pins,
// scoped evidence, and explicit holes before any compatibility consumer adopts a selected view.
export module recode.runtime.hypotheses.resolver;

import std;
import recode.core;
import recode.runtime.hypotheses.store;
import recode.runtime.telemetry;

export namespace recode::runtime::hypotheses {

/// Identifies one requested interpretation subject that could not be selected coherently.
struct ResolutionIssue {
    /// Stable question anchor for the unresolved subject.
    core::SubjectRef subject;
    /// Deterministic explanation of why the subject has no selected candidate.
    std::string reason;
    /// Candidate IDs considered for this subject, including unsupported alternatives.
    std::vector<core::HypothesisId> candidates;
};

/// Supplies a bounded set of subjects and constraints for one local resolution pass.
struct ResolutionRequest {
    /// Applicability context; project-wide records also apply in a narrower context.
    core::ScopeRef scope;
    /// Subjects whose candidate interpretations should be selected.
    std::vector<core::SubjectRef> subjects;
    /// Exact user or policy selections that must be honored when their evidence is coherent.
    std::map<core::SubjectRef, core::HypothesisId> hard_pins;
    /// Uncalibrated integer ranking signals; equal scores use stable hypothesis ID order.
    std::map<core::HypothesisId, std::int64_t> ranking_scores;
    /// Versioned name of the deterministic candidate-ranking policy.
    std::string scoring_policy_version{"local-greedy-v1"};
    /// Maximum selected proof-closure size before a tentative branch is rejected.
    std::size_t maximum_selected_hypotheses{4096};
    /// Maximum sufficient-recipe alternatives inspected across the complete resolution request.
    std::size_t maximum_recipe_attempts{16384};
};

/// Captures one immutable resolution result and the exact local read set used to derive it.
struct ResolutionResult {
    /// Deterministic content-derived resolution hypothesis, including selected IDs and explicit holes.
    core::HypothesisRecord resolution_hypothesis;
    /// At most one selected interpretation for each subject in the resolved proof closure.
    std::map<core::SubjectRef, core::HypothesisId> selected_by_subject;
    /// One coherent sufficient recipe chosen for each selected hypothesis.
    std::map<core::HypothesisId, core::DerivationId> chosen_derivations;
    /// Subjects that remain unresolved because no candidate has a coherent supported closure.
    std::vector<ResolutionIssue> holes;
    /// Stable digest-shaped key of the requested subjects, candidates, support alternatives, scope, and policy.
    std::string input_fingerprint;
};

namespace resolver_detail {

/// Appends a length-prefixed component so arbitrary subject text cannot make read-set keys ambiguous.
/// @param destination Canonical input or resolution payload being built.
/// @param component One independently framed string value.
void append_component(std::string& destination, std::string_view component) {
    const auto length = static_cast<std::uint64_t>(component.size());
    for (unsigned shift = 0; shift < 64U; shift += 8U)
        destination.push_back(static_cast<char>((length >> shift) & 0xffU));
    destination.append(component);
}

} // namespace resolver_detail

/// Resolves a bounded subject set without changing registry knowledge or withdrawing losing alternatives.
/// A resolution is returned as immutable hypothesis data; durable promotion and project publication belong to a
/// later event-backed commit boundary.
class HypothesisResolver final {
public:
    /// Borrows the registry whose immutable alternatives and current support activations are queried.
    /// @param store Registry that owns the candidates and support recipes for the resolver lifetime.
    explicit HypothesisResolver(const HypothesisStore& store) : store_(store) {}

    /// Selects a deterministic, proof-coherent partial interpretation for the request.
    /// @param request Subject set, applicability scope, ranking signals, hard pins, and work bound.
    /// @return Resolution hypothesis with selected candidate/recipe closure and explicit holes, or an input error.
    [[nodiscard]] core::Result<ResolutionResult> resolve(ResolutionRequest request) const {
        telemetry::Span span{"hypothesis.resolver.resolve", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "hypothesis"};
        if (request.scoring_policy_version.empty() || request.maximum_selected_hypotheses == 0 ||
            request.maximum_recipe_attempts == 0) {
            const auto error = core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "A resolution requires a policy version and positive proof-closure and recipe-search limits",
                "Provide a stable policy version and non-zero selected-hypothesis and recipe-attempt limits.");
            span.fail("Resolution request is incomplete");
            return std::unexpected(error);
        }
        std::vector<core::SubjectRef> pinned_subjects;
        pinned_subjects.reserve(request.hard_pins.size());
        for (const auto& [subject, _] : request.hard_pins)
            pinned_subjects.push_back(subject);
        request.subjects.insert(request.subjects.end(), pinned_subjects.begin(), pinned_subjects.end());
        std::ranges::sort(request.subjects);
        request.subjects.erase(std::unique(request.subjects.begin(), request.subjects.end()), request.subjects.end());
        if (request.subjects.empty()) {
            const auto error =
                core::Error::make(core::DiagnosticCode::invalid_argument, "A resolution needs at least one subject",
                                  "Request one or more stable subjects or pin an exact subject candidate.");
            span.fail("Resolution subject set is empty");
            return std::unexpected(error);
        }

        const auto view = store_.read_view();
        const auto eligible_values = view.eligible_hypotheses();
        const std::set<core::HypothesisId> eligible{eligible_values.begin(), eligible_values.end()};
        std::map<core::HypothesisId, std::vector<core::DerivationRecord>> recipes_by_conclusion;
        for (const auto& recipe_id : view.eligible_derivations()) {
            if (auto recipe = view.get_derivation(recipe_id))
                recipes_by_conclusion[recipe->conclusion].push_back(std::move(*recipe));
        }
        for (auto& [_, recipes] : recipes_by_conclusion)
            std::ranges::sort(recipes, {}, &core::DerivationRecord::id);

        // The resolver's read set is the requested candidate partitions plus proof dependencies they inspect.
        std::set<core::HypothesisId> read_hypotheses;
        std::set<core::DerivationId> read_derivations;
        std::deque<core::HypothesisId> pending;
        std::map<core::SubjectRef, std::vector<core::HypothesisId>> candidates_by_subject;
        for (const auto& subject : request.subjects) {
            auto candidates = view.for_subject(subject);
            candidates_by_subject.emplace(subject, candidates);
            for (const auto& candidate : candidates)
                if (read_hypotheses.insert(candidate).second)
                    pending.push_back(candidate);
        }
        for (const auto& [_, pinned] : request.hard_pins)
            if (read_hypotheses.insert(pinned).second)
                pending.push_back(pinned);
        while (!pending.empty()) {
            const auto id = std::move(pending.front());
            pending.pop_front();
            const auto record = view.get(id);
            if (!record)
                continue;
            for (const auto& required : record->identity.required_references)
                if (read_hypotheses.insert(required).second)
                    pending.push_back(required);
            if (const auto recipes = recipes_by_conclusion.find(id); recipes != recipes_by_conclusion.end()) {
                for (const auto& recipe : recipes->second) {
                    read_derivations.insert(recipe.id);
                    for (const auto& premise : recipe.premises)
                        if (read_hypotheses.insert(premise).second)
                            pending.push_back(premise);
                }
            }
        }

        SelectionState selected;
        std::vector<ResolutionIssue> holes;
        auto recipe_attempts_remaining = request.maximum_recipe_attempts;
        bool recipe_search_exhausted{};
        for (const auto& subject : request.subjects) {
            const auto pin = request.hard_pins.find(subject);
            if (const auto already = selected.by_subject.find(subject); already != selected.by_subject.end()) {
                if (pin != request.hard_pins.end() && pin->second != already->second)
                    holes.push_back(make_issue(subject, "A required proof conflicts with the hard-pinned candidate.",
                                               candidates_by_subject[subject]));
                continue;
            }

            auto candidates = candidates_by_subject[subject];
            std::ranges::sort(candidates, [&](const auto& left, const auto& right) {
                const auto left_score = request.ranking_scores.contains(left) ? request.ranking_scores.at(left) : 0;
                const auto right_score = request.ranking_scores.contains(right) ? request.ranking_scores.at(right) : 0;
                if (left_score != right_score)
                    return left_score > right_score;
                return left < right;
            });
            if (pin != request.hard_pins.end()) {
                const auto pinned_candidate = view.get(pin->second);
                if (!pinned_candidate || pinned_candidate->identity.subject != subject) {
                    holes.push_back(
                        make_issue(subject, "The hard pin does not identify a registered candidate for this subject.",
                                   std::move(candidates)));
                    continue;
                }
                if (try_select(pin->second, request, view, eligible, recipes_by_conclusion, recipe_attempts_remaining,
                               recipe_search_exhausted, selected)) {
                    continue;
                }
                holes.push_back(make_issue(
                    subject,
                    recipe_search_exhausted
                        ? "The hard-pinned candidate's proof search exceeded the recipe-attempt limit."
                        : "The hard-pinned candidate is missing, unsupported, out of scope, over the proof-closure "
                          "bound, or conflicts with selected proof closure.",
                    std::move(candidates)));
                continue;
            }

            bool chosen{};
            for (const auto& candidate : candidates) {
                SelectionState attempt = selected;
                if (try_select(candidate, request, view, eligible, recipes_by_conclusion, recipe_attempts_remaining,
                               recipe_search_exhausted, attempt)) {
                    selected = std::move(attempt);
                    chosen = true;
                    break;
                }
                if (recipe_search_exhausted)
                    break;
            }
            if (!chosen)
                holes.push_back(make_issue(subject,
                                           recipe_search_exhausted
                                               ? "Recipe search reached its configured attempt limit before a coherent "
                                                 "proof closure was found."
                                               : "No supported candidate has a coherent in-scope proof closure.",
                                           std::move(candidates)));
        }

        std::ranges::sort(holes, {}, &ResolutionIssue::subject);
        const auto fingerprint =
            make_input_fingerprint(request, view, eligible, candidates_by_subject, read_hypotheses, read_derivations);
        auto identity = make_resolution_identity(request, selected, holes, fingerprint);
        ResolutionResult result{core::HypothesisRecord::create(std::move(identity)), std::move(selected.by_subject),
                                std::move(selected.chosen_recipes), std::move(holes), fingerprint};
        span.attribute("recode.hypothesis.selected_count",
                       static_cast<std::int64_t>(result.selected_by_subject.size()));
        span.attribute("recode.hypothesis.hole_count", static_cast<std::int64_t>(result.holes.size()));
        const auto recipe_attempts_used =
            static_cast<std::int64_t>(request.maximum_recipe_attempts - recipe_attempts_remaining);
        span.attribute("recode.hypothesis.recipe_attempts_used", recipe_attempts_used);
        span.attribute("recode.hypothesis.search_budget_exhausted", recipe_search_exhausted);
        span.result(result.holes.empty() ? "complete" : "partial");
        telemetry::log(
            telemetry::Severity::info, "hypothesis",
            result.holes.empty() ? "Resolved all requested hypothesis subjects"
                                 : "Published a partial hypothesis resolution with explicit holes",
            std::array{telemetry::Field{"recode.hypothesis.selected_count",
                                        static_cast<std::int64_t>(result.selected_by_subject.size())},
                       telemetry::Field{"recode.hypothesis.hole_count", static_cast<std::int64_t>(result.holes.size())},
                       telemetry::Field{"recode.hypothesis.recipe_attempts_used", recipe_attempts_used},
                       telemetry::Field{"recode.hypothesis.search_budget_exhausted", recipe_search_exhausted}});
        return result;
    }

private:
    /// Stores one candidate set while a recursive recipe branch is being checked.
    struct SelectionState {
        /// Candidate selected for each subject in this tentative proof closure.
        std::map<core::SubjectRef, core::HypothesisId> by_subject;
        /// Exact candidate IDs already admitted to the tentative closure.
        std::set<core::HypothesisId> selected;
        /// Sufficient recipe selected for each candidate in the tentative closure.
        std::map<core::HypothesisId, core::DerivationId> chosen_recipes;
        /// Candidates whose recipe closure is currently being explored.
        std::set<core::HypothesisId> resolving;
    };

    /// Returns whether a record's declaration scope is valid in the requested context.
    /// @param declared Scope carried by the immutable candidate or support recipe.
    /// @param requested Scope requested by the selected-program view.
    [[nodiscard]] static bool scope_matches(const core::ScopeRef& declared, const core::ScopeRef& requested) {
        return declared.empty() || declared == requested;
    }

    /// Creates a stable issue row without leaking runtime slots or unordered traversal order.
    /// @param subject Subject that could not be resolved.
    /// @param reason Deterministic reason suitable for a bounded diagnostic/report.
    /// @param candidates Candidate identities considered at this subject.
    [[nodiscard]] static ResolutionIssue make_issue(core::SubjectRef subject, std::string reason,
                                                    std::vector<core::HypothesisId> candidates) {
        std::ranges::sort(candidates);
        candidates.erase(std::unique(candidates.begin(), candidates.end()), candidates.end());
        return ResolutionIssue{std::move(subject), std::move(reason), std::move(candidates)};
    }

    /// Adds one exact hypothesis only when an eligible, in-scope recipe closes coherently.
    /// @param id Candidate whose mandatory references and one sufficient recipe must be selected.
    /// @param request Ranking/pin context that must constrain every required proof dependency.
    /// @param view Consistent registry state held for the complete resolver pass.
    /// @param eligible IDs currently having grounded support and valid required references.
    /// @param recipes_by_conclusion Active grounded recipes grouped by their immutable output.
    /// @param recipe_attempts_remaining Global search budget shared across candidate and recipe alternatives.
    /// @param recipe_search_exhausted Set when another in-scope recipe needs examination after the budget reaches zero.
    /// @param state Tentative selected set updated only when one full recipe branch succeeds.
    [[nodiscard]] bool
    try_select(const core::HypothesisId& id, const ResolutionRequest& request, const HypothesisReadView& view,
               const std::set<core::HypothesisId>& eligible,
               const std::map<core::HypothesisId, std::vector<core::DerivationRecord>>& recipes_by_conclusion,
               std::size_t& recipe_attempts_remaining, bool& recipe_search_exhausted, SelectionState& state) const {
        auto attempt = state;
        if (!select_recursive(id, request, view, eligible, recipes_by_conclusion, recipe_attempts_remaining,
                              recipe_search_exhausted, attempt))
            return false;
        state = std::move(attempt);
        return true;
    }

    /// Searches deterministic recipe alternatives while rejecting subject conflicts and recursive cycles.
    /// @param id Exact candidate that must be added to the current closure.
    /// @param request Ranking/pin context that constrains dependencies.
    /// @param view Consistent registry state held for the complete resolver pass.
    /// @param eligible IDs that pass the registry's current grounded-support computation.
    /// @param recipes_by_conclusion Active grounded recipes indexed by the proposition they support.
    /// @param recipe_attempts_remaining Global search budget shared across candidate and recipe alternatives.
    /// @param recipe_search_exhausted Set when another in-scope recipe needs examination after the budget reaches zero.
    /// @param state Tentative closure to update when one complete recipe succeeds.
    [[nodiscard]] bool
    select_recursive(const core::HypothesisId& id, const ResolutionRequest& request, const HypothesisReadView& view,
                     const std::set<core::HypothesisId>& eligible,
                     const std::map<core::HypothesisId, std::vector<core::DerivationRecord>>& recipes_by_conclusion,
                     std::size_t& recipe_attempts_remaining, bool& recipe_search_exhausted,
                     SelectionState& state) const {
        if (state.resolving.contains(id))
            return false;
        if (state.selected.contains(id))
            return true;
        if (!eligible.contains(id) || state.selected.size() >= request.maximum_selected_hypotheses)
            return false;
        const auto record = view.get(id);
        if (!record || !scope_matches(record->identity.scope, request.scope))
            return false;
        if (const auto pin = request.hard_pins.find(record->identity.subject);
            pin != request.hard_pins.end() && pin->second != id)
            return false;
        if (const auto selected = state.by_subject.find(record->identity.subject);
            selected != state.by_subject.end() && selected->second != id)
            return false;
        const auto candidate_recipes = recipes_by_conclusion.find(id);
        if (candidate_recipes == recipes_by_conclusion.end())
            return false;

        state.selected.insert(id);
        state.by_subject[record->identity.subject] = id;
        state.resolving.insert(id);
        for (const auto& recipe : candidate_recipes->second) {
            if (!scope_matches(recipe.scope, request.scope))
                continue;
            if (recipe_attempts_remaining == 0) {
                recipe_search_exhausted = true;
                return false;
            }
            --recipe_attempts_remaining;
            auto branch = state;
            auto dependencies = recipe.premises;
            dependencies.insert(dependencies.end(), record->identity.required_references.begin(),
                                record->identity.required_references.end());
            std::ranges::sort(dependencies);
            dependencies.erase(std::unique(dependencies.begin(), dependencies.end()), dependencies.end());
            bool coherent = true;
            for (const auto& dependency : dependencies) {
                if (!select_recursive(dependency, request, view, eligible, recipes_by_conclusion,
                                      recipe_attempts_remaining, recipe_search_exhausted, branch)) {
                    coherent = false;
                    break;
                }
            }
            if (coherent) {
                branch.resolving.erase(id);
                branch.chosen_recipes[id] = recipe.id;
                state = std::move(branch);
                return true;
            }
        }
        return false;
    }

    /// Produces a deterministic read-set key that changes with requested alternatives or grounded support routes.
    /// @param request Resolution inputs and policy.
    /// @param view Consistent registry state from which recipe identities are obtained.
    /// @param eligible Currently grounded hypothesis identities.
    /// @param candidates_by_subject Candidate partitions captured for requested subjects.
    /// @param read_hypotheses Exact candidate and dependency IDs inspected by this pass.
    /// @param read_derivations Grounded recipe IDs reachable from those hypotheses.
    [[nodiscard]] static std::string make_input_fingerprint(
        const ResolutionRequest& request, const HypothesisReadView& view, const std::set<core::HypothesisId>& eligible,
        const std::map<core::SubjectRef, std::vector<core::HypothesisId>>& candidates_by_subject,
        const std::set<core::HypothesisId>& read_hypotheses, const std::set<core::DerivationId>& read_derivations) {
        std::string canonical;
        resolver_detail::append_component(canonical, "recode.resolution.input.v1");
        resolver_detail::append_component(canonical, request.scope.value());
        resolver_detail::append_component(canonical, request.scoring_policy_version);
        resolver_detail::append_component(canonical, std::to_string(request.maximum_selected_hypotheses));
        resolver_detail::append_component(canonical, std::to_string(request.maximum_recipe_attempts));
        for (const auto& subject : request.subjects)
            resolver_detail::append_component(canonical, subject.value());
        for (const auto& [subject, pin] : request.hard_pins) {
            resolver_detail::append_component(canonical, subject.value());
            resolver_detail::append_component(canonical, pin.value());
        }
        // Scores for other subjects never participate in this decision, so they must not invalidate its identity.
        std::set<core::HypothesisId> ranked_candidates;
        for (const auto& [_, candidates] : candidates_by_subject)
            ranked_candidates.insert(candidates.begin(), candidates.end());
        for (const auto& [id, score] : request.ranking_scores)
            if (ranked_candidates.contains(id)) {
                resolver_detail::append_component(canonical, id.value());
                resolver_detail::append_component(canonical, std::to_string(score));
            }
        for (const auto& [subject, candidates] : candidates_by_subject) {
            resolver_detail::append_component(canonical, subject.value());
            for (const auto& candidate : candidates) {
                resolver_detail::append_component(canonical, candidate.value());
                resolver_detail::append_component(canonical, eligible.contains(candidate) ? "eligible" : "unsupported");
            }
        }
        for (const auto& id : read_hypotheses) {
            resolver_detail::append_component(canonical, id.value());
            resolver_detail::append_component(canonical, eligible.contains(id) ? "eligible" : "unsupported");
        }
        for (const auto& id : read_derivations) {
            resolver_detail::append_component(canonical, id.value());
            if (const auto recipe = view.get_derivation(id)) {
                resolver_detail::append_component(canonical, recipe->conclusion.value());
                resolver_detail::append_component(canonical, recipe->scope.value());
                for (const auto& premise : recipe->premises)
                    resolver_detail::append_component(canonical, premise.value());
            }
        }
        return core::hypothesis_id_for(canonical).value();
    }

    /// Encodes selected choices and holes as the meaning-bearing payload of the resolution hypothesis.
    /// @param request Scope and policy version whose selection is being recorded.
    /// @param selected Coherent selected set and recipe choices.
    /// @param holes Explicit unresolved subjects and candidate alternatives.
    /// @param input_fingerprint Stable key for the request's relevant candidate/support read set.
    [[nodiscard]] static core::HypothesisIdentity make_resolution_identity(const ResolutionRequest& request,
                                                                           const SelectionState& selected,
                                                                           std::span<const ResolutionIssue> holes,
                                                                           std::string_view input_fingerprint) {
        std::string payload;
        resolver_detail::append_component(payload, "recode.resolution.payload.v1");
        resolver_detail::append_component(payload, request.scoring_policy_version);
        resolver_detail::append_component(payload, input_fingerprint);
        for (const auto& [subject, id] : selected.by_subject) {
            resolver_detail::append_component(payload, subject.value());
            resolver_detail::append_component(payload, id.value());
        }
        for (const auto& [hypothesis, recipe] : selected.chosen_recipes) {
            resolver_detail::append_component(payload, hypothesis.value());
            resolver_detail::append_component(payload, recipe.value());
        }
        for (const auto& issue : holes) {
            resolver_detail::append_component(payload, issue.subject.value());
            resolver_detail::append_component(payload, issue.reason);
            for (const auto& candidate : issue.candidates)
                resolver_detail::append_component(payload, candidate.value());
        }
        std::vector<core::HypothesisId> selected_ids;
        selected_ids.reserve(selected.selected.size());
        selected_ids.insert(selected_ids.end(), selected.selected.begin(), selected.selected.end());
        return core::HypothesisIdentity{"ResolutionHypothesis:v1",
                                        core::SubjectRef{"resolution-scope:" + request.scope.value()},
                                        std::move(payload), request.scope, std::move(selected_ids)};
    }

    /// Registry whose immutable proposition and sufficient-recipe identities are resolved.
    const HypothesisStore& store_;
};

} // namespace recode::runtime::hypotheses
