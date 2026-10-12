// Module purpose: This module creates typed, replayable events for function snapshots, metadata-only updates,
// signatures, and control-flow graph changes. Keeping both body-bearing and metadata-only schemas in core lets durable
// history rebuild legacy compatibility facts without allowing post-cut metadata writers to replace hypothesis-owned
// bodies.
export module recode.core.events.function;

import std;
import recode.core.address_range;
import recode.core.events.event;
import recode.core.function;
import recode.core.hypothesis;
import recode.core.identifiers;

export namespace recode::core::events {

/// Computes a process-stable fingerprint for the instruction ownership and topology of one function snapshot.
/// @param function Function snapshot whose basic-block graph participates in event idempotency.
/// @return Decimal FNV-1a fingerprint, stable across process launches and standard-library implementations.
[[nodiscard]] inline std::string function_cfg_fingerprint(const FunctionSnapshot& function) {
    std::uint64_t hash = 14695981039346656037ULL;
    const auto mix_byte = [&hash](std::uint8_t byte) {
        hash ^= byte;
        hash *= 1099511628211ULL;
    };
    const auto mix_integer = [&mix_byte](std::uint64_t value) {
        for (unsigned shift = 0; shift < 64U; shift += 8U)
            mix_byte(static_cast<std::uint8_t>(value >> shift));
    };
    const auto mix_text = [&mix_byte, &mix_integer](std::string_view value) {
        mix_integer(static_cast<std::uint64_t>(value.size()));
        for (const unsigned char byte : value)
            mix_byte(byte);
    };

    mix_integer(static_cast<std::uint64_t>(function.instruction_starts.size()));
    for (const auto start : function.instruction_starts)
        mix_integer(start);
    mix_integer(static_cast<std::uint64_t>(function.blocks.size()));
    for (const auto& block : function.blocks) {
        mix_text(block.id.value());
        mix_integer(static_cast<std::uint64_t>(std::to_underlying(block.kind)));
        mix_integer(static_cast<std::uint64_t>(block.ranges.ranges().size()));
        for (const auto& range : block.ranges.ranges()) {
            mix_text(range.start.space.name());
            mix_integer(range.start.offset);
            mix_text(range.end.space.name());
            mix_integer(range.end.offset);
        }
        mix_integer(static_cast<std::uint64_t>(block.instruction_starts.size()));
        for (const auto start : block.instruction_starts)
            mix_integer(start);
        mix_integer(static_cast<std::uint64_t>(block.successors.size()));
        for (const auto& successor : block.successors)
            mix_text(successor.value());
        mix_integer(static_cast<std::uint64_t>(block.predecessors.size()));
        for (const auto& predecessor : block.predecessors)
            mix_text(predecessor.value());
    }
    return std::to_string(hash);
}

/// Creates a function snapshot upsert event with either complete-content snapshot or command-scoped deduplication.
/// @param project Project that owns the function snapshot.
/// @param function Current function state serialized into the event payload.
/// @param correlation Trace identifier associated with the command or analysis operation.
/// @param source Name of the producer responsible for the snapshot.
/// @param idempotency_key Optional unique command ID; an empty value uses a stable key derived from the serialized snapshot.
/// @return Durable function-state event draft for append-only event storage.
[[nodiscard]] inline EventDraft function_state_changed(const ProjectId& project, const FunctionSnapshot& function,
                                                       const CorrelationId& correlation,
                                                       std::string source = "analysis",
                                                       std::string idempotency_key = {}) {
    std::string end = "0";
    if (!function.body.ranges().empty()) {
        // CFG decoding can insert a backward branch target before the entry
        // range; the event end is the maximum body endpoint, not the first
        // range's endpoint.
        const auto maximum = std::ranges::max_element(function.body.ranges(), [](const auto& left, const auto& right) {
            return left.end.offset < right.end.offset;
        });
        end = std::to_string(maximum->end.offset);
    }
    std::map<std::string, std::string> fields{
        {"id", function.key.entity.value()},
        {"space", function.key.entry.space.name()},
        {"entry", std::to_string(function.key.entry.offset)},
        {"name", function.name},
        {"namespace", function.namespace_name},
        {"end", end},
        {"status", function.analysis_status},
        {"no_return", function.no_return ? "1" : "0"},
        {"has_signature", function.signature ? "1" : "0"},
        {"instruction_start_count", std::to_string(function.instruction_starts.size())},
        {"body_range_count", std::to_string(function.body.ranges().size())},
        {"block_count", std::to_string(function.blocks.size())}};
    // The legacy end field remains a cheap compatibility summary; indexed ranges are required to preserve cold
    // fragments and other non-contiguous function bodies across event replay.
    for (std::size_t index = 0; index < function.body.ranges().size(); ++index) {
        const auto prefix = "body_range." + std::to_string(index) + ".";
        const auto& range = function.body.ranges()[index];
        fields.emplace(prefix + "start_space", range.start.space.name());
        fields.emplace(prefix + "start", std::to_string(range.start.offset));
        fields.emplace(prefix + "end_space", range.end.space.name());
        fields.emplace(prefix + "end", std::to_string(range.end.offset));
    }
    for (std::size_t index = 0; index < function.instruction_starts.size(); ++index)
        fields.emplace("instruction_start." + std::to_string(index),
                       std::to_string(function.instruction_starts[index]));
    for (std::size_t index = 0; index < function.blocks.size(); ++index) {
        const auto prefix = "block." + std::to_string(index) + ".";
        const auto& block = function.blocks[index];
        fields.emplace(prefix + "id", block.id.value());
        fields.emplace(prefix + "kind", std::to_string(std::to_underlying(block.kind)));
        fields.emplace(prefix + "range_count", std::to_string(block.ranges.ranges().size()));
        for (std::size_t range_index = 0; range_index < block.ranges.ranges().size(); ++range_index) {
            const auto range_prefix = prefix + "range." + std::to_string(range_index) + ".";
            const auto& range = block.ranges.ranges()[range_index];
            fields.emplace(range_prefix + "start_space", range.start.space.name());
            fields.emplace(range_prefix + "start", std::to_string(range.start.offset));
            fields.emplace(range_prefix + "end_space", range.end.space.name());
            fields.emplace(range_prefix + "end", std::to_string(range.end.offset));
        }
        fields.emplace(prefix + "instruction_count", std::to_string(block.instruction_starts.size()));
        for (std::size_t instruction_index = 0; instruction_index < block.instruction_starts.size();
             ++instruction_index)
            fields.emplace(prefix + "instruction." + std::to_string(instruction_index),
                           std::to_string(block.instruction_starts[instruction_index]));
        fields.emplace(prefix + "successor_count", std::to_string(block.successors.size()));
        for (std::size_t successor_index = 0; successor_index < block.successors.size(); ++successor_index)
            fields.emplace(prefix + "successor." + std::to_string(successor_index),
                           block.successors[successor_index].value());
        fields.emplace(prefix + "predecessor_count", std::to_string(block.predecessors.size()));
        for (std::size_t predecessor_index = 0; predecessor_index < block.predecessors.size(); ++predecessor_index)
            fields.emplace(prefix + "predecessor." + std::to_string(predecessor_index),
                           block.predecessors[predecessor_index].value());
    }
    if (function.signature) {
        fields.emplace("signature.comment", function.signature->comment);
        fields.emplace("signature.return_type", function.signature->return_type.value());
        fields.emplace("signature.calling_convention", function.signature->calling_convention.name);
        fields.emplace("signature.compiler_spec_id", function.signature->calling_convention.compiler_spec_id);
        fields.emplace("signature.variadic", function.signature->variadic ? "1" : "0");
        fields.emplace("signature.no_return", function.signature->no_return ? "1" : "0");
        fields.emplace("signature.inline", function.signature->inline_hint ? "1" : "0");
        fields.emplace("signature.this_call", function.signature->this_call ? "1" : "0");
        fields.emplace("signature.source", function.signature->source);
        fields.emplace("signature.parameter_count", std::to_string(function.signature->parameters.size()));
        fields.emplace("signature.return_storage_count", std::to_string(function.signature->return_storage.size()));
        for (std::size_t index = 0; index < function.signature->return_storage.size(); ++index) {
            const auto prefix = "signature.return_storage." + std::to_string(index) + ".";
            const auto& storage = function.signature->return_storage[index];
            fields.emplace(prefix + "space", storage.space.name());
            fields.emplace(prefix + "offset", std::to_string(storage.offset));
            fields.emplace(prefix + "size", std::to_string(storage.size));
        }
        for (std::size_t index = 0; index < function.signature->parameters.size(); ++index) {
            const auto prefix = "signature.parameter." + std::to_string(index) + ".";
            const auto& parameter = function.signature->parameters[index];
            fields.emplace(prefix + "name", parameter.name);
            fields.emplace(prefix + "type", parameter.type.value());
            fields.emplace(prefix + "id", parameter.id);
            fields.emplace(prefix + "ordinal", std::to_string(parameter.ordinal));
            fields.emplace(prefix + "indirect", parameter.indirect ? "1" : "0");
            fields.emplace(prefix + "comment", parameter.comment);
            fields.emplace(prefix + "storage_count", std::to_string(parameter.storage.size()));
            for (std::size_t piece = 0; piece < parameter.storage.size(); ++piece) {
                const auto storage_prefix = prefix + "storage." + std::to_string(piece) + ".";
                const auto& storage = parameter.storage[piece];
                fields.emplace(storage_prefix + "space", storage.space.name());
                fields.emplace(storage_prefix + "offset", std::to_string(storage.offset));
                fields.emplace(storage_prefix + "size", std::to_string(storage.size));
            }
        }
    }
    auto payload = encode_fields(fields);
    if (idempotency_key.empty()) {
        // Changed termination or CFG facts must not be deduplicated against an older function snapshot.
        const bool no_return = function.no_return || (function.signature && function.signature->no_return);
        idempotency_key = "function-" + function.key.entity.value() + "-" + function.name + "-" + source +
                          "-noreturn-" + (no_return ? "1" : "0") + "-cfg-" + function_cfg_fingerprint(function) +
                          "-snapshot-sha256-v1-" + hypothesis_digest_hex(payload);
    }
    return EventDraft{project,      "function", function.key.entity.value(), "FunctionStateChanged", 1, correlation,
                      std::nullopt, source,     std::move(idempotency_key),  std::move(payload)};
}

/// Creates a legacy-owned function-metadata event without serializing body or CFG facts.
/// @param project Project that owns the function metadata.
/// @param function Current name, termination, and prototype values to retain in the compatibility projection.
/// @param correlation Trace identifier associated with the command or analysis operation.
/// @param source Name of the producer responsible for the metadata snapshot.
/// @param idempotency_key Optional command identity; an empty value uses a stable metadata snapshot key.
/// @return Metadata-only event draft whose body range, instruction starts, and blocks are empty.
[[nodiscard]] inline EventDraft function_metadata_changed(const ProjectId& project, const FunctionSnapshot& function,
                                                          const CorrelationId& correlation, std::string source = "user",
                                                          std::string idempotency_key = {}) {
    auto metadata = function;
    metadata.body = AddressRangeSet{};
    metadata.instruction_starts.clear();
    metadata.blocks.clear();
    auto event = function_state_changed(project, metadata, correlation, std::move(source), std::move(idempotency_key));
    event.aggregate_kind = "function-metadata";
    event.event_type = "FunctionMetadataStateChanged";
    event.idempotency_key = "function-metadata:" + event.idempotency_key;
    return event;
}

} // namespace recode::core::events
