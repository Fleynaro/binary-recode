// Module purpose: This module verifies event round-trip, deterministic encoding, and replay compatibility. The checks
// protect the shared core contracts that runtime persistence and analysis depend on.
module;

#include <gtest/gtest.h>

export module recode.core.tests.events;

import recode.core;
import std;

namespace recode::core::tests {
namespace {

/// Verifies event envelope payload fields remain stable for persistence/replay codecs.
TEST(CoreEventTest, EnvelopePayloadLengthAndChecksumAreDeterministic) {
    const auto draft = events::project_created(ProjectId{"codec-project"}, CorrelationId{"codec-correlation"});
    EXPECT_EQ(events::checksum(draft.payload), events::checksum(draft.payload));
    EXPECT_FALSE(draft.payload.empty());
    EXPECT_EQ(events::decode_fields(draft.payload).at("project"), "codec-project");
}

/// Verifies ProjectInputsChanged retries key the complete manifest, not only the binary bytes.
TEST(CoreEventTest, ProjectInputsChangedIdempotencyTracksManifestMetadata) {
    BinaryArtifact artifact;
    artifact.id = ArtifactId{"fixture.exe"};
    artifact.display_name = "fixture.exe";
    artifact.format = "PE";
    artifact.locator = "C:/source/fixture.exe";
    artifact.byte_size = 4096;
    artifact.sha256 = "same-binary-digest";
    const auto original =
        events::project_inputs_changed(ProjectId{"codec-project"}, artifact, CorrelationId{"correlation-one"});
    const auto retry =
        events::project_inputs_changed(ProjectId{"codec-project"}, artifact, CorrelationId{"correlation-two"});

    EXPECT_EQ(original.payload, retry.payload);
    EXPECT_EQ(original.idempotency_key, retry.idempotency_key);

    artifact.locator = "C:/project/.recode/runtime/fixture.exe";
    const auto changed_locator =
        events::project_inputs_changed(ProjectId{"codec-project"}, artifact, CorrelationId{"correlation-three"});
    EXPECT_EQ(events::decode_fields(original.payload).at("sha256"),
              events::decode_fields(changed_locator.payload).at("sha256"));
    EXPECT_NE(original.payload, changed_locator.payload);
    EXPECT_NE(original.idempotency_key, changed_locator.idempotency_key);
}

/// Verifies a standalone no-return analysis fact survives function-event encoding without a full signature.
TEST(CoreEventTest, FunctionStateEventPreservesNoReturnFact) {
    FunctionSnapshot function;
    function.key = FunctionKey{EntityId{"function-engine-abort"}, Address{AddressSpaceId{"ram"}, 0x1320}};
    function.name = "engine_abort";
    function.no_return = true;

    const auto event =
        events::function_state_changed(ProjectId{"codec-project"}, function, CorrelationId{"codec-correlation"});
    EXPECT_EQ(events::decode_fields(event.payload).at("no_return"), "1");

    auto returning_function = function;
    returning_function.no_return = false;
    const auto returning_event = events::function_state_changed(ProjectId{"codec-project"}, returning_function,
                                                                CorrelationId{"codec-correlation"});
    EXPECT_NE(event.idempotency_key, returning_event.idempotency_key);
}

/// Verifies a stable snapshot key changes with prototype payload but remains repeatable across request correlations.
TEST(CoreEventTest, FunctionStateEventIdempotencyTracksSerializedPrototype) {
    FunctionSnapshot function;
    function.key = FunctionKey{EntityId{"function-prototype-idempotency"}, Address{AddressSpaceId{"ram"}, 0x1440}};
    function.name = "decode_value";

    const auto without_signature =
        events::function_state_changed(ProjectId{"codec-project"}, function, CorrelationId{"profile-one"});
    FunctionSignature signature;
    signature.return_type = DataTypeId{"type.uint32"};
    signature.source = "imported";
    function.signature = signature;
    const auto with_signature =
        events::function_state_changed(ProjectId{"codec-project"}, function, CorrelationId{"profile-two"});
    const auto retried_signature =
        events::function_state_changed(ProjectId{"codec-project"}, function, CorrelationId{"profile-three"});

    EXPECT_NE(with_signature.payload, without_signature.payload);
    EXPECT_NE(with_signature.idempotency_key, without_signature.idempotency_key);
    EXPECT_EQ(with_signature.idempotency_key, retried_signature.idempotency_key);
}

/// Verifies durable function events retain every editable signature flag and split ABI storage piece.
TEST(CoreEventTest, FunctionStateEventPreservesCompletePrototype) {
    FunctionSnapshot function;
    function.key = FunctionKey{EntityId{"function-prototype"}, Address{AddressSpaceId{"ram"}, 0x1400}};
    function.name = "decode_value";
    function.namespace_id = NamespaceId{"namespace-functions"};
    FunctionSignature signature;
    signature.comment = "Function documentation; input=value\\path";
    signature.return_type = DataTypeId{"type.uint64"};
    signature.return_storage = {StorageLocation{"register", 0x10, 4}, StorageLocation{"register", 0x18, 4}};
    signature.calling_convention = CallingConvention{"stdcall", "windows-x64"};
    signature.variadic = true;
    signature.no_return = false;
    signature.inline_hint = true;
    signature.this_call = true;
    signature.source = "user";
    signature.parameters.push_back(
        FunctionParameter{"value",
                          DataTypeId{"type.uint32"},
                          {StorageLocation{"register", 0x08, 4}, StorageLocation{"stack", 0x20, 4}},
                          0,
                          true,
                          "input value",
                          "parameter.value"});
    function.signature = signature;

    const auto draft =
        events::function_state_changed(ProjectId{"codec-project"}, function, CorrelationId{"codec-correlation"});
    const auto fields = events::decode_fields(draft.payload);
    EXPECT_EQ(events::encode_fields(fields), draft.payload);
    EXPECT_EQ(fields.at("signature.compiler_spec_id"), "windows-x64");
    EXPECT_EQ(fields.at("signature.comment"), "Function documentation; input=value\\path");
    EXPECT_EQ(fields.at("signature.inline"), "1");
    EXPECT_EQ(fields.at("signature.this_call"), "1");
    EXPECT_EQ(fields.at("signature.return_storage_count"), "2");
    EXPECT_EQ(fields.at("signature.return_storage.1.space"), "register");
    EXPECT_EQ(fields.at("signature.parameter.0.indirect"), "1");
    EXPECT_EQ(fields.at("signature.parameter.0.comment"), "input value");
    EXPECT_EQ(fields.at("signature.parameter.0.id"), "parameter.value");
    EXPECT_EQ(fields.at("signature.parameter.0.storage_count"), "2");
    EXPECT_EQ(fields.at("signature.parameter.0.storage.1.space"), "stack");
}

/// Verifies function events retain basic-block boundaries and edge ownership so CFGs survive projection replay.
TEST(CoreEventTest, FunctionStateEventPreservesBasicBlockGraph) {
    const AddressSpaceId ram{"ram"};
    FunctionSnapshot function;
    function.key = FunctionKey{EntityId{"function-cfg"}, Address{ram, 0x1400}};
    function.name = "conditional_flow";
    function.namespace_id = NamespaceId{"codec-function-namespace"};
    function.external = true;
    function.external_state = FactState::present;
    function.thunk_target = FunctionKey{EntityId{"function-cfg.target"}, Address{ram, 0x1300}};
    function.thunk_target_state = FactState::present;
    function.stack_frame = VariableStorage{{StorageLocation{"stack", 0x20U, 8U}, StorageLocation{"register", 1U, 8U}}};
    function.stack_frame_state = FactState::present;
    function.variables_state = FactState::present;
    VariableDescription committed_local;
    committed_local.id = EntityId{"function-cfg.local.value"};
    committed_local.name = "value";
    committed_local.name_state = FactState::present;
    committed_local.type = DataTypeId{"u64"};
    committed_local.type_state = FactState::present;
    committed_local.storage.pieces.emplace_back("stack", 0x28U, 8U);
    committed_local.storage_state = FactState::present;
    committed_local.live_ranges.push_back(AddressRange{Address{ram, 0x1400}, Address{ram, 0x1404}});
    committed_local.live_ranges_state = FactState::present;
    committed_local.source = "user";
    committed_local.committed = true;
    function.variables.push_back(committed_local);
    // Transient decompiler facts remain available to the caller but are omitted from the durable function event.
    VariableDescription inferred_local;
    inferred_local.id = EntityId{"function-cfg.local.inferred"};
    inferred_local.name = "temporary";
    function.variables.push_back(inferred_local);
    function.instruction_starts = {0x1400, 0x1402, 0x1404};
    function.body.add(AddressRange{Address{ram, 0x1400}, Address{ram, 0x1404}});

    BasicBlock entry;
    entry.id = EntityId{"function-cfg.block.0"};
    entry.kind = BasicBlockKind::entry;
    entry.ranges.add(AddressRange{Address{ram, 0x1400}, Address{ram, 0x1403}});
    entry.instruction_starts = {0x1400, 0x1402};
    entry.successors = {EntityId{"function-cfg.block.1"}};

    BasicBlock exit;
    exit.id = EntityId{"function-cfg.block.1"};
    exit.kind = BasicBlockKind::exit;
    exit.ranges.add(AddressRange{Address{ram, 0x1404}, Address{ram, 0x1404}});
    exit.instruction_starts = {0x1404};
    exit.predecessors = {EntityId{"function-cfg.block.0"}};
    function.blocks = {entry, exit};

    const auto event =
        events::function_state_changed(ProjectId{"codec-project"}, function, CorrelationId{"codec-correlation"});
    const auto fields = events::decode_fields(event.payload);
    EXPECT_EQ(event.schema_version, events::function_event_schema_version);
    auto fields_v5 = fields;
    fields_v5.erase("is_undefined");
    EXPECT_TRUE(events::has_supported_function_event_fields_v5(fields_v5));
    EXPECT_EQ(fields.at("external"), "1");
    EXPECT_EQ(fields.at("thunk_target_id"), "function-cfg.target");
    EXPECT_EQ(fields.at("stack_frame_piece_count"), "2");
    EXPECT_EQ(fields.at("variables_state"), std::to_string(std::to_underlying(FactState::present)));
    EXPECT_EQ(fields.at("variable_count"), "1");
    EXPECT_EQ(fields.at("variable.0.id"), "function-cfg.local.value");
    EXPECT_EQ(fields.at("variable.0.storage_count"), "1");
    EXPECT_EQ(fields.at("variable.0.live_range_count"), "1");
    EXPECT_FALSE(fields.contains("instruction_start_count"));
    EXPECT_FALSE(fields.contains("block.0.instruction_count"));
    EXPECT_EQ(fields.at("block_count"), "2");
    EXPECT_EQ(fields.at("block.0.id"), "function-cfg.block.0");
    EXPECT_EQ(fields.at("block.0.kind"), std::to_string(static_cast<unsigned>(BasicBlockKind::entry)));
    EXPECT_EQ(fields.at("block.0.range_count"), "1");
    EXPECT_EQ(fields.at("block.0.range.0.start"), "5120");
    EXPECT_EQ(fields.at("block.0.range.0.end"), "5123");
    EXPECT_EQ(fields.at("block.0.successor_count"), "1");
    EXPECT_EQ(fields.at("block.0.successor.0"), "function-cfg.block.1");
    EXPECT_EQ(fields.at("block.1.predecessor.0"), "function-cfg.block.0");

    // Listing-derived address vectors must not create different durable revisions when the ranges and CFG are unchanged.
    auto derived_membership_only = function;
    derived_membership_only.instruction_starts.clear();
    derived_membership_only.blocks[0].instruction_starts = {0x1401, 0x1403};
    derived_membership_only.blocks[1].instruction_starts.clear();
    const auto derived_membership_event = events::function_state_changed(
        ProjectId{"codec-project"}, derived_membership_only, CorrelationId{"codec-correlation"});
    EXPECT_EQ(derived_membership_event.payload, event.payload);
    EXPECT_EQ(derived_membership_event.idempotency_key, event.idempotency_key);

    auto changed = function;
    changed.blocks[0].successors.clear();
    const auto changed_event =
        events::function_state_changed(ProjectId{"codec-project"}, changed, CorrelationId{"codec-correlation"});
    EXPECT_NE(event.idempotency_key, changed_event.idempotency_key);

    auto unsupported = fields;
    unsupported.emplace("function.extra", "1");
    EXPECT_FALSE(events::has_supported_function_event_fields_v3(unsupported));
}

/// Verifies entity event codecs keep original spellings as provenance and store only C++-safe public names.
TEST(CoreEventTest, FunctionAndTypeNamesAreNormalizedWhileOriginalSpellingsStayInEvents) {
    const auto ram = AddressSpaceId{"ram"};
    FunctionSnapshot function;
    function.key = FunctionKey{EntityId{"function-template-like-name"}, Address{ram, 0x1400U}};
    function.name = "crt_seh_guarded_call<int>";
    function.namespace_id = NamespaceId{"namespace-functions"};
    function.undefined = true;
    const auto function_event = events::function_state_changed(
        ProjectId{"codec-project"}, function, CorrelationId{"codec-correlation"});
    const auto function_fields = events::decode_fields(function_event.payload);
    EXPECT_EQ(function_event.schema_version, 6U);
    EXPECT_EQ(function_fields.at("name"), "crt_seh_guarded_call_int");
    EXPECT_EQ(function_fields.at("source_name"), "crt_seh_guarded_call<int>");
    EXPECT_EQ(function_fields.at("namespace_id"), "namespace-functions");
    EXPECT_EQ(function_fields.at("is_undefined"), "1");
    EXPECT_TRUE(events::has_supported_function_event_fields_v6(function_fields));
    auto invalid_undefined_import = function_fields;
    invalid_undefined_import["external"] = "1";
    invalid_undefined_import["external_state"] = std::to_string(std::to_underlying(FactState::present));
    EXPECT_FALSE(events::has_supported_function_event_fields_v6(invalid_undefined_import));
    EXPECT_TRUE(events::has_supported_function_event_schema(function_event.schema_version, function_fields));
    auto legacy_function_v4_fields = function_fields;
    legacy_function_v4_fields.erase("namespace_id");
    legacy_function_v4_fields.erase("is_undefined");
    EXPECT_TRUE(events::has_supported_function_event_schema(4U, legacy_function_v4_fields));
    auto legacy_function_fields = legacy_function_v4_fields;
    legacy_function_fields.erase("source_name");
    EXPECT_TRUE(events::has_supported_function_event_schema(3U, legacy_function_fields));

    DataTypeDescriptor type;
    type.id = "type.lambda-like-name";
    type.name = "lambda<captured_state>";
    type.kind = DataTypeKind::structure;
    type.namespace_id = NamespaceId{"namespace-types"};
    const auto type_event = events::type_state_changed(
        ProjectId{"codec-project"}, type, CorrelationId{"codec-correlation-ns"});
    const auto type_fields = events::decode_fields(type_event.payload);
    EXPECT_EQ(type_event.schema_version, events::type_event_schema_version);
    EXPECT_EQ(type_fields.at("namespace_id"), "namespace-types");
    EXPECT_EQ(type_fields.at("name"), "lambda_captured_state");
    EXPECT_EQ(type_fields.at("source_name"), "lambda<captured_state>");
    EXPECT_TRUE(events::has_supported_type_event_schema(type_event.schema_version, type_fields));

    Symbol symbol;
    symbol.id = EntityId{"symbol-namespaced"};
    symbol.name = "Ped";
    symbol.namespace_name = "engine";
    symbol.namespace_id = NamespaceId{"namespace-symbols"};
    const auto symbol_event = events::symbol_state_changed(
        ProjectId{"codec-project"}, symbol, CorrelationId{"codec-correlation-symbol"});
    const auto symbol_fields = events::decode_fields(symbol_event.payload);
    EXPECT_EQ(symbol_event.schema_version, 5U);
    EXPECT_EQ(symbol_fields.at("namespace_id"), "namespace-symbols");
    EXPECT_TRUE(events::has_supported_symbol_event_fields_v5(symbol_fields));
    EXPECT_TRUE(events::has_supported_symbol_event_schema(symbol_event.schema_version, symbol_fields));
    auto legacy_symbol_fields = symbol_fields;
    legacy_symbol_fields.erase("namespace_id");
    EXPECT_TRUE(events::has_supported_symbol_event_schema(4U, legacy_symbol_fields));
    EXPECT_TRUE(events::validate_active_event_schema("FunctionStateChanged", 3U));
    EXPECT_TRUE(events::validate_active_event_schema("TypeStateChanged", events::type_event_schema_version));
}

/// Verifies point listing events preserve typed operands and cross-space flow facts through the core wire codec.
TEST(CoreEventTest, ListingStateEventPreservesTypedOperandAndFlowMetadata) {
    Instruction instruction;
    instruction.key = InstructionKey{EntityId{"instruction-typed-facts"}, Address{AddressSpaceId{"ram"}, 0x5000U}};
    instruction.length = 4U;
    instruction.bytes = Bytes{std::vector<std::uint8_t>{0x48U, 0x8bU, 0x01U, 0x90U}};
    instruction.instruction_mask = {0xffU, 0xf0U, 0xffU, 0xffU};
    instruction.mnemonic = "call";
    instruction.assembly = "call register_target";
    instruction.architecture = "x86-64";
    instruction.provenance = "user-analysis";
    instruction.flow.kind = FlowKind::indirect_call;
    instruction.flow.target = Address{AddressSpaceId{"overlay"}, 0x12345678U};
    instruction.flow.indirect_target = StorageLocation{"register", 0x18U, 8U};
    instruction.flow.has_fallthrough = false;
    instruction.flow.terminal = true;
    InstructionOperand operand;
    operand.text = "register_target+0x4";
    operand.kind = OperandKind::memory;
    operand.scalar = Scalar{0xf0000004U, 32U, true, false, true};
    operand.address = Address{AddressSpaceId{"overlay"}, 0xf0000004U};
    operand.register_value = RegisterDescriptor{"rax", StorageLocation{"register", 0U, 8U}, "RAX",
                                                std::string{"xmm0"}, 16U, 32U};
    operand.value_mask = {0xf0U, 0x0fU};
    operand.objects.push_back(OperandObject{OperandObject::Kind::address, -4, false, true, true});
    instruction.operands.push_back(operand);

    const auto event = events::listing_state_changed(ProjectId{"codec-project"}, instruction,
                                                      CorrelationId{"codec-correlation"});
    const auto decoded = events::decode_listing_state_payload(event.payload);
    ASSERT_TRUE(decoded) << (decoded ? "" : decoded.error().message);
    EXPECT_EQ(event.schema_version, events::listing_state_event_schema_version);
    EXPECT_EQ(event.payload, events::encode_fields(events::decode_fields(event.payload)));
    EXPECT_EQ(decoded->key, instruction.key);
    EXPECT_EQ(decoded->architecture, instruction.architecture);
    EXPECT_EQ(decoded->provenance, instruction.provenance);
    EXPECT_EQ(decoded->flow.kind, instruction.flow.kind);
    EXPECT_EQ(decoded->flow.target, instruction.flow.target);
    EXPECT_EQ(decoded->flow.indirect_target, instruction.flow.indirect_target);
    EXPECT_EQ(decoded->flow.has_fallthrough, instruction.flow.has_fallthrough);
    EXPECT_EQ(decoded->flow.terminal, instruction.flow.terminal);
    ASSERT_EQ(decoded->operands.size(), 1U);
    const auto& decoded_operand = decoded->operands.front();
    EXPECT_EQ(decoded_operand.text, operand.text);
    EXPECT_EQ(decoded_operand.kind, operand.kind);
    EXPECT_EQ(decoded_operand.scalar, operand.scalar);
    EXPECT_EQ(decoded_operand.address, operand.address);
    ASSERT_TRUE(decoded_operand.register_value);
    EXPECT_EQ(decoded_operand.register_value->name, "rax");
    EXPECT_EQ(decoded_operand.register_value->storage, operand.register_value->storage);
    EXPECT_EQ(decoded_operand.register_value->display_name, "RAX");
    EXPECT_EQ(decoded_operand.register_value->parent, operand.register_value->parent);
    EXPECT_EQ(decoded_operand.register_value->bit_offset, 16U);
    EXPECT_EQ(decoded_operand.register_value->bit_size, 32U);
    EXPECT_EQ(decoded_operand.value_mask, operand.value_mask);
    ASSERT_EQ(decoded_operand.objects.size(), 1U);
    EXPECT_EQ(decoded_operand.objects.front().value, -4);
    EXPECT_TRUE(decoded_operand.objects.front().address_scalar);
    EXPECT_TRUE(decoded_operand.objects.front().relocated);
    auto fields = events::decode_fields(event.payload);
    EXPECT_TRUE(events::has_supported_listing_state_fields_v2(fields));
    fields.emplace("operand.unrecognized", "unexpected");
    EXPECT_FALSE(events::has_supported_listing_state_fields_v2(fields));
}

/// Verifies the allocation-light snapshot writer retains lexicographic keys across multi-digit operand/object indices.
TEST(CoreEventTest, ListingStatePayloadKeepsCanonicalOrderingForMultiDigitIndices) {
    Instruction instruction;
    instruction.key = InstructionKey{EntityId{"instruction-canonical-snapshot"},
                                     Address{AddressSpaceId{"ram"}, 0x6000U}};
    instruction.length = 1U;
    instruction.bytes = Bytes{std::vector<std::uint8_t>{0x90U}};
    instruction.mnemonic = "nop";
    instruction.architecture = "x86-64";
    for (std::size_t operand_index{}; operand_index < 12U; ++operand_index) {
        InstructionOperand operand;
        operand.text = "operand-" + std::to_string(operand_index);
        operand.kind = OperandKind::immediate;
        for (std::size_t object_index{}; object_index < 12U; ++object_index) {
            operand.objects.push_back(OperandObject{OperandObject::Kind::address,
                                                    static_cast<std::int64_t>(object_index), false, false, false});
        }
        instruction.operands.push_back(std::move(operand));
    }

    const auto payload = events::listing_state_payload(instruction);
    EXPECT_EQ(events::encode_fields(events::decode_fields(payload)), payload);
    const auto decoded = events::decode_listing_state_payload(payload);
    ASSERT_TRUE(decoded) << (decoded ? "" : decoded.error().message);
    ASSERT_EQ(decoded->operands.size(), 12U);
    EXPECT_EQ(decoded->operands.front().objects.size(), 12U);
}

/// Verifies analyzer reconciliation compares canonical facts directly and retains the wire comparison's derived-field
/// exclusions.
TEST(CoreEventTest, ListingReconciliationComparisonIgnoresOnlyDerivedPcodeAndObjectValues) {
    Instruction decoded;
    decoded.key = InstructionKey{EntityId{"instruction-reconcile"}, Address{AddressSpaceId{"ram"}, 0x7000U}};
    decoded.length = 5U;
    decoded.bytes = Bytes{std::vector<std::uint8_t>{0x48U, 0x89U, 0xD8U, 0x90U, 0x90U}};
    decoded.mnemonic = "mov";
    decoded.assembly = "RAX,RBX";
    decoded.architecture = "x86";
    decoded.provenance = "sleigh";
    decoded.flow.kind = FlowKind::none;
    InstructionOperand operand;
    operand.text = "RAX";
    operand.kind = OperandKind::register_value;
    operand.scalar = Scalar{0x1234U, 64U, false, false, false};
    operand.objects.push_back(OperandObject{OperandObject::Kind::scalar, 0x1234, true, false, false});
    decoded.operands.push_back(std::move(operand));

    auto persisted = decoded;
    persisted.pcode.operations.resize(2U);
    persisted.operands.front().objects.front().value = 0x5678;
    EXPECT_TRUE(events::listing_state_equivalent_for_reconciliation(decoded, persisted));

    persisted = decoded;
    persisted.assembly = "RAX,RCX";
    EXPECT_FALSE(events::listing_state_equivalent_for_reconciliation(decoded, persisted));

    persisted = decoded;
    persisted.operands.front().scalar->value += 1U;
    EXPECT_FALSE(events::listing_state_equivalent_for_reconciliation(decoded, persisted));
}

} // namespace
} // namespace recode::core::tests
