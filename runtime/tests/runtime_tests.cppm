// Module purpose: This module verifies worker context and event replay contracts, including symbol classification and
// import provenance; retained-payload closure; event-backed hypothesis support and scoped SameType snapshots; exact
// project-model read currentness; projection persistence; torn-tail recovery after injected write faults and abrupt
// child-process termination; and trigger coalescing across runtime boundaries.
module;

#include <gtest/gtest.h>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#endif

export module recode.runtime.tests;

import recode.core;
import recode.core.condition_expression;
import recode.runtime.event_bus;
import recode.runtime.event_store.log;
import recode.runtime.event_store.codec;
import recode.runtime.analysis.coalescer;
import recode.runtime.analysis.registry;
import recode.runtime.analysis.scheduler;
import recode.runtime.analysis.read_set_currentness;
import recode.runtime.hypotheses.store;
import recode.runtime.hypotheses.resolver;
import recode.runtime.projections.coordinator;
import recode.runtime.projections.software_model;
import recode.runtime.projections.software_model.query;
import recode.runtime.storage.sqlite_connection;
import recode.runtime.storage.projection;
import recode.runtime.storage.retained_blob_store;
import recode.runtime.telemetry;
import recode.runtime.workers.pool;
import std;

namespace recode::runtime::tests {
namespace {

/// Creates a canonical immutable proposition for registry tests without inventing process-local identity.
/// @param kind Versioned semantic proposition kind used by the scenario.
/// @param subject Stable question anchor shared by alternative candidates.
/// @param payload_key Canonical meaning-bearing payload used for identity.
/// @param scope Applicability scope for the proposition.
/// @param required_references Exact mandatory owners/references that must remain eligible.
[[nodiscard]] core::HypothesisRecord make_hypothesis(std::string kind, std::string subject, std::string payload_key,
                                                     std::string scope = {},
                                                     std::vector<core::HypothesisId> required_references = {}) {
    return core::HypothesisRecord::create(
        core::HypothesisIdentity{std::move(kind), core::SubjectRef{std::move(subject)}, std::move(payload_key),
                                 core::ScopeRef{std::move(scope)}, std::move(required_references)});
}

/// Commits one test event to a projection with deterministic sequence, checksum, and caller-owned event identity.
/// @param draft Valid state change created by the production event factory.
/// @param sequence Monotonic project sequence assigned to this fixture event.
/// @param event_id Unique stable event identity used by the projection's idempotency guard.
/// @return Complete event envelope ready for a direct projection apply call.
[[nodiscard]] core::events::EventEnvelope make_projection_test_envelope(core::events::EventDraft draft,
                                                                        std::uint64_t sequence, std::string event_id) {
    core::events::EventEnvelope event;
    event.event_id = core::EventId{std::move(event_id)};
    event.global_sequence = sequence;
    event.project = std::move(draft.project);
    event.aggregate_kind = std::move(draft.aggregate_kind);
    event.aggregate_id = std::move(draft.aggregate_id);
    event.event_type = std::move(draft.event_type);
    event.schema_version = draft.schema_version;
    event.created_at = sequence;
    event.correlation = std::move(draft.correlation);
    event.causation = std::move(draft.causation);
    event.source_service = std::move(draft.source_service);
    event.idempotency_key = std::move(draft.idempotency_key);
    event.payload_length = draft.payload.size();
    event.checksum = core::events::checksum(draft.payload);
    event.payload = std::move(draft.payload);
    return event;
}

/// Adds and activates one empty-premise recipe so a test proposition has independent root evidence.
/// @param store Registry that receives the proposition and its support.
/// @param record Immutable proposition to register and root-support.
/// @param recipe_key Stable test producer key for the root recipe.
/// @param activation_id One-shot support activation used by later withdrawal steps.
/// @param recipe_scope Applicability scope declared by the sufficient root recipe.
[[nodiscard]] core::Result<core::DerivationId> add_root_support(hypotheses::HypothesisStore& store,
                                                                core::HypothesisRecord record, std::string recipe_key,
                                                                std::string activation_id,
                                                                std::string recipe_scope = {}) {
    auto registered = store.add_hypothesis(std::move(record));
    if (!registered)
        return std::unexpected(registered.error());
    const auto stored = store.get(*registered);
    if (!stored)
        return std::unexpected(core::Error::make(core::DiagnosticCode::resource_mismatch,
                                                 "The newly registered hypothesis could not be read back"));
    auto derivation = store.add_derivation(
        core::DerivationRecord::create(stored->id, std::move(recipe_key), {}, core::ScopeRef{std::move(recipe_scope)}));
    if (!derivation)
        return std::unexpected(derivation.error());
    auto activated = store.activate(*derivation, core::SupportActivationId{std::move(activation_id)});
    if (!activated)
        return std::unexpected(activated.error());
    return *derivation;
}

/// Appends one immutable proposition and an independently withdrawable sufficient-support recipe to an event batch.
/// @param project Project aggregate that owns the immutable proposition and its support lifecycle.
/// @param correlation Correlation identity shared by the three related event drafts.
/// @param record Immutable proposition to add; typed SameType records have already passed their codec validation.
/// @param recipe_scope Context in which this recipe is sufficient; an empty value means project-wide support.
/// @param activation Stable one-shot support tag used to withdraw this evidence in the scenario.
/// @param drafts Ordered destination for proposition, recipe, and activation events.
/// @param premises Exact AND-evidence IDs required by the support recipe; empty creates a root recipe.
/// @return Success after all three event drafts are appended, or the first typed event-construction diagnostic.
[[nodiscard]] core::Result<void> append_hypothesis_support_events(
    const core::ProjectId& project, const core::CorrelationId& correlation, const core::HypothesisRecord& record,
    core::ScopeRef recipe_scope, const core::SupportActivationId& activation,
    std::vector<core::events::EventDraft>& drafts, std::vector<core::HypothesisId> premises = {}) {
    const auto recipe = core::DerivationRecord::create(record.id, "hypothesis-test:" + activation.value(),
                                                       std::move(premises), std::move(recipe_scope));
    const auto proposition_event = core::events::hypothesis_recorded(project, record, correlation);
    const auto recipe_event = core::events::derivation_recorded(project, recipe, correlation);
    const auto activation_event = core::events::support_activated(project, recipe.id, activation, correlation);
    if (!proposition_event)
        return std::unexpected(proposition_event.error());
    if (!recipe_event)
        return std::unexpected(recipe_event.error());
    if (!activation_event)
        return std::unexpected(activation_event.error());
    drafts.insert(drafts.end(), {*proposition_event, *recipe_event, *activation_event});
    return {};
}

/// Renders one pinned SameType query as stable rows suitable for a reviewed Markdown contract.
/// @param section Heading that identifies the query snapshot or revision being documented.
/// @param result Deterministic relation reachability returned by the production query surface.
/// @param relation_labels Human-readable aliases for proof relation IDs in this fixture.
/// @return Complete report section without temporary paths, timestamps, or registry-local handles.
[[nodiscard]] std::string
render_same_type_query_section(std::string_view section, const core::SameTypeQueryResult& result,
                               const std::map<core::HypothesisId, std::string>& relation_labels) {
    std::string report{"## "};
    report += section;
    report += "\n\n- Completeness: ";
    report += result.complete ? "complete\n" : "partial\n";
    report += "- Reachable type occurrences and proof routes:\n";
    for (const auto& reachability : result.related) {
        for (const auto& route : reachability.routes) {
            report += "  - " + reachability.target.subject.value() + ": ";
            for (std::size_t index = 0; index < route.relation_ids.size(); ++index) {
                if (index != 0U)
                    report += " AND ";
                const auto label = relation_labels.find(route.relation_ids[index]);
                report += label == relation_labels.end() ? route.relation_ids[index].value() : label->second;
            }
            report += "\n";
        }
    }
    if (result.related.empty())
        report += "  - none\n";
    report += "\n";
    return report;
}

/// Renders a pinned field page with stable fixture labels rather than registry-local numeric positions.
/// @param title Human-readable field query and lifecycle point represented by this section.
/// @param page Exact scoped field-query result from one registry epoch.
/// @param field_labels Stable proposition labels used instead of content-derived IDs.
/// @param recipe_labels Stable function/source labels for independent proof recipes.
/// @param relation_labels Stable SameType labels for type-equivalence provenance.
/// @return Complete deterministic Markdown section suitable for a reviewed golden report.
[[nodiscard]] std::string
render_struct_field_query_section(std::string_view title, const core::StructFieldQueryPage& page,
                                  const std::map<core::HypothesisId, std::string>& field_labels,
                                  const std::map<core::DerivationId, std::string>& recipe_labels,
                                  const std::map<core::HypothesisId, std::string>& relation_labels) {
    std::string report{"## "};
    report += title;
    report += "\n\n- Completeness: ";
    report += page.complete ? "complete\n" : "partial\n";
    report += "- Supported field hypotheses:\n";
    for (const auto& candidate : page.fields) {
        const auto field_label = field_labels.find(candidate.record.id);
        report += "  - " + (field_label == field_labels.end() ? candidate.record.id.value() : field_label->second);
        report += " | subject=" + candidate.payload.type_subject.value();
        report += " | offset=" + std::to_string(candidate.payload.byte_offset);
        report += " | width=" + std::to_string(candidate.payload.storage_width_bytes);
        report +=
            " | context=" + (candidate.payload.condition_context.empty() ? std::string{"unconditional"}
                                                                         : candidate.payload.condition_context.value());
        report += " | guard=" + (candidate.payload.guard_expression ? candidate.payload.guard_expression->value()
                                                                    : std::string{"none"});
        report += " | supports=[";
        for (std::size_t index = 0U; index < candidate.supports.size(); ++index) {
            if (index != 0U)
                report += ", ";
            const auto recipe = recipe_labels.find(candidate.supports[index].derivation.id);
            report += recipe == recipe_labels.end() ? candidate.supports[index].derivation.recipe_key : recipe->second;
        }
        report += "] | type-routes=[";
        for (std::size_t route_index = 0U; route_index < candidate.type_routes.size(); ++route_index) {
            if (route_index != 0U)
                report += "; ";
            const auto& route = candidate.type_routes[route_index];
            report += route.condition_context.empty() ? "context=unconditional:"
                                                      : "context=" + route.condition_context.value() + ":";
            if (route.proof.relation_ids.empty()) {
                report += "direct";
                continue;
            }
            for (std::size_t relation_index = 0U; relation_index < route.proof.relation_ids.size(); ++relation_index) {
                if (relation_index != 0U)
                    report += " AND ";
                const auto relation = relation_labels.find(route.proof.relation_ids[relation_index]);
                report += relation == relation_labels.end() ? route.proof.relation_ids[relation_index].value()
                                                            : relation->second;
            }
        }
        report += "]\n";
    }
    if (page.fields.empty())
        report += "  - none\n";
    report += "\n";
    return report;
}

/// Renders the current eligible set as a deterministic semantic report for the golden contract.
/// @param store Registry snapshot whose derived eligibility is being documented.
/// @param labels Stable-ID-to-fixture-label mapping used to keep report content readable.
/// @return Complete Markdown table without timestamps, allocator slots, or environment-specific paths.
[[nodiscard]] std::string render_eligibility_report(const hypotheses::HypothesisStore& store,
                                                    const std::map<core::HypothesisId, std::string>& labels,
                                                    const std::map<core::DerivationId, std::string>& recipe_labels) {
    auto eligible = store.eligible_hypotheses();
    const std::set<core::HypothesisId> eligible_set{eligible.begin(), eligible.end()};
    const auto eligible_recipes = store.eligible_derivations();
    const std::set<core::DerivationId> eligible_recipe_set{eligible_recipes.begin(), eligible_recipes.end()};

    std::string report =
        "### Hypothesis candidates\n\n| Hypothesis | Kind | Subject | Required references | Eligible |\n";
    report += "|---|---|---|---|---|\n";
    std::vector<std::pair<std::string, core::HypothesisId>> ordered_labels;
    ordered_labels.reserve(labels.size());
    for (const auto& [id, name] : labels)
        ordered_labels.emplace_back(name, id);
    std::ranges::sort(ordered_labels);
    for (const auto& [name, id] : ordered_labels) {
        const auto record = store.get(id);
        if (!record)
            throw std::runtime_error("Report input hypothesis disappeared from the registry");
        std::vector<std::string> owners;
        for (const auto& owner : record->identity.required_references)
            owners.push_back(labels.at(owner));
        std::ranges::sort(owners);
        std::string owner_text = "—";
        for (const auto& owner : owners) {
            if (owner_text == "—")
                owner_text.clear();
            else
                owner_text += ", ";
            owner_text += owner;
        }
        report += "| " + name + " | " + record->identity.kind + " | " + record->identity.subject.value() + " | " +
                  owner_text + " | " + (eligible_set.contains(id) ? "yes" : "no") + " |\n";
    }

    std::vector<std::string> recipe_rows;
    for (const auto& [id, name] : recipe_labels) {
        const auto recipe = store.get_derivation(id);
        if (!recipe)
            throw std::runtime_error("Report input derivation disappeared from the registry");
        std::vector<std::string> premises;
        for (const auto& premise : recipe->premises)
            premises.push_back(labels.at(premise));
        std::ranges::sort(premises);
        std::string premise_text = "∅";
        for (const auto& premise : premises) {
            if (premise_text == "∅")
                premise_text.clear();
            else
                premise_text += " AND ";
            premise_text += premise;
        }
        recipe_rows.push_back("| " + name + " | " + labels.at(recipe->conclusion) + " | " + premise_text + " | " +
                              (eligible_recipe_set.contains(id) ? "yes" : "no") + " |\n");
    }
    std::ranges::sort(recipe_rows);
    report += "\n### Sufficient derivation recipes\n\n| Recipe | Conclusion | AND-premises | Eligible |\n";
    report += "|---|---|---|---|\n";
    for (const auto& row : recipe_rows)
        report += row;
    return report;
}

/// Loads a reviewed semantic report for comparison without preserving checkout-specific newline bytes.
/// @param report_name Relative report filename under the runtime test reports directory.
/// @return UTF-8 Markdown text with platform newline conversion applied, or no value after a file-open failure.
[[nodiscard]] std::optional<std::string> read_hypothesis_report(std::string_view report_name) {
    const auto path = std::filesystem::path{RECODE_RUNTIME_TEST_SOURCE_DIR} / "reports" / report_name;
    // Text mode maps Git's Windows CRLF checkout form back to the LF form emitted by report renderers.
    std::ifstream input(path);
    if (!input)
        return std::nullopt;
    return std::string{std::istreambuf_iterator<char>{input}, std::istreambuf_iterator<char>{}};
}

/// Writes generated test output under the build tree without changing a reviewed source baseline.
/// @param report_name Safe fixture filename below the configured hypothesis report output directory.
/// @param contents Canonical UTF-8 report bytes produced by the owning scenario.
/// @return Error text if directory creation, file creation, writing, or flushing fails; otherwise no value.
[[nodiscard]] std::optional<std::string> write_hypothesis_report(std::string_view report_name,
                                                                 std::string_view contents) {
    const auto path = std::filesystem::path{RECODE_HYPOTHESIS_TEST_REPORT_DIR} / report_name;
    std::error_code error;
    std::filesystem::create_directories(path.parent_path(), error);
    if (error)
        return "Unable to create the generated hypothesis report directory: " + error.message();
    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    if (!output)
        return "Unable to open the generated hypothesis report file for writing.";
    output.write(contents.data(), static_cast<std::streamsize>(contents.size()));
    output.flush();
    if (!output)
        return "Unable to write or flush the generated hypothesis report.";
    return std::nullopt;
}

/// Holds the independently declared semantic contract for one tiny resolver report fixture.
struct ResolutionReportSpec {
    /// Stable identifier shared with the hypothesis test plan.
    std::string case_id;
    /// Human-readable statement of the behavior under test.
    std::string scenario;
    /// Reason the scenario protects a resolver or lifecycle contract.
    std::string rationale;
    /// Expected semantic conclusion for the fixture.
    std::string expected_conclusion;
    /// Attractive but unsupported outcome that must remain forbidden.
    std::string forbidden_conclusion;
    /// Exact selected candidate expected per subject.
    std::map<core::SubjectRef, core::HypothesisId> expected_selection;
    /// Exact sufficient recipe expected per selected hypothesis.
    std::map<core::HypothesisId, core::DerivationId> expected_recipes;
    /// Subjects expected to remain unresolved.
    std::vector<core::SubjectRef> expected_holes;
    /// Optional identity from a second identical query, proving deterministic no-event resolution.
    std::optional<core::HypothesisId> repeated_resolution_id;
};

/// Identifies the first readable section and line where a full hypothesis report diverges from its baseline.
/// Both documents remain available in source/build report directories for a complete external diff.
[[nodiscard]] std::pair<std::size_t, std::string> first_hypothesis_report_difference(std::string_view expected,
                                                                                     std::string_view actual) {
    // Retain source views instead of copying large future graph tables while locating the first semantic section.
    const auto split_lines = [](std::string_view document) {
        std::vector<std::string_view> lines;
        while (true) {
            const auto ending = document.find('\n');
            lines.push_back(document.substr(0, ending));
            if (ending == std::string_view::npos)
                break;
            document.remove_prefix(ending + 1U);
        }
        return lines;
    };
    const auto expected_lines = split_lines(expected);
    const auto actual_lines = split_lines(actual);
    const auto line_count = std::max(expected_lines.size(), actual_lines.size());
    std::string current_section;
    for (std::size_t index = 0; index < line_count; ++index) {
        const auto expected_line = index < expected_lines.size() ? expected_lines[index] : std::string_view{};
        const auto actual_line = index < actual_lines.size() ? actual_lines[index] : std::string_view{};
        if (expected_line != actual_line)
            return {index + 1U, current_section.empty() ? std::string{"document header"} : current_section};
        if (expected_line.starts_with("## "))
            current_section = std::string{expected_line};
    }
    return {0, "no difference"};
}

/// Returns a readable stable identity followed by its full exact ID for report tables.
/// @param id Stable immutable candidate identity being rendered.
/// @param labels Fixture aliases used to make semantic rows easy to review.
/// @return Alias and canonical ID, or the canonical ID alone when no alias is supplied.
[[nodiscard]] std::string hypothesis_report_name(const core::HypothesisId& id,
                                                 const std::map<core::HypothesisId, std::string>& labels) {
    const auto found = labels.find(id);
    return found == labels.end() ? id.value() : found->second + " (" + id.value() + ")";
}

/// Checks exact selected, proof, hole, and resolution-owner closure against the fixture's independent expectation.
/// @param resolution Production resolver output being checked.
/// @param spec Hand-authored finite expected result for this deterministic scenario.
/// @return True only when each selected candidate, chosen recipe, hole, and required resolution reference matches.
[[nodiscard]] bool resolution_matches_spec(const hypotheses::ResolutionResult& resolution,
                                           const ResolutionReportSpec& spec) {
    if (resolution.selected_by_subject != spec.expected_selection ||
        resolution.chosen_derivations != spec.expected_recipes ||
        resolution.holes.size() != spec.expected_holes.size() ||
        (spec.repeated_resolution_id && resolution.resolution_hypothesis.id != *spec.repeated_resolution_id))
        return false;
    for (std::size_t index = 0; index < resolution.holes.size(); ++index)
        if (resolution.holes[index].subject != spec.expected_holes[index])
            return false;
    std::vector<core::HypothesisId> expected_references;
    expected_references.reserve(spec.expected_selection.size());
    for (const auto& [_, id] : spec.expected_selection)
        expected_references.push_back(id);
    std::ranges::sort(expected_references);
    expected_references.erase(std::unique(expected_references.begin(), expected_references.end()),
                              expected_references.end());
    return resolution.resolution_hypothesis.identity.required_references == expected_references;
}

/// Renders every required hypothesis-report section for a registry-only resolver scenario.
/// @param store Immutable candidate/support state queried by the production resolver.
/// @param request Exact local resolution request used by the fixture.
/// @param resolution Selected candidates, proof recipes, unresolved holes, and input fingerprint.
/// @param spec Independent expected outcome and scenario contract.
/// @param hypothesis_labels Stable hypothesis IDs mapped to readable fixture names.
/// @param recipe_labels Stable derivation IDs mapped to readable fixture names.
/// @return Entire Markdown report with required sections, stable ordering, and no process-specific data.
[[nodiscard]] std::string render_resolution_report(const hypotheses::HypothesisStore& store,
                                                   const hypotheses::ResolutionRequest& request,
                                                   const hypotheses::ResolutionResult& resolution,
                                                   const ResolutionReportSpec& spec,
                                                   const std::map<core::HypothesisId, std::string>& hypothesis_labels,
                                                   const std::map<core::DerivationId, std::string>& recipe_labels) {
    const auto recipe_name = [&](const core::DerivationId& id) {
        const auto found = recipe_labels.find(id);
        return found == recipe_labels.end() ? id.value() : found->second + " (" + id.value() + ")";
    };
    const auto join_hypotheses = [&](std::span<const core::HypothesisId> ids) {
        std::string value;
        for (const auto& id : ids) {
            if (!value.empty())
                value += ", ";
            value += hypothesis_report_name(id, hypothesis_labels);
        }
        return value.empty() ? std::string{"None"} : value;
    };
    std::string report = "# " + spec.case_id + " - " + spec.scenario + "\n\n";
    report += "## 1. Scenario and contract\n\n";
    report += "- Rationale: " + spec.rationale + "\n";
    report += "- Expected: " + spec.expected_conclusion + "\n";
    report += "- Forbidden: " + spec.forbidden_conclusion + "\n";
    report += "- Architecture clauses: hypothesis identity and support separation; scoped eligibility; coherent local "
              "resolution.\n\n";

    report += "## 2. Inputs\n\n";
    report += "- Fixture: deterministic in-memory registry; no binary bytes or low p-code are supplied.\n";
    report += "- Query scope: " + (request.scope.empty() ? std::string{"project-wide"} : request.scope.value()) + "\n";
    report += "- Scoring policy: " + request.scoring_policy_version + "\n";
    report += "- Proof-closure limit: " + std::to_string(request.maximum_selected_hypotheses) + "\n";
    report += "- Recipe-attempt limit: " + std::to_string(request.maximum_recipe_attempts) + "\n";
    report += "- Requested subjects:\n";
    for (const auto& subject : request.subjects)
        report += "  - " + subject.value() + "\n";
    report += "- Seeded hard pins:\n";
    for (const auto& [subject, id] : request.hard_pins)
        report += "  - " + subject.value() + " -> " + hypothesis_report_name(id, hypothesis_labels) + "\n";
    if (request.hard_pins.empty())
        report += "  - None\n";
    report += "- Ranking signals:\n";
    for (const auto& [id, score] : request.ranking_scores)
        report += "  - " + hypothesis_report_name(id, hypothesis_labels) + " -> " + std::to_string(score) + "\n";
    if (request.ranking_scores.empty())
        report += "  - None\n";
    report += "- Seeded hypotheses:\n";
    for (const auto& [id, label] : hypothesis_labels)
        report += "  - " + label + " (" + id.value() + ")\n";
    report += "\n";

    report += "## 3. Snapshot ledger\n\n";
    report += "| Step | Logical action | Registry state | Resolution identity |\n|---|---|---|---|\n";
    report += "| BEFORE | Seed fixed candidates and supports | " + std::to_string(hypothesis_labels.size()) +
              " named hypotheses; " + std::to_string(recipe_labels.size()) + " named recipes | None |\n";
    report += "| AFTER | Run read-only resolver | Same registry rows and activation tags | " +
              resolution.resolution_hypothesis.id.value() + " |\n";
    report += "- Durable event history and project revisions: Not applicable; this resolver is still a process-local "
              "shadow.\n\n";

    report += "## 4. Decoded CFG and matching High CFG\n\nNot applicable: the fixture tests registry resolution "
              "without binary or p-code inputs.\n\n";
    report += "## 5. DFG\n\nNot applicable: no native decompiler graph is created in this resolver-only slice.\n\n";
    report += "## 6. Memory observations\n\nNot applicable: the fixture contains no memory operations.\n\n";
    report +=
        "## 7. Conditions and occurrences\n\nNot applicable: the fixture has no path conditions or call contexts.\n\n";

    const auto eligible = store.eligible_hypotheses();
    const std::set<core::HypothesisId> eligible_set{eligible.begin(), eligible.end()};
    const auto eligible_recipe_ids = store.eligible_derivations();
    const std::set<core::DerivationId> eligible_recipe_set{eligible_recipe_ids.begin(), eligible_recipe_ids.end()};
    report += "## 8. Hypotheses and support graph\n\n";
    report += "Legend: required references are mandatory owners; each recipe is an AND-clause; recipes for one "
              "conclusion are OR alternatives.\n\n";
    report += "| Candidate | Kind | Subject | Scope | Required references | Grounded |\n|---|---|---|---|---|---|\n";
    for (const auto& [id, label] : hypothesis_labels) {
        const auto record = store.get(id);
        if (!record) {
            report += "| " + label + " (" + id.value() + ") | missing | unknown | unknown | unknown | no |\n";
            continue;
        }
        report += "| " + label + " (" + id.value() + ") | " + record->identity.kind + " | " +
                  record->identity.subject.value() + " | " +
                  (record->identity.scope.empty() ? std::string{"project-wide"} : record->identity.scope.value()) +
                  " | " + join_hypotheses(record->identity.required_references) + " | " +
                  (eligible_set.contains(id) ? "yes" : "no") + " |\n";
    }
    report += "\n| Recipe | Conclusion | Scope | AND-premises | Active tags | Grounded |\n|---|---|---|---|---|---|\n";
    for (const auto& [id, label] : recipe_labels) {
        const auto recipe = store.get_derivation(id);
        if (!recipe) {
            report += "| " + label + " (" + id.value() + ") | missing | unknown | unknown | unknown | no |\n";
            continue;
        }
        const auto active = store.active_activations_of(id);
        std::vector<std::string> activation_names;
        for (const auto& activation : active)
            activation_names.push_back(activation.value());
        std::ranges::sort(activation_names);
        std::string active_text;
        for (const auto& activation : activation_names) {
            if (!active_text.empty())
                active_text += ", ";
            active_text += activation;
        }
        report +=
            "| " + label + " (" + id.value() + ") | " + hypothesis_report_name(recipe->conclusion, hypothesis_labels) +
            " | " + (recipe->scope.empty() ? std::string{"project-wide"} : recipe->scope.value()) + " | " +
            join_hypotheses(recipe->premises) + " | " + (active_text.empty() ? std::string{"None"} : active_text) +
            " | " + (eligible_recipe_set.contains(id) ? "yes" : "no") + " |\n";
    }
    report += "\n- Assessments and calibrated confidence: Not applicable; ranking scores are request inputs only.\n";
    report += "- Withdrawals in this scenario: None; resolver is read-only.\n\n";

    report += "## 9. SameType\n\nNot applicable: this fixture has no type-equality relation.\n\n";
    report += "## 10. Recovered fields, layouts, prototypes, and tags\n\nNot applicable: this resolver slice does not "
              "infer declarations or semantic tags.\n\n";

    report += "## 11. Resolution and selected outputs\n\n";
    report += "- Resolution hypothesis: " + resolution.resolution_hypothesis.id.value() + "\n";
    report += "- Input fingerprint: " + resolution.input_fingerprint + "\n";
    if (spec.repeated_resolution_id)
        report +=
            "- Identical repeated query: " +
            std::string{*spec.repeated_resolution_id == resolution.resolution_hypothesis.id ? "same identity"
                                                                                            : "different identity"} +
            "\n";
    report += "- Selected candidates: " + std::to_string(resolution.selected_by_subject.size()) + "\n";
    report += "- Unresolved subjects: " + std::to_string(resolution.holes.size()) + "\n\n";
    report += "| Subject | Selected candidate | Chosen sufficient recipe |\n|---|---|---|\n";
    for (const auto& [subject, id] : resolution.selected_by_subject) {
        const auto recipe = resolution.chosen_derivations.find(id);
        report += "| " + subject.value() + " | " + hypothesis_report_name(id, hypothesis_labels) + " | " +
                  (recipe == resolution.chosen_derivations.end() ? "missing" : recipe_name(recipe->second)) + " |\n";
    }
    report += "\n| Hole subject | Reason | Candidates considered |\n|---|---|---|\n";
    for (const auto& hole : resolution.holes)
        report += "| " + hole.subject.value() + " | " + hole.reason + " | " + join_hypotheses(hole.candidates) + " |\n";

    report += "\n## 12. Query transcript\n\nNot applicable: no public project or RPC query is wired to the shadow "
              "resolver.\n\n";
    report += "## 13. BEFORE / AFTER / DELTA\n\n";
    report += "- BEFORE: the seeded hypotheses and activation tags are visible in the support table above.\n";
    report += "- AFTER: the resolver returns one immutable result and does not mutate registry state.\n";
    report += "- DELTA: no candidates, recipes, or activation tags were added or withdrawn; selection exists only in "
              "the returned resolution value.\n\n";
    report += "## 14. Invariant/oracle results\n\n";
    report += "| Expected subject | Expected candidate |\n|---|---|\n";
    for (const auto& [subject, id] : spec.expected_selection)
        report += "| " + subject.value() + " | " + hypothesis_report_name(id, hypothesis_labels) + " |\n";
    report += "\n| Expected selected candidate | Expected recipe |\n|---|---|\n";
    for (const auto& [id, recipe] : spec.expected_recipes)
        report += "| " + hypothesis_report_name(id, hypothesis_labels) + " | " + recipe_name(recipe) + " |\n";
    report += "\n- Expected holes: ";
    for (std::size_t index = 0; index < spec.expected_holes.size(); ++index) {
        if (index != 0)
            report += ", ";
        report += spec.expected_holes[index].value();
    }
    if (spec.expected_holes.empty())
        report += "None";
    report += "\n- Tested subject count: " + std::to_string(request.subjects.size()) + ".\n";
    report += "- Selected candidate count: " + std::to_string(resolution.selected_by_subject.size()) + ".\n";
    report += "- Independent fixture expectation comparison: " +
              std::string{resolution_matches_spec(resolution, spec) ? "match" : "mismatch"} + ".\n";
    return report;
}

/// Compares semantic expectations and the complete generated report to a fixed baseline.
/// @param report_name Fixture-specific baseline under the runtime hypothesis reports directory.
/// @param store Registry whose read-only state and support tags are rendered.
/// @param request Exact resolver request from the fixture.
/// @param resolution Result being checked against the independently declared contract.
/// @param spec Stable scenario and expected-result description.
/// @param hypothesis_labels Stable hypothesis IDs mapped to readable fixture names.
/// @param recipe_labels Stable derivation IDs mapped to readable fixture names.
void expect_resolution_report(std::string_view report_name, const hypotheses::HypothesisStore& store,
                              const hypotheses::ResolutionRequest& request,
                              const hypotheses::ResolutionResult& resolution, const ResolutionReportSpec& spec,
                              const std::map<core::HypothesisId, std::string>& hypothesis_labels,
                              const std::map<core::DerivationId, std::string>& recipe_labels) {
    const auto expected = read_hypothesis_report(report_name);
    const auto actual = render_resolution_report(store, request, resolution, spec, hypothesis_labels, recipe_labels);
    EXPECT_TRUE(resolution_matches_spec(resolution, spec));
    const auto write_error = write_hypothesis_report(report_name, actual);
    ASSERT_FALSE(write_error.has_value()) << *write_error;
    if (!expected) {
        ADD_FAILURE() << "Missing fixed hypothesis report: " << report_name
                      << "\nGenerated report is available under the configured build report directory.";
        return;
    }
    if (actual != *expected) {
        const auto [line, section] = first_hypothesis_report_difference(*expected, actual);
        ADD_FAILURE() << "Hypothesis report differs in " << section << " at line " << line << "."
                      << " Full fixed and generated reports are available as " << report_name
                      << " under runtime/tests/reports and the configured build report directory.";
    }
}

/// Creates a unique temporary project directory for one isolated persistence test.
/// @param suffix Unique suffix added to the temporary project directory name.
[[nodiscard]] std::filesystem::path temporary_project_path(std::string_view suffix) {
    const auto path = std::filesystem::temp_directory_path() / ("recode-runtime-" + std::string(suffix));
    std::error_code error;
    std::filesystem::remove_all(path, error);
    std::filesystem::create_directories(path, error);
    return path;
}

#ifdef _WIN32
/// Captures the deterministic outcome of launching a child copy of this test executable.
struct ChildProcessOutcome final {
    /// Whether CreateProcessW returned a live process and thread handle pair.
    bool launched{};
    /// Whether the bounded wait expired before the child exited.
    bool timed_out{};
    /// Exit code observed after the child process terminated.
    DWORD exit_code{};
    /// Win32 error captured at the first failed process API call, or zero on success.
    DWORD win32_error{};
};

/// Starts the persistence-crash GoogleTest case in a child process and waits for its bounded exit result.
/// @param executable Absolute path of the currently running runtime test binary.
/// @param working_directory Directory containing the parent's baseline event log and selected fault marker.
/// @return Launch, timeout, exit-code, or Win32 failure details without leaking process handles.
[[nodiscard]] ChildProcessOutcome run_persistence_crash_child(const std::filesystem::path& executable,
                                                              const std::filesystem::path& working_directory) {
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION process{};
    const auto executable_text = executable.wstring();
    std::wstring command_line =
        L"\"" + executable_text + L"\" --gtest_filter=RuntimePersistenceCrash.ChildTerminatesAtInjectedBoundary";
    std::vector<wchar_t> mutable_command{command_line.begin(), command_line.end()};
    mutable_command.push_back(L'\0');

    if (CreateProcessW(executable_text.c_str(), mutable_command.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW,
                       nullptr, working_directory.c_str(), &startup, &process) == FALSE)
        return ChildProcessOutcome{false, false, 0U, GetLastError()};

    const auto wait_result = WaitForSingleObject(process.hProcess, 15'000U);
    if (wait_result == WAIT_TIMEOUT) {
        // A bounded fixture must not leave a stuck child holding the test's temporary project directory open.
        static_cast<void>(TerminateProcess(process.hProcess, 87U));
        static_cast<void>(WaitForSingleObject(process.hProcess, 5'000U));
        CloseHandle(process.hThread);
        CloseHandle(process.hProcess);
        return ChildProcessOutcome{true, true, 0U, 0U};
    }
    if (wait_result != WAIT_OBJECT_0) {
        // A failed wait gives no safe success result, so terminate the child before releasing its handles.
        const auto error = GetLastError();
        static_cast<void>(TerminateProcess(process.hProcess, 87U));
        static_cast<void>(WaitForSingleObject(process.hProcess, 5'000U));
        CloseHandle(process.hThread);
        CloseHandle(process.hProcess);
        return ChildProcessOutcome{true, false, 0U, error};
    }

    DWORD exit_code{};
    const auto exit_code_read = GetExitCodeProcess(process.hProcess, &exit_code);
    // Preserve GetExitCodeProcess's error before closing handles can change the thread's last-error value.
    const auto error = exit_code_read == FALSE ? GetLastError() : 0U;
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    return ChildProcessOutcome{true, false, exit_code, error};
}

/// Reads the absolute executable path needed to relaunch this GoogleTest binary on Windows.
/// @return Current runtime test executable path, or the Win32 error encountered while resolving it.
[[nodiscard]] std::expected<std::filesystem::path, DWORD> current_test_executable_path() {
    std::array<wchar_t, 32'768U> path{};
    const auto length = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
    // Reject truncation instead of launching a different path assembled from an incomplete executable name.
    if (length == 0U || length >= path.size())
        return std::unexpected(GetLastError());
    return std::filesystem::path{std::wstring_view{path.data(), length}};
}

/// Creates the stable pre-crash event used to prove older committed history survives child termination.
/// @return Baseline event draft with a fixed aggregate and idempotency identity.
[[nodiscard]] core::events::EventDraft event_log_crash_baseline() {
    return core::events::EventDraft{core::ProjectId{"event-log-process-crash-project"},
                                    "test",
                                    "baseline",
                                    "TestStateChanged",
                                    1,
                                    core::CorrelationId{"event-log-process-crash-correlation"},
                                    std::nullopt,
                                    "test",
                                    "baseline-key",
                                    "value=baseline;"};
}

/// Creates the unchanged two-event command retried after one or more child-process crashes.
/// @return Stable ordered batch whose event identities must be allocated only after recovery succeeds.
[[nodiscard]] std::array<core::events::EventDraft, 2> event_log_crash_batch() {
    const core::ProjectId project{"event-log-process-crash-project"};
    const core::CorrelationId correlation{"event-log-process-crash-correlation"};
    return {core::events::EventDraft{project, "test", "first", "TestStateChanged", 1, correlation, std::nullopt, "test",
                                     "first-key", "value=first;"},
            core::events::EventDraft{project, "test", "second", "TestStateChanged", 1, correlation, std::nullopt,
                                     "test", "second-key", "value=second;"}};
}

/// Creates a retained-payload event used to terminate a child between blob publication and event-log append.
/// @return Stable event draft whose 4 KiB payload must be externalized by the test's small inline threshold.
[[nodiscard]] core::events::EventDraft retained_blob_process_crash_draft() {
    std::string payload(4096U, 'B');
    payload[17U] = '\0';
    payload[2048U] = ';';
    return core::events::EventDraft{core::ProjectId{"event-log-process-crash-project"},
                                    "hypothesis",
                                    "retained-payload",
                                    "RetainedPayloadCrashPublished",
                                    1,
                                    core::CorrelationId{"event-log-process-crash-correlation"},
                                    std::nullopt,
                                    "test",
                                    "retained-crash-key",
                                    std::move(payload)};
}
#endif

/// Verifies duplicate analyzer publications share one immutable proposition while retaining distinct recipes.
TEST(HypothesisIdentity, DuplicateProposalsKeepIndependentDerivations) {
    hypotheses::HypothesisStore store;
    const auto proposition = make_hypothesis("StructFieldHypothesis", "type:Player/offset:0x20", "u32", "main");
    auto first = store.add_hypothesis(proposition);
    auto duplicate = store.add_hypothesis(proposition);
    ASSERT_TRUE(first);
    ASSERT_TRUE(duplicate);
    EXPECT_EQ(*first, *duplicate);
    EXPECT_EQ(store.for_subject(core::SubjectRef{"type:Player/offset:0x20"}),
              (std::vector<core::HypothesisId>{proposition.id}));

    auto first_recipe = store.add_derivation(core::DerivationRecord::create(proposition.id, "field-rule-A", {}));
    auto second_recipe = store.add_derivation(core::DerivationRecord::create(proposition.id, "field-rule-B", {}));
    ASSERT_TRUE(first_recipe);
    ASSERT_TRUE(second_recipe);
    EXPECT_NE(*first_recipe, *second_recipe);
    auto expected_recipes = std::vector<core::DerivationId>{*first_recipe, *second_recipe};
    std::ranges::sort(expected_recipes);
    const auto supporting_page = store.supporting_derivations(proposition.id, 0U, 64U);
    ASSERT_TRUE(supporting_page);
    EXPECT_EQ(supporting_page->total_items, 2U);
    EXPECT_EQ(supporting_page->derivation_ids, expected_recipes);
    const auto first_recipe_page = store.supporting_derivations(proposition.id, 0U, 1U);
    ASSERT_TRUE(first_recipe_page);
    EXPECT_EQ(first_recipe_page->derivation_ids, (std::vector<core::DerivationId>{expected_recipes.front()}));
    const auto second_recipe_page = store.supporting_derivations(proposition.id, 1U, 1U);
    ASSERT_TRUE(second_recipe_page);
    EXPECT_EQ(second_recipe_page->total_items, first_recipe_page->total_items);
    EXPECT_EQ(second_recipe_page->derivation_ids, (std::vector<core::DerivationId>{expected_recipes.back()}));
    EXPECT_FALSE(store.supporting_derivations(proposition.id, 0U, 0U));
    EXPECT_FALSE(store.supporting_derivations(proposition.id, 0U, 65U));
    EXPECT_FALSE(store.supporting_derivations(proposition.id, 3U, 1U));
    EXPECT_EQ(store.of_kind("StructFieldHypothesis"), (std::vector<core::HypothesisId>{proposition.id}));
}

/// Verifies direct ownership, OR recipe alternatives, and reverse evidence dependencies use separate stable pages.
TEST(HypothesisStore, DependencyPagesKeepOwnershipAndProofPremisesSeparate) {
    hypotheses::HypothesisStore store;
    const auto owner = make_hypothesis("FunctionHypothesis", "function:dependency-owner", "body");
    const auto evidence_a = make_hypothesis("ObservationHypothesis", "observation:A", "read");
    const auto evidence_b = make_hypothesis("ObservationHypothesis", "observation:B", "write");
    const auto conclusion =
        make_hypothesis("StructFieldHypothesis", "field:dependency-target", "u32", "main", {owner.id});
    for (const auto& record : {owner, evidence_a, evidence_b, conclusion})
        ASSERT_TRUE(store.add_hypothesis(record));
    const auto first_recipe = store.add_derivation(
        core::DerivationRecord::create(conclusion.id, "field-read-and-write", {evidence_a.id, evidence_b.id}));
    const auto second_recipe =
        store.add_derivation(core::DerivationRecord::create(conclusion.id, "field-independent-read", {evidence_a.id}));
    ASSERT_TRUE(first_recipe);
    ASSERT_TRUE(second_recipe);
    std::vector<core::DerivationId> expected_recipes{*first_recipe, *second_recipe};
    std::ranges::sort(expected_recipes);

    // Ownership pages enumerate children that require an owner without treating those links as proof premises.
    const auto ownership = store.hypothesis_dependencies(owner.id, core::HypothesisDependencyMode::ownership, 0U, 1U);
    ASSERT_TRUE(ownership);
    ASSERT_EQ(ownership->total_items, 1U);
    ASSERT_EQ(ownership->items.size(), 1U);
    const auto* owned_child = std::get_if<core::OwnedHypothesisDependency>(&ownership->items.front());
    ASSERT_NE(owned_child, nullptr);
    EXPECT_EQ(owned_child->child_id, conclusion.id);

    // Conclusion pages return recipe IDs in stable order; each immutable recipe retains its own AND-premises.
    const auto first_recipe_page =
        store.hypothesis_dependencies(conclusion.id, core::HypothesisDependencyMode::premises, 0U, 1U);
    ASSERT_TRUE(first_recipe_page);
    ASSERT_EQ(first_recipe_page->mode, core::HypothesisDependencyMode::premises);
    ASSERT_EQ(first_recipe_page->total_items, 2U);
    ASSERT_EQ(first_recipe_page->items.size(), 1U);
    const auto* first_premise_recipe = std::get_if<core::PremiseRecipeDependency>(&first_recipe_page->items.front());
    ASSERT_NE(first_premise_recipe, nullptr);
    EXPECT_EQ(first_premise_recipe->derivation_id, expected_recipes.front());
    const auto second_recipe_page =
        store.hypothesis_dependencies(conclusion.id, core::HypothesisDependencyMode::premises, 1U, 1U);
    ASSERT_TRUE(second_recipe_page);
    ASSERT_EQ(second_recipe_page->items.size(), 1U);
    const auto* second_premise_recipe = std::get_if<core::PremiseRecipeDependency>(&second_recipe_page->items.front());
    ASSERT_NE(second_premise_recipe, nullptr);
    EXPECT_EQ(second_premise_recipe->derivation_id, expected_recipes.back());

    // Reverse evidence pages preserve the dependent conclusion and recipe identity for each alternative route.
    const auto first_dependent_page =
        store.hypothesis_dependencies(evidence_a.id, core::HypothesisDependencyMode::dependents, 0U, 1U);
    ASSERT_TRUE(first_dependent_page);
    ASSERT_EQ(first_dependent_page->total_items, 2U);
    ASSERT_EQ(first_dependent_page->items.size(), 1U);
    const auto* first_dependent = std::get_if<core::PremiseDependentDependency>(&first_dependent_page->items.front());
    ASSERT_NE(first_dependent, nullptr);
    EXPECT_EQ(first_dependent->conclusion_id, conclusion.id);
    EXPECT_EQ(first_dependent->derivation_id, expected_recipes.front());
    EXPECT_FALSE(store.hypothesis_dependencies(evidence_a.id, core::HypothesisDependencyMode::dependents, 0U, 0U));
    EXPECT_FALSE(store.hypothesis_dependencies(evidence_a.id, core::HypothesisDependencyMode::dependents, 3U, 1U));
    EXPECT_FALSE(
        store.hypothesis_dependencies(evidence_a.id, static_cast<core::HypothesisDependencyMode>(255U), 0U, 1U));
}

/// Verifies subject candidate pages are stable, filterable, payload-bounded, and report grounded support accurately.
TEST(HypothesisStore, SubjectCandidatePagesAreStableFilteredAndReportSupport) {
    hypotheses::HypothesisStore store;
    const core::SubjectRef subject{"semantic:type:Record/field:20.with.periods"};
    const auto owner = make_hypothesis("OwnerHypothesis.v1", "semantic:owner", "owner-fact");
    const auto candidate_a = make_hypothesis("FieldTypeHypothesis.v1", subject.value(), "u32", "resource:A");
    const auto candidate_b = make_hypothesis("FieldTypeHypothesis.v1", subject.value(), "u64", "resource:B");
    const auto candidate_c =
        make_hypothesis("OtherFieldHypothesis.v1", subject.value(), "array", "resource:A", {owner.id});
    ASSERT_TRUE(store.add_hypothesis(owner));
    for (const auto& record : {candidate_c, candidate_b, candidate_a})
        ASSERT_TRUE(store.add_hypothesis(record));
    const auto root_recipe = store.add_derivation(core::DerivationRecord::create(candidate_a.id, "direct-field", {}));
    ASSERT_TRUE(root_recipe);
    const auto activation = store.activate(*root_recipe, core::SupportActivationId{"subject-candidate-support"});
    ASSERT_TRUE(activation);
    EXPECT_TRUE(*activation);

    std::vector<core::HypothesisId> expected_ids{candidate_a.id, candidate_b.id, candidate_c.id};
    std::ranges::sort(expected_ids);
    const auto first_page = store.hypothesis_candidates(subject, std::nullopt, std::nullopt, 0U, 2U);
    ASSERT_TRUE(first_page);
    EXPECT_EQ(first_page->subject, subject);
    EXPECT_EQ(first_page->total_items, 3U);
    ASSERT_EQ(first_page->candidates.size(), 2U);
    EXPECT_EQ(first_page->candidates[0].id, expected_ids[0]);
    EXPECT_EQ(first_page->candidates[1].id, expected_ids[1]);
    EXPECT_EQ(first_page->candidates[0].payload_byte_count, candidate_a.identity.payload_key.size());
    const auto second_page = store.hypothesis_candidates(subject, std::nullopt, std::nullopt, 2U, 2U);
    ASSERT_TRUE(second_page);
    ASSERT_EQ(second_page->candidates.size(), 1U);
    EXPECT_EQ(second_page->total_items, first_page->total_items);
    EXPECT_EQ(second_page->candidates.front().id, expected_ids[2]);

    /// Checks every returned alternative against the one active root recipe and its grounded support closure.
    /// @param candidate Bounded summary whose eligibility flag is under test.
    const auto verify_support = [&](const core::HypothesisCandidateSummary& candidate) {
        EXPECT_EQ(candidate.eligible, candidate.id == candidate_a.id);
    };
    for (const auto& candidate : first_page->candidates)
        verify_support(candidate);
    for (const auto& candidate : second_page->candidates)
        verify_support(candidate);

    const auto kind_page =
        store.hypothesis_candidates(subject, std::string{"FieldTypeHypothesis.v1"}, std::nullopt, 0U, 64U);
    ASSERT_TRUE(kind_page);
    ASSERT_EQ(kind_page->total_items, 2U);
    std::vector<core::HypothesisId> kind_candidate_ids;
    for (const auto& candidate : kind_page->candidates)
        kind_candidate_ids.push_back(candidate.id);
    std::vector<core::HypothesisId> expected_kind_ids{candidate_a.id, candidate_b.id};
    std::ranges::sort(expected_kind_ids);
    EXPECT_EQ(kind_candidate_ids, expected_kind_ids);
    const auto scope_page = store.hypothesis_candidates(subject, std::nullopt, core::ScopeRef{"resource:A"}, 0U, 64U);
    ASSERT_TRUE(scope_page);
    EXPECT_EQ(scope_page->total_items, 2U);
    // Locate the owner-linked alternative to ensure mandatory references stay visible in the summary DTO.
    const auto owned_candidate =
        std::ranges::find_if(scope_page->candidates, [&](const auto& item) { return item.id == candidate_c.id; });
    ASSERT_NE(owned_candidate, scope_page->candidates.end());
    EXPECT_EQ(owned_candidate->required_references, (std::vector<core::HypothesisId>{owner.id}));
    const auto exact_filter_page = store.hypothesis_candidates(subject, std::string{"FieldTypeHypothesis.v1"},
                                                               core::ScopeRef{"resource:B"}, 0U, 64U);
    ASSERT_TRUE(exact_filter_page);
    ASSERT_EQ(exact_filter_page->total_items, 1U);
    EXPECT_EQ(exact_filter_page->candidates.front().id, candidate_b.id);

    EXPECT_FALSE(store.hypothesis_candidates(subject, std::nullopt, std::nullopt, 4U, 1U));
    EXPECT_FALSE(store.hypothesis_candidates(subject, std::nullopt, std::nullopt, 0U, 0U));
    EXPECT_FALSE(store.hypothesis_candidates(subject, std::nullopt, std::nullopt, 0U, 65U));
}

/// Verifies required ownership, AND-premises, OR-alternative recipes, and one-shot support withdrawal.
TEST(HypothesisSupport, AlternativesSurviveUntilTheirLastSufficientRecipeIsWithdrawn) {
    hypotheses::HypothesisStore store;
    const auto owner = make_hypothesis("FunctionHypothesis", "function:X", "body-X");
    const auto a = make_hypothesis("ObservationHypothesis", "node:A", "read");
    const auto b = make_hypothesis("ObservationHypothesis", "node:B", "write");
    const auto c = make_hypothesis("ObservationHypothesis", "node:C", "call");
    for (const auto& record : {owner, a, b, c})
        ASSERT_TRUE(store.add_hypothesis(record));
    const auto owner_recipe = add_root_support(store, owner, "function-discovery", "activation-owner");
    const auto support_a = add_root_support(store, a, "native-observation", "activation-a");
    const auto support_b = add_root_support(store, b, "native-observation", "activation-b");
    const auto support_c = add_root_support(store, c, "native-observation", "activation-c");
    ASSERT_TRUE(support_a);
    ASSERT_TRUE(support_b);
    ASSERT_TRUE(support_c);
    ASSERT_TRUE(owner_recipe);

    const auto field = make_hypothesis("StructFieldHypothesis", "type:X/offset:0x20", "u32", "main", {owner.id});
    ASSERT_TRUE(store.add_hypothesis(field));
    const auto and_recipe =
        store.add_derivation(core::DerivationRecord::create(field.id, "two-accesses", {a.id, b.id}));
    const auto alternate_recipe =
        store.add_derivation(core::DerivationRecord::create(field.id, "independent-call-site", {c.id}));
    ASSERT_TRUE(and_recipe);
    ASSERT_TRUE(alternate_recipe);
    ASSERT_TRUE(store.activate(*and_recipe, core::SupportActivationId{"activation-field-ab"}));
    ASSERT_TRUE(store.activate(*alternate_recipe, core::SupportActivationId{"activation-field-c"}));

    const std::map<core::HypothesisId, std::string> labels{
        {owner.id, "Owner"}, {a.id, "A"}, {b.id, "B"}, {c.id, "C"}, {field.id, "Field"}};
    const std::map<core::DerivationId, std::string> recipe_labels{
        {*owner_recipe, "owner-root"},      {*support_a, "observation-A-root"},  {*support_b, "observation-B-root"},
        {*support_c, "observation-C-root"}, {*and_recipe, "field-from-A-AND-B"}, {*alternate_recipe, "field-from-C"}};
    std::string report = "# Hypothesis support lifecycle\n\n";
    report += "## Initial: both recipes are supported\n\n";
    const auto initially_eligible = store.eligible_hypotheses();
    EXPECT_NE(std::ranges::find(initially_eligible, field.id), initially_eligible.end());
    report += render_eligibility_report(store, labels, recipe_labels);
    ASSERT_TRUE(store.withdraw(core::SupportActivationId{"activation-a"}));
    report += "\n## After withdrawing A: the C recipe keeps Field eligible\n\n";
    const auto after_a_withdrawal = store.eligible_hypotheses();
    EXPECT_NE(std::ranges::find(after_a_withdrawal, field.id), after_a_withdrawal.end());
    report += render_eligibility_report(store, labels, recipe_labels);
    ASSERT_TRUE(store.withdraw(core::SupportActivationId{"activation-c"}));
    report += "\n## After withdrawing C: the A AND B recipe is incomplete\n\n";
    const auto after_c_withdrawal = store.eligible_hypotheses();
    EXPECT_EQ(std::ranges::find(after_c_withdrawal, field.id), after_c_withdrawal.end());
    report += render_eligibility_report(store, labels, recipe_labels);
    auto new_activation = store.activate(*support_a, core::SupportActivationId{"activation-a-reobserved"});
    ASSERT_TRUE(new_activation);
    EXPECT_TRUE(*new_activation);
    report += "\n## After a fresh A assertion: A AND B supports Field again\n\n";
    const auto after_fresh_a = store.eligible_hypotheses();
    EXPECT_NE(std::ranges::find(after_fresh_a, field.id), after_fresh_a.end());
    report += render_eligibility_report(store, labels, recipe_labels);

    const auto expected = read_hypothesis_report("hypothesis-support-lifecycle.md");
    ASSERT_TRUE(expected) << "The reviewed semantic report baseline is missing; generated report follows:\n" << report;
    EXPECT_EQ(report, *expected);
    const auto final_eligible_recipes = store.eligible_derivations();
    EXPECT_NE(std::ranges::find(final_eligible_recipes, *and_recipe), final_eligible_recipes.end());
}

/// Verifies a support recipe cannot bypass an exact required owner by retaining independent evidence.
TEST(HypothesisSupport, RequiredOwnerIsMandatoryAcrossAlternativeRecipes) {
    hypotheses::HypothesisStore store;
    const auto owner = make_hypothesis("FunctionHypothesis", "function:X", "body-X");
    const auto evidence = make_hypothesis("ObservationHypothesis", "node:load", "access");
    ASSERT_TRUE(add_root_support(store, owner, "function-discovery", "activation-owner"));
    ASSERT_TRUE(add_root_support(store, evidence, "raw-access", "activation-evidence"));
    const auto child =
        make_hypothesis("FunctionDataFlowGraphHypothesis", "function:X/dfg", "graph-v1", "main", {owner.id});
    ASSERT_TRUE(store.add_hypothesis(child));
    auto recipe = store.add_derivation(core::DerivationRecord::create(child.id, "export-rule", {evidence.id}));
    ASSERT_TRUE(recipe);
    ASSERT_TRUE(store.activate(*recipe, core::SupportActivationId{"activation-graph"}));
    const auto eligible_before_owner_loss = store.eligible_hypotheses();
    EXPECT_NE(std::ranges::find(eligible_before_owner_loss, child.id), eligible_before_owner_loss.end());
    EXPECT_EQ(store.required_users_of(owner.id), (std::vector<core::HypothesisId>{child.id}));
    EXPECT_EQ(store.recipe_dependents_of(evidence.id), (std::vector<core::DerivationId>{*recipe}));

    ASSERT_TRUE(store.withdraw(core::SupportActivationId{"activation-owner"}));
    const auto eligible_after_owner_loss = store.eligible_hypotheses();
    EXPECT_EQ(std::ranges::find(eligible_after_owner_loss, child.id), eligible_after_owner_loss.end());
}

/// Verifies malformed persisted identities fail closed and a stable-ID collision never replaces stored content.
TEST(HypothesisIdentity, RestoreRejectsCorruptIdsAndDetectedCollisions) {
    hypotheses::HypothesisStore store;
    const auto original = make_hypothesis("FunctionHypothesis", "entry:0x1000", "body-A");
    ASSERT_TRUE(store.add_hypothesis(original));

    const auto collision = core::HypothesisRecord::restore(
        original.id, core::HypothesisIdentity{
                         "FunctionHypothesis", core::SubjectRef{"entry:0x1000"}, "body-B", core::ScopeRef{""}, {}});
    const auto rejected_collision = store.add_hypothesis(collision);
    ASSERT_FALSE(rejected_collision);
    EXPECT_EQ(rejected_collision.error().code, core::DiagnosticCode::conflict);
    EXPECT_EQ(store.get(original.id)->identity.payload_key, "body-A");

    const auto corrupt = core::HypothesisRecord::restore(core::HypothesisId{"hyp-v1-00000000000000000000000000000000"},
                                                         original.identity);
    const auto rejected_corrupt = store.add_hypothesis(corrupt);
    ASSERT_FALSE(rejected_corrupt);
    EXPECT_EQ(rejected_corrupt.error().code, core::DiagnosticCode::event_corrupt);
}

/// Verifies the registry rejects malformed payloads instead of indexing an untyped SameType proposition.
TEST(HypothesisStore, SameTypeIndexRejectsMalformedTypedRecords) {
    hypotheses::HypothesisStore store;
    const auto malformed = make_hypothesis(std::string{core::same_type_hypothesis_kind}, "malformed-type-pair",
                                           "not-canonical-json", "module:one");

    const auto rejected = store.add_hypothesis(malformed);
    ASSERT_FALSE(rejected);
    EXPECT_EQ(rejected.error().code, core::DiagnosticCode::event_corrupt);
    EXPECT_TRUE(store.eligible_hypotheses().empty());
}

/// Verifies relation withdrawal removes a true bridge, keeps a surviving alternate route, and leaves another component
/// intact.
TEST(HypothesisStore, SameTypeBridgeWithdrawalPreservesAlternateAndUnrelatedRoutes) {
    hypotheses::HypothesisStore store;
    /// Creates a value-level endpoint with a stable fixture label.
    /// @param subject Stable endpoint name used to inspect route membership.
    /// @return A value-type occurrence distinct from pointer and pointee interpretations.
    const auto occurrence = [](std::string subject) {
        return core::TypeOccurrenceRef{core::SubjectRef{std::move(subject)}, core::TypeInterpretationLevel::value};
    };
    const auto a = occurrence("component:A");
    const auto b = occurrence("component:B");
    const auto c = occurrence("component:C");
    const auto p = occurrence("bridge:P");
    const auto q = occurrence("bridge:Q");
    const auto r = occurrence("bridge:R");
    const auto u = occurrence("independent:U");
    const auto v = occurrence("independent:V");
    /// Creates one supported relation and retains its activation for an exact bridge-removal step.
    /// @param left First stable endpoint in the relation.
    /// @param right Second endpoint at the same interpretation level.
    /// @param activation Stable one-shot tag that determines later withdrawal.
    /// @return Relation ID and activation ID, or the first record/store/support diagnostic.
    const auto add_relation =
        [&](const core::TypeOccurrenceRef& left, const core::TypeOccurrenceRef& right,
            std::string activation) -> core::Result<std::pair<core::HypothesisId, core::SupportActivationId>> {
        auto record = core::create_same_type_hypothesis_record(core::SameTypeHypothesisPayload{left, right},
                                                               core::ScopeRef{"module:one"});
        if (!record)
            return std::unexpected(record.error());
        const auto relation_id = record->id;
        const core::SupportActivationId activation_id{std::move(activation)};
        const auto supported = add_root_support(store, std::move(*record), "same-type-component-test",
                                                activation_id.value(), "module:one");
        if (!supported)
            return std::unexpected(supported.error());
        return std::pair{relation_id, activation_id};
    };

    const auto ab = add_relation(a, b, "component-ab");
    const auto ac = add_relation(a, c, "component-ac");
    const auto bc = add_relation(b, c, "component-bc-bridge");
    const auto pq = add_relation(p, q, "bridge-pq");
    const auto qr = add_relation(q, r, "bridge-qr");
    const auto uv = add_relation(u, v, "independent-uv");
    ASSERT_TRUE(ab) << (ab ? "" : ab.error().message);
    ASSERT_TRUE(ac) << (ac ? "" : ac.error().message);
    ASSERT_TRUE(bc) << (bc ? "" : bc.error().message);
    ASSERT_TRUE(pq) << (pq ? "" : pq.error().message);
    ASSERT_TRUE(qr) << (qr ? "" : qr.error().message);
    ASSERT_TRUE(uv) << (uv ? "" : uv.error().message);

    core::SameTypeQueryOptions options;
    options.scope = core::ScopeRef{"module:one"};
    /// Reads one relation component under a short pinned view so a subsequent withdrawal is visible to the next query.
    /// @param source Exact occurrence whose reachable proof routes are requested.
    /// @return Query result from one internally consistent registry read view.
    const auto query = [&](const core::TypeOccurrenceRef& source) {
        auto view = store.read_view();
        return view.related_types(source, options);
    };
    const auto a_before = query(a);
    const auto p_before = query(p);
    const auto u_before = query(u);
    ASSERT_TRUE(a_before) << (a_before ? "" : a_before.error().message);
    ASSERT_TRUE(p_before) << (p_before ? "" : p_before.error().message);
    ASSERT_TRUE(u_before) << (u_before ? "" : u_before.error().message);
    ASSERT_EQ(a_before->related.size(), 2U);
    ASSERT_EQ(p_before->related.size(), 2U);
    ASSERT_EQ(u_before->related.size(), 1U);
    const auto c_routes_before = std::ranges::find(a_before->related, c, &core::SameTypeReachability::target);
    ASSERT_NE(c_routes_before, a_before->related.end());
    ASSERT_EQ(c_routes_before->routes.size(), 2U);

    ASSERT_TRUE(store.withdraw(bc->second));
    ASSERT_TRUE(store.withdraw(qr->second));
    const auto a_after = query(a);
    const auto p_after = query(p);
    const auto u_after = query(u);
    ASSERT_TRUE(a_after) << (a_after ? "" : a_after.error().message);
    ASSERT_TRUE(p_after) << (p_after ? "" : p_after.error().message);
    ASSERT_TRUE(u_after) << (u_after ? "" : u_after.error().message);
    ASSERT_EQ(a_after->related.size(), 2U);
    EXPECT_NE(std::ranges::find(a_after->related, b, &core::SameTypeReachability::target), a_after->related.end());
    EXPECT_NE(std::ranges::find(a_after->related, c, &core::SameTypeReachability::target), a_after->related.end());
    ASSERT_EQ(p_after->related.size(), 1U);
    EXPECT_EQ(p_after->related.front().target, q);
    EXPECT_EQ(*u_after, *u_before);
    const auto c_routes_after = std::ranges::find(a_after->related, c, &core::SameTypeReachability::target);
    ASSERT_NE(c_routes_after, a_after->related.end());
    ASSERT_EQ(c_routes_after->routes.size(), 1U);
    EXPECT_EQ(c_routes_after->routes.front().relation_ids, (std::vector<core::HypothesisId>{ac->first}));

    const std::map<core::HypothesisId, std::string> labels{{ab->first, "A=B"}, {ac->first, "A=C"}, {bc->first, "B=C"},
                                                           {pq->first, "P=Q"}, {qr->first, "Q=R"}, {uv->first, "U=V"}};
    std::string report{"# Runtime SameType bridge withdrawal\n\n"};
    report += render_same_type_query_section("A component before bridge withdrawal", *a_before, labels);
    report += render_same_type_query_section("A component after B=C withdrawal", *a_after, labels);
    report += render_same_type_query_section("P component before Q=R withdrawal", *p_before, labels);
    report += render_same_type_query_section("P component after Q=R withdrawal", *p_after, labels);
    report += render_same_type_query_section("Unrelated component before withdrawal", *u_before, labels);
    report += render_same_type_query_section("Unrelated component after withdrawal", *u_after, labels);
    const auto report_write_error = write_hypothesis_report("same-type-component-withdrawal.md", report);
    ASSERT_FALSE(report_write_error.has_value()) << *report_write_error;
    const auto expected_report = read_hypothesis_report("same-type-component-withdrawal.md");
    ASSERT_TRUE(expected_report)
        << "The reviewed SameType component report baseline is missing; generated report follows:\n"
        << report;
    if (report != *expected_report) {
        const auto [line, section] = first_hypothesis_report_difference(*expected_report, report);
        ADD_FAILURE() << "SameType component report differs in " << section << " at line " << line
                      << ". Full fixed and generated reports are available under runtime/tests/reports and the build "
                         "tree.";
    }
}

/// Verifies field collection can cross two separately scoped static calls while explaining both exact contexts.
TEST(HypothesisStore, StructFieldQueryComposesCallContextsAcrossThreeFunctionSubjects) {
    hypotheses::HypothesisStore store;
    const core::ScopeRef scope{"resource:f05-call-chain"};
    const core::TypeOccurrenceRef caller_type{core::SubjectRef{"type:function-A:arg-0:pointee"},
                                              core::TypeInterpretationLevel::pointee};
    const core::TypeOccurrenceRef middle_type{core::SubjectRef{"type:function-B:arg-0:pointee"},
                                              core::TypeInterpretationLevel::pointee};
    const core::TypeOccurrenceRef callee_type{core::SubjectRef{"type:function-C:arg-0:pointee"},
                                              core::TypeInterpretationLevel::pointee};
    // Synthetic context labels keep this query-level test independent of native endpoint re-derivation.
    const core::ConditionContextRef first_call{"call-context:A-to-B"};
    const core::ConditionContextRef second_call{"call-context:B-to-C"};
    const core::ConditionContextRef unrelated_call{"call-context:unrelated-A-to-B"};

    /// Adds one independently supported context-only SameType edge for a static call boundary.
    /// @param left First stable function-entry or boundary type occurrence.
    /// @param right Second same-level occurrence reached at this call.
    /// @param context Exact call endpoint that scopes this equality evidence.
    /// @param label Stable producer and activation suffix for this fixture edge.
    /// @return Immutable relation identity or the first codec/registry diagnostic.
    const auto add_context_relation = [&](core::TypeOccurrenceRef left, core::TypeOccurrenceRef right,
                                          core::ConditionContextRef context,
                                          std::string label) -> core::Result<core::HypothesisId> {
        auto relation = core::create_same_type_hypothesis_record(
            core::SameTypeHypothesisPayload{std::move(left), std::move(right), std::nullopt,
                                            core::GuardPrecision::exact, std::move(context)},
            scope);
        if (!relation)
            return std::unexpected(relation.error());
        const auto relation_id = relation->id;
        const auto support = add_root_support(store, std::move(*relation), "f05-call-link:" + label,
                                              "f05-call-link-active:" + label, scope.value());
        if (!support)
            return std::unexpected(support.error());
        return relation_id;
    };
    const auto first_relation = add_context_relation(caller_type, middle_type, first_call, "A-B");
    const auto second_relation = add_context_relation(middle_type, callee_type, second_call, "B-C");
    const auto unrelated_relation = add_context_relation(caller_type, middle_type, unrelated_call, "other-A-B");
    ASSERT_TRUE(first_relation) << (first_relation ? "" : first_relation.error().message);
    ASSERT_TRUE(second_relation) << (second_relation ? "" : second_relation.error().message);
    ASSERT_TRUE(unrelated_relation) << (unrelated_relation ? "" : unrelated_relation.error().message);

    auto callee_evidence = make_hypothesis("FunctionDfgEvidence.v1", "function:C", "graph:function-C", scope.value());
    const auto callee_evidence_id = callee_evidence.id;
    const auto callee_evidence_support =
        add_root_support(store, std::move(callee_evidence), "f05-function-C", "f05-function-C-active", scope.value());
    ASSERT_TRUE(callee_evidence_support) << (callee_evidence_support ? "" : callee_evidence_support.error().message);

    /// Adds one callee field with an exact support premise so query membership is driven by route evidence.
    /// @param context Exact endpoint context carried by the field candidate.
    /// @param label Stable suffix distinguishing expected and unrelated field evidence.
    /// @return Supported immutable field proposition or the first registry diagnostic.
    const auto add_callee_field = [&](core::ConditionContextRef context,
                                      std::string label) -> core::Result<core::HypothesisId> {
        auto field = core::create_struct_field_hypothesis_record(
            core::StructFieldHypothesisPayload{callee_type.subject, 0x40U, 4U, std::nullopt, std::nullopt,
                                               core::GuardPrecision::exact, std::move(context)},
            scope);
        if (!field)
            return std::unexpected(field.error());
        const auto field_id = field->id;
        const auto registered = store.add_hypothesis(std::move(*field));
        if (!registered)
            return std::unexpected(registered.error());
        const auto derivation = store.add_derivation(
            core::DerivationRecord::create(field_id, "f05-callee-field:" + label, {callee_evidence_id}, scope));
        if (!derivation)
            return std::unexpected(derivation.error());
        if (const auto activated = store.activate(*derivation, core::SupportActivationId{"f05-field-active:" + label});
            !activated)
            return std::unexpected(activated.error());
        return field_id;
    };
    const auto reachable_field = add_callee_field(second_call, "reachable");
    ASSERT_TRUE(reachable_field) << (reachable_field ? "" : reachable_field.error().message);
    const auto unrelated_field = add_callee_field(unrelated_call, "unrelated");
    ASSERT_TRUE(unrelated_field) << (unrelated_field ? "" : unrelated_field.error().message);

    core::StructFieldQueryOptions options;
    options.scope = scope;
    const auto strict = store.read_view().struct_fields(core::StructFieldQueryTarget{caller_type}, options);
    ASSERT_TRUE(strict) << (strict ? "" : strict.error().message);
    EXPECT_FALSE(std::ranges::contains(strict->fields, *reachable_field, [](const auto& candidate) {
        return candidate.record.id;
    })) << "The existing strict query mode must not cross either context-only relation";

    options.allow_context_composition = true;
    options.condition_context = first_call;
    const auto composed = store.read_view().struct_fields(core::StructFieldQueryTarget{caller_type}, options);
    ASSERT_TRUE(composed) << (composed ? "" : composed.error().message);
    const auto field = std::ranges::find(composed->fields, *reachable_field,
                                         [](const auto& candidate) { return candidate.record.id; });
    ASSERT_NE(field, composed->fields.end());
    EXPECT_FALSE(std::ranges::contains(composed->fields, *unrelated_field, [](const auto& candidate) {
        return candidate.record.id;
    })) << "A field context absent from every retained route must stay isolated";
    ASSERT_EQ(field->type_routes.size(), 1U);
    EXPECT_EQ(field->type_routes.front().proof.relation_ids,
              (std::vector<core::HypothesisId>{*first_relation, *second_relation}));
    EXPECT_EQ(field->type_routes.front().proof.relation_contexts,
              (std::vector<core::ConditionContextRef>{first_call, second_call}));

    options.scope = core::ScopeRef{"resource:wrong-call-chain"};
    const auto wrong_scope = store.read_view().struct_fields(core::StructFieldQueryTarget{caller_type}, options);
    ASSERT_TRUE(wrong_scope) << (wrong_scope ? "" : wrong_scope.error().message);
    EXPECT_TRUE(wrong_scope->fields.empty())
        << "Context composition must not lift either relation or leaf evidence across resource scope";

    const std::string report = "# F05 three-function field query\n\n"
                               "| Query | Result |\n|---|---|\n"
                               "| Strict context-insensitive route | Leaf field excluded |\n"
                               "| Explicit contextual composition | `+0x40`, width 4 |\n"
                               "| Proof | A→B AND B→C |\n"
                               "| Context sequence | `A-to-B` → `B-to-C` |\n"
                               "| Unrelated call context | Field excluded |\n";
    const auto report_write_error = write_hypothesis_report("f05-call-context-composition.md", report);
    ASSERT_FALSE(report_write_error.has_value()) << *report_write_error;
    const auto expected_report = read_hypothesis_report("f05-call-context-composition.md");
    ASSERT_TRUE(expected_report) << "The reviewed F05 contextual-route report is missing; generated report follows:\n"
                                 << report;
    EXPECT_EQ(report, *expected_report);
}

/// Verifies proof cycles are rejected and stale dense handles cannot resolve after an epoch change.
/// Verifies cross-function field collection preserves exact subject/scope, caller guards, and independent proof life.
TEST(HypothesisStore, StructFieldQueriesMergeAcrossFunctionsWithoutCrossingScopeOrCallerContext) {
    hypotheses::HypothesisStore store;
    const core::ScopeRef scope{"module:shared-types"};
    const core::ScopeRef other_scope{"module:unrelated"};
    const core::SubjectRef shared_subject{"type:shared-layout"};
    const core::SubjectRef second_subject{"type:related-layout"};
    const core::TypeOccurrenceRef shared_type{shared_subject, core::TypeInterpretationLevel::pointee};
    const core::TypeOccurrenceRef second_type{second_subject, core::TypeInterpretationLevel::pointee};

    /// Registers one fixture evidence root for a distinct function's independent analysis result.
    /// @param function Stable fixture label used as the evidence subject.
    /// @return Supported evidence proposition or the first registry diagnostic.
    const auto add_function_evidence = [&](std::string function) -> core::Result<core::HypothesisId> {
        auto record = make_hypothesis("FunctionDfgEvidence.v1", "function:" + function, "graph:" + function);
        const auto evidence_id = record.id;
        const auto supported = add_root_support(store, std::move(record), "fixture-function:" + function,
                                                "fixture-function-activation:" + function);
        if (!supported)
            return std::unexpected(supported.error());
        return evidence_id;
    };
    const auto function_a = add_function_evidence("A");
    const auto function_b = add_function_evidence("B");
    const auto function_c = add_function_evidence("C");
    const auto caller_a_evidence = add_function_evidence("caller-A");
    const auto caller_b_evidence = add_function_evidence("caller-B");
    const auto branch_a_evidence = add_function_evidence("branch-A");
    const auto branch_b_evidence = add_function_evidence("branch-B");
    ASSERT_TRUE(function_a);
    ASSERT_TRUE(function_b);
    ASSERT_TRUE(function_c);
    ASSERT_TRUE(caller_a_evidence);
    ASSERT_TRUE(caller_b_evidence);
    ASSERT_TRUE(branch_a_evidence);
    ASSERT_TRUE(branch_b_evidence);

    /// Adds an immutable proposition and one active recipe with the supplied independent premises.
    /// @param record Typed proposition whose support is being added.
    /// @param recipe_key Stable producer label retained by the report.
    /// @param premises Exact AND-evidence identities required by this support.
    /// @param activation_id One-shot assertion tag that can be withdrawn independently.
    /// @param recipe_scope Applicability scope of this sufficient derivation.
    /// @return Proposition, derivation, and activation IDs or the first registry diagnostic.
    const auto add_supported_record = [&](core::HypothesisRecord record, std::string recipe_key,
                                          std::vector<core::HypothesisId> premises, std::string activation_id,
                                          core::ScopeRef recipe_scope)
        -> core::Result<std::tuple<core::HypothesisId, core::DerivationId, core::SupportActivationId>> {
        const auto hypothesis = store.add_hypothesis(std::move(record));
        if (!hypothesis)
            return std::unexpected(hypothesis.error());
        const auto stored = store.get(*hypothesis);
        if (!stored)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_mismatch,
                                                     "A field fixture proposition could not be read back"));
        const auto activation = core::SupportActivationId{std::move(activation_id)};
        const auto derivation = store.add_derivation(core::DerivationRecord::create(
            stored->id, std::move(recipe_key), std::move(premises), std::move(recipe_scope)));
        if (!derivation)
            return std::unexpected(derivation.error());
        if (const auto activated = store.activate(*derivation, activation); !activated)
            return std::unexpected(activated.error());
        return std::tuple{stored->id, *derivation, activation};
    };
    /// Creates a field proposition and ties its independent recipe to one function's evidence.
    /// @param label Stable human-readable member label.
    /// @param subject Type subject owning the candidate member.
    /// @param offset Nonnegative byte displacement relative to that type subject.
    /// @param width Observed storage width in bytes.
    /// @param context Exact caller/condition context, or empty for context-insensitive evidence.
    /// @param guard Optional Boolean guard kept distinct in proposition identity.
    /// @param field_scope Scope under which the field candidate applies.
    /// @param premise Function DFG evidence supporting this one recipe.
    /// @param activation Stable support assertion to retain or later withdraw.
    /// @return Immutable field and support identities or the first registry diagnostic.
    const auto add_field = [&](std::string label, core::SubjectRef subject, std::uint64_t offset, std::uint32_t width,
                               core::ConditionContextRef context, std::optional<core::ConditionExpressionId> guard,
                               core::ScopeRef field_scope, core::HypothesisId premise, std::string activation)
        -> core::Result<std::tuple<core::HypothesisId, core::DerivationId, core::SupportActivationId>> {
        auto record = core::create_struct_field_hypothesis_record(
            core::StructFieldHypothesisPayload{std::move(subject), offset, width, std::nullopt, std::move(guard),
                                               core::GuardPrecision::exact, std::move(context)},
            field_scope);
        if (!record)
            return std::unexpected(record.error());
        return add_supported_record(std::move(*record), "field-source:" + label, {std::move(premise)},
                                    std::move(activation), field_scope);
    };

    const auto cross_function_type = core::create_same_type_hypothesis_record(
        core::SameTypeHypothesisPayload{shared_type, second_type, std::nullopt, core::GuardPrecision::exact, {}},
        scope);
    ASSERT_TRUE(cross_function_type) << (cross_function_type ? "" : cross_function_type.error().message);
    const auto type_link = add_supported_record(*cross_function_type, "cross-function-same-type", {*function_c},
                                                "cross-function-same-type-active", scope);
    ASSERT_TRUE(type_link) << (type_link ? "" : type_link.error().message);

    const auto shared_field_a = add_field("shared-field-function-A", shared_subject, 0x10U, 4U, {}, std::nullopt, scope,
                                          *function_a, "shared-field-function-A-active");
    const auto shared_field_b = add_field("shared-field-function-B", shared_subject, 0x10U, 4U, {}, std::nullopt, scope,
                                          *function_b, "shared-field-function-B-active");
    const auto related_field = add_field("related-field-function-C", second_subject, 0x20U, 8U, {}, std::nullopt, scope,
                                         *function_c, "related-field-function-C-active");
    const auto other_scope_field = add_field("other-scope-field", shared_subject, 0x99U, 1U, {}, std::nullopt,
                                             other_scope, *function_c, "other-scope-field-active");
    const auto caller_a_field = add_field(
        "caller-A-field", shared_subject, 0x30U, 4U, core::ConditionContextRef{"call-context:A"},
        core::ConditionExpressionId{"guard:field-enabled"}, scope, *caller_a_evidence, "caller-A-field-active");
    const auto caller_b_field = add_field(
        "caller-B-field", shared_subject, 0x30U, 4U, core::ConditionContextRef{"call-context:B"},
        core::ConditionExpressionId{"guard:field-enabled"}, scope, *caller_b_evidence, "caller-B-field-active");
    const auto guarded_field_a = add_field(
        "guarded-field-type-A", shared_subject, 0x40U, 4U, core::ConditionContextRef{"path-context:tag"},
        core::ConditionExpressionId{"guard:tag-is-A"}, scope, *branch_a_evidence, "guarded-field-type-A-active");
    const auto guarded_field_b = add_field(
        "guarded-field-type-B", shared_subject, 0x40U, 4U, core::ConditionContextRef{"path-context:tag"},
        core::ConditionExpressionId{"guard:tag-is-B"}, scope, *branch_b_evidence, "guarded-field-type-B-active");
    ASSERT_TRUE(shared_field_a);
    ASSERT_TRUE(shared_field_b);
    ASSERT_TRUE(related_field);
    ASSERT_TRUE(other_scope_field);
    ASSERT_TRUE(caller_a_field);
    ASSERT_TRUE(caller_b_field);
    ASSERT_TRUE(guarded_field_a);
    ASSERT_TRUE(guarded_field_b);

    core::StructFieldQueryOptions options;
    options.scope = scope;
    const auto target = core::StructFieldQueryTarget{shared_type};
    const auto initial = store.read_view().struct_fields(target, options);
    ASSERT_TRUE(initial) << (initial ? "" : initial.error().message);
    ASSERT_TRUE(initial->complete);
    ASSERT_TRUE(initial->read_set_fingerprint.has_value());
    ASSERT_TRUE(initial->enumeration_complete);
    ASSERT_TRUE(initial->enumeration_fingerprint.has_value());
    EXPECT_TRUE(initial->read_set_fingerprint->starts_with("struct-fields-readset-sha256-v1-"));
    EXPECT_TRUE(initial->enumeration_fingerprint->starts_with("struct-fields-enumeration-sha256-v1-"));
    ASSERT_EQ(initial->total_items, 2U)
        << "Context-free lookup must see the shared proposition and SameType-linked field, not guarded candidates";
    const auto field_id = [](const auto& field) { return field.record.id; };
    const auto initial_shared = std::ranges::find(initial->fields, std::get<0>(*shared_field_a), field_id);
    ASSERT_NE(initial_shared, initial->fields.end());
    EXPECT_EQ(initial_shared->supports.size(), 2U);
    EXPECT_TRUE(std::ranges::any_of(initial->fields, [&](const auto& field) {
        return field.record.id == std::get<0>(*related_field) && !field.type_routes.empty() &&
               field.type_routes.front().proof.relation_ids == std::vector<core::HypothesisId>{std::get<0>(*type_link)};
    }));
    EXPECT_FALSE(std::ranges::contains(initial->fields, std::get<0>(*other_scope_field), field_id));

    // A SameType route's proof support is part of the read set even when the reachable fields do not change.
    const auto alternate_type_support =
        add_supported_record(*cross_function_type, "cross-function-same-type-alternative", {*function_a},
                             "cross-function-same-type-alternative-active", scope);
    ASSERT_TRUE(alternate_type_support) << (alternate_type_support ? "" : alternate_type_support.error().message);
    const auto with_alternate_type_support = store.read_view().struct_fields(target, options);
    ASSERT_TRUE(with_alternate_type_support)
        << (with_alternate_type_support ? "" : with_alternate_type_support.error().message);
    ASSERT_EQ(with_alternate_type_support->fields.size(), initial->fields.size());
    ASSERT_TRUE(with_alternate_type_support->read_set_fingerprint.has_value());
    EXPECT_NE(with_alternate_type_support->read_set_fingerprint, initial->read_set_fingerprint);
    EXPECT_EQ(with_alternate_type_support->enumeration_fingerprint, initial->enumeration_fingerprint)
        << "A support-only SameType change does not change the enumerated field proposition set";
    ASSERT_TRUE(store.withdraw(std::get<2>(*alternate_type_support)));
    const auto after_alternate_withdrawal = store.read_view().struct_fields(target, options);
    ASSERT_TRUE(after_alternate_withdrawal)
        << (after_alternate_withdrawal ? "" : after_alternate_withdrawal.error().message);
    EXPECT_EQ(after_alternate_withdrawal->read_set_fingerprint, initial->read_set_fingerprint)
        << "Withdrawing a temporary alternate SameType proof restores the exact prior read set";
    EXPECT_EQ(after_alternate_withdrawal->enumeration_fingerprint, initial->enumeration_fingerprint);

    options.maximum_type_states = 1U;
    const auto bounded = store.read_view().struct_fields(target, options);
    ASSERT_TRUE(bounded) << (bounded ? "" : bounded.error().message);
    EXPECT_FALSE(bounded->complete);
    EXPECT_FALSE(bounded->enumeration_complete);
    EXPECT_TRUE(bounded->incomplete_reason.has_value());
    EXPECT_FALSE(bounded->read_set_fingerprint.has_value())
        << "A truncated traversal cannot advertise a reusable full-query read set";
    EXPECT_FALSE(bounded->enumeration_fingerprint.has_value());
    options.maximum_type_states = core::same_type_query_max_states;

    // Pages are content ordered and never silently cross either the caller's requested scope or page bounds.
    options.limit = 1U;
    const auto first_page = store.read_view().struct_fields(target, options);
    ASSERT_TRUE(first_page) << (first_page ? "" : first_page.error().message);
    ASSERT_EQ(first_page->fields.size(), 1U);
    EXPECT_EQ(first_page->read_set_fingerprint, initial->read_set_fingerprint);
    EXPECT_EQ(first_page->enumeration_fingerprint, initial->enumeration_fingerprint);
    options.offset = 1U;
    const auto second_page = store.read_view().struct_fields(target, options);
    ASSERT_TRUE(second_page) << (second_page ? "" : second_page.error().message);
    ASSERT_EQ(second_page->fields.size(), 1U);
    EXPECT_EQ(second_page->read_set_fingerprint, initial->read_set_fingerprint)
        << "Page offset and limit must not change the fingerprint of the full logical query";
    EXPECT_EQ(second_page->enumeration_fingerprint, initial->enumeration_fingerprint);
    EXPECT_NE(first_page->fields.front().record.id, second_page->fields.front().record.id);
    options.offset = 3U;
    EXPECT_FALSE(store.read_view().struct_fields(target, options));
    options.offset = 0U;
    options.limit = 64U;
    options.scope = other_scope;
    const auto other_scope_page = store.read_view().struct_fields(target, options);
    ASSERT_TRUE(other_scope_page) << (other_scope_page ? "" : other_scope_page.error().message);
    ASSERT_EQ(other_scope_page->fields.size(), 1U);
    EXPECT_EQ(other_scope_page->fields.front().record.id, std::get<0>(*other_scope_field));
    ASSERT_TRUE(other_scope_page->read_set_fingerprint.has_value());
    EXPECT_NE(other_scope_page->read_set_fingerprint, initial->read_set_fingerprint);
    EXPECT_NE(other_scope_page->enumeration_fingerprint, initial->enumeration_fingerprint);
    options.scope = scope;

    // A private fixture context proves field additions invalidate that query without changing the shared golden views.
    const core::ConditionContextRef invalidation_context{"field-query-invalidation-fixture"};
    options.condition_context = invalidation_context;
    const auto before_new_field = store.read_view().struct_fields(target, options);
    ASSERT_TRUE(before_new_field) << (before_new_field ? "" : before_new_field.error().message);
    ASSERT_TRUE(before_new_field->complete);
    ASSERT_TRUE(before_new_field->read_set_fingerprint.has_value());
    const auto newly_observed_field = add_field("newly-observed-field", shared_subject, 0x50U, 4U, invalidation_context,
                                                std::nullopt, scope, *function_a, "newly-observed-field-active");
    ASSERT_TRUE(newly_observed_field);
    const auto after_new_field = store.read_view().struct_fields(target, options);
    ASSERT_TRUE(after_new_field) << (after_new_field ? "" : after_new_field.error().message);
    ASSERT_TRUE(after_new_field->complete);
    ASSERT_TRUE(after_new_field->read_set_fingerprint.has_value());
    ASSERT_TRUE(after_new_field->enumeration_fingerprint.has_value());
    EXPECT_EQ(after_new_field->total_items, before_new_field->total_items + 1U);
    EXPECT_NE(after_new_field->read_set_fingerprint, before_new_field->read_set_fingerprint);
    EXPECT_NE(after_new_field->enumeration_fingerprint, before_new_field->enumeration_fingerprint);

    // Context filtering keeps caller-specific evidence isolated while equal byte ranges retain distinct guard claims.
    options.condition_context = core::ConditionContextRef{"call-context:A"};
    const auto caller_a = store.read_view().struct_fields(target, options);
    ASSERT_TRUE(caller_a) << (caller_a ? "" : caller_a.error().message);
    EXPECT_TRUE(std::ranges::contains(caller_a->fields, std::get<0>(*caller_a_field), field_id));
    EXPECT_FALSE(std::ranges::contains(caller_a->fields, std::get<0>(*caller_b_field), field_id));
    options.condition_context = core::ConditionContextRef{"call-context:B"};
    const auto caller_b = store.read_view().struct_fields(target, options);
    ASSERT_TRUE(caller_b) << (caller_b ? "" : caller_b.error().message);
    EXPECT_TRUE(std::ranges::contains(caller_b->fields, std::get<0>(*caller_b_field), field_id));
    EXPECT_FALSE(std::ranges::contains(caller_b->fields, std::get<0>(*caller_a_field), field_id));
    EXPECT_NE(caller_a->read_set_fingerprint, caller_b->read_set_fingerprint);
    EXPECT_NE(caller_a->enumeration_fingerprint, caller_b->enumeration_fingerprint);
    options.condition_context = core::ConditionContextRef{"path-context:tag"};
    const auto guarded = store.read_view().struct_fields(target, options);
    ASSERT_TRUE(guarded) << (guarded ? "" : guarded.error().message);
    EXPECT_TRUE(std::ranges::contains(guarded->fields, std::get<0>(*guarded_field_a), field_id));
    EXPECT_TRUE(std::ranges::contains(guarded->fields, std::get<0>(*guarded_field_b), field_id));
    EXPECT_NE(std::get<0>(*guarded_field_a), std::get<0>(*guarded_field_b));

    // Withdrawing one function's recipe leaves the shared proposition grounded by function B and preserves other
    // fields.
    ASSERT_TRUE(store.withdraw(std::get<2>(*shared_field_a)));
    EXPECT_EQ(initial_shared->supports.size(), 2U)
        << "A returned page is immutable evidence from its captured read epoch";
    options.condition_context = {};
    const auto after_withdrawal = store.read_view().struct_fields(target, options);
    ASSERT_TRUE(after_withdrawal) << (after_withdrawal ? "" : after_withdrawal.error().message);
    EXPECT_NE(after_withdrawal->read_set_fingerprint, initial->read_set_fingerprint)
        << "Withdrawing one live proof must invalidate the exact field-query support read set";
    EXPECT_EQ(after_withdrawal->enumeration_fingerprint, initial->enumeration_fingerprint)
        << "Withdrawing one support must not change field enumeration while an alternate proof remains";
    const auto surviving_shared = std::ranges::find(after_withdrawal->fields, std::get<0>(*shared_field_a), field_id);
    ASSERT_NE(surviving_shared, after_withdrawal->fields.end());
    ASSERT_EQ(surviving_shared->supports.size(), 1U);
    EXPECT_EQ(surviving_shared->supports.front().derivation.id, std::get<1>(*shared_field_b));
    EXPECT_TRUE(std::ranges::contains(after_withdrawal->fields, std::get<0>(*related_field), field_id));

    // Requery the same context that exposed the temporary field so its disappearance proves support-driven removal.
    options.condition_context = invalidation_context;
    ASSERT_TRUE(store.withdraw(std::get<2>(*newly_observed_field)));
    const auto after_new_field_withdrawal = store.read_view().struct_fields(target, options);
    ASSERT_TRUE(after_new_field_withdrawal)
        << (after_new_field_withdrawal ? "" : after_new_field_withdrawal.error().message);
    EXPECT_EQ(after_new_field_withdrawal->enumeration_fingerprint, before_new_field->enumeration_fingerprint)
        << "Removing the final support restores the prior enumeration token for the same query context";

    // The temporary field is gone, so the stable context-free golden view is ready for rendering again.
    options.condition_context = {};
    const auto report_after_withdrawal = store.read_view().struct_fields(target, options);
    ASSERT_TRUE(report_after_withdrawal) << (report_after_withdrawal ? "" : report_after_withdrawal.error().message);
    ASSERT_EQ(report_after_withdrawal->total_items, 2U);
    EXPECT_EQ(report_after_withdrawal->enumeration_fingerprint, initial->enumeration_fingerprint)
        << "Removing the only support for a newly added field restores the earlier enumeration identity";

    // A minimal validated CFG/DFG pair proves the NodeRef overload checks both exact graph ownership and value ID.
    const auto node_scope = core::ScopeRef{"resource:node-ref-fixture"};
    const core::Address node_entry{core::AddressSpaceId{"ram"}, 0x3000U};
    const core::FunctionBodyHypothesisPayload body_payload{
        node_entry, {{0x3000U, 0x3002U}}, {0x3000U}, {{0x3000U, {0x90U, 0xc3U}}}};
    const auto body_encoded = core::encode_function_body_hypothesis_payload(body_payload);
    ASSERT_TRUE(body_encoded) << (body_encoded ? "" : body_encoded.error().message);
    const auto body_record = core::HypothesisRecord::create(
        core::HypothesisIdentity{"FunctionBodyHypothesis.v1",
                                 core::function_body_subject("node-ref-fixture", node_entry),
                                 *body_encoded,
                                 node_scope,
                                 {}});
    const auto body_support =
        add_supported_record(body_record, "node-fixture-body", {}, "node-body-active", node_scope);
    ASSERT_TRUE(body_support) << (body_support ? "" : body_support.error().message);

    const std::string fingerprint(64U, 'b');
    const core::HighControlFlowGraphPayload cfg_payload{fingerprint, {{0U, "ram", node_entry.offset}}, {}};
    const auto cfg_encoded = core::encode_high_control_flow_graph_payload(cfg_payload);
    ASSERT_TRUE(cfg_encoded) << (cfg_encoded ? "" : cfg_encoded.error().message);
    const auto cfg_digest = core::graph_payload_sha256(*cfg_encoded);
    ASSERT_TRUE(cfg_digest) << (cfg_digest ? "" : cfg_digest.error().message);
    const auto cfg_record = core::HypothesisRecord::create(
        core::HypothesisIdentity{std::string{core::high_control_flow_graph_hypothesis_kind},
                                 body_record.identity.subject,
                                 *cfg_encoded,
                                 node_scope,
                                 {body_record.id}});
    const auto cfg_support =
        add_supported_record(cfg_record, "node-fixture-cfg", {body_record.id}, "node-cfg-active", node_scope);
    ASSERT_TRUE(cfg_support) << (cfg_support ? "" : cfg_support.error().message);

    core::FunctionDataFlowGraphPayload dfg_payload;
    dfg_payload.export_fingerprint = fingerprint;
    dfg_payload.high_cfg_digest = *cfg_digest;
    dfg_payload.values = {{7U, "register", 0U, 8U, std::nullopt, "input"}, {8U, "unique", 0U, 8U, 1U, "copy"}};
    dfg_payload.operations = {{1U,
                               "COPY",
                               std::to_underlying(core::PcodeOpcode::copy),
                               "ram",
                               node_entry.offset,
                               8U,
                               {7U},
                               0U,
                               {},
                               {},
                               std::nullopt}};
    const auto dfg_encoded = core::encode_function_data_flow_graph_payload(dfg_payload);
    ASSERT_TRUE(dfg_encoded) << (dfg_encoded ? "" : dfg_encoded.error().message);
    const auto dfg_record = core::HypothesisRecord::create(
        core::HypothesisIdentity{std::string{core::function_data_flow_graph_hypothesis_kind},
                                 body_record.identity.subject,
                                 *dfg_encoded,
                                 node_scope,
                                 {body_record.id, cfg_record.id}});
    const auto dfg_support = add_supported_record(dfg_record, "node-fixture-dfg", {body_record.id, cfg_record.id},
                                                  "node-dfg-active", node_scope);
    ASSERT_TRUE(dfg_support) << (dfg_support ? "" : dfg_support.error().message);
    const core::NodeRef node{std::get<0>(*dfg_support), 7U};
    const auto node_field = add_field("node-ref-field", core::node_type_subject(node), 0x8U, 4U, {}, std::nullopt,
                                      node_scope, node.data_flow_id, "node-ref-field-active");
    ASSERT_TRUE(node_field) << (node_field ? "" : node_field.error().message);
    core::StructFieldQueryOptions node_options;
    node_options.scope = node_scope;
    const auto node_query = store.read_view().struct_fields(core::StructFieldQueryTarget{node}, node_options);
    ASSERT_TRUE(node_query) << (node_query ? "" : node_query.error().message);
    ASSERT_EQ(node_query->fields.size(), 1U);
    EXPECT_EQ(node_query->fields.front().record.id, std::get<0>(*node_field));
    EXPECT_EQ(node_query->fields.front().type_routes.front().condition_context, core::ConditionContextRef{});
    EXPECT_EQ(node_query->fields.front().type_routes.front().proof.relation_ids, std::vector<core::HypothesisId>{});

    std::map<core::HypothesisId, std::string> field_labels{
        {std::get<0>(*shared_field_a), "shared-field"},         {std::get<0>(*related_field), "same-type-field"},
        {std::get<0>(*other_scope_field), "other-scope-field"}, {std::get<0>(*caller_a_field), "caller-A-field"},
        {std::get<0>(*caller_b_field), "caller-B-field"},       {std::get<0>(*guarded_field_a), "guarded-field-A"},
        {std::get<0>(*guarded_field_b), "guarded-field-B"},     {std::get<0>(*node_field), "node-ref-field"}};
    const std::map<core::DerivationId, std::string> recipe_labels{
        {std::get<1>(*shared_field_a), "function-A"}, {std::get<1>(*shared_field_b), "function-B"},
        {std::get<1>(*related_field), "function-C"},  {std::get<1>(*caller_a_field), "caller-A"},
        {std::get<1>(*caller_b_field), "caller-B"},   {std::get<1>(*guarded_field_a), "branch-A"},
        {std::get<1>(*guarded_field_b), "branch-B"},  {std::get<1>(*node_field), "exact-DFG-node"}};
    const std::map<core::HypothesisId, std::string> relation_labels{{std::get<0>(*type_link), "shared=related"}};
    std::string report{"# Cross-Function Scoped Field Recovery\n\n"};
    report += render_struct_field_query_section("Shared type before support withdrawal", *initial, field_labels,
                                                recipe_labels, relation_labels);
    report += render_struct_field_query_section("Shared type after function-A withdrawal", *report_after_withdrawal,
                                                field_labels, recipe_labels, relation_labels);
    report +=
        render_struct_field_query_section("Caller A context", *caller_a, field_labels, recipe_labels, relation_labels);
    report +=
        render_struct_field_query_section("Caller B context", *caller_b, field_labels, recipe_labels, relation_labels);
    report += render_struct_field_query_section("Distinct guards in one path context", *guarded, field_labels,
                                                recipe_labels, relation_labels);
    report += render_struct_field_query_section("Exact DFG NodeRef", *node_query, field_labels, recipe_labels,
                                                relation_labels);
    report += "The caller/path contexts are independent query roots; only `shared-field` is supported by both "
              "function A and function B, so withdrawing A removes one proof and leaves the proposition live.\n";
    const auto report_write_error = write_hypothesis_report("cross-function-scoped-fields.md", report);
    ASSERT_FALSE(report_write_error.has_value()) << *report_write_error;
    const auto expected_report = read_hypothesis_report("cross-function-scoped-fields.md");
    ASSERT_TRUE(expected_report)
        << "The reviewed cross-function field report baseline is missing; generated report follows:\n"
        << report;
    if (report != *expected_report) {
        const auto [line, section] = first_hypothesis_report_difference(*expected_report, report);
        ADD_FAILURE()
            << "Cross-function field report differs in " << section << " at line " << line
            << ". Full fixed and generated reports are available under runtime/tests/reports and the build tree.";
    }
}

/// Verifies partial aggregates are exact field-set propositions and lose support when a mandatory member loses its
/// evidence, preventing an aggregate from outliving one of its constituent fields.
TEST(HypothesisStore, PartialTypeAggregateRequiresExactSupportedFieldSet) {
    const core::SubjectRef root{"type-root:runtime-aggregate"};
    const core::ScopeRef scope{"resource:runtime-aggregate"};
    const auto first = core::create_struct_field_hypothesis_record(
        core::StructFieldHypothesisPayload{
            root, 0x10U, 4U, std::nullopt, std::nullopt, core::GuardPrecision::exact, {}},
        scope);
    const auto second = core::create_struct_field_hypothesis_record(
        core::StructFieldHypothesisPayload{
            root, 0x18U, 8U, std::nullopt, std::nullopt, core::GuardPrecision::exact, {}},
        scope);
    ASSERT_TRUE(first);
    ASSERT_TRUE(second);

    hypotheses::HypothesisStore store;
    const auto first_support =
        add_root_support(store, *first, "aggregate-field-source.v1:first", "aggregate-field:first", scope.value());
    const auto second_support =
        add_root_support(store, *second, "aggregate-field-source.v1:second", "aggregate-field:second", scope.value());
    ASSERT_TRUE(first_support);
    ASSERT_TRUE(second_support);
    const std::array fields{*first, *second};
    const auto aggregate = core::create_partial_type_aggregate_hypothesis_record({root, fields, scope});
    ASSERT_TRUE(aggregate);
    const auto aggregate_handle = store.add_hypothesis(*aggregate);
    ASSERT_TRUE(aggregate_handle) << (aggregate_handle ? "" : aggregate_handle.error().message);
    const auto forged_recipe =
        core::DerivationRecord::create(aggregate->id, "aggregate-fields-forged.v1", {first->id}, scope);
    EXPECT_FALSE(store.add_derivation(forged_recipe));
    const auto aggregate_derivation = core::create_type_aggregate_support_derivation({*aggregate, fields, {}});
    ASSERT_TRUE(aggregate_derivation);
    const auto registered_recipe = store.add_derivation(*aggregate_derivation);
    ASSERT_TRUE(registered_recipe);
    ASSERT_TRUE(store.activate(*registered_recipe, core::SupportActivationId{"aggregate-fields-active"}));
    const auto initially_eligible = store.eligible_hypotheses();
    EXPECT_NE(std::ranges::find(initially_eligible, aggregate->id), initially_eligible.end());

    // Each field is a mandatory member owner, so dropping one source proof invalidates the combined candidate.
    ASSERT_TRUE(store.withdraw(core::SupportActivationId{"aggregate-field:first"}));
    const auto eligible_after_loss = store.eligible_hypotheses();
    EXPECT_EQ(std::ranges::find(eligible_after_loss, aggregate->id), eligible_after_loss.end());

    // Reasserting the same field proposition restores its exact aggregate without changing the candidate identity.
    const auto restored_support = store.add_derivation(
        core::DerivationRecord::create(first->id, "aggregate-field-source.v1:first-restored", {}, scope));
    ASSERT_TRUE(restored_support);
    ASSERT_TRUE(store.activate(*restored_support, core::SupportActivationId{"aggregate-field:first-restored"}));
    const auto eligible_after_restore = store.eligible_hypotheses();
    EXPECT_NE(std::ranges::find(eligible_after_restore, aggregate->id), eligible_after_restore.end());
}

/// Verifies one aggregate can survive loss of a direct SameType route through an independent transitive route recipe.
TEST(HypothesisStore, SameTypeAggregateRoutesRemainIndependentSufficientRecipes) {
    const core::SubjectRef root{"type-root:runtime-routed-aggregate"};
    const core::SubjectRef source{"function-entry:runtime-routed-field"};
    const core::SubjectRef bridge{"type-bridge:runtime-routed-field"};
    const core::ScopeRef scope{"resource:runtime-routed-aggregate"};
    const auto field = core::create_struct_field_hypothesis_record(
        core::StructFieldHypothesisPayload{
            source, 0x20U, 4U, std::nullopt, std::nullopt, core::GuardPrecision::exact, {}},
        scope);
    ASSERT_TRUE(field);

    hypotheses::HypothesisStore store;
    const auto field_support =
        add_root_support(store, *field, "routed-aggregate-field.v1", "routed-aggregate-field-active", scope.value());
    ASSERT_TRUE(field_support);
    /// Adds one supported pointee equality and returns its immutable record with the withdrawable activation.
    /// @param left Stable type subject at the first equality endpoint.
    /// @param right Stable type subject at the second equality endpoint.
    /// @param activation One-shot tag used to remove just this route edge later.
    /// @return Exact relation record and activation ID, or the first encoding/store error.
    const auto add_relation =
        [&](const core::SubjectRef& left, const core::SubjectRef& right,
            std::string activation) -> core::Result<std::pair<core::HypothesisRecord, core::SupportActivationId>> {
        auto relation = core::create_same_type_hypothesis_record(
            core::SameTypeHypothesisPayload{core::TypeOccurrenceRef{left, core::TypeInterpretationLevel::pointee},
                                            core::TypeOccurrenceRef{right, core::TypeInterpretationLevel::pointee},
                                            std::nullopt,
                                            core::GuardPrecision::exact,
                                            {}},
            scope);
        if (!relation)
            return std::unexpected(relation.error());
        const core::SupportActivationId activation_id{std::move(activation)};
        const auto relation_support =
            add_root_support(store, *relation, "routed-aggregate-relation.v1", activation_id.value(), scope.value());
        if (!relation_support)
            return std::unexpected(relation_support.error());
        return std::pair{*relation, activation_id};
    };
    const auto direct_route = add_relation(root, source, "routed-aggregate-direct-active");
    const auto root_to_bridge = add_relation(root, bridge, "routed-aggregate-root-bridge-active");
    const auto bridge_to_source = add_relation(bridge, source, "routed-aggregate-bridge-source-active");
    ASSERT_TRUE(direct_route) << (direct_route ? "" : direct_route.error().message);
    ASSERT_TRUE(root_to_bridge) << (root_to_bridge ? "" : root_to_bridge.error().message);
    ASSERT_TRUE(bridge_to_source) << (bridge_to_source ? "" : bridge_to_source.error().message);

    const std::array fields{*field};
    const auto aggregate = core::create_partial_type_aggregate_hypothesis_record({root, fields, scope});
    ASSERT_TRUE(aggregate);
    ASSERT_TRUE(store.add_hypothesis(*aggregate));
    const std::array direct_relations{direct_route->first};
    const std::array transitive_relations{root_to_bridge->first, bridge_to_source->first};
    const auto direct_recipe = core::create_type_aggregate_support_derivation({*aggregate, fields, direct_relations});
    const auto transitive_recipe =
        core::create_type_aggregate_support_derivation({*aggregate, fields, transitive_relations});
    ASSERT_TRUE(direct_recipe) << (direct_recipe ? "" : direct_recipe.error().message);
    ASSERT_TRUE(transitive_recipe) << (transitive_recipe ? "" : transitive_recipe.error().message);
    EXPECT_EQ(direct_recipe->conclusion, transitive_recipe->conclusion);
    EXPECT_NE(direct_recipe->id, transitive_recipe->id);

    const auto direct_registered = store.add_derivation(*direct_recipe);
    const auto transitive_registered = store.add_derivation(*transitive_recipe);
    ASSERT_TRUE(direct_registered) << (direct_registered ? "" : direct_registered.error().message);
    ASSERT_TRUE(transitive_registered) << (transitive_registered ? "" : transitive_registered.error().message);
    ASSERT_TRUE(store.activate(*direct_registered, core::SupportActivationId{"routed-aggregate-direct-recipe"}));
    ASSERT_TRUE(
        store.activate(*transitive_registered, core::SupportActivationId{"routed-aggregate-transitive-recipe"}));
    const auto initially_eligible = store.eligible_hypotheses();
    EXPECT_NE(std::ranges::find(initially_eligible, aggregate->id), initially_eligible.end());

    // Losing the direct edge invalidates only its recipe because the transitive proof remains independently grounded.
    ASSERT_TRUE(store.withdraw(direct_route->second));
    const auto after_direct_loss = store.eligible_hypotheses();
    EXPECT_NE(std::ranges::find(after_direct_loss, aggregate->id), after_direct_loss.end());

    // Removing the last edge of the surviving route removes the aggregate until that exact relation is re-supported.
    ASSERT_TRUE(store.withdraw(bridge_to_source->second));
    const auto after_both_routes_lost = store.eligible_hypotheses();
    EXPECT_EQ(std::ranges::find(after_both_routes_lost, aggregate->id), after_both_routes_lost.end());
    const auto restored_relation_recipe = store.add_derivation(
        core::DerivationRecord::create(bridge_to_source->first.id, "routed-aggregate-relation-restored.v1", {}, scope));
    ASSERT_TRUE(restored_relation_recipe);
    ASSERT_TRUE(store.activate(*restored_relation_recipe,
                               core::SupportActivationId{"routed-aggregate-bridge-source-restored"}));
    const auto after_restore = store.eligible_hypotheses();
    EXPECT_NE(std::ranges::find(after_restore, aggregate->id), after_restore.end());
}

/// Verifies proof cycles are rejected and stale dense handles cannot resolve after an epoch change.
TEST(HypothesisStore, RejectsCircularProofsAndExpiresOldHandles) {
    hypotheses::HypothesisStore store;
    const auto a = make_hypothesis("TestHypothesis", "subject:A", "A");
    const auto b = make_hypothesis("TestHypothesis", "subject:B", "B");
    auto handle_a = store.add_hypothesis(a);
    ASSERT_TRUE(handle_a);
    ASSERT_TRUE(store.add_hypothesis(b));

    auto a_from_b = store.add_derivation(core::DerivationRecord::create(a.id, "rule-A-from-B", {b.id}));
    ASSERT_TRUE(a_from_b);
    const auto b_from_a = store.add_derivation(core::DerivationRecord::create(b.id, "rule-B-from-A", {a.id}));
    ASSERT_FALSE(b_from_a);
    EXPECT_EQ(b_from_a.error().code, core::DiagnosticCode::conflict);
    EXPECT_TRUE(store.eligible_hypotheses().empty());

    ASSERT_TRUE(store.advance_handle_epoch());
    EXPECT_FALSE(store.get(*handle_a).has_value());
    EXPECT_TRUE(store.get(a.id).has_value());
}

/// Verifies paged reads copy only the requested bounded range and preserve opaque NUL/non-UTF-8 payload bytes.
TEST(HypothesisStore, PayloadSlicesPreserveOpaqueBytesAndBoundEachCopy) {
    hypotheses::HypothesisStore store;
    std::string payload{"head"};
    payload.push_back('\0');
    payload.push_back(static_cast<char>(0xff));
    payload.append("tail");
    const auto record = core::HypothesisRecord::create(core::HypothesisIdentity{
        "OpaquePayload.v1", core::SubjectRef{"opaque-subject"}, payload, core::ScopeRef{"opaque-scope"}, {}});
    ASSERT_TRUE(store.add_hypothesis(record));

    const auto first = store.payload_slice(record.id, 0U, 4U);
    ASSERT_TRUE(first);
    EXPECT_EQ(first->kind, "OpaquePayload.v1");
    EXPECT_EQ(first->subject, core::SubjectRef{"opaque-subject"});
    EXPECT_EQ(first->payload_byte_count, payload.size());
    EXPECT_EQ(first->byte_offset, 0U);
    EXPECT_EQ(first->chunk_bytes, "head");
    EXPECT_TRUE(first->has_more);

    const auto middle = store.payload_slice(record.id, 4U, 2U);
    ASSERT_TRUE(middle);
    std::string expected_middle;
    expected_middle.push_back('\0');
    expected_middle.push_back(static_cast<char>(0xff));
    EXPECT_EQ(middle->chunk_bytes, expected_middle);
    EXPECT_EQ(middle->byte_offset, 4U);
    EXPECT_TRUE(middle->has_more);

    const auto final = store.payload_slice(record.id, 6U, 100U);
    ASSERT_TRUE(final);
    EXPECT_EQ(final->chunk_bytes, "tail");
    EXPECT_FALSE(final->has_more);
    EXPECT_FALSE(store.payload_slice(record.id, payload.size() + 1U, 1U));
    EXPECT_FALSE(store.payload_slice(record.id, 0U, 0U));
}

/// Verifies half-open candidate intervals support point lookup even when a later insertion extends earlier prefix
/// maxima, and that subject/payload entry disagreement is rejected before index publication.
TEST(HypothesisStore, FunctionBodyIntervalIndexUsesExactAddressAndRejectsMismatchedSubjects) {
    hypotheses::HypothesisStore store;
    const std::string resource{"interval-artifact"};
    const core::Address entry{core::AddressSpaceId{"ram"}, 0x1008U};
    const core::FunctionBodyHypothesisPayload short_payload{
        entry, {{0x1008U, 0x1010U}}, {0x1008U}, {{0x1008U, {0x90U}}}};
    const auto encoded_short = core::encode_function_body_hypothesis_payload(short_payload);
    ASSERT_TRUE(encoded_short) << (encoded_short ? "" : encoded_short.error().message);
    const auto short_body =
        core::HypothesisRecord::create(core::HypothesisIdentity{"FunctionBodyHypothesis.v1",
                                                                core::function_body_subject(resource, entry),
                                                                *encoded_short,
                                                                core::ScopeRef{"resource:" + resource},
                                                                {}});
    const core::FunctionBodyHypothesisPayload long_payload{
        entry, {{0x1000U, 0x1100U}}, {0x1008U}, {{0x1008U, {0xc3U}}}};
    const auto encoded_long = core::encode_function_body_hypothesis_payload(long_payload);
    ASSERT_TRUE(encoded_long) << (encoded_long ? "" : encoded_long.error().message);
    const auto long_body =
        core::HypothesisRecord::create(core::HypothesisIdentity{"FunctionBodyHypothesis.v1",
                                                                core::function_body_subject(resource, entry),
                                                                *encoded_long,
                                                                core::ScopeRef{"resource:" + resource},
                                                                {}});
    ASSERT_TRUE(store.add_hypothesis(short_body));
    // Inserting an earlier start changes the prefix maximum used to prune backward interval lookups.
    ASSERT_TRUE(store.add_hypothesis(long_body));

    EXPECT_EQ(store.function_body_candidates_containing(resource, core::Address{entry.space, 0x1004U}),
              (std::vector<core::HypothesisId>{long_body.id}));
    const auto overlapping_candidates =
        store.function_body_candidates_containing(resource, core::Address{entry.space, 0x1009U});
    EXPECT_EQ(std::set<core::HypothesisId>(overlapping_candidates.begin(), overlapping_candidates.end()),
              (std::set<core::HypothesisId>{short_body.id, long_body.id}));
    EXPECT_EQ(store.function_body_candidates_containing(resource, core::Address{entry.space, 0x1010U}),
              (std::vector<core::HypothesisId>{long_body.id}));
    EXPECT_TRUE(store.function_body_candidates_containing(resource, core::Address{entry.space, 0x1100U}).empty());
    EXPECT_TRUE(store.function_body_candidates_containing("other-artifact", entry).empty());
    EXPECT_TRUE(
        store.function_body_candidates_containing(resource, core::Address{core::AddressSpaceId{"register"}, 0x1009U})
            .empty());

    const auto mismatched_subject = core::HypothesisRecord::create(
        core::HypothesisIdentity{"FunctionBodyHypothesis.v1",
                                 core::function_body_subject(resource, core::Address{entry.space, entry.offset + 1U}),
                                 long_body.identity.payload_key,
                                 core::ScopeRef{"resource:" + resource},
                                 {}});
    const auto rejected = store.add_hypothesis(mismatched_subject);
    ASSERT_FALSE(rejected);
    EXPECT_EQ(rejected.error().code, core::DiagnosticCode::event_corrupt);
    EXPECT_EQ(store.function_body_candidates_containing(resource, core::Address{entry.space, 0x1004U}),
              (std::vector<core::HypothesisId>{long_body.id}));
}

/// Verifies name and selection propositions cannot be attached to a different body entry or resource.
TEST(HypothesisStore, FunctionNamesAndSelectionsRequireTheExactBodyOwner) {
    hypotheses::HypothesisStore store;
    const std::string resource{"owned-candidate-artifact"};
    const core::Address entry{core::AddressSpaceId{"ram"}, 0x2300U};
    const core::FunctionBodyHypothesisPayload payload{
        entry, {{0x2300U, 0x2302U}}, {0x2300U}, {{0x2300U, {0x90U, 0xc3U}}}};
    const auto encoded = core::encode_function_body_hypothesis_payload(payload);
    ASSERT_TRUE(encoded) << (encoded ? "" : encoded.error().message);
    const auto body =
        core::HypothesisRecord::create(core::HypothesisIdentity{"FunctionBodyHypothesis.v1",
                                                                core::function_body_subject(resource, entry),
                                                                *encoded,
                                                                core::ScopeRef{"resource:" + resource},
                                                                {}});
    ASSERT_TRUE(store.add_hypothesis(body));

    const auto wrong_entry_name = core::HypothesisRecord::create(
        core::HypothesisIdentity{"FunctionNameHypothesis.v1",
                                 core::function_name_subject(resource, core::Address{entry.space, 0x2301U}),
                                 "wrong-entry-name",
                                 body.identity.scope,
                                 {body.id}});
    const auto rejected_name = store.add_hypothesis(wrong_entry_name);
    ASSERT_FALSE(rejected_name);
    EXPECT_EQ(rejected_name.error().code, core::DiagnosticCode::resource_mismatch);
    EXPECT_FALSE(store.get(wrong_entry_name.id));

    const auto wrong_resource_selection = core::HypothesisRecord::create(
        core::HypothesisIdentity{"FunctionSelectionPreference.v1",
                                 core::function_selection_subject("different-artifact", entry),
                                 body.id.value(),
                                 body.identity.scope,
                                 {body.id}});
    const auto rejected_selection = store.add_hypothesis(wrong_resource_selection);
    ASSERT_FALSE(rejected_selection);
    EXPECT_EQ(rejected_selection.error().code, core::DiagnosticCode::resource_mismatch);
    EXPECT_FALSE(store.get(wrong_resource_selection.id));
}

/// Verifies a durable DFG cannot borrow another candidate's CFG or attach to a CFG owned by a different body.
TEST(HypothesisStore, HighPcodeGraphsRequireTheExactBodyAndCfgOwners) {
    hypotheses::HypothesisStore store;
    const std::string resource{"runtime-graph-owner"};
    const core::Address entry{core::AddressSpaceId{"ram"}, 0x3000U};
    const auto scope = core::ScopeRef{"resource:" + resource};
    const auto body_subject = core::function_body_subject(resource, entry);
    const core::FunctionBodyHypothesisPayload body_payload_a{
        entry, {{0x3000U, 0x3001U}}, {0x3000U}, {{0x3000U, {0x90U}}}};
    const core::FunctionBodyHypothesisPayload body_payload_b{
        entry, {{0x3000U, 0x3001U}}, {0x3000U}, {{0x3000U, {0xccU}}}};
    const auto encoded_body_a = core::encode_function_body_hypothesis_payload(body_payload_a);
    const auto encoded_body_b = core::encode_function_body_hypothesis_payload(body_payload_b);
    ASSERT_TRUE(encoded_body_a);
    ASSERT_TRUE(encoded_body_b);
    const auto body_a = core::HypothesisRecord::create(
        core::HypothesisIdentity{"FunctionBodyHypothesis.v1", body_subject, *encoded_body_a, scope, {}});
    const auto body_b = core::HypothesisRecord::create(
        core::HypothesisIdentity{"FunctionBodyHypothesis.v1", body_subject, *encoded_body_b, scope, {}});
    ASSERT_TRUE(store.add_hypothesis(body_a));
    ASSERT_TRUE(store.add_hypothesis(body_b));

    const std::string fingerprint(64U, 'a');
    const core::HighControlFlowGraphPayload cfg_payload_a{fingerprint, {{0U, "ram", entry.offset}}, {}};
    const core::HighControlFlowGraphPayload cfg_payload_b{
        fingerprint, {{0U, "ram", entry.offset}, {1U, "ram", entry.offset + 0x10U}}, {}};
    const auto encoded_cfg_a = core::encode_high_control_flow_graph_payload(cfg_payload_a);
    const auto encoded_cfg_b = core::encode_high_control_flow_graph_payload(cfg_payload_b);
    ASSERT_TRUE(encoded_cfg_a);
    ASSERT_TRUE(encoded_cfg_b);
    const auto digest_cfg_a = core::graph_payload_sha256(*encoded_cfg_a);
    const auto digest_cfg_b = core::graph_payload_sha256(*encoded_cfg_b);
    ASSERT_TRUE(digest_cfg_a);
    ASSERT_TRUE(digest_cfg_b);
    const auto cfg_a = core::HypothesisRecord::create(core::HypothesisIdentity{
        std::string{core::high_control_flow_graph_hypothesis_kind}, body_subject, *encoded_cfg_a, scope, {body_a.id}});
    ASSERT_TRUE(store.add_hypothesis(cfg_a));
    const auto cfg_b = core::HypothesisRecord::create(core::HypothesisIdentity{
        std::string{core::high_control_flow_graph_hypothesis_kind}, body_subject, *encoded_cfg_b, scope, {body_a.id}});
    ASSERT_TRUE(store.add_hypothesis(cfg_b));

    /// Creates a structurally valid one-value DFG that the registry can compare with different owner closures.
    /// @param cfg_digest Exact graph payload digest placed in the DFG's required CFG slot.
    /// @return Complete minimal graph payload with no synthetic positional-field assumptions.
    const auto make_owner_fixture = [&](const std::string& cfg_digest) {
        core::FunctionDataFlowGraphPayload graph;
        graph.export_fingerprint = fingerprint;
        graph.high_cfg_digest = cfg_digest;
        graph.values = {{0U, "const", 7U, 1U, std::nullopt, {}}};
        graph.operations = {{1U, "COPY", 1U, "ram", entry.offset, std::nullopt, {0U}, 0U, {}, {}}};
        return graph;
    };
    // Both invalid DFGs are individually well-formed; only the registry can verify their exact owner closure.
    const auto graph_for_cfg_a = make_owner_fixture(*digest_cfg_a);
    const auto encoded_graph_for_cfg_a = core::encode_function_data_flow_graph_payload(graph_for_cfg_a);
    ASSERT_TRUE(encoded_graph_for_cfg_a);
    const auto wrong_body_owner = core::HypothesisRecord::create(
        core::HypothesisIdentity{std::string{core::function_data_flow_graph_hypothesis_kind},
                                 body_subject,
                                 *encoded_graph_for_cfg_a,
                                 scope,
                                 {body_b.id, cfg_a.id}});
    const auto rejected_wrong_body_owner = store.add_hypothesis(wrong_body_owner);
    ASSERT_FALSE(rejected_wrong_body_owner);
    EXPECT_EQ(rejected_wrong_body_owner.error().code, core::DiagnosticCode::resource_mismatch);
    EXPECT_FALSE(store.get(wrong_body_owner.id));

    const auto graph_for_cfg_b = make_owner_fixture(*digest_cfg_b);
    const auto encoded_graph_for_cfg_b = core::encode_function_data_flow_graph_payload(graph_for_cfg_b);
    ASSERT_TRUE(encoded_graph_for_cfg_b);
    const auto wrong_cfg_owner = core::HypothesisRecord::create(
        core::HypothesisIdentity{std::string{core::function_data_flow_graph_hypothesis_kind},
                                 body_subject,
                                 *encoded_graph_for_cfg_b,
                                 scope,
                                 {body_a.id, cfg_a.id}});
    const auto rejected_wrong_cfg_owner = store.add_hypothesis(wrong_cfg_owner);
    ASSERT_FALSE(rejected_wrong_cfg_owner);
    EXPECT_EQ(rejected_wrong_cfg_owner.error().code, core::DiagnosticCode::resource_mismatch);
    EXPECT_FALSE(store.get(wrong_cfg_owner.id));

    const auto forged_condition = core::extract_condition_expression(
        body_a.id, graph_for_cfg_a, 0U, core::ConditionContextRef{"registry-condition-owner-check"});
    ASSERT_TRUE(forged_condition);
    const auto encoded_condition = core::encode_condition_expression_extraction(*forged_condition);
    ASSERT_TRUE(encoded_condition);
    const auto wrong_kind_owner = core::HypothesisRecord::create(core::HypothesisIdentity{
        std::string{core::condition_expression_hypothesis_kind}, body_subject, *encoded_condition, scope, {body_a.id}});
    const auto rejected_wrong_kind_owner = store.add_hypothesis(wrong_kind_owner);
    ASSERT_FALSE(rejected_wrong_kind_owner);
    EXPECT_EQ(rejected_wrong_kind_owner.error().code, core::DiagnosticCode::resource_mismatch);
    EXPECT_FALSE(store.get(wrong_kind_owner.id));

    // Register one internally valid DFG and its source condition so the next rejection isolates the forged edge link.
    const auto valid_dfg = core::HypothesisRecord::create(
        core::HypothesisIdentity{std::string{core::function_data_flow_graph_hypothesis_kind},
                                 body_subject,
                                 *encoded_graph_for_cfg_a,
                                 scope,
                                 {body_a.id, cfg_a.id}});
    ASSERT_TRUE(store.add_hypothesis(valid_dfg));
    const auto valid_condition = core::extract_condition_expression(
        valid_dfg.id, graph_for_cfg_a, 0U, core::ConditionContextRef{"intra-function:" + valid_dfg.id.value()});
    ASSERT_TRUE(valid_condition);
    const auto valid_condition_payload = core::encode_condition_expression_extraction(*valid_condition);
    ASSERT_TRUE(valid_condition_payload);
    const auto condition_record =
        core::HypothesisRecord::create(core::HypothesisIdentity{std::string{core::condition_expression_hypothesis_kind},
                                                                body_subject,
                                                                *valid_condition_payload,
                                                                scope,
                                                                {valid_dfg.id}});
    ASSERT_TRUE(store.add_hypothesis(condition_record));

    auto unowned_edge = core::DecompilationHighControlFlowEdge{
        .source_block = 0U,
        .target_block = 1U,
        .outgoing_ordinal = 0U,
        .incoming_ordinal = 0U,
        .condition_state = core::DecompilationHighControlFlowConditionState::cbranch,
        .branch_condition_value = 0U,
        .native_true_edge = true,
        .condition_boolean_flip = false,
        .fallthrough_when_true = false};
    const auto normalized_guard = core::derive_condition_edge_guard(
        unowned_edge, &*valid_condition, core::ConditionContextRef{"intra-function:" + valid_dfg.id.value()});
    ASSERT_TRUE(normalized_guard);
    const core::ConditionEdgeGuardHypothesisPayload forged_guard_payload{cfg_a.id, valid_dfg.id, condition_record.id,
                                                                         unowned_edge, normalized_guard->summary};
    const auto encoded_guard = core::encode_condition_edge_guard_payload(forged_guard_payload);
    ASSERT_TRUE(encoded_guard);
    const auto forged_guard =
        core::HypothesisRecord::create(core::HypothesisIdentity{std::string{core::condition_edge_guard_hypothesis_kind},
                                                                body_subject,
                                                                *encoded_guard,
                                                                scope,
                                                                {cfg_a.id, valid_dfg.id, condition_record.id}});
    const auto rejected_unowned_edge = store.add_hypothesis(forged_guard);
    ASSERT_FALSE(rejected_unowned_edge);
    EXPECT_EQ(rejected_unowned_edge.error().code, core::DiagnosticCode::resource_mismatch);
    EXPECT_FALSE(store.get(forged_guard.id));
}

/// Starts with an empty subject partition, then races one writer against a held read view.
/// The view must keep returning the original empty state, while the writer publishes successfully once the view ends;
/// these checks protect the resolver from combining candidates and support computed from different registry states.
TEST(HypothesisReadView, HoldsConsistentStateAgainstWriter) {
    hypotheses::HypothesisStore store;
    const auto subject = core::SubjectRef{"function:lease-check"};
    const auto candidate = make_hypothesis("FunctionHypothesis", subject.value(), "lease-candidate");
    std::promise<void> writer_started;
    std::promise<bool> writer_published;
    auto writer_started_future = writer_started.get_future();
    auto writer_published_future = writer_published.get_future();
    std::jthread writer;

    {
        const auto view = store.read_view();
        EXPECT_TRUE(view.for_subject(subject).empty());
        // Signal immediately before the registry call so the test can verify that publication waits on the lease.
        writer = std::jthread([&] {
            writer_started.set_value();
            writer_published.set_value(store.add_hypothesis(candidate).has_value());
        });
        ASSERT_EQ(writer_started_future.wait_for(std::chrono::seconds{2}), std::future_status::ready);
        // The writer has reached the publication call, but the lease must keep every view query on the old epoch.
        EXPECT_EQ(writer_published_future.wait_for(std::chrono::milliseconds{30}), std::future_status::timeout);
        EXPECT_FALSE(view.get(candidate.id).has_value());
        EXPECT_TRUE(view.for_subject(subject).empty());
    }

    writer.join();
    ASSERT_EQ(writer_published_future.wait_for(std::chrono::seconds{2}), std::future_status::ready);
    EXPECT_TRUE(writer_published_future.get());
    const auto current_view = store.read_view();
    EXPECT_EQ(current_view.for_subject(subject), (std::vector<core::HypothesisId>{candidate.id}));
}

/// Verifies repeated activation/withdrawal is idempotent and retired tags never become evidence again.
TEST(HypothesisSupport, ActivationRetryIsIdempotentAndWithdrawalIsFinal) {
    hypotheses::HypothesisStore store;
    const auto fact = make_hypothesis("NameHypothesis", "function:X/name", "PlayerUpdate");
    auto recipe = add_root_support(store, fact, "user-name-edit", "activation-user-edit");
    ASSERT_TRUE(recipe);
    const auto retry = store.activate(*recipe, core::SupportActivationId{"activation-user-edit"});
    ASSERT_TRUE(retry);
    EXPECT_FALSE(*retry);

    const auto first_withdrawal = store.withdraw(core::SupportActivationId{"activation-user-edit"});
    const auto second_withdrawal = store.withdraw(core::SupportActivationId{"activation-user-edit"});
    ASSERT_TRUE(first_withdrawal);
    ASSERT_TRUE(second_withdrawal);
    EXPECT_TRUE(*first_withdrawal);
    EXPECT_FALSE(*second_withdrawal);
    const auto replay = store.activate(*recipe, core::SupportActivationId{"activation-user-edit"});
    ASSERT_FALSE(replay);
    EXPECT_EQ(replay.error().code, core::DiagnosticCode::conflict);
    EXPECT_TRUE(store.eligible_hypotheses().empty());

    const auto fresh = store.activate(*recipe, core::SupportActivationId{"activation-user-edit-v2"});
    ASSERT_TRUE(fresh);
    EXPECT_TRUE(*fresh);
    EXPECT_EQ(store.eligible_hypotheses(), (std::vector<core::HypothesisId>{fact.id}));
}

/// Verifies a hard pin outranks a stronger heuristic score without removing the losing candidate or its support.
TEST(HypothesisResolution, HardPinWinsWithoutWithdrawingTheAlternative) {
    hypotheses::HypothesisStore store;
    const auto subject = core::SubjectRef{"function:player-update"};
    const auto pinned = make_hypothesis("FunctionHypothesis", subject.value(), "body-v1", "main");
    const auto preferred_by_score = make_hypothesis("FunctionHypothesis", subject.value(), "body-v2", "main");
    const auto pinned_support = add_root_support(store, pinned, "legacy-current", "pin-candidate-support");
    const auto score_support = add_root_support(store, preferred_by_score, "new-discovery", "score-candidate-support");
    ASSERT_TRUE(pinned_support);
    ASSERT_TRUE(score_support);

    hypotheses::ResolutionRequest request;
    request.scope = core::ScopeRef{"main"};
    request.subjects = {subject};
    request.hard_pins.emplace(subject, pinned.id);
    request.ranking_scores.emplace(preferred_by_score.id, 1000);
    const hypotheses::HypothesisResolver resolver{store};
    const auto resolution = resolver.resolve(request);
    ASSERT_TRUE(resolution);
    const auto repeated = resolver.resolve(request);
    ASSERT_TRUE(repeated);
    const ResolutionReportSpec spec{
        "RES-06-mvp",
        "Hard pin beats a higher score",
        "Selection must honor explicit intent while retaining supported competing interpretations.",
        "The pinned body is selected with its root support; the other body remains grounded.",
        "A ranking score alone cannot override the pin or withdraw the other body.",
        {{subject, pinned.id}},
        {{pinned.id, *pinned_support}},
        {},
        repeated->resolution_hypothesis.id};
    expect_resolution_report("resolution-hard-pin.md", store, request, *resolution, spec,
                             {{pinned.id, "Pinned body"}, {preferred_by_score.id, "Higher score body"}},
                             {{*pinned_support, "Pinned body support"}, {*score_support, "Higher-score body support"}});
}

/// Adds an unrelated supported partition and ranking hint after the first pass.
/// The requested result and its read-set key must remain identical because neither input can affect its choices.
TEST(HypothesisResolution, UnrelatedRankingSignalDoesNotChangeResolutionIdentity) {
    hypotheses::HypothesisStore store;
    const auto requested_subject = core::SubjectRef{"function:requested-ranking"};
    const auto selected = make_hypothesis("FunctionHypothesis", requested_subject.value(), "requested-body");
    const auto alternative = make_hypothesis("FunctionHypothesis", requested_subject.value(), "requested-alternative");
    const auto selected_support = add_root_support(store, selected, "requested-primary", "requested-primary-support");
    const auto alternative_support =
        add_root_support(store, alternative, "requested-alternative", "requested-alternative-support");
    ASSERT_TRUE(selected_support);
    ASSERT_TRUE(alternative_support);

    hypotheses::ResolutionRequest initial_request;
    initial_request.subjects = {requested_subject};
    initial_request.ranking_scores.emplace(selected.id, 4);
    const hypotheses::HypothesisResolver resolver{store};
    const auto initial = resolver.resolve(initial_request);
    ASSERT_TRUE(initial);

    const auto unrelated_subject = core::SubjectRef{"function:outside-ranking"};
    const auto unrelated = make_hypothesis("FunctionHypothesis", unrelated_subject.value(), "outside-body");
    const auto unrelated_support = add_root_support(store, unrelated, "outside-discovery", "outside-support");
    ASSERT_TRUE(unrelated_support);
    auto request_with_unrelated_score = initial_request;
    request_with_unrelated_score.ranking_scores.emplace(unrelated.id, 1000000);
    const auto current = resolver.resolve(request_with_unrelated_score);
    ASSERT_TRUE(current);
    EXPECT_EQ(current->input_fingerprint, initial->input_fingerprint);
    EXPECT_EQ(current->resolution_hypothesis.id, initial->resolution_hypothesis.id);

    const ResolutionReportSpec spec{
        "RES-06-unrelated-score",
        "Unrelated ranking does not change a requested resolution",
        "Resolution identity should depend only on requested candidate partitions and proof routes.",
        "The same requested candidate remains selected after another subject and its score are introduced.",
        "An unrelated signal must not churn the read-set fingerprint or content-derived result identity.",
        {{requested_subject, selected.id}},
        {{selected.id, *selected_support}},
        {},
        current->resolution_hypothesis.id};
    expect_resolution_report("resolution-unrelated-ranking.md", store, request_with_unrelated_score, *current, spec,
                             {{selected.id, "Requested candidate"},
                              {alternative.id, "Requested alternative"},
                              {unrelated.id, "Outside candidate"}},
                             {{*selected_support, "Requested support"},
                              {*alternative_support, "Alternative support"},
                              {*unrelated_support, "Outside support"}});
}

/// Gives a two-recipe dependency chain a budget of one and verifies the failed branch publishes no partial selection.
TEST(HypothesisResolution, RecipeSearchBudgetReturnsAnExplicitHole) {
    hypotheses::HypothesisStore store;
    const auto target_subject = core::SubjectRef{"a:function:target"};
    const auto dependency_subject = core::SubjectRef{"z:function:dependency"};
    const auto dependency = make_hypothesis("FunctionHypothesis", dependency_subject.value(), "dependency-body");
    const auto target = make_hypothesis("CallTargetHypothesis", target_subject.value(), "target-body");
    const auto dependency_support = add_root_support(store, dependency, "dependency-root", "dependency-root-tag");
    ASSERT_TRUE(dependency_support);
    ASSERT_TRUE(store.add_hypothesis(target));
    const auto target_support =
        store.add_derivation(core::DerivationRecord::create(target.id, "target-from-dependency", {dependency.id}));
    ASSERT_TRUE(target_support);
    ASSERT_TRUE(store.activate(*target_support, core::SupportActivationId{"target-support-tag"}));

    hypotheses::ResolutionRequest request;
    request.subjects = {target_subject};
    request.maximum_recipe_attempts = 1;
    const hypotheses::HypothesisResolver resolver{store};
    const auto resolution = resolver.resolve(request);
    ASSERT_TRUE(resolution);
    const ResolutionReportSpec spec{
        "RES-09-bounded-search",
        "Recipe search limit preserves an explicit unresolved result",
        "Alternative proof search must have a request-wide bound independent of proof depth.",
        "The target remains unselected and is reported as a hole when its dependency recipe exceeds the budget.",
        "The resolver cannot publish the target with an incomplete proof closure.",
        {},
        {},
        {target_subject}};
    expect_resolution_report("resolution-search-budget.md", store, request, *resolution, spec,
                             {{target.id, "Target candidate"}, {dependency.id, "Required dependency"}},
                             {{*target_support, "Target recipe"}, {*dependency_support, "Dependency root"}});

    request.maximum_recipe_attempts = 0;
    const auto invalid_request = resolver.resolve(request);
    ASSERT_FALSE(invalid_request);
    EXPECT_EQ(invalid_request.error().code, core::DiagnosticCode::invalid_argument);
}

/// Verifies an exact candidate ID from another subject cannot satisfy or redirect a hard pin.
TEST(HypothesisResolution, HardPinMustNameCandidateFromItsSubject) {
    hypotheses::HypothesisStore store;
    const auto requested_subject = core::SubjectRef{"function:requested"};
    const auto unrelated_subject = core::SubjectRef{"function:unrelated"};
    const auto unrelated_candidate =
        make_hypothesis("FunctionHypothesis", unrelated_subject.value(), "unrelated-body", "main");
    const auto unrelated_support =
        add_root_support(store, unrelated_candidate, "unrelated-discovery", "unrelated-support");
    ASSERT_TRUE(unrelated_support);

    hypotheses::ResolutionRequest request;
    request.scope = core::ScopeRef{"main"};
    request.subjects = {requested_subject};
    request.hard_pins.emplace(requested_subject, unrelated_candidate.id);
    const hypotheses::HypothesisResolver resolver{store};
    const auto resolution = resolver.resolve(request);
    ASSERT_TRUE(resolution);

    const ResolutionReportSpec spec{
        "RES-04-invalid-pin-target",
        "A hard pin must identify the pinned subject",
        "Stable IDs are exact candidate identities and must never become address or subject fallbacks.",
        "The unrelated candidate is not selected and the requested subject remains an explicit hole.",
        "The resolver cannot reinterpret a wrong-subject ID as a selection for the requested subject.",
        {},
        {},
        {requested_subject}};
    expect_resolution_report("resolution-invalid-pin-target.md", store, request, *resolution, spec,
                             {{unrelated_candidate.id, "Unrelated function"}},
                             {{*unrelated_support, "Unrelated function root"}});
}

/// Verifies recipe search selects evidence compatible with a pinned dependency and records that exact proof route.
TEST(HypothesisResolution, ChoosesARecipeCompatibleWithThePinnedDependency) {
    hypotheses::HypothesisStore store;
    const auto target_subject = core::SubjectRef{"call:caller/0x1000/target"};
    const auto parameter_subject = core::SubjectRef{"function:callee/parameter:0"};
    const auto parameter_a = make_hypothesis("ParameterHypothesis", parameter_subject.value(), "register:rcx", "main");
    const auto parameter_b = make_hypothesis("ParameterHypothesis", parameter_subject.value(), "stack:0x28", "main");
    const auto target = make_hypothesis("CallTargetHypothesis", target_subject.value(), "indirect-call", "main");
    const auto parameter_a_support = add_root_support(store, parameter_a, "abi-candidate-A", "abi-support-A");
    const auto parameter_b_support = add_root_support(store, parameter_b, "abi-candidate-B", "abi-support-B");
    ASSERT_TRUE(parameter_a_support);
    ASSERT_TRUE(parameter_b_support);
    ASSERT_TRUE(store.add_hypothesis(target));
    const auto target_from_a = store.add_derivation(
        core::DerivationRecord::create(target.id, "call-resolution-A", {parameter_a.id}, core::ScopeRef{"main"}));
    const auto target_from_b = store.add_derivation(
        core::DerivationRecord::create(target.id, "call-resolution-B", {parameter_b.id}, core::ScopeRef{"main"}));
    ASSERT_TRUE(target_from_a);
    ASSERT_TRUE(target_from_b);
    ASSERT_TRUE(store.activate(*target_from_a, core::SupportActivationId{"call-support-A"}));
    ASSERT_TRUE(store.activate(*target_from_b, core::SupportActivationId{"call-support-B"}));

    hypotheses::ResolutionRequest request;
    request.scope = core::ScopeRef{"main"};
    request.subjects = {target_subject, parameter_subject};
    request.hard_pins.emplace(parameter_subject, parameter_b.id);
    const hypotheses::HypothesisResolver resolver{store};
    const auto resolution = resolver.resolve(request);
    ASSERT_TRUE(resolution);
    const ResolutionReportSpec spec{
        "RES-02-mvp",
        "Candidate remains supported through a compatible recipe",
        "One conclusion can have several sufficient routes, but the selected route must satisfy exact dependency pins.",
        "The call target is justified through parameter B and the selected closure includes that exact parameter.",
        "The target cannot silently cite the route through incompatible parameter A.",
        {{target_subject, target.id}, {parameter_subject, parameter_b.id}},
        {{parameter_b.id, *parameter_b_support}, {target.id, *target_from_b}},
        {}};
    expect_resolution_report(
        "resolution-recipe-closure.md", store, request, *resolution, spec,
        {{parameter_a.id, "Parameter A"}, {parameter_b.id, "Pinned parameter B"}, {target.id, "Call target"}},
        {{*parameter_a_support, "parameter A root"},
         {*parameter_b_support, "parameter B root"},
         {*target_from_a, "target from A"},
         {*target_from_b, "target from B"}});
}

/// Verifies incompatible hard pins produce a local hole while independent subjects still resolve.
TEST(HypothesisResolution, ConflictingPinsLeaveAnExplicitHoleAndKeepUnrelatedSelections) {
    hypotheses::HypothesisStore store;
    const auto primary_subject = core::SubjectRef{"function:primary"};
    const auto body_subject = core::SubjectRef{"function:shared-tail"};
    const auto independent_subject = core::SubjectRef{"function:independent"};
    const auto shared_body = make_hypothesis("FunctionHypothesis", body_subject.value(), "body-tail-A", "main");
    const auto pinned_other_body = make_hypothesis("FunctionHypothesis", body_subject.value(), "body-tail-B", "main");
    const auto primary =
        make_hypothesis("FunctionHypothesis", primary_subject.value(), "body-primary", "main", {shared_body.id});
    const auto independent =
        make_hypothesis("FunctionHypothesis", independent_subject.value(), "body-independent", "main");
    ASSERT_TRUE(store.add_hypothesis(shared_body));
    ASSERT_TRUE(store.add_hypothesis(pinned_other_body));
    ASSERT_TRUE(store.add_hypothesis(primary));
    ASSERT_TRUE(store.add_hypothesis(independent));
    const auto shared_body_support = add_root_support(store, shared_body, "body-discovery-A", "shared-body-support");
    const auto pinned_body_support =
        add_root_support(store, pinned_other_body, "body-discovery-B", "pinned-body-support");
    const auto primary_support = add_root_support(store, primary, "primary-discovery", "primary-support");
    const auto independent_support =
        add_root_support(store, independent, "independent-discovery", "independent-support");
    ASSERT_TRUE(shared_body_support);
    ASSERT_TRUE(pinned_body_support);
    ASSERT_TRUE(primary_support);
    ASSERT_TRUE(independent_support);

    hypotheses::ResolutionRequest request;
    request.scope = core::ScopeRef{"main"};
    request.subjects = {primary_subject, body_subject, independent_subject};
    request.hard_pins.emplace(primary_subject, primary.id);
    request.hard_pins.emplace(body_subject, pinned_other_body.id);
    const hypotheses::HypothesisResolver resolver{store};
    const auto resolution = resolver.resolve(request);
    ASSERT_TRUE(resolution);
    const ResolutionReportSpec spec{
        "RES-04-mvp",
        "Conflicting pins leave a local hole",
        "An infeasible pinned component must not make unrelated supported project subjects unavailable.",
        "The primary function remains unresolved while the exact shared-tail pin and independent function are kept.",
        "The resolver cannot violate either hard pin or select the candidate with an unsupported proof closure.",
        {{body_subject, pinned_other_body.id}, {independent_subject, independent.id}},
        {{pinned_other_body.id, *pinned_body_support}, {independent.id, *independent_support}},
        {primary_subject}};
    expect_resolution_report("resolution-conflicting-pins.md", store, request, *resolution, spec,
                             {{shared_body.id, "Required body A"},
                              {pinned_other_body.id, "Pinned body B"},
                              {primary.id, "Primary function"},
                              {independent.id, "Independent function"}},
                             {{*shared_body_support, "body A root"},
                              {*pinned_body_support, "body B root"},
                              {*primary_support, "primary root"},
                              {*independent_support, "independent root"}});
}

/// Verifies a supported hypothesis outside the requested scope is reported as unknown rather than selected.
TEST(HypothesisResolution, ScopedEvidenceDoesNotEscapeItsDeclaredScope) {
    hypotheses::HypothesisStore store;
    const auto subject = core::SubjectRef{"function:conditional"};
    const auto debug_candidate = make_hypothesis("FunctionHypothesis", subject.value(), "debug-body", "debug");
    auto registered = store.add_hypothesis(debug_candidate);
    ASSERT_TRUE(registered);
    auto recipe = store.add_derivation(
        core::DerivationRecord::create(debug_candidate.id, "debug-discovery", {}, core::ScopeRef{"debug"}));
    ASSERT_TRUE(recipe);
    ASSERT_TRUE(store.activate(*recipe, core::SupportActivationId{"debug-discovery-activation"}));

    hypotheses::ResolutionRequest request;
    request.scope = core::ScopeRef{"main"};
    request.subjects = {subject};
    const hypotheses::HypothesisResolver resolver{store};
    const auto resolution = resolver.resolve(request);
    ASSERT_TRUE(resolution);
    const ResolutionReportSpec spec{
        "RES-08-mvp",
        "Out-of-scope support stays unknown",
        "Scope is part of semantic applicability and cannot be erased by successful support in another context.",
        "The main-scope query selects nothing and reports the debug-only candidate as a hole.",
        "Debug evidence cannot be promoted into an unconditional or main-scope function interpretation.",
        {},
        {},
        {subject}};
    expect_resolution_report("resolution-scope-hole.md", store, request, *resolution, spec,
                             {{debug_candidate.id, "Debug-only body"}}, {{*recipe, "Debug discovery"}});
}

/// Verifies priority ordering, shared result ownership, and cooperative cancellation.
TEST(RuntimeInfrastructureTest, WorkerPoolHonorsPriorityAndCancellation) {
    workers::WorkerPool pool(workers::WorkerPoolConfig{2, 8});
    const core::ProjectId project{"worker-project"};
    std::atomic_int completed{};
    auto low =
        pool.submit(project, core::contracts::WorkPriority::background, [&](core::contracts::CancellationToken token) {
            if (!token.stop_requested())
                ++completed;
            return 7;
        });
    ASSERT_TRUE(low);
    EXPECT_EQ(low->get(), 7);
    EXPECT_EQ(completed.load(), 1);
    EXPECT_EQ(pool.queued(), 0U);
}

/// Verifies a bounded-batch submitter sleeps outside the worker pool and wakes as a queue slot is released.
TEST(RuntimeInfrastructureTest, WorkerPoolCapacityWaiterWakesAfterDequeue) {
    workers::WorkerPool pool(workers::WorkerPoolConfig{1, 1});
    const core::ProjectId project{"worker-capacity-project"};
    std::promise<void> worker_started;
    std::promise<void> release_worker;
    auto release_signal = release_worker.get_future().share();
    auto active =
        pool.submit(project, core::contracts::WorkPriority::background, [&](core::contracts::CancellationToken) {
            worker_started.set_value();
            release_signal.wait();
            return 1;
        });
    ASSERT_TRUE(active);
    auto worker_started_signal = worker_started.get_future();
    const auto worker_status = worker_started_signal.wait_for(std::chrono::seconds{2});
    if (worker_status != std::future_status::ready) {
        release_worker.set_value();
        FAIL() << "Worker did not start within the bounded test deadline";
        return;
    }

    auto queued = pool.submit(project, core::contracts::WorkPriority::background,
                              [](core::contracts::CancellationToken) { return 2; });
    if (!queued) {
        release_worker.set_value();
        FAIL() << queued.error().message;
    }

    std::promise<void> waiter_finished;
    auto waiter_finished_signal = waiter_finished.get_future();
    std::optional<core::contracts::Task<int>> deferred_task;
    std::optional<core::Error> deferred_error;
    std::thread submitter([&] {
        auto deferred = pool.submit(
            project, core::contracts::WorkPriority::background, [](core::contracts::CancellationToken) { return 3; },
            telemetry::capture_context(), true);
        if (deferred)
            deferred_task.emplace(std::move(*deferred));
        else
            deferred_error.emplace(deferred.error());
        waiter_finished.set_value();
    });
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds{2};
    while (pool.waiting_for_capacity() == 0 && std::chrono::steady_clock::now() < deadline)
        std::this_thread::yield();
    const auto waiter_blocked = pool.waiting_for_capacity() == 1;

    release_worker.set_value();
    if (waiter_finished_signal.wait_for(std::chrono::seconds{2}) != std::future_status::ready)
        pool.shutdown();
    submitter.join();

    EXPECT_TRUE(waiter_blocked);
    ASSERT_FALSE(deferred_error.has_value());
    ASSERT_TRUE(deferred_task.has_value());
    EXPECT_EQ(active->get(), 1);
    EXPECT_EQ(queued->get(), 2);
    EXPECT_EQ(deferred_task->get(), 3);
}

/// Verifies non-blocking lifecycle work is accepted into the bounded deferred lane and promoted after dequeue.
TEST(RuntimeInfrastructureTest, WorkerPoolPromotesDeferredSubmissionWhenQueueCapacityOpens) {
    workers::WorkerPool pool(workers::WorkerPoolConfig{1U, 1U});
    const core::ProjectId project{"worker-deferred-project"};
    std::promise<void> worker_started;
    std::promise<void> release_worker;
    auto release_signal = release_worker.get_future().share();
    auto active = pool.submit(project, core::contracts::WorkPriority::background,
                              [&](core::contracts::CancellationToken) {
                                  worker_started.set_value();
                                  release_signal.wait();
                                  return 1;
                              });
    ASSERT_TRUE(active);
    auto started_signal = worker_started.get_future();
    if (started_signal.wait_for(std::chrono::seconds{2}) != std::future_status::ready) {
        release_worker.set_value();
        FAIL() << "Worker did not start within the bounded deferred-submission deadline";
        return;
    }

    auto queued = pool.submit(project, core::contracts::WorkPriority::background,
                              [](core::contracts::CancellationToken) { return 2; });
    if (!queued) {
        release_worker.set_value();
        FAIL() << queued.error().message;
        return;
    }
    auto deferred = pool.submit(project, core::contracts::WorkPriority::background,
                                [](core::contracts::CancellationToken) { return 3; }, telemetry::capture_context(),
                                false, true);
    if (!deferred) {
        release_worker.set_value();
        FAIL() << deferred.error().message;
        return;
    }
    EXPECT_EQ(pool.queued(), 1U);
    EXPECT_EQ(pool.deferred(), 1U);

    release_worker.set_value();
    EXPECT_EQ(active->get(), 1);
    EXPECT_EQ(queued->get(), 2);
    EXPECT_EQ(deferred->get(), 3);
    EXPECT_EQ(pool.queued(), 0U);
    EXPECT_EQ(pool.deferred(), 0U);
}

/// Verifies shutdown waits for active work, drains accepted queued tasks, and rejects work submitted after closure.
TEST(RuntimeInfrastructureTest, WorkerPoolShutdownDrainsAcceptedQueue) {
    workers::WorkerPool pool(workers::WorkerPoolConfig{1, 2});
    const core::ProjectId project{"worker-shutdown-project"};
    std::promise<void> worker_started;
    std::promise<void> release_worker;
    auto release_signal = release_worker.get_future().share();
    auto active =
        pool.submit(project, core::contracts::WorkPriority::background, [&](core::contracts::CancellationToken) {
            worker_started.set_value();
            release_signal.wait();
            return 1;
        });
    ASSERT_TRUE(active);

    auto started_signal = worker_started.get_future();
    if (started_signal.wait_for(std::chrono::seconds{2}) != std::future_status::ready) {
        release_worker.set_value();
        FAIL() << "Worker did not start within the bounded shutdown test deadline";
        return;
    }

    auto first_queued = pool.submit(project, core::contracts::WorkPriority::background,
                                    [](core::contracts::CancellationToken) { return 2; });
    auto second_queued = pool.submit(project, core::contracts::WorkPriority::background,
                                     [](core::contracts::CancellationToken) { return 3; });
    if (!first_queued || !second_queued) {
        release_worker.set_value();
        FAIL() << "The bounded queue rejected work before shutdown began";
        return;
    }

    /// Waits until shutdown rejects new work, proving the queued items remain pending when the worker is released.
    std::atomic_bool shutdown_rejected_new_work{};
    std::thread releaser([&] {
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds{2};
        while (std::chrono::steady_clock::now() < deadline) {
            const auto probe = pool.submit(project, core::contracts::WorkPriority::background,
                                           [](core::contracts::CancellationToken) { return 4; });
            if (!probe && probe.error().code == core::DiagnosticCode::project_closed) {
                shutdown_rejected_new_work.store(true);
                break;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds{1});
        }
        release_worker.set_value();
    });
    pool.shutdown();
    releaser.join();

    EXPECT_TRUE(shutdown_rejected_new_work.load());
    EXPECT_EQ(active->get(), 1);
    EXPECT_EQ(first_queued->get(), 2);
    EXPECT_EQ(second_queued->get(), 3);
    EXPECT_EQ(pool.queued(), 0U);

    auto rejected = pool.submit(project, core::contracts::WorkPriority::background,
                                [](core::contracts::CancellationToken) { return 4; });
    ASSERT_FALSE(rejected);
    EXPECT_EQ(rejected.error().code, core::DiagnosticCode::project_closed);
}

/// Verifies generated logical operation IDs are distinct from transport correlation identifiers.
TEST(RuntimeTelemetryTest, OperationIdentityIsStrongAndUniquelyGenerated) {
    static_assert(!std::is_same_v<core::OperationId, core::CorrelationId>);
    const auto first = telemetry::make_operation_id();
    const auto second = telemetry::make_operation_id();
    EXPECT_TRUE(first.value().starts_with("op_"));
    EXPECT_NE(first, second);
}

/// Verifies exporter-free runs suppress production telemetry but preserve explicit bounded test capture.
TEST(RuntimeTelemetryTest, TelemetryDisableSwitchKeepsOnlyExplicitCapture) {
    telemetry::initialize("runtime-test");
    if (!telemetry::telemetry_disabled())
        GTEST_SKIP() << "Run this focused test with RECODE_DISABLE_TELEMETRY=1.";

    EXPECT_FALSE(telemetry::enabled(telemetry::Severity::error, "telemetry"));
    {
        telemetry::Span production_span{"test.disabled.production_span"};
        EXPECT_FALSE(production_span.valid());
    }

    telemetry::DiagnosticCaptureScope diagnostics;
    telemetry::log_required(telemetry::Severity::warning, "telemetry", "captured without an exporter",
                            std::array{telemetry::Field{"recode.test.capture", true}});
    ASSERT_EQ(diagnostics.logs().size(), 1U);
    EXPECT_EQ(diagnostics.logs().front().message, "captured without an exporter");

    telemetry::SpanCaptureScope spans;
    {
        telemetry::Span captured_span{"class_recovery.test.disabled_capture", {}, telemetry::SpanKind::internal,
                                       "class_recovery"};
        ASSERT_TRUE(captured_span.valid());
        captured_span.attribute("class_recovery.test.disabled_capture_marker", std::int64_t{1});
    }
    const auto completed = spans.snapshot_spans();
    ASSERT_EQ(completed.size(), 1U);
    EXPECT_EQ(completed.front().name, "class_recovery.test.disabled_capture");
    EXPECT_TRUE(std::ranges::any_of(completed.front().attributes, [](const telemetry::Field& field) {
        return field.key == "class_recovery.test.disabled_capture_marker" &&
               std::holds_alternative<std::int64_t>(field.value) && std::get<std::int64_t>(field.value) == 1;
    }));
}

/// Verifies W3C extraction preserves the parent trace and independent operation identity.
TEST(RuntimeTelemetryTest, ExtractsW3CParentAndRejectsMalformedTraceContext) {
    const core::OperationId operation_id{"op_test_operation"};
    const auto extracted = telemetry::extract_context("00-4bf92f3577b34da6a3ce929d0e0e4736-00f067aa0ba902b7-01",
                                                      "vendor=value", operation_id);
    ASSERT_TRUE(extracted.valid());
    EXPECT_EQ(extracted.trace_id(), "4bf92f3577b34da6a3ce929d0e0e4736");
    EXPECT_EQ(extracted.operation_id(), operation_id);

    const auto invalid = telemetry::extract_context("not-a-traceparent", "", operation_id);
    EXPECT_FALSE(invalid.valid());
    EXPECT_EQ(invalid.operation_id(), operation_id);
}

/// Verifies a queued task restores both its parent trace and logical operation ID on a worker thread.
TEST(RuntimeTelemetryTest, WorkerPoolRestoresCapturedTraceAndOperationContext) {
    telemetry::initialize("runtime-test");
    const core::OperationId operation_id{"op_worker_propagation"};
    telemetry::Span parent{"test.operation", operation_id, telemetry::SpanKind::internal, "test"};
    ASSERT_TRUE(parent.valid());
    const auto parent_trace_id = parent.trace_id();
    const auto snapshot = telemetry::capture_context(operation_id);

    workers::WorkerPool pool(workers::WorkerPoolConfig{1, 2});
    auto task = pool.submit(
        core::ProjectId{"telemetry-project"}, core::contracts::WorkPriority::interactive,
        [](core::contracts::CancellationToken) {
            telemetry::Span child{"worker.context.verify"};
            return std::pair{telemetry::current_operation_id().value(), child.trace_id()};
        },
        snapshot);
    ASSERT_TRUE(task);
    const auto [worker_operation_id, worker_trace_id] = task->get();
    EXPECT_EQ(worker_operation_id, operation_id.value());
    EXPECT_EQ(worker_trace_id, parent_trace_id);
}

/// Verifies synchronized span snapshots remain safe while propagated worker spans finish concurrently.
TEST(RuntimeTelemetryTest, SpanCaptureSnapshotIncludesConcurrentWorkerCompletions) {
    telemetry::initialize("runtime-test");
    telemetry::SpanCaptureScope capture;
    const core::OperationId operation_id{"op_concurrent_span_capture"};
    telemetry::Span parent{"test.concurrent_capture.parent", operation_id, telemetry::SpanKind::internal, "test"};
    ASSERT_TRUE(parent.valid());
    const auto snapshot = telemetry::capture_context(operation_id);
    ASSERT_TRUE(snapshot.valid());

    constexpr std::size_t worker_task_count = 32U;
    workers::WorkerPool pool(workers::WorkerPoolConfig{4U, worker_task_count});
    std::vector<core::contracts::Task<std::size_t>> tasks;
    tasks.reserve(worker_task_count);
    for (std::size_t index = 0U; index < worker_task_count; ++index) {
        auto task = pool.submit(
            core::ProjectId{"telemetry-capture-project"}, core::contracts::WorkPriority::interactive,
            [index](core::contracts::CancellationToken) {
                telemetry::Span child{std::format("test.concurrent_capture.worker_{}", index)};
                return index;
            },
            snapshot);
        ASSERT_TRUE(task);
        tasks.push_back(std::move(*task));
    }

    // Concurrent snapshots exercise the same shared buffer lock as worker-side span completion.
    for (std::size_t attempt = 0U; attempt < 64U; ++attempt)
        static_cast<void>(capture.snapshot_spans());
    for (auto& task : tasks)
        static_cast<void>(task.get());

    const auto completed_spans = capture.snapshot_spans();
    const auto worker_span_count = std::ranges::count_if(completed_spans, [](const auto& span) {
        return span.name.starts_with("test.concurrent_capture.worker_");
    });
    EXPECT_EQ(worker_span_count, worker_task_count);
}

/// Keeps large but bounded Class Recovery span summaries intact in the in-memory telemetry test seam.
TEST(RuntimeTelemetryTest, SpanCaptureRetainsDetailedServiceSummaryBeyondLegacyLimit) {
    telemetry::initialize("runtime-test");
    telemetry::SpanCaptureScope capture;
    constexpr std::size_t summary_attribute_count{192U};
    {
        telemetry::Span summary{"class_recovery.test.detailed_summary", {}, telemetry::SpanKind::internal,
                                "class_recovery"};
        ASSERT_TRUE(summary.valid());
        for (std::size_t index = 0U; index < summary_attribute_count; ++index) {
            summary.attribute(std::format("class_recovery.test.summary_attribute_{}", index),
                              static_cast<std::int64_t>(index));
        }
    }

    const auto completed_spans = capture.snapshot_spans();
    const auto summary = std::ranges::find(completed_spans, "class_recovery.test.detailed_summary",
                                           &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(summary, completed_spans.end());
    ASSERT_EQ(summary->attributes.size(), summary_attribute_count);
    EXPECT_TRUE(std::ranges::any_of(summary->attributes, [](const telemetry::Field& field) {
        return field.key == "class_recovery.test.summary_attribute_191" &&
               std::holds_alternative<std::int64_t>(field.value) && std::get<std::int64_t>(field.value) == 191;
    })) << "The bounded test capture must retain the last row of a complete service-level summary.";
}

/// Verifies an explicit span-name allowlist preserves aggregate spans amid more than 4,096 unrelated spans.
TEST(RuntimeTelemetryTest, SpanCaptureAllowlistSkipsUnselectedHighVolumeSpans) {
    telemetry::initialize("runtime-test");
    constexpr std::array<std::string_view, 1U> included_names{"test.filtered_capture.summary"};
    telemetry::SpanCaptureScope capture{included_names};
    constexpr std::size_t ignored_span_count{4097U};
    for (std::size_t index = 0U; index < ignored_span_count; ++index) {
        telemetry::Span ignored{std::format("test.filtered_capture.noise_{}", index)};
        ASSERT_TRUE(ignored.valid());
    }
    {
        telemetry::Span summary{"test.filtered_capture.summary"};
        ASSERT_TRUE(summary.valid());
        summary.attribute("test.filtered_capture.marker", std::int64_t{1});
    }

    const auto captured = capture.snapshot_spans();
    ASSERT_EQ(captured.size(), 1U);
    EXPECT_EQ(captured.front().name, "test.filtered_capture.summary");
    EXPECT_EQ(capture.truncated_span_count(), 0U)
        << "Spans excluded by the explicit allowlist must not consume capacity or count as truncation.";
}

/// Verifies test-only mandatory-log and typed-event capture stay bounded and report every omitted record.
TEST(RuntimeTelemetryTest, DiagnosticCaptureBoundsRecordsAndCountsOmissions) {
    telemetry::DiagnosticCaptureScope capture;
    constexpr std::size_t maximum_captured_records{4096U};
    constexpr std::size_t attempted_records{maximum_captured_records + 17U};
    const std::span<const telemetry::Field> no_fields;

    for (std::size_t index = 0U; index < attempted_records; ++index) {
        capture.capture_log(telemetry::Severity::info, "runtime-test", "bounded capture log", no_fields);
        capture.capture_span_event("bounded.capture.event", no_fields);
    }

    EXPECT_EQ(capture.logs().size(), maximum_captured_records);
    EXPECT_EQ(capture.truncated_log_count(), attempted_records - maximum_captured_records);
    EXPECT_EQ(capture.span_events().size(), maximum_captured_records);
    EXPECT_EQ(capture.truncated_span_event_count(), attempted_records - maximum_captured_records);
}

/// Verifies nested span and captured-context teardown restores the active parent before later sibling spans start.
TEST(RuntimeTelemetryTest, NestedSpanAndContextScopesRestoreTheirParentContext) {
    telemetry::initialize("runtime-test");
    const core::OperationId operation_id{"op_nested_scope_restoration"};
    telemetry::Span parent{"test.nested_scope.parent", operation_id, telemetry::SpanKind::internal, "test"};
    ASSERT_TRUE(parent.valid());
    const auto parent_trace_id = parent.trace_id();

    {
        telemetry::Span child{"test.nested_scope.child"};
        ASSERT_TRUE(child.valid());
        EXPECT_EQ(child.trace_id(), parent_trace_id);
        EXPECT_EQ(telemetry::current_operation_id(), operation_id);
    }

    {
        const auto captured_context = telemetry::capture_context(operation_id);
        ASSERT_TRUE(captured_context.valid());
        telemetry::ContextScope restored_context{captured_context};
        telemetry::Span child{"test.nested_scope.restored_child"};
        ASSERT_TRUE(child.valid());
        EXPECT_EQ(child.trace_id(), parent_trace_id);
        EXPECT_EQ(telemetry::current_operation_id(), operation_id);
    }

    telemetry::Span sibling{"test.nested_scope.sibling"};
    ASSERT_TRUE(sibling.valid());
    EXPECT_EQ(sibling.trace_id(), parent_trace_id);
    EXPECT_EQ(telemetry::current_operation_id(), operation_id);
}

/// Verifies later instruction snapshots replace one listing row while exact retries remain idempotent through replay.
TEST(RuntimeInfrastructureTest, EventCommitAndReplayReconstructCurrentModel) {
    const auto directory = temporary_project_path("replay");
    const core::ProjectId project{"replay-project"};
    const core::CorrelationId correlation{"correlation-1"};
    auto store = event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(store);
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project);
    auto projection_store = std::make_shared<storage::SqliteProjectionStore>(directory / "projection.sqlite");
    ASSERT_TRUE(projection_store->open(project));
    auto bus = std::make_shared<event_bus::EventBus>();
    auto coordinator = projections::ProjectionCoordinator{*store, projection, projection_store, bus};

    core::Instruction instruction;
    instruction.key = core::InstructionKey{core::EntityId{"instruction-1"}, {core::AddressSpaceId{"ram"}, 0x140001000}};
    instruction.length = 1;
    instruction.mnemonic = "ret";
    instruction.assembly = "ret";
    instruction.provenance = "sleigh";
    const auto draft = core::events::listing_state_changed(project, instruction, correlation);
    const auto committed = coordinator.commit(project, std::span{&draft, 1});
    ASSERT_TRUE(committed);
    ASSERT_EQ(projection->instructions().size(), 1U);

    // Re-analysis can change decoded facts and provenance for the same entity, so both updates need distinct keys.
    auto updated_instruction = instruction;
    updated_instruction.mnemonic = "mov";
    updated_instruction.assembly = "mov rax, rbx";
    const auto updated_draft = core::events::listing_state_changed(project, updated_instruction, correlation);
    EXPECT_NE(draft.idempotency_key, updated_draft.idempotency_key);
    const auto updated_commit = coordinator.commit(project, std::span{&updated_draft, 1});
    ASSERT_TRUE(updated_commit);
    EXPECT_EQ(projection->instructions().front().mnemonic, "mov");

    updated_instruction.provenance = "legacy-analyzer";
    const core::CorrelationId analysis_correlation{"correlation-2"};
    const auto redecoded_draft = core::events::listing_state_changed(project, updated_instruction, analysis_correlation);
    EXPECT_NE(updated_draft.idempotency_key, redecoded_draft.idempotency_key);
    const auto redecoded_commit = coordinator.commit(project, std::span{&redecoded_draft, 1});
    ASSERT_TRUE(redecoded_commit);
    const auto duplicate_retry = coordinator.commit(project, std::span{&redecoded_draft, 1});
    ASSERT_TRUE(duplicate_retry);
    EXPECT_EQ(duplicate_retry->committed_revision, redecoded_commit->committed_revision);
    EXPECT_EQ(projection->instructions().front().provenance, "legacy-analyzer");

    auto reopened = event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(reopened);
    auto rebuilt = std::make_shared<projections::SoftwareModelProjection>(project);
    // Read from the first event sequence so replay includes each snapshot version in history.
    const auto stream = (*reopened)->read(project, core::Revision{1});
    ASSERT_TRUE(stream);
    ASSERT_EQ(stream->events.size(), 3U);
    ASSERT_TRUE(rebuilt->rebuild(stream->events));
    ASSERT_EQ(rebuilt->instructions().size(), 1U);
    EXPECT_EQ(rebuilt->instructions().front().mnemonic, "mov");
    EXPECT_EQ(rebuilt->instructions().front().provenance, "legacy-analyzer");
    EXPECT_EQ(rebuilt->checkpoint(), projection->checkpoint());
    std::error_code error;
    std::filesystem::remove_all(directory, error);
}

/// Confirms exact instruction snapshots retry idempotently while changed decode facts can update the same entity.
TEST(RuntimeInfrastructureTest, ListingStateChangesAllowDistinctSnapshotsForSameInstructionEntity) {
    const auto directory = temporary_project_path("listing-snapshots");
    const core::ProjectId project{"listing-snapshot-project"};
    core::Instruction instruction;
    instruction.key =
        core::InstructionKey{core::EntityId{"instruction-140001000"}, {core::AddressSpaceId{"ram"}, 0x140001000U}};
    instruction.length = 1U;
    instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0x90U}};
    instruction.mnemonic = "nop";
    instruction.assembly = "nop";
    instruction.provenance = "legacy-analyzer";

    const auto first = core::events::listing_state_changed(project, instruction, core::CorrelationId{"listing-run-one"});
    const auto identical_retry =
        core::events::listing_state_changed(project, instruction, core::CorrelationId{"listing-run-retry"});
    EXPECT_EQ(first.idempotency_key, identical_retry.idempotency_key);

    auto store = event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(store);
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project);
    auto projection_store = std::make_shared<storage::SqliteProjectionStore>(directory / "projection.sqlite");
    ASSERT_TRUE(projection_store->open(project));
    auto bus = std::make_shared<event_bus::EventBus>();
    auto coordinator = projections::ProjectionCoordinator{*store, projection, projection_store, bus};
    ASSERT_TRUE(coordinator.commit(project, std::span{&first, 1U}));

    instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0xccU}};
    instruction.mnemonic = "int3";
    instruction.assembly = "int3";
    const auto changed = core::events::listing_state_changed(project, instruction, core::CorrelationId{"listing-run-two"});
    EXPECT_NE(first.idempotency_key, changed.idempotency_key);
    ASSERT_TRUE(coordinator.commit(project, std::span{&changed, 1U}));

    const auto current_instruction = projection->instruction_at(instruction.key.address);
    ASSERT_TRUE(current_instruction);
    EXPECT_EQ(current_instruction->mnemonic, "int3");
    std::error_code error;
    std::filesystem::remove_all(directory, error);
}

/// Verifies symbol classification and provenance survive event replay, including import rows from the legacy schema.
TEST(RuntimeInfrastructureTest, SymbolEventsPreserveClassificationAcrossReplay) {
    const core::ProjectId project_id{"symbol-event-replay"};
    core::Symbol imported;
    imported.id = core::EntityId{"import-17"};
    imported.address = core::Address{core::AddressSpaceId{"ram"}, 0x14000C0D8U};
    imported.external_identity = "KERNEL32.dll!FlsGetValue";
    imported.name = "FlsGetValue";
    imported.namespace_name = "KERNEL32.dll";
    imported.kind = core::SymbolKind::external;
    imported.primary = true;
    imported.source = core::SymbolSource::import;
    imported.source_priority = 4;
    imported.supersedes_symbol_id = core::EntityId{"import-previous"};

    const auto draft = core::events::symbol_state_changed(
        project_id, imported, core::CorrelationId{"symbol-event-replay-correlation"});
    EXPECT_EQ(draft.schema_version, core::events::symbol_event_schema_version);
    const auto event = make_projection_test_envelope(draft, 1U, "symbol-import-v2");
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project_id);
    ASSERT_TRUE(projection->apply(event));
    core::Symbol typed_global;
    typed_global.id = core::EntityId{"pdb-global-array"};
    typed_global.address = core::Address{core::AddressSpaceId{"ram"}, 0x14001A000U};
    typed_global.name = "function_pointers";
    typed_global.kind = core::SymbolKind::data;
    typed_global.primary = true;
    typed_global.source = core::SymbolSource::pdb;
    typed_global.source_priority = 3;
    typed_global.data_type = core::DataTypeId{"type.pdb.node.5910"};
    const auto typed_global_draft = core::events::symbol_state_changed(
        project_id, typed_global, core::CorrelationId{"symbol-event-replay-correlation"});
    const auto typed_global_event = make_projection_test_envelope(typed_global_draft, 2U, "symbol-pdb-array-v3");
    ASSERT_TRUE(projection->apply(typed_global_event));
    const auto projected_symbols = projection->symbols();
    const auto projected = std::ranges::find_if(projected_symbols, [](const core::Symbol& symbol) {
        return symbol.id == core::EntityId{"import-17"};
    });
    ASSERT_NE(projected, projected_symbols.end());
    EXPECT_EQ(projected->address, imported.address);
    EXPECT_EQ(projected->external_identity, imported.external_identity);
    EXPECT_EQ(projected->name, imported.name);
    EXPECT_EQ(projected->namespace_name, imported.namespace_name);
    EXPECT_EQ(projected->kind, imported.kind);
    EXPECT_EQ(projected->primary, imported.primary);
    EXPECT_EQ(projected->source, imported.source);
    EXPECT_EQ(projected->source_priority, imported.source_priority);
    EXPECT_EQ(projected->supersedes_symbol_id, imported.supersedes_symbol_id);
    const auto projected_global = std::ranges::find_if(projected_symbols, [](const core::Symbol& symbol) {
        return symbol.id == core::EntityId{"pdb-global-array"};
    });
    ASSERT_NE(projected_global, projected_symbols.end());
    EXPECT_EQ(projected_global->data_type, typed_global.data_type);

    // Rebuilding from the durable envelope is the path used after project reopen, so it must keep the same contract.
    auto replayed = std::make_shared<projections::SoftwareModelProjection>(project_id);
    const std::array replay_events{event, typed_global_event};
    ASSERT_TRUE(replayed->rebuild(replay_events));
    const auto replayed_symbols = replayed->symbols();
    const auto replayed_import = std::ranges::find_if(replayed_symbols, [](const core::Symbol& symbol) {
        return symbol.id == core::EntityId{"import-17"};
    });
    ASSERT_NE(replayed_import, replayed_symbols.end());
    EXPECT_EQ(replayed_import->kind, imported.kind);
    EXPECT_EQ(replayed_import->source, imported.source);
    EXPECT_EQ(replayed_import->address, imported.address);
    EXPECT_EQ(replayed_import->external_identity, imported.external_identity);
    EXPECT_EQ(replayed_import->supersedes_symbol_id, imported.supersedes_symbol_id);
    const auto replayed_global = std::ranges::find_if(replayed_symbols, [](const core::Symbol& symbol) {
        return symbol.id == core::EntityId{"pdb-global-array"};
    });
    ASSERT_NE(replayed_global, replayed_symbols.end());
    EXPECT_EQ(replayed_global->data_type, typed_global.data_type);

    // Existing project logs use v1 payloads without classification; the stable PE import ID recovers its known role.
    core::events::EventDraft legacy_draft = draft;
    legacy_draft.aggregate_id = "import-legacy";
    legacy_draft.idempotency_key = "symbol-import-v1";
    legacy_draft.schema_version = 1U;
    legacy_draft.payload = core::events::encode_fields({{"id", "import-legacy"},
                                                        {"address", std::to_string(imported.address->offset)},
                                                        {"name", imported.name},
                                                        {"namespace", imported.namespace_name},
                                                        {"priority", std::to_string(imported.source_priority)}});
    const auto legacy_event = make_projection_test_envelope(std::move(legacy_draft), 1U, "symbol-import-v1");
    auto legacy_projection = std::make_shared<projections::SoftwareModelProjection>(project_id);
    ASSERT_TRUE(legacy_projection->apply(legacy_event));
    const auto legacy_symbols = legacy_projection->symbols();
    const auto restored_legacy_import = std::ranges::find_if(legacy_symbols, [](const core::Symbol& symbol) {
        return symbol.id == core::EntityId{"import-legacy"};
    });
    ASSERT_NE(restored_legacy_import, legacy_symbols.end());
    EXPECT_EQ(restored_legacy_import->kind, core::SymbolKind::external);
    EXPECT_EQ(restored_legacy_import->source, core::SymbolSource::import);
    EXPECT_TRUE(restored_legacy_import->primary);
    ASSERT_TRUE(restored_legacy_import->address);
    EXPECT_EQ(restored_legacy_import->address->space, core::AddressSpaceId{"ram"});
    EXPECT_EQ(restored_legacy_import->address->offset, imported.address->offset);
}

/// Verifies one captured project query keeps model rows and its hypothesis revision fixed across later commits.
TEST(RuntimeInfrastructureTest, ProjectQuerySnapshotPinsAllModelReadsToOneRevision) {
    const auto directory = temporary_project_path("project-query-snapshot");
    const core::ProjectId project{"project-query-snapshot-project"};
    const core::CorrelationId correlation{"project-query-snapshot-correlation"};
    auto store = event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(store);
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project);
    auto projection_store = std::make_shared<storage::SqliteProjectionStore>(directory / "projection.sqlite");
    ASSERT_TRUE(projection_store->open(project));
    auto bus = std::make_shared<event_bus::EventBus>();
    auto coordinator = projections::ProjectionCoordinator{*store, projection, projection_store, bus};

    core::Instruction first;
    first.key = core::InstructionKey{core::EntityId{"snapshot-instruction-1"}, {core::AddressSpaceId{"ram"}, 0x1000}};
    first.length = 1;
    first.mnemonic = "nop";
    first.assembly = "nop";
    first.provenance = "test";
    const auto first_draft = core::events::listing_state_changed(project, first, correlation);
    const auto first_commit = coordinator.commit(project, std::span{&first_draft, 1});
    ASSERT_TRUE(first_commit);

    const auto pinned = projection->pinned_snapshot();
    ASSERT_EQ(pinned->current_revision(), first_commit->committed_revision);
    EXPECT_EQ(pinned->hypothesis_query()->revision(), first_commit->committed_revision);
    ASSERT_EQ(pinned->instructions().size(), 1U);

    // The second commit changes the live projection while the captured query must retain its first row set.
    core::Instruction later;
    later.key = core::InstructionKey{core::EntityId{"snapshot-instruction-2"}, {core::AddressSpaceId{"ram"}, 0x1001}};
    later.length = 1;
    later.mnemonic = "ret";
    later.assembly = "ret";
    later.provenance = "test";
    const auto later_draft = core::events::listing_state_changed(project, later, correlation);
    const auto later_hypothesis = make_hypothesis("TestHypothesis:v1", "snapshot:later", "later");
    const auto later_hypothesis_draft = core::events::hypothesis_recorded(project, later_hypothesis, correlation);
    ASSERT_TRUE(later_hypothesis_draft);
    const std::array later_drafts{later_draft, *later_hypothesis_draft};
    const auto later_commit = coordinator.commit(project, later_drafts);
    ASSERT_TRUE(later_commit);

    EXPECT_EQ(pinned->current_revision(), first_commit->committed_revision);
    EXPECT_EQ(pinned->instructions().size(), 1U);
    EXPECT_FALSE(pinned->instruction_at(later.key.address));
    EXPECT_FALSE(pinned->hypothesis_query()->hypothesis(later_hypothesis.id));
    EXPECT_EQ(projection->current_revision(), later_commit->committed_revision);
    EXPECT_EQ(projection->instructions().size(), 2U);
    EXPECT_TRUE(projection->hypothesis_query()->hypothesis(later_hypothesis.id));
    std::error_code error;
    std::filesystem::remove_all(directory, error);
}

/// Verifies durable hypothesis events publish complete registry batches, withdraw exact support, and replay
/// identically.
TEST(HypothesisEventProjection, CommitWithdrawalReplayAndAtomicFailure) {
    const auto directory = temporary_project_path("hypothesis-event-replay");
    const core::ProjectId project{"hypothesis-replay-project"};
    const core::CorrelationId correlation{"hypothesis-replay-correlation"};
    auto store = event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(store);
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project);
    auto projection_store = std::make_shared<storage::SqliteProjectionStore>(directory / "projection.sqlite");
    ASSERT_TRUE(projection_store->open(project));
    auto bus = std::make_shared<event_bus::EventBus>();
    auto coordinator = projections::ProjectionCoordinator{*store, projection, projection_store, bus};

    const auto owner = make_hypothesis("FunctionHypothesis:v1", "function:entry:0x140001000", "body:0-0x40");
    const auto child =
        make_hypothesis("FunctionCfgHypothesis:v1", "cfg:function:entry:0x140001000", "cfg:v1", "main", {owner.id});
    const auto owner_recipe = core::DerivationRecord::create(owner.id, "discovery:entry-point", {});
    const auto child_recipe = core::DerivationRecord::create(child.id, "cfg-export:owner-build-v1", {owner.id});
    const core::SupportActivationId owner_activation{"discovery-run-1"};
    const core::SupportActivationId child_activation{"cfg-export-run-1"};
    const std::map<core::HypothesisId, std::string> hypothesis_labels{{owner.id, "Function"},
                                                                      {child.id, "Function CFG"}};
    const std::map<core::DerivationId, std::string> recipe_labels{{owner_recipe.id, "Discovery"},
                                                                  {child_recipe.id, "CFG export"}};
    std::string report = "# Event-backed hypothesis replay\n\n";
    const auto owner_event = core::events::hypothesis_recorded(project, owner, correlation);
    const auto owner_recipe_event = core::events::derivation_recorded(project, owner_recipe, correlation);
    const auto owner_activation_event =
        core::events::support_activated(project, owner_recipe.id, owner_activation, correlation);
    const auto child_event = core::events::hypothesis_recorded(project, child, correlation);
    const auto child_recipe_event = core::events::derivation_recorded(project, child_recipe, correlation);
    const auto child_activation_event =
        core::events::support_activated(project, child_recipe.id, child_activation, correlation);
    ASSERT_TRUE(owner_event);
    ASSERT_TRUE(owner_recipe_event);
    ASSERT_TRUE(owner_activation_event);
    ASSERT_TRUE(child_event);
    ASSERT_TRUE(child_recipe_event);
    ASSERT_TRUE(child_activation_event);
    const std::array<core::events::EventDraft, 6> drafts{*owner_event, *owner_recipe_event, *owner_activation_event,
                                                         *child_event, *child_recipe_event, *child_activation_event};
    const auto committed = coordinator.commit(project, drafts);
    ASSERT_TRUE(committed);

    const auto pinned_query = projection->hypothesis_query();
    ASSERT_EQ(pinned_query->revision(), committed->committed_revision);
    const auto committed_store = projection->hypothesis_store();
    report += "## After initial event batch\n\n";
    report += render_eligibility_report(*committed_store, hypothesis_labels, recipe_labels);
    {
        const auto committed_view = committed_store->read_view();
        ASSERT_TRUE(committed_view.get(owner.id));
        ASSERT_TRUE(committed_view.get(child.id));
        const auto committed_eligible_values = committed_view.eligible_hypotheses();
        const std::set<core::HypothesisId> committed_eligible{committed_eligible_values.begin(),
                                                              committed_eligible_values.end()};
        const std::set<core::HypothesisId> expected_eligible{owner.id, child.id};
        EXPECT_EQ(committed_eligible, expected_eligible);
        EXPECT_EQ(committed_view.active_activations_of(child_recipe.id),
                  (std::vector<core::SupportActivationId>{child_activation}));
    }

    const auto withdrawal = core::events::support_withdrawn(project, child_activation, correlation);
    ASSERT_TRUE(withdrawal);
    const auto withdrawn_commit = coordinator.commit(project, std::span{&*withdrawal, 1});
    ASSERT_TRUE(withdrawn_commit);
    EXPECT_EQ(pinned_query->active_activations_of(child_recipe.id),
              (std::vector<core::SupportActivationId>{child_activation}));
    const auto current_query = projection->hypothesis_query();
    EXPECT_TRUE(current_query->active_activations_of(child_recipe.id).empty());
    EXPECT_EQ(current_query->revision(), withdrawn_commit->committed_revision);
    const auto withdrawn_store = projection->hypothesis_store();
    report += "\n## After withdrawing the CFG support tag\n\n";
    report += render_eligibility_report(*withdrawn_store, hypothesis_labels, recipe_labels);
    {
        const auto withdrawn_view = withdrawn_store->read_view();
        EXPECT_EQ(withdrawn_view.eligible_hypotheses(), (std::vector<core::HypothesisId>{owner.id}));
        EXPECT_TRUE(withdrawn_view.active_activations_of(child_recipe.id).empty());
    }

    const auto revision_before_rejection = projection->checkpoint();
    const auto not_published = make_hypothesis("FunctionHypothesis:v1", "function:uncommitted", "body:uncommitted");
    const auto not_published_event = core::events::hypothesis_recorded(project, not_published, correlation);
    const auto invalid_activation =
        core::events::support_activated(project, core::DerivationId{"missing-derivation"},
                                        core::SupportActivationId{"invalid-activation"}, correlation);
    ASSERT_TRUE(not_published_event);
    ASSERT_TRUE(invalid_activation);
    // Build realistic committed envelopes to exercise projection rollback without corrupting the durable log.
    const auto make_envelope = [&](const core::events::EventDraft& draft, std::uint64_t sequence,
                                   std::string event_id) {
        return core::events::EventEnvelope{core::EventId{std::move(event_id)},
                                           sequence,
                                           draft.project,
                                           draft.aggregate_kind,
                                           draft.aggregate_id,
                                           draft.event_type,
                                           draft.schema_version,
                                           sequence,
                                           draft.correlation,
                                           draft.causation,
                                           draft.source_service,
                                           draft.idempotency_key,
                                           draft.payload.size(),
                                           core::events::checksum(draft.payload),
                                           draft.payload};
    };
    const std::array malformed_batch{
        make_envelope(*not_published_event, revision_before_rejection.value + 1U, "unpublished-hypothesis"),
        make_envelope(*invalid_activation, revision_before_rejection.value + 2U, "invalid-support-activation")};
    const auto rejected = projection->apply_batch(malformed_batch);
    ASSERT_FALSE(rejected);
    EXPECT_EQ(projection->checkpoint(), revision_before_rejection);
    const auto after_rejection_store = projection->hypothesis_store();
    report += "\n## After rejecting an invalid two-event batch\n\n";
    report += render_eligibility_report(*after_rejection_store, hypothesis_labels, recipe_labels);
    const auto after_rejection_view = after_rejection_store->read_view();
    EXPECT_FALSE(after_rejection_view.get(not_published.id));
    EXPECT_EQ(after_rejection_view.eligible_hypotheses(), (std::vector<core::HypothesisId>{owner.id}));

    auto reopened = event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(reopened);
    const auto stream = (*reopened)->read(project, core::Revision{1});
    ASSERT_TRUE(stream);
    auto rebuilt = std::make_shared<projections::SoftwareModelProjection>(project);
    ASSERT_TRUE(rebuilt->rebuild(stream->events));
    const auto replayed_store = rebuilt->hypothesis_store();
    report += "\n## After close and replay\n\n";
    report += render_eligibility_report(*replayed_store, hypothesis_labels, recipe_labels);
    const auto replayed_view = replayed_store->read_view();
    EXPECT_EQ(replayed_view.eligible_hypotheses(), (std::vector<core::HypothesisId>{owner.id}));
    EXPECT_TRUE(replayed_view.get(child.id));
    EXPECT_EQ(replayed_view.active_activations_of(child_recipe.id), (std::vector<core::SupportActivationId>{}));
    EXPECT_EQ(rebuilt->checkpoint(), withdrawn_commit->committed_revision);
    const auto report_write_error = write_hypothesis_report("hypothesis-event-replay.md", report);
    ASSERT_FALSE(report_write_error.has_value()) << *report_write_error;
    const auto expected_report = read_hypothesis_report("hypothesis-event-replay.md");
    ASSERT_TRUE(expected_report) << "The reviewed lifecycle report baseline is missing; generated report follows:\n"
                                 << report;
    if (report != *expected_report) {
        const auto [line, section] = first_hypothesis_report_difference(*expected_report, report);
        ADD_FAILURE()
            << "Hypothesis event report differs in " << section << " at line " << line
            << ". Full fixed and generated reports are available under runtime/tests/reports and the build tree.";
    }
    std::error_code error;
    std::filesystem::remove_all(directory, error);
}

/// Verifies a retried append batch replays an older idempotent proposition before newer dependent events.
TEST(HypothesisEventProjection, AppliesMixedSequenceEventsInGlobalOrder) {
    const core::ProjectId project{"hypothesis-mixed-sequence-project"};
    const core::CorrelationId correlation{"hypothesis-mixed-sequence-correlation"};
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project);

    /// Creates one committed envelope with a chosen sequence to model idempotent replay inside a later batch.
    /// @param draft Valid event draft whose immutable payload should be retained.
    /// @param sequence Durable global sequence previously assigned by the event store.
    /// @param event_id Stable envelope identity that the projection tracks for duplicate delivery.
    /// @return Envelope suitable for the projection replay API.
    const auto make_envelope = [&](const core::events::EventDraft& draft, std::uint64_t sequence,
                                   std::string event_id) {
        return core::events::EventEnvelope{core::EventId{std::move(event_id)},
                                           sequence,
                                           draft.project,
                                           draft.aggregate_kind,
                                           draft.aggregate_id,
                                           draft.event_type,
                                           draft.schema_version,
                                           sequence,
                                           draft.correlation,
                                           draft.causation,
                                           draft.source_service,
                                           draft.idempotency_key,
                                           draft.payload.size(),
                                           core::events::checksum(draft.payload),
                                           draft.payload};
    };

    const auto project_event = core::events::project_created(project, correlation);
    ASSERT_TRUE(projection->apply(make_envelope(project_event, 1U, "project-created")));

    const auto proposition = core::HypothesisRecord::create(core::HypothesisIdentity{
        "DurableFaultHypothesis.v1", core::SubjectRef{"durable:fault:subject"}, "candidate:body-A", {}, {}});
    const auto interleaved =
        core::HypothesisRecord::create(core::HypothesisIdentity{"ProjectionInterleavedHypothesis.v1",
                                                                core::SubjectRef{"projection:sequence:interleaved"},
                                                                "candidate:interleaved",
                                                                {},
                                                                {}});
    const auto recipe = core::DerivationRecord::create(proposition.id, "test:body-discovery", {});
    const auto proposition_event = core::events::hypothesis_recorded(project, proposition, correlation);
    const auto interleaved_event = core::events::hypothesis_recorded(project, interleaved, correlation);
    const auto recipe_event = core::events::derivation_recorded(project, recipe, correlation);
    ASSERT_TRUE(proposition_event) << (proposition_event ? "" : proposition_event.error().message);
    ASSERT_TRUE(interleaved_event) << (interleaved_event ? "" : interleaved_event.error().message);
    ASSERT_TRUE(recipe_event) << (recipe_event ? "" : recipe_event.error().message);

    // A retried append can return the sequence-2 proposition after a fresh sequence-3 event in draft order.
    const std::array out_of_order_batch{make_envelope(*interleaved_event, 3U, "event-3"),
                                        make_envelope(*proposition_event, 2U, "event-2"),
                                        make_envelope(*recipe_event, 4U, "event-4")};
    const auto applied = projection->apply_batch(out_of_order_batch);
    ASSERT_TRUE(applied) << applied.error().message;
    EXPECT_EQ(projection->checkpoint(), (core::Revision{4U}));

    const auto query = projection->hypothesis_query();
    EXPECT_TRUE(query->hypothesis(proposition.id));
    EXPECT_TRUE(query->hypothesis(interleaved.id));
    EXPECT_EQ(query->derivation(recipe.id), std::optional<core::DerivationRecord>{recipe});
}

/// Verifies the production pinned query traverses scoped supported relations and snapshots survive withdrawal.
TEST(HypothesisEventProjection, SameTypeQueryUsesScopedSupportAndPreservesPinnedHistory) {
    const auto directory = temporary_project_path("same-type-snapshot");
    const core::ProjectId project{"same-type-snapshot-project"};
    const core::CorrelationId correlation{"same-type-snapshot-correlation"};
    auto event_log = event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(event_log);
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project);
    auto projection_store = std::make_shared<storage::SqliteProjectionStore>(directory / "projection.sqlite");
    ASSERT_TRUE(projection_store->open(project));
    auto bus = std::make_shared<event_bus::EventBus>();
    auto coordinator = projections::ProjectionCoordinator{*event_log, projection, projection_store, bus};

    /// Gives each fixture endpoint an independent value-level type subject for scoped traversal.
    /// @param subject Stable scenario label that becomes the type occurrence identity.
    /// @return A value-level occurrence that cannot collide with a pointer or pointee claim.
    const auto occurrence = [](std::string subject) {
        return core::TypeOccurrenceRef{core::SubjectRef{std::move(subject)}, core::TypeInterpretationLevel::value};
    };
    const auto a = occurrence("type:A");
    const auto b = occurrence("type:B");
    const auto c = occurrence("type:C");
    const auto d = occurrence("type:D");
    const auto e = occurrence("type:E");
    const auto f = occurrence("type:F");
    const auto g = occurrence("type:G");
    const auto i = occurrence("type:I");
    /// Creates a symmetric test proposition while retaining optional guard and scope applicability.
    /// @param left First stable type occurrence in the equality proposition.
    /// @param right Second stable type occurrence at the same interpretation level.
    /// @param scope Applicability scope carried by the immutable relation identity.
    /// @param guard Optional exact condition-expression requirement for the relation.
    /// @param context Exact function/call context where a guarded relation can apply.
    /// @return Canonical immutable relation record or its typed validation diagnostic.
    const auto make_relation = [](const core::TypeOccurrenceRef& left, const core::TypeOccurrenceRef& right,
                                  core::ScopeRef scope, std::optional<core::ConditionExpressionId> guard = {},
                                  core::ConditionContextRef context = {}) {
        return core::create_same_type_hypothesis_record(core::SameTypeHypothesisPayload{left, right, std::move(guard),
                                                                                        core::GuardPrecision::exact,
                                                                                        std::move(context)},
                                                        std::move(scope));
    };
    const auto ab = make_relation(a, b, core::ScopeRef{"module:one"});
    const auto bc = make_relation(b, c, core::ScopeRef{"module:one"});
    const auto ad = make_relation(a, d, core::ScopeRef{"module:two"});
    const auto ae = make_relation(a, e, core::ScopeRef{"module:one"}, core::ConditionExpressionId{"guard:two"},
                                  core::ConditionContextRef{"call:two"});
    const auto af = make_relation(a, f, core::ScopeRef{"module:one"});
    const auto ag = make_relation(a, g, core::ScopeRef{"module:one"});
    const auto ai = make_relation(a, i, core::ScopeRef{"module:one"});
    ASSERT_TRUE(ab) << (ab ? "" : ab.error().message);
    ASSERT_TRUE(bc) << (bc ? "" : bc.error().message);
    ASSERT_TRUE(ad) << (ad ? "" : ad.error().message);
    ASSERT_TRUE(ae) << (ae ? "" : ae.error().message);
    ASSERT_TRUE(af) << (af ? "" : af.error().message);
    ASSERT_TRUE(ag) << (ag ? "" : ag.error().message);
    ASSERT_TRUE(ai) << (ai ? "" : ai.error().message);

    const core::SupportActivationId ab_activation{"same-type-ab-active"};
    const core::SupportActivationId bc_activation{"same-type-bc-active"};
    const core::SupportActivationId ad_activation{"same-type-ad-active"};
    const core::SupportActivationId ae_activation{"same-type-ae-active"};
    const core::SupportActivationId af_activation{"same-type-af-wrong-scope"};
    const core::SupportActivationId ai_activation{"same-type-ai-out-of-scope-premise"};
    std::vector<core::events::EventDraft> drafts;
    for (const auto& [record, recipe_scope, activation] :
         std::array{std::tuple{*ab, core::ScopeRef{"module:one"}, ab_activation},
                    std::tuple{*bc, core::ScopeRef{"module:one"}, bc_activation},
                    std::tuple{*ad, core::ScopeRef{"module:two"}, ad_activation},
                    std::tuple{*ae, core::ScopeRef{"module:one"}, ae_activation},
                    std::tuple{*af, core::ScopeRef{"module:two"}, af_activation}}) {
        const auto appended =
            append_hypothesis_support_events(project, correlation, record, recipe_scope, activation, drafts);
        ASSERT_TRUE(appended) << (appended ? "" : appended.error().message);
    }
    const auto ai_appended = append_hypothesis_support_events(project, correlation, *ai, core::ScopeRef{"module:one"},
                                                              ai_activation, drafts, {ad->id});
    ASSERT_TRUE(ai_appended) << (ai_appended ? "" : ai_appended.error().message);
    const auto unsupported_event = core::events::hypothesis_recorded(project, *ag, correlation);
    ASSERT_TRUE(unsupported_event) << (unsupported_event ? "" : unsupported_event.error().message);
    drafts.push_back(*unsupported_event);
    const auto committed = coordinator.commit(project, drafts);
    ASSERT_TRUE(committed) << (committed ? "" : committed.error().message);

    const auto pinned_query = projection->hypothesis_query();
    ASSERT_EQ(pinned_query->revision(), committed->committed_revision);
    const auto registry_wide_support = pinned_query->eligible_hypotheses();
    EXPECT_NE(std::ranges::find(registry_wide_support, af->id), registry_wide_support.end());
    EXPECT_NE(std::ranges::find(registry_wide_support, ai->id), registry_wide_support.end());
    core::SameTypeQueryOptions options;
    options.scope = core::ScopeRef{"module:one"};
    options.condition_context = core::ConditionContextRef{"call:one"};
    const auto before_withdrawal = pinned_query->related_types(a, options);
    ASSERT_TRUE(before_withdrawal) << (before_withdrawal ? "" : before_withdrawal.error().message);
    ASSERT_TRUE(before_withdrawal->complete);
    ASSERT_EQ(before_withdrawal->related.size(), 2U);
    EXPECT_EQ(before_withdrawal->related[0].target, b);
    EXPECT_EQ(before_withdrawal->related[1].target, c);
    /// Ensures no out-of-scope, wrong-context, wrongly-supported, or unsupported endpoint leaked into the query.
    /// @param row Reachable relation row being compared with the excluded fixture endpoints.
    const auto excluded_endpoint_reached = [&](const auto& row) {
        return row.target == d || row.target == e || row.target == f || row.target == g || row.target == i;
    };
    EXPECT_FALSE(std::ranges::any_of(before_withdrawal->related, excluded_endpoint_reached));
    const auto c_before_withdrawal =
        std::ranges::find(before_withdrawal->related, c, &core::SameTypeReachability::target);
    ASSERT_NE(c_before_withdrawal, before_withdrawal->related.end());
    ASSERT_EQ(c_before_withdrawal->routes.size(), 1U);
    EXPECT_EQ(c_before_withdrawal->routes.front().relation_ids, (std::vector<core::HypothesisId>{ab->id, bc->id}));

    const auto withdrawal = core::events::support_withdrawn(project, bc_activation, correlation);
    ASSERT_TRUE(withdrawal) << (withdrawal ? "" : withdrawal.error().message);
    const auto withdrawn_commit = coordinator.commit(project, std::span{&*withdrawal, 1});
    ASSERT_TRUE(withdrawn_commit) << (withdrawn_commit ? "" : withdrawn_commit.error().message);
    const auto after_withdrawal = projection->hypothesis_query();
    ASSERT_EQ(after_withdrawal->revision(), withdrawn_commit->committed_revision);
    const auto current_result = after_withdrawal->related_types(a, options);
    ASSERT_TRUE(current_result) << (current_result ? "" : current_result.error().message);
    ASSERT_TRUE(current_result->complete);
    ASSERT_EQ(current_result->related.size(), 1U);
    EXPECT_EQ(current_result->related.front().target, b);
    const auto historical_result = pinned_query->related_types(a, options);
    ASSERT_TRUE(historical_result) << (historical_result ? "" : historical_result.error().message);
    EXPECT_EQ(*historical_result, *before_withdrawal);

    const auto replay_source = event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(replay_source);
    const auto stream = (*replay_source)->read(project, core::Revision{1});
    ASSERT_TRUE(stream) << (stream ? "" : stream.error().message);
    auto replayed_projection = std::make_shared<projections::SoftwareModelProjection>(project);
    const auto replayed = replayed_projection->rebuild(stream->events);
    ASSERT_TRUE(replayed) << (replayed ? "" : replayed.error().message);
    const auto replayed_query = replayed_projection->hypothesis_query();
    EXPECT_EQ(replayed_query->revision(), withdrawn_commit->committed_revision);
    const auto replayed_result = replayed_query->related_types(a, options);
    ASSERT_TRUE(replayed_result) << (replayed_result ? "" : replayed_result.error().message);
    EXPECT_EQ(*replayed_result, *current_result);

    const std::map<core::HypothesisId, std::string> relation_labels{{ab->id, "A=B"}, {bc->id, "B=C"}, {ad->id, "A=D"},
                                                                    {ae->id, "A=E"}, {af->id, "A=F"}, {ai->id, "A=I"}};
    std::string report{"# Runtime SameType pinned support query\n\n"};
    report += render_same_type_query_section("Before withdrawal", *before_withdrawal, relation_labels);
    report +=
        render_same_type_query_section("Current snapshot after withdrawing B=C", *current_result, relation_labels);
    report += render_same_type_query_section("Previously pinned snapshot after withdrawal", *historical_result,
                                             relation_labels);
    report += render_same_type_query_section("Replayed current snapshot", *replayed_result, relation_labels);
    report += "The initial query excludes D by relation scope, E by condition context, F by support-recipe scope, "
              "G because no active support exists, and I because an AND-premise is supported only in another scope.\n";
    const auto report_write_error = write_hypothesis_report("same-type-runtime-snapshot.md", report);
    ASSERT_FALSE(report_write_error.has_value()) << *report_write_error;
    const auto expected_report = read_hypothesis_report("same-type-runtime-snapshot.md");
    ASSERT_TRUE(expected_report)
        << "The reviewed runtime SameType report baseline is missing; generated report follows:\n"
        << report;
    if (report != *expected_report) {
        const auto [line, section] = first_hypothesis_report_difference(*expected_report, report);
        ADD_FAILURE() << "Runtime SameType report differs in " << section << " at line " << line
                      << ". Full fixed and generated reports are available under runtime/tests/reports and the build "
                         "tree.";
    }
    std::error_code error;
    std::filesystem::remove_all(directory, error);
}

/// Verifies prepared statements check parameter binding, report execution errors, and finalize on every path.
TEST(RuntimeInfrastructureTest, SqliteStatementChecksBindingSteppingAndFinalization) {
    const auto directory = temporary_project_path("sqlite-statement");
    const auto opened = storage::SqliteConnection::open(directory / "statement.sqlite");
    ASSERT_TRUE(opened);

    ASSERT_TRUE((*opened)->execute("CREATE TABLE values_under_test(value TEXT NOT NULL CHECK(length(value) >= 0));"));
    const std::array<std::string, 1> empty_value{""};
    ASSERT_TRUE((*opened)->execute("INSERT INTO values_under_test(value) VALUES(?);", empty_value));
    const auto empty_length = (*opened)->scalar_u64("SELECT length(value) FROM values_under_test;");
    ASSERT_TRUE(empty_length);
    EXPECT_EQ(*empty_length, 0U);

    const std::array<std::string, 1> unexpected_value{"extra"};
    const auto bind_failure = (*opened)->execute("SELECT 1;", unexpected_value);
    ASSERT_FALSE(bind_failure);
    EXPECT_FALSE(bind_failure.error().message.empty());

    ASSERT_TRUE((*opened)->execute("CREATE TABLE constrained_values(value INTEGER CHECK(value > 0));"));
    const std::array<std::string, 1> rejected_value{"-1"};
    const auto step_failure = (*opened)->execute("INSERT INTO constrained_values(value) VALUES(?);", rejected_value);
    ASSERT_FALSE(step_failure);
    EXPECT_NE(step_failure.error().message.find("CHECK constraint failed"), std::string::npos);

    const auto missing_row = (*opened)->scalar_u64("SELECT value FROM constrained_values;");
    ASSERT_FALSE(missing_row);
    EXPECT_NE(missing_row.error().message.find("returned no row"), std::string::npos);
}

/// Verifies that an incomplete trailing frame is discarded while a complete history record survives recovery.
TEST(RuntimeInfrastructureTest, EventLogRecoversIncompleteTail) {
    const auto directory = temporary_project_path("tail-recovery");
    const core::ProjectId project{"tail-project"};
    auto store = event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(store);
    const auto correlation = core::CorrelationId{"tail-correlation"};
    const auto draft = core::events::project_created(project, correlation);
    ASSERT_TRUE((*store)->append(project, std::span{&draft, 1}));
    (*store)->close();
    {
        std::ofstream tail(directory / "events.log", std::ios::binary | std::ios::app);
        tail.write("partial", 7);
    }
    auto recovered = event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(recovered);
    const auto stream = (*recovered)->read(project, core::Revision{1});
    ASSERT_TRUE(stream);
    EXPECT_EQ(stream->events.size(), 1U);
    std::error_code error;
    std::filesystem::remove_all(directory, error);
}

/// Verifies a global-sequence tail read skips older records while retaining only the requested project's suffix.
TEST(RuntimeInfrastructureTest, EventLogTailReadReturnsOnlyTheRequestedProjectSuffix) {
    const auto directory = temporary_project_path("tail-sequence-read");
    const auto path = directory / "events.log";
    const core::ProjectId target{"tail-target-project"};
    const core::ProjectId unrelated{"tail-unrelated-project"};
    const core::CorrelationId correlation{"tail-sequence-correlation"};
    auto opened = event_store::AppendOnlyLog::open(path);
    ASSERT_TRUE(opened);

    // Interleave project appends to exercise global ordering instead of only a project's local revision history.
    const auto append_one = [&](const core::ProjectId& project, std::string aggregate_id, std::string idempotency_key) {
        const core::events::EventDraft draft{project, std::string{"test"}, std::move(aggregate_id),
                                             std::string{"TestStateChanged"}, 1U, correlation, std::nullopt,
                                             std::string{"runtime-test"}, std::move(idempotency_key),
                                             std::string{"value=tail;"}};
        auto committed = (*opened)->append(project, std::span{&draft, 1U});
        EXPECT_TRUE(committed);
        return committed;
    };

    ASSERT_TRUE(append_one(unrelated, "unrelated-first", "unrelated-first-key"));
    const auto target_first = append_one(target, "target-first", "target-first-key");
    ASSERT_TRUE(target_first);
    ASSERT_TRUE(append_one(unrelated, "unrelated-middle", "unrelated-middle-key"));
    const auto target_last = append_one(target, "target-last", "target-last-key");
    ASSERT_TRUE(target_last);

    const auto target_first_sequence = target_first->batch.events.front().global_sequence;
    const auto target_last_sequence = target_last->batch.events.front().global_sequence;
    const auto full_target_stream = (*opened)->read(target, core::Revision{target_first_sequence});
    ASSERT_TRUE(full_target_stream);
    ASSERT_EQ(full_target_stream->events.size(), 2U);
    EXPECT_EQ(full_target_stream->events.back().aggregate_id, "target-last");

    const auto suffix = (*opened)->read(target, core::Revision{target_last_sequence});
    ASSERT_TRUE(suffix);
    ASSERT_EQ(suffix->events.size(), 1U);
    EXPECT_EQ(suffix->events.front().aggregate_id, "target-last");
    EXPECT_EQ(suffix->events.front().global_sequence, target_last_sequence);

    (*opened)->close();
    std::error_code error;
    std::filesystem::remove_all(directory, error);
}

/// Verifies a torn event-batch frame recovers as none of its members and reused idempotency keys reject new content.
TEST(RuntimeInfrastructureTest, EventLogTreatsCommitBatchAsOneRecoveryFrame) {
    const auto directory = temporary_project_path("atomic-batch-recovery");
    const auto path = directory / "events.log";
    const core::ProjectId project{"atomic-batch-project"};
    const core::CorrelationId correlation{"atomic-batch-correlation"};
    auto store = event_store::AppendOnlyLog::open(path);
    ASSERT_TRUE(store);

    const core::events::EventDraft baseline{project,      "test", "baseline",     "TestStateChanged", 1, correlation,
                                            std::nullopt, "test", "baseline-key", "value=baseline;"};
    const auto baseline_commit = (*store)->append(project, std::span{&baseline, 1});
    ASSERT_TRUE(baseline_commit);
    const auto prefix_size = std::filesystem::file_size(path);
    const std::array batch{core::events::EventDraft{project, "test", "first", "TestStateChanged", 1, correlation,
                                                    std::nullopt, "test", "first-key", "value=first;"},
                           core::events::EventDraft{project, "test", "second", "TestStateChanged", 1, correlation,
                                                    std::nullopt, "test", "second-key", "value=second;"}};
    const auto batch_commit = (*store)->append(project, batch);
    ASSERT_TRUE(batch_commit);
    ASSERT_EQ(batch_commit->batch.events.size(), 2U);
    EXPECT_LT(prefix_size, std::filesystem::file_size(path));
    (*store)->close();

    std::ifstream committed_file(path, std::ios::binary);
    ASSERT_TRUE(committed_file);
    const std::vector<char> committed_bytes{std::istreambuf_iterator<char>{committed_file},
                                            std::istreambuf_iterator<char>{}};
    ASSERT_GT(committed_bytes.size(), prefix_size + 1U);

    // Every byte cut inside the final physical frame models one write boundary, including the checksum and batch tail.
    for (std::size_t cut = prefix_size + 1U; cut < committed_bytes.size(); ++cut) {
        SCOPED_TRACE("truncated event frame at byte " + std::to_string(cut));
        std::ofstream torn_file(path, std::ios::binary | std::ios::trunc);
        ASSERT_TRUE(torn_file);
        torn_file.write(committed_bytes.data(), static_cast<std::streamsize>(cut));
        torn_file.close();
        ASSERT_TRUE(torn_file);

        auto recovered_prefix = event_store::AppendOnlyLog::open(path);
        ASSERT_TRUE(recovered_prefix);
        const auto prefix_stream = (*recovered_prefix)->read(project, core::Revision{1});
        ASSERT_TRUE(prefix_stream);
        ASSERT_EQ(prefix_stream->events.size(), 1U);
        EXPECT_EQ(prefix_stream->events.front().aggregate_id, "baseline");
        const auto prefix_revision = (*recovered_prefix)->last_revision(project);
        ASSERT_TRUE(prefix_revision);
        EXPECT_EQ(prefix_revision->value, 1U);
        EXPECT_EQ(std::filesystem::file_size(path), prefix_size);
        (*recovered_prefix)->close();
    }

    auto recovered = event_store::AppendOnlyLog::open(path);
    ASSERT_TRUE(recovered);
    const auto stream = (*recovered)->read(project, core::Revision{1});
    ASSERT_TRUE(stream);
    ASSERT_EQ(stream->events.size(), 1U);
    EXPECT_EQ(stream->events.front().aggregate_id, "baseline");
    const auto revision = (*recovered)->last_revision(project);
    ASSERT_TRUE(revision);
    EXPECT_EQ(revision->value, 1U);

    const core::events::EventDraft reused_key{project,      "test", "baseline",     "TestStateChanged", 1, correlation,
                                              std::nullopt, "test", "baseline-key", "value=changed;"};
    const auto collision = (*recovered)->append(project, std::span{&reused_key, 1});
    ASSERT_FALSE(collision);
    EXPECT_EQ(collision.error().code, core::DiagnosticCode::conflict);
    const auto unchanged_revision = (*recovered)->last_revision(project);
    ASSERT_TRUE(unchanged_revision);
    EXPECT_EQ(unchanged_revision->value, 1U);

    const auto frame_bytes = committed_bytes.size() - prefix_size;
    const auto incomplete_prefix_count = frame_bytes - 1U;
    std::string report = "# HIST-03: exhaustive torn batch-frame prefixes\n\n";
    report += "## Scenario and contract\n\n";
    report += "A two-event logical commit is encoded as one checksummed physical frame. Every proper non-empty byte "
              "prefix of that frame must recover as none of the batch while preserving the previously committed "
              "history.\n\n";
    report += "## Inputs\n\n";
    report += "- Project: `atomic-batch-project`.\n";
    report += "- Baseline event: `" + baseline_commit->batch.events.front().event_id.value() + "` at revision 1.\n";
    report += "- Appended batch: `" + batch_commit->batch.events[0].event_id.value() + "`, `" +
              batch_commit->batch.events[1].event_id.value() + "` at revisions 2 and 3.\n";
    report += "- Physical frame bytes: " + std::to_string(frame_bytes) + "; fixed header bytes: 24.\n";
    report += "- Tested relative truncation prefixes: 1.." + std::to_string(incomplete_prefix_count) + " (" +
              std::to_string(incomplete_prefix_count) + " recovery attempts).\n\n";
    report += "## Snapshot ledger\n\n";
    report += "| Step | History before | Reopened revision | Reopened events | Recovered log bytes |\n";
    report += "|---|---:|---:|---:|---:|\n";
    report += "| Baseline commit | 0 | 1 | 1 | " + std::to_string(prefix_size) + " |\n";
    report += "| Complete batch commit | 1 | 3 | 3 | " + std::to_string(committed_bytes.size()) + " |\n";
    report += "| Each incomplete frame prefix | 1 | 1 | 1 | " + std::to_string(prefix_size) + " |\n\n";
    report += "## Invariant and oracle results\n\n";
    report += "- **PASS**: all " + std::to_string(incomplete_prefix_count) +
              " incomplete byte prefixes recover exactly the original baseline event and revision.\n";
    report +=
        "- **PASS**: every recovery truncates the partial physical frame to the baseline boundary; no batch member "
        "is exposed.\n";
    report += "- **PASS**: after recovery, reusing the baseline idempotency key with different content returns a "
              "conflict and leaves revision 1 unchanged.\n";

    const auto report_write_error = write_hypothesis_report("event-log-prefix-matrix.md", report);
    ASSERT_FALSE(report_write_error) << report_write_error.value_or("");
    const auto expected_report = read_hypothesis_report("event-log-prefix-matrix.md");
    ASSERT_TRUE(expected_report) << "Missing fixed report runtime/tests/reports/event-log-prefix-matrix.md";
    if (*expected_report != report) {
        const auto [line, section] = first_hypothesis_report_difference(*expected_report, report);
        ADD_FAILURE() << "HIST-03 generated report differs at line " << line << " in section " << section;
    }
    std::error_code cleanup_error;
    std::filesystem::remove_all(directory, cleanup_error);
}

/// Verifies event-log failures at the header, payload, and pre-flush boundaries roll back and replay the same IDs.
TEST(RuntimeInfrastructureTest, EventLogWriteFaultsRollbackAndRetryTheSameBatch) {
    const std::array fault_points{
        std::pair{event_store::EventLogAppendFaultPoint::after_frame_header, std::string_view{"after_frame_header"}},
        std::pair{event_store::EventLogAppendFaultPoint::after_batch_payload_prefix,
                  std::string_view{"after_batch_payload_prefix"}},
        std::pair{event_store::EventLogAppendFaultPoint::before_commit_flush, std::string_view{"before_commit_flush"}},
    };
    const core::ProjectId project{"append-fault-project"};
    const core::CorrelationId correlation{"append-fault-correlation"};
    const core::events::EventDraft baseline{project,      "test", "baseline",     "TestStateChanged", 1, correlation,
                                            std::nullopt, "test", "baseline-key", "value=baseline;"};
    const std::array batch{
        core::events::EventDraft{project, "test", "first", "TestStateChanged", 1, correlation, std::nullopt, "test",
                                 "first-key", "value=first;"},
        core::events::EventDraft{project, "test", "second", "TestStateChanged", 1, correlation, std::nullopt, "test",
                                 "second-key", "value=second;"},
    };
    std::string report = "# HIST-02: append failure rollback and retry\n\n";
    report += "## Scenario and contract\n\n";
    report += "A failed append before the durable flush must leave the existing history and read head unchanged. "
              "Retrying the same immutable batch must commit it once with the event identities that the failed "
              "attempt staged.\n\n";
    report += "## Inputs\n\n";
    report += "- Baseline event: `baseline-key` at revision 1.\n";
    report += "- Logical append: `first-key` and `second-key` in one two-event frame.\n";
    report += "- Faults: one injected I/O failure at each named event-log append boundary.\n\n";
    report += "## Snapshot ledger\n\n";
    report += "| Fault point | Observed write stages | Failed append state | Retry state | Retained event IDs |\n";
    report += "|---|---|---|---|---|\n";

    // A separate physical log per fault point keeps each rollback outcome comparable to the same baseline.
    for (const auto& [fault_point, fault_name] : fault_points) {
        SCOPED_TRACE(fault_name);
        const auto directory = temporary_project_path("append-fault-" + std::string{fault_name});
        const auto path = directory / "events.log";
        auto baseline_store = event_store::AppendOnlyLog::open(path);
        ASSERT_TRUE(baseline_store);
        const auto baseline_commit = (*baseline_store)->append(project, std::span{&baseline, 1});
        ASSERT_TRUE(baseline_commit);
        const auto baseline_bytes = std::filesystem::file_size(path);
        (*baseline_store)->close();

        bool failure_armed = true;
        std::vector<event_store::EventLogAppendFaultPoint> observed_stages;
        event_store::EventLogAppendFaultInjector fault_injector = [&](event_store::EventLogAppendFaultPoint point) {
            observed_stages.push_back(point);
            if (failure_armed && point == fault_point) {
                failure_armed = false;
                return true;
            }
            return false;
        };
        auto faulted_store = event_store::AppendOnlyLog::open(path, std::move(fault_injector));
        ASSERT_TRUE(faulted_store);
        const auto failed_append = (*faulted_store)->append(project, batch);
        ASSERT_FALSE(failed_append);
        EXPECT_EQ(failed_append.error().code, core::DiagnosticCode::io_failure);
        EXPECT_FALSE(failure_armed);
        const auto failed_attempt_stages = observed_stages;
        std::vector<event_store::EventLogAppendFaultPoint> expected_failed_stages;
        for (const auto& [expected_point, _] : fault_points) {
            expected_failed_stages.push_back(expected_point);
            if (expected_point == fault_point)
                break;
        }
        EXPECT_EQ(failed_attempt_stages, expected_failed_stages);

        const auto before_retry = (*faulted_store)->last_revision(project);
        ASSERT_TRUE(before_retry);
        EXPECT_EQ(before_retry->value, 1U);
        const auto visible_before_retry = (*faulted_store)->read(project, core::Revision{1});
        ASSERT_TRUE(visible_before_retry);
        ASSERT_EQ(visible_before_retry->events.size(), 1U);
        EXPECT_EQ(std::filesystem::file_size(path), baseline_bytes);

        // Disarm only one fault so this exact retry proves rollback did not consume identities or idempotency keys.
        const auto retry = (*faulted_store)->append(project, batch);
        ASSERT_TRUE(retry);
        ASSERT_EQ(retry->batch.events.size(), 2U);
        EXPECT_EQ(retry->committed_revision.value, 3U);
        EXPECT_EQ(retry->batch.events[0].event_id.value(), "event-2");
        EXPECT_EQ(retry->batch.events[1].event_id.value(), "event-3");

        const auto committed_bytes = std::filesystem::file_size(path);
        const auto duplicate_retry = (*faulted_store)->append(project, batch);
        ASSERT_TRUE(duplicate_retry);
        ASSERT_EQ(duplicate_retry->batch.events.size(), 2U);
        EXPECT_EQ(duplicate_retry->batch.events[0].event_id, retry->batch.events[0].event_id);
        EXPECT_EQ(duplicate_retry->batch.events[1].event_id, retry->batch.events[1].event_id);
        EXPECT_EQ(std::filesystem::file_size(path), committed_bytes);
        (*faulted_store)->close();

        auto reopened = event_store::AppendOnlyLog::open(path);
        ASSERT_TRUE(reopened);
        const auto durable_stream = (*reopened)->read(project, core::Revision{1});
        ASSERT_TRUE(durable_stream);
        ASSERT_EQ(durable_stream->events.size(), 3U);
        EXPECT_EQ(durable_stream->events[1].event_id, retry->batch.events[0].event_id);
        EXPECT_EQ(durable_stream->events[2].event_id, retry->batch.events[1].event_id);
        const auto durable_revision = (*reopened)->last_revision(project);
        ASSERT_TRUE(durable_revision);
        EXPECT_EQ(durable_revision->value, 3U);
        (*reopened)->close();

        std::string observed_text;
        for (const auto observed_point : failed_attempt_stages) {
            const auto found = std::ranges::find_if(
                fault_points, [observed_point](const auto& candidate) { return candidate.first == observed_point; });
            ASSERT_NE(found, fault_points.end());
            if (!observed_text.empty())
                observed_text += ", ";
            observed_text += found->second;
        }
        report += "| `" + std::string{fault_name} + "` | `" + observed_text + "` | revision 1 / 1 event / " +
                  std::to_string(baseline_bytes) + " bytes | revision 3 / 3 events | `event-2`, `event-3` |\n";
        std::error_code cleanup_error;
        std::filesystem::remove_all(directory, cleanup_error);
        ASSERT_FALSE(cleanup_error);
    }

    report += "\n## Invariant and oracle results\n\n";
    report += "- **PASS**: every failed attempt returns `io_failure` while preserving the full revision-1 baseline.\n";
    report += "- **PASS**: retry with identical idempotency keys commits exactly events 2 and 3; a further duplicate "
              "retry returns the same IDs without growing the log.\n";
    report += "- **PASS**: reopening each log yields the same three-event history as the successful retry outcome.\n";

    const auto report_write_error = write_hypothesis_report("append-fault-retry-matrix.md", report);
    ASSERT_FALSE(report_write_error) << report_write_error.value_or("");
    const auto expected_report = read_hypothesis_report("append-fault-retry-matrix.md");
    ASSERT_TRUE(expected_report) << "Missing fixed report runtime/tests/reports/append-fault-retry-matrix.md";
    if (*expected_report != report) {
        const auto [line, section] = first_hypothesis_report_difference(*expected_report, report);
        ADD_FAILURE() << "HIST-02 generated report differs at line " << line << " in section " << section;
    }
}

#ifdef _WIN32
/// Crashes a real child process at partial and post-flush boundaries and proves recovery accepts only whole batches.
TEST(RuntimeInfrastructureTest, EventLogProcessCrashRecoversTornBatchAndRetriesTheSameCommand) {
    const auto directory = temporary_project_path(
        "process-crash-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    const auto path = directory / "events.log";
    const auto baseline = event_log_crash_baseline();
    const auto batch = event_log_crash_batch();
    const auto project = baseline.project;
    auto baseline_store = event_store::AppendOnlyLog::open(path);
    ASSERT_TRUE(baseline_store);
    const auto baseline_commit = (*baseline_store)->append(project, std::span{&baseline, 1});
    ASSERT_TRUE(baseline_commit);
    const auto baseline_size = std::filesystem::file_size(path);
    (*baseline_store)->close();

    const auto executable = current_test_executable_path();
    ASSERT_TRUE(executable) << "Unable to resolve the runtime test executable; Win32 error " << executable.error();
    struct CrashObservation final {
        /// Named event-log append boundary reached immediately before the child process terminated.
        std::string fault_point;
        /// Number of bytes from the appended frame that reached the OS file handle before termination.
        std::uintmax_t frame_tail_bytes{};
        /// Event-log revision recovered after the child process terminated.
        std::uint64_t recovered_revision{};
        /// Number of events visible in the recovered event stream.
        std::size_t visible_event_count{};
        /// Recovery classification distinguishes discarded partial bytes from an accepted complete frame.
        std::string recovery_result;
    };
    std::vector<CrashObservation> observations;
    const std::array fault_cases{
        std::pair{std::string_view{"crash-after-frame-header"}, std::string_view{"after_frame_header"}},
        std::pair{std::string_view{"crash-after-batch-payload-prefix"}, std::string_view{"after_batch_payload_prefix"}},
        std::pair{std::string_view{"crash-after-commit-flush"}, std::string_view{"after_commit_flush"}},
    };

    // Partial frames must be truncated, while a flushed full frame must replay as the complete batch even though no
    // append acknowledgement reached the parent.
    for (const auto& [marker_name, fault_name] : fault_cases) {
        SCOPED_TRACE(fault_name);
        const auto marker_path = directory / marker_name;
        {
            std::ofstream marker(marker_path, std::ios::binary);
            ASSERT_TRUE(marker) << "Unable to create the named child fault-point marker.";
        }
        const auto child = run_persistence_crash_child(*executable, directory);
        ASSERT_TRUE(child.launched) << "CreateProcessW failed with Win32 error " << child.win32_error;
        ASSERT_FALSE(child.timed_out) << "Child process exceeded its 15-second bound.";
        ASSERT_EQ(child.win32_error, 0U) << "Unable to read the child exit code; Win32 error " << child.win32_error;
        ASSERT_EQ(child.exit_code, 86U) << "The child did not terminate at the requested append boundary.";
        std::error_code marker_error;
        EXPECT_TRUE(std::filesystem::remove(marker_path, marker_error));
        EXPECT_FALSE(marker_error);

        const auto size_before_recovery = std::filesystem::file_size(path);
        ASSERT_GT(size_before_recovery, baseline_size);
        const auto tail_bytes = size_before_recovery - baseline_size;
        if (fault_name == "after_frame_header")
            EXPECT_EQ(tail_bytes, 24U);
        else if (fault_name == "after_batch_payload_prefix")
            EXPECT_GT(tail_bytes, 24U);
        else
            EXPECT_GT(tail_bytes, 24U);

        auto recovered = event_store::AppendOnlyLog::open(path);
        ASSERT_TRUE(recovered) << "A process-terminated final frame should recover as the old history or whole batch.";
        const auto revision = (*recovered)->last_revision(project);
        ASSERT_TRUE(revision);
        const bool complete_frame_flushed = fault_name == "after_commit_flush";
        const auto expected_revision = complete_frame_flushed ? 3U : 1U;
        EXPECT_EQ(revision->value, expected_revision);
        const auto visible = (*recovered)->read(project, core::Revision{1});
        ASSERT_TRUE(visible);
        EXPECT_EQ(visible->events.size(), complete_frame_flushed ? 3U : 1U);
        EXPECT_EQ(visible->events.front().event_id, baseline_commit->batch.events.front().event_id);
        const auto expected_size_after_recovery = complete_frame_flushed ? size_before_recovery : baseline_size;
        EXPECT_EQ(std::filesystem::file_size(path), expected_size_after_recovery);
        if (complete_frame_flushed) {
            ASSERT_EQ(visible->events.size(), 3U);
            EXPECT_EQ(visible->events[1].event_id.value(), "event-2");
            EXPECT_EQ(visible->events[2].event_id.value(), "event-3");
        }
        (*recovered)->close();
        observations.push_back(
            CrashObservation{std::string{fault_name}, tail_bytes, expected_revision, complete_frame_flushed ? 3U : 1U,
                             complete_frame_flushed ? "complete frame accepted" : "partial frame truncated"});
    }

    auto retry_store = event_store::AppendOnlyLog::open(path);
    ASSERT_TRUE(retry_store);
    const auto retry = (*retry_store)->append(project, batch);
    ASSERT_TRUE(retry);
    ASSERT_EQ(retry->batch.events.size(), 2U);
    EXPECT_EQ(retry->committed_revision.value, 3U);
    EXPECT_EQ(retry->batch.events[0].event_id.value(), "event-2");
    EXPECT_EQ(retry->batch.events[1].event_id.value(), "event-3");
    const auto committed_size = std::filesystem::file_size(path);
    const auto duplicate_retry = (*retry_store)->append(project, batch);
    ASSERT_TRUE(duplicate_retry);
    ASSERT_EQ(duplicate_retry->batch.events.size(), 2U);
    EXPECT_EQ(duplicate_retry->batch.events[0].event_id, retry->batch.events[0].event_id);
    EXPECT_EQ(duplicate_retry->batch.events[1].event_id, retry->batch.events[1].event_id);
    EXPECT_EQ(std::filesystem::file_size(path), committed_size);
    (*retry_store)->close();

    auto reopened = event_store::AppendOnlyLog::open(path);
    ASSERT_TRUE(reopened);
    const auto final_stream = (*reopened)->read(project, core::Revision{1});
    ASSERT_TRUE(final_stream);
    ASSERT_EQ(final_stream->events.size(), 3U);
    EXPECT_EQ(final_stream->events[0].event_id, baseline_commit->batch.events.front().event_id);
    EXPECT_EQ(final_stream->events[1].event_id, retry->batch.events[0].event_id);
    EXPECT_EQ(final_stream->events[2].event_id, retry->batch.events[1].event_id);
    const auto final_revision = (*reopened)->last_revision(project);
    ASSERT_TRUE(final_revision);
    EXPECT_EQ(final_revision->value, 3U);
    (*reopened)->close();

    std::string report = "# HIST-02: event-log recovery after child-process termination\n\n";
    report += "## Scenario and contract\n\n";
    report +=
        "The test process is terminated after the event-log header, a partial payload, or the complete frame "
        "flush reaches the operating-system file handle. Reopening must expose either the prior complete history "
        "or the entire two-event commit, never a prefix; retrying the same keys must return the recorded event "
        "identities. This terminates one process; it does not simulate loss of the operating-system page cache or "
        "device power.\n\n";
    report += "## Inputs\n\n";
    report += "- Project: `event-log-process-crash-project`.\n";
    report += "- Preserved event: `baseline-key` at revision 1.\n";
    report += "- Retried command: `first-key` and `second-key` as one logical frame.\n";
    report += "- Child exit code: 86, raised from a named append-boundary callback without stack unwinding.\n";
    report += "- Named crash points: after complete header, after partial batch payload, and after full stream flush "
              "before append-result return.\n\n";
    report += "## Snapshot ledger\n\n";
    report +=
        "| Child fault point | Frame bytes before recovery | Recovered revision | Visible events | Recovery result |\n";
    report += "|---|---:|---:|---:|---|\n";
    for (const auto& observation : observations)
        report += "| " + observation.fault_point + " | " + std::to_string(observation.frame_tail_bytes) + " | " +
                  std::to_string(observation.recovered_revision) + " | " +
                  std::to_string(observation.visible_event_count) + " | " + observation.recovery_result + " |\n";
    report +=
        "| Same-key retry after all crashes | 0 new bytes | 3 | baseline, event-2, event-3 (3) | same IDs returned ";
    report += "without a second frame |\n\n";
    report += "## Invariant and oracle results\n\n";
    report +=
        "- **PASS**: termination after the 24-byte header and partial payload recovers to revision 1 and truncates "
        "to the prior frame boundary.\n";
    report += "- **PASS**: termination after the complete stream flush recovers both batch members at revision 3; no "
              "partial logical commit is exposed.\n";
    report += "- **PASS**: retry preserves event IDs 2 and 3, duplicate retry does not grow the log, and fresh replay "
              "returns exactly three events at revision 3.\n";
    report += "- **LIMIT**: process termination leaves the OS cache available; this is not a power-loss or physical "
              "storage durability guarantee.\n";

    const auto report_write_error = write_hypothesis_report("event-log-process-crash.md", report);
    ASSERT_FALSE(report_write_error) << report_write_error.value_or("");
    const auto expected_report = read_hypothesis_report("event-log-process-crash.md");
    ASSERT_TRUE(expected_report) << "Missing fixed report runtime/tests/reports/event-log-process-crash.md";
    if (*expected_report != report) {
        const auto [line, section] = first_hypothesis_report_difference(*expected_report, report);
        ADD_FAILURE() << "Child-process recovery report differs at line " << line << " in section " << section;
    }

    std::error_code cleanup_error;
    std::filesystem::remove_all(directory, cleanup_error);
    ASSERT_FALSE(cleanup_error);
}

/// Reports a pending outcome after a complete frame flush and proves the same IDs are returned on retry and reopen.
TEST(RuntimeInfrastructureTest, EventLogPostFlushAcknowledgementLossPreservesTheCommittedBatch) {
    const auto directory = temporary_project_path(
        "post-flush-ack-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    const auto path = directory / "events.log";
    const auto baseline = event_log_crash_baseline();
    const auto batch = event_log_crash_batch();
    const auto project = baseline.project;
    auto baseline_store = event_store::AppendOnlyLog::open(path);
    ASSERT_TRUE(baseline_store);
    const auto baseline_commit = (*baseline_store)->append(project, std::span{&baseline, 1});
    ASSERT_TRUE(baseline_commit);
    const auto baseline_size = std::filesystem::file_size(path);
    (*baseline_store)->close();

    bool acknowledgement_armed = true;
    std::vector<event_store::EventLogAppendFaultPoint> observed_stages;
    auto store = event_store::AppendOnlyLog::open(path, [&](event_store::EventLogAppendFaultPoint point) {
        observed_stages.push_back(point);
        if (acknowledgement_armed && point == event_store::EventLogAppendFaultPoint::after_commit_flush) {
            acknowledgement_armed = false;
            return true;
        }
        return false;
    });
    ASSERT_TRUE(store);
    const auto lost_acknowledgement = (*store)->append(project, batch);
    ASSERT_FALSE(lost_acknowledgement);
    EXPECT_EQ(lost_acknowledgement.error().code, core::DiagnosticCode::committed_projection_pending);
    EXPECT_FALSE(acknowledgement_armed);
    ASSERT_FALSE(observed_stages.empty());
    EXPECT_EQ(observed_stages.back(), event_store::EventLogAppendFaultPoint::after_commit_flush);

    const auto committed_size = std::filesystem::file_size(path);
    EXPECT_GT(committed_size, baseline_size);
    const auto committed_revision = (*store)->last_revision(project);
    ASSERT_TRUE(committed_revision);
    EXPECT_EQ(committed_revision->value, 3U);
    const auto committed_stream = (*store)->read(project, core::Revision{1});
    ASSERT_TRUE(committed_stream);
    ASSERT_EQ(committed_stream->events.size(), 3U);
    EXPECT_EQ(committed_stream->events[0].event_id, baseline_commit->batch.events.front().event_id);
    EXPECT_EQ(committed_stream->events[1].event_id.value(), "event-2");
    EXPECT_EQ(committed_stream->events[2].event_id.value(), "event-3");

    const auto retry = (*store)->append(project, batch);
    ASSERT_TRUE(retry);
    ASSERT_EQ(retry->batch.events.size(), 2U);
    EXPECT_EQ(retry->previous_revision.value, 3U);
    EXPECT_EQ(retry->committed_revision.value, 3U);
    EXPECT_EQ(retry->batch.events[0].event_id.value(), "event-2");
    EXPECT_EQ(retry->batch.events[1].event_id.value(), "event-3");
    EXPECT_EQ(std::filesystem::file_size(path), committed_size);
    (*store)->close();

    auto reopened = event_store::AppendOnlyLog::open(path);
    ASSERT_TRUE(reopened);
    const auto replayed = (*reopened)->read(project, core::Revision{1});
    ASSERT_TRUE(replayed);
    ASSERT_EQ(replayed->events.size(), 3U);
    EXPECT_EQ(replayed->events[1].event_id, retry->batch.events[0].event_id);
    EXPECT_EQ(replayed->events[2].event_id, retry->batch.events[1].event_id);
    const auto replayed_revision = (*reopened)->last_revision(project);
    ASSERT_TRUE(replayed_revision);
    EXPECT_EQ(replayed_revision->value, 3U);
    (*reopened)->close();

    std::string report = "# HIST-02: lost append acknowledgement after full frame flush\n\n";
    report += "## Scenario and contract\n\n";
    report += "The complete logical frame reaches the stream flush boundary, then the caller receives an explicit "
              "pending result before its append acknowledgement. The committed batch must remain intact, and retrying "
              "the exact command must return its recorded EventIds without writing a second frame.\n\n";
    report += "## Snapshot ledger\n\n";
    report += "| Step | History revision | Visible events | Append result | Event IDs | Physical log growth |\n";
    report += "|---|---:|---:|---|---|---:|\n";
    report += "| Baseline | 1 | 1 | acknowledged | event-1 | 0 |\n";
    report +=
        "| Full frame flushed; acknowledgement lost | 3 | 3 | committed_projection_pending | event-2, event-3 | " +
        std::to_string(committed_size - baseline_size) + " |\n";
    report += "| Same-key retry | 3 | 3 | acknowledged | event-2, event-3 | 0 |\n";
    report += "| Fresh replay | 3 | 3 | exact history restored | event-1, event-2, event-3 | 0 |\n\n";
    report += "## Invariant and oracle results\n\n";
    report += "- **PASS**: a post-flush lost acknowledgement preserves the complete two-event frame at revision 3.\n";
    report +=
        "- **PASS**: the typed result directs the caller to same-key retry instead of claiming the history rolled "
        "back.\n";
    report += "- **PASS**: retry returns event-2 and event-3 with no file growth; fresh replay retains exactly those "
              "three events.\n";
    report += "- **LIMIT**: stream flush and process reopen do not simulate device power loss or prove filesystem "
              "durability barriers.\n";

    const auto report_write_error = write_hypothesis_report("append-postflush-ack-retry.md", report);
    ASSERT_FALSE(report_write_error) << report_write_error.value_or("");
    const auto expected_report = read_hypothesis_report("append-postflush-ack-retry.md");
    ASSERT_TRUE(expected_report) << "Missing fixed report runtime/tests/reports/append-postflush-ack-retry.md";
    if (*expected_report != report) {
        const auto [line, section] = first_hypothesis_report_difference(*expected_report, report);
        ADD_FAILURE() << "Post-flush append-ack report differs at line " << line << " in section " << section;
    }

    std::error_code cleanup_error;
    std::filesystem::remove_all(directory, cleanup_error);
    ASSERT_FALSE(cleanup_error);
}

/// Executes only inside the parent-selected child process and terminates at a named log or blob boundary.
TEST(RuntimePersistenceCrash, ChildTerminatesAtInjectedBoundary) {
    const auto working_directory = std::filesystem::current_path();
    const std::array marker_names{
        std::string_view{"crash-after-frame-header"},        std::string_view{"crash-after-batch-payload-prefix"},
        std::string_view{"crash-after-commit-flush"},        std::string_view{"crash-blob-after-temp-flush"},
        std::string_view{"crash-blob-before-atomic-rename"}, std::string_view{"crash-blob-after-atomic-rename"}};
    std::optional<std::string_view> selected_marker;
    std::error_code marker_error;
    unsigned matching_markers{};
    for (const auto marker_name : marker_names) {
        const bool present = std::filesystem::exists(working_directory / marker_name, marker_error);
        ASSERT_FALSE(marker_error) << "Unable to inspect the child working directory for its selected fault point.";
        if (present) {
            selected_marker = marker_name;
            ++matching_markers;
        }
    }
    if (matching_markers == 0U)
        GTEST_SKIP() << "This case runs only as a bounded child process launched by its owning recovery test.";
    ASSERT_EQ(matching_markers, 1U) << "The child working directory must select exactly one persistence fault point.";

    const auto path = working_directory / "events.log";
    if (selected_marker->starts_with("crash-blob-")) {
        const auto target_point = *selected_marker == "crash-blob-after-temp-flush"
                                      ? storage::RetainedBlobFaultPoint::after_temp_flush
                                  : *selected_marker == "crash-blob-before-atomic-rename"
                                      ? storage::RetainedBlobFaultPoint::before_atomic_rename
                                      : storage::RetainedBlobFaultPoint::after_atomic_rename;
        event_store::AppendOnlyLogOptions options;
        options.inline_payload_limit_bytes = 32U;
        options.retained_blob_fault_injector = [target_point](storage::RetainedBlobFaultPoint point) {
            if (point == target_point) {
                // Abrupt termination bypasses staging cleanup to expose exactly what survived in the project folder.
                static_cast<void>(TerminateProcess(GetCurrentProcess(), 86U));
                return true;
            }
            return false;
        };
        auto store = event_store::AppendOnlyLog::open(path, std::move(options));
        ASSERT_TRUE(store) << (store ? "" : store.error().message);
        const auto draft = retained_blob_process_crash_draft();
        const auto result = (*store)->append(draft.project, std::span{&draft, 1});
        FAIL() << "The child append returned instead of terminating at its named blob boundary: "
               << (result ? "unexpected successful commit" : result.error().message);
    } else {
        const auto target_point = *selected_marker == "crash-after-frame-header"
                                      ? event_store::EventLogAppendFaultPoint::after_frame_header
                                  : *selected_marker == "crash-after-batch-payload-prefix"
                                      ? event_store::EventLogAppendFaultPoint::after_batch_payload_prefix
                                      : event_store::EventLogAppendFaultPoint::after_commit_flush;
        auto store =
            event_store::AppendOnlyLog::open(path, [target_point](event_store::EventLogAppendFaultPoint point) {
                if (point == target_point) {
                    // TerminateProcess skips rollback/destructors so the parent sees only the bytes already written.
                    static_cast<void>(TerminateProcess(GetCurrentProcess(), 86U));
                    return true;
                }
                return false;
            });
        ASSERT_TRUE(store) << (store ? "" : store.error().message);
        const auto batch = event_log_crash_batch();
        const auto result = (*store)->append(batch.front().project, batch);
        FAIL() << "The child append returned instead of terminating at its named event-log boundary: "
               << (result ? "unexpected successful commit" : result.error().message);
    }
}
#else
/// Marks the process-termination recovery case unsupported on platforms without the Win32 child-process harness.
TEST(RuntimeInfrastructureTest, EventLogProcessCrashRecoversTornBatchAndRetriesTheSameCommand) {
    GTEST_SKIP() << "The child-process crash fixture currently requires Win32 process APIs.";
}
#endif

/// Counts immutable blob and staging files so fault tests can detect leaked uncommitted preparations.
/// @param root Content-addressed store directory owned by one isolated test project.
/// @return Number of regular files below the root, or an I/O diagnostic if enumeration fails.
[[nodiscard]] core::Result<std::size_t> count_retained_store_files(const std::filesystem::path& root) {
    std::error_code error;
    const bool root_exists = std::filesystem::exists(root, error);
    if (error)
        return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                 "Unable to inspect the retained-payload test directory"));
    if (!root_exists)
        return std::size_t{};
    std::size_t count{};
    std::filesystem::recursive_directory_iterator current(root, error), end;
    if (error)
        return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                 "Unable to enumerate the retained-payload test directory"));
    while (current != end) {
        if (current->is_regular_file(error))
            ++count;
        if (error)
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::io_failure, "Unable to inspect a retained-payload test file"));
        current.increment(error);
        if (error)
            return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                     "Unable to enumerate the retained-payload test directory"));
    }
    return count;
}

/// Exercises each retained-blob preparation boundary before retrying the same event payload exactly once.
TEST(RuntimeInfrastructureTest, EventLogRetainedBlobWriteFaultsLeaveNoCommittedReferenceAndRetry) {
    struct FaultObservation final {
        /// Named blob-store publication boundary that injects one failure.
        std::string stage;
        /// Number of files left after the failed attempt; only post-rename may leave an orphan blob.
        std::size_t files_after_failure{};
        /// Event-log byte growth before retry, which must remain zero at every blob boundary.
        std::uintmax_t log_growth_after_failure{};
        /// Revision made visible by retry after the failed prepare.
        std::uint64_t retry_revision{};
        /// Event-log bytes appended by the successful compact reference frame.
        std::uintmax_t retry_frame_bytes{};
        /// Number of retained files after successful publication and duplicate retry.
        std::size_t files_after_retry{};
    };
    const std::array fault_cases{
        std::pair{storage::RetainedBlobFaultPoint::after_temp_created, std::string_view{"after_temp_created"}},
        std::pair{storage::RetainedBlobFaultPoint::after_temp_written, std::string_view{"after_temp_written"}},
        std::pair{storage::RetainedBlobFaultPoint::after_temp_flush, std::string_view{"after_temp_flush"}},
        std::pair{storage::RetainedBlobFaultPoint::after_digest_verified, std::string_view{"after_digest_verified"}},
        std::pair{storage::RetainedBlobFaultPoint::before_atomic_rename, std::string_view{"before_atomic_rename"}},
        std::pair{storage::RetainedBlobFaultPoint::after_atomic_rename, std::string_view{"after_atomic_rename"}},
    };
    std::vector<FaultObservation> observations;
    std::string payload(4096U, 'R');
    payload[31U] = '\0';
    payload[2048U] = ';';

    for (const auto& [fault_point, fault_name] : fault_cases) {
        SCOPED_TRACE(fault_name);
        const auto directory =
            temporary_project_path("retained-blob-fault-" + std::string{fault_name} + "-" +
                                   std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
        const auto log_path = directory / "events.log";
        const auto blob_root = directory / "event-blobs";
        const core::ProjectId project{"retained-blob-fault-project"};
        const auto correlation = core::CorrelationId{"retained-blob-fault-correlation"};
        const core::events::EventDraft baseline{
            project,     "test",       "baseline", "RetainedPayloadBaseline", 1,
            correlation, std::nullopt, "test",     "retained-baseline",       "baseline"};
        auto initial = event_store::AppendOnlyLog::open(log_path);
        ASSERT_TRUE(initial);
        ASSERT_TRUE((*initial)->append(project, std::span{&baseline, 1}));
        const auto baseline_size = std::filesystem::file_size(log_path);
        (*initial)->close();

        std::vector<storage::RetainedBlobFaultPoint> observed_stages;
        bool armed = true;
        event_store::AppendOnlyLogOptions options;
        options.inline_payload_limit_bytes = 32U;
        options.retained_blob_fault_injector = [&](storage::RetainedBlobFaultPoint point) {
            observed_stages.push_back(point);
            if (armed && point == fault_point) {
                armed = false;
                return true;
            }
            return false;
        };
        auto store = event_store::AppendOnlyLog::open(log_path, std::move(options));
        ASSERT_TRUE(store);
        const core::events::EventDraft large{project,     "hypothesis", "payload", "RetainedPayloadPublished", 1,
                                             correlation, std::nullopt, "test",    "retained-payload-command", payload};
        auto conflicting_retry = baseline;
        conflicting_retry.payload = "changed content under the original idempotency key";
        const std::array invalid_batch{large, conflicting_retry};
        const auto rejected_batch = (*store)->append(project, invalid_batch);
        ASSERT_FALSE(rejected_batch);
        EXPECT_EQ(rejected_batch.error().code, core::DiagnosticCode::conflict);
        EXPECT_TRUE(armed);
        EXPECT_TRUE(observed_stages.empty());
        EXPECT_EQ(std::filesystem::file_size(log_path), baseline_size);
        auto files_after_validation = count_retained_store_files(blob_root);
        ASSERT_TRUE(files_after_validation);
        EXPECT_EQ(*files_after_validation, 0U);

        const auto failed = (*store)->append(project, std::span{&large, 1});
        ASSERT_FALSE(failed);
        EXPECT_EQ(failed.error().code, core::DiagnosticCode::io_failure);
        EXPECT_FALSE(armed);
        ASSERT_FALSE(observed_stages.empty());
        EXPECT_EQ(observed_stages.back(), fault_point);

        const auto visible_after_failure = (*store)->read(project, core::Revision{1});
        ASSERT_TRUE(visible_after_failure);
        ASSERT_EQ(visible_after_failure->events.size(), 1U);
        EXPECT_EQ(visible_after_failure->events.front().payload, baseline.payload);
        const auto log_growth = std::filesystem::file_size(log_path) - baseline_size;
        EXPECT_EQ(log_growth, 0U);
        auto files_after_failure = count_retained_store_files(blob_root);
        ASSERT_TRUE(files_after_failure);
        EXPECT_EQ(*files_after_failure, fault_point == storage::RetainedBlobFaultPoint::after_atomic_rename ? 1U : 0U);

        const auto retry_size_before = std::filesystem::file_size(log_path);
        const auto retry = (*store)->append(project, std::span{&large, 1});
        ASSERT_TRUE(retry);
        ASSERT_EQ(retry->batch.events.size(), 1U);
        ASSERT_TRUE(retry->batch.events.front().payload_reference);
        EXPECT_EQ(retry->batch.events.front().payload_length, payload.size());
        EXPECT_EQ(retry->batch.events.front().payload_reference->byte_length, payload.size());
        EXPECT_EQ(retry->batch.events.front().payload_reference->sha256, core::hypothesis_digest_hex(payload));
        EXPECT_EQ(retry->batch.events.front().payload, payload);
        EXPECT_EQ(retry->committed_revision.value, 2U);
        EXPECT_EQ(retry->batch.events.front().event_id.value(), "event-2");
        const auto retry_size_after = std::filesystem::file_size(log_path);
        EXPECT_LT(retry_size_after - retry_size_before, payload.size());
        const auto duplicate = (*store)->append(project, std::span{&large, 1});
        ASSERT_TRUE(duplicate);
        ASSERT_EQ(duplicate->batch.events.size(), 1U);
        EXPECT_EQ(duplicate->batch.events.front().event_id, retry->batch.events.front().event_id);
        EXPECT_EQ(std::filesystem::file_size(log_path), retry_size_after);
        auto files_after_retry = count_retained_store_files(blob_root);
        ASSERT_TRUE(files_after_retry);
        EXPECT_EQ(*files_after_retry, 1U);
        (*store)->close();

        event_store::AppendOnlyLogOptions replay_options;
        replay_options.inline_payload_limit_bytes = 32U;
        auto reopened = event_store::AppendOnlyLog::open(log_path, replay_options);
        ASSERT_TRUE(reopened);
        const auto replayed = (*reopened)->read(project, core::Revision{1});
        ASSERT_TRUE(replayed);
        ASSERT_EQ(replayed->events.size(), 2U);
        EXPECT_EQ(replayed->events.back().payload, payload);
        EXPECT_EQ(replayed->events.back().payload_reference, retry->batch.events.front().payload_reference);
        (*reopened)->close();

        observations.push_back(FaultObservation{std::string{fault_name}, *files_after_failure, log_growth, 2U,
                                                retry_size_after - retry_size_before, *files_after_retry});
        std::error_code cleanup_error;
        std::filesystem::remove_all(directory, cleanup_error);
        ASSERT_FALSE(cleanup_error);
    }

    std::string report = "# HIST-03: retained event payload write-fault matrix\n\n";
    report += "## Scenario and contract\n\n";
    report += "The event log externalizes a 4,096-byte binary-safe payload above the configured inline limit. Each "
              "staged blob is addressed by "
              "its SHA-256 digest and is atomically published before a frame may reference it. A failed preparation "
              "must leave the baseline revision visible; only a post-rename failure may leave a safe orphan. Retrying "
              "the same command must publish one reference and replay the exact bytes.\n\n";
    report += "## Snapshot ledger\n\n";
    report += "| Blob boundary | Visible revision after failure | Event-log growth before retry | Files after failure "
              "| Retry revision | "
              "Payload bytes | Reference-frame bytes | Files after retry |\n";
    report += "|---|---:|---:|---:|---:|---:|---:|---:|\n";
    for (const auto& observation : observations)
        report += "| " + observation.stage + " | 1 | " + std::to_string(observation.log_growth_after_failure) + " | " +
                  std::to_string(observation.files_after_failure) + " | " + std::to_string(observation.retry_revision) +
                  " | " + std::to_string(payload.size()) + " | " + std::to_string(observation.retry_frame_bytes) +
                  " | " + std::to_string(observation.files_after_retry) + " |\n";
    report += "\n## Invariant and oracle results\n\n";
    report += "- **PASS**: all six pre-reference fault points leave revision 1 and add no event-log bytes.\n";
    report += "- **PASS**: a later idempotency conflict rejects before any retained payload file is prepared.\n";
    report +=
        "- **PASS**: a failure after atomic rename leaves exactly one unreferenced immutable blob; retry verifies and "
        "reuses it.\n";
    report +=
        "- **PASS**: retry and duplicate retry preserve one EventId, one compact event reference, and byte-identical "
        "payload replay.\n";
    report += "- **PASS**: each 350-byte reference frame is smaller than the 4,096-byte retained payload.\n";
    report +=
        "- **LIMIT**: stream flush and atomic rename are process-crash boundaries; device power-loss durability is "
        "not proven by this test.\n";
    const auto report_write_error = write_hypothesis_report("retained-blob-fault-matrix.md", report);
    ASSERT_FALSE(report_write_error) << report_write_error.value_or("");
    const auto expected_report = read_hypothesis_report("retained-blob-fault-matrix.md");
    ASSERT_TRUE(expected_report) << "Missing fixed report runtime/tests/reports/retained-blob-fault-matrix.md";
    if (*expected_report != report) {
        const auto [line, section] = first_hypothesis_report_difference(*expected_report, report);
        ADD_FAILURE() << "Retained-blob fault report differs at line " << line << " in section " << section;
    }
}

/// Refuses to rebuild a committed payload when its retained blob is missing or fails content verification.
TEST(RuntimeInfrastructureTest, EventLogCommittedRetainedPayloadRequiresIntegrityAndPresence) {
    std::vector<std::string> outcomes;
    for (const std::string_view failure_case : {"missing", "corrupt"}) {
        const auto directory =
            temporary_project_path("retained-blob-" + std::string{failure_case} + "-" +
                                   std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
        const auto log_path = directory / "events.log";
        const core::ProjectId project{"retained-blob-integrity-project"};
        const core::events::EventDraft large{project,
                                             "hypothesis",
                                             "payload",
                                             "RetainedPayloadPublished",
                                             1,
                                             core::CorrelationId{"retained-blob-integrity-correlation"},
                                             std::nullopt,
                                             "test",
                                             "integrity-payload",
                                             std::string(4096U, 'I')};
        event_store::AppendOnlyLogOptions options;
        options.inline_payload_limit_bytes = 32U;
        auto store = event_store::AppendOnlyLog::open(log_path, options);
        ASSERT_TRUE(store);
        const auto committed = (*store)->append(project, std::span{&large, 1});
        ASSERT_TRUE(committed);
        ASSERT_TRUE(committed->batch.events.front().payload_reference);
        const auto reference = *committed->batch.events.front().payload_reference;
        const auto log_size = std::filesystem::file_size(log_path);
        (*store)->close();

        // Recovery must preserve the exact committed frame when its referenced closure is broken.
        std::ifstream original_log(log_path, std::ios::binary);
        ASSERT_TRUE(original_log);
        const std::vector<char> original_log_bytes{std::istreambuf_iterator<char>{original_log},
                                                   std::istreambuf_iterator<char>{}};
        original_log.close();
        ASSERT_EQ(original_log_bytes.size(), log_size);

        auto blob_store = storage::RetainedBlobStore::open(directory / "event-blobs");
        ASSERT_TRUE(blob_store);
        const auto blob_path = (*blob_store)->blob_path(reference);
        if (failure_case == "missing") {
            std::error_code remove_error;
            EXPECT_TRUE(std::filesystem::remove(blob_path, remove_error));
            ASSERT_FALSE(remove_error);
        } else {
            std::fstream bytes(blob_path, std::ios::binary | std::ios::in | std::ios::out);
            ASSERT_TRUE(bytes);
            char first{};
            bytes.read(&first, 1);
            ASSERT_EQ(bytes.gcount(), 1);
            first ^= 0x01;
            bytes.seekp(0);
            bytes.write(&first, 1);
            bytes.close();
            ASSERT_TRUE(bytes);
        }

        const auto recovered = event_store::AppendOnlyLog::open(log_path);
        ASSERT_FALSE(recovered);
        EXPECT_EQ(recovered.error().code, core::DiagnosticCode::event_corrupt);
        EXPECT_EQ(std::filesystem::file_size(log_path), log_size);
        std::ifstream unchanged_log(log_path, std::ios::binary);
        ASSERT_TRUE(unchanged_log);
        const std::vector<char> unchanged_log_bytes{std::istreambuf_iterator<char>{unchanged_log},
                                                    std::istreambuf_iterator<char>{}};
        unchanged_log.close();
        EXPECT_EQ(unchanged_log_bytes, original_log_bytes);
        outcomes.push_back("| " + std::string{failure_case} + " | event_corrupt | 1 | " +
                           std::to_string(reference.byte_length) + " | event log unchanged |\n");
        std::error_code cleanup_error;
        std::filesystem::remove_all(directory, cleanup_error);
        ASSERT_FALSE(cleanup_error);
    }

    std::string report = "# HIST-03: committed retained-payload integrity\n\n";
    report += "## Scenario and contract\n\n";
    report +=
        "A complete event frame may reference an immutable retained payload only after its content-addressed file "
        "has been published. Recovery must reject a missing or altered committed blob and must not truncate the "
        "valid event frame as if it were an incomplete tail.\n\n";
    report += "## Snapshot ledger\n\n";
    report += "| Retained-blob condition | Recovery outcome | Event frames before | Payload bytes expected | Event-log "
              "treatment |\n";
    report += "|---|---|---:|---:|---|\n";
    for (const auto& outcome : outcomes)
        report += outcome;
    report += "\n## Invariant and oracle results\n\n";
    report += "- **PASS**: missing and digest-mismatched retained bytes return `event_corrupt`.\n";
    report += "- **PASS**: complete event frames remain byte-for-byte intact on both integrity failures.\n";
    report +=
        "- **LIMIT**: the diagnostic identifies the broken committed closure category, not a physical device fault.\n";
    const auto report_write_error = write_hypothesis_report("retained-blob-integrity.md", report);
    ASSERT_FALSE(report_write_error) << report_write_error.value_or("");
    const auto expected_report = read_hypothesis_report("retained-blob-integrity.md");
    ASSERT_TRUE(expected_report) << "Missing fixed report runtime/tests/reports/retained-blob-integrity.md";
    if (*expected_report != report) {
        const auto [line, section] = first_hypothesis_report_difference(*expected_report, report);
        ADD_FAILURE() << "Retained-blob integrity report differs at line " << line << " in section " << section;
    }
}

#ifdef _WIN32
/// Proves abrupt termination at blob-publication boundaries leaves only unreferenced files and an exact retry can
/// commit.
TEST(RuntimeInfrastructureTest, RetainedBlobProcessCrashPreservesEventHistoryAndRetryCompletes) {
    struct CrashObservation final {
        /// Named blob boundary at which the child process stopped without unwinding.
        std::string fault_point;
        /// Retained files left by the abrupt termination before event append began.
        std::size_t files_after_crash{};
        /// Revision recovered before the exact command is retried.
        std::uint64_t revision_before_retry{};
        /// Event-log byte growth caused by the later successful retry.
        std::uintmax_t retry_frame_bytes{};
        /// Retained files after retry, including any staging orphan left by process termination.
        std::size_t files_after_retry{};
        /// Whether the committed payload was restored byte-for-byte after a fresh open.
        bool replay_matches{};
    };
    struct CrashCase final {
        /// Stable filename that selects the crash seam in the child process.
        std::string_view marker_name;
        /// Report label for the blob publication stage represented by this case.
        std::string_view fault_name;
        /// Whether the child is stopped after the digest file has become visible.
        bool after_rename{};
    };
    const std::array crash_cases{
        CrashCase{"crash-blob-after-temp-flush", "after_temp_flush", false},
        CrashCase{"crash-blob-before-atomic-rename", "before_atomic_rename", false},
        CrashCase{"crash-blob-after-atomic-rename", "after_atomic_rename", true},
    };
    const auto test_root = temporary_project_path(
        "retained-blob-process-crash-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    const auto baseline = event_log_crash_baseline();
    const auto draft = retained_blob_process_crash_draft();
    const auto executable = current_test_executable_path();
    ASSERT_TRUE(executable) << "Unable to resolve the runtime test executable; Win32 error " << executable.error();
    std::vector<CrashObservation> observations;
    for (const auto& crash_case : crash_cases) {
        SCOPED_TRACE(crash_case.fault_name);
        // Isolate each fault point so the prior case's idempotency record cannot bypass the child write seam.
        const auto directory = test_root / crash_case.fault_name;
        std::error_code directory_error;
        std::filesystem::create_directories(directory, directory_error);
        ASSERT_FALSE(directory_error);
        const auto log_path = directory / "events.log";
        const auto blob_root = directory / "event-blobs";
        auto baseline_store = event_store::AppendOnlyLog::open(log_path);
        ASSERT_TRUE(baseline_store);
        const auto baseline_commit = (*baseline_store)->append(baseline.project, std::span{&baseline, 1});
        ASSERT_TRUE(baseline_commit);
        const auto baseline_size = std::filesystem::file_size(log_path);
        (*baseline_store)->close();

        const auto marker_path = directory / crash_case.marker_name;
        {
            std::ofstream marker(marker_path, std::ios::binary);
            ASSERT_TRUE(marker) << "Unable to create the named blob fault-point marker.";
        }
        const auto child = run_persistence_crash_child(*executable, directory);
        ASSERT_TRUE(child.launched) << "CreateProcessW failed with Win32 error " << child.win32_error;
        ASSERT_FALSE(child.timed_out) << "Child process exceeded its 15-second bound.";
        ASSERT_EQ(child.win32_error, 0U) << "Unable to read the child exit code; Win32 error " << child.win32_error;
        ASSERT_EQ(child.exit_code, 86U) << "The child did not terminate at the requested blob boundary.";
        std::error_code marker_error;
        EXPECT_TRUE(std::filesystem::remove(marker_path, marker_error));
        EXPECT_FALSE(marker_error);

        auto files_after_crash = count_retained_store_files(blob_root);
        ASSERT_TRUE(files_after_crash);
        EXPECT_EQ(*files_after_crash, 1U);
        const auto revision_store = event_store::AppendOnlyLog::open(log_path);
        ASSERT_TRUE(revision_store);
        const auto revision = (*revision_store)->last_revision(baseline.project);
        ASSERT_TRUE(revision);
        EXPECT_EQ(revision->value, 1U);
        const auto before_retry = (*revision_store)->read(baseline.project, core::Revision{1});
        ASSERT_TRUE(before_retry);
        ASSERT_EQ(before_retry->events.size(), 1U);
        EXPECT_EQ(before_retry->events.front().event_id, baseline_commit->batch.events.front().event_id);
        EXPECT_EQ(std::filesystem::file_size(log_path), baseline_size);
        (*revision_store)->close();

        event_store::AppendOnlyLogOptions options;
        options.inline_payload_limit_bytes = 32U;
        auto retry_store = event_store::AppendOnlyLog::open(log_path, std::move(options));
        ASSERT_TRUE(retry_store);
        const auto retry = (*retry_store)->append(draft.project, std::span{&draft, 1});
        ASSERT_TRUE(retry);
        ASSERT_EQ(retry->batch.events.size(), 1U);
        ASSERT_TRUE(retry->batch.events.front().payload_reference);
        EXPECT_EQ(retry->batch.events.front().event_id.value(), "event-2");
        EXPECT_EQ(retry->committed_revision.value, 2U);
        const auto committed_size = std::filesystem::file_size(log_path);
        EXPECT_LT(committed_size - baseline_size, draft.payload.size());
        const auto duplicate = (*retry_store)->append(draft.project, std::span{&draft, 1});
        ASSERT_TRUE(duplicate);
        ASSERT_EQ(duplicate->batch.events.size(), 1U);
        EXPECT_EQ(duplicate->batch.events.front().event_id, retry->batch.events.front().event_id);
        EXPECT_EQ(std::filesystem::file_size(log_path), committed_size);
        auto files_after_retry = count_retained_store_files(blob_root);
        ASSERT_TRUE(files_after_retry);
        EXPECT_EQ(*files_after_retry, crash_case.after_rename ? 1U : 2U);
        (*retry_store)->close();

        event_store::AppendOnlyLogOptions replay_options;
        replay_options.inline_payload_limit_bytes = 32U;
        auto reopened = event_store::AppendOnlyLog::open(log_path, std::move(replay_options));
        ASSERT_TRUE(reopened);
        const auto replayed = (*reopened)->read(baseline.project, core::Revision{1});
        ASSERT_TRUE(replayed);
        ASSERT_EQ(replayed->events.size(), 2U);
        EXPECT_EQ(replayed->events.front().event_id, baseline_commit->batch.events.front().event_id);
        EXPECT_EQ(replayed->events.back().event_id, retry->batch.events.front().event_id);
        EXPECT_EQ(replayed->events.back().payload, draft.payload);
        (*reopened)->close();
        observations.push_back(CrashObservation{std::string{crash_case.fault_name}, *files_after_crash, 1U,
                                                committed_size - baseline_size, *files_after_retry,
                                                replayed->events.back().payload == draft.payload});
        std::error_code case_cleanup_error;
        std::filesystem::remove_all(directory, case_cleanup_error);
        ASSERT_FALSE(case_cleanup_error);
    }

    std::string report = "# HIST-02: retained-blob process-termination matrix\n\n";
    report += "## Scenario and contract\n\n";
    report += "A child process is terminated without stack unwinding after a retained payload has been flushed, "
              "immediately before atomic rename, or immediately after atomic rename. Since the event frame has not "
              "started, recovery must preserve the prior revision and leave the prepared file unreferenced. An exact "
              "retry must commit one compact reference and replay the original payload bytes.\n\n";
    report += "## Snapshot ledger\n\n";
    report += "| Blob boundary | Child exit | Files before retry | Revision before retry | Retry revision | "
              "Reference-frame bytes | Files after retry | Payload replay |\n";
    report += "|---|---:|---:|---:|---:|---:|---:|---|\n";
    for (const auto& observation : observations)
        report += "| " + observation.fault_point + " | 86 | " + std::to_string(observation.files_after_crash) + " | " +
                  std::to_string(observation.revision_before_retry) + " | 2 | " +
                  std::to_string(observation.retry_frame_bytes) + " | " +
                  std::to_string(observation.files_after_retry) + " | " +
                  (observation.replay_matches ? "exact" : "mismatch") + " |\n";
    report += "\n## Invariant and oracle results\n\n";
    report += "- **PASS**: each abrupt blob-publication stop leaves the event-log byte size and revision unchanged.\n";
    report += "- **PASS**: pre-rename crashes leave an unreferenced temporary file; the post-rename crash leaves an "
              "unreferenced immutable blob.\n";
    report += "- **PASS**: same-key retry commits event-2 once, duplicate retry adds no frame, and reopen verifies all "
              "4,096 payload bytes.\n";
    report += "- **LIMIT**: unreferenced temporary and digest files are not garbage-collected yet; stream flush and "
              "rename do not prove device power-loss durability.\n";
    const auto report_write_error = write_hypothesis_report("retained-blob-process-crash.md", report);
    ASSERT_FALSE(report_write_error) << report_write_error.value_or("");
    const auto expected_report = read_hypothesis_report("retained-blob-process-crash.md");
    ASSERT_TRUE(expected_report) << "Missing fixed report runtime/tests/reports/retained-blob-process-crash.md";
    if (*expected_report != report) {
        const auto [line, section] = first_hypothesis_report_difference(*expected_report, report);
        ADD_FAILURE() << "Retained-blob process-crash report differs at line " << line << " in section " << section;
    }

    std::error_code cleanup_error;
    std::filesystem::remove_all(test_root, cleanup_error);
    ASSERT_FALSE(cleanup_error);
}
#else
/// Marks retained-blob child termination unsupported on platforms without the Win32 process harness.
TEST(RuntimeInfrastructureTest, RetainedBlobProcessCrashPreservesEventHistoryAndRetryCompletes) {
    GTEST_SKIP() << "The retained-blob child-process crash fixture currently requires Win32 process APIs.";
}
#endif

/// Verifies a mixed idempotent retry reports the highest committed sequence even when an old event is listed last.
TEST(RuntimeInfrastructureTest, EventLogRetryPreservesTheCurrentCommitRevision) {
    const auto directory = temporary_project_path("retry-revision");
    const core::ProjectId project{"retry-revision-project"};
    const core::CorrelationId correlation{"retry-revision-correlation"};
    auto store = event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(store);
    const core::events::EventDraft baseline{project,      "test", "baseline",     "TestStateChanged", 1, correlation,
                                            std::nullopt, "test", "baseline-key", "value=baseline;"};
    ASSERT_TRUE((*store)->append(project, std::span{&baseline, 1}));
    const core::events::EventDraft added{project,     "test",       "added", "TestStateChanged", 1,
                                         correlation, std::nullopt, "test",  "added-key",        "value=added;"};
    const std::array retry_and_append{added, baseline};
    const auto appended = (*store)->append(project, retry_and_append);
    ASSERT_TRUE(appended);
    ASSERT_EQ(appended->batch.events.size(), 2U);
    EXPECT_EQ(appended->batch.events.front().global_sequence, 2U);
    EXPECT_EQ(appended->batch.events.back().global_sequence, 1U);
    EXPECT_EQ(appended->committed_revision.value, 2U);
    const auto revision = (*store)->last_revision(project);
    ASSERT_TRUE(revision);
    EXPECT_EQ(revision->value, 2U);
    std::error_code cleanup_error;
    std::filesystem::remove_all(directory, cleanup_error);
}

/// Verifies the version-two batch reader remains compatible with the original version-one single-event frame format.
TEST(RuntimeInfrastructureTest, EventLogReadsLegacySingleEventFrames) {
    const auto directory = temporary_project_path("legacy-event-frame");
    const auto path = directory / "events.log";
    const core::ProjectId project{"legacy-frame-project"};
    core::events::EventEnvelope event;
    event.event_id = core::EventId{"legacy-event-1"};
    event.global_sequence = 1;
    event.project = project;
    event.aggregate_kind = "test";
    event.aggregate_id = "legacy-aggregate";
    event.event_type = "LegacyTestEvent";
    event.schema_version = 1;
    event.created_at = 17;
    event.correlation = core::CorrelationId{"legacy-correlation"};
    event.source_service = "legacy-test";
    event.idempotency_key = "legacy-key";
    event.payload = "value=preserved;";
    event.payload_length = event.payload.size();
    const auto encoded = event_store::EventCodec::encode(event);
    const auto checksum = core::events::checksum(encoded);

    std::ofstream output(path, std::ios::binary);
    ASSERT_TRUE(output);
    // Version one stored each encoded envelope directly inside the standard framed header.
    output.write("NGHEVT01", 8);
    // Encode frame scalar fields in the legacy little-endian representation expected by the recovery reader.
    const auto write_u32 = [&](std::uint32_t value) {
        for (std::size_t index = 0; index < sizeof(value); ++index)
            output.put(static_cast<char>((value >> (index * 8U)) & 0xffU));
    };
    // Keep the 64-bit payload length byte order identical to the original append-only writer.
    const auto write_u64 = [&](std::uint64_t value) {
        for (std::size_t index = 0; index < sizeof(value); ++index)
            output.put(static_cast<char>((value >> (index * 8U)) & 0xffU));
    };
    write_u32(1U);
    write_u64(encoded.size());
    write_u32(checksum);
    output.write(encoded.data(), static_cast<std::streamsize>(encoded.size()));
    output.close();
    ASSERT_TRUE(output);

    auto recovered = event_store::AppendOnlyLog::open(path);
    ASSERT_TRUE(recovered);
    const auto stream = (*recovered)->read(project, core::Revision{1});
    ASSERT_TRUE(stream);
    ASSERT_EQ(stream->events.size(), 1U);
    EXPECT_EQ(stream->events.front().event_id, event.event_id);
    EXPECT_EQ(stream->events.front().payload, event.payload);
    EXPECT_EQ(stream->events.front().global_sequence, event.global_sequence);
    std::error_code cleanup_error;
    std::filesystem::remove_all(directory, cleanup_error);
}

/// Verifies that a complete frame checksum failure is rejected rather than silently projected.
TEST(RuntimeInfrastructureTest, EventLogRejectsChecksumFailure) {
    const auto directory = temporary_project_path("checksum-failure");
    const core::ProjectId project{"checksum-project"};
    auto store = event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(store);
    const auto draft = core::events::project_created(project, core::CorrelationId{"checksum-correlation"});
    ASSERT_TRUE((*store)->append(project, std::span{&draft, 1}));
    (*store)->close();
    std::fstream bytes(directory / "events.log", std::ios::binary | std::ios::in | std::ios::out);
    ASSERT_TRUE(bytes);
    bytes.seekp(-1, std::ios::end);
    char last{};
    bytes.read(&last, 1);
    bytes.seekp(-1, std::ios::end);
    last ^= 0x01;
    bytes.write(&last, 1);
    bytes.close();
    const auto corrupted = event_store::AppendOnlyLog::open(directory / "events.log");
    EXPECT_FALSE(corrupted);
    std::error_code error;
    std::filesystem::remove_all(directory, error);
}

/// Supplies a deterministic analyzer result so scheduler contracts can be tested without a service implementation.
class FixedResultAnalyzer final : public core::contracts::IAnalyzer {
public:
    /// Creates an analyzer with fixed metadata and a prebuilt asynchronous result.
    /// @param descriptor Stable trigger, priority, and scope metadata used by the registry.
    /// @param result Typed result or error returned when the scheduler requests analysis.
    /// @param cancel_during_analysis Whether to cancel the parent operation immediately before returning the result.
    /// @param return_invalid_task Whether to return a default task instead of a valid shared future.
    /// @param throw_from_task Whether to set an exception on the shared future before returning it.
    /// @param throw_before_task Whether to throw synchronously before returning any task.
    FixedResultAnalyzer(core::contracts::AnalyzerDescriptor descriptor,
                        core::Result<core::contracts::AnalyzerResult> result, bool cancel_during_analysis = false,
                        bool return_invalid_task = false, bool throw_from_task = false, bool throw_before_task = false)
        : descriptor_(std::move(descriptor)), result_(std::move(result)),
          cancel_during_analysis_(cancel_during_analysis), return_invalid_task_(return_invalid_task),
          throw_from_task_(throw_from_task), throw_before_task_(throw_before_task) {}

    /// Returns the exact descriptor registered for this fixture analyzer.
    /// @return Immutable scheduling metadata for this test double.
    [[nodiscard]] core::contracts::AnalyzerDescriptor descriptor() const override {
        return descriptor_;
    }

    /// Replaces the live descriptor after registration to verify scheduling uses its captured declaration.
    /// @param descriptor Mutated metadata that must not change the registered producer ownership contract.
    void replace_descriptor_for_test(core::contracts::AnalyzerDescriptor descriptor) {
        descriptor_ = std::move(descriptor);
    }

    /// Returns the configured result through a ready shared task, optionally cancelling its parent first.
    /// @param snapshot Pinned project view supplied to the analyzer; its revision is already captured in the result.
    /// @param event_batch Trigger batch supplied by the scheduler; this fixture does not inspect its payloads.
    /// @param context Parent operation used to exercise scheduler cancellation handling.
    /// @return Ready task containing the configured typed result or error.
    [[nodiscard]] core::contracts::Task<core::Result<core::contracts::AnalyzerResult>>
    analyze(const core::contracts::AnalysisSnapshot& snapshot, core::events::EventBatch event_batch,
            core::contracts::OperationContext context) override {
        static_cast<void>(snapshot);
        static_cast<void>(event_batch);
        if (throw_before_task_)
            throw std::runtime_error("fixture analyzer entry exception");
        if (cancel_during_analysis_ && context.operation)
            context.operation->request_cancel();
        // These controlled task shapes exercise runtime boundary failures without throwing from fixture setup.
        if (return_invalid_task_)
            return {};
        auto promise = std::make_shared<std::promise<core::Result<core::contracts::AnalyzerResult>>>();
        auto future = promise->get_future().share();
        if (throw_from_task_)
            promise->set_exception(std::make_exception_ptr(std::runtime_error("fixture task exception")));
        else
            promise->set_value(result_);
        return core::contracts::Task<core::Result<core::contracts::AnalyzerResult>>{std::move(future),
                                                                                    std::move(context.operation)};
    }

private:
    /// Descriptor whose stable ID and priority determine this fixture's registry slot.
    core::contracts::AnalyzerDescriptor descriptor_;
    /// Result returned for every scheduler invocation of this deterministic analyzer.
    core::Result<core::contracts::AnalyzerResult> result_;
    /// Test switch for cancellation after the work has produced a candidate result.
    bool cancel_during_analysis_{};
    /// Test switch that returns a task with no future or operation control.
    bool return_invalid_task_{};
    /// Test switch that makes the ready future rethrow when the scheduler reads it.
    bool throw_from_task_{};
    /// Test switch that throws synchronously from the analyzer service boundary.
    bool throw_before_task_{};
};

/// Creates one complete typed partition token for a scheduler contract test.
/// @param stable_key Stable fixture partition identity used for deterministic fingerprinting.
/// @return A single-partition read set with a repeatable content digest.
[[nodiscard]] core::contracts::AnalyzerReadSet make_scheduler_test_read_set(std::string stable_key) {
    const auto content_fingerprint = core::hypothesis_digest_hex("scheduler-test-partition.v1:" + stable_key);
    core::contracts::AnalyzerReadSet read_set;
    read_set.partitions.push_back(core::contracts::AnalyzerPartitionRead{
        core::contracts::AnalyzerPartitionKind::hypothesis_subject, std::move(stable_key), content_fingerprint, true});
    return read_set;
}

/// Binds one scheduler fixture result to its deterministic typed input partition.
/// @param result Analyzer result whose read-set contract is being populated.
/// @param stable_key Stable fixture partition identity used for deterministic fingerprinting.
/// @return Canonical aggregate fingerprint, or the validation diagnostic for an invalid test partition.
[[nodiscard]] core::Result<std::string> bind_scheduler_test_read_set(core::contracts::AnalyzerResult& result,
                                                                     std::string stable_key) {
    result.input_read_set = make_scheduler_test_read_set(std::move(stable_key));
    return core::contracts::analyzer_read_set_fingerprint(result.input_read_set);
}

/// Runs one incomplete analyzer result and checks that its commands and completed-set proposal are discarded.
/// @param status Partial or budget-incomplete state to exercise at the scheduler boundary.
/// @param suffix Unique stable suffix used to identify this independent test execution.
void expect_incomplete_analyzer_output_discarded(core::contracts::AnalyzerCompletionStatus status, std::string suffix) {
    const core::Revision revision{7U};
    const auto stable_id = "test.scheduler.incomplete." + suffix;
    core::contracts::AnalyzerResult analyzer_result{revision};
    const auto read_set_fingerprint = bind_scheduler_test_read_set(analyzer_result, "incomplete:" + suffix);
    ASSERT_TRUE(read_set_fingerprint);
    analyzer_result.completion_status = status;
    analyzer_result.commands.push_back(
        core::contracts::MutationCommand{"test.changed", "test.aggregate", suffix, "test.scheduler", "{}"});
    analyzer_result.hypothesis_events.emplace_back(core::events::HypothesisProducerPublicationSet{
        stable_id, "rule.v1", core::ScopeRef{"resource:scheduler-test"}, *read_set_fingerprint, {}});
    core::contracts::AnalyzerDescriptor descriptor;
    descriptor.stable_id = stable_id;
    descriptor.scope = core::contracts::AnalysisScope::project;
    descriptor.producer_namespace = stable_id;
    descriptor.producer_version = "rule.v1";
    auto registry = std::make_shared<analysis::AnalyzerRegistry>();
    ASSERT_TRUE(registry->register_analyzer(
        std::make_shared<FixedResultAnalyzer>(std::move(descriptor), std::move(analyzer_result))));
    auto workers = std::make_shared<workers::WorkerPool>(workers::WorkerPoolConfig{1U, 1U});
    analysis::AnalysisScheduler scheduler{registry, workers};
    core::contracts::AnalysisSnapshot snapshot;
    snapshot.project = core::ProjectId{"scheduler-incomplete-" + suffix};
    snapshot.revision = revision;
    auto operation = std::make_shared<core::contracts::OperationControl>();
    core::contracts::OperationContext context{snapshot.project, revision, operation->cancellation(), operation,
                                              core::OperationId{"scheduler-incomplete-operation-" + suffix}};

    const auto report = scheduler.run(snapshot, core::events::EventBatch{}, std::move(context));
    ASSERT_TRUE(report) << (report ? "" : report.error().message);
    ASSERT_EQ(report->executed_analyzers.size(), 1U);
    EXPECT_TRUE(report->commands.empty());
    EXPECT_TRUE(report->hypothesis_events.empty());
    ASSERT_EQ(report->diagnostics.size(), 1U);
    EXPECT_EQ(report->diagnostics.front().code, core::DiagnosticCode::resource_unavailable);
    workers->shutdown();
}

/// Verifies partial and budget-incomplete runs cannot replace a producer's last completed output.
TEST(RuntimeInfrastructureTest, AnalysisSchedulerDiscardsIncompleteProducerOutputs) {
    expect_incomplete_analyzer_output_discarded(core::contracts::AnalyzerCompletionStatus::partial, "partial");
    expect_incomplete_analyzer_output_discarded(core::contracts::AnalyzerCompletionStatus::budget_incomplete, "budget");
}

/// Verifies read-set hashing is order-independent and rejects duplicate or incomplete partition declarations.
TEST(RuntimeInfrastructureTest, AnalyzerReadSetFingerprintIsCanonicalAndComplete) {
    auto first = make_scheduler_test_read_set("resource:one");
    auto second = make_scheduler_test_read_set("resource:two");
    core::contracts::AnalyzerReadSet forward;
    forward.partitions = {first.partitions.front(), second.partitions.front()};
    core::contracts::AnalyzerReadSet reversed;
    reversed.partitions = {second.partitions.front(), first.partitions.front()};
    const auto forward_fingerprint = core::contracts::analyzer_read_set_fingerprint(forward);
    const auto reversed_fingerprint = core::contracts::analyzer_read_set_fingerprint(reversed);
    ASSERT_TRUE(forward_fingerprint);
    ASSERT_TRUE(reversed_fingerprint);
    EXPECT_EQ(*forward_fingerprint, *reversed_fingerprint);

    reversed.partitions.front().content_fingerprint = core::hypothesis_digest_hex("changed-partition-content");
    const auto changed_fingerprint = core::contracts::analyzer_read_set_fingerprint(reversed);
    ASSERT_TRUE(changed_fingerprint);
    EXPECT_NE(*changed_fingerprint, *forward_fingerprint);

    core::contracts::AnalyzerReadSet exact_hypothesis_reads;
    exact_hypothesis_reads.hypotheses = {core::HypothesisId{"hypothesis:second"},
                                         core::HypothesisId{"hypothesis:first"}};
    const auto exact_reads_fingerprint = core::contracts::analyzer_read_set_fingerprint(exact_hypothesis_reads);
    ASSERT_TRUE(exact_reads_fingerprint);
    std::ranges::reverse(exact_hypothesis_reads.hypotheses);
    const auto reordered_exact_reads_fingerprint =
        core::contracts::analyzer_read_set_fingerprint(exact_hypothesis_reads);
    ASSERT_TRUE(reordered_exact_reads_fingerprint);
    EXPECT_EQ(*exact_reads_fingerprint, *reordered_exact_reads_fingerprint);
    exact_hypothesis_reads.hypotheses.push_back(exact_hypothesis_reads.hypotheses.front());
    EXPECT_FALSE(core::contracts::analyzer_read_set_fingerprint(exact_hypothesis_reads));

    forward.partitions.push_back(first.partitions.front());
    EXPECT_FALSE(core::contracts::analyzer_read_set_fingerprint(forward));
    forward.partitions.pop_back();
    forward.partitions.front().complete = false;
    EXPECT_FALSE(core::contracts::analyzer_read_set_fingerprint(forward));
}

/// Verifies subject partitions become stale when a proposition is added or its grounded support changes.
TEST(RuntimeInfrastructureTest, AnalyzerSubjectPartitionCurrentnessTracksMembershipAndEligibility) {
    auto projection = std::make_shared<projections::SoftwareModelProjection>(core::ProjectId{"read-set-currentness"});
    const core::SubjectRef subject{"read-set:subject"};
    core::contracts::AnalyzerPartitionRead partition{core::contracts::AnalyzerPartitionKind::hypothesis_subject,
                                                     subject.value(), "placeholder", true};
    const auto empty_query = projection->hypothesis_query();
    const auto empty_token = analysis::current_analyzer_partition_fingerprint(partition, *empty_query);
    ASSERT_TRUE(empty_token) << (empty_token ? "" : empty_token.error().message);
    partition.content_fingerprint = *empty_token;
    core::contracts::AnalyzerReadSet read_set;
    read_set.partitions.push_back(partition);
    EXPECT_TRUE(analysis::validate_analyzer_read_set_currentness(read_set, *empty_query));

    const auto first = make_hypothesis("ReadSetCandidate.v1", subject.value(), "candidate:first");
    const auto first_only_events = std::array{core::events::HypothesisEvent{first}};
    const auto first_only_query = projection->preview_hypothesis_events(first_only_events);
    ASSERT_TRUE(first_only_query) << (first_only_query ? "" : first_only_query.error().message);
    EXPECT_FALSE(analysis::validate_analyzer_read_set_currentness(read_set, **first_only_query));

    const auto with_first_token = analysis::current_analyzer_partition_fingerprint(partition, **first_only_query);
    ASSERT_TRUE(with_first_token) << (with_first_token ? "" : with_first_token.error().message);
    read_set.partitions.front().content_fingerprint = *with_first_token;
    read_set.hypotheses = {first.id};
    EXPECT_TRUE(analysis::validate_analyzer_read_set_currentness(read_set, **first_only_query));

    // Exact identities are stricter than a subject scan: a removed direct read must stale the whole result.
    read_set.hypotheses = {core::HypothesisId{"hypothesis:missing"}};
    const auto stale_exact_identity = analysis::validate_analyzer_read_set_currentness(read_set, **first_only_query);
    ASSERT_FALSE(stale_exact_identity);
    EXPECT_EQ(stale_exact_identity.error().code, core::DiagnosticCode::conflict);
    read_set.hypotheses = {first.id};

    const auto second = make_hypothesis("ReadSetCandidate.v1", subject.value(), "candidate:second");
    const auto two_candidate_events =
        std::array{core::events::HypothesisEvent{first}, core::events::HypothesisEvent{second}};
    const auto two_candidate_query = projection->preview_hypothesis_events(two_candidate_events);
    ASSERT_TRUE(two_candidate_query) << (two_candidate_query ? "" : two_candidate_query.error().message);
    const auto stale_membership = analysis::validate_analyzer_read_set_currentness(read_set, **two_candidate_query);
    ASSERT_FALSE(stale_membership);
    EXPECT_EQ(stale_membership.error().code, core::DiagnosticCode::conflict);

    const auto recipe = core::DerivationRecord::create(first.id, "read-set:test-root", {});
    const auto supported_events =
        std::array{core::events::HypothesisEvent{first}, core::events::HypothesisEvent{recipe},
                   core::events::HypothesisEvent{core::events::HypothesisSupportActivation{
                       recipe.id, core::SupportActivationId{"read-set:test-support"}}}};
    const auto supported_query = projection->preview_hypothesis_events(supported_events);
    ASSERT_TRUE(supported_query) << (supported_query ? "" : supported_query.error().message);
    const auto stale_eligibility = analysis::validate_analyzer_read_set_currentness(read_set, **supported_query);
    ASSERT_FALSE(stale_eligibility);
    EXPECT_EQ(stale_eligibility.error().code, core::DiagnosticCode::conflict);
}

/// Verifies a function-candidate partition changes when another body interpretation appears at the same entry.
TEST(RuntimeInfrastructureTest, FunctionCandidatePartitionCurrentnessTracksCandidateMembership) {
    auto projection = std::make_shared<projections::SoftwareModelProjection>(core::ProjectId{"body-read-currentness"});
    const core::Address entry{core::AddressSpaceId{"ram"}, 0x4400U};
    const auto subject = core::function_body_subject("body-read-currentness", entry);
    const core::ScopeRef scope{"resource:body-read-currentness"};
    // Builds one valid body interpretation so the test varies only candidate-set membership.
    const auto make_body_record = [&](std::uint64_t end_exclusive,
                                      std::vector<std::uint8_t> bytes) -> core::Result<core::HypothesisRecord> {
        const core::FunctionBodyHypothesisPayload payload{
            entry, {{entry.offset, end_exclusive}}, {entry.offset}, {{entry.offset, std::move(bytes)}}};
        const auto encoded = core::encode_function_body_hypothesis_payload(payload);
        if (!encoded)
            return core::Result<core::HypothesisRecord>{std::unexpected(encoded.error())};
        return core::HypothesisRecord::create(
            core::HypothesisIdentity{"FunctionBodyHypothesis.v1", subject, *encoded, scope, {}});
    };
    const auto first = make_body_record(entry.offset + 1U, {0x90U});
    ASSERT_TRUE(first) << (first ? "" : first.error().message);
    const auto first_events = std::array{core::events::HypothesisEvent{*first}};
    const auto first_query = projection->preview_hypothesis_events(first_events);
    ASSERT_TRUE(first_query) << (first_query ? "" : first_query.error().message);

    core::contracts::AnalyzerPartitionRead partition{core::contracts::AnalyzerPartitionKind::function_candidate_set,
                                                     subject.value(), "placeholder", true};
    const auto first_token = analysis::current_analyzer_partition_fingerprint(partition, **first_query);
    ASSERT_TRUE(first_token) << (first_token ? "" : first_token.error().message);
    partition.content_fingerprint = *first_token;
    core::contracts::AnalyzerReadSet read_set;
    read_set.partitions.push_back(partition);
    EXPECT_TRUE(analysis::validate_analyzer_read_set_currentness(read_set, **first_query));

    const auto second = make_body_record(entry.offset + 2U, {0x90U, 0xc3U});
    ASSERT_TRUE(second) << (second ? "" : second.error().message);
    const auto two_body_events =
        std::array{core::events::HypothesisEvent{*first}, core::events::HypothesisEvent{*second}};
    const auto two_body_query = projection->preview_hypothesis_events(two_body_events);
    ASSERT_TRUE(two_body_query) << (two_body_query ? "" : two_body_query.error().message);

    const auto stale = analysis::validate_analyzer_read_set_currentness(read_set, **two_body_query);
    ASSERT_FALSE(stale);
    EXPECT_EQ(stale.error().code, core::DiagnosticCode::conflict);
}

/// Verifies exact function rows detect absence and content changes without staling after unrelated model commits.
TEST(RuntimeInfrastructureTest, ProjectModelFunctionPartitionTracksExactRowAndIgnoresUnrelatedRows) {
    const core::ProjectId project_id{"model-row-currentness"};
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project_id);
    const core::Address entry{core::AddressSpaceId{"ram"}, 0x5100U};
    const core::contracts::ProjectModelPartition scope{core::contracts::ProjectModelPartitionKind::function_entry,
                                                       entry};
    const auto encoded_scope = core::contracts::encode_project_model_partition_key(scope);
    ASSERT_TRUE(encoded_scope) << (encoded_scope ? "" : encoded_scope.error().message);
    core::contracts::AnalyzerPartitionRead partition{core::contracts::AnalyzerPartitionKind::project_model,
                                                     *encoded_scope, "placeholder", true};

    const auto empty_view = projection->pinned_snapshot();
    const auto absent_token = analysis::current_analyzer_partition_fingerprint(partition, *empty_view);
    ASSERT_TRUE(absent_token) << (absent_token ? "" : absent_token.error().message);
    partition.content_fingerprint = *absent_token;
    core::contracts::AnalyzerReadSet read_set;
    read_set.partitions.push_back(partition);
    EXPECT_TRUE(analysis::validate_analyzer_read_set_currentness(read_set, *empty_view));

    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{"test-function-5100"}, entry};
    function.name = "FUN_5100";
    function.analysis_status = "decoded";
    function.body.add(core::AddressRange{entry, core::Address{entry.space, entry.offset + 1U}});
    const auto function_event = core::events::function_state_changed(
        project_id, function, core::CorrelationId{"model-row-currentness"}, "test");
    ASSERT_TRUE(projection->apply(make_projection_test_envelope(function_event, 1U, "function-row-one")));
    const auto function_view = projection->pinned_snapshot();
    const auto stale_absent = analysis::validate_analyzer_read_set_currentness(read_set, *function_view);
    ASSERT_FALSE(stale_absent);
    EXPECT_EQ(stale_absent.error().code, core::DiagnosticCode::conflict);

    const auto present_token = analysis::current_analyzer_partition_fingerprint(partition, *function_view);
    ASSERT_TRUE(present_token) << (present_token ? "" : present_token.error().message);
    read_set.partitions.front().content_fingerprint = *present_token;
    EXPECT_TRUE(analysis::validate_analyzer_read_set_currentness(read_set, *function_view));

    core::Instruction unrelated_instruction;
    unrelated_instruction.key =
        core::InstructionKey{core::EntityId{"instruction-5200"}, core::Address{entry.space, entry.offset + 0x100U}};
    unrelated_instruction.length = 1U;
    unrelated_instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0x90U}};
    unrelated_instruction.mnemonic = "nop";
    unrelated_instruction.assembly = "nop";
    const auto unrelated_event = core::events::listing_state_changed(project_id, unrelated_instruction,
                                                                     core::CorrelationId{"model-row-currentness"});
    ASSERT_TRUE(projection->apply(make_projection_test_envelope(unrelated_event, 2U, "unrelated-row-two")));
    const auto unrelated_view = projection->pinned_snapshot();
    EXPECT_TRUE(analysis::validate_analyzer_read_set_currentness(read_set, *unrelated_view));
    // Pinned snapshots retain the original absence even after the live projection gains the row.
    EXPECT_TRUE(analysis::validate_analyzer_read_set_currentness(
        core::contracts::AnalyzerReadSet{
            {},
            {core::contracts::AnalyzerPartitionRead{core::contracts::AnalyzerPartitionKind::project_model,
                                                    *encoded_scope, *absent_token, true}}},
        *empty_view));

    function.name = "FUN_5100_renamed";
    const auto changed_event = core::events::function_state_changed(
        project_id, function, core::CorrelationId{"model-row-currentness"}, "test");
    ASSERT_TRUE(projection->apply(make_projection_test_envelope(changed_event, 3U, "function-row-three")));
    const auto changed_view = projection->pinned_snapshot();
    const auto stale_content = analysis::validate_analyzer_read_set_currentness(read_set, *changed_view);
    ASSERT_FALSE(stale_content);
    EXPECT_EQ(stale_content.error().code, core::DiagnosticCode::conflict);
}

/// Verifies exact instruction rows distinguish absence, bytes, and semantics while ignoring other addresses.
TEST(RuntimeInfrastructureTest, ProjectModelInstructionPartitionTracksExactRowContent) {
    const core::ProjectId project_id{"instruction-row-currentness"};
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project_id);
    const core::Address address{core::AddressSpaceId{"ram"}, 0x6200U};
    const core::contracts::ProjectModelPartition scope{core::contracts::ProjectModelPartitionKind::instruction_address,
                                                       address};
    const auto encoded_scope = core::contracts::encode_project_model_partition_key(scope);
    ASSERT_TRUE(encoded_scope) << (encoded_scope ? "" : encoded_scope.error().message);
    core::contracts::AnalyzerPartitionRead partition{core::contracts::AnalyzerPartitionKind::project_model,
                                                     *encoded_scope, "placeholder", true};
    const auto empty_view = projection->pinned_snapshot();
    const auto absent_token = analysis::current_analyzer_partition_fingerprint(partition, *empty_view);
    ASSERT_TRUE(absent_token) << (absent_token ? "" : absent_token.error().message);
    partition.content_fingerprint = *absent_token;
    core::contracts::AnalyzerReadSet read_set;
    read_set.partitions.push_back(partition);

    core::Instruction other;
    other.key =
        core::InstructionKey{core::EntityId{"instruction-6300"}, core::Address{address.space, address.offset + 0x100U}};
    other.length = 1U;
    other.bytes = core::Bytes{std::vector<std::uint8_t>{0x90U}};
    other.mnemonic = "nop";
    other.assembly = "nop";
    const auto other_event =
        core::events::listing_state_changed(project_id, other, core::CorrelationId{"instruction-row-currentness"});
    ASSERT_TRUE(projection->apply(make_projection_test_envelope(other_event, 1U, "other-instruction-one")));
    EXPECT_TRUE(analysis::validate_analyzer_read_set_currentness(read_set, *projection->pinned_snapshot()));

    core::Instruction target = other;
    target.key = core::InstructionKey{core::EntityId{"instruction-6200"}, address};
    target.bytes = core::Bytes{std::vector<std::uint8_t>{0x48U, 0x89U}};
    target.length = 2U;
    target.mnemonic = "mov";
    target.assembly = "mov rax, rbx";
    const auto target_event =
        core::events::listing_state_changed(project_id, target, core::CorrelationId{"instruction-row-currentness"});
    ASSERT_TRUE(projection->apply(make_projection_test_envelope(target_event, 2U, "target-instruction-two")));
    const auto target_view = projection->pinned_snapshot();
    const auto stale_absent = analysis::validate_analyzer_read_set_currentness(read_set, *target_view);
    ASSERT_FALSE(stale_absent);
    EXPECT_EQ(stale_absent.error().code, core::DiagnosticCode::conflict);

    const auto present_token = analysis::current_analyzer_partition_fingerprint(partition, *target_view);
    ASSERT_TRUE(present_token) << (present_token ? "" : present_token.error().message);
    read_set.partitions.front().content_fingerprint = *present_token;
    EXPECT_TRUE(analysis::validate_analyzer_read_set_currentness(read_set, *target_view));
    target.assembly = "mov rax, rcx";
    const auto changed_event =
        core::events::listing_state_changed(project_id, target, core::CorrelationId{"instruction-row-currentness"});
    ASSERT_TRUE(projection->apply(make_projection_test_envelope(changed_event, 3U, "target-instruction-three")));
    const auto changed_view = projection->pinned_snapshot();
    const auto stale_content = analysis::validate_analyzer_read_set_currentness(read_set, *changed_view);
    ASSERT_FALSE(stale_content);
    EXPECT_EQ(stale_content.error().code, core::DiagnosticCode::conflict);
}

/// Verifies project-model scope keys round-trip exactly and reject malformed or non-canonical address spellings.
TEST(RuntimeInfrastructureTest, ProjectModelPartitionKeysAreVersionedAndCanonical) {
    const core::contracts::ProjectModelPartition scope{core::contracts::ProjectModelPartitionKind::instruction_address,
                                                       core::Address{core::AddressSpaceId{"overlay:ram"}, 0xA123U}};
    const auto encoded = core::contracts::encode_project_model_partition_key(scope);
    ASSERT_TRUE(encoded) << (encoded ? "" : encoded.error().message);
    const auto decoded = core::contracts::decode_project_model_partition_key(*encoded);
    ASSERT_TRUE(decoded) << (decoded ? "" : decoded.error().message);
    EXPECT_EQ(*decoded, scope);
    EXPECT_FALSE(core::contracts::decode_project_model_partition_key("project-model-partition.v1"));
    EXPECT_FALSE(core::contracts::decode_project_model_partition_key("project-model-partition.v1"
                                                                     "19:instruction-address3:ram04:4123"));
    EXPECT_FALSE(core::contracts::decode_project_model_partition_key("project-model-partition.v1"
                                                                     "19:instruction-address3:ram5:04123"));
}

/// Verifies range sets, including an empty range set, and reference sources have distinct canonical project-model keys
/// with exact address scope.
TEST(RuntimeInfrastructureTest, ProjectModelScopedPartitionKeysRoundTripAndRejectAliases) {
    const core::contracts::ProjectModelPartition empty_range_scope{
        core::contracts::ProjectModelPartitionKind::instruction_range, core::Address{}, {}};
    const auto empty_range_key = core::contracts::encode_project_model_partition_key(empty_range_scope);
    ASSERT_TRUE(empty_range_key) << (empty_range_key ? "" : empty_range_key.error().message);
    const auto decoded_empty_range = core::contracts::decode_project_model_partition_key(*empty_range_key);
    ASSERT_TRUE(decoded_empty_range) << (decoded_empty_range ? "" : decoded_empty_range.error().message);
    EXPECT_EQ(*decoded_empty_range, empty_range_scope);

    core::AddressRangeSet ranges;
    ranges.add(core::AddressRange{core::Address{core::AddressSpaceId{"ram"}, 0x7000U},
                                  core::Address{core::AddressSpaceId{"ram"}, 0x700fU}});
    ranges.add(core::AddressRange{core::Address{core::AddressSpaceId{"ram"}, 0x7020U},
                                  core::Address{core::AddressSpaceId{"ram"}, 0x702fU}});
    const core::contracts::ProjectModelPartition range_scope{
        core::contracts::ProjectModelPartitionKind::instruction_range, core::Address{}, ranges.ranges()};
    const auto range_key = core::contracts::encode_project_model_partition_key(range_scope);
    ASSERT_TRUE(range_key) << (range_key ? "" : range_key.error().message);
    const auto decoded_range = core::contracts::decode_project_model_partition_key(*range_key);
    ASSERT_TRUE(decoded_range) << (decoded_range ? "" : decoded_range.error().message);
    EXPECT_EQ(*decoded_range, range_scope);

    const core::contracts::ProjectModelPartition reference_scope{
        core::contracts::ProjectModelPartitionKind::references_from,
        core::Address{core::AddressSpaceId{"ram"}, 0x7008U}};
    const auto reference_key = core::contracts::encode_project_model_partition_key(reference_scope);
    ASSERT_TRUE(reference_key) << (reference_key ? "" : reference_key.error().message);
    const auto decoded_reference = core::contracts::decode_project_model_partition_key(*reference_key);
    ASSERT_TRUE(decoded_reference) << (decoded_reference ? "" : decoded_reference.error().message);
    EXPECT_EQ(*decoded_reference, reference_scope);
    EXPECT_NE(*range_key, *reference_key);

    auto non_normalized = range_scope;
    non_normalized.ranges.push_back(core::AddressRange{core::Address{core::AddressSpaceId{"ram"}, 0x7008U},
                                                       core::Address{core::AddressSpaceId{"ram"}, 0x7010U}});
    EXPECT_FALSE(core::contracts::encode_project_model_partition_key(non_normalized));
    EXPECT_FALSE(core::contracts::decode_project_model_partition_key(*range_key + "x"));
}

/// Verifies instruction-range currentness tracks membership and content while ignoring instructions outside its ranges.
TEST(RuntimeInfrastructureTest, ProjectModelInstructionRangeTracksMembershipContentAndIsolation) {
    const core::ProjectId project_id{"instruction-range-currentness"};
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project_id);
    const core::AddressRange range{core::Address{core::AddressSpaceId{"ram"}, 0x7000U},
                                   core::Address{core::AddressSpaceId{"ram"}, 0x70ffU}};
    const core::contracts::ProjectModelPartition scope{
        core::contracts::ProjectModelPartitionKind::instruction_range, core::Address{}, {range}};
    const auto encoded_scope = core::contracts::encode_project_model_partition_key(scope);
    ASSERT_TRUE(encoded_scope) << (encoded_scope ? "" : encoded_scope.error().message);
    core::contracts::AnalyzerPartitionRead partition{core::contracts::AnalyzerPartitionKind::project_model,
                                                     *encoded_scope, "placeholder", true};
    const auto empty_view = projection->pinned_snapshot();
    const auto absent_token = analysis::current_analyzer_partition_fingerprint(partition, *empty_view);
    ASSERT_TRUE(absent_token) << (absent_token ? "" : absent_token.error().message);
    core::contracts::AnalyzerReadSet read_set{{}, {partition}};
    read_set.partitions.front().content_fingerprint = *absent_token;
    EXPECT_TRUE(analysis::validate_analyzer_read_set_currentness(read_set, *empty_view));

    // Empty range sets are valid negative reads, so their page and fingerprint remain empty even when unrelated
    // instructions are later added.
    const core::contracts::ProjectModelPartition empty_scope{
        core::contracts::ProjectModelPartitionKind::instruction_range, core::Address{}, {}};
    const auto empty_page = empty_view->project_model_partition_page(empty_scope, 0U, 64U);
    ASSERT_TRUE(empty_page) << (empty_page ? "" : empty_page.error().message);
    EXPECT_EQ(empty_page->total_count, 0U);
    EXPECT_TRUE(std::holds_alternative<std::vector<core::Instruction>>(empty_page->rows));
    const auto empty_scope_key = core::contracts::encode_project_model_partition_key(empty_scope);
    ASSERT_TRUE(empty_scope_key) << (empty_scope_key ? "" : empty_scope_key.error().message);
    const core::contracts::AnalyzerPartitionRead empty_partition{core::contracts::AnalyzerPartitionKind::project_model,
                                                                 *empty_scope_key, "placeholder", true};
    const auto empty_scope_token = analysis::current_analyzer_partition_fingerprint(empty_partition, *empty_view);
    ASSERT_TRUE(empty_scope_token) << (empty_scope_token ? "" : empty_scope_token.error().message);

    core::Instruction unrelated;
    unrelated.key = core::InstructionKey{core::EntityId{"instruction-outside-range"},
                                         core::Address{range.start.space, range.end.offset + 1U}};
    unrelated.length = 1U;
    unrelated.bytes = core::Bytes{std::vector<std::uint8_t>{0x90U}};
    unrelated.mnemonic = "nop";
    unrelated.assembly = "nop";
    ASSERT_TRUE(projection->apply(make_projection_test_envelope(
        core::events::listing_state_changed(project_id, unrelated, core::CorrelationId{"range-currentness"}), 1U,
        "range-unrelated-instruction")));
    EXPECT_TRUE(analysis::validate_analyzer_read_set_currentness(read_set, *projection->pinned_snapshot()));
    const core::contracts::AnalyzerReadSet empty_range_read{
        {}, {{empty_partition.kind, *empty_scope_key, *empty_scope_token, true}}};
    EXPECT_TRUE(analysis::validate_analyzer_read_set_currentness(empty_range_read, *projection->pinned_snapshot()));

    core::Instruction target = unrelated;
    target.key = core::InstructionKey{core::EntityId{"instruction-in-range"},
                                      core::Address{range.start.space, range.start.offset + 4U}};
    target.bytes = core::Bytes{std::vector<std::uint8_t>{0x48U, 0x89U}};
    target.length = 2U;
    target.mnemonic = "mov";
    target.assembly = "mov rax, rbx";
    ASSERT_TRUE(projection->apply(make_projection_test_envelope(
        core::events::listing_state_changed(project_id, target, core::CorrelationId{"range-currentness"}), 2U,
        "range-target-instruction")));
    const auto target_view = projection->pinned_snapshot();
    const auto stale_membership = analysis::validate_analyzer_read_set_currentness(read_set, *target_view);
    ASSERT_FALSE(stale_membership);
    EXPECT_EQ(stale_membership.error().code, core::DiagnosticCode::conflict);

    const auto target_token = analysis::current_analyzer_partition_fingerprint(partition, *target_view);
    ASSERT_TRUE(target_token) << (target_token ? "" : target_token.error().message);
    read_set.partitions.front().content_fingerprint = *target_token;
    EXPECT_TRUE(analysis::validate_analyzer_read_set_currentness(read_set, *target_view));
    target.assembly = "mov rax, rcx";
    ASSERT_TRUE(projection->apply(make_projection_test_envelope(
        core::events::listing_state_changed(project_id, target, core::CorrelationId{"range-currentness"}), 3U,
        "range-edited-instruction")));
    const auto stale_content =
        analysis::validate_analyzer_read_set_currentness(read_set, *projection->pinned_snapshot());
    ASSERT_FALSE(stale_content);
    EXPECT_EQ(stale_content.error().code, core::DiagnosticCode::conflict);
    const core::contracts::AnalyzerReadSet original_read{{}, {{partition.kind, *encoded_scope, *absent_token, true}}};
    EXPECT_TRUE(analysis::validate_analyzer_read_set_currentness(original_read, *empty_view));
}

/// Verifies range pages stay bounded across the 64-row boundary and reject inconsistent provider page shapes.
TEST(RuntimeInfrastructureTest, ProjectModelInstructionRangePagesAreBoundedAndValidated) {
    constexpr std::size_t instruction_count{70U};
    const core::ProjectId project_id{"instruction-range-pages"};
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project_id);
    std::vector<core::events::EventEnvelope> events;
    events.reserve(instruction_count);
    for (std::size_t index = 0U; index < instruction_count; ++index) {
        core::Instruction instruction;
        const auto offset = 0x8000U + index;
        instruction.key = core::InstructionKey{core::EntityId{"range-page-" + std::to_string(index)},
                                               core::Address{core::AddressSpaceId{"ram"}, offset}};
        instruction.length = 1U;
        instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0x90U}};
        instruction.mnemonic = "nop";
        instruction.assembly = "nop";
        events.push_back(make_projection_test_envelope(
            core::events::listing_state_changed(project_id, instruction, core::CorrelationId{"range-pages"}),
            index + 1U, "range-page-event-" + std::to_string(index)));
    }
    ASSERT_TRUE(projection->apply_batch(events));
    const core::contracts::ProjectModelPartition scope{
        core::contracts::ProjectModelPartitionKind::instruction_range,
        core::Address{},
        {core::AddressRange{core::Address{core::AddressSpaceId{"ram"}, 0x8000U},
                            core::Address{core::AddressSpaceId{"ram"}, 0x80ffU}}}};
    const auto query = projection->pinned_snapshot();
    const auto first_page = query->project_model_partition_page(scope, 0U, 64U);
    ASSERT_TRUE(first_page) << (first_page ? "" : first_page.error().message);
    EXPECT_EQ(first_page->total_count, instruction_count);
    EXPECT_EQ(std::get<std::vector<core::Instruction>>(first_page->rows).size(), 64U);
    ASSERT_TRUE(core::contracts::validate_project_model_partition_page(*first_page, scope.kind, 0U, 64U));
    const auto second_page = query->project_model_partition_page(scope, 64U, 64U);
    ASSERT_TRUE(second_page) << (second_page ? "" : second_page.error().message);
    EXPECT_EQ(std::get<std::vector<core::Instruction>>(second_page->rows).size(), 6U);
    ASSERT_TRUE(
        core::contracts::validate_project_model_partition_page(*second_page, scope.kind, 64U, 64U, instruction_count));
    auto malformed = *second_page;
    malformed.total_count += 1U;
    EXPECT_FALSE(
        core::contracts::validate_project_model_partition_page(malformed, scope.kind, 64U, 64U, instruction_count));

    const auto encoded_scope = core::contracts::encode_project_model_partition_key(scope);
    ASSERT_TRUE(encoded_scope);
    const core::contracts::AnalyzerPartitionRead partition{core::contracts::AnalyzerPartitionKind::project_model,
                                                           *encoded_scope, "placeholder", true};
    const auto token = analysis::current_analyzer_partition_fingerprint(partition, *query);
    EXPECT_TRUE(token) << (token ? "" : token.error().message);
}

/// Verifies range and source-address providers reject oversized scopes before copying a partial page.
TEST(RuntimeInfrastructureTest, ProjectModelScopedPartitionPagesRejectOversizedQueries) {
    constexpr std::size_t oversized_count{core::contracts::maximum_project_model_partition_rows + 1U};
    std::shared_mutex mutex;
    core::Revision revision{};
    std::map<std::string, std::uint64_t> modified_at;
    std::map<core::Address, core::Instruction> instructions;
    std::map<core::Address, core::FunctionSnapshot> functions;
    std::map<core::EntityId, core::MemoryRegion> regions;
    std::map<core::EntityId, core::Symbol> symbols;
    std::vector<core::Reference> references;
    const core::Address source{core::AddressSpaceId{"ram"}, 0xA000U};
    for (std::size_t index = 0U; index < oversized_count; ++index) {
        const auto address = core::Address{source.space, source.offset + index};
        core::Instruction instruction;
        instruction.key =
            core::InstructionKey{core::EntityId{"over-limit-instruction-" + std::to_string(index)}, address};
        instructions.emplace(address, std::move(instruction));
        core::Reference reference;
        reference.id = core::EntityId{"over-limit-reference-" + std::to_string(index)};
        reference.source = source;
        references.push_back(std::move(reference));
    }
    std::map<std::string, core::DataTypeDescriptor> types;
    std::map<std::string, core::DataTypeFileBinding> type_files;
    const projections::software_model::query::QueryContext context{
        mutex, revision, modified_at, instructions, functions, regions, symbols, references, types, type_files};
    const core::contracts::ProjectModelPartition instruction_scope{
        core::contracts::ProjectModelPartitionKind::instruction_range,
        core::Address{},
        {core::AddressRange{source, core::Address{source.space, source.offset + oversized_count - 1U}}}};
    const auto instruction_page = projections::software_model::query::SoftwareModelQuery::partition_page(
        context, instruction_scope, 0U, core::contracts::maximum_project_model_enumeration_page_size);
    ASSERT_FALSE(instruction_page);
    EXPECT_EQ(instruction_page.error().code, core::DiagnosticCode::resource_unavailable);

    const core::contracts::ProjectModelPartition reference_scope{
        core::contracts::ProjectModelPartitionKind::references_from, source};
    const auto reference_page = projections::software_model::query::SoftwareModelQuery::partition_page(
        context, reference_scope, 0U, core::contracts::maximum_project_model_enumeration_page_size);
    ASSERT_FALSE(reference_page);
    EXPECT_EQ(reference_page.error().code, core::DiagnosticCode::resource_unavailable);
}

/// Verifies references-from keys and empty negative reads are isolated to the exact source address.
TEST(RuntimeInfrastructureTest, ProjectModelReferencesFromCurrentnessIsAddressScoped) {
    const core::ProjectId project_id{"references-from-currentness"};
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project_id);
    const core::Address source{core::AddressSpaceId{"ram"}, 0x9100U};
    const core::contracts::ProjectModelPartition scope{core::contracts::ProjectModelPartitionKind::references_from,
                                                       source};
    const auto encoded_scope = core::contracts::encode_project_model_partition_key(scope);
    ASSERT_TRUE(encoded_scope) << (encoded_scope ? "" : encoded_scope.error().message);
    const core::contracts::AnalyzerPartitionRead partition{core::contracts::AnalyzerPartitionKind::project_model,
                                                           *encoded_scope, "placeholder", true};
    const auto initial_view = projection->pinned_snapshot();
    const auto empty_token = analysis::current_analyzer_partition_fingerprint(partition, *initial_view);
    ASSERT_TRUE(empty_token) << (empty_token ? "" : empty_token.error().message);
    const core::contracts::AnalyzerReadSet read_set{{}, {{partition.kind, partition.stable_key, *empty_token, true}}};
    EXPECT_TRUE(analysis::validate_analyzer_read_set_currentness(read_set, *initial_view));
    const auto empty_page = initial_view->project_model_partition_page(scope, 0U, 64U);
    ASSERT_TRUE(empty_page) << (empty_page ? "" : empty_page.error().message);
    EXPECT_EQ(empty_page->total_count, 0U);
    ASSERT_TRUE(core::contracts::validate_project_model_partition_page(*empty_page, scope.kind, 0U, 64U));

    core::Instruction unrelated;
    unrelated.key = core::InstructionKey{core::EntityId{"references-unrelated-instruction"},
                                         core::Address{source.space, source.offset + 1U}};
    unrelated.length = 1U;
    unrelated.bytes = core::Bytes{std::vector<std::uint8_t>{0x90U}};
    unrelated.mnemonic = "nop";
    unrelated.assembly = "nop";
    ASSERT_TRUE(projection->apply(make_projection_test_envelope(
        core::events::listing_state_changed(project_id, unrelated, core::CorrelationId{"reference-source"}), 1U,
        "references-unrelated-event")));
    EXPECT_TRUE(analysis::validate_analyzer_read_set_currentness(read_set, *projection->pinned_snapshot()));
    const auto other_source_key = core::contracts::encode_project_model_partition_key(
        core::contracts::ProjectModelPartition{core::contracts::ProjectModelPartitionKind::references_from,
                                               core::Address{source.space, source.offset + 1U}});
    ASSERT_TRUE(other_source_key);
    EXPECT_NE(*encoded_scope, *other_source_key);

    // This projection currently has no reference-state event, so a synthetic query context verifies page behavior
    // for populated sources without claiming that production event replay can publish those rows yet.
    std::shared_mutex mutex;
    core::Revision revision{};
    std::map<std::string, std::uint64_t> modified_at;
    std::map<core::Address, core::Instruction> instructions;
    std::map<core::Address, core::FunctionSnapshot> functions;
    std::map<core::EntityId, core::MemoryRegion> regions;
    std::map<core::EntityId, core::Symbol> symbols;
    std::vector<core::Reference> references;
    core::Reference first;
    first.id = core::EntityId{"source-reference-one"};
    first.source = source;
    first.target = core::Address{source.space, source.offset + 0x20U};
    first.provenance = "operand 0";
    references.push_back(first);
    core::Reference second = first;
    second.id = core::EntityId{"source-reference-two"};
    second.target = core::Address{source.space, source.offset + 0x40U};
    references.push_back(second);
    core::Reference other_source = first;
    other_source.id = core::EntityId{"other-source-reference"};
    other_source.source = core::Address{source.space, source.offset + 1U};
    references.push_back(other_source);
    std::map<std::string, core::DataTypeDescriptor> types;
    std::map<std::string, core::DataTypeFileBinding> type_files;
    const projections::software_model::query::QueryContext context{
        mutex, revision, modified_at, instructions, functions, regions, symbols, references, types, type_files};
    const auto first_reference_page =
        projections::software_model::query::SoftwareModelQuery::partition_page(context, scope, 0U, 1U);
    ASSERT_TRUE(first_reference_page) << (first_reference_page ? "" : first_reference_page.error().message);
    EXPECT_EQ(first_reference_page->total_count, 2U);
    const auto first_reference_rows = std::get<std::vector<core::Reference>>(first_reference_page->rows);
    ASSERT_EQ(first_reference_rows.size(), 1U);
    EXPECT_EQ(first_reference_rows.front().id, first.id);
    const auto second_reference_page =
        projections::software_model::query::SoftwareModelQuery::partition_page(context, scope, 1U, 1U);
    ASSERT_TRUE(second_reference_page) << (second_reference_page ? "" : second_reference_page.error().message);
    const auto second_reference_rows = std::get<std::vector<core::Reference>>(second_reference_page->rows);
    ASSERT_EQ(second_reference_rows.size(), 1U);
    EXPECT_EQ(second_reference_rows.front().id, second.id);

    core::contracts::ProjectModelPartitionPage wrong_family{core::contracts::ProjectModelPartitionKind::references_from,
                                                            0U, 1U, std::vector<core::Instruction>{}};
    EXPECT_FALSE(core::contracts::validate_project_model_partition_page(
        wrong_family, core::contracts::ProjectModelPartitionKind::references_from, 0U, 1U));
}

/// Verifies whole-collection partition keys round-trip and reject non-canonical or unsupported scopes.
TEST(RuntimeInfrastructureTest, ProjectModelEnumerationKeysAreVersionedAndCanonical) {
    const std::vector<core::contracts::ProjectModelEnumerationKind> kinds{
        core::contracts::ProjectModelEnumerationKind::functions,
        core::contracts::ProjectModelEnumerationKind::instructions,
        core::contracts::ProjectModelEnumerationKind::data_objects,
        core::contracts::ProjectModelEnumerationKind::symbols,
        core::contracts::ProjectModelEnumerationKind::memory_regions,
        core::contracts::ProjectModelEnumerationKind::data_types,
        core::contracts::ProjectModelEnumerationKind::data_type_files};
    for (const auto kind : kinds) {
        const core::contracts::ProjectModelEnumeration enumeration{kind};
        const auto encoded = core::contracts::encode_project_model_enumeration_key(enumeration);
        ASSERT_TRUE(encoded) << (encoded ? "" : encoded.error().message);
        const auto decoded = core::contracts::decode_project_model_enumeration_key(*encoded);
        ASSERT_TRUE(decoded) << (decoded ? "" : decoded.error().message);
        EXPECT_EQ(*decoded, enumeration);
    }
    EXPECT_FALSE(core::contracts::decode_project_model_enumeration_key("project-model-enumeration.v1"));
    EXPECT_FALSE(core::contracts::decode_project_model_enumeration_key("project-model-enumeration.v101:functions"));
    EXPECT_FALSE(core::contracts::decode_project_model_enumeration_key("project-model-enumeration.v18:functionsx"));
    EXPECT_FALSE(core::contracts::decode_project_model_enumeration_key("project-model-enumeration.v18:unknowns"));
}

/// Verifies page providers copy stable bounded slices and the fingerprint consumes every row across page boundaries.
TEST(RuntimeInfrastructureTest, ProjectModelEnumerationPagesAreStableAndBounded) {
    constexpr std::size_t row_count{130U};
    const core::ProjectId project_id{"model-enumeration-pages"};
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project_id);
    std::vector<core::events::EventEnvelope> events;
    events.reserve(row_count);
    for (std::size_t index = 0U; index < row_count; ++index) {
        core::Symbol symbol;
        symbol.id = core::EntityId{"page-symbol-" + std::to_string(index)};
        symbol.name = "symbol-" + std::to_string(index);
        events.push_back(make_projection_test_envelope(
            core::events::symbol_state_changed(project_id, symbol, core::CorrelationId{"model-enumeration-pages"}),
            index + 1U, "page-symbol-event-" + std::to_string(index)));
    }
    ASSERT_TRUE(projection->apply_batch(events));
    const auto query = projection->pinned_snapshot();
    const core::contracts::ProjectModelEnumeration enumeration{core::contracts::ProjectModelEnumerationKind::symbols};
    std::size_t offset{};
    std::vector<std::string> observed_ids;
    while (true) {
        auto page = query->project_model_enumeration_page(enumeration, offset,
                                                          core::contracts::maximum_project_model_enumeration_page_size);
        ASSERT_TRUE(page) << (page ? "" : page.error().message);
        ASSERT_TRUE(core::contracts::validate_project_model_enumeration_page(
            *page, enumeration.kind, offset, core::contracts::maximum_project_model_enumeration_page_size,
            offset == 0U ? std::nullopt : std::optional<std::size_t>{row_count}));
        ASSERT_EQ(page->total_count, row_count);
        const auto* symbols = std::get_if<std::vector<core::Symbol>>(&page->rows);
        ASSERT_NE(symbols, nullptr);
        EXPECT_LE(symbols->size(), core::contracts::maximum_project_model_enumeration_page_size);
        for (const auto& symbol : *symbols)
            observed_ids.push_back(symbol.id.value());
        offset += symbols->size();
        if (offset == row_count)
            break;
        ASSERT_FALSE(symbols->empty());
    }
    ASSERT_EQ(observed_ids.size(), row_count);
    EXPECT_TRUE(std::ranges::is_sorted(observed_ids));

    const auto key = core::contracts::encode_project_model_enumeration_key(enumeration);
    ASSERT_TRUE(key) << (key ? "" : key.error().message);
    const core::contracts::AnalyzerPartitionRead read{core::contracts::AnalyzerPartitionKind::project_model, *key, "",
                                                      true};
    const auto fingerprint = analysis::current_analyzer_partition_fingerprint(read, *query);
    ASSERT_TRUE(fingerprint) << (fingerprint ? "" : fingerprint.error().message);
}

/// Verifies malformed page identity, counts, row variants, and limits fail closed before a fingerprint is trusted.
TEST(RuntimeInfrastructureTest, ProjectModelEnumerationPageValidatorRejectsMalformedResponses) {
    using Kind = core::contracts::ProjectModelEnumerationKind;
    using Page = core::contracts::ProjectModelEnumerationPage;
    constexpr std::size_t limit{2U};
    /// Builds the canonical two-symbol response used as the valid reference shape for malformed cases.
    const auto valid_page = [] {
        core::Symbol first;
        first.id = core::EntityId{"a"};
        core::Symbol second;
        second.id = core::EntityId{"b"};
        return Page{Kind::symbols, 0U, 2U, std::vector<core::Symbol>{first, second}};
    };
    const auto valid = valid_page();
    EXPECT_TRUE(core::contracts::validate_project_model_enumeration_page(valid, Kind::symbols, 0U, limit));

    auto wrong_kind = valid;
    wrong_kind.kind = Kind::functions;
    EXPECT_FALSE(core::contracts::validate_project_model_enumeration_page(wrong_kind, Kind::symbols, 0U, limit));
    EXPECT_FALSE(core::contracts::validate_project_model_enumeration_page(valid, Kind::symbols, 1U, limit));
    EXPECT_FALSE(core::contracts::validate_project_model_enumeration_page(valid, Kind::symbols, 0U, limit, 3U));

    auto wrong_variant = valid;
    wrong_variant.rows = std::vector<core::Instruction>{};
    EXPECT_FALSE(core::contracts::validate_project_model_enumeration_page(wrong_variant, Kind::symbols, 0U, limit));
    auto short_page = valid;
    std::get<std::vector<core::Symbol>>(short_page.rows).pop_back();
    EXPECT_FALSE(core::contracts::validate_project_model_enumeration_page(short_page, Kind::symbols, 0U, limit));
    EXPECT_FALSE(core::contracts::validate_project_model_enumeration_page(
        valid, Kind::symbols, 0U, core::contracts::maximum_project_model_enumeration_page_size + 1U));
}

/// Verifies collection membership/content currentness is scoped per model family and remains stable across unrelated
/// commits.
TEST(RuntimeInfrastructureTest, ProjectModelEnumerationTracksMembershipAndScopedRowChanges) {
    const core::ProjectId project_id{"model-enumeration-currentness"};
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project_id);
    const auto empty_view = projection->pinned_snapshot();
    const std::vector<core::contracts::ProjectModelEnumerationKind> kinds{
        core::contracts::ProjectModelEnumerationKind::functions,
        core::contracts::ProjectModelEnumerationKind::instructions,
        core::contracts::ProjectModelEnumerationKind::data_objects,
        core::contracts::ProjectModelEnumerationKind::symbols,
        core::contracts::ProjectModelEnumerationKind::memory_regions,
        core::contracts::ProjectModelEnumerationKind::data_types,
        core::contracts::ProjectModelEnumerationKind::data_type_files};
    std::map<core::contracts::ProjectModelEnumerationKind, core::contracts::AnalyzerPartitionRead> reads;
    for (const auto kind : kinds) {
        const auto key = core::contracts::encode_project_model_enumeration_key({kind});
        ASSERT_TRUE(key) << (key ? "" : key.error().message);
        core::contracts::AnalyzerPartitionRead read{core::contracts::AnalyzerPartitionKind::project_model, *key, "",
                                                    true};
        const auto token = analysis::current_analyzer_partition_fingerprint(read, *empty_view);
        ASSERT_TRUE(token) << (token ? "" : token.error().message);
        read.content_fingerprint = *token;
        reads.emplace(kind, std::move(read));
    }

    // This helper validates a single collection so one stale family cannot hide another family's result.
    const auto is_current = [&](core::contracts::ProjectModelEnumerationKind kind,
                                const core::contracts::IProjectQuery& query) {
        core::contracts::AnalyzerReadSet read_set{{}, {reads.at(kind)}};
        return analysis::validate_analyzer_read_set_currentness(read_set, query).has_value();
    };
    core::FunctionSnapshot function;
    function.key =
        core::FunctionKey{core::EntityId{"enum-function"}, core::Address{core::AddressSpaceId{"ram"}, 0x8100U}};
    function.name = "FUN_8100";
    function.analysis_status = "decoded";
    function.body.add(core::AddressRange{function.key.entry,
                                         core::Address{function.key.entry.space, function.key.entry.offset + 1U}});
    core::Instruction instruction;
    instruction.key =
        core::InstructionKey{core::EntityId{"enum-instruction"}, core::Address{core::AddressSpaceId{"ram"}, 0x8200U}};
    instruction.length = 1U;
    instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0x90U}};
    instruction.mnemonic = "nop";
    instruction.assembly = "nop";
    core::Symbol symbol;
    symbol.id = core::EntityId{"enum-symbol"};
    symbol.address = function.key.entry;
    symbol.name = "initial-name";
    core::MemoryRegion region;
    region.id = core::EntityId{"enum-region"};
    region.range = core::AddressRange{function.key.entry,
                                      core::Address{function.key.entry.space, function.key.entry.offset + 0x20U}};
    region.name = "image-region";
    region.permissions.readable = true;
    core::DataTypeDescriptor type;
    type.id = "enum-type";
    type.name = "EnumType";
    type.kind = core::DataTypeKind::structure;
    type.size = 4U;
    type.alignment = 4U;
    core::DataTypeFileBinding type_file;
    type_file.id = "enum-type-file";
    type_file.relative_path = "types/enum-type.h";
    type_file.type_ids = {type.id};
    std::vector<core::events::EventEnvelope> events;
    events.push_back(make_projection_test_envelope(
        core::events::function_state_changed(project_id, function, core::CorrelationId{"enum-currentness"}, "test"), 1U,
        "enum-function-one"));
    events.push_back(make_projection_test_envelope(
        core::events::listing_state_changed(project_id, instruction, core::CorrelationId{"enum-currentness"}), 2U,
        "enum-instruction-two"));
    events.push_back(make_projection_test_envelope(
        core::events::symbol_state_changed(project_id, symbol, core::CorrelationId{"enum-currentness"}), 3U,
        "enum-symbol-three"));
    events.push_back(make_projection_test_envelope(
        core::events::memory_state_changed(project_id, region, core::CorrelationId{"enum-currentness"}), 4U,
        "enum-region-four"));
    events.push_back(make_projection_test_envelope(
        core::events::type_state_changed(project_id, type, core::CorrelationId{"enum-currentness"}), 5U,
        "enum-type-five"));
    events.push_back(make_projection_test_envelope(
        core::events::type_file_state_changed(project_id, type_file, core::CorrelationId{"enum-currentness"}), 6U,
        "enum-type-file-six"));
    ASSERT_TRUE(projection->apply_batch(events));
    const auto populated_view = projection->pinned_snapshot();
    for (const auto kind : kinds)
        EXPECT_EQ(is_current(kind, *populated_view), kind == core::contracts::ProjectModelEnumerationKind::data_objects)
            << "Collection membership changed unexpectedly for kind " << std::to_underlying(kind);
    // The original empty snapshot must remain an immutable view even after all live collections were populated.
    for (const auto kind : kinds)
        EXPECT_TRUE(is_current(kind, *empty_view));

    // Capture new complete tokens before changing one row at a time so each assertion isolates collection scope.
    for (auto& [kind, read] : reads) {
        const auto token = analysis::current_analyzer_partition_fingerprint(read, *populated_view);
        ASSERT_TRUE(token) << (token ? "" : token.error().message);
        read.content_fingerprint = *token;
    }
    function.name = "FUN_8100_renamed";
    const auto renamed_function = core::events::function_state_changed(
        project_id, function, core::CorrelationId{"enum-currentness"}, "test", "function-rename-7");
    ASSERT_TRUE(projection->apply(make_projection_test_envelope(renamed_function, 7U, "enum-function-seven")));
    const auto renamed_view = projection->pinned_snapshot();
    for (const auto kind : kinds)
        EXPECT_EQ(is_current(kind, *renamed_view), kind != core::contracts::ProjectModelEnumerationKind::functions);

    // A symbol update is visible only to the symbol enumeration, despite advancing the global project revision.
    symbol.name = "renamed-symbol";
    ASSERT_TRUE(projection->apply(make_projection_test_envelope(
        core::events::symbol_state_changed(project_id, symbol, core::CorrelationId{"enum-currentness"}), 8U,
        "enum-symbol-eight")));
    const auto renamed_symbol_view = projection->pinned_snapshot();
    for (const auto kind : kinds)
        EXPECT_EQ(is_current(kind, *renamed_symbol_view),
                  kind != core::contracts::ProjectModelEnumerationKind::functions &&
                      kind != core::contracts::ProjectModelEnumerationKind::symbols);

    // Removing a type also removes its generated-file membership, so both corresponding enumeration reads stale.
    for (auto& [kind, read] : reads) {
        const auto token = analysis::current_analyzer_partition_fingerprint(read, *renamed_symbol_view);
        ASSERT_TRUE(token) << (token ? "" : token.error().message);
        read.content_fingerprint = *token;
    }
    ASSERT_TRUE(projection->apply(make_projection_test_envelope(
        core::events::type_removed(project_id, type.id, core::CorrelationId{"enum-currentness"}), 9U,
        "enum-type-removed-nine")));
    const auto removed_type_view = projection->pinned_snapshot();
    for (const auto kind : kinds)
        EXPECT_EQ(is_current(kind, *removed_type_view),
                  kind != core::contracts::ProjectModelEnumerationKind::data_types &&
                      kind != core::contracts::ProjectModelEnumerationKind::data_type_files);
}

/// Verifies complete collection fingerprints fail closed at both row-count and individual-row byte limits.
TEST(RuntimeInfrastructureTest, ProjectModelEnumerationRejectsOverBudgetCollectionsAndRows) {
    constexpr std::size_t row_limit_plus_one{4097U};
    const core::ProjectId project_id{"model-enumeration-budget"};
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project_id);
    std::vector<core::events::EventEnvelope> events;
    events.reserve(row_limit_plus_one);
    for (std::size_t index = 0; index < row_limit_plus_one; ++index) {
        core::Symbol symbol;
        symbol.id = core::EntityId{"budget-symbol-" + std::to_string(index)};
        symbol.name = "symbol-" + std::to_string(index);
        events.push_back(make_projection_test_envelope(
            core::events::symbol_state_changed(project_id, symbol, core::CorrelationId{"model-enumeration-budget"}),
            index + 1U, "budget-symbol-event-" + std::to_string(index)));
    }
    ASSERT_TRUE(projection->apply_batch(events));
    const auto oversized_page_query = projection->pinned_snapshot();
    auto first_bounded_page = oversized_page_query->project_model_enumeration_page(
        {core::contracts::ProjectModelEnumerationKind::symbols}, 0U,
        core::contracts::maximum_project_model_enumeration_page_size);
    ASSERT_TRUE(first_bounded_page) << (first_bounded_page ? "" : first_bounded_page.error().message);
    ASSERT_EQ(first_bounded_page->total_count, row_limit_plus_one);
    ASSERT_EQ(std::get<std::vector<core::Symbol>>(first_bounded_page->rows).size(),
              core::contracts::maximum_project_model_enumeration_page_size);
    const auto symbols_key =
        core::contracts::encode_project_model_enumeration_key({core::contracts::ProjectModelEnumerationKind::symbols});
    ASSERT_TRUE(symbols_key) << (symbols_key ? "" : symbols_key.error().message);
    core::contracts::AnalyzerPartitionRead symbols_read{core::contracts::AnalyzerPartitionKind::project_model,
                                                        *symbols_key, "", true};
    const auto too_many = analysis::current_analyzer_partition_fingerprint(symbols_read, *oversized_page_query);
    ASSERT_FALSE(too_many);
    EXPECT_EQ(too_many.error().code, core::DiagnosticCode::resource_unavailable);

    auto oversized_projection =
        std::make_shared<projections::SoftwareModelProjection>(core::ProjectId{"model-enumeration-row-budget"});
    core::Symbol oversized_symbol;
    oversized_symbol.id = core::EntityId{"oversized-symbol"};
    oversized_symbol.name = std::string(256U * 1024U, 'x');
    ASSERT_TRUE(oversized_projection->apply(make_projection_test_envelope(
        core::events::symbol_state_changed(core::ProjectId{"model-enumeration-row-budget"}, oversized_symbol,
                                           core::CorrelationId{"model-enumeration-row-budget"}),
        1U, "oversized-symbol-one")));
    const auto too_large =
        analysis::current_analyzer_partition_fingerprint(symbols_read, *oversized_projection->pinned_snapshot());
    ASSERT_FALSE(too_large);
    EXPECT_EQ(too_large.error().code, core::DiagnosticCode::resource_unavailable);

    // Keep each row below its individual cap while forcing the combined canonical collection over 16 MiB.
    constexpr std::size_t aggregate_limit_row_count{66U};
    const core::ProjectId aggregate_project{"model-enumeration-aggregate-budget"};
    auto aggregate_projection = std::make_shared<projections::SoftwareModelProjection>(aggregate_project);
    std::vector<core::events::EventEnvelope> aggregate_events;
    aggregate_events.reserve(aggregate_limit_row_count);
    for (std::size_t index = 0; index < aggregate_limit_row_count; ++index) {
        core::Symbol symbol;
        symbol.id = core::EntityId{"aggregate-budget-symbol-" + std::to_string(index)};
        symbol.name = std::string(252U * 1024U, static_cast<char>('a' + (index % 26U)));
        aggregate_events.push_back(make_projection_test_envelope(
            core::events::symbol_state_changed(aggregate_project, symbol,
                                               core::CorrelationId{"model-enumeration-aggregate-budget"}),
            index + 1U, "aggregate-budget-event-" + std::to_string(index)));
    }
    ASSERT_TRUE(aggregate_projection->apply_batch(aggregate_events));
    const auto aggregate_limit =
        analysis::current_analyzer_partition_fingerprint(symbols_read, *aggregate_projection->pinned_snapshot());
    ASSERT_FALSE(aggregate_limit);
    EXPECT_EQ(aggregate_limit.error().code, core::DiagnosticCode::resource_unavailable);
}

/// Verifies field-query partition keys preserve semantic inputs while ignoring page-only pagination details.
TEST(RuntimeInfrastructureTest, StructFieldPartitionKeysRoundTripTargetsAndIgnorePagination) {
    core::StructFieldQueryOptions options;
    options.scope = core::ScopeRef{"resource:field-partition"};
    options.condition_context = core::ConditionContextRef{"call-context:entry"};
    options.maximum_type_states = 2048U;
    options.maximum_routes_per_type = 12U;
    options.maximum_context_roots = 16U;
    options.allow_context_composition = true;
    const std::vector<core::StructFieldQueryTarget> targets{
        core::TypeOccurrenceRef{core::SubjectRef{"type:partition"}, core::TypeInterpretationLevel::pointee},
        core::HypothesisId{"hypothesis:abi-endpoint"}, core::NodeRef{core::HypothesisId{"hypothesis:dfg"}, 0x42U}};

    for (const auto& target : targets) {
        options.offset = 7U;
        options.limit = 9U;
        const core::contracts::StructFieldQueryPartition partition{target, options};
        const auto encoded = core::contracts::encode_struct_field_query_partition_key(partition);
        ASSERT_TRUE(encoded) << (encoded ? "" : encoded.error().message);
        const auto decoded = core::contracts::decode_struct_field_query_partition_key(*encoded);
        ASSERT_TRUE(decoded) << (decoded ? "" : decoded.error().message);
        EXPECT_EQ(decoded->target, target);
        EXPECT_EQ(decoded->options.scope, options.scope);
        EXPECT_EQ(decoded->options.condition_context, options.condition_context);
        EXPECT_EQ(decoded->options.maximum_type_states, options.maximum_type_states);
        EXPECT_EQ(decoded->options.maximum_routes_per_type, options.maximum_routes_per_type);
        EXPECT_EQ(decoded->options.maximum_context_roots, options.maximum_context_roots);
        EXPECT_EQ(decoded->options.allow_context_composition, options.allow_context_composition);
        EXPECT_EQ(decoded->options.offset, 0U);
        EXPECT_EQ(decoded->options.limit, 1U);

        auto first_page_options = options;
        first_page_options.offset = 0U;
        first_page_options.limit = 1U;
        const auto first_page_key = core::contracts::encode_struct_field_query_partition_key(
            core::contracts::StructFieldQueryPartition{target, first_page_options});
        ASSERT_TRUE(first_page_key) << (first_page_key ? "" : first_page_key.error().message);
        EXPECT_EQ(*encoded, *first_page_key);
        EXPECT_FALSE(core::contracts::decode_struct_field_query_partition_key(*encoded + "trailing"));
    }
}

/// Verifies membership tokens ignore support-only changes while evidence tokens and both tokens track added fields.
TEST(RuntimeInfrastructureTest, StructFieldPartitionCurrentnessTracksMembershipAndProofChanges) {
    auto projection = std::make_shared<projections::SoftwareModelProjection>(core::ProjectId{"field-currentness"});
    const core::ScopeRef scope{"resource:field-currentness"};
    const core::SubjectRef type_subject{"type:field-currentness"};
    const core::TypeOccurrenceRef target{type_subject, core::TypeInterpretationLevel::pointee};
    core::StructFieldQueryOptions options;
    options.scope = scope;
    const auto key = core::contracts::encode_struct_field_query_partition_key(
        core::contracts::StructFieldQueryPartition{target, options});
    ASSERT_TRUE(key) << (key ? "" : key.error().message);

    const auto field_a = core::create_struct_field_hypothesis_record(
        core::StructFieldHypothesisPayload{
            type_subject, 0x10U, 4U, std::nullopt, std::nullopt, core::GuardPrecision::exact, {}},
        scope);
    ASSERT_TRUE(field_a) << (field_a ? "" : field_a.error().message);
    const auto first_recipe = core::DerivationRecord::create(field_a->id, "field-currentness:first", {}, scope);
    const core::events::HypothesisSupportActivation first_activation{
        first_recipe.id, core::SupportActivationId{"field-currentness:first-active"}};
    const core::SubjectRef related_subject{"type:field-currentness-related"};
    const core::TypeOccurrenceRef related_type{related_subject, core::TypeInterpretationLevel::pointee};
    const auto related_field = core::create_struct_field_hypothesis_record(
        core::StructFieldHypothesisPayload{
            related_subject, 0x30U, 8U, std::nullopt, std::nullopt, core::GuardPrecision::exact, {}},
        scope);
    ASSERT_TRUE(related_field) << (related_field ? "" : related_field.error().message);
    const auto related_field_recipe =
        core::DerivationRecord::create(related_field->id, "field-currentness:related-field", {}, scope);
    const auto relation = core::create_same_type_hypothesis_record(
        core::SameTypeHypothesisPayload{target, related_type, std::nullopt, core::GuardPrecision::exact, {}}, scope);
    ASSERT_TRUE(relation) << (relation ? "" : relation.error().message);
    const auto route_recipe = core::DerivationRecord::create(relation->id, "field-currentness:route", {}, scope);
    std::vector<core::events::HypothesisEvent> first_events{
        *field_a,
        first_recipe,
        first_activation,
        *related_field,
        related_field_recipe,
        core::events::HypothesisSupportActivation{related_field_recipe.id,
                                                  core::SupportActivationId{"field-currentness:related-field-active"}},
        *relation,
        route_recipe,
        core::events::HypothesisSupportActivation{route_recipe.id,
                                                  core::SupportActivationId{"field-currentness:route-active"}}};
    const auto first_query = projection->preview_hypothesis_events(first_events);
    ASSERT_TRUE(first_query) << (first_query ? "" : first_query.error().message);

    core::contracts::AnalyzerPartitionRead membership_partition{
        core::contracts::AnalyzerPartitionKind::struct_field_enumeration, *key, "placeholder", true};
    core::contracts::AnalyzerPartitionRead evidence_partition{
        core::contracts::AnalyzerPartitionKind::struct_field_query, *key, "placeholder", true};
    const auto membership_token = analysis::current_analyzer_partition_fingerprint(membership_partition, **first_query);
    const auto evidence_token = analysis::current_analyzer_partition_fingerprint(evidence_partition, **first_query);
    ASSERT_TRUE(membership_token) << (membership_token ? "" : membership_token.error().message);
    ASSERT_TRUE(evidence_token) << (evidence_token ? "" : evidence_token.error().message);
    EXPECT_TRUE(membership_token->starts_with("struct-fields-enumeration-sha256-v1-"));
    EXPECT_TRUE(evidence_token->starts_with("struct-fields-readset-sha256-v1-"));
    membership_partition.content_fingerprint = *membership_token;
    evidence_partition.content_fingerprint = *evidence_token;
    core::contracts::AnalyzerReadSet membership_read_set;
    membership_read_set.partitions.push_back(membership_partition);
    core::contracts::AnalyzerReadSet evidence_read_set;
    evidence_read_set.partitions.push_back(evidence_partition);
    EXPECT_TRUE(analysis::validate_analyzer_read_set_currentness(membership_read_set, **first_query));
    EXPECT_TRUE(analysis::validate_analyzer_read_set_currentness(evidence_read_set, **first_query));

    const auto alternate_recipe =
        core::DerivationRecord::create(relation->id, "field-currentness:alternate-route-proof", {}, scope);
    first_events.emplace_back(alternate_recipe);
    first_events.emplace_back(core::events::HypothesisSupportActivation{
        alternate_recipe.id, core::SupportActivationId{"field-currentness:alternate-active"}});
    const auto support_changed_query = projection->preview_hypothesis_events(first_events);
    ASSERT_TRUE(support_changed_query) << (support_changed_query ? "" : support_changed_query.error().message);
    const auto same_membership_token =
        analysis::current_analyzer_partition_fingerprint(membership_partition, **support_changed_query);
    const auto changed_evidence_token =
        analysis::current_analyzer_partition_fingerprint(evidence_partition, **support_changed_query);
    ASSERT_TRUE(same_membership_token) << (same_membership_token ? "" : same_membership_token.error().message);
    ASSERT_TRUE(changed_evidence_token) << (changed_evidence_token ? "" : changed_evidence_token.error().message);
    EXPECT_EQ(*same_membership_token, *membership_token);
    EXPECT_NE(*changed_evidence_token, *evidence_token);
    EXPECT_TRUE(analysis::validate_analyzer_read_set_currentness(membership_read_set, **support_changed_query));
    const auto stale_evidence =
        analysis::validate_analyzer_read_set_currentness(evidence_read_set, **support_changed_query);
    ASSERT_FALSE(stale_evidence);
    EXPECT_EQ(stale_evidence.error().code, core::DiagnosticCode::conflict);

    const core::StructFieldHypothesisPayload second_payload{
        type_subject, 0x20U, 8U, std::nullopt, std::nullopt, core::GuardPrecision::exact, {}};
    const auto field_b = core::create_struct_field_hypothesis_record(second_payload, scope);
    ASSERT_TRUE(field_b) << (field_b ? "" : field_b.error().message);
    const auto second_recipe = core::DerivationRecord::create(field_b->id, "field-currentness:second", {}, scope);
    first_events.emplace_back(*field_b);
    first_events.emplace_back(second_recipe);
    first_events.emplace_back(core::events::HypothesisSupportActivation{
        second_recipe.id, core::SupportActivationId{"field-currentness:second-active"}});
    const auto membership_changed_query = projection->preview_hypothesis_events(first_events);
    ASSERT_TRUE(membership_changed_query) << (membership_changed_query ? "" : membership_changed_query.error().message);
    const auto stale_membership =
        analysis::validate_analyzer_read_set_currentness(membership_read_set, **membership_changed_query);
    ASSERT_FALSE(stale_membership);
    EXPECT_EQ(stale_membership.error().code, core::DiagnosticCode::conflict);
}

/// Verifies bounded SameType traversal cannot claim StructField currentness without a complete token.
TEST(RuntimeInfrastructureTest, StructFieldPartitionCurrentnessRejectsIncompleteTraversal) {
    auto projection =
        std::make_shared<projections::SoftwareModelProjection>(core::ProjectId{"field-budget-currentness"});
    const core::ScopeRef scope{"resource:field-budget-currentness"};
    const core::TypeOccurrenceRef source{core::SubjectRef{"type:field-budget-source"},
                                         core::TypeInterpretationLevel::pointee};
    const core::TypeOccurrenceRef related{core::SubjectRef{"type:field-budget-related"},
                                          core::TypeInterpretationLevel::pointee};
    const auto field = core::create_struct_field_hypothesis_record(
        core::StructFieldHypothesisPayload{
            related.subject, 0x18U, 4U, std::nullopt, std::nullopt, core::GuardPrecision::exact, {}},
        scope);
    ASSERT_TRUE(field) << (field ? "" : field.error().message);
    const auto field_recipe = core::DerivationRecord::create(field->id, "field-budget:field", {}, scope);
    const auto relation = core::create_same_type_hypothesis_record(
        core::SameTypeHypothesisPayload{source, related, std::nullopt, core::GuardPrecision::exact, {}}, scope);
    ASSERT_TRUE(relation) << (relation ? "" : relation.error().message);
    const auto relation_recipe = core::DerivationRecord::create(relation->id, "field-budget:relation", {}, scope);
    const std::vector<core::events::HypothesisEvent> events{
        *field,
        field_recipe,
        core::events::HypothesisSupportActivation{field_recipe.id,
                                                  core::SupportActivationId{"field-budget:field-active"}},
        *relation,
        relation_recipe,
        core::events::HypothesisSupportActivation{relation_recipe.id,
                                                  core::SupportActivationId{"field-budget:relation-active"}}};
    const auto query = projection->preview_hypothesis_events(events);
    ASSERT_TRUE(query) << (query ? "" : query.error().message);

    core::StructFieldQueryOptions options;
    options.scope = scope;
    options.maximum_type_states = 1U;
    const auto key = core::contracts::encode_struct_field_query_partition_key(
        core::contracts::StructFieldQueryPartition{source, options});
    ASSERT_TRUE(key) << (key ? "" : key.error().message);
    const core::contracts::AnalyzerPartitionRead partition{
        core::contracts::AnalyzerPartitionKind::struct_field_enumeration, *key, "placeholder", true};
    const auto result = analysis::current_analyzer_partition_fingerprint(partition, **query);
    ASSERT_FALSE(result);
    EXPECT_EQ(result.error().code, core::DiagnosticCode::resource_unavailable);
}

/// Verifies SameType partition identity retains the exact occurrence and every query option while rejecting aliases.
TEST(RuntimeInfrastructureTest, SameTypePartitionKeysRoundTripExactQueryInputs) {
    core::SameTypeQueryOptions options;
    options.scope = core::ScopeRef{"resource:same-type-partition"};
    options.condition_context = core::ConditionContextRef{"call-context:callee"};
    options.maximum_states = 2048U;
    options.maximum_routes_per_target = 17U;
    options.allow_context_composition = true;
    const core::contracts::SameTypeQueryPartition partition{
        core::TypeOccurrenceRef{core::SubjectRef{"type:partition:source"},
                                core::TypeInterpretationLevel::qualified_storage},
        options};

    const auto encoded = core::contracts::encode_same_type_query_partition_key(partition);
    ASSERT_TRUE(encoded) << (encoded ? "" : encoded.error().message);
    const auto decoded = core::contracts::decode_same_type_query_partition_key(*encoded);
    ASSERT_TRUE(decoded) << (decoded ? "" : decoded.error().message);
    EXPECT_EQ(decoded->source, partition.source);
    EXPECT_EQ(decoded->options.scope, options.scope);
    EXPECT_EQ(decoded->options.condition_context, options.condition_context);
    EXPECT_EQ(decoded->options.maximum_states, options.maximum_states);
    EXPECT_EQ(decoded->options.maximum_routes_per_target, options.maximum_routes_per_target);
    EXPECT_EQ(decoded->options.allow_context_composition, options.allow_context_composition);

    auto changed_context = options;
    changed_context.condition_context = core::ConditionContextRef{"call-context:caller"};
    const auto changed_context_key = core::contracts::encode_same_type_query_partition_key(
        core::contracts::SameTypeQueryPartition{partition.source, changed_context});
    ASSERT_TRUE(changed_context_key) << (changed_context_key ? "" : changed_context_key.error().message);
    EXPECT_NE(*encoded, *changed_context_key);
    EXPECT_FALSE(core::contracts::decode_same_type_query_partition_key(*encoded + "trailing"));
    EXPECT_FALSE(core::contracts::decode_same_type_query_partition_key("same-type-query-partition.v1"));

    auto invalid_budget = options;
    invalid_budget.maximum_states = 0U;
    EXPECT_FALSE(core::contracts::encode_same_type_query_partition_key(
        core::contracts::SameTypeQueryPartition{partition.source, invalid_budget}));
}

/// Verifies SameType currentness ignores redundant support recipes but rejects newly reachable proof routes.
TEST(RuntimeInfrastructureTest, SameTypePartitionCurrentnessTracksComponentRoutesAndSupport) {
    auto projection = std::make_shared<projections::SoftwareModelProjection>(core::ProjectId{"same-type-currentness"});
    const core::ScopeRef scope{"resource:same-type-currentness"};
    const core::TypeOccurrenceRef source{core::SubjectRef{"type:same-type-currentness:A"},
                                         core::TypeInterpretationLevel::pointee};
    const core::TypeOccurrenceRef middle{core::SubjectRef{"type:same-type-currentness:B"},
                                         core::TypeInterpretationLevel::pointee};
    const core::TypeOccurrenceRef target{core::SubjectRef{"type:same-type-currentness:C"},
                                         core::TypeInterpretationLevel::pointee};
    const auto ab = core::create_same_type_hypothesis_record(
        core::SameTypeHypothesisPayload{source, middle, std::nullopt, core::GuardPrecision::exact, {}}, scope);
    const auto bc = core::create_same_type_hypothesis_record(
        core::SameTypeHypothesisPayload{middle, target, std::nullopt, core::GuardPrecision::exact, {}}, scope);
    ASSERT_TRUE(ab) << (ab ? "" : ab.error().message);
    ASSERT_TRUE(bc) << (bc ? "" : bc.error().message);
    const auto ab_recipe = core::DerivationRecord::create(ab->id, "same-type-currentness:ab", {}, scope);
    const auto bc_recipe = core::DerivationRecord::create(bc->id, "same-type-currentness:bc", {}, scope);
    std::vector<core::events::HypothesisEvent> events{
        *ab,
        ab_recipe,
        core::events::HypothesisSupportActivation{ab_recipe.id,
                                                  core::SupportActivationId{"same-type-currentness:ab-active"}},
        *bc,
        bc_recipe,
        core::events::HypothesisSupportActivation{bc_recipe.id,
                                                  core::SupportActivationId{"same-type-currentness:bc-active"}}};
    const auto initial_query = projection->preview_hypothesis_events(events);
    ASSERT_TRUE(initial_query) << (initial_query ? "" : initial_query.error().message);

    core::SameTypeQueryOptions options;
    options.scope = scope;
    const auto key =
        core::contracts::encode_same_type_query_partition_key(core::contracts::SameTypeQueryPartition{source, options});
    ASSERT_TRUE(key) << (key ? "" : key.error().message);
    core::contracts::AnalyzerPartitionRead partition{core::contracts::AnalyzerPartitionKind::same_type_component, *key,
                                                     "placeholder", true};
    const auto initial_token = analysis::current_analyzer_partition_fingerprint(partition, **initial_query);
    ASSERT_TRUE(initial_token) << (initial_token ? "" : initial_token.error().message);
    EXPECT_TRUE(initial_token->starts_with("same-type-component-sha256-v1-"));
    partition.content_fingerprint = *initial_token;
    core::contracts::AnalyzerReadSet read_set;
    read_set.partitions.push_back(partition);
    EXPECT_TRUE(analysis::validate_analyzer_read_set_currentness(read_set, **initial_query));

    const auto alternate_ab_recipe =
        core::DerivationRecord::create(ab->id, "same-type-currentness:ab-alternate", {}, scope);
    events.emplace_back(alternate_ab_recipe);
    events.emplace_back(core::events::HypothesisSupportActivation{
        alternate_ab_recipe.id, core::SupportActivationId{"same-type-currentness:ab-alternate-active"}});
    const auto support_changed_query = projection->preview_hypothesis_events(events);
    ASSERT_TRUE(support_changed_query) << (support_changed_query ? "" : support_changed_query.error().message);
    const auto same_component_token =
        analysis::current_analyzer_partition_fingerprint(partition, **support_changed_query);
    ASSERT_TRUE(same_component_token) << (same_component_token ? "" : same_component_token.error().message);
    EXPECT_EQ(*same_component_token, *initial_token);
    EXPECT_TRUE(analysis::validate_analyzer_read_set_currentness(read_set, **support_changed_query));

    const auto ac = core::create_same_type_hypothesis_record(
        core::SameTypeHypothesisPayload{source, target, std::nullopt, core::GuardPrecision::exact, {}}, scope);
    ASSERT_TRUE(ac) << (ac ? "" : ac.error().message);
    const auto ac_recipe = core::DerivationRecord::create(ac->id, "same-type-currentness:ac", {}, scope);
    events.emplace_back(*ac);
    events.emplace_back(ac_recipe);
    events.emplace_back(core::events::HypothesisSupportActivation{
        ac_recipe.id, core::SupportActivationId{"same-type-currentness:ac-active"}});
    const auto route_changed_query = projection->preview_hypothesis_events(events);
    ASSERT_TRUE(route_changed_query) << (route_changed_query ? "" : route_changed_query.error().message);
    const auto changed_token = analysis::current_analyzer_partition_fingerprint(partition, **route_changed_query);
    ASSERT_TRUE(changed_token) << (changed_token ? "" : changed_token.error().message);
    EXPECT_NE(*changed_token, *initial_token);
    const auto stale_partition = analysis::validate_analyzer_read_set_currentness(read_set, **route_changed_query);
    ASSERT_FALSE(stale_partition);
    EXPECT_EQ(stale_partition.error().code, core::DiagnosticCode::conflict);

    events.emplace_back(
        core::events::HypothesisSupportWithdrawal{core::SupportActivationId{"same-type-currentness:ac-active"}});
    const auto alternate_route_query = projection->preview_hypothesis_events(events);
    ASSERT_TRUE(alternate_route_query) << (alternate_route_query ? "" : alternate_route_query.error().message);
    const auto alternate_route_token =
        analysis::current_analyzer_partition_fingerprint(partition, **alternate_route_query);
    ASSERT_TRUE(alternate_route_token) << (alternate_route_token ? "" : alternate_route_token.error().message);
    EXPECT_NE(*alternate_route_token, *changed_token);

    events.emplace_back(
        core::events::HypothesisSupportWithdrawal{core::SupportActivationId{"same-type-currentness:bc-active"}});
    const auto final_support_withdrawn_query = projection->preview_hypothesis_events(events);
    ASSERT_TRUE(final_support_withdrawn_query)
        << (final_support_withdrawn_query ? "" : final_support_withdrawn_query.error().message);
    const auto final_support_withdrawn_token =
        analysis::current_analyzer_partition_fingerprint(partition, **final_support_withdrawn_query);
    ASSERT_TRUE(final_support_withdrawn_token)
        << (final_support_withdrawn_token ? "" : final_support_withdrawn_token.error().message);
    EXPECT_NE(*final_support_withdrawn_token, *alternate_route_token);
}

/// Verifies a state-limited SameType walk cannot mint a token that falsely claims the full component was observed.
TEST(RuntimeInfrastructureTest, SameTypePartitionCurrentnessRejectsIncompleteTraversal) {
    auto projection =
        std::make_shared<projections::SoftwareModelProjection>(core::ProjectId{"same-type-budget-currentness"});
    const core::ScopeRef scope{"resource:same-type-budget-currentness"};
    const core::TypeOccurrenceRef source{core::SubjectRef{"type:same-type-budget-source"},
                                         core::TypeInterpretationLevel::pointee};
    const core::TypeOccurrenceRef target{core::SubjectRef{"type:same-type-budget-target"},
                                         core::TypeInterpretationLevel::pointee};
    const auto relation = core::create_same_type_hypothesis_record(
        core::SameTypeHypothesisPayload{source, target, std::nullopt, core::GuardPrecision::exact, {}}, scope);
    ASSERT_TRUE(relation) << (relation ? "" : relation.error().message);
    const auto recipe = core::DerivationRecord::create(relation->id, "same-type-budget:relation", {}, scope);
    const std::vector<core::events::HypothesisEvent> events{
        *relation, recipe,
        core::events::HypothesisSupportActivation{recipe.id, core::SupportActivationId{"same-type-budget:active"}}};
    const auto query = projection->preview_hypothesis_events(events);
    ASSERT_TRUE(query) << (query ? "" : query.error().message);

    core::SameTypeQueryOptions options;
    options.scope = scope;
    options.maximum_states = 1U;
    const auto key =
        core::contracts::encode_same_type_query_partition_key(core::contracts::SameTypeQueryPartition{source, options});
    ASSERT_TRUE(key) << (key ? "" : key.error().message);
    const core::contracts::AnalyzerPartitionRead partition{core::contracts::AnalyzerPartitionKind::same_type_component,
                                                           *key, "placeholder", true};
    const auto result = analysis::current_analyzer_partition_fingerprint(partition, **query);
    ASSERT_FALSE(result);
    EXPECT_EQ(result.error().code, core::DiagnosticCode::resource_unavailable);
}

/// Verifies a call-target candidate set is identified by both the shared callsite subject and one exact scope.
TEST(RuntimeInfrastructureTest, CallTargetPartitionKeysRoundTripExactSubjectAndScope) {
    const core::contracts::CallTargetQueryPartition partition{
        core::SubjectRef{"call-target.v1:subject:with:separators"}, core::ScopeRef{"resource:module:caller"}};
    const auto encoded = core::contracts::encode_call_target_query_partition_key(partition);
    ASSERT_TRUE(encoded) << (encoded ? "" : encoded.error().message);
    const auto decoded = core::contracts::decode_call_target_query_partition_key(*encoded);
    ASSERT_TRUE(decoded) << (decoded ? "" : decoded.error().message);
    EXPECT_EQ(decoded->subject, partition.subject);
    EXPECT_EQ(decoded->scope, partition.scope);

    const auto other_scope = core::contracts::encode_call_target_query_partition_key(
        core::contracts::CallTargetQueryPartition{partition.subject, core::ScopeRef{"resource:another-module"}});
    ASSERT_TRUE(other_scope) << (other_scope ? "" : other_scope.error().message);
    EXPECT_NE(*other_scope, *encoded);
    EXPECT_FALSE(core::contracts::encode_call_target_query_partition_key(
        core::contracts::CallTargetQueryPartition{partition.subject, {}}));
    EXPECT_FALSE(core::contracts::decode_call_target_query_partition_key(*encoded + "trailing"));
    EXPECT_FALSE(core::contracts::decode_call_target_query_partition_key("call-target-query-partition.v1"));
}

/// Verifies unsupported provider-backed partitions fail closed instead of being assumed current.
TEST(RuntimeInfrastructureTest, AnalyzerReadSetCurrentnessRejectsUnsupportedPartitionFamily) {
    auto projection = std::make_shared<projections::SoftwareModelProjection>(core::ProjectId{"read-set-unsupported"});
    const auto query = projection->hypothesis_query();
    core::contracts::AnalyzerReadSet read_set;
    read_set.partitions.push_back(core::contracts::AnalyzerPartitionRead{
        core::contracts::AnalyzerPartitionKind::artifact_content, "resource:binary", "opaque-token", true});

    const auto result = analysis::validate_analyzer_read_set_currentness(read_set, *query);
    ASSERT_FALSE(result);
    EXPECT_EQ(result.error().code, core::DiagnosticCode::unsupported);
}

/// Verifies a complete analyzer cannot expose ordinary mutations without declaring the partitions it read.
TEST(RuntimeInfrastructureTest, AnalysisSchedulerRejectsOutputWithoutTypedReadSet) {
    const core::Revision revision{7U};
    core::contracts::AnalyzerResult analyzer_result{revision};
    analyzer_result.commands.push_back(
        core::contracts::MutationCommand{"test.changed", "test.aggregate", "one", "test.scheduler", "{}"});
    core::contracts::AnalyzerDescriptor descriptor;
    descriptor.stable_id = "test.scheduler.missing-read-set";
    descriptor.scope = core::contracts::AnalysisScope::project;
    auto registry = std::make_shared<analysis::AnalyzerRegistry>();
    ASSERT_TRUE(registry->register_analyzer(
        std::make_shared<FixedResultAnalyzer>(std::move(descriptor), std::move(analyzer_result))));
    auto workers = std::make_shared<workers::WorkerPool>(workers::WorkerPoolConfig{1U, 1U});
    analysis::AnalysisScheduler scheduler{registry, workers};
    core::contracts::AnalysisSnapshot snapshot;
    snapshot.project = core::ProjectId{"scheduler-missing-read-set-project"};
    snapshot.revision = revision;
    auto operation = std::make_shared<core::contracts::OperationControl>();
    core::contracts::OperationContext context{snapshot.project, revision, operation->cancellation(), operation,
                                              core::OperationId{"scheduler-missing-read-set-operation"}};

    const auto report = scheduler.run(snapshot, core::events::EventBatch{}, std::move(context));
    ASSERT_FALSE(report);
    EXPECT_EQ(report.error().code, core::DiagnosticCode::invalid_argument);
    EXPECT_EQ(report.error().message, "Analyzer output must declare at least one exact input or partition read");
    workers->shutdown();
}

/// Verifies typed producer-set proposals pass through the scheduler report unchanged for the pinned revision.
TEST(RuntimeInfrastructureTest, AnalysisSchedulerCarriesTypedHypothesisPublication) {
    const core::Revision revision{7U};
    core::contracts::AnalyzerResult analyzer_result{revision};
    const auto read_set_fingerprint = bind_scheduler_test_read_set(analyzer_result, "publication:one");
    ASSERT_TRUE(read_set_fingerprint);
    analyzer_result.hypothesis_events.emplace_back(core::events::HypothesisProducerPublicationSet{
        "test.scheduler.producer", "rule.v1", core::ScopeRef{"resource:scheduler-test"}, *read_set_fingerprint, {}});
    core::contracts::AnalyzerDescriptor descriptor;
    descriptor.stable_id = "test.scheduler.publication";
    descriptor.scope = core::contracts::AnalysisScope::project;
    descriptor.producer_namespace = "test.scheduler.producer";
    descriptor.producer_version = "rule.v1";
    auto analyzer = std::make_shared<FixedResultAnalyzer>(std::move(descriptor), std::move(analyzer_result));
    auto registry = std::make_shared<analysis::AnalyzerRegistry>();
    ASSERT_TRUE(registry->register_analyzer(analyzer));
    auto workers = std::make_shared<workers::WorkerPool>(workers::WorkerPoolConfig{1U, 1U});
    analysis::AnalysisScheduler scheduler{registry, workers};
    core::contracts::AnalysisSnapshot snapshot;
    snapshot.project = core::ProjectId{"scheduler-publication-project"};
    snapshot.revision = revision;
    auto operation = std::make_shared<core::contracts::OperationControl>();
    core::contracts::OperationContext context{snapshot.project, revision, operation->cancellation(), operation,
                                              core::OperationId{"scheduler-publication-operation"}};

    const auto report = scheduler.run(snapshot, core::events::EventBatch{}, std::move(context));
    ASSERT_TRUE(report) << (report ? "" : report.error().message);
    ASSERT_EQ(report->hypothesis_events.size(), 1U);
    ASSERT_EQ(report->output_read_sets.size(), 1U);
    EXPECT_EQ(report->output_read_sets.front().analyzer_id, "test.scheduler.publication");
    ASSERT_EQ(report->output_read_sets.front().read_set.partitions.size(), 1U);
    EXPECT_EQ(report->output_read_sets.front().read_set.partitions.front().stable_key, "publication:one");
    const auto* publication =
        std::get_if<core::events::HypothesisProducerPublicationSet>(&report->hypothesis_events.front());
    ASSERT_NE(publication, nullptr);
    EXPECT_EQ(publication->producer_id, "test.scheduler.producer");
    EXPECT_EQ(publication->read_set_fingerprint, *read_set_fingerprint);
    workers->shutdown();
}

/// Verifies a post-registration descriptor mutation cannot redirect a completed set to another producer namespace.
TEST(RuntimeInfrastructureTest, AnalysisSchedulerUsesRegisteredProducerDescriptorSnapshot) {
    const core::Revision revision{7U};
    core::contracts::AnalyzerResult analyzer_result{revision};
    const auto read_set_fingerprint = bind_scheduler_test_read_set(analyzer_result, "captured:one");
    ASSERT_TRUE(read_set_fingerprint);
    analyzer_result.hypothesis_events.emplace_back(core::events::HypothesisProducerPublicationSet{
        "test.scheduler.captured", "rule.v1", core::ScopeRef{"resource:scheduler-test"}, *read_set_fingerprint, {}});
    core::contracts::AnalyzerDescriptor registered_descriptor;
    registered_descriptor.stable_id = "test.scheduler.captured";
    registered_descriptor.scope = core::contracts::AnalysisScope::project;
    registered_descriptor.producer_namespace = "test.scheduler.captured";
    registered_descriptor.producer_version = "rule.v1";
    auto analyzer = std::make_shared<FixedResultAnalyzer>(std::move(registered_descriptor), std::move(analyzer_result));
    auto registry = std::make_shared<analysis::AnalyzerRegistry>();
    ASSERT_TRUE(registry->register_analyzer(analyzer));
    core::contracts::AnalyzerDescriptor mutated_descriptor;
    mutated_descriptor.stable_id = "test.scheduler.captured";
    mutated_descriptor.scope = core::contracts::AnalysisScope::project;
    mutated_descriptor.producer_namespace = "test.scheduler.stolen";
    mutated_descriptor.producer_version = "rule.v2";
    analyzer->replace_descriptor_for_test(std::move(mutated_descriptor));
    auto workers = std::make_shared<workers::WorkerPool>(workers::WorkerPoolConfig{1U, 1U});
    analysis::AnalysisScheduler scheduler{registry, workers};
    core::contracts::AnalysisSnapshot snapshot;
    snapshot.project = core::ProjectId{"scheduler-captured-producer-project"};
    snapshot.revision = revision;
    auto operation = std::make_shared<core::contracts::OperationControl>();
    core::contracts::OperationContext context{snapshot.project, revision, operation->cancellation(), operation,
                                              core::OperationId{"scheduler-captured-producer-operation"}};

    const auto report = scheduler.run(snapshot, core::events::EventBatch{}, std::move(context));
    ASSERT_TRUE(report) << (report ? "" : report.error().message);
    ASSERT_EQ(report->hypothesis_events.size(), 1U);
    workers->shutdown();
}

/// Verifies a producer set cannot replace another analyzer namespace's output through the scheduler.
TEST(RuntimeInfrastructureTest, AnalysisSchedulerRejectsForeignProducerPublication) {
    const core::Revision revision{7U};
    core::contracts::AnalyzerResult analyzer_result{revision};
    const auto read_set_fingerprint = bind_scheduler_test_read_set(analyzer_result, "foreign:one");
    ASSERT_TRUE(read_set_fingerprint);
    analyzer_result.hypothesis_events.emplace_back(core::events::HypothesisProducerPublicationSet{
        "test.scheduler.foreign", "rule.v1", core::ScopeRef{"resource:scheduler-test"}, *read_set_fingerprint, {}});
    core::contracts::AnalyzerDescriptor descriptor;
    descriptor.stable_id = "test.scheduler.owner";
    descriptor.scope = core::contracts::AnalysisScope::project;
    descriptor.producer_namespace = "test.scheduler.owner";
    descriptor.producer_version = "rule.v1";
    auto registry = std::make_shared<analysis::AnalyzerRegistry>();
    ASSERT_TRUE(registry->register_analyzer(
        std::make_shared<FixedResultAnalyzer>(std::move(descriptor), std::move(analyzer_result))));
    auto workers = std::make_shared<workers::WorkerPool>(workers::WorkerPoolConfig{1U, 1U});
    analysis::AnalysisScheduler scheduler{registry, workers};
    core::contracts::AnalysisSnapshot snapshot;
    snapshot.project = core::ProjectId{"scheduler-foreign-producer-project"};
    snapshot.revision = revision;
    auto operation = std::make_shared<core::contracts::OperationControl>();
    core::contracts::OperationContext context{snapshot.project, revision, operation->cancellation(), operation,
                                              core::OperationId{"scheduler-foreign-producer-operation"}};

    const auto report = scheduler.run(snapshot, core::events::EventBatch{}, std::move(context));
    ASSERT_FALSE(report);
    EXPECT_EQ(report.error().code, core::DiagnosticCode::invalid_argument);
    EXPECT_EQ(report.error().message, "Analyzer completed producer set does not match its declared producer identity");
    workers->shutdown();
}

/// Verifies a producer cannot change its semantic rule version inside a completed publication set.
TEST(RuntimeInfrastructureTest, AnalysisSchedulerRejectsProducerVersionMismatch) {
    const core::Revision revision{7U};
    core::contracts::AnalyzerResult analyzer_result{revision};
    const auto read_set_fingerprint = bind_scheduler_test_read_set(analyzer_result, "version:one");
    ASSERT_TRUE(read_set_fingerprint);
    analyzer_result.hypothesis_events.emplace_back(core::events::HypothesisProducerPublicationSet{
        "test.scheduler.version", "rule.v2", core::ScopeRef{"resource:scheduler-test"}, *read_set_fingerprint, {}});
    core::contracts::AnalyzerDescriptor descriptor;
    descriptor.stable_id = "test.scheduler.version";
    descriptor.scope = core::contracts::AnalysisScope::project;
    descriptor.producer_namespace = "test.scheduler.version";
    descriptor.producer_version = "rule.v1";
    auto registry = std::make_shared<analysis::AnalyzerRegistry>();
    ASSERT_TRUE(registry->register_analyzer(
        std::make_shared<FixedResultAnalyzer>(std::move(descriptor), std::move(analyzer_result))));
    auto workers = std::make_shared<workers::WorkerPool>(workers::WorkerPoolConfig{1U, 1U});
    analysis::AnalysisScheduler scheduler{registry, workers};
    core::contracts::AnalysisSnapshot snapshot;
    snapshot.project = core::ProjectId{"scheduler-version-mismatch-project"};
    snapshot.revision = revision;
    auto operation = std::make_shared<core::contracts::OperationControl>();
    core::contracts::OperationContext context{snapshot.project, revision, operation->cancellation(), operation,
                                              core::OperationId{"scheduler-version-mismatch-operation"}};

    const auto report = scheduler.run(snapshot, core::events::EventBatch{}, std::move(context));
    ASSERT_FALSE(report);
    EXPECT_EQ(report.error().code, core::DiagnosticCode::invalid_argument);
    EXPECT_EQ(report.error().message, "Analyzer completed producer set does not match its declared producer identity");
    workers->shutdown();
}

/// Verifies a completed set records the same input token that accompanies its result.
TEST(RuntimeInfrastructureTest, AnalysisSchedulerRejectsUnboundProducerReadSet) {
    const core::Revision revision{7U};
    core::contracts::AnalyzerResult analyzer_result{revision};
    const auto read_set_fingerprint = bind_scheduler_test_read_set(analyzer_result, "read-set:actual");
    ASSERT_TRUE(read_set_fingerprint);
    analyzer_result.hypothesis_events.emplace_back(core::events::HypothesisProducerPublicationSet{
        "test.scheduler.read-set", "rule.v1", core::ScopeRef{"resource:scheduler-test"}, "readset:forged", {}});
    core::contracts::AnalyzerDescriptor descriptor;
    descriptor.stable_id = "test.scheduler.read-set";
    descriptor.scope = core::contracts::AnalysisScope::project;
    descriptor.producer_namespace = "test.scheduler.read-set";
    descriptor.producer_version = "rule.v1";
    auto registry = std::make_shared<analysis::AnalyzerRegistry>();
    ASSERT_TRUE(registry->register_analyzer(
        std::make_shared<FixedResultAnalyzer>(std::move(descriptor), std::move(analyzer_result))));
    auto workers = std::make_shared<workers::WorkerPool>(workers::WorkerPoolConfig{1U, 1U});
    analysis::AnalysisScheduler scheduler{registry, workers};
    core::contracts::AnalysisSnapshot snapshot;
    snapshot.project = core::ProjectId{"scheduler-unbound-read-set-project"};
    snapshot.revision = revision;
    auto operation = std::make_shared<core::contracts::OperationControl>();
    core::contracts::OperationContext context{snapshot.project, revision, operation->cancellation(), operation,
                                              core::OperationId{"scheduler-unbound-read-set-operation"}};

    const auto report = scheduler.run(snapshot, core::events::EventBatch{}, std::move(context));
    ASSERT_FALSE(report);
    EXPECT_EQ(report.error().code, core::DiagnosticCode::conflict);
    EXPECT_EQ(report.error().message,
              "Analyzer completed producer set does not match the canonical typed input read set");
    workers->shutdown();
}

/// Verifies exact hypothesis IDs alone cannot authorize a completed collection whose omissions must be detected.
TEST(RuntimeInfrastructureTest, AnalysisSchedulerRequiresPartitionForCompletedProducerSet) {
    const core::Revision revision{7U};
    core::contracts::AnalyzerResult analyzer_result{revision};
    analyzer_result.input_read_set.hypotheses = {core::HypothesisId{"hypothesis:observed"}};
    const auto read_set_fingerprint = core::contracts::analyzer_read_set_fingerprint(analyzer_result.input_read_set);
    ASSERT_TRUE(read_set_fingerprint);
    analyzer_result.hypothesis_events.emplace_back(core::events::HypothesisProducerPublicationSet{
        "test.scheduler.collection", "rule.v1", core::ScopeRef{"resource:scheduler-test"}, *read_set_fingerprint, {}});
    core::contracts::AnalyzerDescriptor descriptor;
    descriptor.stable_id = "test.scheduler.collection";
    descriptor.scope = core::contracts::AnalysisScope::project;
    descriptor.producer_namespace = "test.scheduler.collection";
    descriptor.producer_version = "rule.v1";
    auto registry = std::make_shared<analysis::AnalyzerRegistry>();
    ASSERT_TRUE(registry->register_analyzer(
        std::make_shared<FixedResultAnalyzer>(std::move(descriptor), std::move(analyzer_result))));
    auto workers = std::make_shared<workers::WorkerPool>(workers::WorkerPoolConfig{1U, 1U});
    analysis::AnalysisScheduler scheduler{registry, workers};
    core::contracts::AnalysisSnapshot snapshot;
    snapshot.project = core::ProjectId{"scheduler-collection-partition-project"};
    snapshot.revision = revision;
    auto operation = std::make_shared<core::contracts::OperationControl>();
    core::contracts::OperationContext context{snapshot.project, revision, operation->cancellation(), operation,
                                              core::OperationId{"scheduler-collection-partition-operation"}};

    const auto report = scheduler.run(snapshot, core::events::EventBatch{}, std::move(context));
    ASSERT_FALSE(report);
    EXPECT_EQ(report.error().code, core::DiagnosticCode::invalid_argument);
    EXPECT_EQ(report.error().message, "Completed producer output must declare at least one typed partition read");
    workers->shutdown();
}

/// Verifies the scheduler rejects results whose revision differs from the immutable input snapshot.
TEST(RuntimeInfrastructureTest, AnalysisSchedulerRejectsStaleAnalyzerRevision) {
    const core::Revision revision{7U};
    core::contracts::AnalyzerResult analyzer_result{core::Revision{8U}};
    core::contracts::AnalyzerDescriptor descriptor;
    descriptor.stable_id = "test.scheduler.stale";
    descriptor.scope = core::contracts::AnalysisScope::project;
    auto registry = std::make_shared<analysis::AnalyzerRegistry>();
    ASSERT_TRUE(registry->register_analyzer(
        std::make_shared<FixedResultAnalyzer>(std::move(descriptor), std::move(analyzer_result))));
    auto workers = std::make_shared<workers::WorkerPool>(workers::WorkerPoolConfig{1U, 1U});
    analysis::AnalysisScheduler scheduler{registry, workers};
    core::contracts::AnalysisSnapshot snapshot;
    snapshot.project = core::ProjectId{"scheduler-stale-project"};
    snapshot.revision = revision;
    auto operation = std::make_shared<core::contracts::OperationControl>();
    core::contracts::OperationContext context{snapshot.project, revision, operation->cancellation(), operation,
                                              core::OperationId{"scheduler-stale-operation"}};

    const auto report = scheduler.run(snapshot, core::events::EventBatch{}, std::move(context));
    ASSERT_FALSE(report);
    EXPECT_EQ(report.error().code, core::DiagnosticCode::conflict);
    workers->shutdown();
}

/// Verifies cancellation after an analyzer computes output prevents a successful scheduler report from escaping.
TEST(RuntimeInfrastructureTest, AnalysisSchedulerDiscardsOutputWhenCancelled) {
    const core::Revision revision{7U};
    core::contracts::AnalyzerResult analyzer_result{revision};
    const auto read_set_fingerprint = bind_scheduler_test_read_set(analyzer_result, "cancelled:one");
    ASSERT_TRUE(read_set_fingerprint);
    analyzer_result.hypothesis_events.emplace_back(core::events::HypothesisProducerPublicationSet{
        "test.scheduler.cancelled", "rule.v1", core::ScopeRef{"resource:scheduler-test"}, *read_set_fingerprint, {}});
    core::contracts::AnalyzerDescriptor descriptor;
    descriptor.stable_id = "test.scheduler.cancel";
    descriptor.scope = core::contracts::AnalysisScope::project;
    descriptor.producer_namespace = "test.scheduler.cancelled";
    descriptor.producer_version = "rule.v1";
    auto registry = std::make_shared<analysis::AnalyzerRegistry>();
    ASSERT_TRUE(registry->register_analyzer(
        std::make_shared<FixedResultAnalyzer>(std::move(descriptor), std::move(analyzer_result), true)));
    auto workers = std::make_shared<workers::WorkerPool>(workers::WorkerPoolConfig{1U, 1U});
    analysis::AnalysisScheduler scheduler{registry, workers};
    core::contracts::AnalysisSnapshot snapshot;
    snapshot.project = core::ProjectId{"scheduler-cancel-project"};
    snapshot.revision = revision;
    auto operation = std::make_shared<core::contracts::OperationControl>();
    core::contracts::OperationContext context{snapshot.project, revision, operation->cancellation(), operation,
                                              core::OperationId{"scheduler-cancel-operation"}};

    const auto report = scheduler.run(snapshot, core::events::EventBatch{}, std::move(context));
    ASSERT_FALSE(report);
    EXPECT_EQ(report.error().code, core::DiagnosticCode::cancelled);
    workers->shutdown();
}

/// Verifies an analyzer cannot bypass result validation by returning an empty task handle.
TEST(RuntimeInfrastructureTest, AnalysisSchedulerRejectsInvalidTask) {
    const core::Revision revision{7U};
    core::contracts::AnalyzerResult analyzer_result{revision};
    core::contracts::AnalyzerDescriptor descriptor;
    descriptor.stable_id = "test.scheduler.invalid-task";
    descriptor.scope = core::contracts::AnalysisScope::project;
    auto registry = std::make_shared<analysis::AnalyzerRegistry>();
    ASSERT_TRUE(registry->register_analyzer(
        std::make_shared<FixedResultAnalyzer>(std::move(descriptor), std::move(analyzer_result), false, true)));
    auto workers = std::make_shared<workers::WorkerPool>(workers::WorkerPoolConfig{1U, 1U});
    analysis::AnalysisScheduler scheduler{registry, workers};
    core::contracts::AnalysisSnapshot snapshot;
    snapshot.project = core::ProjectId{"scheduler-invalid-task-project"};
    snapshot.revision = revision;
    auto operation = std::make_shared<core::contracts::OperationControl>();
    core::contracts::OperationContext context{snapshot.project, revision, operation->cancellation(), operation,
                                              core::OperationId{"scheduler-invalid-task-operation"}};

    const auto report = scheduler.run(snapshot, core::events::EventBatch{}, std::move(context));
    ASSERT_FALSE(report);
    EXPECT_EQ(report.error().code, core::DiagnosticCode::invalid_argument);
    workers->shutdown();
}

/// Verifies an exception from the analyzer future becomes a stable scheduler error instead of escaping the runtime.
TEST(RuntimeInfrastructureTest, AnalysisSchedulerContainsTaskException) {
    const core::Revision revision{7U};
    core::contracts::AnalyzerResult analyzer_result{revision};
    core::contracts::AnalyzerDescriptor descriptor;
    descriptor.stable_id = "test.scheduler.task-exception";
    descriptor.scope = core::contracts::AnalysisScope::project;
    auto registry = std::make_shared<analysis::AnalyzerRegistry>();
    ASSERT_TRUE(registry->register_analyzer(
        std::make_shared<FixedResultAnalyzer>(std::move(descriptor), std::move(analyzer_result), false, false, true)));
    auto workers = std::make_shared<workers::WorkerPool>(workers::WorkerPoolConfig{1U, 1U});
    analysis::AnalysisScheduler scheduler{registry, workers};
    core::contracts::AnalysisSnapshot snapshot;
    snapshot.project = core::ProjectId{"scheduler-task-exception-project"};
    snapshot.revision = revision;
    auto operation = std::make_shared<core::contracts::OperationControl>();
    core::contracts::OperationContext context{snapshot.project, revision, operation->cancellation(), operation,
                                              core::OperationId{"scheduler-task-exception-operation"}};

    const auto report = scheduler.run(snapshot, core::events::EventBatch{}, std::move(context));
    ASSERT_FALSE(report);
    EXPECT_EQ(report.error().code, core::DiagnosticCode::unknown);
    EXPECT_EQ(report.error().message, "Analyzer task raised an exception");
    workers->shutdown();
}

/// Verifies a synchronous analyzer entry-point exception becomes a stable scheduler error.
TEST(RuntimeInfrastructureTest, AnalysisSchedulerContainsAnalyzerException) {
    const core::Revision revision{7U};
    core::contracts::AnalyzerResult analyzer_result{revision};
    core::contracts::AnalyzerDescriptor descriptor;
    descriptor.stable_id = "test.scheduler.analyzer-exception";
    descriptor.scope = core::contracts::AnalysisScope::project;
    auto registry = std::make_shared<analysis::AnalyzerRegistry>();
    ASSERT_TRUE(registry->register_analyzer(std::make_shared<FixedResultAnalyzer>(
        std::move(descriptor), std::move(analyzer_result), false, false, false, true)));
    auto workers = std::make_shared<workers::WorkerPool>(workers::WorkerPoolConfig{1U, 1U});
    analysis::AnalysisScheduler scheduler{registry, workers};
    core::contracts::AnalysisSnapshot snapshot;
    snapshot.project = core::ProjectId{"scheduler-analyzer-exception-project"};
    snapshot.revision = revision;
    auto operation = std::make_shared<core::contracts::OperationControl>();
    core::contracts::OperationContext context{snapshot.project, revision, operation->cancellation(), operation,
                                              core::OperationId{"scheduler-analyzer-exception-operation"}};

    const auto report = scheduler.run(snapshot, core::events::EventBatch{}, std::move(context));
    ASSERT_FALSE(report);
    EXPECT_EQ(report.error().code, core::DiagnosticCode::unknown);
    EXPECT_EQ(report.error().message, "Analyzer threw before returning its task");
    workers->shutdown();
}

/// Verifies a later analyzer failure prevents earlier typed proposals from becoming a successful batch.
TEST(RuntimeInfrastructureTest, AnalysisSchedulerFailureDiscardsEarlierPublicationResults) {
    const core::Revision revision{7U};
    core::contracts::AnalyzerResult first_result{revision};
    const auto read_set_fingerprint = bind_scheduler_test_read_set(first_result, "first:publication");
    ASSERT_TRUE(read_set_fingerprint);
    first_result.hypothesis_events.emplace_back(core::events::HypothesisProducerPublicationSet{
        "test.scheduler.first", "rule.v1", core::ScopeRef{"resource:scheduler-test"}, *read_set_fingerprint, {}});
    core::contracts::AnalyzerDescriptor first_descriptor;
    first_descriptor.stable_id = "test.scheduler.first";
    first_descriptor.priority = 0;
    first_descriptor.scope = core::contracts::AnalysisScope::project;
    first_descriptor.producer_namespace = "test.scheduler.first";
    first_descriptor.producer_version = "rule.v1";
    core::contracts::AnalyzerDescriptor failing_descriptor;
    failing_descriptor.stable_id = "test.scheduler.failure";
    failing_descriptor.priority = 1;
    failing_descriptor.scope = core::contracts::AnalysisScope::project;
    auto registry = std::make_shared<analysis::AnalyzerRegistry>();
    ASSERT_TRUE(registry->register_analyzer(
        std::make_shared<FixedResultAnalyzer>(std::move(first_descriptor), std::move(first_result))));
    ASSERT_TRUE(registry->register_analyzer(std::make_shared<FixedResultAnalyzer>(
        std::move(failing_descriptor), core::Result<core::contracts::AnalyzerResult>{std::unexpected(core::Error::make(
                                           core::DiagnosticCode::io_failure, "test analyzer failure"))})));
    auto workers = std::make_shared<workers::WorkerPool>(workers::WorkerPoolConfig{1U, 1U});
    analysis::AnalysisScheduler scheduler{registry, workers};
    core::contracts::AnalysisSnapshot snapshot;
    snapshot.project = core::ProjectId{"scheduler-failure-project"};
    snapshot.revision = revision;
    auto operation = std::make_shared<core::contracts::OperationControl>();
    core::contracts::OperationContext context{snapshot.project, revision, operation->cancellation(), operation,
                                              core::OperationId{"scheduler-failure-operation"}};

    const auto report = scheduler.run(snapshot, core::events::EventBatch{}, std::move(context));
    ASSERT_FALSE(report);
    EXPECT_EQ(report.error().code, core::DiagnosticCode::io_failure);
    workers->shutdown();
}

/// Verifies incomplete producer metadata and null registrations fail while an empty dependency graph remains valid.
TEST(RuntimeInfrastructureTest, AnalyzerRegistryValidatesGraph) {
    auto registry = std::make_shared<analysis::AnalyzerRegistry>();
    EXPECT_FALSE(registry->register_analyzer(nullptr));
    core::contracts::AnalyzerDescriptor incomplete_producer;
    incomplete_producer.stable_id = "test.registry.incomplete-producer";
    incomplete_producer.producer_namespace = "test.registry.producer";
    const auto incomplete = registry->register_analyzer(std::make_shared<FixedResultAnalyzer>(
        std::move(incomplete_producer), core::contracts::AnalyzerResult{core::Revision{1U}}));
    ASSERT_FALSE(incomplete);
    EXPECT_EQ(incomplete.error().code, core::DiagnosticCode::invalid_argument);
    core::contracts::AnalyzerDescriptor version_without_namespace;
    version_without_namespace.stable_id = "test.registry.version-without-producer";
    version_without_namespace.producer_version = "rule.v1";
    const auto missing_namespace = registry->register_analyzer(std::make_shared<FixedResultAnalyzer>(
        std::move(version_without_namespace), core::contracts::AnalyzerResult{core::Revision{1U}}));
    ASSERT_FALSE(missing_namespace);
    EXPECT_EQ(missing_namespace.error().code, core::DiagnosticCode::invalid_argument);
    const auto ordered = registry->ordered();
    ASSERT_TRUE(ordered);
    EXPECT_TRUE(ordered->empty());
}

/// Verifies trigger coalescing keeps one ordered envelope for duplicate notifications.
TEST(RuntimeInfrastructureTest, TriggerCoalescerDeduplicatesEvents) {
    const core::ProjectId project{"coalescer-project"};
    const auto event = core::events::project_created(project, core::CorrelationId{"coalescer-correlation"});
    core::events::EventEnvelope envelope;
    envelope.event_id = core::EventId{"event-1"};
    envelope.project = project;
    envelope.global_sequence = 1;
    envelope.event_type = event.event_type;
    envelope.payload = event.payload;
    analysis::TriggerCoalescer coalescer;
    const std::array duplicate{envelope, envelope};
    coalescer.add(duplicate);
    EXPECT_EQ(coalescer.batch().events.size(), 1U);
    EXPECT_EQ(coalescer.batch().events.front().event_id.value(), "event-1");
}

} // namespace
} // namespace recode::runtime::tests
