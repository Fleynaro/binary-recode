// Module purpose: This test module verifies that canonical function signatures and exact import-tail evidence are
// projected into native decompiler providers without losing ABI storage order or call-target identity.
module;

#include <gtest/gtest.h>

export module recode.service.decompiler.tests.provider;

import std;
import recode.core;
import recode.service.decompiler;

namespace recode::services::decompiler::tests {

/// Prefers primary user names, retains secondary semantic names, and accepts named exports marked as defaults.
TEST(DecompilerServiceSymbolProvider, PreservesPrimaryNamedProjectDataSymbols) {
    const core::AddressSpaceId ram{"ram"};
    const core::Address global_address{ram, 0x140017ab4U};
    const core::Address secondary_address{ram, global_address.offset + 8U};

    core::Symbol pdb_global;
    pdb_global.id = core::EntityId{"pdb-engine-state"};
    pdb_global.address = global_address;
    pdb_global.name = "engine_state";
    pdb_global.kind = core::SymbolKind::data;
    pdb_global.primary = false;
    pdb_global.source = core::SymbolSource::pdb;
    pdb_global.source_priority = 3;

    core::Symbol user_global = pdb_global;
    user_global.id = core::EntityId{"user-engine-state"};
    user_global.name = "renamed_engine_state";
    user_global.primary = true;
    user_global.source = core::SymbolSource::user;
    user_global.source_priority = 4;

    core::Symbol generated_default = pdb_global;
    generated_default.id = core::EntityId{"default-engine-state"};
    generated_default.name = "DAT_140017ab4";
    generated_default.source = core::SymbolSource::default_name;
    generated_default.source_priority = 1;

    core::Symbol non_primary = pdb_global;
    non_primary.id = core::EntityId{"secondary-engine-state"};
    non_primary.name = "secondary_engine_state";
    non_primary.primary = false;
    non_primary.source_priority = 3;

    core::Symbol secondary_fallback = pdb_global;
    secondary_fallback.id = core::EntityId{"secondary-fallback-global"};
    secondary_fallback.address = secondary_address;
    secondary_fallback.name = "secondary_fallback_global";

    core::Symbol secondary_default = secondary_fallback;
    secondary_default.id = core::EntityId{"default-fallback-global"};
    secondary_default.name = "DAT_140017abc";
    secondary_default.primary = true;
    secondary_default.source = core::SymbolSource::default_name;
    secondary_default.source_priority = 1;

    core::Symbol named_export = pdb_global;
    named_export.id = core::EntityId{"export-26"};
    named_export.address = core::Address{ram, global_address.offset + 0x10U};
    named_export.name = "engine_state_export";
    named_export.primary = true;
    named_export.source = core::SymbolSource::default_name;
    named_export.source_priority = 1;

    core::Symbol function_symbol = pdb_global;
    function_symbol.id = core::EntityId{"function-at-global-address"};
    function_symbol.name = "unrelated_function";
    function_symbol.kind = core::SymbolKind::function;
    function_symbol.source_priority = 5;

    core::Symbol foreign_space = pdb_global;
    foreign_space.id = core::EntityId{"foreign-engine-state"};
    foreign_space.address = core::Address{core::AddressSpaceId{"overlay"}, global_address.offset};
    foreign_space.name = "foreign_engine_state";
    foreign_space.source_priority = 5;

    core::DataObject data_object;
    data_object.id = core::EntityId{"engine-state-storage"};
    data_object.range = core::AddressRange{global_address, core::Address{ram, global_address.offset + 3U}};
    core::DataObject secondary_data_object;
    secondary_data_object.id = core::EntityId{"secondary-global-storage"};
    secondary_data_object.range = core::AddressRange{secondary_address,
                                                    core::Address{ram, secondary_address.offset + 3U}};
    const std::array symbols{pdb_global, user_global, generated_default, non_primary, secondary_fallback,
                             secondary_default, named_export, function_symbol, foreign_space};
    const std::array data_objects{data_object, secondary_data_object};

    const auto descriptions = project_data_symbol_descriptions(symbols, data_objects, ram);

    ASSERT_EQ(descriptions.size(), 3U);
    EXPECT_EQ(descriptions.front().address, global_address.offset);
    EXPECT_EQ(descriptions.front().space, "ram");
    EXPECT_EQ(descriptions.front().kind, recode::decompiler::SymbolKind::data);
    EXPECT_EQ(descriptions.front().name, "renamed_engine_state");
    EXPECT_EQ(descriptions.front().size, 4U);
    EXPECT_TRUE(descriptions.front().type_name.empty());
    EXPECT_EQ(descriptions[1].address, secondary_address.offset);
    EXPECT_EQ(descriptions[1].name, "secondary_fallback_global");
    EXPECT_EQ(descriptions[2].address, named_export.address->offset);
    EXPECT_EQ(descriptions[2].name, "engine_state_export");
}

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

/// Allows CALL_RETURN only when every exact computed-jump edge names a compatible returning function outside the root.
TEST(DecompilerServiceFlowProvider, RequiresCompleteCompatibleIndirectTailTargets) {
    const core::AddressSpaceId code_space{"ram"};
    constexpr std::uint64_t root_entry = 0x140001290U;
    constexpr std::uint64_t branch_address = 0x1400012A2U;
    const std::array<std::uint64_t, 3> target_addresses{0x1400010E0U, 0x1400010F0U, 0x140001100U};

    core::FunctionSnapshot root;
    root.key.entry = core::Address{code_space, root_entry};
    root.body.add(core::AddressRange{core::Address{code_space, root_entry},
                                     core::Address{code_space, branch_address}});
    root.signature = core::FunctionSignature{};
    root.signature->return_type = core::DataTypeId{"type.test.uint"};

    core::Instruction branch;
    branch.key.address = core::Address{code_space, branch_address};
    branch.mnemonic = "JMP RAX";
    branch.flow.kind = core::FlowKind::indirect_branch;

    std::vector<core::Reference> references;
    std::vector<core::FunctionSnapshot> target_functions;
    for (const std::uint64_t target_address : target_addresses) {
        core::Reference reference;
        reference.source = branch.key.address;
        reference.target = core::Address{code_space, target_address};
        reference.kind = core::ReferenceKind::computed_jump;
        references.push_back(std::move(reference));

        core::FunctionSnapshot target;
        target.key.entry = core::Address{code_space, target_address};
        target.body.add(core::AddressRange{target.key.entry,
                                           core::Address{code_space, target_address + 2U}});
        target.signature = core::FunctionSignature{};
        target.signature->return_type = root.signature->return_type;
        target_functions.push_back(std::move(target));
    }

    EXPECT_TRUE(has_compatible_indirect_tail_targets(root, branch, references, target_functions, code_space));

    // An analyzer that missed any destination must not turn only a subset into a call-return edge.
    target_functions.pop_back();
    EXPECT_FALSE(has_compatible_indirect_tail_targets(root, branch, references, target_functions, code_space));
    target_functions.push_back(core::FunctionSnapshot{});
    target_functions.back().key.entry = core::Address{code_space, target_addresses.back()};
    target_functions.back().body.add(core::AddressRange{target_functions.back().key.entry,
                                                        core::Address{code_space, target_addresses.back() + 2U}});
    target_functions.back().signature = core::FunctionSignature{};
    target_functions.back().signature->return_type = core::DataTypeId{"type.test.pointer"};
    EXPECT_FALSE(has_compatible_indirect_tail_targets(root, branch, references, target_functions, code_space));

    // A branch that remains inside its function is a local switch edge, not a tail transfer.
    auto local_branch_references = references;
    local_branch_references.front().target = root.key.entry;
    EXPECT_FALSE(has_compatible_indirect_tail_targets(root, branch, local_branch_references, target_functions,
                                                      code_space));

    auto non_returning_root = root;
    non_returning_root.no_return = true;
    EXPECT_FALSE(has_compatible_indirect_tail_targets(non_returning_root, branch, references, target_functions,
                                                      code_space));
    auto non_indirect_branch = branch;
    non_indirect_branch.flow.kind = core::FlowKind::branch;
    EXPECT_FALSE(has_compatible_indirect_tail_targets(root, non_indirect_branch, references, target_functions,
                                                      code_space));
}

/// Recovers an exact bounded function-pointer table only when its mask and loaded pointer reach one indirect jump.
TEST(DecompilerServiceFlowProvider, IdentifiesMaskedIndexedFunctionPointerTables) {
    constexpr std::uint64_t table_base = 0x140013A00U;
    constexpr std::uint64_t branch_address = 0x1400012A2U;
    const core::StorageLocation table_base_register{"register", 0x08U, 8U};
    const core::StorageLocation selector_register{"register", 0x00U, 4U};
    const core::StorageLocation scaled_selector{"unique", 0x100U, 8U};
    const core::StorageLocation indexed_address{"unique", 0x108U, 8U};
    const core::StorageLocation loaded_target{"unique", 0x110U, 8U};

    core::DecodedInstruction table_base_instruction;
    table_base_instruction.address = 0x140001292U;
    table_base_instruction.mnemonic = "LEA";
    table_base_instruction.assembly = "LEA RCX,[callback_table]";
    table_base_instruction.pcode.push_back(core::PcodeOp{core::PcodeOpcode::copy, table_base_register,
                                                         {core::StorageLocation{"const", table_base, 8U}}});

    core::DecodedInstruction selector_mask_instruction;
    selector_mask_instruction.address = 0x140001299U;
    selector_mask_instruction.mnemonic = "AND EAX,0x3";
    selector_mask_instruction.pcode.push_back(core::PcodeOp{
        core::PcodeOpcode::int_and, selector_register,
        {selector_register, core::StorageLocation{"const", 3U, 4U}}});

    core::DecodedInstruction indexed_load_instruction;
    indexed_load_instruction.address = 0x14000129CU;
    indexed_load_instruction.mnemonic = "MOV RAX,[RCX+RAX*8]";
    indexed_load_instruction.pcode.push_back(core::PcodeOp{core::PcodeOpcode::int_mult, scaled_selector,
                                                           {selector_register, core::StorageLocation{"const", 8U, 8U}}});
    indexed_load_instruction.pcode.push_back(core::PcodeOp{core::PcodeOpcode::int_add, indexed_address,
                                                           {table_base_register, scaled_selector}});
    indexed_load_instruction.pcode.push_back(core::PcodeOp{core::PcodeOpcode::load, loaded_target, {indexed_address},
                                                           core::AddressSpaceId{"ram"}});
    indexed_load_instruction.pcode.push_back(core::PcodeOp{core::PcodeOpcode::copy,
                                                           core::StorageLocation{"register", 0x00U, 8U},
                                                           {loaded_target}});

    core::DecodedInstruction indirect_jump;
    indirect_jump.address = branch_address;
    indirect_jump.mnemonic = "JMP RAX";
    indirect_jump.pcode.push_back(core::PcodeOp{core::PcodeOpcode::branch_ind, std::nullopt,
                                                {core::StorageLocation{"register", 0x00U, 8U}}});

    const std::array instructions{table_base_instruction, selector_mask_instruction, indexed_load_instruction,
                                  indirect_jump};
    const auto table = identify_indexed_function_pointer_table(instructions);

    ASSERT_TRUE(table);
    EXPECT_EQ(table->base_address, table_base);
    EXPECT_EQ(table->entry_count, 4U);
    EXPECT_EQ(table->branch_address, branch_address);
    EXPECT_EQ(table->branch_mnemonic, "JMP RAX");

    auto unrelated_mask = selector_mask_instruction;
    unrelated_mask.pcode.front().output = core::StorageLocation{"register", 0x20U, 4U};
    const std::array missing_selector_dependency{table_base_instruction, unrelated_mask, indexed_load_instruction,
                                                 indirect_jump};
    EXPECT_FALSE(identify_indexed_function_pointer_table(missing_selector_dependency));

    // Stored low-p-code snapshots can omit flow metadata, but an ordinary BRANCH is still not an indirect jump.
    auto ordinary_branch = indirect_jump;
    ordinary_branch.pcode.front().opcode = core::PcodeOpcode::branch;
    const std::array direct_branch{table_base_instruction, selector_mask_instruction, indexed_load_instruction,
                                   ordinary_branch};
    EXPECT_FALSE(identify_indexed_function_pointer_table(direct_branch));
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
