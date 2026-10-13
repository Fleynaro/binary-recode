// Module purpose: This module defines portable call-target interpretations that join one exact caller graph to one
// exact callee body candidate. It accepts byte-matched direct constants, explicit no-prototype function-spec tokens,
// and bounded High-Pcode constants for indirect calls; unresolved targets remain open instead of acquiring speculative
// function identities.
module;

#include <nlohmann/json.hpp>

export module recode.core.call_target;

import std;
import recode.core.address;
import recode.core.diagnostics;
import recode.core.function_candidates;
import recode.core.hypothesis;
import recode.core.identifiers;
import recode.core.pcode_opcode;
import recode.core.storage_location;

export namespace recode::core {

/// Stable immutable proposition kind for a callsite's exact target-body interpretation.
inline constexpr std::string_view call_target_hypothesis_kind{"CallTargetHypothesis.v1"};
/// Identifies the conservative rule that resolves only corroborated full-width direct-call constants.
inline constexpr std::string_view direct_call_target_rule_version{"direct-constant-call-target.v1"};
/// Identifies a native High CALL whose fspec operand is paired with an exact raw target after an explicit prototype
/// miss.
inline constexpr std::string_view direct_call_target_native_fspec_rule_version{"direct-native-fspec-call-target.v1"};
/// Identifies one indirect target whose retained High SSA expression resolves to a complete code-address constant.
inline constexpr std::string_view indirect_call_target_constant_rule_version{"indirect-high-constant-call-target.v1"};
/// Reports whether one persisted target relation uses a currently supported direct-call evidence rule.
[[nodiscard]] inline constexpr bool is_supported_direct_call_target_rule_version(std::string_view rule) noexcept {
    return rule == direct_call_target_rule_version || rule == direct_call_target_native_fspec_rule_version;
}
/// Reports whether one persisted target relation uses any currently supported direct or resolved-indirect rule.
[[nodiscard]] inline constexpr bool is_supported_call_target_rule_version(std::string_view rule) noexcept {
    return is_supported_direct_call_target_rule_version(rule) || rule == indirect_call_target_constant_rule_version;
}
/// Maximum canonical JSON payload size accepted for one call-target interpretation.
inline constexpr std::size_t call_target_payload_max_bytes{64U * 1024U};

/// Distinguishes native direct targets from computed targets in a durable call-target claim.
enum class CallTargetKind : std::uint8_t {
    /// Raw and High call opcodes are direct CALL operations with an exact target interpretation.
    direct,
    /// Raw and High call opcodes are CALLIND operations whose High SSA target is exactly resolved by a supported rule.
    indirect
};

/// Stores one candidate relation between an exact caller callsite and an exact target body interpretation.
struct CallTargetHypothesisPayload final {
    /// Function-body candidate whose High P-Code contains the callsite.
    HypothesisId caller_body_id;
    /// Durable DFG that owns the call operation, target value, and raw-to-High match.
    HypothesisId caller_data_flow_id;
    /// Machine instruction address at which the raw and High call observations agree.
    Address call_site;
    /// Index of the raw call operation in the caller DFG's canonical raw-P-Code vector.
    std::uint32_t raw_call_observation_index{};
    /// Graph-local identity of the matched High CALL or CALLIND operation.
    std::uint64_t high_operation_id{};
    /// Graph-local identity of target operand zero in that High operation.
    std::uint32_t high_target_value_id{};
    /// Native raw/High call form whose exact target evidence is retained below.
    CallTargetKind call_kind{CallTargetKind::direct};
    /// Code address decoded from the exact full-width raw and High constant target operands.
    Address target_entry;
    /// Function-body candidate that interprets `target_entry`; competing IDs remain separate propositions.
    HypothesisId target_body_id;
    /// Exact byte storage corroborating raw target, High target value, and decoded entry offset.
    std::vector<StorageLocation> matched_target_storage_pieces;
    /// Versioned derivation rule whose bounded evidence established this relation.
    std::string rule_version;

    /// Compares the exact callsite, target interpretation, candidate owners, and supporting storage evidence.
    friend bool operator==(const CallTargetHypothesisPayload&, const CallTargetHypothesisPayload&) = default;
};

/// Creates a stable subject shared by candidate target interpretations of one exact call operation.
/// @param caller_body_id Exact caller body candidate that owns the callsite.
/// @param call_site Machine instruction address of the raw and High call observations.
/// @param raw_call_observation_index Canonical raw-P-Code row used as call evidence.
/// @param high_operation_id Exact High call operation identity within the caller DFG.
/// @param high_target_value_id Exact High target operand-zero value identity.
/// @return Length-framed subject anchor that does not contain the selected callee candidate.
[[nodiscard]] inline SubjectRef call_target_subject(const HypothesisId& caller_body_id, const Address& call_site,
                                                    std::uint32_t raw_call_observation_index,
                                                    std::uint64_t high_operation_id,
                                                    std::uint32_t high_target_value_id) {
    const auto space = call_site.space.name();
    const auto caller = caller_body_id.value();
    return SubjectRef{"call-target.v1:" + std::to_string(caller.size()) + ":" + caller + ":" +
                      std::to_string(space.size()) + ":" + space + ":" + std::to_string(call_site.offset) + ":" +
                      std::to_string(raw_call_observation_index) + ":" + std::to_string(high_operation_id) + ":" +
                      std::to_string(high_target_value_id)};
}

/// Returns the exact canonical owner set required by a call-target proposition.
/// @param payload Decoded relation whose caller graph and target body must remain applicable.
/// @return Sorted unique caller-body, caller-DFG, and target-body references.
[[nodiscard]] inline std::vector<HypothesisId>
call_target_required_references(const CallTargetHypothesisPayload& payload) {
    std::vector<HypothesisId> references{payload.caller_body_id, payload.caller_data_flow_id, payload.target_body_id};
    std::ranges::sort(references);
    references.erase(std::unique(references.begin(), references.end()), references.end());
    return references;
}

/// Encodes one call-target payload in canonical bounded JSON form.
/// @param payload Direct or resolved-indirect target relation whose fields define the durable meaning.
/// @return Canonical JSON bytes or a diagnostic for unsupported or incomplete fields.
[[nodiscard]] Result<std::string> encode_call_target_hypothesis_payload(const CallTargetHypothesisPayload& payload) {
    const bool constant_target_rule = payload.rule_version == direct_call_target_rule_version;
    const bool native_fspec_target_rule = payload.rule_version == direct_call_target_native_fspec_rule_version;
    const bool indirect_constant_rule = payload.rule_version == indirect_call_target_constant_rule_version;
    if (!is_supported_call_target_rule_version(payload.rule_version) ||
        payload.call_kind != (indirect_constant_rule ? CallTargetKind::indirect : CallTargetKind::direct) ||
        payload.caller_body_id.empty() || payload.caller_data_flow_id.empty() || payload.target_body_id.empty() ||
        payload.call_site.space.name().empty() || payload.target_entry.space.name().empty() ||
        payload.call_site.space != payload.target_entry.space ||
        (payload.call_kind == CallTargetKind::direct && payload.matched_target_storage_pieces.size() != 1U) ||
        (payload.call_kind == CallTargetKind::indirect && payload.matched_target_storage_pieces.size() > 1U))
        return std::unexpected(Error::make(
            DiagnosticCode::invalid_argument,
            "A call-target payload requires a supported call form and bounded exact evidence"));

    for (const auto& storage : payload.matched_target_storage_pieces)
        if (storage.space.name().empty() || storage.size == 0U ||
            storage.size > std::numeric_limits<std::uint64_t>::max() - storage.offset)
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "A call-target payload contains an invalid storage interval"));
    if (constant_target_rule &&
        (payload.matched_target_storage_pieces.front().space.name() != "const" ||
         payload.matched_target_storage_pieces.front().offset != payload.target_entry.offset))
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "A direct constant target must retain its exact constant bytes"));
    if (native_fspec_target_rule &&
        (payload.matched_target_storage_pieces.front().space != payload.call_site.space ||
         payload.matched_target_storage_pieces.front().offset != payload.target_entry.offset))
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "A direct fspec target must retain its exact raw target bytes"));
    nlohmann::json value{
        {"schema", call_target_hypothesis_kind},
        {"ruleVersion", payload.rule_version},
        {"callKind", payload.call_kind == CallTargetKind::direct ? "direct" : "indirect"},
        {"callerBodyId", payload.caller_body_id.value()},
        {"callerDataFlowId", payload.caller_data_flow_id.value()},
        {"callSite", {{"space", payload.call_site.space.name()}, {"offset", payload.call_site.offset}}},
        {"rawCallObservationIndex", payload.raw_call_observation_index},
        {"highOperationId", payload.high_operation_id},
        {"highTargetValueId", payload.high_target_value_id},
        {"targetEntry", {{"space", payload.target_entry.space.name()}, {"offset", payload.target_entry.offset}}},
        {"targetBodyId", payload.target_body_id.value()},
        {"matchedTargetStoragePieces", nlohmann::json::array()}};
    for (const auto& storage : payload.matched_target_storage_pieces)
        value["matchedTargetStoragePieces"].push_back(
            {{"space", storage.space.name()}, {"offset", storage.offset}, {"size", storage.size}});
    const auto encoded = value.dump();
    if (encoded.size() > call_target_payload_max_bytes)
        return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                           "A call-target payload exceeds the canonical size limit"));
    return encoded;
}

/// Decodes and canonicalizes one immutable call-target payload.
/// @param encoded JSON bytes stored under a CallTargetHypothesis.v1 record.
/// @return Validated payload, or an event-corruption diagnostic for malformed or noncanonical JSON.
[[nodiscard]] Result<CallTargetHypothesisPayload> decode_call_target_hypothesis_payload(std::string_view encoded) {
    if (encoded.empty() || encoded.size() > call_target_payload_max_bytes)
        return std::unexpected(
            Error::make(DiagnosticCode::event_corrupt, "A call-target payload is empty or exceeds its size limit"));
    try {
        const auto value = nlohmann::json::parse(encoded);
        if (!value.is_object() || value.at("schema").get<std::string>() != call_target_hypothesis_kind ||
            !is_supported_call_target_rule_version(value.at("ruleVersion").get<std::string>()) ||
            !value.at("matchedTargetStoragePieces").is_array() ||
            value.at("matchedTargetStoragePieces").size() > 1U)
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "A call-target payload has an unsupported schema or target form"));
        const auto call_kind_text = value.at("callKind").get<std::string>();
        if (call_kind_text != "direct" && call_kind_text != "indirect")
            return std::unexpected(
                Error::make(DiagnosticCode::event_corrupt, "A call-target payload has an unknown call form"));

        // Keep persisted offsets numeric and space-qualified so the codec cannot erase address-space identity.
        const auto read_address = [](const nlohmann::json& item) {
            return Address{AddressSpaceId{item.at("space").get<std::string>()}, item.at("offset").get<std::uint64_t>()};
        };
        std::vector<StorageLocation> storage_pieces;
        storage_pieces.reserve(value.at("matchedTargetStoragePieces").size());
        for (const auto& storage_json : value.at("matchedTargetStoragePieces"))
            storage_pieces.push_back(StorageLocation{storage_json.at("space").get<std::string>(),
                                                      storage_json.at("offset").get<std::uint64_t>(),
                                                      storage_json.at("size").get<std::uint32_t>()});
        CallTargetHypothesisPayload result{HypothesisId{value.at("callerBodyId").get<std::string>()},
                                           HypothesisId{value.at("callerDataFlowId").get<std::string>()},
                                           read_address(value.at("callSite")),
                                           value.at("rawCallObservationIndex").get<std::uint32_t>(),
                                           value.at("highOperationId").get<std::uint64_t>(),
                                           value.at("highTargetValueId").get<std::uint32_t>(),
                                           call_kind_text == "direct" ? CallTargetKind::direct : CallTargetKind::indirect,
                                           read_address(value.at("targetEntry")),
                                           HypothesisId{value.at("targetBodyId").get<std::string>()},
                                           std::move(storage_pieces),
                                           value.at("ruleVersion").get<std::string>()};
        const auto canonical = encode_call_target_hypothesis_payload(result);
        if (!canonical || *canonical != encoded)
            return std::unexpected(
                Error::make(DiagnosticCode::event_corrupt, "A call-target payload is not canonical JSON"));
        return result;
    } catch (const std::exception&) {
        return std::unexpected(
            Error::make(DiagnosticCode::event_corrupt, "A call-target payload is not valid typed JSON"));
    }
}

/// Creates the immutable registry record and canonical identity for one target-body alternative.
/// @param payload Fully populated direct or resolved-indirect target interpretation and body candidate.
/// @param scope Applicability scope shared by the caller graph and target body evidence.
/// @return Typed hypothesis record or an error when the payload is incomplete or too large.
[[nodiscard]] Result<HypothesisRecord> create_call_target_hypothesis_record(const CallTargetHypothesisPayload& payload,
                                                                            ScopeRef scope) {
    const auto encoded = encode_call_target_hypothesis_payload(payload);
    if (!encoded)
        return std::unexpected(encoded.error());
    return HypothesisRecord::create(HypothesisIdentity{
        std::string{call_target_hypothesis_kind},
        call_target_subject(payload.caller_body_id, payload.call_site, payload.raw_call_observation_index,
                            payload.high_operation_id, payload.high_target_value_id),
        *encoded, std::move(scope), call_target_required_references(payload)});
}

} // namespace recode::core
