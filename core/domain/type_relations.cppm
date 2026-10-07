// Module purpose: This module defines stable SameType hypothesis payloads and a bounded, reversible query over only
// currently supported relations. It keeps type interpretation level, scope, condition context, and proof routes
// explicit so equality never silently becomes object identity or an unconditional cross-context merge.
module;

#include <nlohmann/json.hpp>

export module recode.core.type_relations;

import std;
import recode.core.condition_expression;
import recode.core.diagnostics;
import recode.core.hypothesis;
import recode.core.identifiers;

export namespace recode::core {

/// Stable proposition kind for one symmetric type-interpretation equality hypothesis.
inline constexpr std::string_view same_type_hypothesis_kind{"SameTypeHypothesis.v1"};
/// Hard ceiling for one canonical relation payload before parsing or serialization.
inline constexpr std::size_t same_type_hypothesis_max_payload_bytes{64U * 1024U};
/// Hard ceiling for path-state exploration in one type-relation query.
inline constexpr std::size_t same_type_query_max_states{100'000U};
/// Hard ceiling for supported relation rows indexed by one traversal.
inline constexpr std::size_t same_type_query_max_relations{1'000'000U};
/// Hard ceiling for separately retained proof routes to one target occurrence.
inline constexpr std::size_t same_type_query_max_routes_per_target{256U};

/// Distinguishes the interpretation level whose equality is being claimed.
enum class TypeInterpretationLevel : std::uint8_t {
    /// Equality of the complete value-level type interpretation.
    value,
    /// Equality of the pointer representation itself, including its qualified pointer type.
    pointer,
    /// Equality of the type reached after one pointer dereference.
    pointee,
    /// Equality of a declared qualified or storage-specific interpretation.
    qualified_storage
};

/// Names one stable interpretation subject at exactly one type level.
struct TypeOccurrenceRef final {
    /// Stable subject anchor for a value, parameter, endpoint, or declared type interpretation.
    SubjectRef subject;
    /// Pointer/value level that prevents accidental equality across dereference boundaries.
    TypeInterpretationLevel level{TypeInterpretationLevel::value};

    /// Compares the stable subject and interpretation level.
    friend auto operator<=>(const TypeOccurrenceRef&, const TypeOccurrenceRef&) = default;
};

/// Names the versioned prefix used for stable user-nominated type subjects.
inline constexpr std::string_view user_type_subject_prefix{"user-type.v1:"};
/// Bounds a user-entered type name before it becomes part of a durable subject identity.
inline constexpr std::size_t user_type_subject_max_name_bytes{256U};

/// Creates a deterministic semantic anchor for one explicitly named user type.
/// @param name User-supplied type name; it must be trimmed, nonempty, bounded, and free of ASCII control bytes.
/// @return Collision-safe stable subject identity, or an input diagnostic for an invalid name.
[[nodiscard]] inline Result<SubjectRef> user_named_type_subject(std::string_view name) {
    const auto ascii_space = [](unsigned char value) {
        return value == ' ' || value == '\t' || value == '\n' || value == '\r' || value == '\f' || value == '\v';
    };
    if (name.empty() || name.size() > user_type_subject_max_name_bytes || ascii_space(name.front()) ||
        ascii_space(name.back()) ||
        std::ranges::any_of(name, [](unsigned char value) { return value < 0x20U || value == 0x7fU; }))
        return std::unexpected(Error::make(
            DiagnosticCode::invalid_argument,
            "A user-nominated type name must be trimmed, nonempty, at most 256 bytes, and contain no control bytes",
            "Enter a short stable type name such as `PlayerState` or `engine::Entity`."));
    return SubjectRef{std::string{user_type_subject_prefix} + std::to_string(name.size()) + ":" + std::string{name}};
}

/// Creates a type-subject anchor for one exact graph-local SSA value without conflating equal local IDs across DFGs.
/// @param node Exact graph owner and local value identity to name.
/// @return Length-framed stable subject suitable for a value-level SameType proposition.
[[nodiscard]] inline SubjectRef node_type_subject(const NodeRef& node) {
    const auto& graph_id = node.data_flow_id.value();
    return SubjectRef{"dfg-node-type.v1:" + std::to_string(graph_id.size()) + ":" + graph_id + ":" +
                      std::to_string(node.value_id)};
}

/// Stores one immutable symmetric SameType proposition and its conditional applicability summary.
struct SameTypeHypothesisPayload final {
    /// First stable type occurrence in canonical subject/level order.
    TypeOccurrenceRef left;
    /// Second stable type occurrence at the same type level.
    TypeOccurrenceRef right;
    /// Optional exact or safely widened condition required for this relation to apply.
    std::optional<ConditionExpressionId> guard_expression;
    /// Precision retained separately from the Boolean expression so widening cannot become exact equality.
    GuardPrecision guard_precision{GuardPrecision::exact};
    /// Exact call/analysis context restricting a guarded or context-only relation; empty means context-insensitive.
    ConditionContextRef condition_context;

    /// Compares both symmetric endpoints and every conditional applicability field.
    friend bool operator==(const SameTypeHypothesisPayload&, const SameTypeHypothesisPayload&) = default;
};

/// Supplies one decoded relation together with the support state from its pinned hypothesis snapshot.
struct SupportedSameTypeRelation final {
    /// Stable identity of the immutable SameType hypothesis used in the proof route.
    HypothesisId hypothesis_id;
    /// Canonical relation payload decoded from the hypothesis record.
    SameTypeHypothesisPayload payload;
    /// Applicability scope copied from the immutable hypothesis identity.
    ScopeRef scope;
    /// Whether the pinned view says this relation currently has grounded active support.
    bool supported{};

    /// Compares the decoded proposition and its applicability snapshot row.
    friend bool operator==(const SupportedSameTypeRelation&, const SupportedSameTypeRelation&) = default;
};

/// Bounds one scope/context-aware traversal over a caller-owned active-relation snapshot.
struct SameTypeQueryOptions final {
    /// Scope requested by the caller; project-wide evidence uses an empty scope.
    ScopeRef scope;
    /// Exact starting context for contextual routes; later callsite contexts are allowed only when explicit composition
    /// is enabled.
    ConditionContextRef condition_context;
    /// Maximum total path states admitted to the queue and traversal before returning a partial view.
    std::size_t maximum_states{4096U};
    /// Maximum alternate proof routes retained for one reachable occurrence.
    std::size_t maximum_routes_per_target{32U};
    /// Allows a route to cross exact contextual relations at successive stable subjects while retaining each context.
    bool allow_context_composition{};
};

/// Retains one AND-route through SameType hypotheses without flattening its alternate routes into a component claim.
struct SameTypeProofRoute final {
    /// Ordered immutable relation IDs whose conjunction establishes this one route.
    std::vector<HypothesisId> relation_ids;
    /// Context of each corresponding relation, parallel to `relation_ids`; empty entries preserve context-insensitive
    /// proof steps rather than replacing them with the route's neighboring callsite context.
    std::vector<ConditionContextRef> relation_contexts;
    /// Exact guard IDs conjoined along this route; an empty vector is unconditional within the requested scope.
    std::vector<ConditionExpressionId> guard_expressions;
    /// Weakest precision among every relation on this route.
    GuardPrecision precision{GuardPrecision::exact};

    /// Compares the complete evidence path and its conditional precision.
    friend bool operator==(const SameTypeProofRoute&, const SameTypeProofRoute&) = default;
};

/// Holds all bounded proof routes discovered for one reachable type occurrence.
struct SameTypeReachability final {
    /// Stable endpoint and type level reached from the query source.
    TypeOccurrenceRef target;
    /// Alternative AND-routes; alternatives remain separate instead of becoming one unconditional equality.
    std::vector<SameTypeProofRoute> routes;

    /// Compares the target and every deterministically ordered proof route.
    friend bool operator==(const SameTypeReachability&, const SameTypeReachability&) = default;
};

/// Reports a possibly truncated SameType traversal over one pinned support snapshot.
struct SameTypeQueryResult final {
    /// Reachable occurrences sorted by stable subject and interpretation level.
    std::vector<SameTypeReachability> related;
    /// Number of queued path states actually examined.
    std::size_t states_examined{};
    /// False when a state or alternate-route budget prevented a complete traversal.
    bool complete{true};
    /// Bounded explanation for why the traversal did not enumerate every route.
    std::optional<std::string> incomplete_reason;

    /// Compares the complete deterministic query view and its truncation state.
    friend bool operator==(const SameTypeQueryResult&, const SameTypeQueryResult&) = default;
};

/// Returns whether a value names one declared type interpretation level.
/// @param level Candidate enum value, including values reconstructed from untrusted callers.
/// @return True only for the four explicit interpretation boundaries in this schema.
[[nodiscard]] inline constexpr bool is_valid_type_interpretation_level(TypeInterpretationLevel level) noexcept {
    switch (level) {
        case TypeInterpretationLevel::value:
        case TypeInterpretationLevel::pointer:
        case TypeInterpretationLevel::pointee:
        case TypeInterpretationLevel::qualified_storage:
            return true;
    }
    return false;
}

/// Returns a stable wire spelling for one type interpretation level.
/// @param level Interpretation boundary used by the equality proposition.
/// @return Versioned-independent lowercase spelling used inside canonical payloads.
[[nodiscard]] inline constexpr std::string_view type_interpretation_level_name(TypeInterpretationLevel level) noexcept {
    switch (level) {
        case TypeInterpretationLevel::value:
            return "value";
        case TypeInterpretationLevel::pointer:
            return "pointer";
        case TypeInterpretationLevel::pointee:
            return "pointee";
        case TypeInterpretationLevel::qualified_storage:
            return "qualified_storage";
    }
    return "invalid";
}

/// Encodes a symmetric pair as its canonical stable question subject.
/// @param left First occurrence whose type interpretation is compared.
/// @param right Second occurrence at the same interpretation level.
/// @return Collision-safe subject anchor independent of argument order.
[[nodiscard]] inline SubjectRef same_type_hypothesis_subject(const TypeOccurrenceRef& left,
                                                             const TypeOccurrenceRef& right) {
    const auto* first = &left;
    const auto* second = &right;
    if (*second < *first)
        std::swap(first, second);
    const auto append = [](std::string& target, const TypeOccurrenceRef& occurrence) {
        const auto& value = occurrence.subject.value();
        target += std::to_string(value.size()) + ":" + value + ":";
        target += type_interpretation_level_name(occurrence.level);
        target += ";";
    };
    std::string subject{"same-type-pair.v1:"};
    append(subject, *first);
    append(subject, *second);
    return SubjectRef{std::move(subject)};
}

/// Validates level agreement and context rules for a proposed SameType payload.
/// @param payload Immutable relation fields before symmetric endpoint canonicalization.
/// @return Success only when both endpoints name a non-empty same-level interpretation.
[[nodiscard]] inline Result<void> validate_same_type_hypothesis_payload(const SameTypeHypothesisPayload& payload) {
    if (payload.left.subject.empty() || payload.right.subject.empty() ||
        !is_valid_type_interpretation_level(payload.left.level) ||
        !is_valid_type_interpretation_level(payload.right.level) || payload.left.level != payload.right.level)
        return std::unexpected(Error::make(
            DiagnosticCode::invalid_argument,
            "SameType endpoints must have non-empty subjects at the same interpretation level",
            "Use stable subject anchors and create a separate relation for pointer, pointee, or qualified levels."));
    if (payload.guard_expression && (payload.guard_expression->empty() || payload.condition_context.empty() ||
                                     payload.guard_precision == GuardPrecision::unknown))
        return std::unexpected(Error::make(
            DiagnosticCode::invalid_argument,
            "A guarded SameType relation needs an exact context and non-unknown guard precision",
            "Bind the guard to its condition context, or retain the relation as unguarded unknown evidence."));
    if (!payload.guard_expression && payload.guard_precision == GuardPrecision::necessary_overapproximation)
        return std::unexpected(Error::make(
            DiagnosticCode::invalid_argument,
            "A widened SameType summary must retain the expression that safely overapproximates its guard"));
    if (payload.guard_precision != GuardPrecision::exact &&
        payload.guard_precision != GuardPrecision::necessary_overapproximation &&
        payload.guard_precision != GuardPrecision::unknown)
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument, "A SameType relation uses an unknown guard-precision value"));
    return {};
}

/// Encodes one SameType payload as canonical bounded JSON with symmetric endpoints.
/// @param payload Immutable equality and guard fields to persist.
/// @return Canonical UTF-8 JSON bytes, or an input/size diagnostic.
[[nodiscard]] inline Result<std::string> encode_same_type_hypothesis_payload(SameTypeHypothesisPayload payload) {
    if (auto valid = validate_same_type_hypothesis_payload(payload); !valid)
        return std::unexpected(valid.error());
    if (payload.right < payload.left)
        std::swap(payload.left, payload.right);
    const auto encode_occurrence = [](const TypeOccurrenceRef& occurrence) {
        return nlohmann::json{{"subject", occurrence.subject.value()},
                              {"level", type_interpretation_level_name(occurrence.level)}};
    };
    const auto precision = payload.guard_precision == GuardPrecision::exact ? "exact"
                           : payload.guard_precision == GuardPrecision::necessary_overapproximation
                               ? "necessary_overapproximation"
                               : "unknown";
    // Context-only applicability extends the original v1 payload contract, so new rows use schema v2 while every
    // unchanged legacy payload keeps its byte-stable v1 encoding.
    const auto payload_version = !payload.guard_expression && !payload.condition_context.empty() ? 2 : 1;
    const nlohmann::json encoded{{"version", payload_version},
                                 {"left", encode_occurrence(payload.left)},
                                 {"right", encode_occurrence(payload.right)},
                                 {"guardExpression", payload.guard_expression
                                                         ? nlohmann::json(payload.guard_expression->value())
                                                         : nlohmann::json(nullptr)},
                                 {"guardPrecision", precision},
                                 {"conditionContext", payload.condition_context.value()}};
    auto bytes = encoded.dump();
    if (bytes.size() > same_type_hypothesis_max_payload_bytes)
        return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                           "A SameType hypothesis payload exceeds its configured byte limit"));
    return bytes;
}

/// Decodes and canonically verifies one bounded SameType payload.
/// @param bytes Exact UTF-8 JSON bytes stored in the immutable hypothesis identity.
/// @return Valid symmetric relation fields, or a corruption/size diagnostic.
[[nodiscard]] inline Result<SameTypeHypothesisPayload> decode_same_type_hypothesis_payload(std::string_view bytes) {
    if (bytes.empty() || bytes.size() > same_type_hypothesis_max_payload_bytes)
        return std::unexpected(
            Error::make(DiagnosticCode::event_corrupt, "A SameType hypothesis payload has an invalid byte length"));
    try {
        const auto encoded = nlohmann::json::parse(bytes);
        const auto decode_occurrence = [](const nlohmann::json& value) -> Result<TypeOccurrenceRef> {
            if (!value.is_object() || value.size() != 2U || !value.contains("subject") ||
                !value.at("subject").is_string() || !value.contains("level") || !value.at("level").is_string())
                return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                                   "A SameType endpoint is missing its stable subject or level"));
            const auto& name = value.at("level").get_ref<const std::string&>();
            std::optional<TypeInterpretationLevel> level;
            if (name == "value")
                level = TypeInterpretationLevel::value;
            else if (name == "pointer")
                level = TypeInterpretationLevel::pointer;
            else if (name == "pointee")
                level = TypeInterpretationLevel::pointee;
            else if (name == "qualified_storage")
                level = TypeInterpretationLevel::qualified_storage;
            if (!level)
                return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                                   "A SameType endpoint uses an unknown interpretation level"));
            return TypeOccurrenceRef{SubjectRef{value.at("subject").get<std::string>()}, *level};
        };
        if (!encoded.is_object() || encoded.size() != 6U || !encoded.contains("version") ||
            !encoded.at("version").is_number_integer() ||
            (encoded.at("version").get<int>() != 1 && encoded.at("version").get<int>() != 2) ||
            !encoded.contains("left") || !encoded.contains("right") || !encoded.contains("guardExpression") ||
            !encoded.contains("guardPrecision") || !encoded.at("guardPrecision").is_string() ||
            !encoded.contains("conditionContext") || !encoded.at("conditionContext").is_string())
            return std::unexpected(
                Error::make(DiagnosticCode::event_corrupt,
                            "A SameType hypothesis payload has an unknown schema or missing fields"));
        const auto left = decode_occurrence(encoded.at("left"));
        const auto right = decode_occurrence(encoded.at("right"));
        if (!left || !right)
            return std::unexpected(!left ? left.error() : right.error());
        std::optional<ConditionExpressionId> guard;
        const auto& encoded_guard = encoded.at("guardExpression");
        if (!encoded_guard.is_null()) {
            if (!encoded_guard.is_string())
                return std::unexpected(
                    Error::make(DiagnosticCode::event_corrupt, "A SameType guard identity must be a string or null"));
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
            return std::unexpected(
                Error::make(DiagnosticCode::event_corrupt, "A SameType payload uses an unknown guard precision"));
        SameTypeHypothesisPayload payload{*left, *right, std::move(guard), *precision,
                                          ConditionContextRef{encoded.at("conditionContext").get<std::string>()}};
        if (auto valid = validate_same_type_hypothesis_payload(payload); !valid)
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "A SameType hypothesis payload violates its level or guard contract"));
        if (payload.right < payload.left)
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "A SameType hypothesis payload is not canonically symmetric"));
        const auto canonical = encode_same_type_hypothesis_payload(payload);
        if (!canonical || *canonical != bytes)
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "A SameType hypothesis payload is not in canonical JSON form"));
        return payload;
    } catch (const std::exception&) {
        return std::unexpected(
            Error::make(DiagnosticCode::event_corrupt, "A SameType hypothesis payload contains malformed JSON"));
    }
}

/// Creates a canonical immutable hypothesis record for one supported or conditional type equality claim.
/// @param payload Symmetric endpoints plus optional context-bound guard.
/// @param scope Scope in which this equality claim may apply.
/// @return Stable hypothesis record with no conflated evidence premises.
[[nodiscard]] Result<HypothesisRecord> create_same_type_hypothesis_record(SameTypeHypothesisPayload payload,
                                                                          ScopeRef scope = {}) {
    auto encoded = encode_same_type_hypothesis_payload(payload);
    if (!encoded)
        return std::unexpected(encoded.error());
    const auto subject = same_type_hypothesis_subject(payload.left, payload.right);
    return HypothesisRecord::create(
        HypothesisIdentity{std::string{same_type_hypothesis_kind}, subject, std::move(*encoded), std::move(scope), {}});
}

/// Decodes a typed SameType proposition and validates that its immutable identity matches the symmetric payload.
/// @param record Generic durable proposition whose kind, subject, and payload must agree.
/// @param currently_supported Support eligibility from the caller's pinned registry snapshot.
/// @return Typed relation view for bounded query traversal.
[[nodiscard]] Result<SupportedSameTypeRelation> decode_same_type_hypothesis_record(const HypothesisRecord& record,
                                                                                   bool currently_supported = true) {
    if (record.identity.kind != same_type_hypothesis_kind || !record.identity.required_references.empty())
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           "A SameType record has an unexpected kind or mandatory owner reference"));
    auto payload = decode_same_type_hypothesis_payload(record.identity.payload_key);
    if (!payload)
        return std::unexpected(payload.error());
    if (record.identity.subject != same_type_hypothesis_subject(payload->left, payload->right) ||
        record.id != hypothesis_id_for(canonical_hypothesis_key(record.identity)) ||
        record.canonical_key != canonical_hypothesis_key(record.identity))
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           "A SameType record identity does not match its canonical payload"));
    return SupportedSameTypeRelation{record.id, std::move(*payload), record.identity.scope, currently_supported};
}

/// Traverses active SameType evidence without turning guarded routes into an unconditional component.
/// @param source Exact starting occurrence, including its pointer/value interpretation level.
/// @param options Scope, guard context, and explicit state/route budgets for this query.
/// @param relations Relation records decoded from one pinned support snapshot; inactive rows are ignored.
/// @return Deterministically sorted reachable occurrences with separate AND-proof routes and completeness metadata.
[[nodiscard]] Result<SameTypeQueryResult>
query_same_type_relations(const TypeOccurrenceRef& source, const SameTypeQueryOptions& options,
                          std::span<const SupportedSameTypeRelation> relations) {
    if (relations.size() > same_type_query_max_relations)
        return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                           "A SameType query exceeds its supported relation-row limit"));
    if (source.subject.empty() || !is_valid_type_interpretation_level(source.level) || options.maximum_states == 0U ||
        options.maximum_states > same_type_query_max_states || options.maximum_routes_per_target == 0U ||
        options.maximum_routes_per_target > same_type_query_max_routes_per_target)
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument,
                        "A SameType query needs a stable source and supported nonzero state/route budgets"));

    struct Adjacent final {
        /// Neighbor endpoint reached through one symmetric SameType proposition.
        TypeOccurrenceRef target;
        /// Relation whose support and scope were checked for the caller's snapshot.
        const SupportedSameTypeRelation* relation{};
    };
    struct PathState final {
        /// Current endpoint whose matching relations are expanded next.
        TypeOccurrenceRef current;
        /// Endpoints already visited on this route, preventing cyclic proof enumeration.
        std::vector<TypeOccurrenceRef> visited;
        /// Ordered relation IDs and guards accumulated by conjunction along this route.
        SameTypeProofRoute route;
        /// Whether this route has matched the requested starting context, once it reaches a contextual edge.
        bool start_context_satisfied{};
    };
    std::map<TypeOccurrenceRef, std::vector<Adjacent>> adjacency;
    std::map<HypothesisId, const SupportedSameTypeRelation*> unique_relations;
    for (const auto& relation : relations) {
        if (!relation.supported)
            continue;
        if (auto valid = validate_same_type_hypothesis_payload(relation.payload); !valid)
            return std::unexpected(valid.error());
        if (!relation.hypothesis_id)
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "A supported SameType row has no stable hypothesis identity"));
        const auto [known, inserted] = unique_relations.emplace(relation.hypothesis_id, &relation);
        if (!inserted && *known->second != relation)
            return std::unexpected(
                Error::make(DiagnosticCode::event_corrupt, "One SameType identity maps to conflicting snapshot rows"));
        if (relation.payload.left.level != source.level)
            continue;
        if (!relation.scope.empty() && relation.scope != options.scope)
            continue;
        if (!relation.payload.condition_context.empty() && !options.allow_context_composition &&
            relation.payload.condition_context != options.condition_context)
            continue;
        if (relation.payload.left != relation.payload.right) {
            adjacency[relation.payload.left].push_back(Adjacent{relation.payload.right, &relation});
            adjacency[relation.payload.right].push_back(Adjacent{relation.payload.left, &relation});
        }
    }
    for (auto& [occurrence, adjacent] : adjacency) {
        static_cast<void>(occurrence);
        std::ranges::sort(adjacent, [](const Adjacent& left, const Adjacent& right) {
            if (left.target != right.target)
                return left.target < right.target;
            return left.relation->hypothesis_id < right.relation->hypothesis_id;
        });
        adjacent.erase(std::unique(adjacent.begin(), adjacent.end(),
                                   [](const Adjacent& left, const Adjacent& right) {
                                       return left.target == right.target &&
                                              left.relation->hypothesis_id == right.relation->hypothesis_id;
                                   }),
                       adjacent.end());
    }

    const auto route_less = [](const SameTypeProofRoute& left, const SameTypeProofRoute& right) {
        if (left.precision != right.precision)
            return left.precision < right.precision;
        if (left.guard_expressions != right.guard_expressions)
            return left.guard_expressions < right.guard_expressions;
        return left.relation_ids < right.relation_ids;
    };
    std::map<TypeOccurrenceRef, std::vector<SameTypeProofRoute>> routes_by_target;
    std::deque<PathState> pending;
    pending.push_back(PathState{source, {source}, {}, options.condition_context.empty()});
    std::size_t states_admitted{1U};
    SameTypeQueryResult result;
    while (!pending.empty()) {
        if (result.states_examined >= options.maximum_states) {
            result.complete = false;
            result.incomplete_reason = "the SameType path-state budget was exhausted";
            break;
        }
        auto state = std::move(pending.front());
        pending.pop_front();
        ++result.states_examined;
        const auto adjacent = adjacency.find(state.current);
        if (adjacent == adjacency.end())
            continue;
        for (const auto& edge : adjacent->second) {
            // Context composition starts at the caller's requested context, then crosses later callsites only after
            // the proof route reaches the next stable type subject. The context of every traversed edge stays in the
            // route, so this mode never rewrites a path into one context-free component claim.
            const auto& edge_context = edge.relation->payload.condition_context;
            if (options.allow_context_composition && !edge_context.empty() && !state.start_context_satisfied &&
                !options.condition_context.empty() && edge_context != options.condition_context)
                continue;
            if (std::ranges::find(state.visited, edge.target) != state.visited.end())
                continue;
            SameTypeProofRoute route = state.route;
            route.relation_ids.push_back(edge.relation->hypothesis_id);
            route.relation_contexts.push_back(edge.relation->payload.condition_context);
            if (edge.relation->payload.guard_expression)
                route.guard_expressions.push_back(*edge.relation->payload.guard_expression);
            std::ranges::sort(route.guard_expressions);
            route.guard_expressions.erase(std::unique(route.guard_expressions.begin(), route.guard_expressions.end()),
                                          route.guard_expressions.end());
            if (edge.relation->payload.guard_precision == GuardPrecision::unknown ||
                route.precision == GuardPrecision::unknown)
                route.precision = GuardPrecision::unknown;
            else if (edge.relation->payload.guard_precision == GuardPrecision::necessary_overapproximation ||
                     route.precision == GuardPrecision::necessary_overapproximation)
                route.precision = GuardPrecision::necessary_overapproximation;

            auto& target_routes = routes_by_target[edge.target];
            const auto known_route = std::ranges::find(target_routes, route);
            if (known_route != target_routes.end())
                continue;
            if (target_routes.size() < options.maximum_routes_per_target) {
                target_routes.push_back(route);
                std::ranges::sort(target_routes, route_less);
            } else if (target_routes.size() >= options.maximum_routes_per_target) {
                result.complete = false;
                if (!result.incomplete_reason)
                    result.incomplete_reason = "an alternate-route budget was exhausted";
                continue;
            }
            // Bound queued memory as well as popped work: a high-degree node cannot enqueue millions of path states.
            if (states_admitted >= options.maximum_states) {
                result.complete = false;
                if (!result.incomplete_reason)
                    result.incomplete_reason = "the SameType path-state budget was exhausted";
                continue;
            }
            // Every alternative branches from the same prefix, so preserve that prefix for later neighbors.
            auto visited = state.visited;
            visited.push_back(edge.target);
            pending.push_back(PathState{edge.target, std::move(visited), std::move(route),
                                        state.start_context_satisfied || !edge_context.empty()});
            ++states_admitted;
        }
    }
    result.related.reserve(routes_by_target.size());
    for (auto& [target, routes] : routes_by_target)
        result.related.push_back(SameTypeReachability{target, std::move(routes)});
    return result;
}

} // namespace recode::core
