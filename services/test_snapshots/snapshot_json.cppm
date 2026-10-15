// Module purpose: This module owns the version-one JSON boundary for provider-independent snapshot artifacts.
// It serializes normalized snapshot observations and prepared recording routes, and parses user-selected recording
// schemas back into validated typed requests before the recorder starts a debugger provider. Stable object identities,
// exact value bits, and deterministic field ordering are preserved while process addresses and trace data stay private.
module;

#include <nlohmann/json.hpp>

export module recode.service.test_snapshots.snapshot_json;

import std;
import recode.core;
import recode.service.test_snapshots.schema_binder;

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

namespace recording_schema_parse_detail {
using Json = json_detail::Json;

/// Enforces the published schema's closed-object rule before a custom file enters the recorder.
/// @param value JSON value that must be one object at this schema level.
/// @param required Required field names for the selected object kind.
/// @param optional Optional field names accepted for the selected object kind.
/// @throws std::invalid_argument When a required key is absent or an unknown key is present.
void require_keys(const Json& value, std::initializer_list<std::string_view> required,
                 std::initializer_list<std::string_view> optional = {}) {
    if (!value.is_object())
        throw std::invalid_argument("schema member must be a JSON object");
    for (const auto key : required) {
        if (!value.contains(key))
            throw std::invalid_argument("schema object is missing required field '" + std::string{key} + "'");
    }
    for (const auto& [key, unused] : value.items()) {
        static_cast<void>(unused);
        const auto accepted = [&](std::string_view candidate) { return candidate == key; };
        if (std::ranges::none_of(required, accepted) && std::ranges::none_of(optional, accepted))
            throw std::invalid_argument("schema object contains unknown field '" + key + "'");
    }
}

/// Decodes a module-qualified symbol or RVA without accepting ambiguous selectors.
/// @param value JSON selector object from the recording schema.
/// @return Address-free selector used by the provider-independent recorder.
/// @throws std::invalid_argument When the selector is incomplete or names both forms of identity.
[[nodiscard]] core::SnapshotAddressSelector selector(const Json& value) {
    require_keys(value, {"module"}, {"symbol", "relativeAddress"});
    core::SnapshotAddressSelector result;
    result.module = value.at("module").get<std::string>();
    if (value.contains("symbol"))
        result.symbol = value.at("symbol").get<std::string>();
    if (value.contains("relativeAddress"))
        result.relative_address = value.at("relativeAddress").get<std::uint64_t>();
    if (result.symbol.empty() == !result.relative_address.has_value())
        throw std::invalid_argument("selector must contain exactly one nonempty symbol or relativeAddress");
    return result;
}

/// Decodes one register, module, or previously bound-object root for an address expression.
/// @param value JSON root object from a prepared capture object.
/// @return Typed root preserving the exact stable address source.
/// @throws std::invalid_argument When the selected root kind has invalid fields or is unknown.
[[nodiscard]] core::SnapshotAddressRoot address_root(const Json& value) {
    if (!value.is_object() || !value.contains("kind"))
        throw std::invalid_argument("address root must declare its kind");
    const auto kind = value.at("kind").get<std::string>();
    core::SnapshotAddressRoot result;
    if (kind == "register") {
        require_keys(value, {"kind", "register"});
        result.kind = core::SnapshotAddressRootKind::register_value;
        result.register_name = value.at("register").get<std::string>();
    } else if (kind == "module_symbol") {
        require_keys(value, {"kind", "module"}, {"symbol", "relativeAddress"});
        result.kind = core::SnapshotAddressRootKind::module_symbol;
        result.module = value.at("module").get<std::string>();
        if (value.contains("symbol"))
            result.symbol = value.at("symbol").get<std::string>();
        if (value.contains("relativeAddress"))
            result.relative_address = value.at("relativeAddress").get<std::uint64_t>();
        if (result.symbol.empty() == !result.relative_address.has_value())
            throw std::invalid_argument("module root must contain exactly one nonempty symbol or relativeAddress");
    } else if (kind == "bound_object") {
        require_keys(value, {"kind", "schemaId", "objectId"});
        result.kind = core::SnapshotAddressRootKind::bound_object;
        result.schema_id = value.at("schemaId").get<std::string>();
        result.object_id = value.at("objectId").get<std::string>();
    } else {
        throw std::invalid_argument("address root kind must be register, module_symbol, or bound_object");
    }
    return result;
}

/// Decodes one memory address transformation while preserving its signed constant offset.
/// @param value JSON address step selected by an object route.
/// @return Typed add-offset or pointer-dereference operation.
/// @throws std::invalid_argument When the step has an unknown kind or unrelated fields.
[[nodiscard]] core::SnapshotAddressStep address_step(const Json& value) {
    if (!value.is_object() || !value.contains("kind"))
        throw std::invalid_argument("address step must declare its kind");
    const auto kind = value.at("kind").get<std::string>();
    if (kind == "add_offset") {
        require_keys(value, {"kind", "offset"});
        return {core::SnapshotAddressStepKind::add_offset, value.at("offset").get<std::int64_t>()};
    }
    if (kind == "dereference_pointer") {
        require_keys(value, {"kind"});
        return {core::SnapshotAddressStepKind::dereference_pointer, 0};
    }
    throw std::invalid_argument("address step kind must be add_offset or dereference_pointer");
}

/// Decodes an explicit memory extent and its configured fallback limits.
/// @param value JSON extent variant from an object schema.
/// @return Typed fixed, count-bound, or configured-window extent.
/// @throws std::invalid_argument When an extent variant is unknown or incomplete.
[[nodiscard]] core::SnapshotObjectSchema parse_object(const Json& value) {
    require_keys(value, {"id", "base", "extent", "alignment", "onNull"});
    core::SnapshotObjectSchema result;
    result.object_id = value.at("id").get<std::string>();
    const auto& base = value.at("base");
    require_keys(base, {"root", "steps"});
    result.base.root = address_root(base.at("root"));
    for (const auto& step : base.at("steps"))
        result.base.steps.push_back(address_step(step));

    const auto& extent = value.at("extent");
    if (!extent.is_object() || !extent.contains("kind"))
        throw std::invalid_argument("object extent must declare its kind");
    const auto extent_kind = extent.at("kind").get<std::string>();
    if (extent_kind == "fixed") {
        require_keys(extent, {"kind", "bytes"});
        result.extent_kind = core::SnapshotExtentKind::fixed;
        result.fixed_bytes = extent.at("bytes").get<std::uint64_t>();
    } else if (extent_kind == "count_binding") {
        require_keys(extent, {"kind", "bindingId", "elementStride", "maximumElements"});
        result.extent_kind = core::SnapshotExtentKind::count_binding;
        result.count_binding_id = extent.at("bindingId").get<std::string>();
        result.element_stride = extent.at("elementStride").get<std::uint32_t>();
        result.maximum_elements = extent.at("maximumElements").get<std::uint32_t>();
    } else if (extent_kind == "configured_window") {
        require_keys(extent, {"kind", "elementStride", "maximumElements"});
        result.extent_kind = core::SnapshotExtentKind::configured_window;
        result.element_stride = extent.at("elementStride").get<std::uint32_t>();
        result.maximum_elements = extent.at("maximumElements").get<std::uint32_t>();
    } else {
        throw std::invalid_argument("object extent kind must be fixed, count_binding, or configured_window");
    }
    result.alignment = value.at("alignment").get<std::uint32_t>();
    const auto null_policy = value.at("onNull").get<std::string>();
    if (null_policy == "error")
        result.on_null = core::SnapshotNullPolicy::error;
    else if (null_policy == "absent")
        result.on_null = core::SnapshotNullPolicy::absent;
    else
        throw std::invalid_argument("object onNull must be error or absent");
    return result;
}

/// Decodes one register/stack ABI binding with its exact byte slice and normalization policy.
/// @param value JSON binding object from a capture schema.
/// @return Typed binding consumed at the declared observation boundary.
/// @throws std::invalid_argument When storage location or encoding is malformed.
[[nodiscard]] core::SnapshotBindingSchema parse_binding(const Json& value) {
    require_keys(value, {"id", "role", "typeId", "width", "encoding", "location"}, {"argumentIndex"});
    core::SnapshotBindingSchema result;
    result.binding_id = value.at("id").get<std::string>();
    result.role = value.at("role").get<std::string>();
    result.type_id = value.at("typeId").get<std::string>();
    result.width = value.at("width").get<std::uint32_t>();
    if (value.contains("argumentIndex"))
        result.argument_index = value.at("argumentIndex").get<std::uint32_t>();
    const auto encoding = value.at("encoding").get<std::string>();
    if (encoding == "bytes")
        result.encoding = core::SnapshotCellEncoding::bytes;
    else if (encoding == "data_pointer")
        result.encoding = core::SnapshotCellEncoding::data_pointer;
    else if (encoding == "code_pointer")
        result.encoding = core::SnapshotCellEncoding::code_pointer;
    else if (encoding == "address_or_bytes")
        result.encoding = core::SnapshotCellEncoding::address_or_bytes;
    else
        throw std::invalid_argument("binding encoding is unknown");

    const auto& location = value.at("location");
    if (!location.is_object() || !location.contains("kind"))
        throw std::invalid_argument("binding location must declare its kind");
    const auto location_kind = location.at("kind").get<std::string>();
    if (location_kind == "register") {
        require_keys(location, {"kind", "register", "registerByteOffset"});
        result.register_name = location.at("register").get<std::string>();
        result.register_byte_offset = location.at("registerByteOffset").get<std::uint32_t>();
    } else if (location_kind == "stack") {
        require_keys(location, {"kind", "stackPointerOffset"});
        result.stack_pointer_offset = location.at("stackPointerOffset").get<std::int64_t>();
    } else {
        throw std::invalid_argument("binding location kind must be register or stack");
    }
    return result;
}

/// Decodes one memory cell, including its fixed, binding-derived, or configured repetition rule.
/// @param value JSON cell object from a capture schema.
/// @return Typed memory cell with explicit read/write semantics.
/// @throws std::invalid_argument When repeat or encoding values are malformed.
[[nodiscard]] core::SnapshotCellSchema parse_cell(const Json& value) {
    require_keys(value, {"id", "objectId", "offset", "elementWidth", "stride", "repeat", "encoding", "read",
                         "write"});
    core::SnapshotCellSchema result;
    result.cell_id = value.at("id").get<std::string>();
    result.object_id = value.at("objectId").get<std::string>();
    result.offset = value.at("offset").get<std::uint64_t>();
    result.element_width = value.at("elementWidth").get<std::uint32_t>();
    result.stride = value.at("stride").get<std::uint32_t>();
    result.read = value.at("read").get<bool>();
    result.write = value.at("write").get<bool>();
    const auto encoding = value.at("encoding").get<std::string>();
    if (encoding == "bytes")
        result.encoding = core::SnapshotCellEncoding::bytes;
    else if (encoding == "data_pointer")
        result.encoding = core::SnapshotCellEncoding::data_pointer;
    else if (encoding == "code_pointer")
        result.encoding = core::SnapshotCellEncoding::code_pointer;
    else if (encoding == "address_or_bytes")
        result.encoding = core::SnapshotCellEncoding::address_or_bytes;
    else
        throw std::invalid_argument("cell encoding is unknown");

    const auto& repeat = value.at("repeat");
    if (!repeat.is_object() || !repeat.contains("kind"))
        throw std::invalid_argument("cell repeat rule must declare its kind");
    const auto repeat_kind = repeat.at("kind").get<std::string>();
    if (repeat_kind == "fixed") {
        require_keys(repeat, {"kind", "count"});
        result.count_kind = core::SnapshotCountKind::fixed;
        result.fixed_count = repeat.at("count").get<std::uint32_t>();
    } else if (repeat_kind == "binding") {
        require_keys(repeat, {"kind", "bindingId", "maximumCount"});
        result.count_kind = core::SnapshotCountKind::binding;
        result.count_binding_id = repeat.at("bindingId").get<std::string>();
        result.maximum_count = repeat.at("maximumCount").get<std::uint32_t>();
    } else if (repeat_kind == "configured") {
        require_keys(repeat, {"kind", "maximumCount"});
        result.count_kind = core::SnapshotCountKind::configured;
        result.maximum_count = repeat.at("maximumCount").get<std::uint32_t>();
    } else {
        throw std::invalid_argument("cell repeat kind must be fixed, binding, or configured");
    }
    return result;
}

/// Decodes one capture boundary and all of its object, binding, and memory-cell declarations.
/// @param value JSON capture schema from the version-one recording document.
/// @return Typed schema preserving array order for deterministic recording output.
/// @throws std::invalid_argument When the phase or any declared collection is malformed.
[[nodiscard]] core::SnapshotCaptureSchema parse_capture_schema(const Json& value) {
    require_keys(value, {"id", "fingerprint", "phase", "objects", "bindings", "cells"});
    core::SnapshotCaptureSchema result;
    result.schema_id = value.at("id").get<std::string>();
    result.fingerprint = value.at("fingerprint").get<std::string>();
    const auto phase = value.at("phase").get<std::string>();
    if (phase == "target_enter")
        result.phase = core::SnapshotObservationPhase::target_enter;
    else if (phase == "before_call")
        result.phase = core::SnapshotObservationPhase::before_call;
    else if (phase == "after_call")
        result.phase = core::SnapshotObservationPhase::after_call;
    else if (phase == "target_leave")
        result.phase = core::SnapshotObservationPhase::target_leave;
    else
        throw std::invalid_argument("capture schema phase is unknown");
    for (const auto& object : value.at("objects"))
        result.objects.push_back(parse_object(object));
    for (const auto& binding : value.at("bindings"))
        result.bindings.push_back(parse_binding(binding));
    for (const auto& cell : value.at("cells"))
        result.cells.push_back(parse_cell(cell));
    return result;
}

/// Converts one schema file into the typed request accepted by the snapshot recorder.
/// @param source UTF-8 version-one recording schema document from the selected function's schemas directory.
/// @return Typed schema that has passed the same semantic binder used before provider execution.
/// @errors Returns invalid_argument for malformed JSON, unknown fields, unsupported variants, or invalid references.
[[nodiscard]] core::Result<core::SnapshotRecordingRequest> parse(std::string_view source) {
    try {
        const auto document = Json::parse(source);
        require_keys(document, {"format", "version", "target", "abi", "limits", "schemas", "callSites", "callees",
                                "returnSites"});
        if (document.at("format") != "recode.snapshot_recording_schema" || document.at("version") != 1)
            throw std::invalid_argument("format must be recode.snapshot_recording_schema version 1");

        core::SnapshotRecordingRequest request;
        const auto& target = document.at("target");
        require_keys(target, {"key", "identity", "enterSchemaId", "leaveSchemaId"});
        request.target_key = target.at("key").get<std::string>();
        request.target = selector(target.at("identity"));
        request.enter_schema_id = target.at("enterSchemaId").get<std::string>();
        request.leave_schema_id = target.at("leaveSchemaId").get<std::string>();

        const auto& abi = document.at("abi");
        require_keys(abi, {"architecture", "pointerBytes", "byteOrder", "callingConvention", "stackPointerRegister"});
        request.abi.architecture = abi.at("architecture").get<std::string>();
        request.abi.pointer_bytes = abi.at("pointerBytes").get<std::uint8_t>();
        request.abi.calling_convention = abi.at("callingConvention").get<std::string>();
        request.abi.stack_pointer_register = abi.at("stackPointerRegister").get<std::string>();
        const auto byte_order = abi.at("byteOrder").get<std::string>();
        if (byte_order == "little")
            request.abi.byte_order = core::debugger::ByteOrder::little;
        else if (byte_order == "big")
            request.abi.byte_order = core::debugger::ByteOrder::big;
        else
            throw std::invalid_argument("ABI byteOrder must be little or big");

        const auto& limits = document.at("limits");
        require_keys(limits, {"defaultArrayElements", "maximumMemoryBytes", "maximumObjects", "maximumCalls",
                              "maximumPathSteps"});
        request.limits.default_array_elements = limits.at("defaultArrayElements").get<std::uint32_t>();
        request.limits.maximum_memory_bytes = limits.at("maximumMemoryBytes").get<std::uint64_t>();
        request.limits.maximum_objects = limits.at("maximumObjects").get<std::uint32_t>();
        request.limits.maximum_calls = limits.at("maximumCalls").get<std::uint32_t>();
        request.limits.maximum_path_steps = limits.at("maximumPathSteps").get<std::uint32_t>();
        for (const auto& schema : document.at("schemas"))
            request.schemas.push_back(parse_capture_schema(schema));

        for (const auto& encoded : document.at("callSites")) {
            require_keys(encoded, {"id", "instruction", "continuation", "calleeKey", "mode"}, {"postCallSchemaId"});
            core::SnapshotCallSiteSchema site;
            site.site_key = encoded.at("id").get<std::string>();
            site.instruction = selector(encoded.at("instruction"));
            site.continuation = selector(encoded.at("continuation"));
            site.callee_key = encoded.at("calleeKey").get<std::string>();
            if (encoded.contains("postCallSchemaId"))
                site.post_call_schema_id = encoded.at("postCallSchemaId").get<std::string>();
            const auto mode = encoded.at("mode").get<std::string>();
            if (mode == "mock")
                site.mode = core::SnapshotCallMode::mock;
            else if (mode == "passthrough")
                site.mode = core::SnapshotCallMode::passthrough;
            else
                throw std::invalid_argument("call mode must be mock or passthrough");
            request.call_sites.push_back(std::move(site));
        }
        for (const auto& encoded : document.at("callees")) {
            require_keys(encoded, {"key", "identity", "enterSchemaId", "leaveSchemaId"});
            request.callees.push_back(core::SnapshotCalleeSchema{
                encoded.at("key").get<std::string>(), selector(encoded.at("identity")),
                encoded.at("enterSchemaId").get<std::string>(), encoded.at("leaveSchemaId").get<std::string>()});
        }
        for (const auto& site : document.at("returnSites"))
            request.return_sites.push_back(selector(site));

        const auto validation = validate_snapshot_request(request);
        if (!validation)
            return std::unexpected(validation.error());
        return request;
    } catch (const std::exception& error) {
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::invalid_argument,
            std::string{"Snapshot recording schema is invalid: "} + error.what(),
            "Repair the selected version-one recording schema and retry snapshot creation."));
    }
}
} // namespace recording_schema_parse_detail

/// Parses a user-editable recording schema and validates all recorder invariants before TTD replay starts.
/// @param source Complete UTF-8 schema document selected from `build/tests/snapshots/schemas`.
/// @return Typed request safe to pass to the provider-independent snapshot service.
/// @errors Returns invalid_argument when JSON shape, enum values, closed-object keys, or schema relationships fail.
[[nodiscard]] core::Result<core::SnapshotRecordingRequest> parse_snapshot_recording_schema(std::string_view source) {
    return recording_schema_parse_detail::parse(source);
}

} // namespace recode::services::test_snapshots
