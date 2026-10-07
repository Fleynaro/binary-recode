// Module purpose: This module isolates the CallTarget partition's scope-preserving pagination contract from the
// durable registry fixtures. A mixed-scope query makes the continuation-page filter observable and prevents a later
// resolver refactor from silently widening the candidate set after its first bounded page.
module;

#include <gtest/gtest.h>

export module recode.runtime.tests.call_target_currentness;

import recode.core;
import recode.runtime.analysis.read_set_currentness;
import std;

namespace recode::runtime::tests {
namespace {

/// Creates a clear failure when a partition resolver unexpectedly asks this fixture for unrelated read families.
/// @tparam Value Type of the unsupported query result.
/// @param operation Stable test-only name for the read family that should not be queried.
/// @return An unsupported diagnostic identifying the accidental extra dependency.
template <typename Value> [[nodiscard]] core::Result<Value> unsupported_query_read(std::string_view operation) {
    return std::unexpected(
        core::Error::make(core::DiagnosticCode::unsupported, "CallTarget currentness fixture received an unexpected " +
                                                                 std::string{operation} + " query"));
}

/// Supplies one pinned mixed-scope candidate index and audits that every continuation page keeps the requested scope.
class MixedScopeCallTargetQuery final : public core::contracts::IHypothesisQuery {
public:
    /// Builds 65 eligible rows in one scope and one same-subject row in another scope to expose filter loss at page 2.
    /// @param subject Exact callsite subject shared by both scopes in this deliberately adversarial fixture.
    /// @param requested_scope Scope whose candidate partition the resolver is expected to enumerate.
    MixedScopeCallTargetQuery(core::SubjectRef subject, core::ScopeRef requested_scope)
        : subject_(std::move(subject)), requested_scope_(std::move(requested_scope)) {
        constexpr std::size_t requested_scope_count{65U};
        for (std::size_t index{}; index < requested_scope_count; ++index)
            add_candidate("requested:" + std::to_string(index), requested_scope_);
        add_candidate("other-scope", core::ScopeRef{"resource:unrequested"});
        std::ranges::sort(records_, {}, [](const auto& record) { return record.id; });
    }

    /// Returns the fixed revision used by this immutable query fixture.
    /// @return Stable fixture revision; candidate contents never change during one currentness call.
    [[nodiscard]] core::Revision revision() const override {
        return core::Revision{19U};
    }

    /// Returns one candidate identity for currentness consistency verification.
    /// @param id Stable proposition identity requested by the resolver.
    /// @return The immutable candidate record when it belongs to this fixture.
    [[nodiscard]] std::optional<core::HypothesisRecord> hypothesis(const core::HypothesisId& id) const override {
        const auto found = std::ranges::find(records_, id, &core::HypothesisRecord::id);
        return found == records_.end() ? std::nullopt : std::optional<core::HypothesisRecord>{*found};
    }

    /// Rejects payload copying because candidate partition currentness must only need identity metadata.
    /// @param id Proposition identity whose payload slice was unexpectedly requested.
    /// @param byte_offset First byte requested by the caller.
    /// @param max_bytes Maximum number of bytes requested by the caller.
    /// @return No slice; this contract is outside the resolver path being tested.
    [[nodiscard]] std::optional<core::HypothesisPayloadSlice>
    hypothesis_payload_slice(const core::HypothesisId& id, std::size_t byte_offset,
                             std::size_t max_bytes) const override {
        static_cast<void>(id);
        static_cast<void>(byte_offset);
        static_cast<void>(max_bytes);
        return std::nullopt;
    }

    /// Rejects graph decoding because the CallTarget set resolver must not inspect DFG payloads.
    /// @param id Graph identity unexpectedly requested by the resolver.
    /// @param section Graph section unexpectedly requested by the resolver.
    /// @param offset First graph row unexpectedly requested by the resolver.
    /// @param limit Page size unexpectedly requested by the resolver.
    /// @return An unsupported-query diagnostic.
    [[nodiscard]] core::Result<core::HighPcodeGraphPage> hypothesis_graph_page(const core::HypothesisId& id,
                                                                               core::HighPcodeGraphSection section,
                                                                               std::size_t offset,
                                                                               std::size_t limit) const override {
        static_cast<void>(id);
        static_cast<void>(section);
        static_cast<void>(offset);
        static_cast<void>(limit);
        return unsupported_query_read<core::HighPcodeGraphPage>("graph-page");
    }

    /// Rejects recipe lookup because support details are not part of CallTarget set membership.
    /// @param id Recipe identity unexpectedly requested by the resolver.
    /// @return No recipe; this contract is outside the resolver path being tested.
    [[nodiscard]] std::optional<core::DerivationRecord> derivation(const core::DerivationId& id) const override {
        static_cast<void>(id);
        return std::nullopt;
    }

    /// Rejects proof enumeration because redundant recipe counts must not affect this partition token.
    /// @param conclusion Proposition whose recipes were unexpectedly requested.
    /// @param offset First recipe row requested by the caller.
    /// @param limit Maximum recipe rows requested by the caller.
    /// @return An unsupported-query diagnostic.
    [[nodiscard]] core::Result<core::SupportingDerivationPage>
    supporting_derivations(const core::HypothesisId& conclusion, std::size_t offset, std::size_t limit) const override {
        static_cast<void>(conclusion);
        static_cast<void>(offset);
        static_cast<void>(limit);
        return unsupported_query_read<core::SupportingDerivationPage>("supporting-derivations");
    }

    /// Rejects dependency traversal because candidate currentness is a direct subject-index read.
    /// @param id Proposition or owner identity unexpectedly traversed.
    /// @param mode Dependency direction unexpectedly requested.
    /// @param offset First dependency row requested by the caller.
    /// @param limit Maximum dependency rows requested by the caller.
    /// @return An unsupported-query diagnostic.
    [[nodiscard]] core::Result<core::HypothesisDependencyPage>
    hypothesis_dependencies(const core::HypothesisId& id, core::HypothesisDependencyMode mode, std::size_t offset,
                            std::size_t limit) const override {
        static_cast<void>(id);
        static_cast<void>(mode);
        static_cast<void>(offset);
        static_cast<void>(limit);
        return unsupported_query_read<core::HypothesisDependencyPage>("hypothesis-dependencies");
    }

    /// Returns one deterministic candidate page and records whether a continuation retained the requested scope.
    /// @param subject Stable candidate-set subject requested by the resolver.
    /// @param kind Optional candidate kind filter requested by the resolver.
    /// @param scope Optional exact applicability scope requested by the resolver.
    /// @param offset First filtered candidate row requested by the resolver.
    /// @param limit Maximum candidate rows requested; the public provider contract caps this at 64.
    /// @return A page matching the supplied filters or an invalid-argument diagnostic for unsupported bounds.
    [[nodiscard]] core::Result<core::HypothesisCandidatePage>
    hypothesis_candidates(const core::SubjectRef& subject, const std::optional<std::string>& kind,
                          const std::optional<core::ScopeRef>& scope, std::size_t offset,
                          std::size_t limit) const override {
        if (limit == 0U || limit > 64U || offset > records_.size())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "CallTarget fixture received invalid candidate page bounds"));
        if (offset > 0U && kind == core::call_target_hypothesis_kind && scope == requested_scope_)
            ++scoped_continuation_pages_;

        std::vector<const core::HypothesisRecord*> filtered;
        for (const auto& record : records_) {
            if (record.identity.subject == subject && (!kind || record.identity.kind == *kind) &&
                (!scope || record.identity.scope == *scope))
                filtered.push_back(&record);
        }
        if (offset > filtered.size())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "CallTarget fixture offset exceeds its filtered candidate set"));

        core::HypothesisCandidatePage page;
        page.subject = subject;
        page.offset = offset;
        page.total_items = filtered.size();
        const auto end = std::min(filtered.size(), offset + limit);
        for (auto index = offset; index < end; ++index) {
            const auto& record = *filtered[index];
            page.candidates.push_back(core::HypothesisCandidateSummary{
                record.id, record.identity.kind, record.identity.subject, record.identity.scope,
                record.identity.required_references, record.identity.payload_key.size(), true});
        }
        return page;
    }

    /// Rejects SameType traversal because no relation route belongs to CallTarget set membership.
    /// @param source Type occurrence unexpectedly used as a traversal root.
    /// @param options Traversal options unexpectedly supplied by the resolver.
    /// @return An unsupported-query diagnostic.
    [[nodiscard]] core::Result<core::SameTypeQueryResult>
    related_types(const core::TypeOccurrenceRef& source, const core::SameTypeQueryOptions& options) const override {
        static_cast<void>(source);
        static_cast<void>(options);
        return unsupported_query_read<core::SameTypeQueryResult>("same-type");
    }

    /// Rejects endpoint access reads because this fixture only models candidate membership.
    /// @param endpoint ABI endpoint unexpectedly requested by the resolver.
    /// @param offset First access row requested by the caller.
    /// @param limit Maximum access rows requested by the caller.
    /// @return An unsupported-query diagnostic.
    [[nodiscard]] core::Result<core::AbiCallEndpointFieldAccessPage>
    abi_call_endpoint_field_accesses(const core::HypothesisId& endpoint, std::size_t offset,
                                     std::size_t limit) const override {
        static_cast<void>(endpoint);
        static_cast<void>(offset);
        static_cast<void>(limit);
        return unsupported_query_read<core::AbiCallEndpointFieldAccessPage>("endpoint-field-access");
    }

    /// Rejects struct-field queries because field evidence does not participate in this call-target partition.
    /// @param target StructField query target unexpectedly requested by the resolver.
    /// @param options StructField filters unexpectedly requested by the resolver.
    /// @return An unsupported-query diagnostic.
    [[nodiscard]] core::Result<core::StructFieldQueryPage>
    struct_fields(core::StructFieldQueryTarget target, const core::StructFieldQueryOptions& options) const override {
        static_cast<void>(target);
        static_cast<void>(options);
        return unsupported_query_read<core::StructFieldQueryPage>("struct-fields");
    }

    /// Returns all IDs indexed under one subject for callers that explicitly request that unfiltered view.
    /// @param subject Stable semantic subject whose IDs are requested.
    /// @return IDs in stable record order; CallTarget currentness uses the filtered paging API instead.
    [[nodiscard]] std::vector<core::HypothesisId> for_subject(const core::SubjectRef& subject) const override {
        std::vector<core::HypothesisId> result;
        for (const auto& record : records_)
            if (record.identity.subject == subject)
                result.push_back(record.id);
        return result;
    }

    /// Returns no body candidates because function-body selection is outside this partition fixture.
    /// @param resource_identity Resource identity requested by the caller.
    /// @param entry Function entry requested by the caller.
    /// @return An empty stable candidate list.
    [[nodiscard]] std::vector<core::HypothesisId>
    function_body_candidates_at(std::string_view resource_identity, const core::Address& entry) const override {
        static_cast<void>(resource_identity);
        static_cast<void>(entry);
        return {};
    }

    /// Returns an empty listing because no function-body selection is modeled here.
    /// @param resource_identity Resource identity requested by the caller.
    /// @param entry Function entry requested by the caller.
    /// @return An empty candidate listing.
    [[nodiscard]] core::contracts::FunctionBodyCandidateListing
    function_body_candidate_listing(std::string_view resource_identity, const core::Address& entry) const override {
        static_cast<void>(resource_identity);
        static_cast<void>(entry);
        return {};
    }

    /// Returns no body candidates containing an address because this fixture has no body records.
    /// @param resource_identity Resource identity requested by the caller.
    /// @param address Program address requested by the caller.
    /// @return An empty stable candidate list.
    [[nodiscard]] std::vector<core::HypothesisId>
    function_body_candidates_containing(std::string_view resource_identity,
                                        const core::Address& address) const override {
        static_cast<void>(resource_identity);
        static_cast<void>(address);
        return {};
    }

    /// Returns no function names because naming hypotheses are outside this partition fixture.
    /// @param resource_identity Resource identity requested by the caller.
    /// @param entry Function entry requested by the caller.
    /// @return An empty stable candidate list.
    [[nodiscard]] std::vector<core::HypothesisId>
    function_name_candidates_at(std::string_view resource_identity, const core::Address& entry) const override {
        static_cast<void>(resource_identity);
        static_cast<void>(entry);
        return {};
    }

    /// Returns no body selection because this fixture does not model user preferences.
    /// @param resource_identity Resource identity requested by the caller.
    /// @param entry Function entry requested by the caller.
    /// @return An empty selection with no conflict.
    [[nodiscard]] core::contracts::FunctionBodySelection
    function_body_selection_at(std::string_view resource_identity, const core::Address& entry) const override {
        static_cast<void>(resource_identity);
        static_cast<void>(entry);
        return {};
    }

    /// Returns the fixture's supported CallTarget propositions for completeness of the pinned view.
    /// @return Stable IDs for every candidate marked eligible by the candidate page provider.
    [[nodiscard]] std::vector<core::HypothesisId> eligible_hypotheses() const override {
        return for_subject(subject_);
    }

    /// Returns no derivations because the test concerns membership and eligibility summaries only.
    /// @return An empty derivation list.
    [[nodiscard]] std::vector<core::DerivationId> eligible_derivations() const override {
        return {};
    }

    /// Returns no activation tags because this immutable fake does not model proof recipes.
    /// @param id Derivation identity whose tags were unexpectedly requested.
    /// @return An empty activation list.
    [[nodiscard]] std::vector<core::SupportActivationId>
    active_activations_of(const core::DerivationId& id) const override {
        static_cast<void>(id);
        return {};
    }

    /// Returns no prior publication tags because producer reconciliation is outside this fixture.
    /// @param producer_id Producer identity requested by the caller.
    /// @param scope Applicability scope requested by the caller.
    /// @return An empty publication-activation list.
    [[nodiscard]] std::vector<std::pair<core::DerivationId, core::SupportActivationId>>
    producer_publication_activations(std::string_view producer_id, const core::ScopeRef& scope) const override {
        static_cast<void>(producer_id);
        static_cast<void>(scope);
        return {};
    }

    /// Returns no recipe for an activation because this fixture does not model event support.
    /// @param id Activation tag requested by the caller.
    /// @return No matching derivation.
    [[nodiscard]] std::optional<core::DerivationRecord>
    derivation_for_activation(const core::SupportActivationId& id) const override {
        static_cast<void>(id);
        return std::nullopt;
    }

    /// Reports whether a later page used the exact requested scope rather than a broader subject scan.
    /// @return True after the expected scoped continuation call has been observed.
    [[nodiscard]] bool saw_scoped_continuation() const noexcept {
        return scoped_continuation_pages_ > 0U;
    }

private:
    /// Adds one immutable generic identity whose metadata is sufficient for the currentness resolver.
    /// @param payload Stable unique payload marker used to keep each candidate identity distinct.
    /// @param scope Applicability scope assigned to this candidate record.
    void add_candidate(std::string payload, core::ScopeRef scope) {
        records_.push_back(core::HypothesisRecord::create(core::HypothesisIdentity{
            std::string{core::call_target_hypothesis_kind}, subject_, std::move(payload), std::move(scope), {}}));
    }

    /// Exact subject shared by all requested and distractor candidate rows.
    core::SubjectRef subject_;
    /// Scope the currentness request must keep on every candidate page.
    core::ScopeRef requested_scope_;
    /// Immutable identity rows returned by this pinned query fixture.
    std::vector<core::HypothesisRecord> records_;
    /// Count of continuation pages that preserved the exact CallTarget scope.
    mutable std::size_t scoped_continuation_pages_{};
};

/// Verifies the resolver keeps the exact CallTarget scope on a second page when another scope shares the subject.
TEST(RuntimeInfrastructureTest, CallTargetPartitionCurrentnessRetainsScopeAcrossPages) {
    const core::SubjectRef subject{"call-target:scope-page-regression"};
    const core::ScopeRef requested_scope{"resource:requested"};
    MixedScopeCallTargetQuery query{subject, requested_scope};
    const auto key = core::contracts::encode_call_target_query_partition_key(
        core::contracts::CallTargetQueryPartition{subject, requested_scope});
    ASSERT_TRUE(key) << (key ? "" : key.error().message);
    const core::contracts::AnalyzerPartitionRead partition{core::contracts::AnalyzerPartitionKind::call_target_set,
                                                           *key, "placeholder", true};

    const auto token = recode::runtime::analysis::current_analyzer_partition_fingerprint(partition, query);

    ASSERT_TRUE(token) << (token ? "" : token.error().message);
    EXPECT_TRUE(query.saw_scoped_continuation());
    EXPECT_TRUE(token->starts_with("analyzer-partition-sha256-v1-"));
}

} // namespace
} // namespace recode::runtime::tests
