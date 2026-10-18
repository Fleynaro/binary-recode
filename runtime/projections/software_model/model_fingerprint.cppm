// Module purpose: This module fingerprints exact immutable project-query rows and complete model collections for
// analyzer currentness checks. It serializes query-visible fields with bounded length framing so unrelated project
// commits do not invalidate a read, while row absence, collection membership, and meaningful content changes remain
// distinguishable.
export module recode.runtime.projections.software_model.model_fingerprint;

import std;
import recode.core;
import recode.core.contracts.project_query;

namespace recode::runtime::projections::software_model {

namespace core = recode::core;
namespace contracts = recode::core::contracts;

namespace {

/// Caps the canonical representation of one exact row so a malformed or oversized model cannot exhaust memory.
constexpr std::size_t maximum_row_fingerprint_bytes{256U * 1024U};

/// Bounds whole-collection scans so an analyzer cannot pin unbounded state during freshness validation.
constexpr std::size_t maximum_enumeration_rows{contracts::maximum_project_model_enumeration_rows};

/// Caps the total canonical bytes hashed for one complete project-model collection.
constexpr std::size_t maximum_enumeration_fingerprint_bytes{16U * 1024U * 1024U};

/// Appends one unambiguous length-framed value within the exact-row fingerprint budget.
/// @param output Canonical byte sequence being built.
/// @param value Exact field bytes to append.
/// @return True when the component fit the bounded representation.
[[nodiscard]] bool append(std::string& output, std::string_view value) {
    if (output.size() > maximum_row_fingerprint_bytes || value.size() > maximum_row_fingerprint_bytes - output.size())
        return false;
    const auto length = std::to_string(value.size());
    if (length.size() + 1U > maximum_row_fingerprint_bytes - output.size() - value.size())
        return false;
    output += length;
    output.push_back(':');
    output.append(value);
    return true;
}

/// Appends a named scalar field to make the canonical schema auditable and migration-safe.
/// @param output Canonical byte sequence being built.
/// @param name Stable field name within the versioned row schema.
/// @param value Exact field value to append.
/// @return True when both framed components fit the bounded representation.
[[nodiscard]] bool field(std::string& output, std::string_view name, std::string_view value) {
    return append(output, name) && append(output, value);
}

/// Appends an unsigned number without locale-dependent formatting.
/// @param output Canonical byte sequence being built.
/// @param name Stable field name within the versioned row schema.
/// @param value Number whose full decimal spelling participates in the token.
/// @return True when the field fits the bounded representation.
[[nodiscard]] bool number_field(std::string& output, std::string_view name, std::uint64_t value) {
    return field(output, name, std::to_string(value));
}

/// Appends an address with its address-space identity so equal offsets in different spaces stay distinct.
/// @param output Canonical byte sequence being built.
/// @param prefix Stable field prefix for this address value.
/// @param address Space-aware address to append.
/// @return True when both address components fit the bounded representation.
[[nodiscard]] bool address_fields(std::string& output, std::string_view prefix, const core::Address& address) {
    const auto space_name = std::string{prefix} + ".space";
    const auto offset_name = std::string{prefix} + ".offset";
    return field(output, space_name, address.space.name()) && number_field(output, offset_name, address.offset);
}

/// Creates an address row key whose lexical order matches the core space/offset ordering.
/// @param address Exact named-space address used as the function or instruction row identity.
/// @return Stable ordering key, or an empty key for an unnamed address space.
[[nodiscard]] std::string address_identity(const core::Address& address) {
    if (address.space.empty())
        return {};
    auto offset = std::to_string(address.offset);
    std::string identity{address.space.name()};
    identity.push_back('\0');
    identity.append(20U - offset.size(), '0');
    identity += offset;
    return identity;
}

/// Appends one storage location, including both its named space and byte width.
/// @param output Canonical byte sequence being built.
/// @param prefix Stable field prefix for this storage location.
/// @param storage ABI or p-code storage being serialized.
/// @return True when the complete storage identity fits the bounded representation.
[[nodiscard]] bool storage_fields(std::string& output, std::string_view prefix, const core::StorageLocation& storage) {
    const auto space_name = std::string{prefix} + ".space";
    const auto offset_name = std::string{prefix} + ".offset";
    const auto size_name = std::string{prefix} + ".size";
    return field(output, space_name, storage.space.name()) && number_field(output, offset_name, storage.offset) &&
           number_field(output, size_name, storage.size);
}

/// Appends an optional grouped storage value while preserving the distinction between absent and empty storage.
/// @param output Canonical byte sequence being built.
/// @param prefix Stable field prefix for this optional value.
/// @param storage Optional group of storage pieces.
/// @return True when the complete optional storage value fits the bounded representation.
[[nodiscard]] bool variable_storage_fields(std::string& output, std::string_view prefix,
                                           const std::optional<core::VariableStorage>& storage) {
    if (!field(output, std::string{prefix} + ".present", storage ? "1" : "0"))
        return false;
    if (!storage)
        return true;
    if (!number_field(output, std::string{prefix} + ".count", storage->pieces.size()))
        return false;
    for (std::size_t index = 0; index < storage->pieces.size(); ++index)
        if (!storage_fields(output, std::string{prefix} + ".piece." + std::to_string(index), storage->pieces[index]))
            return false;
    return true;
}

/// Appends a function signature, including ABI storage and ordered parameter metadata.
/// @param output Canonical byte sequence being built.
/// @param signature Complete function signature visible through the project query.
/// @return True when the signature fits the bounded row representation.
[[nodiscard]] bool signature_fields(std::string& output, const core::FunctionSignature& signature) {
    if (!field(output, "signature.present", "1") || !field(output, "signature.comment", signature.comment) ||
        !field(output, "signature.return_type", signature.return_type.value()) ||
        !field(output, "signature.calling_convention", signature.calling_convention.name) ||
        !field(output, "signature.compiler_spec", signature.calling_convention.compiler_spec_id) ||
        !field(output, "signature.variadic", signature.variadic ? "1" : "0") ||
        !field(output, "signature.no_return", signature.no_return ? "1" : "0") ||
        !field(output, "signature.inline", signature.inline_hint ? "1" : "0") ||
        !field(output, "signature.this_call", signature.this_call ? "1" : "0") ||
        !field(output, "signature.source", signature.source) ||
        !number_field(output, "signature.return_storage.count", signature.return_storage.size()))
        return false;
    for (std::size_t index = 0; index < signature.return_storage.size(); ++index)
        if (!storage_fields(output, "signature.return_storage." + std::to_string(index),
                            signature.return_storage[index]))
            return false;
    if (!number_field(output, "signature.parameter.count", signature.parameters.size()))
        return false;
    for (std::size_t index = 0; index < signature.parameters.size(); ++index) {
        const auto prefix = "signature.parameter." + std::to_string(index);
        const auto& parameter = signature.parameters[index];
        if (!field(output, prefix + ".name", parameter.name) ||
            !field(output, prefix + ".type", parameter.type.value()) || !field(output, prefix + ".id", parameter.id) ||
            !number_field(output, prefix + ".ordinal", parameter.ordinal) ||
            !field(output, prefix + ".indirect", parameter.indirect ? "1" : "0") ||
            !field(output, prefix + ".comment", parameter.comment) ||
            !number_field(output, prefix + ".storage.count", parameter.storage.size()))
            return false;
        for (std::size_t piece = 0; piece < parameter.storage.size(); ++piece)
            if (!storage_fields(output, prefix + ".storage." + std::to_string(piece), parameter.storage[piece]))
                return false;
    }
    return true;
}

/// Appends all fields exposed by an exact function-entry query, including currently defaulted extension fields.
/// @param output Canonical byte sequence being built.
/// @param function Function snapshot returned for the requested entry.
/// @return True when the complete function row fits the bounded representation.
[[nodiscard]] bool function_fields(std::string& output, const core::FunctionSnapshot& function) {
    if (!field(output, "function.entity", function.key.entity.value()) ||
        !address_fields(output, "function.entry", function.key.entry) ||
        !field(output, "function.name", function.name) ||
        !field(output, "function.namespace", function.namespace_name) ||
        !field(output, "function.analysis_status", function.analysis_status) ||
        !field(output, "function.no_return", function.no_return ? "1" : "0") ||
        !field(output, "function.external", function.external ? "1" : "0") ||
        !number_field(output, "function.external_state", std::to_underlying(function.external_state)) ||
        !field(output, "function.source", function.source) ||
        !number_field(output, "function.thunk_target_state", std::to_underlying(function.thunk_target_state)) ||
        !number_field(output, "function.signature_state", std::to_underlying(function.signature_state)) ||
        !number_field(output, "function.variables_state", std::to_underlying(function.variables_state)) ||
        !number_field(output, "function.body.range_count", function.body.ranges().size()))
        return false;
    for (std::size_t index = 0; index < function.body.ranges().size(); ++index) {
        const auto prefix = "function.body.range." + std::to_string(index);
        const auto& range = function.body.ranges()[index];
        if (!address_fields(output, prefix + ".start", range.start) ||
            !address_fields(output, prefix + ".end", range.end))
            return false;
    }
    // Instruction membership is derived from the listing and body ranges, so it must not affect durable query identity.
    if (!number_field(output, "function.block.count", function.blocks.size()))
        return false;
    for (std::size_t index = 0; index < function.blocks.size(); ++index) {
        const auto prefix = "function.block." + std::to_string(index);
        const auto& block = function.blocks[index];
        if (!field(output, prefix + ".id", block.id.value()) ||
            !number_field(output, prefix + ".kind", std::to_underlying(block.kind)) ||
            !number_field(output, prefix + ".range_count", block.ranges.ranges().size()))
            return false;
        for (std::size_t range_index = 0; range_index < block.ranges.ranges().size(); ++range_index) {
            const auto range_prefix = prefix + ".range." + std::to_string(range_index);
            const auto& range = block.ranges.ranges()[range_index];
            if (!address_fields(output, range_prefix + ".start", range.start) ||
                !address_fields(output, range_prefix + ".end", range.end))
                return false;
        }
        if (!number_field(output, prefix + ".successor_count", block.successors.size()))
            return false;
        for (std::size_t item = 0; item < block.successors.size(); ++item)
            if (!field(output, prefix + ".successor." + std::to_string(item), block.successors[item].value()))
                return false;
        if (!number_field(output, prefix + ".predecessor_count", block.predecessors.size()))
            return false;
        for (std::size_t item = 0; item < block.predecessors.size(); ++item)
            if (!field(output, prefix + ".predecessor." + std::to_string(item), block.predecessors[item].value()))
                return false;
    }
    if (!field(output, "function.thunk_target.present", function.thunk_target ? "1" : "0"))
        return false;
    if (function.thunk_target &&
        (!field(output, "function.thunk_target.entity", function.thunk_target->entity.value()) ||
         !address_fields(output, "function.thunk_target.entry", function.thunk_target->entry)))
        return false;
    if (!variable_storage_fields(output, "function.stack_frame", function.stack_frame) ||
        !number_field(output, "function.stack_frame.state", std::to_underlying(function.stack_frame_state)) ||
        !field(output, "function.signature.present", function.signature ? "1" : "0"))
        return false;
    if (function.signature && !signature_fields(output, *function.signature))
        return false;
    if (!number_field(output, "function.variable.count", function.variables.size()))
        return false;
    for (std::size_t index = 0; index < function.variables.size(); ++index) {
        const auto prefix = "function.variable." + std::to_string(index);
        const auto& variable = function.variables[index];
        if (!field(output, prefix + ".id", variable.id.value()) || !field(output, prefix + ".name", variable.name) ||
            !number_field(output, prefix + ".name_state", std::to_underlying(variable.name_state)) ||
            !field(output, prefix + ".type", variable.type.value()) ||
            !number_field(output, prefix + ".type_state", std::to_underlying(variable.type_state)) ||
            !field(output, prefix + ".source", variable.source) ||
            !field(output, prefix + ".isolated", variable.isolated ? "1" : "0") ||
            !field(output, prefix + ".committed", variable.committed ? "1" : "0") ||
            !number_field(output, prefix + ".storage_state", std::to_underlying(variable.storage_state)) ||
            !number_field(output, prefix + ".live_ranges_state", std::to_underlying(variable.live_ranges_state)) ||
            !field(output, prefix + ".first_use.present", variable.first_use_address ? "1" : "0") ||
            !number_field(output, prefix + ".storage.count", variable.storage.pieces.size()))
            return false;
        if (variable.first_use_address &&
            !number_field(output, prefix + ".first_use", *variable.first_use_address))
            return false;
        for (std::size_t piece = 0; piece < variable.storage.pieces.size(); ++piece)
            if (!storage_fields(output, prefix + ".storage." + std::to_string(piece), variable.storage.pieces[piece]))
                return false;
        if (!number_field(output, prefix + ".live_range.count", variable.live_ranges.size()))
            return false;
        for (std::size_t range_index = 0; range_index < variable.live_ranges.size(); ++range_index) {
            const auto range_prefix = prefix + ".live_range." + std::to_string(range_index);
            if (!address_fields(output, range_prefix + ".start", variable.live_ranges[range_index].start) ||
                !address_fields(output, range_prefix + ".end", variable.live_ranges[range_index].end))
                return false;
        }
    }
    return true;
}

/// Appends every stored instruction field, including operand objects, flow targets, and p-code metadata.
/// @param output Canonical byte sequence being built.
/// @param instruction Instruction snapshot returned for the requested address.
/// @return True when the complete instruction row fits the bounded representation.
[[nodiscard]] bool instruction_fields(std::string& output, const core::Instruction& instruction) {
    if (!field(output, "instruction.entity", instruction.key.entity.value()) ||
        !address_fields(output, "instruction.address", instruction.key.address) ||
        !number_field(output, "instruction.length", instruction.length) ||
        !field(output, "instruction.mnemonic", instruction.mnemonic) ||
        !field(output, "instruction.assembly", instruction.assembly) ||
        !field(output, "instruction.architecture", instruction.architecture) ||
        !field(output, "instruction.provenance", instruction.provenance) ||
        !number_field(output, "instruction.byte_count", instruction.bytes.values().size()))
        return false;
    for (std::size_t index = 0; index < instruction.bytes.values().size(); ++index)
        if (!number_field(output, "instruction.byte." + std::to_string(index), instruction.bytes.values()[index]))
            return false;
    if (!number_field(output, "instruction.mask_count", instruction.instruction_mask.size()))
        return false;
    for (std::size_t index = 0; index < instruction.instruction_mask.size(); ++index)
        if (!number_field(output, "instruction.mask." + std::to_string(index), instruction.instruction_mask[index]))
            return false;
    if (!number_field(output, "instruction.operand_count", instruction.operands.size()))
        return false;
    for (std::size_t index = 0; index < instruction.operands.size(); ++index) {
        const auto prefix = "instruction.operand." + std::to_string(index);
        const auto& operand = instruction.operands[index];
        if (!field(output, prefix + ".text", operand.text) ||
            !number_field(output, prefix + ".kind", std::to_underlying(operand.kind)) ||
            !field(output, prefix + ".scalar.present", operand.scalar ? "1" : "0"))
            return false;
        if (operand.scalar && (!number_field(output, prefix + ".scalar.value", operand.scalar->value) ||
                               !number_field(output, prefix + ".scalar.width", operand.scalar->bit_width) ||
                               !field(output, prefix + ".scalar.signed", operand.scalar->signed_value ? "1" : "0") ||
                               !field(output, prefix + ".scalar.address", operand.scalar->address_value ? "1" : "0") ||
                               !field(output, prefix + ".scalar.relocated", operand.scalar->relocated ? "1" : "0")))
            return false;
        if (!field(output, prefix + ".address.present", operand.address ? "1" : "0"))
            return false;
        if (operand.address && !address_fields(output, prefix + ".address", *operand.address))
            return false;
        if (!field(output, prefix + ".register.present", operand.register_value ? "1" : "0"))
            return false;
        if (operand.register_value) {
            const auto& reg = *operand.register_value;
            if (!field(output, prefix + ".register.name", reg.name) ||
                !field(output, prefix + ".register.display", reg.display_name) ||
                !field(output, prefix + ".register.parent.present", reg.parent ? "1" : "0"))
                return false;
            if (reg.parent && !field(output, prefix + ".register.parent", *reg.parent))
                return false;
            if (!number_field(output, prefix + ".register.bit_offset", reg.bit_offset) ||
                !number_field(output, prefix + ".register.bit_size", reg.bit_size) ||
                !storage_fields(output, prefix + ".register.storage", reg.storage))
                return false;
        }
        if (!number_field(output, prefix + ".mask_count", operand.value_mask.size()))
            return false;
        for (std::size_t mask_index = 0; mask_index < operand.value_mask.size(); ++mask_index)
            if (!number_field(output, prefix + ".mask." + std::to_string(mask_index), operand.value_mask[mask_index]))
                return false;
        if (!number_field(output, prefix + ".object_count", operand.objects.size()))
            return false;
        for (std::size_t object_index = 0; object_index < operand.objects.size(); ++object_index) {
            const auto object_prefix = prefix + ".object." + std::to_string(object_index);
            const auto& object = operand.objects[object_index];
            if (!number_field(output, object_prefix + ".kind", std::to_underlying(object.kind)) ||
                !field(output, object_prefix + ".value", std::to_string(object.value)) ||
                !field(output, object_prefix + ".whole", object.whole_scalar ? "1" : "0") ||
                !field(output, object_prefix + ".address", object.address_scalar ? "1" : "0") ||
                !field(output, object_prefix + ".relocated", object.relocated ? "1" : "0"))
                return false;
        }
    }
    if (!number_field(output, "instruction.flow.kind", std::to_underlying(instruction.flow.kind)) ||
        !field(output, "instruction.flow.fallthrough", instruction.flow.has_fallthrough ? "1" : "0") ||
        !field(output, "instruction.flow.terminal", instruction.flow.terminal ? "1" : "0") ||
        !field(output, "instruction.flow.target.present", instruction.flow.target ? "1" : "0"))
        return false;
    if (instruction.flow.target && !address_fields(output, "instruction.flow.target", *instruction.flow.target))
        return false;
    if (!field(output, "instruction.flow.indirect.present", instruction.flow.indirect_target ? "1" : "0"))
        return false;
    if (instruction.flow.indirect_target &&
        !storage_fields(output, "instruction.flow.indirect", *instruction.flow.indirect_target))
        return false;
    if (!address_fields(output, "instruction.pcode.address", instruction.pcode.instruction) ||
        !number_field(output, "instruction.pcode.operation_count", instruction.pcode.operations.size()))
        return false;
    for (std::size_t index = 0; index < instruction.pcode.operations.size(); ++index) {
        const auto prefix = "instruction.pcode.operation." + std::to_string(index);
        const auto& operation = instruction.pcode.operations[index];
        if (!number_field(output, prefix + ".opcode", std::to_underlying(operation.opcode)) ||
            !field(output, prefix + ".output.present", operation.output ? "1" : "0"))
            return false;
        if (operation.output && !storage_fields(output, prefix + ".output", *operation.output))
            return false;
        if (!number_field(output, prefix + ".input_count", operation.inputs.size()))
            return false;
        for (std::size_t input = 0; input < operation.inputs.size(); ++input)
            if (!storage_fields(output, prefix + ".input." + std::to_string(input), operation.inputs[input]))
                return false;
        if (!field(output, prefix + ".memory_space.present", operation.memory_space ? "1" : "0"))
            return false;
        if (operation.memory_space && !field(output, prefix + ".memory_space", operation.memory_space->name()))
            return false;
        if (!number_field(output, prefix + ".sequence", operation.sequence_index) ||
            !field(output, prefix + ".source_operand.present", operation.source_operand ? "1" : "0"))
            return false;
        if (operation.source_operand && !number_field(output, prefix + ".source_operand", *operation.source_operand))
            return false;
    }
    return true;
}

/// Appends every query-visible reference field so endpoint, operand, flow, or provenance edits stale the read.
/// @param output Canonical row bytes being built.
/// @param reference Reference returned by the exact source-address query.
/// @return True when the complete reference row fits the individual row budget.
[[nodiscard]] bool reference_fields(std::string& output, const core::Reference& reference) {
    if (!field(output, "reference.id", reference.id.value()) ||
        !address_fields(output, "reference.source", reference.source) ||
        !field(output, "reference.target.present", reference.target ? "1" : "0"))
        return false;
    if (reference.target && !address_fields(output, "reference.target", *reference.target))
        return false;
    if (!field(output, "reference.target_entity.present", reference.target_entity ? "1" : "0"))
        return false;
    if (reference.target_entity && !field(output, "reference.target_entity", reference.target_entity->value()))
        return false;
    if (!field(output, "reference.operand_index.present", reference.operand_index ? "1" : "0"))
        return false;
    if (reference.operand_index && !number_field(output, "reference.operand_index", *reference.operand_index))
        return false;
    if (!number_field(output, "reference.kind", std::to_underlying(reference.kind)) ||
        !number_field(output, "reference.access", std::to_underlying(reference.access)) ||
        !field(output, "reference.primary", reference.primary ? "1" : "0") ||
        !field(output, "reference.source_reference", reference.source_reference ? "1" : "0") ||
        !field(output, "reference.flow_override.present", reference.flow_override ? "1" : "0"))
        return false;
    if (reference.flow_override &&
        (!address_fields(output, "reference.flow_override.address", reference.flow_override->address) ||
         !field(output, "reference.flow_override.kind", reference.flow_override->kind) ||
         !field(output, "reference.flow_override.target.present", reference.flow_override->target ? "1" : "0")))
        return false;
    if (reference.flow_override && reference.flow_override->target &&
        !address_fields(output, "reference.flow_override.target", *reference.flow_override->target))
        return false;
    return field(output, "reference.stack_offset.present", reference.stack_offset ? "1" : "0") &&
           (!reference.stack_offset ||
            field(output, "reference.stack_offset", std::to_string(*reference.stack_offset))) &&
           field(output, "reference.external", reference.external ? "1" : "0") &&
           field(output, "reference.entry_point", reference.entry_point ? "1" : "0") &&
           field(output, "reference.provenance", reference.provenance);
}

/// Converts an oversized row into a bounded resource-limit diagnostic.
/// @return Error explaining that the exact row cannot be fingerprinted within the reviewed budget.
[[nodiscard]] core::Error row_too_large_error() {
    return core::Error::make(core::DiagnosticCode::resource_unavailable,
                             "Project-model row exceeds the currentness fingerprint size limit",
                             "Narrow the analyzer read to a smaller exact row or increase the reviewed row budget.");
}

/// Converts a collection that exceeds its reviewed row or byte budget into a fail-closed diagnostic.
/// @return Resource-limit error explaining that the analyzer must narrow its model read.
[[nodiscard]] core::Error enumeration_too_large_error() {
    return core::Error::make(
        core::DiagnosticCode::resource_unavailable, "Project-model enumeration exceeds its currentness resource budget",
        "Narrow the analyzer read to an exact row or smaller collection before publishing output.");
}

/// Appends one complete row to a collection fingerprint without borrowing the smaller single-row budget.
/// @param output Canonical collection bytes being built.
/// @param row Fully serialized, individually bounded project-model row.
/// @return True when the framed row fits the aggregate collection budget.
[[nodiscard]] bool append_enumeration_row(std::string& output, std::string_view row) {
    if (output.size() > maximum_enumeration_fingerprint_bytes ||
        row.size() > maximum_enumeration_fingerprint_bytes - output.size())
        return false;
    const auto length = std::to_string(row.size());
    if (length.size() + 1U > maximum_enumeration_fingerprint_bytes - output.size() - row.size())
        return false;
    output += length;
    output.push_back(':');
    output.append(row);
    return true;
}

/// Serializes all visible fields of a symbol row so a rename, type, or source-priority change stales a collection read.
/// @param output Canonical row bytes being built.
/// @param symbol Symbol returned by the pinned project query.
/// @return True when every field fits the individual row budget.
[[nodiscard]] bool symbol_fields(std::string& output, const core::Symbol& symbol) {
    if (!field(output, "symbol.id", symbol.id.value()) ||
        !field(output, "symbol.external_identity", symbol.external_identity) ||
        !field(output, "symbol.name", symbol.name) || !field(output, "symbol.namespace", symbol.namespace_name) ||
        !number_field(output, "symbol.kind", std::to_underlying(symbol.kind)) ||
        !field(output, "symbol.primary", symbol.primary ? "1" : "0") ||
        !number_field(output, "symbol.source", std::to_underlying(symbol.source)) ||
        !field(output, "symbol.source_priority", std::to_string(symbol.source_priority)) ||
        !field(output, "symbol.data_type.present", symbol.data_type ? "1" : "0") ||
        (symbol.data_type && !field(output, "symbol.data_type", symbol.data_type->value())) ||
        !field(output, "symbol.address.present", symbol.address ? "1" : "0"))
        return false;
    if (symbol.address && !address_fields(output, "symbol.address", *symbol.address))
        return false;
    if (!field(output, "symbol.supersedes.present", symbol.supersedes_symbol_id ? "1" : "0"))
        return false;
    return !symbol.supersedes_symbol_id || field(output, "symbol.supersedes", symbol.supersedes_symbol_id->value());
}

/// Serializes permissions, bounds, initialization, file mapping, and provenance for one memory region.
/// @param output Canonical row bytes being built.
/// @param region Mapped memory region returned by the pinned project query.
/// @return True when every field fits the individual row budget.
[[nodiscard]] bool memory_region_fields(std::string& output, const core::MemoryRegion& region) {
    if (!field(output, "region.id", region.id.value()) || !address_fields(output, "region.start", region.range.start) ||
        !address_fields(output, "region.end", region.range.end) || !field(output, "region.name", region.name) ||
        !field(output, "region.readable", region.permissions.readable ? "1" : "0") ||
        !field(output, "region.writable", region.permissions.writable ? "1" : "0") ||
        !field(output, "region.executable", region.permissions.executable ? "1" : "0") ||
        !field(output, "region.initialized", region.initialized ? "1" : "0") ||
        !field(output, "region.headers", region.headers ? "1" : "0") ||
        !field(output, "region.file_backed", region.file_backed ? "1" : "0") ||
        !field(output, "region.artifact_range.present", region.artifact_range ? "1" : "0"))
        return false;
    if (!number_field(output, "region.artifact_range.state", std::to_underlying(region.artifact_range_state)))
        return false;
    if (region.artifact_range && (!number_field(output, "region.artifact_range.start", region.artifact_range->first) ||
                                  !number_field(output, "region.artifact_range.length", region.artifact_range->second)))
        return false;
    return field(output, "region.provenance", region.provenance);
}

/// Serializes every typed-data fact that can change the selected interpretation of a range.
/// @param output Canonical row bytes being built.
/// @param object Data object returned by the pinned project query.
/// @return True when every field fits the individual row budget.
[[nodiscard]] bool data_object_fields(std::string& output, const core::DataObject& object) {
    return field(output, "data_object.id", object.id.value()) &&
           address_fields(output, "data_object.start", object.range.start) &&
           address_fields(output, "data_object.end", object.range.end) &&
           field(output, "data_object.type_state", std::to_string(std::to_underlying(object.type_state))) &&
           field(output, "data_object.type", object.type.value()) &&
           field(output, "data_object.display", object.display) && field(output, "data_object.value", object.value) &&
           field(output, "data_object.value_state", std::to_string(std::to_underlying(object.value_state))) &&
           field(output, "data_object.selection", std::to_string(std::to_underlying(object.selection))) &&
           field(output, "data_object.read_only", object.read_only ? "1" : "0") &&
           field(output, "data_object.aligned", object.aligned ? "1" : "0") &&
           field(output, "data_object.string", object.string_value ? "1" : "0") &&
           field(output, "data_object.provenance", object.provenance);
}

/// Serializes one generated type-file row and its ordered member identities.
/// @param output Canonical row bytes being built.
/// @param file Type-file binding returned by the pinned project query.
/// @return True when every field fits the individual row budget.
[[nodiscard]] bool data_type_file_fields(std::string& output, const core::DataTypeFileBinding& file) {
    if (!field(output, "type_file.id", file.id) || !field(output, "type_file.path", file.relative_path) ||
        !field(output, "type_file.readonly", file.readonly ? "1" : "0") ||
        !number_field(output, "type_file.revision", file.revision) ||
        !number_field(output, "type_file.type_count", file.type_ids.size()))
        return false;
    for (std::size_t index = 0; index < file.type_ids.size(); ++index)
        if (!field(output, "type_file.type." + std::to_string(index), file.type_ids[index]))
            return false;
    return true;
}

/// Serializes every typed descriptor member directly so oversized types stop at the row budget.
/// @param output Canonical row bytes being built.
/// @param type Data-type descriptor returned by the pinned project query.
/// @return True when every descriptor field fits the individual row budget.
[[nodiscard]] bool data_type_fields(std::string& output, const core::DataTypeDescriptor& type) {
    if (!field(output, "data_type.id", type.id) || !field(output, "data_type.path", type.path) ||
        !field(output, "data_type.name", type.name) || !field(output, "data_type.namespace", type.namespace_name) ||
        !number_field(output, "data_type.kind", std::to_underlying(type.kind)) ||
        !number_field(output, "data_type.size", type.size) ||
        !number_field(output, "data_type.alignment", type.alignment) ||
        !field(output, "data_type.signed", type.signed_value ? "1" : "0") ||
        !field(output, "data_type.element_type", type.element_type) ||
        !number_field(output, "data_type.element_count", type.element_count) ||
        !field(output, "data_type.source_archive.present", type.source_archive ? "1" : "0"))
        return false;
    if (type.source_archive && !field(output, "data_type.source_archive", *type.source_archive))
        return false;
    if (!field(output, "data_type.declaration", type.declaration) ||
        !field(output, "data_type.comment", type.comment) || !field(output, "data_type.file_id", type.file_id) ||
        !field(output, "data_type.source_priority", std::to_string(type.source_priority)) ||
        !number_field(output, "data_type.revision", type.revision) ||
        !number_field(output, "data_type.field_count", type.fields.size()))
        return false;
    for (std::size_t index = 0; index < type.fields.size(); ++index) {
        const auto prefix = "data_type.field." + std::to_string(index);
        const auto& item = type.fields[index];
        if (!field(output, prefix + ".id", item.id) || !field(output, prefix + ".name", item.name) ||
            !field(output, prefix + ".type_id", item.type_id) ||
            !number_field(output, prefix + ".offset", item.offset) ||
            !number_field(output, prefix + ".length", item.length) ||
            !number_field(output, prefix + ".bit_offset", item.bit_offset) ||
            !number_field(output, prefix + ".bit_size", item.bit_size) ||
            !number_field(output, prefix + ".ordinal", item.ordinal) ||
            !field(output, prefix + ".comment", item.comment))
            return false;
    }
    if (!number_field(output, "data_type.enum_count", type.enum_values.size()))
        return false;
    for (std::size_t index = 0; index < type.enum_values.size(); ++index) {
        const auto prefix = "data_type.enum." + std::to_string(index);
        const auto& item = type.enum_values[index];
        if (!field(output, prefix + ".id", item.id) || !field(output, prefix + ".name", item.name) ||
            !field(output, prefix + ".value", std::to_string(item.value)) ||
            !number_field(output, prefix + ".ordinal", item.ordinal) ||
            !field(output, prefix + ".comment", item.comment))
            return false;
    }
    if (!field(output, "data_type.signature.present", type.function_signature ? "1" : "0"))
        return false;
    if (!type.function_signature)
        return true;
    const auto& signature = *type.function_signature;
    if (!field(output, "data_type.signature.return_type", signature.return_type) ||
        !field(output, "data_type.signature.calling_convention", signature.calling_convention) ||
        !field(output, "data_type.signature.variadic", signature.variadic ? "1" : "0") ||
        !field(output, "data_type.signature.no_return", signature.no_return ? "1" : "0") ||
        !field(output, "data_type.signature.inline", signature.inline_hint ? "1" : "0") ||
        !field(output, "data_type.signature.this_call", signature.this_call ? "1" : "0") ||
        !field(output, "data_type.signature.return_storage", signature.return_storage) ||
        !number_field(output, "data_type.signature.parameter_count", signature.parameters.size()))
        return false;
    for (std::size_t index = 0; index < signature.parameters.size(); ++index) {
        const auto prefix = "data_type.signature.parameter." + std::to_string(index);
        const auto& parameter = signature.parameters[index];
        if (!field(output, prefix + ".id", parameter.id) || !field(output, prefix + ".name", parameter.name) ||
            !field(output, prefix + ".type_id", parameter.type_id) ||
            !number_field(output, prefix + ".ordinal", parameter.ordinal) ||
            !field(output, prefix + ".storage", parameter.storage) ||
            !field(output, prefix + ".comment", parameter.comment))
            return false;
    }
    return true;
}

/// Fingerprints one deterministically ordered collection after validating unique stable row identities.
/// @tparam Row Project-model value copied from the pinned collection query.
/// @tparam Less Strict ordering over stable row identities.
/// @tparam Identity Returns the canonical identity used to reject duplicate rows.
/// @tparam Serialize Appends every query-visible row field into its bounded row representation.
/// @param collection Stable collection spelling included in the fingerprint schema.
/// @param rows Complete copied collection supplied by the pinned query.
/// @param less Stable row ordering for this collection family.
/// @param identity Stable identity extractor for one row.
/// @param serialize Complete bounded row serializer for this row family.
/// @return Content-derived token, or a resource/corruption diagnostic for incomplete or malformed collections.
template <typename Row, typename Identity, typename Serialize>
[[nodiscard]] core::Result<std::string>
collection_fingerprint(std::string_view collection, contracts::ProjectModelEnumerationKind kind,
                       const contracts::IProjectQuery& query, Identity identity, Serialize serialize) {
    constexpr auto page_limit = contracts::maximum_project_model_enumeration_page_size;
    auto first_page = query.project_model_enumeration_page({kind}, 0U, page_limit);
    if (!first_page)
        return std::unexpected(first_page.error());
    if (const auto valid = contracts::validate_project_model_enumeration_page(*first_page, kind, 0U, page_limit);
        !valid)
        return std::unexpected(valid.error());
    if (first_page->total_count > maximum_enumeration_rows)
        return std::unexpected(enumeration_too_large_error());

    std::string canonical{"project-model-enumeration-rows.v1"};
    if (!field(canonical, "collection", collection) || !number_field(canonical, "row.count", first_page->total_count))
        return std::unexpected(enumeration_too_large_error());
    std::string previous_identity;
    std::size_t offset{};
    auto process_page = [&](const contracts::ProjectModelEnumerationPage& page) -> core::Result<void> {
        const auto* rows = std::get_if<std::vector<Row>>(&page.rows);
        if (rows == nullptr)
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Project-model enumeration page returned the wrong row family"));
        for (const auto& row : *rows) {
            const auto row_identity = identity(row);
            // Missing or out-of-order identities would make page offsets unstable between snapshots.
            if (row_identity.empty() || (!previous_identity.empty() && row_identity <= previous_identity))
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "Project-model enumeration contains an empty, duplicate, or out-of-order row identity"));
            previous_identity = row_identity;
            std::string row_bytes{"project-model-enumeration-row.v1"};
            // Reject an oversized row immediately; the provider has copied only this bounded page so far.
            if (!serialize(row_bytes, row))
                return std::unexpected(row_too_large_error());
            if (!append_enumeration_row(canonical, row_bytes))
                return std::unexpected(enumeration_too_large_error());
        }
        offset += rows->size();
        return {};
    };

    if (const auto processed = process_page(*first_page); !processed)
        return std::unexpected(processed.error());
    while (offset < first_page->total_count) {
        auto page = query.project_model_enumeration_page({kind}, offset, page_limit);
        if (!page)
            return std::unexpected(page.error());
        if (const auto valid = contracts::validate_project_model_enumeration_page(*page, kind, offset, page_limit,
                                                                                  first_page->total_count);
            !valid)
            return std::unexpected(valid.error());
        if (const auto processed = process_page(*page); !processed)
            return std::unexpected(processed.error());
    }
    return "project-model-enumeration-sha256-v1-" + core::sha256_digest_hex(canonical);
}

/// Fingerprints an exact instruction range or reference source through bounded provider pages.
/// @param partition Exact normalized range or source address declared in the analyzer read set.
/// @param query Immutable project query whose complete scoped result is checked.
/// @return Versioned content token, or an error for malformed, incomplete, or over-budget provider pages.
[[nodiscard]] core::Result<std::string> scoped_partition_fingerprint(const contracts::ProjectModelPartition& partition,
                                                                     const contracts::IProjectQuery& query) {
    constexpr auto page_limit = contracts::maximum_project_model_enumeration_page_size;
    auto first_page = query.project_model_partition_page(partition, 0U, page_limit);
    if (!first_page)
        return std::unexpected(first_page.error());
    if (const auto valid =
            contracts::validate_project_model_partition_page(*first_page, partition.kind, 0U, page_limit);
        !valid)
        return std::unexpected(valid.error());
    if (first_page->total_count > contracts::maximum_project_model_partition_rows)
        return std::unexpected(enumeration_too_large_error());

    const auto key = contracts::encode_project_model_partition_key(partition);
    if (!key)
        return std::unexpected(key.error());
    std::string canonical{"project-model-scoped-rows.v1"};
    if (!field(canonical, "partition", *key) || !number_field(canonical, "row.count", first_page->total_count))
        return std::unexpected(enumeration_too_large_error());
    std::optional<core::Address> previous_instruction;
    std::set<std::string> reference_ids;
    std::size_t offset{};
    const auto process_page = [&](const contracts::ProjectModelPartitionPage& page) -> core::Result<void> {
        if (partition.kind == contracts::ProjectModelPartitionKind::instruction_range) {
            const auto* rows = std::get_if<std::vector<core::Instruction>>(&page.rows);
            if (rows == nullptr)
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Instruction-range page returned the wrong row family"));
            for (const auto& row : *rows) {
                // Reject provider drift before hashing so one token cannot silently include data from another scope.
                if (!std::ranges::any_of(partition.ranges,
                                         [&](const auto& range) { return range.contains(row.key.address); }) ||
                    (previous_instruction && row.key.address <= *previous_instruction))
                    return std::unexpected(
                        core::Error::make(core::DiagnosticCode::event_corrupt,
                                          "Instruction-range page contains an out-of-scope or unstable address"));
                previous_instruction = row.key.address;
                std::string row_bytes{"project-model-instruction-range-row.v1"};
                if (!instruction_fields(row_bytes, row))
                    return std::unexpected(row_too_large_error());
                if (!append_enumeration_row(canonical, row_bytes))
                    return std::unexpected(enumeration_too_large_error());
            }
            offset += rows->size();
            return {};
        }

        const auto* rows = std::get_if<std::vector<core::Reference>>(&page.rows);
        if (rows == nullptr)
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Reference-source page returned the wrong row family"));
        for (const auto& row : *rows) {
            // Duplicate references make page continuation ambiguous even when their serialized contents match.
            if (row.source != partition.address || row.id.empty() || !reference_ids.insert(row.id.value()).second)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "Reference-source page contains an empty, duplicate, or out-of-scope row identity"));
            std::string row_bytes{"project-model-reference-source-row.v1"};
            if (!reference_fields(row_bytes, row))
                return std::unexpected(row_too_large_error());
            if (!append_enumeration_row(canonical, row_bytes))
                return std::unexpected(enumeration_too_large_error());
        }
        offset += rows->size();
        return {};
    };

    if (const auto processed = process_page(*first_page); !processed)
        return std::unexpected(processed.error());
    while (offset < first_page->total_count) {
        auto page = query.project_model_partition_page(partition, offset, page_limit);
        if (!page)
            return std::unexpected(page.error());
        if (const auto valid = contracts::validate_project_model_partition_page(*page, partition.kind, offset,
                                                                                page_limit, first_page->total_count);
            !valid)
            return std::unexpected(valid.error());
        if (const auto processed = process_page(*page); !processed)
            return std::unexpected(processed.error());
    }
    return "project-model-scoped-sha256-v1-" + core::sha256_digest_hex(canonical);
}

} // namespace

} // namespace recode::runtime::projections::software_model

export namespace recode::runtime::projections::software_model {

namespace core = recode::core;
namespace contracts = recode::core::contracts;

/// Recomputes the complete token for one exact project-model row or scoped query.
/// @param partition Exact function/instruction row, instruction range, or reference-source query selected by an
/// analyzer.
/// @param query Immutable query view whose row contents define the current state.
/// @return Versioned SHA-256 token, or an error for a mismatched provider row or over-budget serialization.
[[nodiscard]] core::Result<std::string>
project_model_partition_fingerprint(const contracts::ProjectModelPartition& partition,
                                    const contracts::IProjectQuery& query) {
    if (partition.kind == contracts::ProjectModelPartitionKind::instruction_range ||
        partition.kind == contracts::ProjectModelPartitionKind::references_from)
        return scoped_partition_fingerprint(partition, query);
    std::string canonical{"project-model-row.v1"};
    const auto kind = partition.kind == contracts::ProjectModelPartitionKind::function_entry ? "function-entry"
                                                                                             : "instruction-address";
    if (!field(canonical, "kind", kind) || !address_fields(canonical, "address", partition.address))
        return std::unexpected(row_too_large_error());
    bool serialized{};
    switch (partition.kind) {
        case contracts::ProjectModelPartitionKind::function_entry: {
            const auto function = query.function_at(partition.address);
            if (!field(canonical, "row.present", function ? "1" : "0"))
                return std::unexpected(row_too_large_error());
            if (function && function->key.entry != partition.address)
                return std::unexpected(
                    core::Error::make(core::DiagnosticCode::event_corrupt,
                                      "Project query returned a function for a different exact-entry partition"));
            serialized = !function || function_fields(canonical, *function);
            break;
        }
        case contracts::ProjectModelPartitionKind::instruction_address: {
            const auto instruction = query.instruction_at(partition.address);
            if (!field(canonical, "row.present", instruction ? "1" : "0"))
                return std::unexpected(row_too_large_error());
            if (instruction && instruction->key.address != partition.address)
                return std::unexpected(
                    core::Error::make(core::DiagnosticCode::event_corrupt,
                                      "Project query returned an instruction for a different exact-address partition"));
            serialized = !instruction || instruction_fields(canonical, *instruction);
            break;
        }
        default:
            return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                     "Project-model partition row family is not supported"));
    }
    if (!serialized)
        return std::unexpected(row_too_large_error());
    return "project-model-row-sha256-v1-" + core::sha256_digest_hex(canonical);
}

/// Recomputes a bounded content token for every row in one project-model collection.
/// @param enumeration Collection family whose complete pinned contents are being checked.
/// @param query Immutable project view used by the analyzer and publication currentness check.
/// @return Versioned collection token, or an error for malformed rows or exceeded resource budgets.
[[nodiscard]] core::Result<std::string>
project_model_enumeration_fingerprint(const contracts::ProjectModelEnumeration& enumeration,
                                      const contracts::IProjectQuery& query) {
    switch (enumeration.kind) {
        case contracts::ProjectModelEnumerationKind::functions:
            return collection_fingerprint<core::FunctionSnapshot>(
                "functions", enumeration.kind, query,
                [](const core::FunctionSnapshot& row) { return address_identity(row.key.entry); },
                [](std::string& output, const core::FunctionSnapshot& row) { return function_fields(output, row); });
        case contracts::ProjectModelEnumerationKind::instructions:
            return collection_fingerprint<core::Instruction>(
                "instructions", enumeration.kind, query,
                [](const core::Instruction& row) { return address_identity(row.key.address); },
                [](std::string& output, const core::Instruction& row) { return instruction_fields(output, row); });
        case contracts::ProjectModelEnumerationKind::data_objects:
            return collection_fingerprint<core::DataObject>(
                "data-objects", enumeration.kind, query, [](const core::DataObject& row) { return row.id.value(); },
                [](std::string& output, const core::DataObject& row) { return data_object_fields(output, row); });
        case contracts::ProjectModelEnumerationKind::symbols:
            return collection_fingerprint<core::Symbol>(
                "symbols", enumeration.kind, query, [](const core::Symbol& row) { return row.id.value(); },
                [](std::string& output, const core::Symbol& row) { return symbol_fields(output, row); });
        case contracts::ProjectModelEnumerationKind::memory_regions:
            return collection_fingerprint<core::MemoryRegion>(
                "memory-regions", enumeration.kind, query, [](const core::MemoryRegion& row) { return row.id.value(); },
                [](std::string& output, const core::MemoryRegion& row) { return memory_region_fields(output, row); });
        case contracts::ProjectModelEnumerationKind::data_types:
            return collection_fingerprint<core::DataTypeDescriptor>(
                "data-types", enumeration.kind, query, [](const core::DataTypeDescriptor& row) { return row.id; },
                [](std::string& output, const core::DataTypeDescriptor& row) { return data_type_fields(output, row); });
        case contracts::ProjectModelEnumerationKind::data_type_files:
            return collection_fingerprint<core::DataTypeFileBinding>(
                "data-type-files", enumeration.kind, query, [](const core::DataTypeFileBinding& row) { return row.id; },
                [](std::string& output, const core::DataTypeFileBinding& row) {
                    return data_type_file_fields(output, row);
                });
        default:
            return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                     "Project-model enumeration collection is not supported"));
    }
}

} // namespace recode::runtime::projections::software_model
