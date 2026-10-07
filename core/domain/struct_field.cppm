// Module purpose: This module defines immutable, stable-subject structure-field candidates independently of selected
// compatibility DataType snapshots. It retains byte offset, candidate storage width, optional field-type knowledge,
// and applicability context so access observations can support layouts without becoming authoritative declarations.
module;

#include <nlohmann/json.hpp>

export module recode.core.struct_field;

import std;
import recode.core.condition_expression;
import recode.core.diagnostics;
import recode.core.hypothesis;
import recode.core.identifiers;
import recode.core.type_relations;

export namespace recode::core {

/// Stable proposition kind for one candidate member interpretation on a nominated type subject.
inline constexpr std::string_view struct_field_hypothesis_kind{"StructFieldHypothesis.v1"};
/// Bounds the canonical JSON payload size accepted for one field candidate.
inline constexpr std::size_t maximum_struct_field_hypothesis_payload_bytes{64U * 1024U};
/// Versioned proof rule that transfers an unconditional field across exact pointee SameType evidence.
inline constexpr std::string_view struct_field_same_type_lift_rule_version{"struct-field-same-type-lift.v1"};

/// Stores one non-overflowing byte-range field proposal without treating the proposal as a selected declaration.
struct StructFieldHypothesisPayload final {
    /// Stable structure/type subject that owns the proposed member; never a SameType component representative.
    SubjectRef type_subject;
    /// Nonnegative byte offset of the candidate member relative to its nominated subject.
    std::uint64_t byte_offset{};
    /// Candidate member storage width in bytes; access support does not make this width authoritative.
    std::uint32_t storage_width_bytes{};
    /// Interpreted member value type, or empty when observations do not establish one.
    std::optional<TypeOccurrenceRef> field_type;
    /// Optional path predicate required for this candidate to apply.
    std::optional<ConditionExpressionId> guard_expression;
    /// Precision of the optional path predicate, kept separate from field-type uncertainty.
    GuardPrecision guard_precision{GuardPrecision::exact};
    /// Exact call or analysis context restricting this candidate; empty means context-insensitive.
    ConditionContextRef condition_context;

    /// Compares the complete member interpretation and applicability contract.
    friend bool operator==(const StructFieldHypothesisPayload&, const StructFieldHypothesisPayload&) = default;
};

/// Selects a stable type occurrence, a direct-call ABI endpoint, or an exact graph-local SSA value for field lookup.
using StructFieldQueryTarget = std::variant<TypeOccurrenceRef, HypothesisId, NodeRef>;

/// Sets applicability and bounded SameType traversal limits for one field query.
struct StructFieldQueryOptions final {
    /// Requested history/resource scope; scoped claims are visible only for an exact matching scope.
    ScopeRef scope;
    /// Caller/analysis context required to traverse contextual SameType and field hypotheses.
    ConditionContextRef condition_context;
    /// First stable candidate position represented in the returned page.
    std::size_t offset{};
    /// Maximum field candidates returned; the query contract caps this at 256.
    std::size_t limit{64U};
    /// Maximum distinct type occurrences admitted during SameType traversal.
    std::size_t maximum_type_states{4096U};
    /// Maximum independent SameType proof routes retained for one target type.
    std::size_t maximum_routes_per_type{32U};
    /// Maximum endpoint/caller contexts traversed by one exact NodeRef query.
    std::size_t maximum_context_roots{64U};
    /// Explicitly follows contextual SameType edges across successive callsites and preserves every edge context.
    bool allow_context_composition{};
};

/// Associates one field candidate with an independently sufficient active proof recipe.
struct StructFieldSupport final {
    /// Immutable AND-premise recipe that supports the candidate when its full proof closure is eligible.
    DerivationRecord derivation;
    /// Active assertion tags retaining this recipe in the pinned project revision.
    std::vector<SupportActivationId> active_activations;

    /// Compares the exact explanation and its currently visible support assertions.
    friend bool operator==(const StructFieldSupport&, const StructFieldSupport&) = default;
};

/// Carries a field proposal on a nominated type subject and the exact source/equality recipe that justifies it.
struct StructFieldLiftInference final {
    /// Stable field identity on the nominated subject, shared by equivalent independent lift sources.
    HypothesisRecord hypothesis;
    /// Exact AND-proof from one source field and one unconditional pointee equality proposition.
    DerivationRecord derivation;
};

/// Associates one type-equivalence proof with the caller context under which that route is applicable.
struct StructFieldTypeRoute final {
    /// Exact contextual scope inherited from the root endpoint or subject query.
    ConditionContextRef condition_context;
    /// SameType conjunction, per-edge call contexts, and guards connecting the root to the field's type subject.
    SameTypeProofRoute proof;

    /// Compares the route's applicability context, relation path, guard set, and precision.
    friend bool operator==(const StructFieldTypeRoute&, const StructFieldTypeRoute&) = default;
};

/// Carries a typed field proposition, its live evidence, and the SameType route used to reach its subject.
struct StructFieldCandidate final {
    /// Stable immutable identity and exact mandatory references of the proposition.
    HypothesisRecord record;
    /// Decoded member range, optional field type, guard, and caller context.
    StructFieldHypothesisPayload payload;
    /// Every independently sufficient proof currently eligible in the query's exact scope.
    std::vector<StructFieldSupport> supports;
    /// Alternative SameType routes and their exact caller context from the query root to this field's subject.
    std::vector<StructFieldTypeRoute> type_routes;

    /// Compares candidate meaning, live provenance, and every route used for collection.
    friend bool operator==(const StructFieldCandidate&, const StructFieldCandidate&) = default;
};

/// Holds a revision-pinned, deterministically ordered page of supported field hypotheses.
struct StructFieldQueryPage final {
    /// Target exactly as supplied by the caller; endpoint and NodeRef queries remain distinguishable.
    StructFieldQueryTarget target;
    /// First stable candidate position represented by this page.
    std::size_t offset{};
    /// Total candidates discovered within the bounded type traversal.
    std::size_t total_items{};
    /// Typed field candidates and their active support/provenance records.
    std::vector<StructFieldCandidate> fields;
    /// False when traversal or read-set fingerprint bounds prevent a complete reusable query result.
    bool complete{true};
    /// False only when type/field traversal or the enumeration fingerprint itself was truncated; support-only
    /// fingerprint limits do not make the enumerated field identity set incomplete.
    bool enumeration_complete{true};
    /// Stable reason explaining why traversal or a bounded completeness fingerprint is unavailable.
    std::optional<std::string> incomplete_reason;
    /// Versioned fingerprint of the exact target, applicability inputs, candidates, proofs, and routes read by a query.
    /// Identical across page offsets/limits and empty when traversal or bounded read-set serialization is incomplete.
    std::optional<std::string> read_set_fingerprint;
    /// Versioned fingerprint of the exact target, enumeration scope/context, and sorted field proposition identities.
    /// Independent of active support recipes and SameType proof routes; absent when traversal or token serialization
    /// cannot establish a complete enumeration identity.
    std::optional<std::string> enumeration_fingerprint;
};

/// Hard maximum number of candidates emitted by a single graph-independent field query.
inline constexpr std::size_t maximum_struct_field_query_candidates{100'000U};
/// Hard per-buffer and aggregate route-key byte ceiling used to bound a field-query read-set fingerprint.
inline constexpr std::size_t maximum_struct_field_query_fingerprint_bytes{8U * 1024U * 1024U};
/// Hard maximum number of endpoint contexts one NodeRef field query may enumerate.
inline constexpr std::size_t maximum_struct_field_query_context_roots{256U};

/// Validates the stable subject, storage interval, optional type, and conditional applicability of a field proposal.
/// @param payload Candidate member interpretation decoded from source or an untrusted event.
/// @return Success only when the byte range and every optional typed/context reference are valid.
[[nodiscard]] inline Result<void>
validate_struct_field_hypothesis_payload(const StructFieldHypothesisPayload& payload) {
    if (payload.type_subject.empty() || payload.storage_width_bytes == 0U ||
        payload.storage_width_bytes > std::numeric_limits<std::uint64_t>::max() - payload.byte_offset)
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument,
                        "A structure-field candidate needs a stable subject and a nonempty nonoverflowing byte range"));
    if (payload.field_type &&
        (payload.field_type->subject.empty() || !is_valid_type_interpretation_level(payload.field_type->level)))
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument, "A structure-field candidate has an invalid optional type"));
    if (payload.guard_expression && (payload.guard_expression->empty() || payload.condition_context.empty() ||
                                     payload.guard_precision == GuardPrecision::unknown))
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument,
                        "A guarded structure-field candidate needs an exact context and a known guard precision"));
    if (!payload.guard_expression && payload.guard_precision == GuardPrecision::necessary_overapproximation)
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument,
                        "An overapproximated structure-field candidate must retain its widening guard expression"));
    if (payload.guard_precision != GuardPrecision::exact &&
        payload.guard_precision != GuardPrecision::necessary_overapproximation &&
        payload.guard_precision != GuardPrecision::unknown)
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "A structure-field candidate uses an unknown guard-precision value"));
    return {};
}

/// Encodes one field proposal as bounded canonical JSON while preserving unknown member type explicitly.
/// @param payload Candidate member interpretation and applicability fields to persist.
/// @return Canonical JSON bytes, or a diagnostic when the values are invalid or exceed the payload limit.
[[nodiscard]] inline Result<std::string> encode_struct_field_hypothesis_payload(StructFieldHypothesisPayload payload) {
    if (const auto valid = validate_struct_field_hypothesis_payload(payload); !valid)
        return std::unexpected(valid.error());
    const auto precision = payload.guard_precision == GuardPrecision::exact ? "exact"
                           : payload.guard_precision == GuardPrecision::necessary_overapproximation
                               ? "necessary_overapproximation"
                               : "unknown";
    nlohmann::json field_type = nullptr;
    if (payload.field_type)
        field_type = nlohmann::json{{"subject", payload.field_type->subject.value()},
                                    {"level", type_interpretation_level_name(payload.field_type->level)}};
    const nlohmann::json encoded{{"version", 1},
                                 {"typeSubject", payload.type_subject.value()},
                                 {"byteOffset", std::to_string(payload.byte_offset)},
                                 {"storageWidthBytes", payload.storage_width_bytes},
                                 {"fieldType", std::move(field_type)},
                                 {"guardExpression", payload.guard_expression
                                                         ? nlohmann::json(payload.guard_expression->value())
                                                         : nlohmann::json(nullptr)},
                                 {"guardPrecision", precision},
                                 {"conditionContext", payload.condition_context.value()}};
    auto bytes = encoded.dump();
    if (bytes.size() > maximum_struct_field_hypothesis_payload_bytes)
        return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                           "A structure-field hypothesis payload exceeds its byte limit"));
    return bytes;
}

/// Decodes and canonically verifies one bounded field-candidate payload.
/// @param bytes Exact UTF-8 JSON bytes retained in the immutable hypothesis identity.
/// @return Typed field-candidate values or a corruption/size diagnostic.
[[nodiscard]] inline Result<StructFieldHypothesisPayload>
decode_struct_field_hypothesis_payload(std::string_view bytes) {
    if (bytes.empty() || bytes.size() > maximum_struct_field_hypothesis_payload_bytes)
        return std::unexpected(
            Error::make(DiagnosticCode::event_corrupt, "A structure-field payload has an invalid byte length"));
    try {
        const auto encoded = nlohmann::json::parse(bytes);
        if (!encoded.is_object() || encoded.size() != 8U || !encoded.contains("version") ||
            !encoded.at("version").is_number_integer() || encoded.at("version").get<int>() != 1 ||
            !encoded.contains("typeSubject") || !encoded.at("typeSubject").is_string() ||
            !encoded.contains("byteOffset") || !encoded.at("byteOffset").is_string() ||
            !encoded.contains("storageWidthBytes") || !encoded.at("storageWidthBytes").is_number_unsigned() ||
            !encoded.contains("fieldType") || !encoded.contains("guardExpression") ||
            !encoded.contains("guardPrecision") || !encoded.at("guardPrecision").is_string() ||
            !encoded.contains("conditionContext") || !encoded.at("conditionContext").is_string())
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "A structure-field payload has an unknown schema or missing fields"));

        std::uint64_t byte_offset{};
        const auto& offset_text = encoded.at("byteOffset").get_ref<const std::string&>();
        const auto [offset_end, offset_error] =
            std::from_chars(offset_text.data(), offset_text.data() + offset_text.size(), byte_offset);
        if (offset_text.empty() || offset_error != std::errc{} || offset_end != offset_text.data() + offset_text.size())
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "A structure-field offset is not a canonical unsigned decimal"));

        const auto width = encoded.at("storageWidthBytes").get<std::uint32_t>();
        std::optional<TypeOccurrenceRef> field_type;
        const auto& encoded_type = encoded.at("fieldType");
        if (!encoded_type.is_null()) {
            if (!encoded_type.is_object() || encoded_type.size() != 2U || !encoded_type.contains("subject") ||
                !encoded_type.at("subject").is_string() || !encoded_type.contains("level") ||
                !encoded_type.at("level").is_string())
                return std::unexpected(
                    Error::make(DiagnosticCode::event_corrupt, "A structure-field value type has an invalid shape"));
            const auto& level_name = encoded_type.at("level").get_ref<const std::string&>();
            std::optional<TypeInterpretationLevel> level;
            if (level_name == "value")
                level = TypeInterpretationLevel::value;
            else if (level_name == "pointer")
                level = TypeInterpretationLevel::pointer;
            else if (level_name == "pointee")
                level = TypeInterpretationLevel::pointee;
            else if (level_name == "qualified_storage")
                level = TypeInterpretationLevel::qualified_storage;
            if (!level)
                return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                                   "A structure-field type uses an unknown interpretation level"));
            field_type = TypeOccurrenceRef{SubjectRef{encoded_type.at("subject").get<std::string>()}, *level};
        }

        std::optional<ConditionExpressionId> guard;
        const auto& encoded_guard = encoded.at("guardExpression");
        if (!encoded_guard.is_null()) {
            if (!encoded_guard.is_string())
                return std::unexpected(
                    Error::make(DiagnosticCode::event_corrupt, "A structure-field guard must be a string or null"));
            guard = ConditionExpressionId{encoded_guard.get<std::string>()};
        }
        const auto& precision_name = encoded.at("guardPrecision").get_ref<const std::string&>();
        std::optional<GuardPrecision> precision;
        if (precision_name == "exact")
            precision = GuardPrecision::exact;
        else if (precision_name == "necessary_overapproximation")
            precision = GuardPrecision::necessary_overapproximation;
        else if (precision_name == "unknown")
            precision = GuardPrecision::unknown;
        if (!precision)
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "A structure-field payload uses an unknown guard precision"));

        StructFieldHypothesisPayload payload{SubjectRef{encoded.at("typeSubject").get<std::string>()},
                                             byte_offset,
                                             width,
                                             std::move(field_type),
                                             std::move(guard),
                                             *precision,
                                             ConditionContextRef{encoded.at("conditionContext").get<std::string>()}};
        if (const auto valid = validate_struct_field_hypothesis_payload(payload); !valid)
            return std::unexpected(
                Error::make(DiagnosticCode::event_corrupt,
                            "A structure-field payload violates its range or applicability contract"));
        const auto canonical = encode_struct_field_hypothesis_payload(payload);
        if (!canonical || *canonical != bytes)
            return std::unexpected(
                Error::make(DiagnosticCode::event_corrupt, "A structure-field payload is not in canonical JSON form"));
        return payload;
    } catch (const std::exception&) {
        return std::unexpected(
            Error::make(DiagnosticCode::event_corrupt, "A structure-field payload contains malformed JSON"));
    }
}

/// Creates a stable candidate record whose identity is the nominated type subject and canonical field payload.
/// @param payload Candidate offset, storage width, optional type, and applicability context.
/// @param scope Resource/module applicability inherited by the immutable proposition.
/// @return Canonical field hypothesis, or a validation/encoding diagnostic.
[[nodiscard]] inline Result<HypothesisRecord>
create_struct_field_hypothesis_record(StructFieldHypothesisPayload payload, ScopeRef scope = {}) {
    auto encoded = encode_struct_field_hypothesis_payload(payload);
    if (!encoded)
        return std::unexpected(encoded.error());
    const auto subject = payload.type_subject;
    return HypothesisRecord::create(HypothesisIdentity{
        std::string{struct_field_hypothesis_kind}, subject, std::move(*encoded), std::move(scope), {}});
}

/// Validates a typed field proposition against its canonical payload and kind/owner/subject identity.
/// @param record Immutable hypothesis record supplied by a pinned registry snapshot.
/// @return Success only when the kind, owner, payload, and stable subject agree; the registry verifies the digest.
[[nodiscard]] Result<void> validate_struct_field_hypothesis_record(const HypothesisRecord& record);

/// Bundles non-owning evidence for transferring a field to an explicitly nominated stable subject.
/// The referenced inputs must outlive the synchronous derivation call; the helper stores no references after return.
struct StructFieldLiftEvidence final {
    /// Exact unguarded field proposition whose meaning is transferred from a graph-local subject.
    const HypothesisRecord& source_field;
    /// Exact SameType proposition joining the source pointee to the nominated pointee.
    const HypothesisRecord& same_type_record;
    /// Stable destination selected by explicit binding evidence; it must differ from the source field subject.
    const SubjectRef& nominated_subject;
};

/// Bundles non-owning records needed to rederive a previously proposed field-lift recipe.
/// The referenced inputs must outlive the synchronous validation call; no input is retained afterward.
struct StructFieldLiftValidation final {
    /// Immutable destination field proposition named by the recipe conclusion.
    const HypothesisRecord& conclusion;
    /// Proposed deterministic rule and exact AND-premise set to validate.
    const DerivationRecord& derivation;
    /// Exact source field proposition that contributes one proof premise.
    const HypothesisRecord& source_field;
    /// Exact SameType proposition that contributes the other proof premise.
    const HypothesisRecord& same_type_record;
};

/// Transfers one unconditional field proposal across exact pointee equality without making either source graph an
/// owner.
/// @param evidence Non-owning source field, SameType binding, and nominated subject inputs.
/// @return Destination field and independent proof recipe, or a diagnostic for guarded, contextual, or mismatched data.
[[nodiscard]] Result<StructFieldLiftInference>
derive_struct_field_same_type_lift(const StructFieldLiftEvidence& evidence);

/// Re-derives and compares a field-lift recipe before a registry or project event log accepts it.
/// @param validation Non-owning destination, recipe, source-field, and SameType records to verify.
/// @return Success only when the lifted field and complete deterministic recipe match the supplied evidence.
[[nodiscard]] Result<void> validate_struct_field_same_type_lift_derivation(const StructFieldLiftValidation& validation);

} // namespace recode::core
