// Module purpose: This module validates and serializes the provider-independent snapshot model as canonical JSON.
// It keeps exact value bits and normalized object/code references while excluding all loaded addresses and trace data.
module;

#include <nlohmann/json.hpp>

export module recode.service.test_snapshots.snapshot_json;

import std;
import recode.core;

export namespace recode::services::test_snapshots {
namespace core = recode::core;

namespace json_detail {
using Json = nlohmann::ordered_json;

/// Encodes one exact raw byte value.
/// @param value Byte-preserving value from a register or memory cell.
/// @return A JSON object containing kind=bytes and lowercase hexadecimal bits.
[[nodiscard]] Json bytes_value(const core::SchemaSnapshotValue& value) {
    return Json{{"kind", "bytes"}, {"hex", value.bytes}};
}

/// Encodes one null, object, or function reference using address-free identities.
/// @param value Normalized pointer value captured from the target.
/// @return A structurally valid reference object for the snapshot schema.
[[nodiscard]] Json reference_value(const core::SchemaSnapshotValue& value) {
    switch (value.kind) {
        case core::SchemaSnapshotValueKind::null_pointer:
            return Json{{"kind", "null_reference"}};
        case core::SchemaSnapshotValueKind::object_reference:
            return Json{{"kind", "object_reference"},
                        {"objectId", value.object_id},
                        {"offset", value.object_offset}};
        case core::SchemaSnapshotValueKind::function_reference: {
            const auto& selector = value.function;
            const auto function_key = selector.module + "!" +
                (selector.symbol.empty() ? "0x" + [&] {
                    std::ostringstream out;
                    out << std::hex << std::nouppercase << selector.relative_address.value_or(0U);
                    return out.str();
                }() : selector.symbol);
            return Json{{"kind", "function_reference"}, {"functionKey", function_key}};
        }
        case core::SchemaSnapshotValueKind::bytes:
            break;
    }
    return Json::object();
}

/// Encodes one byte value or normalized reference.
/// @param value Portable value selected by a binding or memory cell.
/// @return Value object accepted by the version-one snapshot schema.
[[nodiscard]] Json value(const core::SchemaSnapshotValue& value) {
    return value.kind == core::SchemaSnapshotValueKind::bytes ? bytes_value(value) : reference_value(value);
}

/// Encodes a captured ABI binding without adding unrecognized JSON fields.
/// @param binding Named register/stack value and its supplied type identity.
/// @return Snapshot namedValue object.
[[nodiscard]] Json named_value(const core::SchemaSnapshotBinding& binding) {
    return Json{{"id", binding.binding_id}, {"typeId", binding.type_id}, {"value", value(binding.value)}};
}

/// Encodes a cell's packed bytes or ordered pointer references.
/// @param cell Full values for one declared scalar or array cell.
/// @return cellValue object with raw packed bytes or one reference per element.
[[nodiscard]] Json cell_value(const core::SchemaSnapshotCell& cell) {
    const bool references = cell.encoding != core::SnapshotCellEncoding::bytes;
    if (references) {
        Json values = Json::array();
        for (const auto& element : cell.values)
            values.push_back(reference_value(element));
        return Json{{"cellId", cell.cell_id}, {"references", std::move(values)}};
    }
    std::string packed;
    packed.reserve(cell.values.size() * cell.element_width * 2U);
    for (const auto& element : cell.values)
        packed += element.bytes;
    return Json{{"cellId", cell.cell_id}, {"hex", std::move(packed)}};
}

/// Encodes a portable memory boundary, including the exact writable subset.
/// @param state Bindings, cells, and write permissions observed at one boundary.
/// @return boundaryState object in deterministic field order.
[[nodiscard]] Json boundary_state(const core::SchemaSnapshotBoundaryState& state) {
    Json bindings = Json::array();
    for (const auto& binding : state.bindings)
        bindings.push_back(named_value(binding));
    Json values = Json::array();
    for (const auto& cell : state.cells)
        values.push_back(cell_value(cell));
    Json write_cells = Json::array();
    for (const auto& id : state.write_cells)
        write_cells.push_back(id);
    return Json{{"bindings", std::move(bindings)},
                {"values", std::move(values)},
                {"writeCells", std::move(write_cells)}};
}

/// Encodes a delta as separate byte and reference element patches.
/// @param patches Ordered changed elements calculated from two full observations.
/// @param layout Target cell layout that determines each element's byte width.
/// @return delta object with deterministic byteChanges and referenceChanges arrays.
[[nodiscard]] Json delta(std::span<const core::SchemaSnapshotPatch> patches,
                         std::span<const core::SchemaSnapshotCell> layout) {
    Json byte_changes = Json::array();
    Json reference_changes = Json::array();
    for (const auto& patch : patches) {
        const auto cell = std::ranges::find(layout, patch.cell_id, &core::SchemaSnapshotCell::cell_id);
        if (cell != layout.end() && patch.value.kind == core::SchemaSnapshotValueKind::bytes) {
            byte_changes.push_back(Json{{"cellId", patch.cell_id},
                                        {"offset", static_cast<std::uint64_t>(patch.element_index) *
                                                       cell->element_width},
                                        {"hex", patch.value.bytes}});
        } else {
            reference_changes.push_back(Json{{"cellId", patch.cell_id},
                                             {"index", patch.element_index},
                                             {"value", reference_value(patch.value)}});
        }
    }
    return Json{{"byteChanges", std::move(byte_changes)},
                {"referenceChanges", std::move(reference_changes)}};
}

/// Converts an explicit byte-order enum to its stable JSON spelling.
/// @param order Target ABI byte order.
/// @return little or big; unknown is represented by an empty token and rejected by semantic validation.
[[nodiscard]] std::string_view byte_order(core::debugger::ByteOrder order) {
    return order == core::debugger::ByteOrder::little ? "little"
         : order == core::debugger::ByteOrder::big    ? "big"
                                                     : "";
}

/// Converts a schema coverage value to its stable JSON spelling.
/// @param coverage Producer's statement about declared memory coverage.
/// @return declared_complete or bounded_window.
[[nodiscard]] std::string_view coverage(core::SnapshotCoverage coverage) {
    return coverage == core::SnapshotCoverage::declared_complete ? "declared_complete" : "bounded_window";
}

/// Converts a concurrency value to its stable JSON spelling.
/// @param concurrency Capture environment's concurrency guarantee.
/// @return isolated or unchecked_shared.
[[nodiscard]] std::string_view concurrency(core::SnapshotConcurrency concurrency) {
    return concurrency == core::SnapshotConcurrency::isolated ? "isolated" : "unchecked_shared";
}

/// Converts a prepared capture boundary to its stable artifact spelling.
/// @param phase Boundary at which the schema is evaluated.
/// @return target_enter, before_call, after_call, or target_leave.
[[nodiscard]] std::string_view observation_phase(core::SnapshotObservationPhase phase) {
    switch (phase) {
        case core::SnapshotObservationPhase::target_enter: return "target_enter";
        case core::SnapshotObservationPhase::before_call: return "before_call";
        case core::SnapshotObservationPhase::after_call: return "after_call";
        case core::SnapshotObservationPhase::target_leave: return "target_leave";
    }
    return "target_enter";
}

/// Converts the prepared address root to an explicit, understandable JSON route.
/// @param root Register, module symbol/RVA, or earlier bound object selected by schema preparation.
/// @return Address-free root description suitable for the exported recording schema.
[[nodiscard]] Json address_root(const core::SnapshotAddressRoot& root) {
    switch (root.kind) {
        case core::SnapshotAddressRootKind::register_value:
            return Json{{"kind", "register"}, {"register", root.register_name}};
        case core::SnapshotAddressRootKind::module_symbol: {
            Json result{{"kind", "module_symbol"}, {"module", root.module}};
            if (!root.symbol.empty())
                result["symbol"] = root.symbol;
            else if (root.relative_address)
                result["relativeAddress"] = *root.relative_address;
            return result;
        }
        case core::SnapshotAddressRootKind::bound_object:
            return Json{{"kind", "bound_object"}, {"schemaId", root.schema_id}, {"objectId", root.object_id}};
    }
    return Json::object();
}

/// Converts a portable selector without serializing a process-specific loaded address.
/// @param selector Module-qualified symbol or module-relative function/data address.
/// @return Selector object containing a symbol or RVA and no runtime address.
[[nodiscard]] Json address_selector(const core::SnapshotAddressSelector& selector) {
    Json result{{"module", selector.module}};
    if (!selector.symbol.empty())
        result["symbol"] = selector.symbol;
    else if (selector.relative_address)
        result["relativeAddress"] = *selector.relative_address;
    return result;
}

/// Converts one access encoding to the stable schema vocabulary.
/// @param encoding Declared byte or pointer representation.
/// @return Canonical encoding token shared with capture-schema.schema.json.
[[nodiscard]] std::string_view cell_encoding(core::SnapshotCellEncoding encoding) {
    switch (encoding) {
        case core::SnapshotCellEncoding::bytes: return "bytes";
        case core::SnapshotCellEncoding::data_pointer: return "data_pointer";
        case core::SnapshotCellEncoding::code_pointer: return "code_pointer";
        case core::SnapshotCellEncoding::address_or_bytes: return "address_or_bytes";
    }
    return "bytes";
}

} // namespace json_detail

/// Validates cross-field invariants that JSON Schema cannot express by itself.
/// @param snapshot Complete recorded timeline to validate before persistence or test comparison.
/// @return Empty success when identities, layout, write permissions, and patch references are consistent.
/// @errors Returns invalid_argument for an invalid record or resource_mismatch for dangling object references.
[[nodiscard]] core::Result<void> validate_schema_function_snapshot(const core::SchemaFunctionSnapshot& snapshot) {
    if (snapshot.format != "recode.schema_function_snapshot" || snapshot.version != 1U ||
        snapshot.target_key.empty() || snapshot.schema_id.empty() || snapshot.schema_fingerprint.empty() ||
        snapshot.abi.architecture.empty() || snapshot.abi.calling_convention.empty() ||
        (snapshot.abi.pointer_bytes != 4U && snapshot.abi.pointer_bytes != 8U) ||
        json_detail::byte_order(snapshot.abi.byte_order).empty())
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Snapshot format, identity, version, and ABI are required."));
    std::unordered_map<std::string, const core::SchemaSnapshotObject*> objects;
    for (const auto& object : snapshot.objects)
        if (object.object_id.empty() || object.alignment == 0U ||
            !objects.emplace(object.object_id, std::addressof(object)).second)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Snapshot object IDs must be unique and alignment nonzero."));
    std::unordered_set<std::string> alias_ids;
    for (const auto& alias : snapshot.aliases) {
        const auto object = objects.find(alias.object_id);
        if (alias.alias_key.empty() || !alias_ids.insert(alias.alias_key).second || object == objects.end() ||
            alias.object_offset > object->second->byte_size)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_mismatch,
                                                     "Snapshot alias references a missing or undersized object."));
    }
    std::unordered_map<std::string, const core::SchemaSnapshotCell*> cells;
    for (const auto& cell : snapshot.layout) {
        if (cell.cell_id.empty() || !objects.contains(cell.object_id) || cell.element_width == 0U ||
            cell.stride < cell.element_width || (!cell.read && !cell.write) ||
            cell.encoding == core::SnapshotCellEncoding::address_or_bytes ||
            (cell.encoding != core::SnapshotCellEncoding::bytes &&
             cell.element_width != snapshot.abi.pointer_bytes) ||
            !cells.emplace(cell.cell_id, std::addressof(cell)).second)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Snapshot layout contains an invalid or duplicate cell."));
    }
    const auto validate_value = [&](const core::SchemaSnapshotValue& value) -> core::Result<void> {
        if (value.kind == core::SchemaSnapshotValueKind::bytes) {
            if (value.bytes.empty() || value.bytes.size() % 2U != 0U ||
                !std::ranges::all_of(value.bytes, [](char ch) { return (ch >= '0' && ch <= '9') ||
                                                                        (ch >= 'a' && ch <= 'f'); }))
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Snapshot raw values must be nonempty lowercase hexadecimal."));
        } else if (value.kind == core::SchemaSnapshotValueKind::object_reference) {
            const auto object = objects.find(value.object_id);
            if (object == objects.end() || value.object_offset > object->second->byte_size)
                return std::unexpected(core::Error::make(core::DiagnosticCode::resource_mismatch,
                                                         "Snapshot pointer references an unknown object or offset."));
        } else if (value.kind == core::SchemaSnapshotValueKind::function_reference &&
                   (value.function.module.empty() ||
                    (value.function.symbol.empty() && !value.function.relative_address))) {
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Snapshot code references need a module and symbol or RVA."));
        }
        return {};
    };
    const auto validate_cells = [&](std::span<const core::SchemaSnapshotCell> values,
                                    bool must_match_layout) -> core::Result<void> {
        std::unordered_set<std::string> found;
        for (const auto& cell : values) {
            const auto object = objects.find(cell.object_id);
            if (cell.cell_id.empty() || !found.insert(cell.cell_id).second || object == objects.end() ||
                cell.element_width == 0U || cell.stride < cell.element_width || (!cell.read && !cell.write) ||
                cell.encoding == core::SnapshotCellEncoding::address_or_bytes ||
                (cell.encoding != core::SnapshotCellEncoding::bytes &&
                 cell.element_width != snapshot.abi.pointer_bytes))
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Boundary cell identity, object, extent, or access role is invalid."));
            if (must_match_layout) {
                const auto layout = cells.find(cell.cell_id);
                if (layout == cells.end() || layout->second->object_id != cell.object_id ||
                    layout->second->offset != cell.offset ||
                    layout->second->element_width != cell.element_width ||
                    layout->second->stride != cell.stride || layout->second->read != cell.read ||
                    layout->second->write != cell.write || layout->second->encoding != cell.encoding ||
                    layout->second->values.size() != cell.values.size())
                    return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                             "Target boundary cell differs from its frozen layout."));
            }
            if (!cell.values.empty()) {
                const auto last_index = static_cast<std::uint64_t>(cell.values.size() - 1U);
                if (last_index > std::numeric_limits<std::uint64_t>::max() / cell.stride)
                    return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                             "Boundary cell extent overflows its object."));
                const auto last_offset = last_index * cell.stride;
                if (cell.offset > std::numeric_limits<std::uint64_t>::max() - last_offset ||
                    cell.offset + last_offset > std::numeric_limits<std::uint64_t>::max() - cell.element_width ||
                    cell.offset + last_offset + cell.element_width > object->second->byte_size)
                    return std::unexpected(core::Error::make(core::DiagnosticCode::resource_mismatch,
                                                             "Boundary cell exceeds its declared object extent."));
            }
            for (const auto& value : cell.values) {
                const auto valid = validate_value(value);
                if (!valid)
                    return std::unexpected(valid.error());
                if (value.kind == core::SchemaSnapshotValueKind::bytes &&
                    value.bytes.size() != static_cast<std::size_t>(cell.element_width) * 2U)
                    return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                             "Cell element byte width differs from its declared width."));
            }
        }
        return {};
    };
    const auto validate_boundary_state = [&](const core::SchemaSnapshotBoundaryState& state) -> core::Result<void> {
        auto valid_cells = validate_cells(state.cells, false);
        if (!valid_cells)
            return std::unexpected(valid_cells.error());
        std::unordered_set<std::string> binding_ids;
        for (const auto& binding : state.bindings) {
            if (binding.binding_id.empty() || binding.type_id.empty() ||
                !binding_ids.insert(binding.binding_id).second)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Boundary binding IDs and type identities must be unique and nonempty."));
            const auto valid = validate_value(binding.value);
            if (!valid)
                return std::unexpected(valid.error());
        }
        std::unordered_set<std::string> writable_ids;
        for (const auto& write_cell : state.write_cells) {
            const auto declared = std::ranges::find(state.cells, write_cell, &core::SchemaSnapshotCell::cell_id);
            if (declared == state.cells.end() || !declared->write || !writable_ids.insert(write_cell).second)
                return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                         "Boundary writeCells has a duplicate, missing, or read-only cell."));
        }
        return {};
    };
    if (snapshot.base.size() != snapshot.layout.size())
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "BASE must contain every target layout cell."));
    auto base_valid = validate_cells(snapshot.base, true);
    if (!base_valid)
        return std::unexpected(base_valid.error());
    auto leave_valid = validate_boundary_state(snapshot.leave);
    if (!leave_valid)
        return std::unexpected(leave_valid.error());
    std::unordered_set<std::string> argument_ids;
    for (const auto& binding : snapshot.arguments) {
        const auto valid = validate_value(binding.value);
        if (!valid)
            return std::unexpected(valid.error());
        if (binding.binding_id.empty() || binding.type_id.empty() ||
            !argument_ids.insert(binding.binding_id).second)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Argument bindings need IDs and type identities."));
    }
    const auto validate_patches = [&](std::span<const core::SchemaSnapshotPatch> patches) -> core::Result<void> {
        std::set<std::pair<std::string, std::uint32_t>> seen;
        for (const auto& patch : patches) {
            const auto cell = cells.find(patch.cell_id);
            if (cell == cells.end() || !cell->second->write ||
                patch.element_index >= cell->second->values.size() ||
                !seen.emplace(patch.cell_id, patch.element_index).second)
                return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                         "Snapshot patch is duplicate or outside writable target layout."));
            const auto valid = validate_value(patch.value);
            if (!valid)
                return std::unexpected(valid.error());
        }
        return {};
    };
    auto final_valid = validate_patches(snapshot.final_delta);
    if (!final_valid)
        return std::unexpected(final_valid.error());
    for (std::size_t index = 0; index < snapshot.calls.size(); ++index) {
        const auto& call = snapshot.calls[index];
        if (call.ordinal != index || call.site_key.empty() || call.callee_key.empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Mock call ordinals must be contiguous and identities nonempty."));
        auto caller = validate_patches(call.caller_delta);
        if (!caller)
            return std::unexpected(caller.error());
        auto effect = validate_patches(call.effect);
        if (!effect)
            return std::unexpected(effect.error());
        auto enter_state = validate_boundary_state(call.callee_enter);
        if (!enter_state)
            return std::unexpected(enter_state.error());
        auto leave_state = validate_boundary_state(call.callee_leave);
        if (!leave_state)
            return std::unexpected(leave_state.error());
    }
    std::unordered_set<std::uint32_t> post_call_ordinals;
    for (const auto& post_call : snapshot.post_calls) {
        if (post_call.site_key.empty() || post_call.schema_id.empty() || post_call.instance_id.empty() ||
            !post_call_ordinals.insert(post_call.ordinal).second)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Post-call captures need unique ordinals and schema identities."));
        auto state = validate_boundary_state(post_call.state);
        if (!state)
            return std::unexpected(state.error());
        auto matching_layout = validate_cells(post_call.state.cells, true);
        if (!matching_layout)
            return std::unexpected(matching_layout.error());
    }
    return {};
}

/// Produces canonical indented JSON with a final newline for complete-text golden comparison.
/// @param snapshot Validated portable timeline created by the schema-driven recorder.
/// @return Stable JSON text matching function-snapshot schema version one.
/// @errors Returns invalid_argument when semantic cross-field validation fails.
[[nodiscard]] core::Result<std::string> serialize_schema_function_snapshot(
    const core::SchemaFunctionSnapshot& snapshot,
    std::optional<std::string_view> relative_schema_path = std::nullopt) {
    const auto validation = validate_schema_function_snapshot(snapshot);
    if (!validation)
        return std::unexpected(validation.error());
    if (relative_schema_path) {
        const std::filesystem::path path{*relative_schema_path};
        if (relative_schema_path->empty() || path.is_absolute() || path.has_root_name() || path.has_root_directory() ||
            std::ranges::any_of(path, [](const auto& component) {
                return component == ".." || component == ".";
            }))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Snapshot schema reference must be a safe relative path."));
    }
    using json_detail::Json;
    Json objects = Json::array();
    for (const auto& object : snapshot.objects)
        objects.push_back(Json{{"id", object.object_id},
                               {"byteSize", object.byte_size},
                               {"alignment", std::max(1U, object.alignment)},
                               {"ownership", "arena"}});
    Json aliases = Json::array();
    for (const auto& alias : snapshot.aliases)
        aliases.push_back(Json{{"id", alias.alias_key},
                               {"objectId", alias.object_id},
                               {"offset", alias.object_offset}});
    Json layout_cells = Json::array();
    Json target_cells = Json::array();
    for (const auto& cell : snapshot.layout) {
        const auto encoding = cell.encoding == core::SnapshotCellEncoding::bytes ? "bytes"
                            : cell.encoding == core::SnapshotCellEncoding::data_pointer ? "data_pointer"
                            : cell.encoding == core::SnapshotCellEncoding::code_pointer ? "code_pointer"
                                                                                        : "address_or_bytes";
        layout_cells.push_back(Json{{"id", cell.cell_id},
                                    {"objectId", cell.object_id},
                                    {"offset", cell.offset},
                                    {"elementWidth", cell.element_width},
                                    {"count", cell.values.size()},
                                    {"stride", cell.stride},
                                    {"encoding", encoding},
                                    {"read", cell.read},
                                    {"write", cell.write}});
        target_cells.push_back(cell.cell_id);
    }
    Json base = Json::array();
    for (const auto& cell : snapshot.base)
        base.push_back(json_detail::cell_value(cell));
    Json calls = Json::array();
    for (const auto& call : snapshot.calls)
        calls.push_back(Json{{"ordinal", call.ordinal},
                             {"siteKey", call.site_key},
                             {"calleeKey", call.callee_key},
                             {"callerDelta", json_detail::delta(call.caller_delta, snapshot.layout)},
                             {"calleeEnter", json_detail::boundary_state(call.callee_enter)},
                             {"calleeLeave", json_detail::boundary_state(call.callee_leave)},
                             {"effect", json_detail::delta(call.effect, snapshot.layout)}});
    Json post_calls = Json::array();
    for (const auto& post_call : snapshot.post_calls)
        post_calls.push_back(Json{{"ordinal", post_call.ordinal},
                                  {"siteKey", post_call.site_key},
                                  {"schemaId", post_call.schema_id},
                                  {"instanceId", post_call.instance_id},
                                  {"state", json_detail::boundary_state(post_call.state)}});
    Json arguments = Json::array();
    for (const auto& binding : snapshot.arguments)
        arguments.push_back(json_detail::named_value(binding));
    Json document{{"format", snapshot.format},
                  {"version", snapshot.version},
                  {"targetKey", snapshot.target_key},
                  {"schemaId", snapshot.schema_id},
                  {"schemaFingerprint", snapshot.schema_fingerprint},
                  {"abi", Json{{"architecture", snapshot.abi.architecture},
                               {"pointerBytes", snapshot.abi.pointer_bytes},
                               {"byteOrder", json_detail::byte_order(snapshot.abi.byte_order)},
                               {"callingConvention", snapshot.abi.calling_convention}}},
                  {"assurance", Json{{"schemaCoverage", json_detail::coverage(snapshot.coverage)},
                                     {"concurrency", json_detail::concurrency(snapshot.concurrency)}}},
                  {"arguments", std::move(arguments)},
                  {"layout", Json{{"objects", std::move(objects)},
                                  {"aliases", std::move(aliases)},
                                  {"cells", std::move(layout_cells)},
                                  {"targetCells", std::move(target_cells)}}},
                  {"base", std::move(base)},
                  {"calls", std::move(calls)},
                  {"postCalls", std::move(post_calls)},
                  {"finalDelta", json_detail::delta(snapshot.final_delta, snapshot.layout)},
                  {"leave", json_detail::boundary_state(snapshot.leave)},
                  {"completion", "normal_return"}};
    // In-memory recorder tests can serialize a standalone record; persisted RPC artifacts always supply this link.
    if (relative_schema_path)
        document["schemaPath"] = *relative_schema_path;
    return document.dump(2) + "\n";
}

/// Serializes the complete prepared recording request beside a captured snapshot.
/// @param request Validated High-Pcode-derived target, callee, ABI, boundary, and memory-path descriptions.
/// @return Canonical indented JSON text that explains how every captured schema object is rooted and accessed.
/// @errors Returns invalid_argument if the request has no stable target/schema identity or duplicate schema IDs.
[[nodiscard]] core::Result<std::string> serialize_snapshot_recording_schema(
    const core::SnapshotRecordingRequest& request) {
    if (request.target_key.empty() || request.target.module.empty() || request.enter_schema_id.empty() ||
        request.leave_schema_id.empty() || request.abi.architecture.empty() ||
        request.abi.calling_convention.empty())
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Recording schema needs target, boundary, and ABI identities."));

    using json_detail::Json;
    Json schemas = Json::array();
    std::unordered_set<std::string> schema_ids;
    for (const auto& schema : request.schemas) {
        if (schema.schema_id.empty() || schema.fingerprint.empty() || !schema_ids.insert(schema.schema_id).second)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Recording schema IDs and fingerprints must be unique and nonempty."));
        Json objects = Json::array();
        for (const auto& object : schema.objects) {
            Json steps = Json::array();
            for (const auto& step : object.base.steps) {
                if (step.kind == core::SnapshotAddressStepKind::add_offset)
                    steps.push_back(Json{{"kind", "add_offset"}, {"offset", step.offset}});
                else
                    steps.push_back(Json{{"kind", "dereference_pointer"}});
            }
            Json extent;
            switch (object.extent_kind) {
                case core::SnapshotExtentKind::fixed:
                    extent = Json{{"kind", "fixed"}, {"bytes", object.fixed_bytes}};
                    break;
                case core::SnapshotExtentKind::count_binding:
                    extent = Json{{"kind", "count_binding"}, {"bindingId", object.count_binding_id},
                                  {"elementStride", object.element_stride},
                                  {"maximumElements", object.maximum_elements}};
                    break;
                case core::SnapshotExtentKind::configured_window:
                    extent = Json{{"kind", "configured_window"}, {"elementStride", object.element_stride},
                                  {"maximumElements", object.maximum_elements}};
                    break;
            }
            objects.push_back(Json{{"id", object.object_id},
                                   {"base", Json{{"root", json_detail::address_root(object.base.root)},
                                                  {"steps", std::move(steps)}}},
                                   {"extent", std::move(extent)},
                                   {"alignment", object.alignment},
                                   {"onNull", object.on_null == core::SnapshotNullPolicy::absent ? "absent" : "error"}});
        }
        Json bindings = Json::array();
        for (const auto& binding : schema.bindings) {
            Json location;
            if (binding.stack_pointer_offset)
                location = Json{{"kind", "stack"}, {"stackPointerOffset", *binding.stack_pointer_offset}};
            else
                location = Json{{"kind", "register"}, {"register", binding.register_name},
                                {"registerByteOffset", binding.register_byte_offset}};
            Json encoded{{"id", binding.binding_id}, {"role", binding.role}, {"typeId", binding.type_id},
                         {"width", binding.width}, {"encoding", json_detail::cell_encoding(binding.encoding)},
                         {"location", std::move(location)}};
            if (binding.argument_index)
                encoded["argumentIndex"] = *binding.argument_index;
            bindings.push_back(std::move(encoded));
        }
        Json cells = Json::array();
        for (const auto& cell : schema.cells) {
            Json repeat;
            switch (cell.count_kind) {
                case core::SnapshotCountKind::fixed:
                    repeat = Json{{"kind", "fixed"}, {"count", cell.fixed_count}};
                    break;
                case core::SnapshotCountKind::binding:
                    repeat = Json{{"kind", "binding"}, {"bindingId", cell.count_binding_id},
                                  {"maximumCount", cell.maximum_count}};
                    break;
                case core::SnapshotCountKind::configured:
                    repeat = Json{{"kind", "configured"}, {"maximumCount", cell.maximum_count}};
                    break;
            }
            cells.push_back(Json{{"id", cell.cell_id}, {"objectId", cell.object_id}, {"offset", cell.offset},
                                 {"elementWidth", cell.element_width},
                                 {"stride", cell.stride == 0U ? cell.element_width : cell.stride},
                                 {"repeat", std::move(repeat)},
                                 {"encoding", json_detail::cell_encoding(cell.encoding)},
                                 {"read", cell.read}, {"write", cell.write}});
        }
        schemas.push_back(Json{{"id", schema.schema_id}, {"fingerprint", schema.fingerprint},
                               {"phase", json_detail::observation_phase(schema.phase)},
                               {"objects", std::move(objects)}, {"bindings", std::move(bindings)},
                               {"cells", std::move(cells)}});
    }
    if (!schema_ids.contains(request.enter_schema_id) || !schema_ids.contains(request.leave_schema_id))
        return std::unexpected(core::Error::make(core::DiagnosticCode::resource_mismatch,
                                                 "Recording schema target boundary refers to a missing schema."));

    Json calls = Json::array();
    for (const auto& site : request.call_sites) {
        if (!site.post_call_schema_id.empty() && !schema_ids.contains(site.post_call_schema_id))
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_mismatch,
                                                     "Call site refers to a missing post-call capture schema."));
        Json encoded{{"id", site.site_key}, {"instruction", json_detail::address_selector(site.instruction)},
                     {"continuation", json_detail::address_selector(site.continuation)},
                     {"calleeKey", site.callee_key},
                     {"mode", site.mode == core::SnapshotCallMode::mock ? "mock" : "passthrough"}};
        if (!site.post_call_schema_id.empty())
            encoded["postCallSchemaId"] = site.post_call_schema_id;
        calls.push_back(std::move(encoded));
    }
    Json callees = Json::array();
    for (const auto& callee : request.callees) {
        if (!schema_ids.contains(callee.enter_schema_id) || !schema_ids.contains(callee.leave_schema_id))
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_mismatch,
                                                     "Recording schema callee refers to a missing boundary schema."));
        callees.push_back(Json{{"key", callee.callee_key}, {"identity", json_detail::address_selector(callee.identity)},
                               {"enterSchemaId", callee.enter_schema_id},
                               {"leaveSchemaId", callee.leave_schema_id}});
    }
    Json returns = Json::array();
    for (const auto& site : request.return_sites)
        returns.push_back(json_detail::address_selector(site));

    Json document{{"format", "recode.snapshot_recording_schema"}, {"version", 1},
                  {"target", Json{{"key", request.target_key},
                                  {"identity", json_detail::address_selector(request.target)},
                                  {"enterSchemaId", request.enter_schema_id},
                                  {"leaveSchemaId", request.leave_schema_id}}},
                  {"abi", Json{{"architecture", request.abi.architecture},
                               {"pointerBytes", request.abi.pointer_bytes},
                               {"byteOrder", json_detail::byte_order(request.abi.byte_order)},
                               {"callingConvention", request.abi.calling_convention},
                               {"stackPointerRegister", request.abi.stack_pointer_register}}},
                  {"limits", Json{{"defaultArrayElements", request.limits.default_array_elements},
                                  {"maximumMemoryBytes", request.limits.maximum_memory_bytes},
                                  {"maximumObjects", request.limits.maximum_objects},
                                  {"maximumCalls", request.limits.maximum_calls},
                                  {"maximumPathSteps", request.limits.maximum_path_steps}}},
                  {"schemas", std::move(schemas)}, {"callSites", std::move(calls)},
                  {"callees", std::move(callees)}, {"returnSites", std::move(returns)}};
    return document.dump(2) + "\n";
}

} // namespace recode::services::test_snapshots
