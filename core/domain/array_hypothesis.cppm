// Module purpose: This module represents affine indexed memory accesses as durable array-member candidates while
// preserving the distinction between observed byte arithmetic and a source-level array declaration. It retains each
// signed index stride and unknown extent, and derives proof recipes only from complete ABI endpoint, DFG, and pointee
// SameType evidence for caller-rooted observations or exact entry-slot evidence for standalone function inputs.
// Entry-slot observations outside the entry block require an exact bounded CFG path guard. Opaque SSA index values
// stay opaque; a coefficient proven by the address normalizer remains usable.
module;

#include <nlohmann/json.hpp>

export module recode.core.array_hypothesis;

import std;
import recode.core.abi_call_endpoints;
import recode.core.condition_expression;
import recode.core.diagnostics;
import recode.core.function_candidates;
import recode.core.high_pcode_graph;
import recode.core.hypothesis;
import recode.core.identifiers;

export namespace recode::core {

/// Stable proposition kind for a possible indexed member access on a nominated type subject.
inline constexpr std::string_view array_field_hypothesis_kind{"ArrayFieldHypothesis.v1"};
/// Bounds the canonical payload size for one array-field candidate.
inline constexpr std::size_t maximum_array_field_hypothesis_payload_bytes{64U * 1024U};
/// Bounds array rank inferred from independent affine SSA terms.
inline constexpr std::size_t maximum_array_field_dimensions{32U};
/// Bounds the memory width retained by one array-access observation.
inline constexpr std::uint32_t maximum_array_field_access_width_bytes{1U * 1024U * 1024U};
/// Bounds acyclic CFG size while deriving an exact path condition for an indexed access.
inline constexpr std::size_t maximum_array_field_path_blocks{512U};
/// Bounds enumerated routes to one access block before the complete inference is discarded.
inline constexpr std::size_t maximum_array_field_path_routes{128U};
/// Bounds the composed Boolean path condition retained in one array candidate.
inline constexpr std::size_t maximum_array_field_path_guard_nodes{512U};
/// Versioned rule name used by independently sufficient endpoint access recipes.
inline constexpr std::string_view abi_call_endpoint_array_field_rule_version{"abi-call-endpoint-array-field.v1"};
/// Versioned rule name used by independently sufficient direct function-entry array access recipes.
inline constexpr std::string_view function_entry_array_field_rule_version{"native-function-entry-array-field.v1"};
/// Versioned rule name used by independently sufficient CFG-path-guarded entry-array recipes.
inline constexpr std::string_view function_entry_array_path_guard_rule_version{"native-function-entry-array-path.v1"};
/// Prefix for an array candidate tied to one exact function body and retained DFG.
inline constexpr std::string_view function_entry_array_field_context_prefix{"native-function-entry-array.v1:"};

/// Stores one affine index stride and an optional bound without asserting that the bound is known.
struct ArrayFieldDimension final {
    /// Signed byte distance contributed by increasing this independent affine term by one.
    std::int64_t stride_bytes{};
    /// Number of valid index values when independently established; native access observations leave this unknown.
    std::optional<std::uint64_t> extent;

    /// Compares the dimension stride and its independently established extent.
    friend bool operator==(const ArrayFieldDimension&, const ArrayFieldDimension&) = default;
};

/// Proposes an array-member interpretation while retaining access range and every dimension's unknown extent.
struct ArrayFieldHypothesisPayload final {
    /// Stable pointee/type subject for this candidate; never a SameType component representative.
    SubjectRef type_subject;
    /// Nonnegative base displacement before any retained affine index terms.
    std::uint64_t byte_offset{};
    /// Pointer arithmetic width under which the address expression was normalized.
    std::uint32_t pointer_width_bytes{};
    /// Exact bytes read or written by the observed access; this is not an inferred element type.
    std::uint32_t access_width_bytes{};
    /// Canonically ordered signed index strides; each extent remains optional and normally unknown.
    std::vector<ArrayFieldDimension> dimensions;
    /// Exact endpoint or body/DFG context preventing local evidence from becoming an unconditional type declaration.
    ConditionContextRef condition_context;
    /// Exact CFG path condition for a guarded function-entry access; absence preserves the legacy unguarded schema.
    std::optional<ConditionExpressionDag> path_guard;

    /// Compares the proposed array access shape and its full applicability boundary.
    friend bool operator==(const ArrayFieldHypothesisPayload&, const ArrayFieldHypothesisPayload&) = default;
};

/// Groups one indexed-member proposal with independent operation-specific proof recipes.
struct AbiCallEndpointArrayFieldCandidate final {
    /// Stable candidate identity on the endpoint's nominated pointee subject.
    HypothesisRecord hypothesis;
    /// Each exact memory operation that independently reproduces this candidate.
    std::vector<DerivationRecord> derivations;
    /// Graph-local access operation IDs corresponding to the exact recipes above.
    std::vector<std::uint64_t> access_operation_ids;

    /// Compares the immutable candidate and all independently supporting access sites.
    friend bool operator==(const AbiCallEndpointArrayFieldCandidate&, const AbiCallEndpointArrayFieldCandidate&) =
        default;
};

/// Reports durable array candidates separately from incomplete scans and discarded candidate budgets.
struct AbiCallEndpointArrayFieldInference final {
    /// Distinct access shapes ordered by stable hypothesis identity.
    std::vector<AbiCallEndpointArrayFieldCandidate> candidates;
    /// Number of endpoint-rooted access rows considered before array-candidate filters.
    std::size_t access_observation_count{};
    /// Whether the bounded graph and ABI evidence sufficed to enumerate every relevant address site.
    bool evidence_complete{true};
    /// Whether an access or candidate limit discarded the entire result.
    bool budget_exceeded{};
};

/// Names the same candidate rows when the root evidence comes from an uncalled function-entry ABI slot.
using FunctionEntryArrayFieldCandidate = AbiCallEndpointArrayFieldCandidate;

/// Names the same bounded result contract for function-entry array inference.
using FunctionEntryArrayFieldInference = AbiCallEndpointArrayFieldInference;

/// Builds the canonical context that binds an entry-array candidate to its exact body and DFG owners.
/// @param body_hypothesis_id Exact function-body proposition used to define the entry ABI slot.
/// @param data_flow_hypothesis_id Exact DFG proposition whose SSA values and access operation IDs are retained.
/// @return Length-delimited context, or an empty context if either owner identity is missing.
[[nodiscard]] inline ConditionContextRef function_entry_array_field_context(
    const HypothesisId& body_hypothesis_id, const HypothesisId& data_flow_hypothesis_id) {
    if (body_hypothesis_id.empty() || data_flow_hypothesis_id.empty())
        return {};
    return ConditionContextRef{std::string{function_entry_array_field_context_prefix} +
                               std::to_string(body_hypothesis_id.value().size()) + ":" +
                               body_hypothesis_id.value() + data_flow_hypothesis_id.value()};
}

/// Decodes the exact body and DFG owners from a canonical function-entry array context.
/// @param context Candidate applicability context retained in the immutable payload.
/// @return Exact body and DFG IDs, or a resource-mismatch diagnostic for malformed identity framing.
[[nodiscard]] inline Result<std::pair<HypothesisId, HypothesisId>> decode_function_entry_array_field_context(
    const ConditionContextRef& context) {
    const auto value = context.value();
    if (!value.starts_with(function_entry_array_field_context_prefix))
        return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                           "An array-field candidate has no function-entry context"));
    const auto framed = std::string_view{value}.substr(function_entry_array_field_context_prefix.size());
    const auto separator = framed.find(':');
    if (separator == std::string_view::npos || separator == 0U)
        return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                           "A function-entry array context has invalid owner framing"));
    std::size_t body_id_length{};
    const auto [parsed_end, parse_error] = std::from_chars(framed.data(), framed.data() + separator, body_id_length);
    if (parse_error != std::errc{} || parsed_end != framed.data() + separator || body_id_length == 0U ||
        body_id_length > framed.size() - separator - 1U)
        return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                           "A function-entry array context has an invalid body identity length"));
    const auto body_begin = separator + 1U;
    const auto body_id = framed.substr(body_begin, body_id_length);
    const auto data_flow_id = framed.substr(body_begin + body_id_length);
    if (data_flow_id.empty())
        return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                           "A function-entry array context has no DFG identity"));
    return std::pair{HypothesisId{std::string{body_id}}, HypothesisId{std::string{data_flow_id}}};
}

/// Validates one possible indexed-member interpretation without assigning element type or extent.
/// @param payload Candidate subject, byte range, pointer width, strides, extents, and call context.
/// @return Success only when the payload is bounded, canonicalizable, and contains a nonempty range and dimensions.
[[nodiscard]] inline Result<void> validate_array_field_hypothesis_payload(const ArrayFieldHypothesisPayload& payload) {
    if (payload.type_subject.empty() || payload.pointer_width_bytes == 0U || payload.pointer_width_bytes > 8U ||
        payload.access_width_bytes == 0U ||
        payload.access_width_bytes > maximum_array_field_access_width_bytes || payload.dimensions.empty() ||
        payload.dimensions.size() > maximum_array_field_dimensions || payload.condition_context.empty())
        return std::unexpected(Error::make(
            DiagnosticCode::invalid_argument,
            "An array-field candidate requires a stable subject, supported widths, dimensions, and exact context"));
    const auto pointer_bits = payload.pointer_width_bytes * 8U;
    if (pointer_bits < 64U && payload.byte_offset >= (std::uint64_t{1U} << pointer_bits))
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "An array-field base displacement exceeds its pointer-width domain"));
    if (payload.byte_offset > std::numeric_limits<std::uint64_t>::max() - payload.access_width_bytes)
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "An array-field access range overflows its unsigned byte domain"));
    for (std::size_t index = 0U; index < payload.dimensions.size(); ++index) {
        const auto& dimension = payload.dimensions[index];
        if (dimension.stride_bytes == 0)
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "An array-field dimension must retain a nonzero byte stride"));
        if (index != 0U) {
            const auto& previous = payload.dimensions[index - 1U];
            const auto magnitude = [](std::int64_t value) noexcept {
                return value < 0 ? static_cast<std::uint64_t>(-(value + 1)) + 1U
                                 : static_cast<std::uint64_t>(value);
            };
            const auto previous_magnitude = magnitude(previous.stride_bytes);
            const auto current_magnitude = magnitude(dimension.stride_bytes);
            if (previous_magnitude < current_magnitude ||
                (previous_magnitude == current_magnitude && previous.stride_bytes > dimension.stride_bytes) ||
                (previous.stride_bytes == dimension.stride_bytes && previous.extent > dimension.extent))
                return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                                   "Array-field dimensions are not in canonical stride order"));
        }
    }
    if (payload.path_guard) {
        if (payload.path_guard->nodes().size() > maximum_array_field_path_guard_nodes)
            return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                               "An array-field path guard exceeds its expression-node limit"));
        const auto encoded_guard = encode_condition_expression_dag(*payload.path_guard);
        if (!encoded_guard)
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "An array-field path guard is not a canonical Boolean expression"));
    }
    return {};
}

/// Encodes a bounded array-field candidate as canonical JSON with decimal-safe offsets, strides, and extents.
/// @param payload Candidate shape; dimensions are canonicalized by descending stride magnitude.
/// @return Canonical payload bytes or an argument/resource diagnostic.
[[nodiscard]] inline Result<std::string> encode_array_field_hypothesis_payload(ArrayFieldHypothesisPayload payload) {
    const auto magnitude = [](std::int64_t value) noexcept {
        return value < 0 ? static_cast<std::uint64_t>(-(value + 1)) + 1U : static_cast<std::uint64_t>(value);
    };
    std::ranges::sort(payload.dimensions, [&](const auto& left, const auto& right) {
        const auto left_magnitude = magnitude(left.stride_bytes);
        const auto right_magnitude = magnitude(right.stride_bytes);
        if (left_magnitude != right_magnitude)
            return left_magnitude > right_magnitude;
        if (left.stride_bytes != right.stride_bytes)
            return left.stride_bytes < right.stride_bytes;
        return left.extent < right.extent;
    });
    if (const auto valid = validate_array_field_hypothesis_payload(payload); !valid)
        return std::unexpected(valid.error());

    nlohmann::json dimensions = nlohmann::json::array();
    for (const auto& dimension : payload.dimensions)
        dimensions.push_back(nlohmann::json{{"strideBytes", std::to_string(dimension.stride_bytes)},
                                            {"extent", dimension.extent
                                                           ? nlohmann::json(std::to_string(*dimension.extent))
                                                           : nlohmann::json(nullptr)}});
    nlohmann::json encoded{{"version", payload.path_guard ? 2 : 1},
                           {"typeSubject", payload.type_subject.value()},
                           {"byteOffset", std::to_string(payload.byte_offset)},
                           {"pointerWidthBytes", payload.pointer_width_bytes},
                           {"accessWidthBytes", payload.access_width_bytes},
                           {"dimensions", std::move(dimensions)},
                           {"conditionContext", payload.condition_context.value()}};
    if (payload.path_guard) {
        const auto encoded_guard = encode_condition_expression_dag(*payload.path_guard);
        if (!encoded_guard)
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "An array-field path guard could not be encoded canonically"));
        try {
            encoded["pathGuard"] = nlohmann::json::parse(*encoded_guard);
        } catch (const std::exception&) {
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "An encoded array-field path guard is not valid JSON"));
        }
    }
    auto bytes = encoded.dump();
    if (bytes.size() > maximum_array_field_hypothesis_payload_bytes)
        return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                           "An array-field candidate payload exceeds its byte limit"));
    return bytes;
}

/// Decodes and canonically verifies one bounded array-field candidate payload.
/// @param bytes Exact UTF-8 JSON bytes retained in the immutable hypothesis identity.
/// @return Typed candidate shape or an event-corruption/size diagnostic.
[[nodiscard]] inline Result<ArrayFieldHypothesisPayload>
decode_array_field_hypothesis_payload(std::string_view bytes) {
    if (bytes.empty() || bytes.size() > maximum_array_field_hypothesis_payload_bytes)
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           "An array-field payload has an invalid byte length"));
    const auto parse_decimal = [](const nlohmann::json& value, bool signed_value) -> std::optional<std::int64_t> {
        if (!value.is_string())
            return std::nullopt;
        const auto& text = value.get_ref<const std::string&>();
        std::int64_t result{};
        const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), result);
        if (text.empty() || error != std::errc{} || end != text.data() + text.size() ||
            std::to_string(result) != text)
            return std::nullopt;
        if (!signed_value && result < 0)
            return std::nullopt;
        return result;
    };
    const auto parse_unsigned = [&](const nlohmann::json& value) -> std::optional<std::uint64_t> {
        if (!value.is_string())
            return std::nullopt;
        const auto& text = value.get_ref<const std::string&>();
        std::uint64_t result{};
        const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), result);
        if (text.empty() || error != std::errc{} || end != text.data() + text.size() ||
            std::to_string(result) != text)
            return std::nullopt;
        return result;
    };
    try {
        const auto encoded = nlohmann::json::parse(bytes);
        if (!encoded.is_object() || !encoded.contains("version") ||
            !encoded.at("version").is_number_integer() ||
            !encoded.contains("typeSubject") || !encoded.at("typeSubject").is_string() ||
            !encoded.contains("byteOffset") || !encoded.contains("pointerWidthBytes") ||
            !encoded.at("pointerWidthBytes").is_number_unsigned() || !encoded.contains("accessWidthBytes") ||
            !encoded.at("accessWidthBytes").is_number_unsigned() || !encoded.contains("dimensions") ||
            !encoded.at("dimensions").is_array() || !encoded.contains("conditionContext") ||
            !encoded.at("conditionContext").is_string())
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "An array-field payload has an unknown schema or missing fields"));
        const auto schema_version = encoded.at("version").get<int>();
        if ((schema_version == 1 && (encoded.size() != 7U || encoded.contains("pathGuard"))) ||
            (schema_version == 2 && (encoded.size() != 8U || !encoded.contains("pathGuard"))) ||
            (schema_version != 1 && schema_version != 2))
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "An array-field payload has an unsupported version or field set"));

        const auto byte_offset = parse_unsigned(encoded.at("byteOffset"));
        if (!byte_offset)
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "An array-field offset is not a canonical unsigned decimal"));
        std::vector<ArrayFieldDimension> dimensions;
        if (encoded.at("dimensions").size() > maximum_array_field_dimensions)
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "An array-field payload exceeds its dimension limit"));
        for (const auto& row : encoded.at("dimensions")) {
            if (!row.is_object() || row.size() != 2U || !row.contains("strideBytes") || !row.contains("extent"))
                return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                                   "An array-field dimension has an invalid shape"));
            const auto stride = parse_decimal(row.at("strideBytes"), true);
            if (!stride)
                return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                                   "An array-field stride is not a canonical signed decimal"));
            std::optional<std::uint64_t> extent;
            if (!row.at("extent").is_null()) {
                extent = parse_unsigned(row.at("extent"));
                if (!extent)
                    return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                                       "An array-field extent is not a canonical unsigned decimal"));
            }
            dimensions.push_back(ArrayFieldDimension{*stride, extent});
        }
        std::optional<ConditionExpressionDag> path_guard;
        if (schema_version == 2) {
            if (!encoded.at("pathGuard").is_object())
                return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                                   "An array-field path guard has an invalid shape"));
            const auto decoded_guard = decode_condition_expression_dag(encoded.at("pathGuard").dump(),
                                                                       maximum_array_field_path_guard_nodes);
            if (!decoded_guard)
                return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                                   "An array-field path guard is malformed or noncanonical"));
            path_guard = *decoded_guard;
        }
        ArrayFieldHypothesisPayload payload{SubjectRef{encoded.at("typeSubject").get<std::string>()},
                                            *byte_offset,
                                            encoded.at("pointerWidthBytes").get<std::uint32_t>(),
                                            encoded.at("accessWidthBytes").get<std::uint32_t>(),
                                            std::move(dimensions),
                                            ConditionContextRef{encoded.at("conditionContext").get<std::string>()},
                                            std::move(path_guard)};
        const auto valid = validate_array_field_hypothesis_payload(payload);
        if (!valid)
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "An array-field payload violates its range or candidate contract"));
        const auto canonical = encode_array_field_hypothesis_payload(payload);
        if (!canonical || *canonical != bytes)
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "An array-field payload is not in canonical JSON form"));
        return payload;
    } catch (const std::exception&) {
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           "An array-field payload contains malformed JSON"));
    }
}

/// Creates a stable immutable array-field proposal on its nominated type subject.
/// @param payload Candidate address shape, unknown extents, and exact applicability context.
/// @param scope Resource or module applicability inherited from the graph owners.
/// @return Canonical array-field hypothesis or a payload-validation diagnostic.
[[nodiscard]] Result<HypothesisRecord>
create_array_field_hypothesis_record(ArrayFieldHypothesisPayload payload, ScopeRef scope = {});

/// Validates the stable kind, subject, and owner shape of a typed array-field record.
/// @param record Immutable registry record to check before interpreting its payload.
/// @return Success only for a canonical array-field identity with no generic owner references.
[[nodiscard]] Result<void> validate_array_field_hypothesis_record(const HypothesisRecord& record);

/// Derives possible array-member access patterns from exact endpoint-rooted affine LOAD/STORE observations.
/// @param endpoint_hypothesis_id Stable call endpoint that supplies the base SSA value.
/// @param endpoint Exact ABI relation whose callee graph contains the access observations.
/// @param callee_graph Retained High DFG carrying the endpoint entry input and memory operations.
/// @param scope Resource scope shared by the endpoint and its candidate proofs.
/// @param maximum_accesses Maximum endpoint-related access observations examined, from one through 100,000.
/// @return Candidates with signed strides, exact access widths, and unknown extents; incomplete scans return no rows.
/// @errors Returns a mismatch for forged endpoint/graph evidence and an argument error for an invalid bound.
[[nodiscard]] Result<AbiCallEndpointArrayFieldInference> derive_abi_call_endpoint_array_fields(
    const HypothesisId& endpoint_hypothesis_id, const AbiCallEndpointBindingHypothesisPayload& endpoint,
    const FunctionDataFlowGraphPayload& callee_graph, ScopeRef scope, std::size_t maximum_accesses);

/// Derives indexed-member candidates from complete direct function-entry ABI slot observations.
/// @param body_hypothesis_id Stable function body that anchors the input type subject and entry address.
/// @param body Decoded function-body ranges used to bound the exact machine instruction evidence.
/// @param data_flow_hypothesis_id Exact DFG identity scoping the SSA values and memory operations.
/// @param control_flow_graph Exact paired CFG used to bind entry-block accesses and reconstruct non-entry path guards.
/// @param data_flow_graph Captured High graph containing ABI slot bindings and normalized memory addresses.
/// @param scope Resource applicability shared by the proposition and each proof recipe.
/// @param maximum_accesses Upper bound for the evidence scan, from one through 100,000.
/// @return Candidates with exact strides and access widths, unknown extents, and exact CFG guards outside the entry
///         block; incomplete scans return no rows.
/// @errors Returns a mismatch for forged owner/slot evidence and an argument error for an invalid bound.
[[nodiscard]] Result<FunctionEntryArrayFieldInference> derive_function_entry_array_fields(
    const HypothesisId& body_hypothesis_id, const FunctionBodyHypothesisPayload& body,
    const HypothesisId& data_flow_hypothesis_id, const HighControlFlowGraphPayload& control_flow_graph,
    const FunctionDataFlowGraphPayload& data_flow_graph, ScopeRef scope, std::size_t maximum_accesses = 100'000U);

/// Re-derives an entry-array conclusion and one operation-specific recipe before persistence or replay.
/// @param array_record Typed candidate that must match the exact entry ABI slot and address shape.
/// @param derivation Independent support recipe for one exact memory operation.
/// @param body_hypothesis_id Exact body owner named by the candidate context and recipe premises.
/// @param body Decoded body that owns the entry address and valid instruction ranges.
/// @param data_flow_hypothesis_id Exact DFG owner named by the candidate context and recipe premises.
/// @param control_flow_graph Exact CFG paired with the DFG for entry reachability and path-guard revalidation.
/// @param data_flow_graph Retained graph used to reproduce the address and operation evidence.
/// @param scope Expected resource scope shared by all owners and the conclusion.
/// @return Success only if immutable identity, exact owner premises, and recipe all rederive from the graph.
[[nodiscard]] Result<void> validate_function_entry_array_field_derivation_against_graph(
    const HypothesisRecord& array_record, const DerivationRecord& derivation,
    const HypothesisId& body_hypothesis_id, const FunctionBodyHypothesisPayload& body,
    const HypothesisId& data_flow_hypothesis_id, const HighControlFlowGraphPayload& control_flow_graph,
    const FunctionDataFlowGraphPayload& data_flow_graph, const ScopeRef& scope);

/// Reconstructs a function-entry array proposition from the exact body, DFG, CFG, and ABI slot evidence.
/// @param array_record Immutable candidate submitted by the publisher or replay reader.
/// @param body_hypothesis_id Exact function body named by the candidate's reserved context.
/// @param body Decoded body whose ABI entry and ranges bound access observations.
/// @param data_flow_hypothesis_id Exact DFG named by the candidate's reserved context.
/// @param control_flow_graph Exact paired CFG used to identify the entry block and rederive non-entry guards.
/// @param data_flow_graph Exact retained graph that rederives the array candidate.
/// @param scope Resource scope shared by the candidate and graph owners.
/// @return Success only if the full candidate identity is present in complete inference from those owners.
[[nodiscard]] Result<void> validate_function_entry_array_field_hypothesis_against_graph(
    const HypothesisRecord& array_record, const HypothesisId& body_hypothesis_id,
    const FunctionBodyHypothesisPayload& body, const HypothesisId& data_flow_hypothesis_id,
    const HighControlFlowGraphPayload& control_flow_graph, const FunctionDataFlowGraphPayload& data_flow_graph,
    const ScopeRef& scope);

/// Re-derives an array-field conclusion and its exact endpoint-access proof before it is persisted.
/// @param array_record Typed candidate that must be reproduced by one endpoint-rooted address expression.
/// @param derivation Independent access recipe submitted for that candidate.
/// @param endpoint_hypothesis_id Exact endpoint named by the access context and proof premises.
/// @param endpoint Decoded endpoint whose callee input must occur as the unscaled address base.
/// @param callee_graph Exact retained graph used to regenerate the access shape and recipe.
/// @param scope Expected resource scope for the candidate and recipe.
/// @return Success only when the full immutable conclusion and a deterministic operation-specific recipe match.
[[nodiscard]] Result<void> validate_abi_call_endpoint_array_field_derivation_against_graph(
    const HypothesisRecord& array_record, const DerivationRecord& derivation,
    const HypothesisId& endpoint_hypothesis_id, const AbiCallEndpointBindingHypothesisPayload& endpoint,
    const FunctionDataFlowGraphPayload& callee_graph, const ScopeRef& scope);

/// Reconstructs a call-scoped array-field proposition from its exact endpoint and retained callee graph.
/// @param array_record Immutable candidate submitted by a publisher or replay reader.
/// @param endpoint_hypothesis_id Exact endpoint named by the candidate's reserved condition context.
/// @param endpoint Decoded ABI relation whose callee input roots the candidate address.
/// @param callee_graph Exact DFG retained by that endpoint.
/// @param scope Resource scope shared by the candidate and endpoint owners.
/// @return Success only if the complete deterministic inference reproduces the proposition identity.
[[nodiscard]] Result<void> validate_abi_call_endpoint_array_field_hypothesis_against_graph(
    const HypothesisRecord& array_record, const HypothesisId& endpoint_hypothesis_id,
    const AbiCallEndpointBindingHypothesisPayload& endpoint, const FunctionDataFlowGraphPayload& callee_graph,
    const ScopeRef& scope);

} // namespace recode::core

namespace recode::core {
namespace array_hypothesis_detail {

/// Interprets coefficient bits as a signed two's-complement stride at the expression pointer width.
/// @param coefficient Modular affine coefficient retained by the DFG normalizer.
/// @param width_bytes Pointer width that defines the coefficient sign bit.
/// @return Signed stride if the width is supported; otherwise no value.
[[nodiscard]] inline std::optional<std::int64_t> signed_stride(std::uint64_t coefficient,
                                                               std::uint32_t width_bytes) noexcept {
    if (width_bytes == 0U || width_bytes > sizeof(std::uint64_t))
        return std::nullopt;
    if (width_bytes == sizeof(std::uint64_t))
        return std::bit_cast<std::int64_t>(coefficient);
    const auto bit_count = width_bytes * 8U;
    const auto mask = (std::uint64_t{1U} << bit_count) - 1U;
    const auto sign_bit = std::uint64_t{1U} << (bit_count - 1U);
    const auto signed_bits = (coefficient & sign_bit) != 0U ? (coefficient | ~mask) : (coefficient & mask);
    return std::bit_cast<std::int64_t>(signed_bits);
}

/// Computes a complete exact path guard for one reachable block in a bounded acyclic CFG.
/// @param graph_id Exact DFG owner for every branch-condition value and expression leaf.
/// @param control_flow_graph Paired CFG whose edges define every route considered by the proof.
/// @param data_flow_graph DFG that owns the source values used by captured CBRANCH edges.
/// @param entry_block_id Exact function-entry block from which reachability is measured.
/// @param target_block_id Block containing the indexed memory access.
/// @return A retained Boolean DAG when every entry-to-target route is exact, or empty when any route is unknown,
///         cyclic, unsupported, or unreachable.
/// @errors Returns a bounded resource error when graph/path/expression limits prevent a complete path proof, and an
///         event-corruption error when validated graph references cannot be decoded consistently.
[[nodiscard]] inline Result<std::optional<ConditionExpressionDag>> derive_exact_entry_path_guard(
    const HypothesisId& graph_id, const HighControlFlowGraphPayload& control_flow_graph,
    const FunctionDataFlowGraphPayload& data_flow_graph, std::uint32_t entry_block_id,
    std::uint32_t target_block_id) {
    if (entry_block_id == target_block_id)
        return std::optional<ConditionExpressionDag>{};
    if (control_flow_graph.blocks.size() > maximum_array_field_path_blocks)
        return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                           "The CFG is too large for exact array access path guards"));

    std::unordered_set<std::uint32_t> block_ids;
    for (const auto& block : control_flow_graph.blocks)
        if (!block_ids.insert(block.id).second)
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "The CFG repeats a block identity during array path analysis"));
    if (!block_ids.contains(entry_block_id) || !block_ids.contains(target_block_id))
        return std::optional<ConditionExpressionDag>{};

    std::unordered_map<std::uint32_t, std::vector<std::size_t>> outgoing;
    std::unordered_map<std::uint32_t, std::vector<std::size_t>> incoming;
    for (std::size_t index = 0U; index < control_flow_graph.edges.size(); ++index) {
        const auto& edge = control_flow_graph.edges[index];
        if (!block_ids.contains(edge.source_block) || !block_ids.contains(edge.target_block))
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "An array path edge names a block outside its CFG"));
        outgoing[edge.source_block].push_back(index);
        incoming[edge.target_block].push_back(index);
    }

    const auto closure = [&](std::uint32_t root,
                             const std::unordered_map<std::uint32_t, std::vector<std::size_t>>& adjacency,
                             bool reverse) {
        std::unordered_set<std::uint32_t> visited{root};
        std::deque<std::uint32_t> pending{root};
        while (!pending.empty()) {
            const auto current = pending.front();
            pending.pop_front();
            const auto rows = adjacency.find(current);
            if (rows == adjacency.end())
                continue;
            for (const auto edge_index : rows->second) {
                const auto& edge = control_flow_graph.edges[edge_index];
                const auto next = reverse ? edge.source_block : edge.target_block;
                if (visited.insert(next).second)
                    pending.push_back(next);
            }
        }
        return visited;
    };
    const auto reachable = closure(entry_block_id, outgoing, false);
    const auto can_reach_target = closure(target_block_id, incoming, true);
    if (!reachable.contains(target_block_id))
        return std::optional<ConditionExpressionDag>{};

    std::unordered_set<std::uint32_t> relevant_blocks;
    for (const auto block_id : reachable)
        if (can_reach_target.contains(block_id))
            relevant_blocks.insert(block_id);
    std::vector<std::size_t> relevant_edges;
    std::unordered_map<std::uint32_t, std::vector<std::size_t>> relevant_outgoing;
    std::unordered_map<std::uint32_t, std::size_t> indegree;
    for (const auto block_id : relevant_blocks)
        indegree.emplace(block_id, 0U);
    for (std::size_t index = 0U; index < control_flow_graph.edges.size(); ++index) {
        const auto& edge = control_flow_graph.edges[index];
        if (!relevant_blocks.contains(edge.source_block) || !relevant_blocks.contains(edge.target_block))
            continue;
        // A loop or unstructured edge requires a fixed-point/path-union proof that this bounded rule does not make.
        if (edge.back_edge || edge.loop_edge || edge.irreducible || edge.goto_edge || edge.loop_exit ||
            edge.default_switch || edge.condition_state != DecompilationHighControlFlowConditionState::cbranch)
            return std::optional<ConditionExpressionDag>{};
        relevant_edges.push_back(index);
        relevant_outgoing[edge.source_block].push_back(index);
        ++indegree[edge.target_block];
    }

    std::deque<std::uint32_t> ready;
    for (const auto& [block_id, degree] : indegree)
        if (degree == 0U)
            ready.push_back(block_id);
    std::size_t ordered_blocks{};
    while (!ready.empty()) {
        const auto block_id = ready.front();
        ready.pop_front();
        ++ordered_blocks;
        const auto rows = relevant_outgoing.find(block_id);
        if (rows == relevant_outgoing.end())
            continue;
        for (const auto edge_index : rows->second) {
            const auto target = control_flow_graph.edges[edge_index].target_block;
            auto& target_degree = indegree[target];
            if (--target_degree == 0U)
                ready.push_back(target);
        }
    }
    if (ordered_blocks != relevant_blocks.size())
        return std::optional<ConditionExpressionDag>{};

    const auto context_text = "native-array-path.v1:" + graph_id.value();
    if (context_text.size() > 128U)
        return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                           "The exact array path context exceeds its bounded identity length"));
    const ConditionContextRef context{context_text};
    std::unordered_map<std::uint32_t, ConditionExpressionExtraction> source_conditions;
    std::unordered_map<std::size_t, ConditionExpressionDag> edge_guards;
    for (const auto edge_index : relevant_edges) {
        const auto& edge = control_flow_graph.edges[edge_index];
        if (!edge.branch_condition_value || !edge.native_true_edge || !edge.condition_boolean_flip ||
            !edge.fallthrough_when_true)
            return std::optional<ConditionExpressionDag>{};
        auto condition = source_conditions.find(*edge.branch_condition_value);
        if (condition == source_conditions.end()) {
            auto extraction = extract_condition_expression(graph_id, data_flow_graph, *edge.branch_condition_value,
                                                           context);
            if (!extraction)
                return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                                   "An array CFG condition references malformed DFG evidence"));
            condition = source_conditions.emplace(*edge.branch_condition_value, std::move(*extraction)).first;
        }
        const auto guard = derive_condition_edge_guard(edge, &condition->second, context,
                                                      maximum_array_field_path_guard_nodes);
        if (!guard)
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "An exact array path edge guard could not be reconstructed"));
        if (guard->summary.precision != GuardPrecision::exact || !guard->dag || !guard->summary.expression ||
            guard->summary.expression != guard->dag->root())
            return std::optional<ConditionExpressionDag>{};
        edge_guards.emplace(edge_index, *guard->dag);
    }

    std::vector<std::vector<std::size_t>> paths;
    std::vector<std::size_t> current_path;
    bool route_budget_exceeded{};
    const auto enumerate_paths = [&](auto&& self, std::uint32_t block_id) -> void {
        if (route_budget_exceeded)
            return;
        if (block_id == target_block_id) {
            paths.push_back(current_path);
            route_budget_exceeded = paths.size() > maximum_array_field_path_routes;
            return;
        }
        const auto rows = relevant_outgoing.find(block_id);
        if (rows == relevant_outgoing.end())
            return;
        for (const auto edge_index : rows->second) {
            current_path.push_back(edge_index);
            self(self, control_flow_graph.edges[edge_index].target_block);
            current_path.pop_back();
            if (route_budget_exceeded)
                return;
        }
    };
    enumerate_paths(enumerate_paths, entry_block_id);
    if (route_budget_exceeded)
        return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                           "The array access has too many exact CFG routes to retain safely"));
    if (paths.empty())
        return std::optional<ConditionExpressionDag>{};

    ConditionDagBuilder builder{maximum_array_field_path_guard_nodes};
    std::unordered_map<std::size_t, ConditionExpressionId> imported_edges;
    std::vector<ConditionExpressionId> route_roots;
    route_roots.reserve(paths.size());
    for (const auto& path : paths) {
        std::vector<ConditionExpressionId> edge_expressions;
        edge_expressions.reserve(path.size());
        for (const auto edge_index : path) {
            auto expression = imported_edges.find(edge_index);
            if (expression == imported_edges.end()) {
                const auto guard = edge_guards.find(edge_index);
                if (guard == edge_guards.end())
                    return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                                       "An array path lost one of its exact edge guards"));
                const auto imported = builder.import_expression(guard->second);
                if (!imported)
                    return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                                       "Array path guards exceed the expression composition budget"));
                expression = imported_edges.emplace(edge_index, *imported).first;
            }
            edge_expressions.push_back(expression->second);
        }
        const auto route = builder.all_of(edge_expressions);
        if (!route)
            return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                               "Array route conditions exceed the expression composition budget"));
        // Keep route roots in a separate vector after each path has been canonicalized.
        route_roots.push_back(*route);
    }
    const auto root = builder.any_of(route_roots);
    if (!root)
        return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                           "Array path alternatives exceed the expression composition budget"));
    const auto dag = builder.finish(*root);
    if (!dag)
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           "The composed array path guard could not be frozen"));
    const auto* root_node = dag->find(dag->root());
    if (root_node == nullptr || (root_node->kind == ConditionExpressionKind::constant && !root_node->constant_value))
        return std::optional<ConditionExpressionDag>{};
    return std::optional<ConditionExpressionDag>{*dag};
}

} // namespace array_hypothesis_detail

/// Derives unknown-extent array-field candidates from complete exact endpoint evidence.
/// @param endpoint_hypothesis_id Stable call endpoint that supplies the base SSA value.
/// @param endpoint Exact ABI relation whose callee graph contains the access observations.
/// @param callee_graph Retained High DFG carrying the endpoint entry input and memory operations.
/// @param scope Resource scope shared by the endpoint and its candidate proofs.
/// @param maximum_accesses Maximum endpoint-related access observations examined, from one through 100,000.
/// @return Deterministic candidate rows or an empty incomplete/budget-exceeded result.
/// @errors Returns a mismatch for forged endpoint/graph evidence and an argument error for an invalid bound.
[[nodiscard]] Result<AbiCallEndpointArrayFieldInference> derive_abi_call_endpoint_array_fields(
    const HypothesisId& endpoint_hypothesis_id, const AbiCallEndpointBindingHypothesisPayload& endpoint,
    const FunctionDataFlowGraphPayload& callee_graph, ScopeRef scope, std::size_t maximum_accesses) {
    if (endpoint_hypothesis_id.empty() || maximum_accesses == 0U || maximum_accesses > 100'000U)
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "An array-field inference bound must be from one through 100,000"));
    const auto accesses = derive_abi_call_endpoint_field_accesses(endpoint_hypothesis_id, endpoint, callee_graph,
                                                                  maximum_accesses);
    if (!accesses)
        return std::unexpected(accesses.error());
    AbiCallEndpointArrayFieldInference inference;
    inference.access_observation_count = accesses->candidates.size();
    inference.evidence_complete = accesses->evidence_complete;
    inference.budget_exceeded = accesses->budget_exceeded;
    if (!inference.evidence_complete || inference.budget_exceeded)
        return inference;
    const auto pointee_relation =
        derive_abi_call_endpoint_pointee_same_type(endpoint_hypothesis_id, endpoint, callee_graph, scope);
    if (!pointee_relation)
        return std::unexpected(pointee_relation.error());
    if (!pointee_relation->has_value())
        return inference;

    const auto& candidate = callee_graph.abi_high_value_candidates[endpoint.candidate.callee_high_value_candidate_index];
    const auto root_value = std::ranges::find(callee_graph.values, candidate.high_value_id, &HighPcodeValue::id);
    if (root_value == callee_graph.values.end() || root_value->width_bytes == 0U || root_value->width_bytes > 8U)
        return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                           "An array-field endpoint lacks its exact pointer-width base value"));
    const auto type_subject = abi_call_endpoint_callee_type_subject(
        endpoint.callee_body_id, endpoint.candidate.profile_id, endpoint.candidate.ordinal,
        endpoint.candidate.value_class);
    const ConditionContextRef context{std::string{abi_call_endpoint_pointee_same_type_context_prefix} +
                                      endpoint_hypothesis_id.value()};
    for (const auto& access : accesses->candidates) {
        if (access.control_flow_overapproximated || !access.access_width_bytes || *access.access_width_bytes == 0U ||
            *access.access_width_bytes > maximum_array_field_access_width_bytes)
            continue;
        const auto& expression = access.address_expression;
        if (expression.graph_scope != endpoint.callee_data_flow_id.value() || !expression.memory_space ||
            expression.pointer_width_bytes != root_value->width_bytes || expression.terms.size() < 2U)
            continue;
        const auto displacement = memory_expression_signed_displacement(expression);
        if (!displacement || *displacement < 0)
            continue;
        const auto root_term = std::ranges::find(expression.terms, candidate.high_value_id,
                                                 &MemoryExpressionTerm::value_id);
        if (root_term == expression.terms.end() || root_term->coefficient != 1U ||
            root_term->atom_kind != MemoryExpressionAtomKind::value)
            continue;

        std::vector<ArrayFieldDimension> dimensions;
        dimensions.reserve(expression.terms.size() - 1U);
        bool supported_terms = true;
        for (const auto& term : expression.terms) {
            if (term.value_id == candidate.high_value_id)
                continue;
            // A residual can hide a width-changing cast or unsupported index computation, so its meaning stays
            // unknown. The normalizer's exact outer modular coefficient still proves a possible byte stride.
            const auto stride = array_hypothesis_detail::signed_stride(term.coefficient, expression.pointer_width_bytes);
            if (!stride || *stride == 0) {
                supported_terms = false;
                break;
            }
            dimensions.push_back(ArrayFieldDimension{*stride, std::nullopt});
        }
        if (!supported_terms || dimensions.empty() || dimensions.size() > maximum_array_field_dimensions)
            continue;

        ArrayFieldHypothesisPayload payload{type_subject,
                                            static_cast<std::uint64_t>(*displacement),
                                            expression.pointer_width_bytes,
                                            *access.access_width_bytes,
                                            std::move(dimensions),
                                            context};
        const auto record = create_array_field_hypothesis_record(payload, scope);
        if (!record)
            return std::unexpected(record.error());
        auto existing = std::ranges::find(inference.candidates, record->id,
                                          [](const auto& row) { return row.hypothesis.id; });
        if (existing == inference.candidates.end()) {
            inference.candidates.push_back(AbiCallEndpointArrayFieldCandidate{*record, {}, {}});
            existing = std::prev(inference.candidates.end());
        } else if (existing->hypothesis.canonical_key != record->canonical_key) {
            return std::unexpected(
                Error::make(DiagnosticCode::conflict, "Distinct array-field payloads share one truncated ID"));
        }
        const std::string recipe_key = std::string{abi_call_endpoint_array_field_rule_version} + ":" +
                                       endpoint_hypothesis_id.value() + ":" + endpoint.callee_data_flow_id.value() +
                                       ":" + callee_graph.export_fingerprint + ":" +
                                       std::to_string(access.access_operation_id) + ":" +
                                       std::string{memory_access_direction_name(access.direction)};
        auto derivation = DerivationRecord::create(
            existing->hypothesis.id, recipe_key,
            {endpoint_hypothesis_id, endpoint.callee_data_flow_id, pointee_relation->value().hypothesis.id}, scope);
        if (std::ranges::find(existing->derivations, derivation.id, &DerivationRecord::id) ==
            existing->derivations.end())
            existing->derivations.push_back(std::move(derivation));
        existing->access_operation_ids.push_back(access.access_operation_id);
    }
    for (auto& row : inference.candidates) {
        std::ranges::sort(row.derivations, {}, &DerivationRecord::id);
        std::ranges::sort(row.access_operation_ids);
        row.access_operation_ids.erase(std::unique(row.access_operation_ids.begin(), row.access_operation_ids.end()),
                                       row.access_operation_ids.end());
    }
    std::ranges::sort(inference.candidates, {}, [](const auto& row) { return row.hypothesis.id; });
    return inference;
}

/// Derives unguarded indexed-member candidates from complete direct function-entry ABI slot observations.
/// @param body_hypothesis_id Stable function body that anchors the input type subject and entry address.
/// @param body Decoded function-body ranges used to bound the exact machine instruction evidence.
/// @param data_flow_hypothesis_id Exact DFG identity scoping the SSA values and memory operations.
/// @param control_flow_graph Exact paired CFG used to restrict unguarded evidence to its entry block.
/// @param data_flow_graph Captured High graph containing ABI slot bindings and normalized memory addresses.
/// @param scope Resource applicability shared by the proposition and each proof recipe.
/// @param maximum_accesses Upper bound for the evidence scan, from one through 100,000.
/// @return Candidates with exact strides and access widths and unknown extents; incomplete scans return no rows.
/// @errors Returns a mismatch for forged owner/slot evidence and an argument error for an invalid bound.
[[nodiscard]] Result<FunctionEntryArrayFieldInference> derive_function_entry_array_fields(
    const HypothesisId& body_hypothesis_id, const FunctionBodyHypothesisPayload& body,
    const HypothesisId& data_flow_hypothesis_id, const HighControlFlowGraphPayload& control_flow_graph,
    const FunctionDataFlowGraphPayload& data_flow_graph, ScopeRef scope, std::size_t maximum_accesses) {
    if (body_hypothesis_id.empty() || data_flow_hypothesis_id.empty() || maximum_accesses == 0U ||
        maximum_accesses > 100'000U)
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "Function-entry array inference needs exact owners and a valid access bound"));
    if (const auto matching_graph_bundle = validate_high_pcode_graph_bundle(control_flow_graph, data_flow_graph);
        !matching_graph_bundle)
        return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                           "Function-entry array inference requires a matching CFG/DFG export"));

    const auto entry_block = std::ranges::find_if(control_flow_graph.blocks, [&](const auto& block) {
        return block.entry_address && *block.entry_address == body.entry.offset &&
               block.address_space == body.entry.space.name();
    });
    if (entry_block == control_flow_graph.blocks.end())
        return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                           "The retained High CFG has no block at the exact body entry"));

    const auto accesses = derive_memory_access_observations(data_flow_hypothesis_id.value(), data_flow_graph.values,
                                                            data_flow_graph.operations);
    if (!accesses)
        return std::unexpected(accesses.error());
    FunctionEntryArrayFieldInference inference;
    inference.access_observation_count = accesses->size();
    if (accesses->size() > maximum_accesses) {
        inference.evidence_complete = false;
        inference.budget_exceeded = true;
        return inference;
    }

    std::map<std::uint32_t, std::vector<const AbiHighValueCandidate*>> complete_entry_candidates;
    for (const auto& candidate : data_flow_graph.abi_high_value_candidates) {
        if (candidate.slot_observation_index >= data_flow_graph.abi_register_inputs.register_slot_observations.size())
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "An entry array candidate names a missing ABI slot observation"));
        const auto& slot =
            data_flow_graph.abi_register_inputs.register_slot_observations[candidate.slot_observation_index];
        if (slot.site != AbiRegisterSlotObservationSite::function_entry_input || candidate.control_flow_overapproximated ||
            slot.control_flow_overapproximated || slot.value_class != AbiValueClass::integer_or_pointer ||
            slot.slot_storage.size == 0U || slot.entry_backed_pieces.empty() || candidate.matched_storage_pieces.empty())
            continue;

        const auto value = std::ranges::find(data_flow_graph.values, candidate.high_value_id, &HighPcodeValue::id);
        const auto operation = std::ranges::find(data_flow_graph.operations, candidate.high_operation_id,
                                                 &HighPcodeOperation::id);
        if (value == data_flow_graph.values.end() || operation == data_flow_graph.operations.end() ||
            candidate.input_ordinal >= operation->input_values.size() ||
            operation->input_values[candidate.input_ordinal] != candidate.high_value_id)
            return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                               "An entry array slot is not backed by its exact High operation use"));
        if (slot.slot_storage.size != value->width_bytes || value->width_bytes == 0U || value->width_bytes > 8U)
            continue;

        // A partial or reordered slot match cannot establish which ABI bytes supplied the pointer-width root.
        const auto covers_complete_slot = [&](std::vector<StorageLocation> pieces) {
            if (slot.slot_storage.size > std::numeric_limits<std::uint64_t>::max() - slot.slot_storage.offset)
                return false;
            std::ranges::sort(pieces, [](const auto& left, const auto& right) {
                return std::tie(left.space, left.offset, left.size) < std::tie(right.space, right.offset, right.size);
            });
            auto next = slot.slot_storage.offset;
            for (const auto& piece : pieces) {
                if (piece.space != slot.slot_storage.space || piece.size == 0U || piece.offset != next ||
                    piece.size > slot.slot_storage.offset + slot.slot_storage.size - next)
                    return false;
                next += piece.size;
            }
            return next == slot.slot_storage.offset + slot.slot_storage.size;
        };
        if (!covers_complete_slot(slot.entry_backed_pieces) || !covers_complete_slot(candidate.matched_storage_pieces))
            continue;
        auto& matches = complete_entry_candidates[candidate.high_value_id];
        const auto same_logical_slot = [&](const AbiHighValueCandidate* existing) {
            const auto& existing_slot = data_flow_graph.abi_register_inputs
                                            .register_slot_observations[existing->slot_observation_index];
            return existing_slot.profile_id == slot.profile_id && existing_slot.ordinal == slot.ordinal &&
                   existing_slot.value_class == slot.value_class && existing_slot.slot_storage == slot.slot_storage;
        };
        // A slot observation is recorded per raw machine use, so one logical ABI input can have many exact rows.
        // Keep one representative per ABI interpretation while preserving alternatives from distinct profiles.
        if (!std::ranges::any_of(matches, same_logical_slot))
            matches.push_back(&candidate);
    }

    const auto context = function_entry_array_field_context(body_hypothesis_id, data_flow_hypothesis_id);
    if (context.empty())
        return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                           "Function-entry array inference could not bind its owner context"));

    for (const auto& access : *accesses) {
        if (!access.address_expression) {
            // Keep absence conclusive only when the access carries a root value we already know is an ABI input.
            if (access.address_value_id && complete_entry_candidates.contains(*access.address_value_id)) {
                inference.evidence_complete = false;
                inference.candidates.clear();
                return inference;
            }
            continue;
        }
        const auto operation = std::ranges::find(data_flow_graph.operations, access.operation_id,
                                                 &HighPcodeOperation::id);
        if (operation == data_flow_graph.operations.end())
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "An entry array access names a missing High operation"));
        if (!operation->parent_block || access.instruction_address_space != body.entry.space.name() ||
            !std::ranges::any_of(body.body_ranges, [&](const auto& range) {
                return range.start <= access.instruction_address && access.instruction_address < range.end_exclusive;
            }))
            continue;
        std::optional<ConditionExpressionDag> path_guard;
        if (*operation->parent_block != entry_block->id) {
            const auto exact_guard = array_hypothesis_detail::derive_exact_entry_path_guard(
                data_flow_hypothesis_id, control_flow_graph, data_flow_graph, entry_block->id, *operation->parent_block);
            if (!exact_guard) {
                if (exact_guard.error().code == DiagnosticCode::resource_unavailable) {
                    inference.evidence_complete = false;
                    inference.budget_exceeded = true;
                    inference.candidates.clear();
                    return inference;
                }
                return std::unexpected(exact_guard.error());
            }
            // An unknown, cyclic, or incomplete route never becomes an unconditional array assertion.
            if (!exact_guard->has_value())
                continue;
            path_guard = **exact_guard;
        }
        const auto& expression = *access.address_expression;
        if (expression.graph_scope != data_flow_hypothesis_id.value() || !expression.memory_space ||
            expression.pointer_width_bytes == 0U || expression.pointer_width_bytes > 8U || expression.terms.size() < 2U ||
            !access.access_width_bytes || *access.access_width_bytes == 0U ||
            *access.access_width_bytes > maximum_array_field_access_width_bytes)
            continue;

        const MemoryExpressionTerm* root_term{};
        bool ambiguous_root{};
        for (const auto& term : expression.terms) {
            if (!complete_entry_candidates.contains(term.value_id) || term.atom_kind != MemoryExpressionAtomKind::value ||
                term.coefficient != 1U)
                continue;
            const auto value = std::ranges::find(data_flow_graph.values, term.value_id, &HighPcodeValue::id);
            if (value == data_flow_graph.values.end() || value->width_bytes != expression.pointer_width_bytes)
                continue;
            if (root_term != nullptr) {
                ambiguous_root = true;
                break;
            }
            root_term = &term;
        }
        if (root_term == nullptr || ambiguous_root)
            continue;
        const auto root_value = std::ranges::find(data_flow_graph.values, root_term->value_id, &HighPcodeValue::id);
        if (root_value == data_flow_graph.values.end() || root_value->width_bytes != expression.pointer_width_bytes)
            continue;
        const auto displacement = memory_expression_signed_displacement(expression);
        if (!displacement || *displacement < 0)
            continue;

        std::vector<ArrayFieldDimension> dimensions;
        dimensions.reserve(expression.terms.size() - 1U);
        bool supported_terms = true;
        for (const auto& term : expression.terms) {
            if (term.value_id == root_term->value_id)
                continue;
            // The normalizer proves the outer modular coefficient, while residual SSA atoms retain unknown meaning.
            const auto stride = array_hypothesis_detail::signed_stride(term.coefficient, expression.pointer_width_bytes);
            if (!stride || *stride == 0) {
                supported_terms = false;
                break;
            }
            dimensions.push_back(ArrayFieldDimension{*stride, std::nullopt});
        }
        if (!supported_terms || dimensions.empty() || dimensions.size() > maximum_array_field_dimensions)
            continue;

        const auto slot_candidates = complete_entry_candidates.find(root_term->value_id);
        if (slot_candidates == complete_entry_candidates.end())
            continue;
        for (const auto* slot_candidate : slot_candidates->second) {
            const auto& slot = data_flow_graph.abi_register_inputs
                                   .register_slot_observations[slot_candidate->slot_observation_index];
            const auto type_subject = abi_call_endpoint_callee_type_subject(
                body_hypothesis_id, slot.profile_id, slot.ordinal, slot.value_class);
            ArrayFieldHypothesisPayload payload{type_subject,
                                                static_cast<std::uint64_t>(*displacement),
                                                expression.pointer_width_bytes,
                                                *access.access_width_bytes,
                                                dimensions,
                                                context,
                                                path_guard};
            const auto record = create_array_field_hypothesis_record(payload, scope);
            if (!record)
                return std::unexpected(record.error());
            auto existing = std::ranges::find(inference.candidates, record->id,
                                              [](const auto& row) { return row.hypothesis.id; });
            if (existing == inference.candidates.end()) {
                inference.candidates.push_back(FunctionEntryArrayFieldCandidate{*record, {}, {}});
                existing = std::prev(inference.candidates.end());
            } else if (existing->hypothesis.canonical_key != record->canonical_key) {
                return std::unexpected(Error::make(DiagnosticCode::conflict,
                                                   "Distinct function-entry array payloads share one truncated ID"));
            }
            const auto rule_version = path_guard ? function_entry_array_path_guard_rule_version
                                                  : function_entry_array_field_rule_version;
            std::string recipe_key = std::string{rule_version} + ":" + body_hypothesis_id.value() + ":" +
                                     data_flow_hypothesis_id.value() + ":" + data_flow_graph.export_fingerprint + ":" +
                                     slot.profile_id + ":" + std::to_string(slot.ordinal) + ":" +
                                     std::to_string(std::to_underlying(slot.value_class)) + ":";
            if (path_guard)
                recipe_key += control_flow_graph.export_fingerprint + ":" + path_guard->root().value() + ":";
            recipe_key += std::to_string(access.operation_id) + ":" +
                          std::string{memory_access_direction_name(access.direction)};
            auto derivation = DerivationRecord::create(existing->hypothesis.id, recipe_key,
                                                       {body_hypothesis_id, data_flow_hypothesis_id}, scope);
            if (std::ranges::find(existing->derivations, derivation.id, &DerivationRecord::id) ==
                existing->derivations.end())
                existing->derivations.push_back(std::move(derivation));
            existing->access_operation_ids.push_back(access.operation_id);
        }
    }

    for (auto& candidate : inference.candidates) {
        std::ranges::sort(candidate.derivations, {}, &DerivationRecord::id);
        std::ranges::sort(candidate.access_operation_ids);
        candidate.access_operation_ids.erase(
            std::unique(candidate.access_operation_ids.begin(), candidate.access_operation_ids.end()),
            candidate.access_operation_ids.end());
    }
    std::ranges::sort(inference.candidates, {}, [](const auto& row) { return row.hypothesis.id; });
    return inference;
}

/// Re-derives one access recipe and its conclusion from the exact endpoint and graph payload.
/// @param array_record Typed candidate that must be reproduced by one endpoint-rooted address expression.
/// @param derivation Independent access recipe submitted for that candidate.
/// @param endpoint_hypothesis_id Exact endpoint named by the access context and proof premises.
/// @param endpoint Decoded endpoint whose callee input must occur as the unscaled address base.
/// @param callee_graph Exact retained graph used to regenerate the access shape and recipe.
/// @param scope Expected resource scope for the candidate and recipe.
/// @return Success only when the full immutable conclusion and deterministic recipe match.
Result<void> validate_abi_call_endpoint_array_field_derivation_against_graph(
    const HypothesisRecord& array_record, const DerivationRecord& derivation,
    const HypothesisId& endpoint_hypothesis_id, const AbiCallEndpointBindingHypothesisPayload& endpoint,
    const FunctionDataFlowGraphPayload& callee_graph, const ScopeRef& scope) {
    if (array_record.identity.scope != scope || derivation.scope != scope || derivation.conclusion != array_record.id)
        return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                           "An array-field proof has a different conclusion or resource scope"));
    if (const auto valid = validate_array_field_hypothesis_record(array_record); !valid)
        return std::unexpected(valid.error());
    const auto inference = derive_abi_call_endpoint_array_fields(endpoint_hypothesis_id, endpoint, callee_graph, scope,
                                                                 100'000U);
    if (!inference)
        return std::unexpected(inference.error());
    if (!inference->evidence_complete || inference->budget_exceeded)
        return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                           "Incomplete evidence cannot validate an array-field proof"));
    const auto candidate = std::ranges::find(inference->candidates, array_record.id,
                                             [](const auto& row) { return row.hypothesis.id; });
    if (candidate == inference->candidates.end() || candidate->hypothesis.identity != array_record.identity ||
        candidate->hypothesis.canonical_key != array_record.canonical_key)
        return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                           "An array-field conclusion differs from the exact endpoint graph"));
    const auto expected = std::ranges::find(candidate->derivations, derivation.id, &DerivationRecord::id);
    if (expected == candidate->derivations.end() || *expected != derivation)
        return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                           "An array-field recipe differs from its exact access-site proof"));
    return {};
}

/// Reconstructs a call-scoped array-field proposition from its exact endpoint and retained callee graph.
/// @param array_record Immutable candidate submitted by a publisher or replay reader.
/// @param endpoint_hypothesis_id Exact endpoint named by the candidate's reserved condition context.
/// @param endpoint Decoded ABI relation whose callee input roots the candidate address.
/// @param callee_graph Exact DFG retained by that endpoint.
/// @param scope Resource scope shared by the candidate and endpoint owners.
/// @return Success only if the complete deterministic inference reproduces the proposition identity.
Result<void> validate_abi_call_endpoint_array_field_hypothesis_against_graph(
    const HypothesisRecord& array_record, const HypothesisId& endpoint_hypothesis_id,
    const AbiCallEndpointBindingHypothesisPayload& endpoint, const FunctionDataFlowGraphPayload& callee_graph,
    const ScopeRef& scope) {
    if (array_record.identity.scope != scope || endpoint_hypothesis_id.empty())
        return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                           "An array-field proposition has a different scope or no endpoint identity"));
    if (const auto valid = validate_array_field_hypothesis_record(array_record); !valid)
        return std::unexpected(valid.error());
    const auto payload = decode_array_field_hypothesis_payload(array_record.identity.payload_key);
    if (!payload)
        return std::unexpected(payload.error());
    const ConditionContextRef expected_context{std::string{abi_call_endpoint_pointee_same_type_context_prefix} +
                                               endpoint_hypothesis_id.value()};
    if (payload->condition_context != expected_context)
        return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                           "An array-field proposition is outside its exact endpoint context"));

    const auto inference = derive_abi_call_endpoint_array_fields(endpoint_hypothesis_id, endpoint, callee_graph, scope,
                                                                 100'000U);
    if (!inference)
        return std::unexpected(inference.error());
    if (!inference->evidence_complete || inference->budget_exceeded)
        return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                           "Incomplete graph evidence cannot validate an array-field proposition"));
    const auto expected = std::ranges::find(inference->candidates, array_record.id,
                                            [](const auto& row) { return row.hypothesis.id; });
    if (expected == inference->candidates.end() || expected->hypothesis.identity != array_record.identity ||
        expected->hypothesis.canonical_key != array_record.canonical_key)
        return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                           "An array-field proposition differs from its exact endpoint graph"));
    return {};
}

/// Re-derives an entry-array conclusion and one operation-specific recipe before persistence or replay.
/// @param array_record Typed candidate that must match the exact entry ABI slot and address shape.
/// @param derivation Independent support recipe for one exact memory operation.
/// @param body_hypothesis_id Exact body owner named by the candidate context and recipe premises.
/// @param body Decoded body that owns the entry address and valid instruction ranges.
/// @param data_flow_hypothesis_id Exact DFG owner named by the candidate context and recipe premises.
/// @param control_flow_graph Exact CFG paired with the DFG for entry-block validation.
/// @param data_flow_graph Retained graph used to reproduce the address and operation evidence.
/// @param scope Expected resource scope shared by all owners and the conclusion.
/// @return Success only if immutable identity, exact owner premises, and recipe all rederive from the graph.
Result<void> validate_function_entry_array_field_derivation_against_graph(
    const HypothesisRecord& array_record, const DerivationRecord& derivation,
    const HypothesisId& body_hypothesis_id, const FunctionBodyHypothesisPayload& body,
    const HypothesisId& data_flow_hypothesis_id, const HighControlFlowGraphPayload& control_flow_graph,
    const FunctionDataFlowGraphPayload& data_flow_graph, const ScopeRef& scope) {
    if (array_record.identity.scope != scope || derivation.scope != scope || derivation.conclusion != array_record.id)
        return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                           "A function-entry array proof has a different conclusion or scope"));
    if (const auto valid = validate_array_field_hypothesis_record(array_record); !valid)
        return std::unexpected(valid.error());
    const auto inferred = derive_function_entry_array_fields(body_hypothesis_id, body, data_flow_hypothesis_id,
                                                             control_flow_graph, data_flow_graph, scope);
    if (!inferred)
        return std::unexpected(inferred.error());
    if (!inferred->evidence_complete || inferred->budget_exceeded)
        return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                           "Incomplete function-entry evidence cannot validate an array proof"));
    const auto candidate = std::ranges::find(inferred->candidates, array_record.id,
                                             [](const auto& row) { return row.hypothesis.id; });
    if (candidate == inferred->candidates.end() || candidate->hypothesis.identity != array_record.identity ||
        candidate->hypothesis.canonical_key != array_record.canonical_key)
        return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                           "A function-entry array conclusion differs from its exact graph"));
    const auto expected = std::ranges::find(candidate->derivations, derivation.id, &DerivationRecord::id);
    if (expected == candidate->derivations.end() || *expected != derivation)
        return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                           "A function-entry array recipe differs from its exact access-site proof"));
    return {};
}

/// Reconstructs a function-entry array proposition from the exact body, DFG, CFG, and ABI slot evidence.
/// @param array_record Immutable candidate submitted by the publisher or replay reader.
/// @param body_hypothesis_id Exact function body named by the candidate's reserved context.
/// @param body Decoded body whose ABI entry and ranges bound access observations.
/// @param data_flow_hypothesis_id Exact DFG named by the candidate's reserved context.
/// @param control_flow_graph Exact paired CFG used to identify the entry block.
/// @param data_flow_graph Exact retained graph that rederives the array candidate.
/// @param scope Resource scope shared by the candidate and graph owners.
/// @return Success only if the full candidate identity is present in complete inference from those owners.
Result<void> validate_function_entry_array_field_hypothesis_against_graph(
    const HypothesisRecord& array_record, const HypothesisId& body_hypothesis_id,
    const FunctionBodyHypothesisPayload& body, const HypothesisId& data_flow_hypothesis_id,
    const HighControlFlowGraphPayload& control_flow_graph, const FunctionDataFlowGraphPayload& data_flow_graph,
    const ScopeRef& scope) {
    if (array_record.identity.scope != scope || body_hypothesis_id.empty() || data_flow_hypothesis_id.empty())
        return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                           "A function-entry array has a different scope or missing owner identity"));
    if (const auto valid = validate_array_field_hypothesis_record(array_record); !valid)
        return std::unexpected(valid.error());
    const auto payload = decode_array_field_hypothesis_payload(array_record.identity.payload_key);
    if (!payload)
        return std::unexpected(payload.error());
    if (payload->condition_context != function_entry_array_field_context(body_hypothesis_id, data_flow_hypothesis_id))
        return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                           "A function-entry array is outside its exact body and DFG context"));

    const auto inferred = derive_function_entry_array_fields(body_hypothesis_id, body, data_flow_hypothesis_id,
                                                             control_flow_graph, data_flow_graph, scope);
    if (!inferred)
        return std::unexpected(inferred.error());
    if (!inferred->evidence_complete || inferred->budget_exceeded)
        return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                           "Incomplete function-entry graph evidence cannot validate an array"));
    const auto expected = std::ranges::find(inferred->candidates, array_record.id,
                                            [](const auto& row) { return row.hypothesis.id; });
    if (expected == inferred->candidates.end() || expected->hypothesis.identity != array_record.identity ||
        expected->hypothesis.canonical_key != array_record.canonical_key)
        return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                           "A function-entry array differs from its exact ABI access graph"));
    return {};
}

} // namespace recode::core
