// Module purpose: This module converts portable Global DFG rebuild inputs and explicit target overlays to a
// deterministic, versioned JSON snapshot. It deliberately stores canonical Low P-code and machine flow facts rather
// than compiler-owned graph pointers, so another standalone service instance can rebuild equivalent local graphs.
module;

#include <nlohmann/json.hpp>

export module recode.service.global_dfg.snapshot_codec;

import std;
import recode.core.abi_calling_convention;
import recode.core.address;
import recode.core.address_space;
import recode.core.contracts.global_dfg;
import recode.core.diagnostics;
import recode.core.flow;
import recode.core.function;
import recode.core.hypothesis;
import recode.core.identifiers;
import recode.core.instruction;
import recode.core.pcode;
import recode.core.pcode_opcode;
import recode.core.storage_location;

namespace recode::services::global_dfg::snapshot_detail {

using recode::core::Address;
using recode::core::AddressSpaceId;
using recode::core::AbiCallingConventionProfile;
using recode::core::AbiRegisterSlot;
using recode::core::AbiValueClass;
using recode::core::EntityId;
using recode::core::Error;
using recode::core::FlowInfo;
using recode::core::FlowKind;
using recode::core::FunctionKey;
using recode::core::FunctionSnapshot;
using recode::core::hypothesis_digest_hex;
using recode::core::Instruction;
using recode::core::InstructionKey;
using recode::core::PcodeOp;
using recode::core::PcodeOpcode;
using recode::core::Result;
using recode::core::StorageLocation;
using recode::core::contracts::GlobalDfgControlSuccessor;
using recode::core::contracts::GlobalDfgControlTransferKind;
using recode::core::contracts::GlobalDfgFunctionInput;
using recode::core::contracts::GlobalDfgMachineDataRegion;
using recode::core::contracts::GlobalDfgMachineDataRelocation;
using recode::core::contracts::GlobalDfgRelocationKind;
using recode::core::contracts::GlobalDfgMachineEffectProfile;
using recode::core::contracts::GlobalDfgPortableCallTargetSet;
using recode::core::contracts::GlobalDfgPortableSnapshot;
using recode::core::contracts::GlobalDfgSourceBodyManifest;
using recode::core::contracts::GlobalDfgSourceBodyRange;
using Json = nlohmann::json;

/// Produces a portable diagnostic without exposing malformed snapshot contents to logs or callers.
/// @return Invalid-argument error that points the caller to the versioned snapshot contract.
[[nodiscard]] Error invalid_snapshot_error() {
    return Error::make(recode::core::DiagnosticCode::invalid_argument,
                       "Global DFG portable snapshot is invalid",
                       "Check the snapshot schema version, required fields, and portable Low P-code limits.");
}

/// Encodes one address-space-qualified machine address as a JSON object.
/// @param address Address whose space and unsigned offset must survive a round trip.
/// @return Object with stable `space` and integer `offset` members.
[[nodiscard]] Json encode_address(const Address& address) {
    return Json{{"space", address.space.name()}, {"offset", address.offset}};
}

/// Decodes one checked address object.
/// @param value JSON value expected to contain a non-empty space and unsigned offset.
/// @return Reconstructed address or throws a JSON/type exception for top-level translation.
[[nodiscard]] Address decode_address(const Json& value) {
    const auto space = value.at("space").get<std::string>();
    if (space.empty())
        throw std::invalid_argument("address space is empty");
    return Address{AddressSpaceId{space}, value.at("offset").get<std::uint64_t>()};
}

/// Encodes validated digest-only source-body provenance without writing provider-owned raw instruction bytes.
/// @param manifest Body coverage and digest facts retained by a built local graph.
/// @return Portable object containing only digests, counts, addresses, and exact-range widths.
[[nodiscard]] Json encode_source_body_manifest(const GlobalDfgSourceBodyManifest& manifest) {
    Json ranges = Json::array();
    for (const auto& range : manifest.exact_ranges)
        ranges.push_back(Json{{"start", encode_address(range.start)}, {"sizeBytes", range.size_bytes},
                              {"instructionCount", range.instruction_count}, {"contentId", range.content_id}});
    return Json{{"manifestId", manifest.manifest_id},
                {"completeContentId", manifest.complete_content_id ? Json(*manifest.complete_content_id) : Json{}},
                {"instructionCount", manifest.instruction_count},
                {"exactInstructionCount", manifest.exact_instruction_count},
                {"observedByteCount", manifest.observed_byte_count},
                {"exactByteCoverageComplete", manifest.exact_byte_coverage_complete},
                {"exactRanges", std::move(ranges)}};
}

/// Decodes bounded digest-only source provenance and rejects inconsistent coverage claims.
/// @param value JSON object containing body identity, coverage counts, and exact code ranges.
/// @return Structurally validated source-body provenance suitable for local graph restoration.
[[nodiscard]] GlobalDfgSourceBodyManifest decode_source_body_manifest(const Json& value) {
    if (!value.is_object() || !value.contains("exactRanges") || !value.at("exactRanges").is_array() ||
        value.at("exactRanges").size() > 1000000U)
        throw std::invalid_argument("source-body manifest has invalid range coverage");
    GlobalDfgSourceBodyManifest manifest;
    manifest.manifest_id = value.at("manifestId").get<std::string>();
    if (!value.at("completeContentId").is_null())
        manifest.complete_content_id = value.at("completeContentId").get<std::string>();
    manifest.instruction_count = value.at("instructionCount").get<std::uint64_t>();
    manifest.exact_instruction_count = value.at("exactInstructionCount").get<std::uint64_t>();
    manifest.observed_byte_count = value.at("observedByteCount").get<std::uint64_t>();
    manifest.exact_byte_coverage_complete = value.at("exactByteCoverageComplete").get<bool>();
    manifest.exact_ranges.reserve(value.at("exactRanges").size());
    for (const auto& encoded_range : value.at("exactRanges")) {
        manifest.exact_ranges.push_back(GlobalDfgSourceBodyRange{
            decode_address(encoded_range.at("start")), encoded_range.at("sizeBytes").get<std::uint64_t>(),
            encoded_range.at("instructionCount").get<std::uint64_t>(), encoded_range.at("contentId").get<std::string>()});
    }
    if (!recode::core::contracts::global_dfg_source_body_manifest_is_valid(manifest))
        throw std::invalid_argument("source-body manifest is inconsistent");
    return manifest;
}

/// Encodes one mapped byte region while keeping gaps and section permissions explicit.
/// @param region Address range, bytes, and image-level permission facts to persist.
/// @return Deterministic JSON representation containing every mapped byte exactly once.
[[nodiscard]] Json encode_machine_data_region(const GlobalDfgMachineDataRegion& region) {
    Json bytes = Json::array();
    for (const auto byte : region.bytes)
        bytes.push_back(static_cast<std::uint32_t>(byte));
    return Json{{"start", encode_address(region.start)}, {"bytes", std::move(bytes)},
                {"readOnly", region.read_only}, {"executable", region.executable},
                {"memoryBigEndian", region.memory_big_endian ? Json(*region.memory_big_endian) : Json{}},
                {"readable", region.readable}};
}

/// Decodes one checked image range and rejects absent or overflowing mapped bytes.
/// @param value JSON object containing its address, byte array, and permissions.
/// @return Reconstructed data region; malformed byte values raise for the outer snapshot diagnostic.
[[nodiscard]] GlobalDfgMachineDataRegion decode_machine_data_region(const Json& value) {
    const auto start = decode_address(value.at("start"));
    const auto& encoded_bytes = value.at("bytes");
    if (!encoded_bytes.is_array() || encoded_bytes.empty() ||
        encoded_bytes.size() > std::numeric_limits<std::uint64_t>::max() - start.offset)
        throw std::invalid_argument("machine-data region has invalid byte coverage");
    GlobalDfgMachineDataRegion region;
    region.start = start;
    region.bytes.reserve(encoded_bytes.size());
    for (const auto& encoded_byte : encoded_bytes) {
        if (!encoded_byte.is_number_unsigned() && !encoded_byte.is_number_integer())
            throw std::invalid_argument("machine-data byte is not an integer");
        const auto byte = encoded_byte.get<std::int64_t>();
        if (byte < 0 || byte > 255)
            throw std::invalid_argument("machine-data byte is outside the byte range");
        region.bytes.push_back(static_cast<std::uint8_t>(byte));
    }
    region.read_only = value.at("readOnly").get<bool>();
    region.executable = value.at("executable").get<bool>();
    // Older snapshots omit this additive permission field; their former contract implied readable bytes.
    if (value.contains("readable")) {
        if (!value.at("readable").is_boolean())
            throw std::invalid_argument("machine-data readable permission is not a boolean");
        region.readable = value.at("readable").get<bool>();
    }
    if (value.contains("memoryBigEndian") && !value.at("memoryBigEndian").is_null()) {
        if (!value.at("memoryBigEndian").is_boolean())
            throw std::invalid_argument("machine-data byte order is not a boolean");
        region.memory_big_endian = value.at("memoryBigEndian").get<bool>();
    }
    return region;
}

/// Encodes a relocation formula as a stable textual token rather than its enum ordinal.
/// @param kind Loader relocation expression category.
/// @return Version-tolerant spelling understood by the portable snapshot decoder.
[[nodiscard]] std::string_view relocation_kind_name(GlobalDfgRelocationKind kind) {
    switch (kind) {
        case GlobalDfgRelocationKind::absolute: return "absolute";
        case GlobalDfgRelocationKind::relative_to_place: return "relative_to_place";
        case GlobalDfgRelocationKind::image_relative: return "image_relative";
        case GlobalDfgRelocationKind::unknown: return "unknown";
    }
    return "unknown";
}

/// Encodes one relocation independently from placeholder bytes at its mapped address.
/// @param relocation Loader expression whose target and addend must remain separately auditable.
/// @return JSON object with the storage place, width, optional target, addend, and expression kind.
[[nodiscard]] Json encode_machine_data_relocation(const GlobalDfgMachineDataRelocation& relocation) {
    return Json{{"place", encode_address(relocation.place)}, {"widthBytes", relocation.width_bytes},
                {"target", relocation.target ? encode_address(*relocation.target) : Json{}},
                {"addend", relocation.addend}, {"kind", relocation_kind_name(relocation.kind)}};
}

/// Decodes one relocation without inferring a target from its stored placeholder bytes.
/// @param value JSON object containing the address expression and exact storage width.
/// @return Relocation fact or throws for an unknown token or malformed value.
[[nodiscard]] GlobalDfgMachineDataRelocation decode_machine_data_relocation(const Json& value) {
    GlobalDfgMachineDataRelocation relocation;
    relocation.place = decode_address(value.at("place"));
    relocation.width_bytes = value.at("widthBytes").get<std::uint8_t>();
    if (!value.at("target").is_null())
        relocation.target = decode_address(value.at("target"));
    relocation.addend = value.at("addend").get<std::int64_t>();
    const auto kind = value.at("kind").get<std::string>();
    if (kind == "absolute")
        relocation.kind = GlobalDfgRelocationKind::absolute;
    else if (kind == "relative_to_place")
        relocation.kind = GlobalDfgRelocationKind::relative_to_place;
    else if (kind == "image_relative")
        relocation.kind = GlobalDfgRelocationKind::image_relative;
    else if (kind == "unknown")
        relocation.kind = GlobalDfgRelocationKind::unknown;
    else
        throw std::invalid_argument("unknown machine-data relocation kind");
    return relocation;
}

/// Encodes one storage range without widening or normalizing its byte extent.
/// @param storage Exact address-space-qualified storage slice.
/// @return Object that preserves the original offset and byte width.
[[nodiscard]] Json encode_storage(const StorageLocation& storage) {
    return Json{{"space", storage.space.name()}, {"offset", storage.offset}, {"size", storage.size}};
}

/// Decodes one exact storage range and rejects zero-width values.
/// @param value JSON object carrying `space`, `offset`, and `size`.
/// @return Reconstructed storage location.
[[nodiscard]] StorageLocation decode_storage(const Json& value) {
    const auto space = value.at("space").get<std::string>();
    const auto size = value.at("size").get<std::uint32_t>();
    if (space.empty() || size == 0U)
        throw std::invalid_argument("storage identity is incomplete");
    return StorageLocation{space, value.at("offset").get<std::uint64_t>(), size};
}

/// Encodes a stable function identity while excluding derived graph handles.
/// @param function Function entity and code entry used by graph publication.
/// @return JSON object containing the canonical entity and entry address.
[[nodiscard]] Json encode_function_key(const FunctionKey& function) {
    return Json{{"entity", function.entity.value()}, {"entry", encode_address(function.entry)}};
}

/// Decodes one stable function key.
/// @param value JSON object containing an entity string and address-space-qualified entry.
/// @return Reconstructed function key.
[[nodiscard]] FunctionKey decode_function_key(const Json& value) {
    const auto entity = value.at("entity").get<std::string>();
    if (entity.empty())
        throw std::invalid_argument("function entity is empty");
    return FunctionKey{EntityId{entity}, decode_address(value.at("entry"))};
}

/// Encodes an optional storage location as either a full object or JSON null.
/// @param storage Optional machine storage value.
/// @return Encoded storage object or null.
[[nodiscard]] Json encode_optional_storage(const std::optional<StorageLocation>& storage) {
    return storage ? encode_storage(*storage) : Json{};
}

/// Decodes an optional storage location from an object or JSON null.
/// @param value JSON object or null.
/// @return Optional storage identity.
[[nodiscard]] std::optional<StorageLocation> decode_optional_storage(const Json& value) {
    return value.is_null() ? std::nullopt : std::optional<StorageLocation>{decode_storage(value)};
}

/// Encodes one resolved argument/return convention without process-local register handles.
/// @param profile Optional exact convention selected for a function or as a service default.
/// @return A portable JSON object or null when the caller leaves ABI boundaries unrestricted.
[[nodiscard]] Json encode_calling_convention_profile(
    const std::optional<AbiCallingConventionProfile>& profile) {
    if (!profile)
        return {};
    const auto encode_slots = [](std::span<const AbiRegisterSlot> slots) {
        Json values = Json::array();
        for (const auto& slot : slots)
            values.push_back(Json{{"ordinal", slot.ordinal},
                                  {"valueClass", static_cast<std::uint8_t>(slot.value_class)},
                                  {"storage", encode_storage(slot.storage)}});
        return values;
    };
    Json preserved = Json::array();
    for (const auto& storage : profile->callee_preserved_registers)
        preserved.push_back(encode_storage(storage));
    return Json{{"id", profile->id},
                {"compilerSpecId", profile->compiler_spec_id},
                {"argumentRegisterSlots", encode_slots(profile->argument_register_slots)},
                {"returnRegisterSlots", encode_slots(profile->return_register_slots)},
                {"calleePreservedRegisters", std::move(preserved)},
                {"shadowSpaceBytes", profile->shadow_space_bytes},
                {"firstStackArgumentOffsetFromEntrySp", profile->first_stack_argument_offset_from_entry_sp},
                {"stackArgumentAlignment", profile->stack_argument_alignment},
                {"variadicFloatRegisterMirror", profile->variadic_float_register_mirror}};
}

/// Decodes and validates one portable calling-convention profile before it can affect interprocedural relations.
/// @param value JSON object emitted by encode_calling_convention_profile, or null for no convention.
/// @return Optional exact register/stack ABI profile.
[[nodiscard]] std::optional<AbiCallingConventionProfile> decode_calling_convention_profile(const Json& value) {
    if (value.is_null())
        return std::nullopt;
    AbiCallingConventionProfile profile;
    profile.id = value.at("id").get<std::string>();
    profile.compiler_spec_id = value.at("compilerSpecId").get<std::string>();
    /// Restores each register alternative only when its serialized class belongs to the contract vocabulary.
    /// @param encoded JSON list holding position, class, and exact byte storage.
    /// @return Validated register-slot records, or throws for an unsupported class value.
    const auto decode_slots = [](const Json& encoded) {
        std::vector<AbiRegisterSlot> slots;
        for (const auto& item : encoded) {
            const auto value_class = item.at("valueClass").get<std::uint8_t>();
            if (value_class > static_cast<std::uint8_t>(AbiValueClass::vector))
                throw std::invalid_argument("calling-convention value class is invalid");
            slots.push_back(AbiRegisterSlot{item.at("ordinal").get<std::uint32_t>(),
                                            static_cast<AbiValueClass>(value_class),
                                            decode_storage(item.at("storage"))});
        }
        return slots;
    };
    profile.argument_register_slots = decode_slots(value.at("argumentRegisterSlots"));
    profile.return_register_slots = decode_slots(value.at("returnRegisterSlots"));
    for (const auto& storage : value.at("calleePreservedRegisters"))
        profile.callee_preserved_registers.push_back(decode_storage(storage));
    profile.shadow_space_bytes = value.at("shadowSpaceBytes").get<std::uint32_t>();
    profile.first_stack_argument_offset_from_entry_sp =
        value.at("firstStackArgumentOffsetFromEntrySp").get<std::uint32_t>();
    profile.stack_argument_alignment = value.at("stackArgumentAlignment").get<std::uint32_t>();
    profile.variadic_float_register_mirror = value.at("variadicFloatRegisterMirror").get<bool>();
    if (const auto valid = recode::core::validate_abi_calling_convention_profile(profile); !valid)
        throw std::invalid_argument("calling-convention profile failed validation");
    return profile;
}

/// Encodes an optional code address as an object or null.
/// @param address Optional code address.
/// @return Encoded address or null.
[[nodiscard]] Json encode_optional_address(const std::optional<Address>& address) {
    return address ? encode_address(*address) : Json{};
}

/// Decodes an optional code address from an object or null.
/// @param value JSON object or null.
/// @return Optional address.
[[nodiscard]] std::optional<Address> decode_optional_address(const Json& value) {
    return value.is_null() ? std::nullopt : std::optional<Address>{decode_address(value)};
}

/// Encodes the explicit processor facts needed by a call or partial-register boundary.
/// @param profile Optional machine effect profile attached to the input graph.
/// @return Complete profile object or null when the caller supplied no ABI facts.
[[nodiscard]] Json encode_effect_profile(const std::optional<GlobalDfgMachineEffectProfile>& profile) {
    if (!profile)
        return {};
    Json rules = Json::array();
    for (const auto& rule : profile->register_write_rules)
        rules.push_back(Json{{"written", encode_storage(rule.written_storage)},
                             {"full", encode_storage(rule.full_storage)},
                             {"mode", static_cast<std::uint8_t>(rule.mode)}});
    Json preserved = Json::array();
    for (const auto& storage : profile->preserved_storage)
        preserved.push_back(encode_storage(storage));
    Json volatile_storage = Json::array();
    for (const auto& storage : profile->volatile_storage)
        volatile_storage.push_back(encode_storage(storage));
    return Json{{"id", profile->id},
                {"returnAddressSize", profile->return_address_size ? Json(*profile->return_address_size) : Json{}},
                {"stackPointer", encode_optional_storage(profile->stack_pointer)},
                {"preserved", std::move(preserved)},
                {"volatile", std::move(volatile_storage)},
                {"registerWriteRules", std::move(rules)},
                {"conventionEstablished", profile->convention_is_established}};
}

/// Decodes machine effects only after all member types and enum values have been validated.
/// @param value JSON object or null from the optional input profile.
/// @return Optional reconstructed machine effect profile.
[[nodiscard]] std::optional<GlobalDfgMachineEffectProfile> decode_effect_profile(const Json& value) {
    if (value.is_null())
        return std::nullopt;
    GlobalDfgMachineEffectProfile profile;
    profile.id = value.at("id").get<std::string>();
    if (value.at("returnAddressSize").is_number_unsigned())
        profile.return_address_size = value.at("returnAddressSize").get<std::uint32_t>();
    profile.stack_pointer = decode_optional_storage(value.at("stackPointer"));
    for (const auto& storage : value.at("preserved"))
        profile.preserved_storage.push_back(decode_storage(storage));
    for (const auto& storage : value.at("volatile"))
        profile.volatile_storage.push_back(decode_storage(storage));
    for (const auto& item : value.at("registerWriteRules")) {
        const auto mode = item.at("mode").get<std::uint8_t>();
        if (mode > 1U)
            throw std::invalid_argument("register write mode is invalid");
        profile.register_write_rules.push_back(recode::core::contracts::GlobalDfgRegisterWriteRule{
            decode_storage(item.at("written")), decode_storage(item.at("full")),
            static_cast<recode::core::contracts::GlobalDfgRegisterWriteMode>(mode)});
    }
    profile.convention_is_established = value.at("conventionEstablished").get<bool>();
    return profile;
}

/// Encodes one raw Low P-code instruction while omitting decoder bytes and presentation-only operands.
/// @param instruction Decoded instruction whose flow and canonical P-code define the local service graph.
/// @return Portable instruction object used to rebuild the same semantic graph.
[[nodiscard]] Json encode_instruction(const Instruction& instruction) {
    Json operations = Json::array();
    for (const auto& operation : instruction.pcode.operations) {
        Json inputs = Json::array();
        for (const auto& input : operation.inputs)
            inputs.push_back(encode_storage(input));
        operations.push_back(Json{{"opcode", static_cast<std::uint16_t>(operation.opcode)},
                                  {"output", encode_optional_storage(operation.output)},
                                  {"inputs", std::move(inputs)},
                                  {"memorySpace", operation.memory_space ? Json(operation.memory_space->name()) : Json{}},
                                  {"volatileAccess", operation.volatile_access},
                                  {"atomicAccess", operation.atomic_access},
                                  {"sequence", operation.sequence_index},
                                  {"sourceOperand", operation.source_operand ? Json(*operation.source_operand) : Json{}}});
    }
    const auto& flow = instruction.flow;
    return Json{{"address", encode_address(instruction.key.address)},
                {"length", instruction.length},
                {"flow", Json{{"kind", static_cast<std::uint8_t>(flow.kind)},
                               {"target", encode_optional_address(flow.target)},
                               {"indirectTarget", encode_optional_storage(flow.indirect_target)},
                               {"fallthrough", flow.has_fallthrough},
                               {"terminal", flow.terminal}}},
                {"pcodeAddress", encode_address(instruction.pcode.instruction)},
                {"operations", std::move(operations)}};
}

/// Reconstructs the service-relevant instruction facts with a stable synthetic instruction entity.
/// @param value Encoded instruction address, length, flow, and Low P-code sequence.
/// @param function Function identity used to derive a deterministic instruction entity label.
/// @return Instruction suitable for the existing pure graph builder.
[[nodiscard]] Instruction decode_instruction(const Json& value, const FunctionKey& function) {
    Instruction instruction;
    const auto address = decode_address(value.at("address"));
    instruction.key = InstructionKey{EntityId{function.entity.value() + ".instruction." +
                                               std::to_string(address.offset)}, address};
    instruction.length = value.at("length").get<std::size_t>();
    if (instruction.length == 0U)
        throw std::invalid_argument("instruction length is zero");
    const auto& flow_value = value.at("flow");
    const auto flow_kind = flow_value.at("kind").get<std::uint8_t>();
    if (flow_kind > static_cast<std::uint8_t>(FlowKind::return_op))
        throw std::invalid_argument("flow kind is invalid");
    instruction.flow = FlowInfo{static_cast<FlowKind>(flow_kind),
                                decode_optional_address(flow_value.at("target")),
                                decode_optional_storage(flow_value.at("indirectTarget")),
                                flow_value.at("fallthrough").get<bool>(),
                                flow_value.at("terminal").get<bool>()};
    instruction.pcode.instruction = decode_address(value.at("pcodeAddress"));
    for (const auto& operation_value : value.at("operations")) {
        const auto opcode = operation_value.at("opcode").get<std::uint16_t>();
        if (opcode > 74U)
            throw std::invalid_argument("p-code opcode is invalid");
        std::vector<StorageLocation> inputs;
        for (const auto& input : operation_value.at("inputs"))
            inputs.push_back(decode_storage(input));
        std::optional<AddressSpaceId> memory_space;
        const bool volatile_access = operation_value.value("volatileAccess", false);
        const bool atomic_access = operation_value.value("atomicAccess", false);
        if (!operation_value.at("memorySpace").is_null()) {
            const auto name = operation_value.at("memorySpace").get<std::string>();
            if (name.empty())
                throw std::invalid_argument("memory space is empty");
            memory_space = AddressSpaceId{name};
        }
        std::optional<std::size_t> source_operand;
        if (operation_value.at("sourceOperand").is_number_unsigned())
            source_operand = operation_value.at("sourceOperand").get<std::size_t>();
        instruction.pcode.operations.emplace_back(static_cast<PcodeOpcode>(opcode),
                                                   decode_optional_storage(operation_value.at("output")),
                                                   std::move(inputs), std::move(memory_space),
                                                   operation_value.at("sequence").get<std::size_t>(), source_operand,
                                                   volatile_access, atomic_access);
    }
    return instruction;
}

/// Selects the instructions that the canonical builder would keep for a function snapshot.
/// @param input Function input whose instruction starts or body ranges define membership.
/// @return Address-ordered pointers to the same in-scope instructions the graph builder consumes.
[[nodiscard]] std::vector<const Instruction*> in_scope_instructions(const GlobalDfgFunctionInput& input) {
    std::set<std::uint64_t> starts(input.function.instruction_starts.begin(), input.function.instruction_starts.end());
    std::vector<const Instruction*> instructions;
    for (const auto& instruction : input.instructions) {
        if (instruction.key.address.space != input.function.key.entry.space)
            continue;
        const bool in_scope = starts.empty() ? input.function.body.contains(instruction.key.address)
                                             : starts.contains(instruction.key.address.offset);
        if (in_scope)
            instructions.push_back(&instruction);
    }
    std::ranges::sort(instructions, {}, [](const Instruction* instruction) {
        return instruction->key.address;
    });
    return instructions;
}

/// Encodes one function input with only fields consumed by graph construction and portable query behavior.
/// @param input Function snapshot, Low P-code, flow, machine effects, and explicit successors to preserve.
/// @return Deterministic function object with in-scope instructions in address order.
[[nodiscard]] Json encode_function_input(const GlobalDfgFunctionInput& input) {
    Json instructions = Json::array();
    for (const auto* instruction : in_scope_instructions(input))
        instructions.push_back(encode_instruction(*instruction));
    Json starts = Json::array();
    for (const auto* instruction : in_scope_instructions(input))
        starts.push_back(instruction->key.address.offset);
    Json successors = Json::array();
    for (const auto& successor : input.explicit_successors)
        successors.push_back(Json{{"source", encode_address(successor.source_instruction)},
                                  {"target", encode_optional_address(successor.target_instruction)},
                                  {"predicate", static_cast<std::uint8_t>(successor.predicate)},
                                  {"transferKind", static_cast<std::uint8_t>(successor.transfer_kind)},
                                  {"caseValue", successor.case_value ? Json(*successor.case_value) : Json{}},
                                  {"guard", successor.guard_expression}});
    return Json{{"function", encode_function_key(input.function.key)},
                {"name", input.function.name},
                {"noReturn", input.function.no_return},
                {"instructionStarts", std::move(starts)},
                {"bodyRevision", input.body_revision},
                {"cfgSuccessorsComplete", input.cfg_successors_complete},
                {"effectProfile", encode_effect_profile(input.effect_profile)},
                {"callingConventionProfile", encode_calling_convention_profile(input.calling_convention_profile)},
                {"memoryBigEndian", input.memory_big_endian ? Json(*input.memory_big_endian) : Json{}},
                {"sourceBodyManifest", input.source_body_manifest
                     ? encode_source_body_manifest(*input.source_body_manifest) : Json{}},
                {"explicitSuccessors", std::move(successors)},
                {"instructions", std::move(instructions)}};
}

/// Decodes one portable function record and restores only the metadata required by the graph builder.
/// @param value JSON object containing one function's machine inputs.
/// @param schema_version Snapshot schema that determines whether explicit no-return metadata is available.
/// @return Rebuilt function input with deterministic instruction identities.
[[nodiscard]] GlobalDfgFunctionInput decode_function_input(const Json& value, std::uint32_t schema_version) {
    GlobalDfgFunctionInput input;
    input.function.key = decode_function_key(value.at("function"));
    input.function.name = value.at("name").get<std::string>();
    if (schema_version >= 4U)
        input.function.no_return = value.at("noReturn").get<bool>();
    input.body_revision = value.at("bodyRevision").get<std::uint64_t>();
    input.cfg_successors_complete = value.at("cfgSuccessorsComplete").get<bool>();
    input.effect_profile = decode_effect_profile(value.at("effectProfile"));
    if (value.contains("callingConventionProfile"))
        input.calling_convention_profile = decode_calling_convention_profile(value.at("callingConventionProfile"));
    if (value.contains("memoryBigEndian") && !value.at("memoryBigEndian").is_null()) {
        if (!value.at("memoryBigEndian").is_boolean())
            throw std::invalid_argument("function memory byte order is invalid");
        input.memory_big_endian = value.at("memoryBigEndian").get<bool>();
    }
    if (schema_version >= 5U) {
        if (!value.contains("sourceBodyManifest"))
            throw std::invalid_argument("schema-v5 function has no source-body manifest field");
        if (!value.at("sourceBodyManifest").is_null())
            input.source_body_manifest = decode_source_body_manifest(value.at("sourceBodyManifest"));
    }
    for (const auto& successor_value : value.at("explicitSuccessors")) {
        const auto predicate = successor_value.at("predicate").get<std::uint8_t>();
        if (predicate > static_cast<std::uint8_t>(recode::core::contracts::GlobalDfgEdgePredicate::unknown))
            throw std::invalid_argument("successor predicate is invalid");
        std::optional<std::uint64_t> case_value;
        if (successor_value.at("caseValue").is_number_unsigned())
            case_value = successor_value.at("caseValue").get<std::uint64_t>();
        auto transfer_kind = GlobalDfgControlTransferKind::normal;
        if (successor_value.contains("transferKind")) {
            const auto encoded_kind = successor_value.at("transferKind").get<std::uint8_t>();
            if (encoded_kind > static_cast<std::uint8_t>(GlobalDfgControlTransferKind::non_returning))
                throw std::invalid_argument("successor transfer kind is invalid");
            transfer_kind = static_cast<GlobalDfgControlTransferKind>(encoded_kind);
        }
        input.explicit_successors.push_back(GlobalDfgControlSuccessor{
            decode_address(successor_value.at("source")), decode_optional_address(successor_value.at("target")),
            static_cast<recode::core::contracts::GlobalDfgEdgePredicate>(predicate), case_value,
            successor_value.at("guard").get<std::string>(), transfer_kind});
    }
    for (const auto& instruction_value : value.at("instructions")) {
        auto instruction = decode_instruction(instruction_value, input.function.key);
        input.function.instruction_starts.push_back(instruction.key.address.offset);
        input.instructions.push_back(std::move(instruction));
    }
    if (input.instructions.empty() || input.function.key.entity.empty() ||
        input.function.key.entry.space.empty() || input.body_revision == 0U)
        throw std::invalid_argument("function input has no identity or instructions");
    return input;
}

/// Builds a stable function ordering key for canonical JSON array ordering.
/// @param function Stable function identity to order.
/// @return Entity, code space, and offset key used only by this codec.
[[nodiscard]] std::string function_order_key(const FunctionKey& function) {
    return function.entity.value() + "@" + function.entry.space.name() + ":" +
           std::to_string(function.entry.offset);
}

} // namespace recode::services::global_dfg::snapshot_detail

export namespace recode::services::global_dfg {

/// Encodes one canonical function input independently of the whole-program target and image inventories.
/// @param input Function identity, in-scope Low P-code, explicit successors, ABI facts, and digest-only body evidence.
/// @return Deterministic, checksummed versioned JSON suitable for one-function repository storage.
/// @errors Returns invalid_argument when the function identity, body manifest, or encoded size is invalid.
[[nodiscard]] recode::core::Result<std::string> encode_global_dfg_function_input(
    const recode::core::contracts::GlobalDfgFunctionInput& input) {
    using namespace recode::services::global_dfg::snapshot_detail;
    constexpr std::size_t maximum_function_input_bytes = 128U * 1024U * 1024U;
    try {
        if (input.function.key.entity.empty() || input.function.key.entry.space.empty() || input.body_revision == 0U ||
            in_scope_instructions(input).empty() || input.explicit_successors.size() > 1000000U ||
            (input.source_body_manifest &&
             !recode::core::contracts::global_dfg_source_body_manifest_is_valid(*input.source_body_manifest)))
            return std::unexpected(invalid_snapshot_error());

        const auto function_record = encode_function_input(input);
        const auto canonical_function_record = function_record.dump();
        const auto digest = "global_dfg_function_input_sha256_v1_" + hypothesis_digest_hex(canonical_function_record);
        auto encoded = Json{{"schemaVersion", 7U}, {"function", function_record}, {"functionDigest", digest}}.dump();
        if (encoded.size() > maximum_function_input_bytes)
            return std::unexpected(invalid_snapshot_error());
        return encoded;
    } catch (const std::exception&) {
        return std::unexpected(invalid_snapshot_error());
    }
}

/// Decodes one independently stored function input without constructing a whole-program JSON snapshot.
/// @param encoded_input Bounded versioned record returned by encode_global_dfg_function_input.
/// @return Canonical input that can be passed directly to the local graph builder.
/// @errors Returns invalid_argument for unsupported schemas, digest mismatch, malformed Low P-code, or records
///         beyond service limits.
[[nodiscard]] recode::core::Result<recode::core::contracts::GlobalDfgFunctionInput>
decode_global_dfg_function_input(std::string_view encoded_input) {
    using namespace recode::services::global_dfg::snapshot_detail;
    constexpr std::size_t maximum_function_input_bytes = 128U * 1024U * 1024U;
    if (encoded_input.empty() || encoded_input.size() > maximum_function_input_bytes)
        return std::unexpected(invalid_snapshot_error());
    try {
        const auto root = Json::parse(encoded_input);
        if (!root.is_object() || !root.contains("schemaVersion") || !root.contains("function") ||
            !root.at("function").is_object())
            return std::unexpected(invalid_snapshot_error());
        const auto schema_version = root.at("schemaVersion").get<std::uint32_t>();
        if (schema_version < 1U || schema_version > 7U ||
            !root.at("function").contains("instructions") ||
            !root.at("function").at("instructions").is_array() ||
            root.at("function").at("instructions").empty() ||
            root.at("function").at("instructions").size() > 1000000U ||
            !root.at("function").contains("explicitSuccessors") ||
            !root.at("function").at("explicitSuccessors").is_array() ||
            root.at("function").at("explicitSuccessors").size() > 1000000U)
            return std::unexpected(invalid_snapshot_error());

        // A repository record's checksum covers the canonical input object, not JSON whitespace or key ordering in
        // the outer envelope. Older whole-program snapshot schemas remain readable without this per-record checksum.
        if (schema_version >= 7U) {
            if (!root.contains("functionDigest") || !root.at("functionDigest").is_string())
                return std::unexpected(invalid_snapshot_error());
            const auto canonical_function_record = root.at("function").dump();
            const auto expected_digest =
                "global_dfg_function_input_sha256_v1_" + hypothesis_digest_hex(canonical_function_record);
            if (root.at("functionDigest").get<std::string>() != expected_digest)
                return std::unexpected(invalid_snapshot_error());
        }

        auto input = decode_function_input(root.at("function"), schema_version);
        if (schema_version < 4U && std::ranges::any_of(
                                      input.explicit_successors, [](const GlobalDfgControlSuccessor& successor) {
                                          return successor.transfer_kind ==
                                                 GlobalDfgControlTransferKind::non_returning;
                                      }))
            return std::unexpected(invalid_snapshot_error());
        return input;
    } catch (const std::exception&) {
        return std::unexpected(invalid_snapshot_error());
    }
}

/// Encodes function-local Low P-code inputs and target overlays in deterministic schema-versioned JSON.
/// @param snapshot Portable function and call-target records to encode.
/// @return Stable JSON text or an invalid-argument diagnostic when the schema or source-body facts are invalid.
[[nodiscard]] recode::core::Result<std::string> encode_global_dfg_snapshot(
    const recode::core::contracts::GlobalDfgPortableSnapshot& snapshot) {
    using namespace recode::services::global_dfg::snapshot_detail;
    try {
        if (snapshot.schema_version != 6U)
            return std::unexpected(invalid_snapshot_error());
        std::vector<const GlobalDfgFunctionInput*> functions;
        functions.reserve(snapshot.functions.size());
        for (const auto& function : snapshot.functions) {
            if (function.source_body_manifest &&
                !recode::core::contracts::global_dfg_source_body_manifest_is_valid(
                    *function.source_body_manifest))
                return std::unexpected(invalid_snapshot_error());
            functions.push_back(&function);
        }
        std::ranges::sort(functions, [](const auto* left, const auto* right) {
            return function_order_key(left->function.key) < function_order_key(right->function.key);
        });
        Json encoded_functions = Json::array();
        for (const auto* function : functions)
            encoded_functions.push_back(encode_function_input(*function));

        std::vector<const GlobalDfgPortableCallTargetSet*> target_sets;
        target_sets.reserve(snapshot.call_targets.size());
        for (const auto& target_set : snapshot.call_targets)
            target_sets.push_back(&target_set);
        std::ranges::sort(target_sets, [](const auto* left, const auto* right) {
            const auto left_key = function_order_key(left->caller) + "/" +
                                  function_order_key(FunctionKey{left->caller.entity, left->call_instruction}) + "/" +
                                  std::to_string(left->pcode_ordinal);
            const auto right_key = function_order_key(right->caller) + "/" +
                                   function_order_key(FunctionKey{right->caller.entity, right->call_instruction}) + "/" +
                                   std::to_string(right->pcode_ordinal);
            return left_key < right_key;
        });
        Json encoded_targets = Json::array();
        for (const auto* target_set : target_sets) {
            auto candidates = target_set->candidates;
            std::ranges::sort(candidates, [](const FunctionKey& left, const FunctionKey& right) {
                return function_order_key(left) < function_order_key(right);
            });
            Json encoded_candidates = Json::array();
            for (const auto& candidate : candidates)
                encoded_candidates.push_back(encode_function_key(candidate));
            auto candidate_entries = target_set->candidate_entries;
            std::ranges::sort(candidate_entries);
            Json encoded_candidate_entries = Json::array();
            for (const auto& entry : candidate_entries)
                encoded_candidate_entries.push_back(encode_address(entry));
            encoded_targets.push_back(Json{{"caller", encode_function_key(target_set->caller)},
                                           {"instruction", encode_address(target_set->call_instruction)},
                                           {"pcodeOrdinal", target_set->pcode_ordinal},
                                           {"candidates", std::move(encoded_candidates)},
                                           {"candidateEntries", std::move(encoded_candidate_entries)},
                                           {"residualUnknown", target_set->residual_unknown},
                                           {"sourceChangeSequence", target_set->source_change_sequence
                                                                        ? Json(*target_set->source_change_sequence)
                                                                        : Json{}}});
        }
        auto machine_data_regions = snapshot.machine_data_regions;
        std::ranges::sort(machine_data_regions, [](const auto& left, const auto& right) {
            return std::tie(left.start.space, left.start.offset) < std::tie(right.start.space, right.start.offset);
        });
        Json encoded_regions = Json::array();
        for (const auto& region : machine_data_regions)
            encoded_regions.push_back(encode_machine_data_region(region));
        auto machine_data_relocations = snapshot.machine_data_relocations;
        std::ranges::sort(machine_data_relocations, [](const auto& left, const auto& right) {
            return std::tie(left.place.space, left.place.offset) < std::tie(right.place.space, right.place.offset);
        });
        Json encoded_relocations = Json::array();
        for (const auto& relocation : machine_data_relocations)
            encoded_relocations.push_back(encode_machine_data_relocation(relocation));
        return Json{{"schemaVersion", snapshot.schema_version},
                    {"defaultCallingConventionProfile",
                     encode_calling_convention_profile(snapshot.default_calling_convention_profile)},
                    {"functions", std::move(encoded_functions)},
                    {"callTargets", std::move(encoded_targets)},
                    {"machineDataRegions", std::move(encoded_regions)},
                    {"machineDataRelocations", std::move(encoded_relocations)}}.dump();
    } catch (const std::exception&) {
        return std::unexpected(invalid_snapshot_error());
    }
}

/// Decodes bounded versioned JSON into portable inputs for transactional service reload.
/// @param encoded_snapshot JSON text produced by encode_global_dfg_snapshot.
/// @return Portable snapshot or a sanitized invalid-argument diagnostic.
[[nodiscard]] recode::core::Result<recode::core::contracts::GlobalDfgPortableSnapshot>
decode_global_dfg_snapshot(std::string_view encoded_snapshot) {
    using namespace recode::services::global_dfg::snapshot_detail;
    constexpr std::size_t maximum_snapshot_bytes = 128U * 1024U * 1024U;
    constexpr std::size_t maximum_function_count = 100000U;
    constexpr std::size_t maximum_target_count = 1000000U;
    constexpr std::size_t maximum_data_region_count = 1000000U;
    constexpr std::size_t maximum_relocation_count = 4000000U;
    if (encoded_snapshot.empty() || encoded_snapshot.size() > maximum_snapshot_bytes)
        return std::unexpected(invalid_snapshot_error());
    try {
        const auto root = Json::parse(encoded_snapshot);
        const auto schema_version = root.at("schemaVersion").get<std::uint32_t>();
        if ((schema_version != 1U && schema_version != 2U && schema_version != 3U && schema_version != 4U &&
             schema_version != 5U && schema_version != 6U) ||
            !root.at("functions").is_array() || !root.at("callTargets").is_array() ||
            root.at("functions").size() > maximum_function_count ||
            root.at("callTargets").size() > maximum_target_count)
            return std::unexpected(invalid_snapshot_error());
        GlobalDfgPortableSnapshot snapshot;
        snapshot.schema_version = schema_version;
        if (root.contains("defaultCallingConventionProfile"))
            snapshot.default_calling_convention_profile =
                decode_calling_convention_profile(root.at("defaultCallingConventionProfile"));
        snapshot.functions.reserve(root.at("functions").size());
        std::set<std::string> function_keys;
        for (const auto& function_value : root.at("functions")) {
            if (!function_value.at("instructions").is_array() ||
                function_value.at("instructions").size() > 1000000U ||
                function_value.at("explicitSuccessors").size() > 1000000U)
                return std::unexpected(invalid_snapshot_error());
            auto function = decode_function_input(function_value, schema_version);
            if (schema_version < 4U && std::ranges::any_of(
                                          function.explicit_successors, [](const GlobalDfgControlSuccessor& edge) {
                                              return edge.transfer_kind ==
                                                     GlobalDfgControlTransferKind::non_returning;
                                          }))
                return std::unexpected(invalid_snapshot_error());
            if (!function_keys.insert(function_order_key(function.function.key)).second)
                return std::unexpected(invalid_snapshot_error());
            snapshot.functions.push_back(std::move(function));
        }
        snapshot.call_targets.reserve(root.at("callTargets").size());
        for (const auto& target_value : root.at("callTargets")) {
            if (!target_value.at("candidates").is_array() || target_value.at("candidates").size() > 100000U)
                return std::unexpected(invalid_snapshot_error());
            GlobalDfgPortableCallTargetSet target_set;
            target_set.caller = decode_function_key(target_value.at("caller"));
            target_set.call_instruction = decode_address(target_value.at("instruction"));
            target_set.pcode_ordinal = target_value.at("pcodeOrdinal").get<std::uint32_t>();
            target_set.residual_unknown = target_value.at("residualUnknown").get<bool>();
            if (target_value.contains("sourceChangeSequence") &&
                !target_value.at("sourceChangeSequence").is_null())
                target_set.source_change_sequence =
                    target_value.at("sourceChangeSequence").get<std::uint64_t>();
            for (const auto& candidate : target_value.at("candidates"))
                target_set.candidates.push_back(decode_function_key(candidate));
            if (target_value.contains("candidateEntries")) {
                if (!target_value.at("candidateEntries").is_array() ||
                    target_value.at("candidateEntries").size() > 100000U)
                    return std::unexpected(invalid_snapshot_error());
                for (const auto& entry : target_value.at("candidateEntries"))
                    target_set.candidate_entries.push_back(decode_address(entry));
            }
            if (!function_keys.contains(function_order_key(target_set.caller)))
                return std::unexpected(invalid_snapshot_error());
            snapshot.call_targets.push_back(std::move(target_set));
        }
        if (schema_version >= 2U) {
            if (!root.contains("machineDataRegions") || !root.at("machineDataRegions").is_array() ||
                !root.contains("machineDataRelocations") || !root.at("machineDataRelocations").is_array() ||
                root.at("machineDataRegions").size() > maximum_data_region_count ||
                root.at("machineDataRelocations").size() > maximum_relocation_count)
                return std::unexpected(invalid_snapshot_error());
            snapshot.machine_data_regions.reserve(root.at("machineDataRegions").size());
            for (const auto& region : root.at("machineDataRegions"))
                snapshot.machine_data_regions.push_back(decode_machine_data_region(region));
            snapshot.machine_data_relocations.reserve(root.at("machineDataRelocations").size());
            for (const auto& relocation : root.at("machineDataRelocations"))
                snapshot.machine_data_relocations.push_back(decode_machine_data_relocation(relocation));
        }
        return snapshot;
    } catch (const std::exception&) {
        // Parse errors may contain a snippet of the serialized request; return only a bounded schema diagnostic.
        return std::unexpected(invalid_snapshot_error());
    }
}

} // namespace recode::services::global_dfg
