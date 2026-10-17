// Module purpose: This module creates typed event drafts for instruction, basic-block, and code changes, preserving
// facts required to rebuild listing projections.
export module recode.core.events.code;

import std;
import recode.core.events.event;
import recode.core.digest;
import recode.core.identifiers;
import recode.core.instruction;
import recode.core.operand;
import recode.core.processor_context;

export namespace recode::core::events {

/// Encodes binary instruction data into the delimiter-safe hexadecimal event representation.
/// @param bytes Bytes to render as hexadecimal text.
[[nodiscard]] inline std::string encode_hex(const std::vector<std::uint8_t>& bytes) {
    std::string result;
    result.reserve(bytes.size() * 2U);
    constexpr std::array<char, 16> digits{'0', '1', '2', '3', '4', '5', '6', '7',
                                          '8', '9', 'a', 'b', 'c', 'd', 'e', 'f'};
    for (const auto byte : bytes) {
        result.push_back(digits[byte >> 4U]);
        result.push_back(digits[byte & 0x0fU]);
    }
    return result;
}

/// Encodes operand object facts required for deterministic Function ID hashing.
/// @param operands Decoded operands to encode with the instruction event.
[[nodiscard]] inline std::string encode_operands(const std::vector<InstructionOperand>& operands) {
    std::string result;
    for (std::size_t operand_index = 0; operand_index < operands.size(); ++operand_index) {
        if (operand_index != 0)
            result.push_back(';');
        const auto& operand = operands[operand_index];
        result += std::to_string(std::to_underlying(operand.kind));
        result.push_back(':');
        result += operand.scalar ? std::to_string(operand.scalar->value) : "_";
        result.push_back(':');
        for (std::size_t object_index = 0; object_index < operand.objects.size(); ++object_index) {
            if (object_index != 0)
                result.push_back(',');
            const auto& object = operand.objects[object_index];
            result += std::to_string(std::to_underlying(object.kind));
            result.push_back(':');
            result += std::to_string(object.value);
            result += object.whole_scalar ? ":1" : ":0";
            result += object.address_scalar ? ":1" : ":0";
            result += object.relocated ? ":1" : ":0";
        }
    }
    return result;
}

/// Encodes the compatibility listing facts retained in both legacy point events and chunk record extensions.
/// @param instruction Decoded instruction whose current query snapshot must remain byte-for-byte replayable.
/// @return Escaped key/value payload shared by the legacy event and version-one chunk snapshot extension.
[[nodiscard]] inline std::string listing_state_payload(const Instruction& instruction) {
    return encode_fields({{"id", instruction.key.entity.value()},
                          {"space", instruction.key.address.space.name()},
                          {"address", std::to_string(instruction.key.address.offset)},
                          {"length", std::to_string(instruction.length)},
                          {"mnemonic", instruction.mnemonic},
                          {"assembly", instruction.assembly},
                          {"bytes", encode_hex(instruction.bytes.values())},
                          {"instruction_mask", encode_hex(instruction.instruction_mask)},
                          {"operands", encode_operands(instruction.operands)},
                          {"flow_kind", std::to_string(std::to_underlying(instruction.flow.kind))},
                          {"flow_fallthrough", instruction.flow.has_fallthrough ? "1" : "0"},
                          {"flow_terminal", instruction.flow.terminal ? "1" : "0"},
                          {"flow_target", instruction.flow.target && instruction.flow.kind != FlowKind::return_op
                                               ? std::to_string(instruction.flow.target->offset)
                                               : ""},
                          {"pcode_count", std::to_string(instruction.pcode.operations.size())}});
}

/// Identifies the two supported scope publication contracts for durable instruction chunks.
enum class ListingChunkReplacementSemantics : std::uint8_t {
    replace_producer_scope, ///< Replace all current records previously claimed by this producer in the scope.
    add_candidate,           ///< Add this candidate while retaining other candidate claims in the scope.
};

/// Selects the durable operation applied by one sparse user-owned instruction overlay.
enum class InstructionOverrideOperation : std::uint8_t {
    /// Replace one candidate's complete decoded instruction while retaining its logical identity.
    replace,
    /// Hide one candidate from the current view without deleting its base publication or history.
    undefine,
    /// Add a stable user-authored candidate alongside existing analyzer or loader interpretations.
    alternative,
    /// Replace only the instruction mask while retaining decoded bytes and flow.
    set_mask,
    /// Add or replace named processor context values used by a later decode at this location.
    set_context,
    /// Revert one earlier override while keeping both events in durable history.
    revert,
    /// Restore one reverted override while keeping both events in durable history.
    restore
};

/// Carries one address-scoped edit or undo action without rewriting its immutable listing chunk.
struct InstructionOverride final {
    /// Stable identity for this override event's current-state row.
    std::string override_identity;
    /// Operation represented by this event.
    InstructionOverrideOperation operation{InstructionOverrideOperation::replace};
    /// Exact logical address modified by this overlay.
    Address address;
    /// Loaded module whose listing scope owns the base candidate.
    std::string module_identity;
    /// Producer that published the base candidate used for optimistic validation.
    std::string base_producer_identity;
    /// Candidate identity in the immutable publication that the edit is based on.
    std::string base_candidate_identity;
    /// Candidate identity produced or changed by the overlay; alternatives use a new stable identity.
    std::string candidate_identity;
    /// Immutable publication identity required for the edit to apply; empty disables this precondition.
    std::string base_publication_identity;
    /// Complete decoded snapshot for replacement or alternative operations.
    std::optional<Instruction> instruction;
    /// Replacement instruction mask for a mask-only operation.
    std::vector<std::uint8_t> instruction_mask;
    /// Named Sleigh context values layered at this address for later decoding.
    ProcessorContext processor_context;
    /// Earlier override toggled by a revert or restore operation.
    std::string target_override_identity;
};

/// Returns the stable event spelling for one sparse instruction override operation.
/// @param operation Typed operation encoded in a project override event.
/// @return Lowercase operation name retained in the event payload and SQLite overlay index.
[[nodiscard]] inline std::string_view instruction_override_operation_name(InstructionOverrideOperation operation) {
    switch (operation) {
        case InstructionOverrideOperation::replace:
            return "replace";
        case InstructionOverrideOperation::undefine:
            return "undefine";
        case InstructionOverrideOperation::alternative:
            return "alternative";
        case InstructionOverrideOperation::set_mask:
            return "set_mask";
        case InstructionOverrideOperation::set_context:
            return "set_context";
        case InstructionOverrideOperation::revert:
            return "revert";
        case InstructionOverrideOperation::restore:
            return "restore";
    }
    return "replace";
}

/// Creates an append-only event whose materialized effect is one sparse instruction overlay row.
/// @param project Project whose active listing view receives this edit.
/// @param override_value Address-scoped edit, candidate identity, and optional immutable publication precondition.
/// @param correlation Correlation identity shared with the interactive command.
/// @return Version-one event draft with deterministic retry identity and no binary bytes outside an instruction edit.
[[nodiscard]] inline EventDraft instruction_override_changed(const ProjectId& project,
                                                              const InstructionOverride& override_value,
                                                              const CorrelationId& correlation) {
    std::map<std::string, std::string> payload_fields{
        {"version", "1"},
        {"override_id", override_value.override_identity},
        {"operation", std::string{instruction_override_operation_name(override_value.operation)}},
        {"space", std::string{override_value.address.space.name()}},
        {"address", std::to_string(override_value.address.offset)},
        {"module_id", override_value.module_identity},
        {"base_producer_id", override_value.base_producer_identity},
        {"base_candidate_id", override_value.base_candidate_identity},
        {"candidate_id", override_value.candidate_identity},
        {"base_publication_id", override_value.base_publication_identity},
        {"instruction", override_value.instruction ? listing_state_payload(*override_value.instruction) : ""},
        {"instruction_mask", encode_hex(override_value.instruction_mask)},
        {"context_count", std::to_string(override_value.processor_context.values.size())},
        {"target_override_id", override_value.target_override_identity}};
    for (std::size_t index = 0U; index < override_value.processor_context.values.size(); ++index) {
        const auto& [name, value] = override_value.processor_context.values[index];
        payload_fields.emplace("context." + std::to_string(index) + ".name", name);
        payload_fields.emplace("context." + std::to_string(index) + ".value", std::to_string(value));
    }
    const auto payload = encode_fields(payload_fields);
    const auto target_identity = encode_fields({{"space", std::string{override_value.address.space.name()}},
                                                {"address", std::to_string(override_value.address.offset)},
                                                {"module", override_value.module_identity},
                                                {"base_candidate", override_value.base_candidate_identity}});
    const auto aggregate_id = "instruction-overlay-v1-" + sha256_digest_hex(target_identity);
    // Retry identity follows the stable edit ID so two identical edits can still own separate undoable events.
    const auto idempotency_key = "instruction-override-v1-" + sha256_digest_hex(override_value.override_identity);
    return EventDraft{project,
                      "instruction_overlay",
                      aggregate_id,
                      "InstructionOverrideChanged",
                      1U,
                      correlation,
                      std::nullopt,
                      "user",
                      idempotency_key,
                      payload};
}

/// Creates a deterministic bounded event that points at an already published instruction chunk object.
/// @param project Project whose listing scope is being materialized.
/// @param address_space Address-space identity used by the chunk and its aligned scope.
/// @param module_id Stable loaded-image or module identity.
/// @param scope_start Inclusive 256 KiB-aligned scope start.
/// @param scope_end_inclusive Inclusive end of the complete aligned scope.
/// @param candidate_identity Stable candidate/hypothesis identity represented by this publication.
/// @param producer_id Stable service identity that owns replacement semantics.
/// @param input_digest SHA-256 of the pinned original input bytes.
/// @param decoder_fingerprint Versioned identity of the decoder and adapter semantics.
/// @param object_id Content SHA-256 of the canonical chunk bytes.
/// @param object_namespace Versioned object-store namespace used to resolve the immutable chunk.
/// @param object_schema Positive schema version of the object namespace.
/// @param object_byte_length Exact canonical object length checked before loading.
/// @param entry_count Number of instruction candidate records in the chunk.
/// @param semantics Whether the event replaces the producer's scope or adds a candidate claim.
/// @param correlation Correlation identity shared with the project load or analysis operation.
/// @return Version-one event draft whose key is stable for identical semantic publication content.
[[nodiscard]] inline EventDraft listing_chunk_published(
    const ProjectId& project, std::string_view address_space, std::string_view module_id, std::uint64_t scope_start,
    std::uint64_t scope_end_inclusive, std::string_view candidate_identity, std::string_view producer_id,
    std::string_view input_digest, std::string_view decoder_fingerprint, std::string_view object_id,
    std::string_view object_namespace, std::uint32_t object_schema, std::uint64_t object_byte_length,
    std::uint32_t entry_count, ListingChunkReplacementSemantics semantics, const CorrelationId& correlation) {
    const auto semantics_name = semantics == ListingChunkReplacementSemantics::replace_producer_scope
                                    ? std::string_view{"replace_producer_scope"}
                                    : std::string_view{"add_candidate"};
    const auto scope_identity = encode_fields({{"space", std::string{address_space}},
                                               {"module", std::string{module_id}},
                                               {"scope_start", std::to_string(scope_start)},
                                               {"producer", std::string{producer_id}},
                                               {"candidate", std::string{candidate_identity}}});
    const auto publication_identity = sha256_digest_hex(encode_fields({
        {"scope_identity", scope_identity}, {"scope_end", std::to_string(scope_end_inclusive)},
        {"input_digest", std::string{input_digest}}, {"decoder_fingerprint", std::string{decoder_fingerprint}},
        {"object_id", std::string{object_id}}, {"object_namespace", std::string{object_namespace}},
        {"object_schema", std::to_string(object_schema)}, {"object_byte_length", std::to_string(object_byte_length)},
        {"entry_count", std::to_string(entry_count)}, {"semantics", std::string{semantics_name}}}));
    const auto aggregate_id = "listing-scope-v1-" + sha256_digest_hex(scope_identity);
    auto payload = encode_fields({{"version", "1"},
                                  {"space", std::string{address_space}},
                                  {"module_id", std::string{module_id}},
                                  {"scope_start", std::to_string(scope_start)},
                                  {"scope_end", std::to_string(scope_end_inclusive)},
                                  {"candidate_id", std::string{candidate_identity}},
                                  {"producer_id", std::string{producer_id}},
                                  {"input_digest", std::string{input_digest}},
                                  {"decoder_fingerprint", std::string{decoder_fingerprint}},
                                  {"object_id", std::string{object_id}},
                                  {"object_namespace", std::string{object_namespace}},
                                  {"object_schema", std::to_string(object_schema)},
                                  {"object_byte_length", std::to_string(object_byte_length)},
                                  {"entry_count", std::to_string(entry_count)},
                                  {"replacement_semantics", std::string{semantics_name}},
                                  {"publication_id", publication_identity}});
    return EventDraft{project, "listing_scope", aggregate_id, "ListingChunkPublished", 1U, correlation, std::nullopt,
                      std::string{producer_id}, "listing-chunk-published-v1-" + publication_identity,
                      std::move(payload)};
}

/// Creates an idempotent producer-scope invalidation for scopes omitted by a successful rerun.
/// @param project Project whose current listing view is being invalidated.
/// @param address_space Address-space identity containing the invalidated scope.
/// @param module_id Stable loaded-image or module identity.
/// @param scope_start Inclusive 256 KiB-aligned scope start.
/// @param scope_end_inclusive Inclusive end of the complete aligned scope.
/// @param candidate_identity Stable candidate identity previously owned in the scope.
/// @param producer_id Stable producer identity whose former claim is being removed.
/// @param input_digest SHA-256 of the input revision for which the invalidation is authoritative.
/// @param decoder_fingerprint Versioned decoder/adapter identity for the rerun.
/// @param correlation Correlation identity shared with the project load or analysis operation.
/// @return Version-one unpublication event draft with deterministic retry identity.
[[nodiscard]] inline EventDraft listing_chunk_unpublished(
    const ProjectId& project, std::string_view address_space, std::string_view module_id, std::uint64_t scope_start,
    std::uint64_t scope_end_inclusive, std::string_view candidate_identity, std::string_view producer_id,
    std::string_view input_digest, std::string_view decoder_fingerprint, const CorrelationId& correlation) {
    const auto scope_identity = encode_fields({{"space", std::string{address_space}},
                                               {"module", std::string{module_id}},
                                               {"scope_start", std::to_string(scope_start)},
                                               {"producer", std::string{producer_id}},
                                               {"candidate", std::string{candidate_identity}}});
    const auto invalidation_identity = sha256_digest_hex(encode_fields({
        {"scope_identity", scope_identity}, {"scope_end", std::to_string(scope_end_inclusive)},
        {"input_digest", std::string{input_digest}}, {"decoder_fingerprint", std::string{decoder_fingerprint}}}));
    const auto aggregate_id = "listing-scope-v1-" + sha256_digest_hex(scope_identity);
    auto payload = encode_fields({{"version", "1"},
                                  {"space", std::string{address_space}},
                                  {"module_id", std::string{module_id}},
                                  {"scope_start", std::to_string(scope_start)},
                                  {"scope_end", std::to_string(scope_end_inclusive)},
                                  {"candidate_id", std::string{candidate_identity}},
                                  {"producer_id", std::string{producer_id}},
                                  {"input_digest", std::string{input_digest}},
                                  {"decoder_fingerprint", std::string{decoder_fingerprint}},
                                  {"replacement_semantics", "replace_producer_scope"},
                                  {"publication_id", invalidation_identity}});
    return EventDraft{project, "listing_scope", aggregate_id, "ListingChunkUnpublished", 1U, correlation,
                      std::nullopt, std::string{producer_id}, "listing-chunk-unpublished-v1-" + invalidation_identity,
                      std::move(payload)};
}

/// Creates a compact instruction snapshot event suitable for replay and content-aware retries.
/// @param project Project identity that scopes this operation.
/// @param instruction Decoded instruction to encode, inspect, or add to the function snapshot.
/// @param correlation Correlation identity used to associate this request with its result.
/// @return Durable event whose idempotency key deduplicates identical snapshots while allowing later instruction
/// content to replace an older projection value.
/// @throws std::runtime_error If OpenSSL cannot compute the SHA-256 snapshot fingerprint.
[[nodiscard]] inline EventDraft listing_state_changed(const ProjectId& project, const Instruction& instruction,
                                                      const CorrelationId& correlation) {
    const auto source_service = instruction.provenance.empty() ? std::string{"sleigh"} : instruction.provenance;
    auto payload = listing_state_payload(instruction);
    // A loader and later analyzer can publish different snapshots for one address; bind retries to both producer and
    // content so identical retries deduplicate while a later state update replaces the earlier projection value.
    const auto snapshot_identity = encode_fields({{"source_service", source_service}, {"payload", payload}});
    const auto idempotency_key = "instruction-" + instruction.key.entity.value() + "-snapshot-sha256-v1-" +
                                 sha256_digest_hex(snapshot_identity);
    return EventDraft{
        project,
        "instruction",
        instruction.key.entity.value(),
        "ListingStateChanged",
        1,
        correlation,
        std::nullopt,
        source_service,
        idempotency_key,
        std::move(payload)};
}

} // namespace recode::core::events
