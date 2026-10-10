// Module purpose: This test module verifies that canonical function signatures and exact import-tail evidence are
// projected into native decompiler providers without losing ABI storage order or call-target identity.
module;

#include <gtest/gtest.h>

export module recode.service.decompiler.tests.provider;

import std;
import recode.core;
import recode.service.decompiler;

namespace recode::services::decompiler::tests {

/// Preserves all ABI inputs represented by a root signature and records a separate miss without a project query.
TEST(DecompilerServicePrototypeProvider, PreservesRootSignatureStorageAndBehaviorFlags) {
    const core::AddressSpaceId code_space{"ram"};
    core::FunctionSnapshot root;
    root.key = core::FunctionKey{core::EntityId{"prototype-provider-root"}, core::Address{code_space, 0x1000U}};
    root.name = "aggregate_call";
    root.no_return = true;

    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{"Pair"};
    signature.return_storage = {core::StorageLocation{"register", 0x10U, 8U},
                                core::StorageLocation{"register", 0U, 8U}};
    signature.calling_convention = core::CallingConvention{"windows-x64", "x64-test"};
    signature.no_return = true;
    signature.inline_hint = true;
    signature.variadic = true;

    core::FunctionParameter split_parameter;
    split_parameter.name = "split_value";
    split_parameter.type = core::DataTypeId{"Pair"};
    split_parameter.storage = {core::StorageLocation{"register", 0x20U, 8U}, core::StorageLocation{"stack", 0x28U, 8U}};
    split_parameter.ordinal = 0U;
    signature.parameters.push_back(split_parameter);

    core::FunctionParameter scalar_parameter;
    scalar_parameter.name = "count";
    scalar_parameter.type = core::DataTypeId{"uint32_t"};
    scalar_parameter.storage = {core::StorageLocation{"register", 0x30U, 4U}};
    scalar_parameter.ordinal = 1U;
    scalar_parameter.indirect = true;
    signature.parameters.push_back(scalar_parameter);
    root.signature = signature;

    QueryPrototypeProvider provider{nullptr, code_space, root};
    const auto projected = provider.prototype_at(root.key.entry.offset);
    ASSERT_TRUE(projected);
    EXPECT_EQ(projected->calling_convention, "windows-x64");
    EXPECT_EQ(projected->return_type, "Pair");
    EXPECT_FALSE(projected->return_storage);
    EXPECT_EQ(projected->return_storage_pieces,
              (std::vector<recode::decompiler::Storage>{{"register", 0x10U, 8U}, {"register", 0U, 8U}}));
    ASSERT_EQ(projected->parameters.size(), 2U);
    EXPECT_EQ(projected->parameters[0].storage_pieces,
              (std::vector<recode::decompiler::Storage>{{"register", 0x20U, 8U}, {"stack", 0x28U, 8U}}));
    EXPECT_EQ(projected->parameters[1].storage, (recode::decompiler::Storage{"register", 0x30U, 4U}));
    EXPECT_TRUE(projected->parameters[1].indirect_storage);
    EXPECT_TRUE(projected->no_return);
    EXPECT_TRUE(projected->inline_function);
    EXPECT_TRUE(projected->variadic);

    EXPECT_FALSE(provider.prototype_at(0x2000U));
    const auto captured = provider.captured_prototype_assumptions();
    ASSERT_TRUE(captured);
    ASSERT_EQ(captured->size(), 2U);
    EXPECT_EQ((*captured)[0].function_address, root.key.entry);
    ASSERT_TRUE((*captured)[0].prototype);
    EXPECT_EQ((*captured)[0].prototype->parameters[0].storage_pieces, signature.parameters[0].storage);
    EXPECT_FALSE((*captured)[1].prototype);
    EXPECT_EQ((*captured)[1].function_address.offset, 0x2000U);
}

/// Recovers scalar float register slots from the Windows x64 positional ABI when the PDB signature omits storage.
TEST(DecompilerServicePrototypeProvider, InfersWindowsX64FloatParameterStorage) {
    const core::AddressSpaceId code_space{"ram"};
    constexpr std::string_view float_id{"type.test.float"};
    constexpr std::string_view integer_id{"type.test.uint32"};
    auto types = std::make_shared<ProjectTypeSnapshot>();
    core::DataTypeDescriptor float_type;
    float_type.id = float_id;
    float_type.name = "float";
    float_type.kind = core::DataTypeKind::floating_point;
    float_type.size = 4U;
    types->by_id.emplace(float_type.id, float_type);
    core::DataTypeDescriptor integer_type;
    integer_type.id = integer_id;
    integer_type.name = "uint32_t";
    integer_type.kind = core::DataTypeKind::unsigned_integer;
    integer_type.size = 4U;
    types->by_id.emplace(integer_type.id, integer_type);

    core::FunctionSnapshot root;
    root.key = core::FunctionKey{core::EntityId{"windows-float-prototype"}, core::Address{code_space, 0x3000U}};
    root.name = "combine_float";
    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{std::string{float_id}};
    signature.calling_convention = core::CallingConvention{"__cdecl", "windows"};
    signature.parameters = {
        core::FunctionParameter{"left", core::DataTypeId{std::string{float_id}}, {}, 0U},
        core::FunctionParameter{"right", core::DataTypeId{std::string{float_id}}, {}, 1U},
        core::FunctionParameter{"count", core::DataTypeId{std::string{integer_id}}, {}, 2U},
    };
    root.signature = signature;

    QueryPrototypeProvider provider{nullptr, code_space, root, {}, recode::decompiler::make_x86_64_architecture(),
                                    types};
    const auto projected = provider.prototype_at(root.key.entry.offset);

    ASSERT_TRUE(projected);
    ASSERT_EQ(projected->parameters.size(), 3U);
    EXPECT_EQ(projected->parameters[0].storage, (recode::decompiler::Storage{"register", 0x1200U, 4U}));
    EXPECT_EQ(projected->parameters[1].storage, (recode::decompiler::Storage{"register", 0x1240U, 4U}));
    EXPECT_FALSE(projected->parameters[2].storage);
    EXPECT_EQ(provider.inferred_float_parameter_storage_count(), 2U);
}

/// Uses the native scalar floating identity so PDB spellings do not introduce redundant casts in arithmetic output.
TEST(DecompilerServiceTypeProvider, MapsFloatingTypesToNativeScalarIdentity) {
    auto types = std::make_shared<ProjectTypeSnapshot>();
    core::DataTypeDescriptor float_type;
    float_type.id = "type.test.source_float";
    float_type.name = "float";
    float_type.kind = core::DataTypeKind::floating_point;
    float_type.size = 4U;
    types->by_id.emplace(float_type.id, float_type);

    QueryTypeProvider provider{types};
    const auto projected = provider.type_named(float_type.id);

    ASSERT_TRUE(projected);
    EXPECT_EQ(projected->name, "float4");
    EXPECT_EQ(projected->kind, recode::decompiler::TypeKind::floating_point);
    EXPECT_EQ(projected->size, 4U);
}

/// Keeps import recovery restricted to an unconditional indirect jump through an exact imported IAT slot.
TEST(DecompilerServicePrototypeProvider, IdentifiesOnlyExactImportedIndirectTailJumps) {
    const core::AddressSpaceId code_space{"ram"};
    constexpr std::uint64_t call_site = 0x140003C8CU;
    constexpr std::uint64_t iat_slot = 0x14000C0D8U;

    core::DecodedInstruction jump;
    jump.address = call_site;
    jump.mnemonic = "JMP";
    jump.flow.kind = core::FlowKind::indirect_branch;
    jump.pcode.push_back(core::PcodeOp{core::PcodeOpcode::branch_ind, std::nullopt,
                                       {core::StorageLocation{"ram", iat_slot, 8U}}});

    core::Symbol import;
    import.address = core::Address{code_space, iat_slot};
    import.name = "FlsGetValue";
    import.kind = core::SymbolKind::external;
    import.source = core::SymbolSource::import;

    const std::array<core::DecodedInstruction, 1> instructions{jump};
    const std::array<core::Symbol, 1> imports{import};
    const auto targets = identify_imported_tail_calls(instructions, imports, code_space);
    ASSERT_EQ(targets.size(), 1U);
    EXPECT_EQ(targets.front().call_address, call_site);
    ASSERT_TRUE(targets.front().imported_symbol.address);
    EXPECT_EQ(targets.front().imported_symbol.address->offset, iat_slot);
    EXPECT_EQ(targets.front().imported_symbol.name, "FlsGetValue");

    auto non_import = import;
    non_import.source = core::SymbolSource::analysis;
    EXPECT_TRUE(identify_imported_tail_calls(instructions, std::array{non_import}, code_space).empty());

    auto non_jump = jump;
    non_jump.flow.kind = core::FlowKind::indirect_call;
    EXPECT_TRUE(identify_imported_tail_calls(std::array{non_jump}, imports, code_space).empty());

    auto other_space_jump = jump;
    other_space_jump.pcode.front().inputs.front().space = core::AddressSpaceId{"other"};
    EXPECT_TRUE(identify_imported_tail_calls(std::array{other_space_jump}, imports, code_space).empty());
}

/// Names a CALLIND only when its pointer is copied from an exact imported slot and honors its persisted no-return edge.
TEST(DecompilerServicePrototypeProvider, IdentifiesImportedIndirectCallsAndNoReturnReferences) {
    const core::AddressSpaceId code_space{"ram"};
    constexpr std::uint64_t call_site = 0x14000189AU;
    constexpr std::uint64_t iat_slot = 0x14000C028U;
    const core::StorageLocation target_value{"unique", 0x75000U, 8U};

    core::DecodedInstruction call;
    call.address = call_site;
    call.mnemonic = "CALL";
    call.flow.kind = core::FlowKind::indirect_call;
    call.pcode.push_back(core::PcodeOp{core::PcodeOpcode::copy, target_value,
                                       {core::StorageLocation{code_space, iat_slot, 8U}}});
    call.pcode.push_back(core::PcodeOp{core::PcodeOpcode::call_ind, std::nullopt, {target_value}});

    core::Symbol import;
    import.address = core::Address{code_space, iat_slot};
    import.name = "ExitProcess";
    import.kind = core::SymbolKind::external;
    import.source = core::SymbolSource::import;

    const std::array<core::Symbol, 1> imports{import};
    const auto target = identify_imported_indirect_call(call, imports, code_space);
    ASSERT_TRUE(target);
    EXPECT_EQ(target->call_address, call_site);
    ASSERT_TRUE(target->imported_symbol.address);
    EXPECT_EQ(target->imported_symbol.address->offset, iat_slot);
    EXPECT_EQ(target->imported_symbol.name, "ExitProcess");

    core::Reference no_return_reference;
    no_return_reference.source = core::Address{code_space, call_site};
    no_return_reference.target = core::Address{code_space, iat_slot};
    no_return_reference.kind = core::ReferenceKind::computed_call;
    no_return_reference.flow_override =
        core::FlowOverride{core::Address{code_space, call_site}, "call_return", core::Address{code_space, iat_slot}};
    const std::array<core::Reference, 1> no_return_references{no_return_reference};
    EXPECT_TRUE(imported_call_is_non_returning(no_return_references, call_site, iat_slot, code_space, false,
                                               std::nullopt));

    auto returning_reference = no_return_reference;
    returning_reference.flow_override.reset();
    EXPECT_FALSE(imported_call_is_non_returning(std::array{returning_reference}, call_site, iat_slot, code_space, false,
                                                std::nullopt));
    auto wrong_target_reference = no_return_reference;
    wrong_target_reference.target = core::Address{code_space, iat_slot + 8U};
    EXPECT_FALSE(imported_call_is_non_returning(std::array{wrong_target_reference}, call_site, iat_slot, code_space,
                                                false, std::nullopt));
    EXPECT_TRUE(imported_call_is_non_returning(std::span<const core::Reference>{}, call_site, iat_slot, code_space, true,
                                               call_site));
    EXPECT_FALSE(imported_call_is_non_returning(std::span<const core::Reference>{}, call_site, iat_slot, code_space, true,
                                                call_site + 1U));
    EXPECT_FALSE(imported_call_is_non_returning(std::span<const core::Reference>{}, call_site, iat_slot, code_space, false,
                                                call_site));

    auto non_import = import;
    non_import.source = core::SymbolSource::analysis;
    EXPECT_FALSE(identify_imported_indirect_call(call, std::array{non_import}, code_space));
    auto register_indirect_call = call;
    register_indirect_call.pcode.front().inputs.front().space = core::AddressSpaceId{"register"};
    EXPECT_FALSE(identify_imported_indirect_call(register_indirect_call, imports, code_space));
}

/// Keeps statically addressed indirect-branch operands dynamic so read-only folding cannot turn pointer cells into constants.
TEST(DecompilerServiceMemoryProvider, IdentifiesIndirectBranchStorageSlots) {
    const core::AddressSpaceId code_space{"ram"};
    core::Instruction first_jump;
    first_jump.flow.kind = core::FlowKind::indirect_branch;
    first_jump.flow.indirect_target = core::StorageLocation{"ram", 0x14000C1E8U, 8U};
    core::Instruction duplicate_jump;
    duplicate_jump.flow.kind = core::FlowKind::indirect_branch;
    duplicate_jump.flow.indirect_target = core::StorageLocation{"ram", 0x14000C170U, 8U};
    core::Instruction repeated_jump;
    repeated_jump.flow.kind = core::FlowKind::indirect_branch;
    repeated_jump.flow.indirect_target = core::StorageLocation{"ram", 0x14000C1E8U, 8U};
    core::Instruction direct_branch;
    direct_branch.flow.kind = core::FlowKind::branch;
    direct_branch.flow.indirect_target = core::StorageLocation{"ram", 0x14000C100U, 8U};
    core::Instruction register_jump;
    register_jump.flow.kind = core::FlowKind::indirect_branch;
    register_jump.flow.indirect_target = core::StorageLocation{"register", 0x80U, 8U};
    core::Instruction unresolved_jump;
    unresolved_jump.flow.kind = core::FlowKind::indirect_branch;
    core::Instruction pcode_only_jump;
    pcode_only_jump.pcode.operations.push_back(core::PcodeOp{
        core::PcodeOpcode::branch_ind, std::nullopt, {core::StorageLocation{"ram", 0x14000C1A0U, 8U}}});
    core::Instruction persisted_jump;
    persisted_jump.flow.kind = core::FlowKind::indirect_branch;
    core::DecodedInstruction decoded_jump;
    decoded_jump.flow.kind = core::FlowKind::indirect_branch;
    decoded_jump.flow.target = core::StorageLocation{"ram", 0x14000C1B0U, 8U};
    decoded_jump.pcode.push_back(
        core::PcodeOp{core::PcodeOpcode::branch_ind, std::nullopt, {core::StorageLocation{"ram", 0x14000C1B0U, 8U}}});
    const auto redecoded_jump = core::materialize_decoded_instruction(
        decoded_jump, core::Address{code_space, 0x140008A4FU});

    const std::array instructions{first_jump, duplicate_jump, repeated_jump, direct_branch, register_jump,
                                  unresolved_jump, pcode_only_jump, persisted_jump, redecoded_jump};
    EXPECT_EQ(identify_indirect_branch_storage_slots(instructions, code_space),
              (std::vector<std::uint64_t>{0x14000C170U, 0x14000C1A0U, 0x14000C1B0U, 0x14000C1E8U}));
}

} // namespace recode::services::decompiler::tests
