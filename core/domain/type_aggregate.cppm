// Module purpose: This module defines typed aggregate-layout propositions that combine already supported member
// hypotheses on one nominated type subject. Partial layouts preserve observed membership, while complete layouts
// carry a bounded enumeration fingerprint so the project can detect membership changes. Explicit union-member
// groups are stored as caller-selected alternatives; overlap alone never creates a union interpretation.
export module recode.core.type_aggregate;

import std;
import recode.core.diagnostics;
import recode.core.hypothesis;
import recode.core.identifiers;
import recode.core.struct_field;
import recode.core.type_relations;

export namespace recode::core {

/// Versioned identity kind used for immutable aggregate-layout propositions.
inline constexpr std::string_view type_aggregate_hypothesis_kind{"TypeAggregateHypothesis.v1"};
/// Versioned rule that supports a partial aggregate from the exact field propositions it contains.
inline constexpr std::string_view type_aggregate_observed_fields_rule_version{"type-aggregate-observed-fields.v1"};
/// Versioned rule that supports related-subject fields through explicit SameType relation premises.
inline constexpr std::string_view type_aggregate_same_type_fields_rule_version{"type-aggregate-same-type-fields.v1"};
/// Versioned rule family that binds a complete aggregate recipe to one membership enumeration token.
inline constexpr std::string_view type_aggregate_complete_enumeration_rule_version{
    "type-aggregate-complete-enumeration.v1"};
/// Versioned rule family for complete aggregates whose members require explicit SameType route premises.
inline constexpr std::string_view type_aggregate_complete_same_type_rule_version{
    "type-aggregate-complete-same-type-enumeration.v1"};
/// Versioned rule that preserves one complete route as an alternative support for a transitive SameType proposition.
inline constexpr std::string_view type_aggregate_same_type_route_rule_version{
    "type-aggregate-same-type-route.v1"};
inline constexpr std::size_t maximum_type_aggregate_same_type_route_edges{4096U};
/// Versioned rule that records an explicitly requested overlap group on an observed partial structure candidate.
inline constexpr std::string_view type_aggregate_explicit_union_group_rule_version{
    "type-aggregate-explicit-union-member-group.v1"};
/// Versioned rule that records an explicit overlap group whose members need SameType route premises.
inline constexpr std::string_view type_aggregate_routed_union_group_rule_version{
    "type-aggregate-routed-union-member-group.v1"};
/// Versioned rule that binds direct explicit union alternatives to complete field membership.
inline constexpr std::string_view type_aggregate_complete_union_group_rule_version{
    "type-aggregate-complete-union-member-group.v1"};
/// Versioned rule that binds routed explicit union alternatives to complete field membership.
inline constexpr std::string_view type_aggregate_complete_routed_union_group_rule_version{
    "type-aggregate-complete-routed-union-member-group.v1"};
/// Bounds canonical aggregate payloads so field-membership proposals cannot exhaust event storage.
inline constexpr std::size_t maximum_type_aggregate_payload_bytes{256U * 1024U};
/// Caps the number of member hypotheses in one aggregate candidate.
inline constexpr std::size_t maximum_type_aggregate_fields{4096U};
/// Caps SameType relation premises retained by one aggregate proof recipe.
inline constexpr std::size_t maximum_type_aggregate_route_relations{4096U};
/// Caps unique combinations of field-to-root proof routes published for one aggregate candidate.
inline constexpr std::size_t maximum_type_aggregate_support_routes{256U};

/// Names the aggregate representation asserted by one typed proposal.
enum class TypeAggregateLayoutKind : std::uint8_t {
    /// A structure candidate; overlapping members require one exact explicit union-member group.
    structure
};

/// Describes whether field membership is partial or backed by a complete enumeration proof.
enum class TypeAggregateCompleteness : std::uint8_t {
    /// Only observed supported members are represented; omitted members are unknown.
    partial,
    /// The candidate claims complete membership under a validated, current enumeration read set.
    complete_enumeration
};

/// Names an explicit set of overlapping field interpretations represented as alternatives in one union member slot.
struct TypeAggregateUnionMemberGroup final {
    /// Exact immutable field hypotheses in the user-selected group, sorted by stable hypothesis ID when encoded.
    std::vector<HypothesisId> field_hypothesis_ids;

    /// Compares exact member-group meaning independently from supporting derivation recipes.
    friend bool operator==(const TypeAggregateUnionMemberGroup&, const TypeAggregateUnionMemberGroup&) = default;
};

/// Stores an immutable structure candidate assembled from exact field propositions and preserved applicability.
struct TypeAggregateHypothesisPayload final {
    /// Representation kind; schema version 1 currently admits structure candidates only.
    TypeAggregateLayoutKind layout_kind{TypeAggregateLayoutKind::structure};
    /// Whether this is an observation-backed subset or a proven complete field enumeration.
    TypeAggregateCompleteness completeness{TypeAggregateCompleteness::partial};
    /// Exact immutable StructField hypothesis identities included in this candidate, sorted by stable ID.
    std::vector<HypothesisId> field_hypothesis_ids;
    /// Membership-only token for complete enumeration; empty for partial layouts and independent of support routes.
    std::optional<std::string> enumeration_fingerprint;
    /// Caller-declared overlapping alternatives; absent groups never infer a union from conflicting observations.
    std::vector<TypeAggregateUnionMemberGroup> explicit_union_member_groups;
    /// Exact root-query context when SameType routes cross static callsites; empty preserves context-free identity.
    ConditionContextRef applicability_context;

    /// Compares the candidate's layout meaning while leaving support recipes in the derivation layer.
    friend bool operator==(const TypeAggregateHypothesisPayload&, const TypeAggregateHypothesisPayload&) = default;
};

/// Supplies one aggregate record and the exact member records required to validate its immutable membership.
struct TypeAggregateValidationInput final {
    /// Aggregate proposition whose typed payload and identity are checked.
    const HypothesisRecord& record;
    /// Exact field propositions named by the aggregate payload; this span is borrowed only during validation.
    std::span<const HypothesisRecord> field_records;
};

/// Names the stable subject, member set, explicit overlap groups, and scope for one structure proposal.
struct TypeAggregateCreationInput final {
    /// Stable nominated type subject; mutable SameType component IDs are not valid substitutes.
    SubjectRef type_subject;
    /// Exact field propositions to include; partial layouts may preserve exact guards and contexts on members.
    std::span<const HypothesisRecord> field_records;
    /// Resource/history scope shared by the aggregate and all members.
    ScopeRef scope;
    /// Membership semantics selected by the trusted project publisher; ordinary callers default to partial.
    TypeAggregateCompleteness completeness{TypeAggregateCompleteness::partial};
    /// Complete-query membership token required only when completeness is complete_enumeration.
    std::optional<std::string> enumeration_fingerprint;
    /// Optional caller-declared overlap groups; complete candidates bind these groups to the enumeration token.
    /// Each span is borrowed only during creation.
    std::span<const TypeAggregateUnionMemberGroup> explicit_union_member_groups{};
    /// Exact field-query context for route composition; complete aggregates remain context-free.
    ConditionContextRef applicability_context;
};

/// Supplies exact aggregate members and one conjunction of SameType propositions that relates their subjects to root.
struct TypeAggregateSupportInput final {
    /// Canonical aggregate proposition whose stable field membership is being supported.
    const HypothesisRecord& aggregate;
    /// Exact typed StructField records named by the aggregate payload.
    std::span<const HypothesisRecord> field_records;
    /// Exact unconditional pointee SameType records scoped to this resource or project-wide.
    std::span<const HypothesisRecord> relation_records;
};

/// Supplies one canonical transitive SameType conclusion and the exact relation rows for one sufficient route.
struct TypeAggregateSameTypeRouteInput final {
    /// Root-to-member pointee SameType proposition whose support is being factored from aggregate routes.
    const HypothesisRecord& route_relation;
    /// Exact unconditional SameType edges forming one connected proof route; borrowed only during validation.
    std::span<const HypothesisRecord> relation_records;
    /// Existing recipe key when validating persisted content; contextual keys encode the ordered path over sorted IDs.
    std::string_view existing_recipe_key;
};

/// Encodes one aggregate proposal as bounded canonical JSON.
/// @param payload Aggregate kind, field membership, completeness claim, and optional complete-query token to serialize.
/// @return Canonical JSON bytes, or a diagnostic when membership, explicit groups, or the completeness token is
/// invalid.
[[nodiscard]] Result<std::string> encode_type_aggregate_hypothesis_payload(TypeAggregateHypothesisPayload payload);

/// Decodes and canonically verifies one bounded aggregate payload.
/// @param bytes Exact UTF-8 JSON bytes retained in the immutable hypothesis identity.
/// @return Typed aggregate values, or a corruption/size diagnostic for malformed, noncanonical, or unsupported claims.
[[nodiscard]] Result<TypeAggregateHypothesisPayload> decode_type_aggregate_hypothesis_payload(std::string_view bytes);

/// Validates that an aggregate record and every named field agree on exact membership and resource scope.
/// @param input Aggregate record plus its exact field proposition set; both remain valid for this synchronous call.
/// @return Success only for canonical structure proposals whose overlaps are contained in explicit same-slot groups.
[[nodiscard]] Result<void> validate_type_aggregate_hypothesis_record(const TypeAggregateValidationInput& input);

/// Creates a stable partial structure record whose identity depends on the nominated root, exact field set, and groups.
/// @param input Stable nominated subject, exact unconditional members, and their shared scope; the member span is
/// borrowed only during this synchronous call.
/// @return Canonical aggregate proposition, or a diagnostic when the proposed member set or grouping is unsafe.
[[nodiscard]] Result<HypothesisRecord>
create_partial_type_aggregate_hypothesis_record(const TypeAggregateCreationInput& input);

/// Creates a complete-membership structure record tied to the exact query enumeration that produced its fields.
/// @param input Stable nominated subject, exact field records, and common scope; the borrowed span is used only here.
/// @param enumeration_fingerprint Complete page-independent field-membership token from the same pinned query; any
/// explicit union groups in `input` become part of the immutable layout identity alongside this token.
/// @return Canonical complete candidate, or a diagnostic when the query token, field set, or groups are unsafe.
[[nodiscard]] Result<HypothesisRecord>
create_complete_type_aggregate_hypothesis_record(const TypeAggregateCreationInput& input,
                                                 const std::string& enumeration_fingerprint);

/// Creates a sufficient proof recipe for a partial aggregate from fields on the root or related type subjects.
/// @param input Aggregate, exact member records, and relation premises from one selected proof route.
/// @return Deterministic AND-recipe; cross-subject members require complete unconditional SameType reachability.
[[nodiscard]] Result<DerivationRecord> create_type_aggregate_support_derivation(const TypeAggregateSupportInput& input);

/// Creates one OR-alternative recipe for an exact transitive SameType relation without multiplying field routes.
/// @param input Root-to-member relation and exact SameType route edges from one immutable query result.
/// @return A deterministic route-specific derivation, or a diagnostic for a malformed/disconnected proof path.
[[nodiscard]] Result<DerivationRecord>
create_type_aggregate_same_type_route_derivation(const TypeAggregateSameTypeRouteInput& input);

} // namespace recode::core
