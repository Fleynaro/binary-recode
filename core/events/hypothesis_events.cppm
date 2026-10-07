// Module purpose: This module defines portable, bounded, versioned event payloads for immutable hypotheses, sufficient
// derivation recipes, support activation lifecycle, completed producer publication sets, and semantic authority cuts.
// The event log stores these bytes as authority; runtime projections decode them without invoking analyzer or resolver
// code.
export module recode.core.events.hypothesis;

import std;
import recode.core.diagnostics;
import recode.core.events.event;
import recode.core.condition_expression;
import recode.core.function_candidates;
import recode.core.high_pcode_graph;
import recode.core.hypothesis;
import recode.core.identifiers;
import recode.core.type_aggregate;
import recode.core.contracts.project_query;

export namespace recode::core::events {

/// Stable event spelling for the first publication of an immutable hypothesis record.
inline constexpr std::string_view hypothesis_recorded_event_type{"HypothesisRecorded"};
/// Stable event spelling for the first publication of an immutable sufficient recipe.
inline constexpr std::string_view derivation_recorded_event_type{"DerivationRecorded"};
/// Stable event spelling for one support assertion becoming active.
inline constexpr std::string_view support_activated_event_type{"HypothesisSupportActivated"};
/// Stable event spelling for one previously observed support assertion being withdrawn.
inline constexpr std::string_view support_withdrawn_event_type{"HypothesisSupportWithdrawn"};
/// Stable event spelling for an atomically replaced complete producer/scope publication set.
inline constexpr std::string_view producer_publication_set_recorded_event_type{"HypothesisProducerPublicationSet"};
/// Stable event spelling for a resource's one-way switch to hypothesis-backed semantic authority.
inline constexpr std::string_view semantic_authority_changed_event_type{"SemanticAuthorityChanged"};
/// Schema version understood by this event module and its replay adapters.
inline constexpr std::uint32_t hypothesis_event_schema_version{1};

/// Carries one decoded immutable recipe activation without embedding mutable registry state in its target.
struct HypothesisSupportActivation {
    /// Existing sufficient derivation recipe made visible by this assertion.
    DerivationId derivation_id;
    /// One-shot activation identity that later withdrawal events must name exactly.
    SupportActivationId activation_id;

    /// Compares the immutable recipe/tag pair used by event round-trip validation.
    friend bool operator==(const HypothesisSupportActivation&, const HypothesisSupportActivation&) = default;
};

/// Carries one decoded withdrawal of an observed support activation.
struct HypothesisSupportWithdrawal {
    /// Previously recorded activation tag whose visibility is being withdrawn.
    SupportActivationId activation_id;

    /// Compares the exact assertion tag retired by one withdrawal event.
    friend bool operator==(const HypothesisSupportWithdrawal&, const HypothesisSupportWithdrawal&) = default;
};

/// Describes one completed producer run's entire live support set for one exact scope and input fingerprint.
struct HypothesisProducerPublicationSet {
    /// Stable producer namespace shared across semantic-version upgrades.
    std::string producer_id;
    /// Semantic rule/build/configuration version that produced this completed set.
    std::string producer_version;
    /// Stable scope whose prior publication set this completed run replaces.
    ScopeRef scope;
    /// Fingerprint of the exact analyzer read set, including negative/partition dependencies when available.
    std::string read_set_fingerprint;
    /// Complete supported recipe set; each derivation appears at most once in canonical order.
    std::vector<HypothesisSupportActivation> activations;

    /// Compares the complete producer publication contract used by event round-trip and idempotency checks.
    friend bool operator==(const HypothesisProducerPublicationSet&, const HypothesisProducerPublicationSet&) = default;
};

/// Holds one complete immutable record or support-lifecycle operation decoded from a hypothesis event.
using HypothesisEvent = std::variant<HypothesisRecord, DerivationRecord, HypothesisSupportActivation,
                                     HypothesisSupportWithdrawal, HypothesisProducerPublicationSet>;

/// Creates the durable event that moves one resource kind from legacy to hypothesis authority.
/// @param project Project that owns the resource's semantic authority.
/// @param resource_identity Stable resource key used in the affected hypothesis subjects.
/// @param kind Semantic category whose authority is being switched.
/// @param correlation Trace identifier associated with the authority change.
/// @param source Producer responsible for the explicit authority cut.
/// @param idempotency_key Optional command identity that deduplicates this explicit cut.
/// @return Authority-change event draft, or an error when the resource or kind is invalid.
[[nodiscard]] inline Result<EventDraft>
semantic_authority_changed(const ProjectId& project, std::string_view resource_identity, contracts::SemanticKind kind,
                           const CorrelationId& correlation, std::string source = "user",
                           std::string idempotency_key = {}) {
    const auto kind_key = contracts::semantic_kind_key(kind);
    if (resource_identity.empty() || kind_key.empty())
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "A semantic authority cut requires a resource and known semantic kind"));
    const auto resource = std::string{resource_identity};
    const auto aggregate = "semantic-authority:" + resource + ":" + std::string{kind_key};
    const auto payload =
        encode_fields({{"resource", resource}, {"kind", std::string{kind_key}}, {"authority", "hypothesis"}});
    return EventDraft{project,
                      "semantic-authority",
                      aggregate,
                      std::string{semantic_authority_changed_event_type},
                      hypothesis_event_schema_version,
                      correlation,
                      std::nullopt,
                      std::move(source),
                      std::move(idempotency_key),
                      payload};
}

namespace hypothesis_event_detail {

/// Limits one event payload so a corrupted length/count cannot request unbounded decoder allocation.
inline constexpr std::size_t maximum_payload_bytes{64U * 1024U * 1024U};
/// Bounds the number of independently length-framed components in one event record.
inline constexpr std::uint64_t maximum_component_count{1'000'000U};

/// Builds one strict little-endian length-prefixed payload while enforcing the decoder's size contract.
class PayloadBuilder final {
public:
    /// Reserves the fixed-width component-count header that finish() patches after all appends succeed.
    PayloadBuilder() : bytes_(sizeof(std::uint64_t), '\0') {}

    /// Appends one opaque byte string and fails before exceeding the bounded replay payload size.
    /// @param value Component bytes that may include nulls, delimiters, or non-ASCII text.
    /// @return Success, or a resource diagnostic when the count or byte budget is exhausted.
    [[nodiscard]] Result<void> append(std::string_view value) {
        constexpr auto length_bytes = sizeof(std::uint64_t);
        if (component_count_ >= maximum_component_count || value.size() > maximum_payload_bytes - length_bytes ||
            bytes_.size() > maximum_payload_bytes - length_bytes - value.size())
            return std::unexpected(Error::make(
                DiagnosticCode::resource_unavailable, "A hypothesis event exceeds its bounded payload limit",
                "Split the publication into smaller immutable hypothesis or support events."));

        append_u64(bytes_, static_cast<std::uint64_t>(value.size()));
        bytes_.append(value);
        ++component_count_;
        return {};
    }

    /// Patches the component count after a complete payload has been assembled.
    /// @return Owned binary payload with a fixed-width count followed by length-prefixed components.
    [[nodiscard]] Result<std::string> finish() && {
        if (component_count_ == 0)
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "A hypothesis event cannot contain an empty component list"));
        patch_u64(bytes_, 0, component_count_);
        return std::move(bytes_);
    }

private:
    /// Writes a fixed-width little-endian count or component length.
    /// @param destination Payload currently being assembled.
    /// @param value Unsigned value encoded in exactly eight little-endian bytes.
    static void append_u64(std::string& destination, std::uint64_t value) {
        for (unsigned shift = 0; shift < 64U; shift += 8U)
            destination.push_back(static_cast<char>((value >> shift) & 0xffU));
    }

    /// Replaces an existing eight-byte header without changing the payload size.
    /// @param destination Payload whose reserved count header is being filled.
    /// @param offset Byte offset at which the little-endian value begins.
    /// @param value Unsigned value encoded in exactly eight little-endian bytes.
    static void patch_u64(std::string& destination, std::size_t offset, std::uint64_t value) {
        for (unsigned shift = 0; shift < 64U; shift += 8U)
            destination[offset + shift / 8U] = static_cast<char>((value >> shift) & 0xffU);
    }

    /// Binary event bytes beginning with a reserved component-count header.
    std::string bytes_;
    /// Number of component frames appended before finish().
    std::uint64_t component_count_{};
};

/// Reads one fixed-width little-endian integer from a bounded payload slice.
/// @param payload Complete binary event payload.
/// @param offset Current byte offset, advanced past the decoded integer on success.
/// @return Integer value, or a corruption diagnostic when fewer than eight bytes remain.
[[nodiscard]] Result<std::uint64_t> read_u64(std::string_view payload, std::size_t& offset) {
    if (offset > payload.size() || payload.size() - offset < sizeof(std::uint64_t))
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           "A hypothesis event contains a truncated length or component count"));
    std::uint64_t value{};
    for (unsigned shift = 0; shift < 64U; shift += 8U)
        value |= static_cast<std::uint64_t>(static_cast<std::uint8_t>(payload[offset++])) << shift;
    return value;
}

/// Decodes every length-prefixed component while rejecting oversized, truncated, or trailing data.
/// @param payload Binary event bytes produced by PayloadBuilder.
/// @return Owned component strings when the complete payload is structurally valid.
[[nodiscard]] Result<std::vector<std::string>> decode_components(std::string_view payload) {
    if (payload.size() > maximum_payload_bytes)
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           "A hypothesis event exceeds the supported replay payload limit"));
    std::size_t offset{};
    const auto count = read_u64(payload, offset);
    if (!count)
        return std::unexpected(count.error());
    if (*count == 0 || *count > maximum_component_count || *count > payload.size() / sizeof(std::uint64_t))
        return std::unexpected(
            Error::make(DiagnosticCode::event_corrupt, "A hypothesis event contains an invalid component count"));

    std::vector<std::string> result;
    result.reserve(static_cast<std::size_t>(*count));
    for (std::uint64_t index = 0; index < *count; ++index) {
        const auto length = read_u64(payload, offset);
        if (!length)
            return std::unexpected(length.error());
        if (*length > payload.size() - offset)
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "A hypothesis event component length exceeds its remaining bytes"));
        result.emplace_back(payload.substr(offset, static_cast<std::size_t>(*length)));
        offset += static_cast<std::size_t>(*length);
    }
    if (offset != payload.size())
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           "A hypothesis event contains trailing bytes after its final component"));
    return result;
}

/// Parses a canonical decimal count without accepting signs, prefixes, or trailing text.
/// @param value Encoded decimal component count.
/// @return Parsed size value, or a corruption diagnostic for malformed or overflowing text.
[[nodiscard]] Result<std::size_t> parse_count(std::string_view value) {
    std::uint64_t parsed{};
    const auto [end, error] = std::from_chars(value.data(), value.data() + value.size(), parsed);
    if (value.empty() || error != std::errc{} || end != value.data() + value.size() || parsed > maximum_component_count)
        return std::unexpected(
            Error::make(DiagnosticCode::event_corrupt, "A hypothesis event contains an invalid reference count"));
    return static_cast<std::size_t>(parsed);
}

/// Validates a decoded hypothesis before the caller can publish or replay it.
/// @param record Immutable record decoded from the event payload.
/// @return The verified record, or a corruption diagnostic for an empty or mismatched identity.
[[nodiscard]] Result<HypothesisRecord> verify_hypothesis(HypothesisRecord record) {
    if (record.id.empty() || record.identity.kind.empty() || record.identity.subject.empty() ||
        !std::ranges::is_sorted(record.identity.required_references) ||
        std::adjacent_find(record.identity.required_references.begin(), record.identity.required_references.end()) !=
            record.identity.required_references.end() ||
        std::ranges::any_of(record.identity.required_references, &HypothesisId::empty) ||
        hypothesis_id_for(record.canonical_key) != record.id ||
        canonical_hypothesis_key(record.identity) != record.canonical_key)
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           "A hypothesis event ID does not match its canonical identity fields"));
    if (record.identity.kind == "FunctionBodyHypothesis.v1") {
        const auto subject = decode_function_body_subject(record.identity.subject);
        if (!subject)
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "A function-body event contains an invalid canonical subject"));
        const auto body = decode_function_body_hypothesis_payload(record.identity.payload_key);
        if (!body)
            return std::unexpected(body.error());
        if (subject->entry != body->entry)
            return std::unexpected(Error::make(
                DiagnosticCode::event_corrupt, "A function-body event payload entry disagrees with its stable subject",
                "Regenerate the candidate from matching resource, address-space, and entry fields."));
    }
    if (record.identity.kind == "FunctionNameHypothesis.v1") {
        const auto subject = decode_function_name_subject(record.identity.subject);
        if (!subject || record.identity.payload_key.empty() || record.identity.required_references.size() != 1U)
            return std::unexpected(Error::make(
                DiagnosticCode::event_corrupt,
                "A function-name event requires a canonical entry subject, non-empty name, and one exact body owner"));
    }
    if (record.identity.kind == "FunctionSelectionPreference.v1") {
        const auto subject = decode_function_selection_subject(record.identity.subject);
        const HypothesisId candidate{record.identity.payload_key};
        if (!subject || candidate.empty() || record.identity.required_references.size() != 1U ||
            record.identity.required_references.front() != candidate)
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "A function-selection event requires a canonical entry, one "
                                               "candidate ID, and the same required owner"));
    }
    if (record.identity.kind == high_control_flow_graph_hypothesis_kind) {
        const auto payload = decode_high_control_flow_graph_payload(record.identity.payload_key);
        if (!payload || record.identity.required_references.size() != 1U)
            return std::unexpected(
                Error::make(DiagnosticCode::event_corrupt,
                            "A High CFG event must contain a valid typed payload and exactly one function-body owner"));
    }
    if (record.identity.kind == function_data_flow_graph_hypothesis_kind) {
        const auto payload = decode_function_data_flow_graph_payload(record.identity.payload_key);
        if (!payload || record.identity.required_references.size() != 2U)
            return std::unexpected(Error::make(
                DiagnosticCode::event_corrupt,
                "A DFG event must contain a valid typed payload, one body owner, and one exact High CFG owner"));
    }
    if (record.identity.kind == condition_expression_hypothesis_kind) {
        const auto payload = decode_condition_expression_extraction(record.identity.payload_key);
        if (!payload || record.identity.required_references.size() != 1U ||
            record.identity.required_references.front() != payload->graph_id)
            return std::unexpected(Error::make(
                DiagnosticCode::event_corrupt,
                "A condition-expression event must contain a valid extraction and exactly its owning DFG reference"));
    }
    if (record.identity.kind == condition_edge_guard_hypothesis_kind) {
        const auto payload = decode_condition_edge_guard_payload(record.identity.payload_key);
        std::vector<HypothesisId> expected_references;
        if (payload) {
            expected_references = {payload->cfg_id, payload->dfg_id};
            if (payload->condition_hypothesis_id)
                expected_references.push_back(*payload->condition_hypothesis_id);
            std::ranges::sort(expected_references);
        }
        if (!payload || record.identity.required_references != expected_references)
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "A CFG edge-guard event must contain a valid payload and "
                                               "exactly its graph and source-condition owners"));
    }
    if (record.identity.kind == type_aggregate_hypothesis_kind) {
        // Event replay validates the typed group encoding and exact owner IDs here; the project preflight resolves
        // StructField records and checks that every overlap is covered by one same-slot explicit member group.
        const auto payload = decode_type_aggregate_hypothesis_payload(record.identity.payload_key);
        if (!payload || record.identity.required_references != payload->field_hypothesis_ids)
            return std::unexpected(Error::make(
                DiagnosticCode::event_corrupt,
                "A type aggregate event must contain a supported typed payload and exactly its named field owners"));
    }
    return record;
}

/// Validates a decoded recipe before the caller can publish or replay it.
/// @param record Immutable recipe decoded from the event payload.
/// @return The verified recipe, or a corruption diagnostic for an empty or mismatched identity.
[[nodiscard]] Result<DerivationRecord> verify_derivation(DerivationRecord record) {
    if (record.id.empty() || record.conclusion.empty() || record.recipe_key.empty() ||
        !std::ranges::is_sorted(record.premises) ||
        std::adjacent_find(record.premises.begin(), record.premises.end()) != record.premises.end() ||
        std::ranges::any_of(record.premises, &HypothesisId::empty) ||
        derivation_id_for(record.conclusion, record.recipe_key, record.premises, record.scope) != record.id)
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           "A derivation event ID does not match its canonical recipe fields"));
    return record;
}

} // namespace hypothesis_event_detail

/// Creates a durable event draft for one immutable hypothesis record.
/// @param project Project whose event history owns this proposition.
/// @param record Immutable proposition whose identity and required references are serialized.
/// @param correlation Logical operation correlation used to join the event with its request.
/// @param source Service or producer name recorded as the event origin.
/// @return Versioned event draft, or a diagnostic when the record is invalid or exceeds the payload bound.
[[nodiscard]] Result<EventDraft> hypothesis_recorded(const ProjectId& project, const HypothesisRecord& record,
                                                     const CorrelationId& correlation,
                                                     std::string source = "hypothesis") {
    auto verified = hypothesis_event_detail::verify_hypothesis(record);
    if (!verified)
        return std::unexpected(verified.error());

    hypothesis_event_detail::PayloadBuilder payload;
    // Each append is checked so an oversized identity cannot leave a partially built event draft.
    const auto append = [&](std::string_view value) { return payload.append(value); };
    const auto required_count = std::to_string(record.identity.required_references.size());
    if (const auto result = append(hypothesis_recorded_event_type); !result)
        return std::unexpected(result.error());
    if (const auto result = append(record.id.value()); !result)
        return std::unexpected(result.error());
    if (const auto result = append(record.identity.kind); !result)
        return std::unexpected(result.error());
    if (const auto result = append(record.identity.subject.value()); !result)
        return std::unexpected(result.error());
    if (const auto result = append(record.identity.payload_key); !result)
        return std::unexpected(result.error());
    if (const auto result = append(record.identity.scope.value()); !result)
        return std::unexpected(result.error());
    if (const auto result = append(required_count); !result)
        return std::unexpected(result.error());
    for (const auto& reference : record.identity.required_references)
        if (const auto result = append(reference.value()); !result)
            return std::unexpected(result.error());

    auto encoded = std::move(payload).finish();
    if (!encoded)
        return std::unexpected(encoded.error());
    const auto aggregate_id = record.id.value();
    return EventDraft{project,
                      "hypothesis",
                      aggregate_id,
                      std::string{hypothesis_recorded_event_type},
                      hypothesis_event_schema_version,
                      correlation,
                      std::nullopt,
                      std::move(source),
                      "hypothesis-recorded:" + aggregate_id,
                      std::move(*encoded)};
}

/// Creates a durable event draft for one independently sufficient derivation recipe.
/// @param project Project whose event history owns the recipe.
/// @param record Immutable recipe with exact conclusion, rule key, scope, and AND-premises.
/// @param correlation Logical operation correlation used to join the event with its request.
/// @param source Service or producer name recorded as the event origin.
/// @return Versioned event draft, or a diagnostic when the recipe is invalid or exceeds the payload bound.
[[nodiscard]] Result<EventDraft> derivation_recorded(const ProjectId& project, const DerivationRecord& record,
                                                     const CorrelationId& correlation,
                                                     std::string source = "hypothesis") {
    auto verified = hypothesis_event_detail::verify_derivation(record);
    if (!verified)
        return std::unexpected(verified.error());

    hypothesis_event_detail::PayloadBuilder payload;
    // Each append is checked so an oversized recipe cannot leave a partially built event draft.
    const auto append = [&](std::string_view value) { return payload.append(value); };
    const auto premise_count = std::to_string(record.premises.size());
    if (const auto result = append(derivation_recorded_event_type); !result)
        return std::unexpected(result.error());
    if (const auto result = append(record.id.value()); !result)
        return std::unexpected(result.error());
    if (const auto result = append(record.conclusion.value()); !result)
        return std::unexpected(result.error());
    if (const auto result = append(record.recipe_key); !result)
        return std::unexpected(result.error());
    if (const auto result = append(record.scope.value()); !result)
        return std::unexpected(result.error());
    if (const auto result = append(premise_count); !result)
        return std::unexpected(result.error());
    for (const auto& premise : record.premises)
        if (const auto result = append(premise.value()); !result)
            return std::unexpected(result.error());

    auto encoded = std::move(payload).finish();
    if (!encoded)
        return std::unexpected(encoded.error());
    const auto aggregate_id = record.id.value();
    return EventDraft{project,
                      "derivation",
                      aggregate_id,
                      std::string{derivation_recorded_event_type},
                      hypothesis_event_schema_version,
                      correlation,
                      std::nullopt,
                      std::move(source),
                      "derivation-recorded:" + aggregate_id,
                      std::move(*encoded)};
}

/// Creates a durable event draft for one fresh support activation assertion.
/// @param project Project whose event history owns the activation.
/// @param derivation_id Existing immutable recipe being asserted.
/// @param activation_id Unique causal assertion ID that later withdrawal must name.
/// @param correlation Logical operation correlation used to join the event with its request.
/// @param source Service or producer name recorded as the event origin.
/// @return Versioned event draft, or a diagnostic when an ID is empty or the payload exceeds its bound.
[[nodiscard]] Result<EventDraft> support_activated(const ProjectId& project, const DerivationId& derivation_id,
                                                   const SupportActivationId& activation_id,
                                                   const CorrelationId& correlation,
                                                   std::string source = "hypothesis") {
    if (derivation_id.empty() || activation_id.empty())
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument, "A support activation requires recipe and activation IDs"));
    hypothesis_event_detail::PayloadBuilder payload;
    if (const auto result = payload.append(support_activated_event_type); !result)
        return std::unexpected(result.error());
    if (const auto result = payload.append(derivation_id.value()); !result)
        return std::unexpected(result.error());
    if (const auto result = payload.append(activation_id.value()); !result)
        return std::unexpected(result.error());
    auto encoded = std::move(payload).finish();
    if (!encoded)
        return std::unexpected(encoded.error());

    return EventDraft{project,
                      "support-activation",
                      activation_id.value(),
                      std::string{support_activated_event_type},
                      hypothesis_event_schema_version,
                      correlation,
                      std::nullopt,
                      std::move(source),
                      "support-activated:" + activation_id.value() + ":" + derivation_id.value(),
                      std::move(*encoded)};
}

/// Creates a durable event draft withdrawing one previously observed support activation tag.
/// @param project Project whose event history owns the withdrawal.
/// @param activation_id Exact active assertion tag being withdrawn.
/// @param correlation Logical operation correlation used to join the event with its request.
/// @param source Service or producer name recorded as the event origin.
/// @return Versioned event draft, or a diagnostic when the tag is empty or the payload exceeds its bound.
[[nodiscard]] Result<EventDraft> support_withdrawn(const ProjectId& project, const SupportActivationId& activation_id,
                                                   const CorrelationId& correlation,
                                                   std::string source = "hypothesis") {
    if (activation_id.empty())
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument, "A support withdrawal requires an activation ID"));
    hypothesis_event_detail::PayloadBuilder payload;
    if (const auto result = payload.append(support_withdrawn_event_type); !result)
        return std::unexpected(result.error());
    if (const auto result = payload.append(activation_id.value()); !result)
        return std::unexpected(result.error());
    auto encoded = std::move(payload).finish();
    if (!encoded)
        return std::unexpected(encoded.error());

    return EventDraft{project,
                      "support-activation",
                      activation_id.value(),
                      std::string{support_withdrawn_event_type},
                      hypothesis_event_schema_version,
                      correlation,
                      std::nullopt,
                      std::move(source),
                      "support-withdrawn:" + activation_id.value(),
                      std::move(*encoded)};
}

/// Creates one durable completed publication set that atomically replaces a producer's prior set for one scope.
/// @param project Project whose event history owns the completed set.
/// @param publication Producer namespace/version, exact scope, input fingerprint, and complete support output.
/// @param correlation Logical operation correlation used to join this event with its analysis run.
/// @param source Service identity recorded as the event origin.
/// @return Versioned event draft, or a diagnostic for incomplete identity, duplicate derivations, or size overflow.
[[nodiscard]] Result<EventDraft> producer_publication_set_recorded(const ProjectId& project,
                                                                   const HypothesisProducerPublicationSet& publication,
                                                                   const CorrelationId& correlation,
                                                                   std::string source = "hypothesis-producer") {
    if (publication.producer_id.empty() || publication.producer_version.empty() || publication.scope.value().empty() ||
        publication.read_set_fingerprint.empty())
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument,
                        "A completed producer publication requires producer, version, scope, and read-set fingerprint",
                        "Publish only after the producer has completed against a bounded, identified input set."));

    auto activations = publication.activations;
    std::ranges::sort(activations, {}, &HypothesisSupportActivation::derivation_id);
    if (activations.size() > (hypothesis_event_detail::maximum_component_count - 6U) / 2U)
        return std::unexpected(Error::make(
            DiagnosticCode::resource_unavailable, "A producer publication set exceeds its bounded activation limit",
            "Split work into stable producer scopes before publishing the completed set."));
    std::set<SupportActivationId> activation_ids;
    for (std::size_t index = 0; index < activations.size(); ++index) {
        const auto& activation = activations[index];
        if (activation.derivation_id.empty() || activation.activation_id.empty())
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument,
                            "A completed producer publication contains an empty recipe or activation ID"));
        if (index > 0U && activations[index - 1U].derivation_id == activation.derivation_id)
            return std::unexpected(
                Error::make(DiagnosticCode::conflict,
                            "A producer publication set may contain only one activation for each derivation",
                            "Deduplicate equivalent producer outputs before forming the completed publication set."));
        if (!activation_ids.insert(activation.activation_id).second)
            return std::unexpected(
                Error::make(DiagnosticCode::conflict,
                            "A producer publication set cannot reuse one activation tag for multiple derivations"));
    }

    hypothesis_event_detail::PayloadBuilder payload;
    for (const auto& component : {std::string{producer_publication_set_recorded_event_type}, publication.producer_id,
                                  publication.producer_version, publication.scope.value(),
                                  publication.read_set_fingerprint, std::to_string(activations.size())})
        if (const auto result = payload.append(component); !result)
            return std::unexpected(result.error());
    for (const auto& activation : activations) {
        if (const auto result = payload.append(activation.derivation_id.value()); !result)
            return std::unexpected(result.error());
        if (const auto result = payload.append(activation.activation_id.value()); !result)
            return std::unexpected(result.error());
    }
    auto encoded = std::move(payload).finish();
    if (!encoded)
        return std::unexpected(encoded.error());

    std::string owner_key;
    owner_key.reserve(publication.producer_id.size() + publication.scope.value().size() + 32U);
    owner_key += std::to_string(publication.producer_id.size());
    owner_key.push_back(':');
    owner_key += publication.producer_id;
    owner_key += std::to_string(publication.scope.value().size());
    owner_key.push_back(':');
    owner_key += publication.scope.value();
    const auto aggregate_id = "producer-scope-sha256-v1-" + hypothesis_digest_hex(owner_key);
    const auto idempotency_key = "producer-publication-sha256-v1-" + hypothesis_digest_hex(*encoded);
    return EventDraft{project,
                      "hypothesis-producer-publication",
                      aggregate_id,
                      std::string{producer_publication_set_recorded_event_type},
                      hypothesis_event_schema_version,
                      correlation,
                      std::nullopt,
                      std::move(source),
                      idempotency_key,
                      std::move(*encoded)};
}

/// Decodes and validates one versioned hypothesis event payload without consulting runtime state.
/// @param event_type Stable event spelling from its envelope.
/// @param schema_version Event payload schema version recorded by the event store.
/// @param payload Length-prefixed immutable event bytes to decode.
/// @return Typed immutable event data, or a corruption diagnostic for unsupported or inconsistent bytes.
[[nodiscard]] Result<HypothesisEvent>
decode_hypothesis_event_payload(std::string_view event_type, std::uint32_t schema_version, std::string_view payload) {
    if (schema_version != hypothesis_event_schema_version)
        return std::unexpected(
            Error::make(DiagnosticCode::event_corrupt, "A hypothesis event uses an unsupported schema version"));
    auto components = hypothesis_event_detail::decode_components(payload);
    if (!components)
        return std::unexpected(components.error());
    if (components->empty() || components->front() != event_type)
        return std::unexpected(
            Error::make(DiagnosticCode::event_corrupt, "A hypothesis event payload does not match its envelope type"));

    // Centralize exact component-count checks for fixed-size support lifecycle event records.
    const auto require_count = [&](std::size_t expected) -> Result<void> {
        if (components->size() != expected)
            return std::unexpected(
                Error::make(DiagnosticCode::event_corrupt, "A hypothesis event contains a missing or extra component"));
        return {};
    };
    if (event_type == hypothesis_recorded_event_type) {
        if (components->size() < 7U)
            return std::unexpected(
                Error::make(DiagnosticCode::event_corrupt, "A hypothesis event is missing identity fields"));
        auto reference_count = hypothesis_event_detail::parse_count(components->at(6));
        if (!reference_count)
            return std::unexpected(reference_count.error());
        if (components->size() != 7U + *reference_count)
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "A hypothesis event reference count disagrees with its fields"));
        std::vector<HypothesisId> references;
        references.reserve(*reference_count);
        for (std::size_t index = 0; index < *reference_count; ++index)
            references.emplace_back(components->at(7U + index));
        auto record = HypothesisRecord::restore(HypothesisId{components->at(1)},
                                                HypothesisIdentity{components->at(2), SubjectRef{components->at(3)},
                                                                   components->at(4), ScopeRef{components->at(5)},
                                                                   std::move(references)});
        auto verified = hypothesis_event_detail::verify_hypothesis(std::move(record));
        if (!verified)
            return std::unexpected(verified.error());
        return HypothesisEvent{std::move(*verified)};
    }
    if (event_type == derivation_recorded_event_type) {
        if (components->size() < 6U)
            return std::unexpected(
                Error::make(DiagnosticCode::event_corrupt, "A derivation event is missing recipe identity fields"));
        auto premise_count = hypothesis_event_detail::parse_count(components->at(5));
        if (!premise_count)
            return std::unexpected(premise_count.error());
        if (components->size() != 6U + *premise_count)
            return std::unexpected(
                Error::make(DiagnosticCode::event_corrupt, "A derivation premise count disagrees with its fields"));
        std::vector<HypothesisId> premises;
        premises.reserve(*premise_count);
        for (std::size_t index = 0; index < *premise_count; ++index)
            premises.emplace_back(components->at(6U + index));
        auto record = DerivationRecord::restore(DerivationId{components->at(1)}, HypothesisId{components->at(2)},
                                                components->at(3), std::move(premises), ScopeRef{components->at(4)});
        auto verified = hypothesis_event_detail::verify_derivation(std::move(record));
        if (!verified)
            return std::unexpected(verified.error());
        return HypothesisEvent{std::move(*verified)};
    }
    if (event_type == support_activated_event_type) {
        if (const auto valid = require_count(3U); !valid)
            return std::unexpected(valid.error());
        if (components->at(1).empty() || components->at(2).empty())
            return std::unexpected(
                Error::make(DiagnosticCode::event_corrupt, "A support activation event contains an empty stable ID"));
        return HypothesisEvent{
            HypothesisSupportActivation{DerivationId{components->at(1)}, SupportActivationId{components->at(2)}}};
    }
    if (event_type == support_withdrawn_event_type) {
        if (const auto valid = require_count(2U); !valid)
            return std::unexpected(valid.error());
        if (components->at(1).empty())
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "A support withdrawal event contains an empty activation ID"));
        return HypothesisEvent{HypothesisSupportWithdrawal{SupportActivationId{components->at(1)}}};
    }
    if (event_type == producer_publication_set_recorded_event_type) {
        if (components->size() < 6U)
            return std::unexpected(
                Error::make(DiagnosticCode::event_corrupt,
                            "A completed producer publication is missing its identity or activation-count fields"));
        const auto activation_count = hypothesis_event_detail::parse_count(components->at(5));
        if (!activation_count || *activation_count > (hypothesis_event_detail::maximum_component_count - 6U) / 2U ||
            components->size() != 6U + *activation_count * 2U)
            return std::unexpected(
                Error::make(DiagnosticCode::event_corrupt,
                            "A producer publication activation count disagrees with its bounded payload"));
        HypothesisProducerPublicationSet publication;
        publication.producer_id = components->at(1);
        publication.producer_version = components->at(2);
        publication.scope = ScopeRef{components->at(3)};
        publication.read_set_fingerprint = components->at(4);
        if (publication.producer_id.empty() || publication.producer_version.empty() ||
            publication.scope.value().empty() || publication.read_set_fingerprint.empty())
            return std::unexpected(Error::make(
                DiagnosticCode::event_corrupt,
                "A completed producer publication contains an empty producer, version, scope, or read-set field"));
        publication.activations.reserve(*activation_count);
        std::set<SupportActivationId> activation_ids;
        for (std::size_t index = 0; index < *activation_count; ++index) {
            const auto derivation_offset = 6U + index * 2U;
            const auto& derivation = components->at(derivation_offset);
            const auto& activation = components->at(derivation_offset + 1U);
            if (derivation.empty() || activation.empty())
                return std::unexpected(
                    Error::make(DiagnosticCode::event_corrupt,
                                "A producer publication contains an empty derivation or activation ID"));
            if (!publication.activations.empty() && publication.activations.back().derivation_id.value() >= derivation)
                return std::unexpected(
                    Error::make(DiagnosticCode::event_corrupt,
                                "A producer publication derivation set is duplicated or not in canonical order"));
            if (!activation_ids.insert(SupportActivationId{activation}).second)
                return std::unexpected(
                    Error::make(DiagnosticCode::event_corrupt,
                                "A producer publication reuses one activation tag for more than one derivation"));
            publication.activations.push_back(
                HypothesisSupportActivation{DerivationId{derivation}, SupportActivationId{activation}});
        }
        return HypothesisEvent{std::move(publication)};
    }
    return std::unexpected(
        Error::make(DiagnosticCode::event_corrupt, "The event type is not part of the hypothesis event schema"));
}

} // namespace recode::core::events
