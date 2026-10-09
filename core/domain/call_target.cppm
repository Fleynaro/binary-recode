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
import recode.core.high_pcode_graph;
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

/// Derives a code address from a byte-matched target or an explicit no-prototype native function-spec link.
/// @param graph Validated DFG carrying raw calls, High operations, values, and target-use candidates.
/// @param candidate Raw-to-High target-use association selected from that graph.
/// @return Exact target entry for supported direct evidence, empty for indirect/unknown forms, or an error when the row
/// is not uniquely owned by the graph or its referenced records disagree.
[[nodiscard]] Result<std::optional<Address>> direct_call_target_entry(const FunctionDataFlowGraphPayload& graph,
                                                                      const AbiHighCallTargetCandidate& candidate) {
    const bool supported_graph_rule =
        graph.abi_high_call_target_binding_rule_version == abi_high_call_target_candidate_rule_version ||
        graph.abi_high_call_target_binding_rule_version == abi_high_call_target_candidate_legacy_rule_version;
    if (graph.abi_high_call_target_binding_budget_exceeded || !supported_graph_rule ||
        std::ranges::count(graph.abi_high_call_target_candidates, candidate) != 1) {
        return std::unexpected(Error::make(
            DiagnosticCode::resource_mismatch,
            "A call-target interpretation must use one unique row from a complete versioned DFG target overlay"));
    }
    if (candidate.raw_call_observation_index >= graph.raw_low_pcode.size())
        return std::unexpected(
            Error::make(DiagnosticCode::resource_mismatch, "A call-target row references a missing raw call"));
    const auto& raw = graph.raw_low_pcode[candidate.raw_call_observation_index];
    if (raw.operation.opcode != PcodeOpcode::call)
        return std::optional<Address>{};
    const auto operation = std::ranges::find(graph.operations, candidate.high_operation_id, &HighPcodeOperation::id);
    const auto value = std::ranges::find(graph.values, candidate.high_target_value_id, &HighPcodeValue::id);
    if (operation == graph.operations.end() || value == graph.values.end() || raw.operation.inputs.empty() ||
        (operation->opcode != "CALL" && operation->opcode != "call") || operation->input_values.empty() ||
        operation->input_values.front() != candidate.high_target_value_id ||
        operation->address_space != raw.instruction_address.space.name() ||
        operation->address != raw.instruction_address.offset)
        return std::unexpected(
            Error::make(DiagnosticCode::resource_mismatch,
                        "A direct call-target row disagrees with its raw call, High operation, or target operand"));

    const auto& raw_target = raw.operation.inputs.front();
    const Address raw_target_entry{raw_target.space, raw_target.offset};
    const bool provider_explicitly_missed_prototype =
        std::ranges::any_of(graph.prototype_assumptions, [&](const auto& query) {
            return query.function_address == raw_target_entry && !query.prototype;
        });
    if (candidate.evidence_kind == AbiHighCallTargetEvidenceKind::native_function_spec) {
        if (graph.abi_high_call_target_binding_rule_version != abi_high_call_target_candidate_rule_version ||
            (operation->opcode != "CALL" && operation->opcode != "call") ||
            raw_target.space != raw.instruction_address.space || value->address_space != "fspec" ||
            value->defining_operation || raw_target.size == 0U || raw_target.size != value->width_bytes ||
            !candidate.matched_storage_pieces.empty() || !provider_explicitly_missed_prototype)
            return std::optional<Address>{};
        return std::optional<Address>{Address{raw_target.space, raw_target.offset}};
    }
    if (candidate.evidence_kind != AbiHighCallTargetEvidenceKind::storage_overlap)
        return std::optional<Address>{};
    if (raw_target.space.name() != "const" || value->address_space != "const" || value->defining_operation ||
        raw_target.size == 0U || value->width_bytes != raw_target.size || value->offset != raw_target.offset ||
        candidate.matched_storage_pieces != std::vector<StorageLocation>{raw_target})
        return std::optional<Address>{};

    // The constant address space stores an offset, while the instruction's own space supplies code-address identity.
    return std::optional<Address>{Address{raw.instruction_address.space, raw_target.offset}};
}

/// Resolves one direct target or a bounded, exact constant expression for an indirect call target.
/// @param graph Validated DFG carrying raw calls, exact High operations, constant-expression summaries, and target rows.
/// @param candidate Unique raw-to-High candidate row whose target operand is being interpreted.
/// @return Exact code entry for a supported target, or empty when the indirect value remains dynamic or ambiguous.
/// @errors Returns a resource-mismatch diagnostic when the row, call form, SSA value, or retained constant conflicts.
/// @pre The complete DFG overlay has passed `validate_function_data_flow_graph_payload`, which rederives all constant
/// summaries together so this per-call resolver does not repeat graph-wide work.
[[nodiscard]] Result<std::optional<Address>> resolved_call_target_entry(
    const FunctionDataFlowGraphPayload& graph, const AbiHighCallTargetCandidate& candidate) {
    if (!is_supported_abi_high_call_target_rule_version(graph.abi_high_call_target_binding_rule_version) ||
        graph.abi_high_call_target_binding_budget_exceeded ||
        std::ranges::count(graph.abi_high_call_target_candidates, candidate) != 1)
        return std::unexpected(Error::make(
            DiagnosticCode::resource_mismatch,
            "A call target must use one unique row from a complete versioned DFG target overlay"));
    if (candidate.raw_call_observation_index >= graph.raw_low_pcode.size())
        return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                           "A call-target row references a missing raw call"));
    const auto& raw = graph.raw_low_pcode[candidate.raw_call_observation_index];
    if (raw.operation.opcode == PcodeOpcode::call)
        return direct_call_target_entry(graph, candidate);
    if (raw.operation.opcode != PcodeOpcode::call_ind || raw.operation.inputs.empty())
        return std::optional<Address>{};

    const auto operation = std::ranges::find(graph.operations, candidate.high_operation_id, &HighPcodeOperation::id);
    const auto value = std::ranges::find(graph.values, candidate.high_target_value_id, &HighPcodeValue::id);
    if (operation == graph.operations.end() || value == graph.values.end() || operation->input_values.empty() ||
        (operation->opcode != "CALLIND" && operation->opcode != "callind") ||
        operation->opcode_value != std::to_underlying(PcodeOpcode::call_ind) ||
        operation->input_values.front() != candidate.high_target_value_id ||
        operation->address_space != raw.instruction_address.space.name() ||
        operation->address != raw.instruction_address.offset)
        return std::unexpected(Error::make(
            DiagnosticCode::resource_mismatch,
            "An indirect call-target row disagrees with its raw CALLIND or High target operand"));

    const auto& raw_target = raw.operation.inputs.front();
    if ((raw_target.size != 4U && raw_target.size != 8U) || value->width_bytes != raw_target.size)
        return std::optional<Address>{};
    if (candidate.evidence_kind == AbiHighCallTargetEvidenceKind::storage_overlap) {
        if (value->address_space != raw_target.space.name() || candidate.matched_storage_pieces.size() != 1U ||
            candidate.matched_storage_pieces.front().space != raw_target.space ||
            candidate.matched_storage_pieces.front().offset != raw_target.offset ||
            candidate.matched_storage_pieces.front().size != raw_target.size)
            return std::unexpected(Error::make(
                DiagnosticCode::resource_mismatch,
                "An indirect call's storage-supported target does not cover its exact raw target bytes"));
    } else if (candidate.evidence_kind == AbiHighCallTargetEvidenceKind::high_constant_value) {
        const auto raw_call_count = std::ranges::count_if(graph.raw_low_pcode, [&](const auto& row) {
            return row.instruction_address == raw.instruction_address && row.operation.opcode == PcodeOpcode::call_ind;
        });
        const auto high_call_count = std::ranges::count_if(graph.operations, [&](const auto& row) {
            return row.address_space == raw.instruction_address.space.name() &&
                   row.address == raw.instruction_address.offset &&
                   (row.opcode == "CALLIND" || row.opcode == "callind");
        });
        if (!candidate.matched_storage_pieces.empty() || raw_call_count != 1U || high_call_count != 1U)
            return std::unexpected(Error::make(
                DiagnosticCode::resource_mismatch,
                "A storage-independent indirect target requires one raw and one High CALLIND at the same site"));
    } else {
        return std::optional<Address>{};
    }
    if (!candidate.resolved_constant_value)
        return std::optional<Address>{};
    // Graph encoding/decoding validates all retained constant summaries in one bounded batch; reuse that exact row
    // here so resolving many callsites does not rescan and reindex the complete caller DFG once per call.
    return std::optional<Address>{Address{raw.instruction_address.space, *candidate.resolved_constant_value}};
}

/// Revalidates a call-target proposition against its exact caller body and DFG evidence.
/// @param payload Persisted target relation being checked before registry insertion or replay acceptance.
/// @param caller_body_id Stable ID of the registered caller body owner.
/// @param caller_body Decoded immutable body claim that bounds the callsite and code address space.
/// @param graph Decoded immutable DFG named by `payload.caller_data_flow_id`.
/// @return Success only when the callsite, target operand, supported target evidence, and graph-owned match agree.
[[nodiscard]] Result<void> validate_call_target_hypothesis_against_graph(
    const CallTargetHypothesisPayload& payload, const HypothesisId& caller_body_id,
    const FunctionBodyHypothesisPayload& caller_body, const FunctionDataFlowGraphPayload& graph) {
    const bool constant_target_rule = payload.rule_version == direct_call_target_rule_version;
    const bool native_fspec_target_rule = payload.rule_version == direct_call_target_native_fspec_rule_version;
    const bool indirect_constant_rule = payload.rule_version == indirect_call_target_constant_rule_version;
    const auto expected_call_kind = indirect_constant_rule ? CallTargetKind::indirect : CallTargetKind::direct;
    if (!is_supported_call_target_rule_version(payload.rule_version) || payload.call_kind != expected_call_kind ||
        payload.caller_body_id != caller_body_id || payload.caller_data_flow_id.empty() ||
        payload.target_body_id.empty() || payload.call_site.space != caller_body.entry.space ||
        payload.target_entry.space != payload.call_site.space ||
        !std::ranges::any_of(caller_body.body_ranges, [&](const auto& range) {
            return range.start <= payload.call_site.offset && payload.call_site.offset < range.end_exclusive;
        }))
        return std::unexpected(Error::make(
            DiagnosticCode::resource_mismatch,
            "A call-target proposition must name a callsite inside its exact caller body's code space"));
    if (payload.raw_call_observation_index >= graph.raw_low_pcode.size())
        return std::unexpected(
            Error::make(DiagnosticCode::resource_mismatch, "A call-target proposition references a missing raw call"));

    const auto candidate = std::ranges::find_if(graph.abi_high_call_target_candidates, [&](const auto& row) {
        return row.raw_call_observation_index == payload.raw_call_observation_index &&
               row.high_operation_id == payload.high_operation_id &&
               row.high_target_value_id == payload.high_target_value_id;
    });
    if (candidate == graph.abi_high_call_target_candidates.end())
        return std::unexpected(
            Error::make(DiagnosticCode::resource_mismatch,
                        "A call-target proposition does not identify a retained raw-to-High DFG candidate row"));
    const auto& raw = graph.raw_low_pcode[payload.raw_call_observation_index];
    const auto expected_raw_opcode = expected_call_kind == CallTargetKind::direct ? PcodeOpcode::call
                                                                                   : PcodeOpcode::call_ind;
    if (raw.instruction_address != payload.call_site || raw.operation.opcode != expected_raw_opcode)
        return std::unexpected(Error::make(
            DiagnosticCode::resource_mismatch,
            "A call-target proposition does not match its exact raw callsite and direct/indirect form"));

    const auto target_entry = resolved_call_target_entry(graph, *candidate);
    if (!target_entry)
        return std::unexpected(target_entry.error());
    std::vector<StorageLocation> expected_storage = candidate->matched_storage_pieces;
    if (candidate->evidence_kind == AbiHighCallTargetEvidenceKind::native_function_spec)
        expected_storage = {raw.operation.inputs.front()};
    const bool evidence_kind_matches =
        (constant_target_rule && candidate->evidence_kind == AbiHighCallTargetEvidenceKind::storage_overlap) ||
        (native_fspec_target_rule && candidate->evidence_kind == AbiHighCallTargetEvidenceKind::native_function_spec) ||
        (indirect_constant_rule &&
         (candidate->evidence_kind == AbiHighCallTargetEvidenceKind::storage_overlap ||
          candidate->evidence_kind == AbiHighCallTargetEvidenceKind::high_constant_value));
    const bool storage_count_matches =
        expected_call_kind == CallTargetKind::direct ? expected_storage.size() == 1U
        : candidate->evidence_kind == AbiHighCallTargetEvidenceKind::high_constant_value
            ? expected_storage.empty()
            : expected_storage.size() == 1U;
    if (!*target_entry || **target_entry != payload.target_entry ||
        !evidence_kind_matches || payload.matched_target_storage_pieces != expected_storage ||
        !storage_count_matches)
        return std::unexpected(Error::make(
            DiagnosticCode::resource_mismatch,
            "A call-target proposition disagrees with its exact target evidence or High target form"));
    return {};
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
