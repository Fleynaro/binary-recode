// Module purpose: This test module exercises legacy analyzer function-body discovery at its semantic boundaries,
// including flow filtering, duplicate entries, overlap carving, and exact instruction evidence needed by candidate
// publication.
module;

#include <gtest/gtest.h>

export module function_body_tests;

import analyzer_test_support;
import std;

namespace recode::analyzer::tests {
/// Verifies candidate provenance names the exact compiled specification retained by the decoder runtime.
TEST(AnalysisContextDecoderIdentity, UsesLoadedSpecificationFingerprint) {
    const auto context = load_shared_fixture("function_body");
    constexpr std::string_view specification_prefix{"sleigh-spec-sha256-v1-"};
    const auto specification = context.decoder_specification_fingerprint();
    ASSERT_TRUE(specification.starts_with(specification_prefix));
    ASSERT_EQ(specification.size(), specification_prefix.size() + 64U);

    const auto expected_identity =
        "sleigh-sla-sha256-v1:" + specification.substr(specification_prefix.size()) + ":pe-machine:" +
        std::to_string(static_cast<std::uint16_t>(context.image().coff_header().machine));
    EXPECT_EQ(context.decoder_identity(), expected_identity);
}

/// Verifies AMD64 chained rows stay in their root function's bounded body and a short jump does not absorb padding.
TEST(AnalysisContextProviderFunctionTest, FoldsChainedRuntimeRowsIntoTheirParent) {
    const auto fixture_path = std::filesystem::path{ANALYZER_FIXTURE_DIR} / "tests" / "data" /
                              "test_analyzers_integration.exe";
    auto image = pe::PeLoader::load_file(fixture_path);
    ASSERT_TRUE(image.has_value()) << (image ? "" : image.error().message);
    const auto chained = std::find_if(image->exception_functions().begin(), image->exception_functions().end(),
                                      [](const pe::RuntimeFunction& runtime) {
                                          return runtime.begin_rva == 0x2292U;
                                      });
    ASSERT_NE(chained, image->exception_functions().end());
    ASSERT_TRUE(chained->chained_function.has_value());
    EXPECT_EQ(chained->chained_function->begin_rva, 0x2200U);

    AnalysisContext context{std::move(*image), "x86-64.sla"};
    auto pdb_path = fixture_path;
    pdb_path.replace_extension(".pdb");
    ASSERT_TRUE(std::filesystem::is_regular_file(pdb_path)) << pdb_path.string();
    // Match the report-generation test's all-analyzer profile because discovery passes can alter body ownership.
    auto& options = context.options();
    options.aggressive_instruction_finder = true;
    options.apply_data_archives = true;
    options.ascii_strings = true;
    options.call_convention_id = true;
    options.call_fixup_installer = true;
    options.condense_filler_bytes = true;
    options.constant_propagation = true;
    options.create_address_tables = true;
    options.data_reference = true;
    options.decompiler_parameter_id = true;
    options.decompiler_switch_analysis = true;
    options.demangler_microsoft = true;
    options.disassemble_entry_points = true;
    options.embedded_media = true;
    options.external_entry_references = true;
    options.function_id = true;
    options.function_start_search = true;
    options.non_returning_functions = true;
    options.known_non_returning_functions = true;
    options.discovered_non_returning_functions = true;
    options.pdb_universal = true;
    options.pdb_path = pdb_path;
    options.reference = true;
    options.scalar_operand_references = true;
    options.shared_return_calls = true;
    options.stack = true;
    options.subroutine_references = true;
    options.variadic_function_signature_override = true;
    options.windows_pe_x86_propagate_external_parameters = true;
    options.windows_resource_reference = true;
    options.x86_constant_reference = true;
    options.address_table_alignment = 4U;
    options.address_table_minimum_entries = 2U;
    options.address_table_auto_label = false;
    options.create_stack_parameters = false;
    options.aggressive_minimum_functions = 20U;
    options.ascii_minimum_length = 5U;
    options.ascii_require_null_termination = true;
    options.ascii_end_alignment = 4U;
    options.filler_minimum_length = 1U;
    options.maximum_disassembly_instructions = 200000U;
    options.maximum_events = 300000U;
    const auto short_jump = context.decode(0x14000244AULL);
    ASSERT_TRUE(short_jump.has_value()) << short_jump.error().message;
    EXPECT_EQ(short_jump->length, 2U);

    AutoAnalysisManager manager{context};
    manager.register_builtin_analyzers();
    const auto result = manager.analyze();
    ASSERT_TRUE(result.completed);
    EXPECT_TRUE(result.errors.empty());
    ASSERT_TRUE(context.functions().contains(0x140002200ULL));
    EXPECT_FALSE(context.functions().contains(0x140002292ULL));
    EXPECT_FALSE(context.functions().contains(0x140002578ULL));
    const auto& qsort = context.functions().at(0x140002200ULL);
    ASSERT_TRUE(qsort.provider_end.has_value());
    EXPECT_EQ(*qsort.provider_end, 0x140002597ULL);
    EXPECT_EQ(qsort.body_ranges,
              (std::vector<AddressRange>{{0x140002200ULL, 0x14000244BULL}, {0x140002450ULL, 0x140002597ULL}}));
    EXPECT_FALSE(qsort.body.contains(0x14000244CULL));

    // The project adapter rebuilds placeholder provider bodies after manager execution; this must not reclaim
    // alignment padding that the branch-driven analysis correctly left outside the function body.
    static_cast<void>(context.rebuild_function_body(0x140002200ULL));
    EXPECT_EQ(context.functions().at(0x140002200ULL).body_ranges,
              (std::vector<AddressRange>{{0x140002200ULL, 0x14000244BULL}, {0x140002450ULL, 0x140002597ULL}}));
    EXPECT_FALSE(context.functions().at(0x140002200ULL).body.contains(0x14000244CULL));
}

/// Verifies PDB-named one-instruction wrappers around imported APIs survive function creation without inventing a
/// local target function for an IAT slot that belongs to non-executable data.
TEST(AnalysisContextFunctionCreationTest, CreatesOrdinaryFunctionsForImportedJumpStubs) {
    const auto fixture_path = std::filesystem::path{ANALYZER_FIXTURE_DIR} / "tests" / "data" /
                              "test_analyzers_integration.exe";
    auto image = pe::PeLoader::load_file(fixture_path);
    ASSERT_TRUE(image.has_value()) << (image ? "" : image.error().message);
    AnalysisContext context{std::move(*image), "x86-64.sla"};

    constexpr std::array<std::pair<Address, std::string_view>, 3> import_stubs{{
        {0x140003C8CULL, "__acrt_FlsGetValue"},
        {0x140003CA0ULL, "__acrt_FlsSetValue"},
        {0x140003CA8ULL, "__acrt_InitializeCriticalSectionEx"},
    }};
    for (const auto& [entry, name] : import_stubs) {
        // These wrapper instructions jump through named IAT slots, so a target-function requirement would reject a
        // valid local procedure merely because the imported API has no in-image code body.
        ASSERT_TRUE(std::any_of(context.external_symbols().begin(), context.external_symbols().end(),
                                [&](const ExternalSymbol& symbol) {
                                    return symbol.name == name.substr(std::string_view{"__acrt_"}.size());
                                })) << name;
        ASSERT_TRUE(context.create_function(entry, std::string{name})) << name;
        const auto* function = context.function_at(entry);
        ASSERT_NE(function, nullptr) << name;
        EXPECT_EQ(function->name, name);
        EXPECT_FALSE(function->thunk) << name;
        EXPECT_EQ(function->instruction_starts.size(), 1U) << name;
        ASSERT_EQ(function->body_ranges.size(), 1U) << name;
        EXPECT_EQ(function->body_ranges.front(), (AddressRange{entry, entry + 6U})) << name;
    }
}

/// Verifies a stronger pre-existing memory reference retains its origin while later analysis refines access direction.
TEST(AnalysisContextReferenceTest, EnrichesStrongerReferenceAccessWithoutReplacingIt) {
    auto context = load_shared_fixture("function_body");
    constexpr Address source = 0x140001000ULL;
    constexpr Address target = 0x140002000ULL;
    Reference original{source, target, ReferenceKind::data, 1U, std::nullopt, FlowOverride::none, false};
    ASSERT_TRUE(context.add_reference(original));

    Reference analyzed{source, target, ReferenceKind::data, 1U, std::nullopt, FlowOverride::none, true};
    analyzed.access = ReferenceAccess::read;
    EXPECT_TRUE(context.add_reference(analyzed));
    analyzed.access = ReferenceAccess::write;
    EXPECT_TRUE(context.add_reference(analyzed));

    ASSERT_EQ(context.references().size(), 1U);
    EXPECT_FALSE(context.references().front().analysis_source);
    EXPECT_EQ(context.references().front().kind, ReferenceKind::data);
    EXPECT_EQ(context.references().front().access, ReferenceAccess::read_write);
}

/// Verifies analysis output cannot demote imported labels or rewrite imported/user function metadata.
TEST(AnalysisContextSourcePriorityTest, PreservesHigherPrioritySymbolsNamesAndSignatures) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    const Address entry = executable->start + 0x200U;
    sleigh_runtime::Instruction instruction;
    instruction.address = entry;
    instruction.length = 1U;
    instruction.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(instruction)));
    ASSERT_TRUE(context.create_function(entry, "provider_name"));
    ASSERT_TRUE(context.set_function_name(entry, "user_name", SymbolSource::user_defined));
    ASSERT_TRUE(context.set_function_signature(entry, "__cdecl", "long", {}, false, true, SymbolSource::imported));
    ASSERT_TRUE(context.add_symbol(
        SymbolRecord{entry, {}, "imported_label", {}, "label", false, true, SymbolSource::imported}));

    EXPECT_FALSE(context.set_function_name(entry, "analysis_name", SymbolSource::analysis));
    EXPECT_FALSE(context.set_function_signature(entry, "__stdcall", "int", {}, false, true, SymbolSource::analysis));
    ASSERT_TRUE(context.add_symbol(
        SymbolRecord{entry, {}, "analysis_label", {}, "label", false, true, SymbolSource::analysis}));

    const auto* function = context.function_at(entry);
    ASSERT_NE(function, nullptr);
    EXPECT_EQ(function->name, "user_name");
    EXPECT_EQ(function->name_source, SymbolSource::user_defined);
    EXPECT_EQ(function->calling_convention, "__cdecl");
    EXPECT_EQ(function->return_type, "long");
    EXPECT_EQ(function->signature_source, SymbolSource::imported);
    const auto imported = std::find_if(context.symbols().begin(), context.symbols().end(),
                                       [](const auto& symbol) { return symbol.demangled_name == "imported_label"; });
    const auto analysis = std::find_if(context.symbols().begin(), context.symbols().end(),
                                       [](const auto& symbol) { return symbol.demangled_name == "analysis_label"; });
    ASSERT_NE(imported, context.symbols().end());
    ASSERT_NE(analysis, context.symbols().end());
    EXPECT_TRUE(imported->primary);
    EXPECT_FALSE(analysis->primary);
}

namespace {

/// Verifies data references do not become control-flow edges during function creation.
TEST(AnalyzerPipelineTest, FunctionBodiesIgnoreDataReferences) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());

    const Address entry = executable->start;
    const Address fallthrough = entry + 1;
    const Address data_target = entry + 0x20;
    sleigh_runtime::Instruction first;
    first.address = entry;
    first.length = 1;
    first.flow = {sleigh_runtime::FlowKind::none, std::nullopt, true, false};
    sleigh_runtime::Instruction second;
    second.address = fallthrough;
    second.length = 1;
    second.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    sleigh_runtime::Instruction pointed_to;
    pointed_to.address = data_target;
    pointed_to.length = 1;
    pointed_to.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(first)));
    ASSERT_TRUE(context.define_instruction(std::move(second)));
    ASSERT_TRUE(context.define_instruction(std::move(pointed_to)));
    ASSERT_TRUE(context.add_reference(
        Reference{entry, data_target, ReferenceKind::data, 0, std::nullopt, FlowOverride::none, true}));
    ASSERT_TRUE(context.create_function(entry));

    const auto& function = context.functions().at(entry);
    EXPECT_TRUE(function.instruction_starts.contains(entry));
    EXPECT_TRUE(function.instruction_starts.contains(fallthrough));
    EXPECT_FALSE(function.instruction_starts.contains(data_target));
}

/// Verifies conditional branches split the block at both the target and fall-through leaders.
TEST(AnalyzerPipelineTest, BuildsConditionalBranchCfg) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    const Address entry = executable->start;
    const Address fallthrough = entry + 1;
    const Address target = entry + 2;

    sleigh_runtime::Instruction branch;
    branch.address = entry;
    branch.length = 1;
    branch.flow = {sleigh_runtime::FlowKind::conditional_branch, sleigh_runtime::Varnode{"ram", target, 8}, true,
                   false};
    sleigh_runtime::Instruction fallthrough_instruction;
    fallthrough_instruction.address = fallthrough;
    fallthrough_instruction.length = 1;
    fallthrough_instruction.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    sleigh_runtime::Instruction target_instruction;
    target_instruction.address = target;
    target_instruction.length = 1;
    target_instruction.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(branch)));
    ASSERT_TRUE(context.define_instruction(std::move(fallthrough_instruction)));
    ASSERT_TRUE(context.define_instruction(std::move(target_instruction)));
    ASSERT_TRUE(context.create_function(entry));

    const auto& function = context.functions().at(entry);
    ASSERT_EQ(function.blocks.size(), 3U);
    EXPECT_EQ(function.blocks[0].instructions, std::vector<Address>{entry});
    EXPECT_EQ(function.blocks[1].instructions, std::vector<Address>{fallthrough});
    EXPECT_EQ(function.blocks[2].instructions, std::vector<Address>{target});
    EXPECT_EQ(function.blocks[0].successors, (std::vector<Address>{target, fallthrough}));
    EXPECT_EQ(function.simple_blocks.size(), function.blocks.size());
}

/// Verifies explicitly discovered overlapping entries retain a shared code address.
TEST(AnalyzerPipelineTest, PreservesSharedFunctionBodies) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    context.options().allow_shared_function_body = true;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    const Address first = executable->start;
    const Address shared = first + 1;
    sleigh_runtime::Instruction first_instruction;
    first_instruction.address = first;
    first_instruction.length = 1;
    first_instruction.bytes = {0x90U};
    sleigh_runtime::Instruction shared_instruction;
    shared_instruction.address = shared;
    shared_instruction.length = 1;
    shared_instruction.bytes = {0xc3U};
    shared_instruction.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(first_instruction)));
    ASSERT_TRUE(context.define_instruction(std::move(shared_instruction)));
    ASSERT_TRUE(context.create_function(first));
    ASSERT_TRUE(context.create_function(shared));
    EXPECT_TRUE(context.functions().at(first).body.contains(shared));
    EXPECT_TRUE(context.functions().at(shared).body.contains(shared));
}

/// Verifies the default CreateFunctionCmd contract carves a newly discovered
/// entry out of an existing body instead of silently retaining overlapping
/// ownership when shared bodies are not requested.
TEST(AnalyzerPipelineTest, CarvesOverlappingFunctionBodyByDefault) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    const Address first = executable->start;
    const Address shared = first + 1;

    sleigh_runtime::Instruction first_instruction;
    first_instruction.address = first;
    first_instruction.length = 1;
    first_instruction.bytes = {0x90U};
    first_instruction.flow = {sleigh_runtime::FlowKind::none, std::nullopt, true, false};
    sleigh_runtime::Instruction shared_instruction;
    shared_instruction.address = shared;
    shared_instruction.length = 1;
    shared_instruction.bytes = {0xc3U};
    shared_instruction.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(first_instruction)));
    ASSERT_TRUE(context.define_instruction(std::move(shared_instruction)));
    ASSERT_TRUE(context.create_function(first));
    ASSERT_TRUE(context.functions().at(first).body.contains(shared));
    ASSERT_TRUE(context.create_function(shared));
    EXPECT_FALSE(context.functions().at(first).body.contains(shared));
    EXPECT_TRUE(context.functions().at(shared).body.contains(shared));
    // The runtime migration adapter needs the first complete proposal even though the selected map carved its tail.
    const auto& proposals = context.function_candidate_proposals();
    ASSERT_EQ(proposals.size(), 2U);
    EXPECT_EQ(proposals.front().entry, first);
    EXPECT_TRUE(
        std::ranges::any_of(proposals.front().body_ranges, [&](const auto& range) { return range.contains(shared); }));
    EXPECT_EQ(proposals.front().instruction_evidence.size(), proposals.front().instruction_starts.size());
    EXPECT_EQ(proposals.front().instruction_evidence.back().bytes, (std::vector<std::uint8_t>{0xc3U}));
    EXPECT_FALSE(std::ranges::any_of(context.functions().at(first).body_ranges,
                                     [&](const auto& range) { return range.contains(shared); }));
}

/// Verifies legacy function creation still works when a decoder omitted bytes, while incomplete evidence is not
/// promoted into a candidate that consumers could not reproduce from durable history.
TEST(AnalyzerPipelineTest, OmitsCandidateWhenInstructionBytesAreUnavailable) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());

    const Address entry = executable->start;
    sleigh_runtime::Instruction instruction;
    instruction.address = entry;
    instruction.length = 1U;
    instruction.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(instruction)));
    ASSERT_TRUE(context.create_function(entry, "legacy_only"));

    ASSERT_TRUE(context.functions().contains(entry));
    EXPECT_TRUE(context.function_candidate_proposals().empty());
}

/// Verifies two discovery producers retain one entry as separate evidence while the legacy map keeps its first row.
TEST(AnalyzerPipelineTest, DuplicateEntryProposalsSurviveLegacySelection) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    const Address entry = executable->start;
    sleigh_runtime::Instruction instruction;
    instruction.address = entry;
    instruction.length = 1;
    instruction.bytes = {0x90U};
    const Address second_candidate_instruction = entry + 0x10U;
    instruction.flow = {sleigh_runtime::FlowKind::none, std::nullopt, false, false};
    sleigh_runtime::Instruction target;
    target.address = second_candidate_instruction;
    target.length = 1;
    target.bytes = {0xc3U};
    target.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(instruction)));
    ASSERT_TRUE(context.define_instruction(std::move(target)));

    ASSERT_TRUE(context.create_function(entry, "first_name", "producer-a"));
    ASSERT_TRUE(context.add_reference(Reference{entry, second_candidate_instruction, ReferenceKind::conditional_jump,
                                                std::nullopt, std::nullopt, FlowOverride::none, false}));
    EXPECT_FALSE(context.create_function(entry, "second_name", "producer-b"));
    ASSERT_EQ(context.function_candidate_proposals().size(), 2U);
    EXPECT_EQ(context.function_candidate_proposals()[0].producer, "producer-a");
    EXPECT_EQ(context.function_candidate_proposals()[1].producer, "producer-b");
    EXPECT_TRUE(context.function_candidate_proposals()[0].decoder_identity.starts_with("sleigh-sla-sha256-v1:"));
    EXPECT_EQ(context.function_candidate_proposals()[0].decoder_identity,
              context.function_candidate_proposals()[1].decoder_identity);
    EXPECT_EQ(context.function_candidate_proposals()[0].instruction_starts, std::vector<Address>{entry});
    EXPECT_EQ(context.function_candidate_proposals()[1].instruction_starts,
              (std::vector<Address>{entry, second_candidate_instruction}));
    EXPECT_EQ(context.function_candidate_proposals()[1].instruction_evidence,
              (std::vector<recode::core::FunctionInstructionEvidence>{{entry, {0x90U}},
                                                                      {second_candidate_instruction, {0xc3U}}}));
    ASSERT_EQ(context.functions().size(), 1U);
    EXPECT_EQ(context.functions().at(entry).name, "first_name");
}

/// Verifies that overlap carving remains authoritative when an existing
/// function reaches shared interior code through a branch that does not pass
/// through the newly created function entry. Recomputing the old body after
/// insertion would incorrectly reclaim the shared address.
TEST(AnalyzerPipelineTest, PreservesCarvingAgainstInteriorSharedReachability) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());

    const Address first = executable->start;
    const Address existing_branch = first + 1U;
    const Address new_entry = first + 0x10U;
    const Address shared = first + 0x20U;

    sleigh_runtime::Instruction first_instruction;
    first_instruction.address = first;
    first_instruction.length = 1;
    first_instruction.flow = {sleigh_runtime::FlowKind::none, std::nullopt, true, false};
    sleigh_runtime::Instruction existing_branch_instruction;
    existing_branch_instruction.address = existing_branch;
    existing_branch_instruction.length = 1;
    existing_branch_instruction.flow = {sleigh_runtime::FlowKind::conditional_branch,
                                        sleigh_runtime::Varnode{"ram", shared, 8}, false, false};
    sleigh_runtime::Instruction new_entry_instruction;
    new_entry_instruction.address = new_entry;
    new_entry_instruction.length = 1;
    new_entry_instruction.flow = {sleigh_runtime::FlowKind::conditional_branch,
                                  sleigh_runtime::Varnode{"ram", shared, 8}, false, false};
    sleigh_runtime::Instruction shared_instruction;
    shared_instruction.address = shared;
    shared_instruction.length = 1;
    shared_instruction.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};

    ASSERT_TRUE(context.define_instruction(std::move(first_instruction)));
    ASSERT_TRUE(context.define_instruction(std::move(existing_branch_instruction)));
    ASSERT_TRUE(context.define_instruction(std::move(new_entry_instruction)));
    ASSERT_TRUE(context.define_instruction(std::move(shared_instruction)));
    static_cast<void>(context.add_reference(Reference{existing_branch, shared, ReferenceKind::conditional_jump,
                                                      std::nullopt, std::nullopt, FlowOverride::none, false}));
    static_cast<void>(context.add_reference(Reference{new_entry, shared, ReferenceKind::conditional_jump, std::nullopt,
                                                      std::nullopt, FlowOverride::none, false}));

    ASSERT_TRUE(context.create_function(first));
    ASSERT_TRUE(context.create_function(new_entry));
    EXPECT_FALSE(context.functions().at(first).body.contains(shared));
    EXPECT_TRUE(context.functions().at(new_entry).body.contains(shared));
}

/// Verifies that a branch with a p-code memory store is not promoted to a
/// thunk. Ghidra's CreateThunkFunctionCmd rejects STORE side effects even when
/// the final control flow has a resolved destination.
TEST(AnalyzerPipelineTest, RejectsThunkWithMemorySideEffect) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());

    const Address entry = executable->start;
    const Address target = entry + 0x10U;
    sleigh_runtime::Instruction branch;
    branch.address = entry;
    branch.length = 1;
    branch.flow = {sleigh_runtime::FlowKind::branch, sleigh_runtime::Varnode{"ram", target, 8}, false, true};
    sleigh_runtime::PcodeOp store;
    store.opcode = sleigh_runtime::PcodeOpcode::store;
    branch.pcode.push_back(store);
    sleigh_runtime::Instruction destination;
    destination.address = target;
    destination.length = 1;
    destination.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};

    ASSERT_TRUE(context.define_instruction(std::move(branch)));
    ASSERT_TRUE(context.define_instruction(std::move(destination)));
    static_cast<void>(context.add_reference(Reference{entry, target, ReferenceKind::unconditional_jump, std::nullopt,
                                                      std::nullopt, FlowOverride::none, false}));
    ASSERT_TRUE(context.create_function(entry));
    EXPECT_FALSE(context.functions().at(entry).thunk);
    EXPECT_TRUE(context.functions().at(entry).body.contains(target));
}

/// Verifies CreateFunctionCmd rejects an entry that would split an existing
/// instruction, preserving one coherent code-unit ownership boundary.
TEST(AnalyzerPipelineTest, RejectsOffcutFunctionEntry) {
    auto context = load_shared_fixture("function_body");
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    sleigh_runtime::Instruction instruction;
    instruction.address = executable->start;
    instruction.length = 2;
    instruction.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(instruction)));
    ASSERT_TRUE(context.create_function(executable->start));
    EXPECT_FALSE(context.create_function(executable->start + 1));
}

/// Verifies call destinations are excluded, recursive conditional flow is
/// visited once, and a CALL_RETURN override removes the post-call path.
TEST(AnalyzerPipelineTest, HandlesCallsLoopsAndNoReturnBodyRepair) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());

    const Address entry = executable->start + 0x100U;
    const Address post_call = entry + 1U;
    const Address loop_branch = entry + 2U;
    const Address loop_body = entry + 3U;
    const Address terminal = entry + 4U;
    const Address callee = entry + 0x20U;
    const auto instruction = [](Address address, sleigh_runtime::FlowKind kind, std::optional<Address> target,
                                bool fallthrough, bool is_terminal) {
        sleigh_runtime::Instruction result;
        result.address = address;
        result.length = 1;
        result.flow = {kind, target ? std::optional{sleigh_runtime::Varnode{"ram", *target, 8}} : std::nullopt,
                       fallthrough, is_terminal};
        return result;
    };

    ASSERT_TRUE(context.define_instruction(instruction(entry, sleigh_runtime::FlowKind::call, callee, true, false)));
    ASSERT_TRUE(
        context.define_instruction(instruction(post_call, sleigh_runtime::FlowKind::none, std::nullopt, true, false)));
    ASSERT_TRUE(context.define_instruction(
        instruction(loop_branch, sleigh_runtime::FlowKind::conditional_branch, terminal, true, false)));
    ASSERT_TRUE(context.define_instruction(
        instruction(loop_body, sleigh_runtime::FlowKind::conditional_branch, loop_branch, true, false)));
    ASSERT_TRUE(context.define_instruction(
        instruction(terminal, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.define_instruction(
        instruction(callee, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.create_function(entry));
    const auto& normal = context.functions().at(entry);
    EXPECT_TRUE(normal.body.contains(post_call));
    EXPECT_TRUE(normal.body.contains(loop_body));
    EXPECT_FALSE(normal.body.contains(callee));
    EXPECT_EQ(normal.instruction_starts.size(), 5U);
    EXPECT_TRUE(context.functions().at(entry).blocks.size() >= 2U);

    ASSERT_TRUE(context.set_flow_override(entry, FlowOverride::call_return, callee));
    ASSERT_TRUE(context.rebuild_function_body(entry));
    const auto& repaired = context.functions().at(entry);
    EXPECT_EQ(repaired.instruction_starts, (std::set<Address>{entry}));
    EXPECT_FALSE(repaired.body.contains(post_call));
    EXPECT_FALSE(repaired.body.contains(loop_branch));
    EXPECT_FALSE(repaired.body.contains(loop_body));
    EXPECT_FALSE(repaired.body.contains(callee));
}

/// Verifies the extended native listing model keeps string data and committed
/// signatures as first-class state instead of forcing analyzers to encode them
/// as unrelated bookmarks or comments.
TEST(AnalyzerPipelineTest, StoresStringAndFunctionSignatureState) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    const Address entry = executable->start + 0x200U;
    sleigh_runtime::Instruction instruction;
    instruction.address = entry;
    instruction.length = 1;
    instruction.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(instruction)));
    ASSERT_TRUE(context.create_function(entry));

    const auto string_region =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return !region.executable && region.size >= 6U; });
    ASSERT_NE(string_region, context.image().memory_regions().end());
    const Address string_address = string_region->start;
    EXPECT_TRUE(context.add_string(StringRecord{string_address, 6U, 1U, "hello", "string", true, true, false}));
    EXPECT_EQ(context.strings().size(), 1U);
    EXPECT_EQ(context.data().at(string_address).type, "string");

    const std::vector<FunctionParameter> parameters{{"value", "int32", "register", 0x20, 4, false}};
    EXPECT_TRUE(context.set_function_signature(entry, "__cdecl", "int32", parameters, false));
    ASSERT_EQ(context.functions().at(entry).parameters, parameters);
    EXPECT_EQ(context.functions().at(entry).calling_convention, "__cdecl");
    EXPECT_TRUE(context.functions().at(entry).signature_committed);
}

/// Verifies flow repair accepts a shared-return jump and converts it to a
/// call-return edge, matching SharedReturnJumpAnalyzer's required mutation.
TEST(AnalyzerPipelineTest, ConvertsSharedReturnJumpToCallReturn) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    const Address source = executable->start + 0x300U;
    const Address target = source + 0x10U;
    sleigh_runtime::Instruction source_instruction;
    source_instruction.address = source;
    source_instruction.length = 2;
    source_instruction.flow = {sleigh_runtime::FlowKind::branch, sleigh_runtime::Varnode{"ram", target, 8}, false,
                               true};
    sleigh_runtime::Instruction target_instruction;
    target_instruction.address = target;
    target_instruction.length = 1;
    target_instruction.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(source_instruction)));
    ASSERT_TRUE(context.define_instruction(std::move(target_instruction)));
    ASSERT_TRUE(context.add_reference(Reference{source, target, ReferenceKind::unconditional_jump, std::nullopt,
                                                std::nullopt, FlowOverride::none, false}));
    ASSERT_TRUE(context.set_flow_override(source, FlowOverride::call_return, target));
    const auto& reference = context.references().back();
    EXPECT_EQ(reference.kind, ReferenceKind::unconditional_call);
    EXPECT_EQ(reference.flow_override, FlowOverride::call_return);
    EXPECT_EQ(reference.fallthrough, std::optional<Address>{source + 2U});
    ASSERT_TRUE(context.set_flow_override(source, FlowOverride::none, target));
    EXPECT_EQ(context.references().back().kind, ReferenceKind::unconditional_jump);
    EXPECT_EQ(context.references().back().flow_override, FlowOverride::none);
}

/// Verifies address-table publication is atomic when the table range collides
/// with code, preventing a record without corresponding listing data.
TEST(AnalyzerPipelineTest, RejectsAddressTableThatCannotCreateData) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    const Address entry = executable->start + 0x400U;
    sleigh_runtime::Instruction instruction;
    instruction.address = entry;
    instruction.length = 8;
    instruction.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(instruction)));
    EXPECT_FALSE(context.add_address_table(AddressTableRecord{entry, 8U, {entry + 0x20U}, false, false, false}));
    EXPECT_TRUE(context.address_tables().empty());
    EXPECT_FALSE(context.data().contains(entry));
}

/// Verifies code-unit insertion rejects a data collision and accepts the
/// inclusive maximum-address one-byte boundary without arithmetic overflow.
TEST(AnalyzerPipelineTest, EnforcesCodeDataExclusionAndMaximumAddress) {
    auto context = load_shared_fixture("function_body");
    // These defaults are part of the original analyzer contracts: Condense
    // Filler Bytes is enabled, while Address Tables is explicitly opt-in.
    EXPECT_TRUE(context.options().condense_filler_bytes);
    EXPECT_FALSE(context.options().create_address_tables);
    EXPECT_TRUE(context.options().shared_return_assume_contiguous_functions_only);
    EXPECT_FALSE(context.options().shared_return_allow_conditional_jumps);
    const auto non_executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return !region.executable; });
    ASSERT_NE(non_executable, context.image().memory_regions().end());
    Address collision = non_executable->start;
    while (context.instructions().contains(collision) || context.data().contains(collision)) {
        ++collision;
    }
    ASSERT_TRUE(context.add_data(DataObject{collision, 1U, "byte"}));
    sleigh_runtime::Instruction conflicting;
    conflicting.address = collision;
    conflicting.length = 1U;
    conflicting.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    EXPECT_FALSE(context.define_instruction(std::move(conflicting)));

    sleigh_runtime::Instruction boundary;
    boundary.address = std::numeric_limits<Address>::max();
    boundary.length = 1U;
    boundary.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    EXPECT_TRUE(context.define_instruction(std::move(boundary)));
}

} // namespace
} // namespace recode::analyzer::tests
