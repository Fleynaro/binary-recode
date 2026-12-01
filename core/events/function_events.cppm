// Module purpose: This module creates typed, replayable events for function snapshots, metadata-only updates,
// signatures, and control-flow graph changes. Both complete snapshots and metadata-only updates are durable sources
// for rebuilding the current function model.
export module recode.core.events.function;

import std;
import recode.core.address_range;
import recode.core.events.event;
import recode.core.events.schema_registry;
import recode.core.function;
import recode.core.fact_state;
import recode.core.variable;
import recode.core.digest;
import recode.core.identifiers;
import recode.core.namespace_identity;
import recode.core.symbol;

export namespace recode::core::events {

/// Current durable schema for compact FunctionStateChanged snapshots.
inline constexpr std::uint32_t function_event_schema_version{event_schema_versions::function_state_changed};

/// Validates the exact field set emitted by the active function snapshot format, including committed variables.
/// @param fields Decoded key-value payload from one FunctionStateChanged event.
/// @return True only when all declared child fields and explicit knowledge states are consistent and no extras exist.
[[nodiscard]] inline bool has_supported_function_event_fields_impl(
    const std::map<std::string, std::string>& fields, bool require_source_name, bool require_namespace_id,
    bool require_undefined_flag) {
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
    const auto fact_state = [&](std::string_view key) -> std::optional<std::uint64_t> {
        const auto value = count_field(key);
        if (!value || *value > std::to_underlying(FactState::present))
            return std::nullopt;
        return value;
    };
    static constexpr std::array<std::string_view, 20> fixed_fields{
        "id", "space", "entry", "name", "namespace", "end", "status", "no_return", "external",
        "external_state", "thunk_target_state", "stack_frame_state", "stack_frame_piece_count",
        "signature_state", "has_signature", "variables_state", "variable_count", "body_range_count",
        "block_count", "signature_id"};
    if (fields.size() < fixed_fields.size() ||
        !std::ranges::all_of(fixed_fields, [&](std::string_view field) {
            return fields.contains(std::string{field});
        }) ||
        (require_source_name && !fields.contains("source_name")) ||
        (require_namespace_id && !fields.contains("namespace_id")))
        return false;
    const auto body_range_count = count_field("body_range_count");
    const auto block_count = count_field("block_count");
    const auto stack_frame_piece_count = count_field("stack_frame_piece_count");
    const auto variable_count = count_field("variable_count");
    const auto external_state = fact_state("external_state");
    const auto thunk_target_state = fact_state("thunk_target_state");
    const auto stack_frame_state = fact_state("stack_frame_state");
    const auto signature_state = fact_state("signature_state");
    const auto variables_state = fact_state("variables_state");
    const auto has_signature = fields.find("has_signature");
    const auto external = fields.find("external");
    const auto no_return = fields.find("no_return");
    const auto undefined = fields.find("is_undefined");
    if (!body_range_count || !block_count || !stack_frame_piece_count || !variable_count || !external_state ||
        !thunk_target_state || !stack_frame_state || !signature_state || !variables_state ||
        has_signature == fields.end() || external == fields.end() || no_return == fields.end() ||
        (require_undefined_flag && undefined == fields.end()) ||
        (undefined != fields.end() && undefined->second != "0" && undefined->second != "1") ||
        (undefined != fields.end() && undefined->second == "1" && external->second == "1") ||
        (has_signature->second != "0" && has_signature->second != "1") ||
        (external->second != "0" && external->second != "1") ||
        (no_return->second != "0" && no_return->second != "1") ||
        (*external_state != std::to_underlying(FactState::present) && external->second != "0") ||
        ((has_signature->second == "1") != (*signature_state == std::to_underlying(FactState::present))) ||
        ((*stack_frame_state == std::to_underlying(FactState::present)) != (*stack_frame_piece_count > 0U)) ||
        ((*stack_frame_state != std::to_underlying(FactState::present) &&
          *stack_frame_state != std::to_underlying(FactState::empty)) && *stack_frame_piece_count != 0U) ||
        ((*variables_state == std::to_underlying(FactState::present)) != (*variable_count > 0U)) ||
        ((*variables_state != std::to_underlying(FactState::present) &&
          *variables_state != std::to_underlying(FactState::empty)) && *variable_count != 0U))
        return false;

    std::set<std::string> expected;
    for (const auto field : fixed_fields)
        expected.emplace(field);
    if (require_source_name)
        expected.emplace("source_name");
    if (require_namespace_id)
        expected.emplace("namespace_id");
    if (require_undefined_flag)
        expected.emplace("is_undefined");
    if (*thunk_target_state == std::to_underlying(FactState::present))
        for (const auto field : {"thunk_target_id", "thunk_target_space", "thunk_target_entry"})
            expected.emplace(field);
    for (std::uint64_t index = 0; index < *stack_frame_piece_count; ++index) {
        const auto prefix = "stack_frame.piece." + std::to_string(index) + ".";
        for (const auto field : {"space", "offset", "size"})
            expected.insert(prefix + field);
    }
    for (std::uint64_t index = 0; index < *variable_count; ++index) {
        const auto prefix = "variable." + std::to_string(index) + ".";
        for (const auto field : {"id", "name_state", "name", "type_state", "type", "storage_state",
                                 "storage_count", "live_ranges_state", "live_range_count", "source", "isolated",
                                 "committed", "first_use_state", "first_use"})
            expected.insert(prefix + field);
        static constexpr std::array<std::string_view, 14> variable_fields{
            "id", "name_state", "name", "type_state", "type", "storage_state", "storage_count",
            "live_ranges_state", "live_range_count", "source", "isolated", "committed", "first_use_state",
            "first_use"};
        if (!std::ranges::all_of(variable_fields, [&](std::string_view field) {
                return fields.contains(prefix + std::string{field});
            }))
            return false;
        const auto name_state = fact_state(prefix + "name_state");
        const auto type_state = fact_state(prefix + "type_state");
        const auto storage_state = fact_state(prefix + "storage_state");
        const auto live_ranges_state = fact_state(prefix + "live_ranges_state");
        const auto first_use_state = fact_state(prefix + "first_use_state");
        const auto storage_count = count_field(prefix + "storage_count");
        const auto live_range_count = count_field(prefix + "live_range_count");
        if (!name_state || !type_state || !storage_state || !live_ranges_state || !first_use_state || !storage_count ||
            !live_range_count ||
            ((*name_state == std::to_underlying(FactState::present)) !=
             !fields.at(prefix + "name").empty()) ||
            ((*type_state == std::to_underlying(FactState::present)) != !fields.at(prefix + "type").empty()) ||
            ((*storage_state == std::to_underlying(FactState::present)) != (*storage_count > 0U)) ||
            ((*live_ranges_state == std::to_underlying(FactState::present)) != (*live_range_count > 0U)) ||
            ((*first_use_state == std::to_underlying(FactState::present)) != !fields.at(prefix + "first_use").empty()) ||
            (fields.at(prefix + "committed") != "1") ||
            (fields.at(prefix + "isolated") != "0" && fields.at(prefix + "isolated") != "1") ||
            ((*storage_state != std::to_underlying(FactState::present) &&
              *storage_state != std::to_underlying(FactState::empty)) && *storage_count != 0U) ||
            ((*live_ranges_state != std::to_underlying(FactState::present) &&
              *live_ranges_state != std::to_underlying(FactState::empty)) && *live_range_count != 0U))
            return false;
        for (std::uint64_t piece = 0; piece < *storage_count; ++piece) {
            const auto storage_prefix = prefix + "storage." + std::to_string(piece) + ".";
            for (const auto field : {"space", "offset", "size"})
                expected.insert(storage_prefix + field);
        }
        for (std::uint64_t range = 0; range < *live_range_count; ++range) {
            const auto range_prefix = prefix + "live_range." + std::to_string(range) + ".";
            for (const auto field : {"start_space", "start", "end_space", "end"})
                expected.insert(range_prefix + field);
        }
    }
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

/// Validates a historical function snapshot event that predates source-name provenance.
[[nodiscard]] inline bool has_supported_function_event_fields_v3(
    const std::map<std::string, std::string>& fields) {
    return has_supported_function_event_fields_impl(fields, false, false, false);
}

/// Validates the active function snapshot event including original-name provenance.
[[nodiscard]] inline bool has_supported_function_event_fields_v4(
    const std::map<std::string, std::string>& fields) {
    return has_supported_function_event_fields_impl(fields, true, false, false);
}

/// Validates the namespace-ID-bearing active function snapshot while retaining source-name provenance.
[[nodiscard]] inline bool has_supported_function_event_fields_v5(
    const std::map<std::string, std::string>& fields) {
    return has_supported_function_event_fields_impl(fields, true, true, false);
}

/// Validates the current namespace-ID-bearing snapshot with explicit undefined-function classification.
[[nodiscard]] inline bool has_supported_function_event_fields_v6(
    const std::map<std::string, std::string>& fields) {
    return has_supported_function_event_fields_impl(fields, true, true, true);
}

/// Validates an event version and its exact payload fields, including supported historical function events.
[[nodiscard]] inline bool has_supported_function_event_schema(
    std::uint32_t version, const std::map<std::string, std::string>& fields) {
    return (version == 3U && has_supported_function_event_fields_v3(fields)) ||
           (version == 4U && has_supported_function_event_fields_v4(fields)) ||
           (version == 5U && has_supported_function_event_fields_v5(fields)) ||
           (version == function_event_schema_version && has_supported_function_event_fields_v6(fields));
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
    const auto state_for_collection = [](FactState state, bool has_items) {
        if (has_items)
            return FactState::present;
        return state == FactState::present ? FactState::empty : state;
    };
    const auto external_state = function.external ? FactState::present : function.external_state;
    const auto thunk_target_state = function.thunk_target ? FactState::present : function.thunk_target_state;
    const auto stack_frame_state = function.stack_frame
                                       ? function.stack_frame->pieces.empty() ? FactState::empty : FactState::present
                                       : function.stack_frame_state;
    const auto signature_state = function.signature ? FactState::present : function.signature_state;
    std::vector<const VariableDescription*> committed_variables;
    for (const auto& variable : function.variables)
        if (variable.committed)
            committed_variables.push_back(std::addressof(variable));
    const auto variables_state = state_for_collection(function.variables_state, !committed_variables.empty());
    const auto stack_frame_piece_count = stack_frame_state == FactState::present && function.stack_frame
                                             ? function.stack_frame->pieces.size()
                                             : 0U;
    struct FunctionEventFieldCollector final {
        std::vector<std::pair<std::string, std::string>> values;

        void emplace(std::string key, std::string value) {
            values.emplace_back(std::move(key), std::move(value));
        }
    };
    FunctionEventFieldCollector fields;
    // Most migrated functions have no parameters, locals, or multi-range CFG, so reserve the compact common case.
    // Larger records grow with their actual fields while avoiding one red-black tree node per serialized key.
    fields.values.reserve(32U);
    fields.emplace("id", function.key.entity.value());
    fields.emplace("space", function.key.entry.space.name());
    fields.emplace("entry", std::to_string(function.key.entry.offset));
    auto source_name = function.source_name;
    if (source_name.empty() || source_symbol_identifier(source_name) != function.name)
        source_name = function.name;
    const auto canonical_name = source_symbol_identifier(source_name);
    fields.emplace("name", canonical_name);
    fields.emplace("source_name", source_name);
    fields.emplace("namespace", function.namespace_name);
    fields.emplace("namespace_id", function.namespace_id.value());
    fields.emplace("end", end);
    fields.emplace("status", function.analysis_status);
    fields.emplace("no_return", function.no_return ? "1" : "0");
    fields.emplace("external", function.external ? "1" : "0");
    fields.emplace("is_undefined", function.undefined ? "1" : "0");
    fields.emplace("external_state", std::to_string(std::to_underlying(external_state)));
    fields.emplace("thunk_target_state", std::to_string(std::to_underlying(thunk_target_state)));
    fields.emplace("stack_frame_state", std::to_string(std::to_underlying(stack_frame_state)));
    fields.emplace("stack_frame_piece_count", std::to_string(stack_frame_piece_count));
    fields.emplace("signature_state", std::to_string(std::to_underlying(signature_state)));
    fields.emplace("has_signature", function.signature ? "1" : "0");
    fields.emplace("variables_state", std::to_string(std::to_underlying(variables_state)));
    fields.emplace("variable_count", std::to_string(committed_variables.size()));
    fields.emplace("body_range_count", std::to_string(function.body.ranges().size()));
    fields.emplace("block_count", std::to_string(function.blocks.size()));
    if (function.thunk_target && thunk_target_state == FactState::present) {
        fields.emplace("thunk_target_id", function.thunk_target->entity.value());
        fields.emplace("thunk_target_space", function.thunk_target->entry.space.name());
        fields.emplace("thunk_target_entry", std::to_string(function.thunk_target->entry.offset));
    }
    if (function.stack_frame && stack_frame_state == FactState::present)
        for (std::size_t index = 0; index < function.stack_frame->pieces.size(); ++index) {
            const auto prefix = "stack_frame.piece." + std::to_string(index) + ".";
            const auto& piece = function.stack_frame->pieces[index];
            fields.emplace(prefix + "space", piece.space.name());
            fields.emplace(prefix + "offset", std::to_string(piece.offset));
            fields.emplace(prefix + "size", std::to_string(piece.size));
        }
    // This maximum is a derived SQL candidate-pruning bound; exact membership is represented by every body range.
    for (std::size_t index = 0; index < function.body.ranges().size(); ++index) {
        const auto prefix = "body_range." + std::to_string(index) + ".";
        const auto& range = function.body.ranges()[index];
        fields.emplace(prefix + "start_space", range.start.space.name());
        fields.emplace(prefix + "start", std::to_string(range.start.offset));
        fields.emplace(prefix + "end_space", range.end.space.name());
        fields.emplace(prefix + "end", std::to_string(range.end.offset));
    }
    for (std::size_t index = 0; index < committed_variables.size(); ++index) {
        const auto prefix = "variable." + std::to_string(index) + ".";
        const auto& variable = *committed_variables[index];
        const auto name_state = !variable.name.empty() ? FactState::present : variable.name_state;
        const auto type_state = !variable.type.value().empty() ? FactState::present : variable.type_state;
        const auto storage_state = !variable.storage.pieces.empty() ? FactState::present : variable.storage_state;
        const auto live_ranges_state = !variable.live_ranges.empty() ? FactState::present : variable.live_ranges_state;
        const auto first_use_state = variable.first_use_address ? FactState::present : FactState::unknown;
        fields.emplace(prefix + "id", variable.id.value());
        fields.emplace(prefix + "name_state", std::to_string(std::to_underlying(name_state)));
        fields.emplace(prefix + "name", variable.name);
        fields.emplace(prefix + "type_state", std::to_string(std::to_underlying(type_state)));
        fields.emplace(prefix + "type", variable.type.value());
        fields.emplace(prefix + "storage_state", std::to_string(std::to_underlying(storage_state)));
        fields.emplace(prefix + "storage_count", std::to_string(variable.storage.pieces.size()));
        fields.emplace(prefix + "live_ranges_state", std::to_string(std::to_underlying(live_ranges_state)));
        fields.emplace(prefix + "live_range_count", std::to_string(variable.live_ranges.size()));
        fields.emplace(prefix + "source", variable.source);
        fields.emplace(prefix + "isolated", variable.isolated ? "1" : "0");
        fields.emplace(prefix + "committed", "1");
        fields.emplace(prefix + "first_use_state", std::to_string(std::to_underlying(first_use_state)));
        fields.emplace(prefix + "first_use", variable.first_use_address ? std::to_string(*variable.first_use_address)
                                                                          : std::string{});
        for (std::size_t piece_index = 0; piece_index < variable.storage.pieces.size(); ++piece_index) {
            const auto storage_prefix = prefix + "storage." + std::to_string(piece_index) + ".";
            const auto& piece = variable.storage.pieces[piece_index];
            fields.emplace(storage_prefix + "space", piece.space.name());
            fields.emplace(storage_prefix + "offset", std::to_string(piece.offset));
            fields.emplace(storage_prefix + "size", std::to_string(piece.size));
        }
        for (std::size_t range_index = 0; range_index < variable.live_ranges.size(); ++range_index) {
            const auto range_prefix = prefix + "live_range." + std::to_string(range_index) + ".";
            const auto& range = variable.live_ranges[range_index];
            fields.emplace(range_prefix + "start_space", range.start.space.name());
            fields.emplace(range_prefix + "start", std::to_string(range.start.offset));
            fields.emplace(range_prefix + "end_space", range.end.space.name());
            fields.emplace(range_prefix + "end", std::to_string(range.end.offset));
        }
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
    if (function.signature && signature_state == FactState::present) {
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
    // Match the old std::map payload's byte order with one contiguous key sort. The signature hash includes the
    // sorted `signature.*` fields only; its placeholder has an underscore and is deliberately outside that prefix.
    fields.emplace("signature_id", {});
    std::ranges::sort(fields.values, {}, &std::pair<std::string, std::string>::first);
    const auto append_encoded_field = [](std::string& output, std::string_view key, std::string_view value) {
        output.append(key);
        output.push_back('=');
        for (const char character : value) {
            if (character == '\\' || character == ';' || character == '=')
                output.push_back('\\');
            output.push_back(character);
        }
        output.push_back(';');
    };
    std::string signature_id;
    if (function.signature && signature_state == FactState::present) {
        std::string signature_payload;
        for (const auto& [key, value] : fields.values)
            if (key.starts_with("signature."))
                append_encoded_field(signature_payload, key, value);
        signature_id = sha256_digest_hex(signature_payload);
    }
    auto signature_field = std::ranges::lower_bound(
        fields.values, std::string{"signature_id"}, std::ranges::less{},
        &std::pair<std::string, std::string>::first);
    if (signature_field == fields.values.end())
        throw std::logic_error("Function event signature identity placeholder is missing");
    signature_field->second = std::move(signature_id);

    std::size_t payload_capacity{};
    for (const auto& [key, value] : fields.values) {
        const auto field_size = key.size() + value.size() + 2U;
        payload_capacity = field_size > std::numeric_limits<std::size_t>::max() - payload_capacity
                               ? std::numeric_limits<std::size_t>::max()
                               : payload_capacity + field_size;
    }
    std::string payload;
    payload.reserve(payload_capacity);
    for (const auto& [key, value] : fields.values)
        append_encoded_field(payload, key, value);
    if (idempotency_key.empty()) {
        // Changed termination or CFG facts must not be deduplicated against an older function snapshot.
        const bool no_return = function.no_return || (function.signature && function.signature->no_return);
        idempotency_key = "function-" + function.key.entity.value() + "-" + canonical_name + "-" + source +
                          "-noreturn-" + (no_return ? "1" : "0") + "-cfg-" + function_cfg_fingerprint(function) +
                          "-snapshot-sha256-v4-" + sha256_digest_hex(payload);
    }
    return EventDraft{project,      "function", function.key.entity.value(), "FunctionStateChanged",
                      function_event_schema_version, correlation, std::nullopt, source,
                      std::move(idempotency_key),  std::move(payload)};
}

} // namespace recode::core::events
