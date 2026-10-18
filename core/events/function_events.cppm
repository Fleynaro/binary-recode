// Module purpose: This module creates typed, replayable events for function snapshots, metadata-only updates,
// signatures, and control-flow graph changes. Both complete snapshots and metadata-only updates are durable sources
// for rebuilding the current function model.
export module recode.core.events.function;

import std;
import recode.core.address_range;
import recode.core.events.event;
import recode.core.function;
import recode.core.digest;
import recode.core.identifiers;

export namespace recode::core::events {

/// Current durable schema for compact FunctionStateChanged snapshots.
inline constexpr std::uint32_t function_event_schema_version{2U};

/// Validates the exact field set emitted by the active compact function snapshot format.
/// @param fields Decoded key-value payload from one FunctionStateChanged event.
/// @return True only when every declared range, block, edge, and signature child is present without extras.
[[nodiscard]] inline bool has_supported_function_event_fields_v2(const std::map<std::string, std::string>& fields) {
    const auto count_field = [&](std::string_view key) -> std::optional<std::uint64_t> {
        const auto iterator = fields.find(std::string{key});
        if (iterator == fields.end() || iterator->second.empty())
            return std::nullopt;
        std::uint64_t value{};
        const auto& text = iterator->second;
        const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
        if (error != std::errc{} || end != text.data() + text.size() || value > fields.size())
            return std::nullopt;
        return value;
    };
    static constexpr std::array<std::string_view, 12> fixed_fields{
        "id", "space", "entry", "name", "namespace", "end", "status", "no_return", "has_signature",
        "body_range_count", "block_count", "signature_id"};
    if (fields.size() < fixed_fields.size() ||
        !std::ranges::all_of(fixed_fields, [&](std::string_view field) {
            return fields.contains(std::string{field});
        }))
        return false;
    const auto body_range_count = count_field("body_range_count");
    const auto block_count = count_field("block_count");
    const auto has_signature = fields.find("has_signature");
    if (!body_range_count || !block_count || has_signature == fields.end() ||
        (has_signature->second != "0" && has_signature->second != "1"))
        return false;

    std::set<std::string> expected;
    for (const auto field : fixed_fields)
        expected.emplace(field);
    for (std::uint64_t index = 0; index < *body_range_count; ++index) {
        const auto prefix = "body_range." + std::to_string(index) + ".";
        for (const auto field : {"start_space", "start", "end_space", "end"})
            expected.insert(prefix + field);
    }
    for (std::uint64_t index = 0; index < *block_count; ++index) {
        const auto prefix = "block." + std::to_string(index) + ".";
        for (const auto field : {"id", "kind", "range_count", "successor_count", "predecessor_count"})
            expected.insert(prefix + field);
        const auto range_count = count_field(prefix + "range_count");
        const auto successor_count = count_field(prefix + "successor_count");
        const auto predecessor_count = count_field(prefix + "predecessor_count");
        if (!range_count || !successor_count || !predecessor_count)
            return false;
        for (std::uint64_t range_index = 0; range_index < *range_count; ++range_index) {
            const auto range_prefix = prefix + "range." + std::to_string(range_index) + ".";
            for (const auto field : {"start_space", "start", "end_space", "end"})
                expected.insert(range_prefix + field);
        }
        for (std::uint64_t edge = 0; edge < *successor_count; ++edge)
            expected.insert(prefix + "successor." + std::to_string(edge));
        for (std::uint64_t edge = 0; edge < *predecessor_count; ++edge)
            expected.insert(prefix + "predecessor." + std::to_string(edge));
    }
    if (has_signature->second == "1") {
        static constexpr std::array<std::string_view, 11> signature_fields{
            "signature.comment", "signature.return_type", "signature.calling_convention",
            "signature.compiler_spec_id", "signature.variadic", "signature.no_return", "signature.inline",
            "signature.this_call", "signature.source", "signature.parameter_count",
            "signature.return_storage_count"};
        for (const auto field : signature_fields)
            expected.emplace(field);
        const auto parameter_count = count_field("signature.parameter_count");
        const auto return_storage_count = count_field("signature.return_storage_count");
        if (!parameter_count || !return_storage_count)
            return false;
        for (std::uint64_t index = 0; index < *return_storage_count; ++index) {
            const auto prefix = "signature.return_storage." + std::to_string(index) + ".";
            for (const auto field : {"space", "offset", "size"})
                expected.insert(prefix + field);
        }
        for (std::uint64_t index = 0; index < *parameter_count; ++index) {
            const auto prefix = "signature.parameter." + std::to_string(index) + ".";
            for (const auto field : {"name", "type", "id", "ordinal", "indirect", "comment", "storage_count"})
                expected.insert(prefix + field);
            const auto storage_count = count_field(prefix + "storage_count");
            if (!storage_count)
                return false;
            for (std::uint64_t piece = 0; piece < *storage_count; ++piece) {
                const auto storage_prefix = prefix + "storage." + std::to_string(piece) + ".";
                for (const auto field : {"space", "offset", "size"})
                    expected.insert(storage_prefix + field);
            }
        }
    }
    return fields.size() == expected.size() &&
           std::ranges::all_of(fields, [&](const auto& field) { return expected.contains(field.first); });
}

/// Computes a process-stable fingerprint for the CFG topology of one function snapshot.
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

    // Instruction starts are reproducible from the listing and function body ranges, so they do not define durable
    // function identity or event idempotency.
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
        mix_integer(static_cast<std::uint64_t>(block.successors.size()));
        for (const auto& successor : block.successors)
            mix_text(successor.value());
        mix_integer(static_cast<std::uint64_t>(block.predecessors.size()));
        for (const auto& predecessor : block.predecessors)
            mix_text(predecessor.value());
    }
    return std::to_string(hash);
}

/// Creates a compact function snapshot event with either content-based or command-scoped deduplication.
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
        {"body_range_count", std::to_string(function.body.ranges().size())},
        {"block_count", std::to_string(function.blocks.size())}};
    // This maximum is a derived SQL candidate-pruning bound; exact membership is represented by every body range.
    for (std::size_t index = 0; index < function.body.ranges().size(); ++index) {
        const auto prefix = "body_range." + std::to_string(index) + ".";
        const auto& range = function.body.ranges()[index];
        fields.emplace(prefix + "start_space", range.start.space.name());
        fields.emplace(prefix + "start", std::to_string(range.start.offset));
        fields.emplace(prefix + "end_space", range.end.space.name());
        fields.emplace(prefix + "end", std::to_string(range.end.offset));
    }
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
        fields.emplace(prefix + "successor_count", std::to_string(block.successors.size()));
        for (std::size_t successor_index = 0; successor_index < block.successors.size(); ++successor_index)
            fields.emplace(prefix + "successor." + std::to_string(successor_index),
                           block.successors[successor_index].value());
        fields.emplace(prefix + "predecessor_count", std::to_string(block.predecessors.size()));
        for (std::size_t predecessor_index = 0; predecessor_index < block.predecessors.size(); ++predecessor_index)
            fields.emplace(prefix + "predecessor." + std::to_string(predecessor_index),
                           block.predecessors[predecessor_index].value());
    }
    std::string signature_id;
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
        // The compact projection keeps a stable prototype key while the authoritative event owns its full signature.
        std::string signature_payload;
        for (auto current = fields.lower_bound("signature.");
             current != fields.end() && current->first.starts_with("signature."); ++current)
            signature_payload += encode_fields({{current->first, current->second}});
        signature_id = sha256_digest_hex(signature_payload);
    }
    fields.emplace("signature_id", std::move(signature_id));
    auto payload = encode_fields(fields);
    if (idempotency_key.empty()) {
        // Changed termination or CFG facts must not be deduplicated against an older function snapshot.
        const bool no_return = function.no_return || (function.signature && function.signature->no_return);
        idempotency_key = "function-" + function.key.entity.value() + "-" + function.name + "-" + source +
                          "-noreturn-" + (no_return ? "1" : "0") + "-cfg-" + function_cfg_fingerprint(function) +
                          "-snapshot-sha256-v2-" + sha256_digest_hex(payload);
    }
    return EventDraft{project,      "function", function.key.entity.value(), "FunctionStateChanged",
                      function_event_schema_version, correlation, std::nullopt, source,
                      std::move(idempotency_key),  std::move(payload)};
}

} // namespace recode::core::events
