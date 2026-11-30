module;

#include <gtest/gtest.h>

export module constant_propagation_tests;

import analyzer_constant_propagation;
import analyzer_disassemble_entry_points;
import analyzer_reference;
import analyzer_shared_return_calls;
import analyzer_subroutine_references;
import analyzer_test_support;
import analyzer_x86_constant_reference;
import std;

namespace recode::analyzer::tests {
namespace {

/// Verifies p-code COPY and integer addition produce a stable constant fact.
TEST(AnalyzerPipelineTest, PropagatesPcodeArithmetic) {
    auto context = load_fixture("constant_propagation");
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    const Address first_address = executable->start;
    context.options().seed_provider_functions = false;
    sleigh_runtime::Instruction first;
    first.address = first_address;
    first.length = 1;
    first.pcode.push_back(sleigh_runtime::PcodeOp{sleigh_runtime::PcodeOpcode::copy,
                                                  sleigh_runtime::Varnode{"register", 0, 8},
                                                  {sleigh_runtime::Varnode{"const", 7, 8}},
                                                  std::nullopt});
    sleigh_runtime::Instruction second;
    second.address = first_address + 1;
    second.length = 1;
    second.pcode.push_back(
        sleigh_runtime::PcodeOp{sleigh_runtime::PcodeOpcode::int_add,
                                sleigh_runtime::Varnode{"register", 0, 8},
                                {sleigh_runtime::Varnode{"register", 0, 8}, sleigh_runtime::Varnode{"const", 3, 8}},
                                std::nullopt});
    sleigh_runtime::Instruction third;
    third.address = first_address + 2;
    third.length = 1;
    third.pcode.push_back(sleigh_runtime::PcodeOp{sleigh_runtime::PcodeOpcode::int_negate,
                                                  sleigh_runtime::Varnode{"register", 8, 8},
                                                  {sleigh_runtime::Varnode{"const", 0x0f, 8}},
                                                  std::nullopt});
    sleigh_runtime::Instruction fourth;
    fourth.address = first_address + 3;
    fourth.length = 1;
    fourth.pcode.push_back(
        sleigh_runtime::PcodeOp{sleigh_runtime::PcodeOpcode::int_left,
                                sleigh_runtime::Varnode{"register", 16, 8},
                                {sleigh_runtime::Varnode{"const", 1, 8}, sleigh_runtime::Varnode{"const", 64, 8}},
                                std::nullopt});
    ASSERT_TRUE(context.define_instruction(std::move(first)));
    ASSERT_TRUE(context.define_instruction(std::move(second)));
    ASSERT_TRUE(context.define_instruction(std::move(third)));
    ASSERT_TRUE(context.define_instruction(std::move(fourth)));
    ASSERT_TRUE(context.create_function(first_address));
    context.options() = {};
    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<SubroutineReferencesAnalyzer>());
    manager.register_analyzer(std::make_unique<ConstantPropagationAnalyzer>());
    const auto result = manager.analyze(std::array<Address, 1>{first_address});
    ASSERT_TRUE(result.completed);
    EXPECT_TRUE(std::any_of(context.constant_facts().begin(), context.constant_facts().end(),
                            [](const ConstantFact& fact) { return fact.value == 10; }));
    EXPECT_TRUE(
        std::any_of(context.constant_facts().begin(), context.constant_facts().end(), [](const ConstantFact& fact) {
            return fact.location.offset == 8 && fact.value == ~std::uint64_t{0x0f};
        }));
    EXPECT_TRUE(std::any_of(context.constant_facts().begin(), context.constant_facts().end(),
                            [](const ConstantFact& fact) { return fact.location.offset == 16 && fact.value == 0; }));
}

/// Verifies an unknown write clears a prior register fact instead of allowing
/// a stale value to produce a false downstream constant.
TEST(AnalyzerPipelineTest, UnknownWriteInvalidatesPreviousConstant) {
    auto context = load_fixture("constant_propagation");
    context.options().seed_provider_functions = false;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    const Address entry = executable->start + 0x200U;
    const auto make_instruction = [](Address address, sleigh_runtime::PcodeOp operation) {
        sleigh_runtime::Instruction instruction;
        instruction.address = address;
        instruction.length = 1;
        instruction.flow = {sleigh_runtime::FlowKind::none, std::nullopt, true, false};
        instruction.pcode.push_back(std::move(operation));
        return instruction;
    };
    ASSERT_TRUE(context.define_instruction(
        make_instruction(entry, sleigh_runtime::PcodeOp{sleigh_runtime::PcodeOpcode::copy,
                                                        sleigh_runtime::Varnode{"register", 0, 8},
                                                        {sleigh_runtime::Varnode{"const", 7, 8}},
                                                        std::nullopt})));
    ASSERT_TRUE(context.define_instruction(make_instruction(
        entry + 1U,
        sleigh_runtime::PcodeOp{sleigh_runtime::PcodeOpcode::int_div,
                                sleigh_runtime::Varnode{"register", 0, 8},
                                {sleigh_runtime::Varnode{"register", 0, 8}, sleigh_runtime::Varnode{"const", 0, 8}},
                                std::nullopt})));
    ASSERT_TRUE(context.define_instruction(make_instruction(
        entry + 2U,
        sleigh_runtime::PcodeOp{sleigh_runtime::PcodeOpcode::int_add,
                                sleigh_runtime::Varnode{"register", 8, 8},
                                {sleigh_runtime::Varnode{"register", 0, 8}, sleigh_runtime::Varnode{"const", 1, 8}},
                                std::nullopt})));
    ASSERT_TRUE(context.create_function(entry));
    context.options() = {};
    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<SubroutineReferencesAnalyzer>());
    manager.register_analyzer(std::make_unique<ConstantPropagationAnalyzer>());
    const auto result = manager.analyze(std::array<Address, 1>{entry});
    ASSERT_TRUE(result.completed);
    EXPECT_TRUE(
        std::any_of(context.constant_facts().begin(), context.constant_facts().end(), [&](const ConstantFact& fact) {
            return fact.instruction == entry && fact.location.offset == 0 && fact.value == 7;
        }));
    EXPECT_FALSE(std::any_of(context.constant_facts().begin(), context.constant_facts().end(),
                             [](const ConstantFact& fact) { return fact.location.offset == 8 && fact.value == 8; }));
}

/// Verifies a code-added event propagates constants only through the function that owns its address. The second
/// function is deliberately valid and has a different constant so this assertion catches accidental whole-program
/// rescans while preserving positive propagation evidence for the changed function.
TEST(ConstantPropagationAnalyzer, LimitsCodeAddedEventsToTheirOwningFunction) {
    auto context = load_fixture("constant_propagation");
    context.options().seed_provider_functions = false;
    context.options().constant_propagation = true;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    const Address selected_entry = executable->start + 0x200U;
    const Address unrelated_entry = executable->start + 0x400U;
    /// Builds a terminal one-instruction function body with one known output fact for scope verification.
    /// @param address Entry address of the synthetic instruction in the fixture's executable region.
    /// @param value Constant written to the output register, distinct between the selected and unrelated functions.
    /// @return One instruction whose p-code exposes the requested constant to the analyzer.
    const auto make_constant_instruction = [](Address address, std::uint64_t value) {
        sleigh_runtime::Instruction instruction;
        instruction.address = address;
        instruction.length = 1;
        instruction.flow = {sleigh_runtime::FlowKind::none, std::nullopt, true, false};
        instruction.pcode.push_back(sleigh_runtime::PcodeOp{
            sleigh_runtime::PcodeOpcode::copy,
            sleigh_runtime::Varnode{"register", 0, 8},
            {sleigh_runtime::Varnode{"const", value, 8}},
            std::nullopt});
        return instruction;
    };
    ASSERT_TRUE(context.define_instruction(make_constant_instruction(selected_entry, 0x31U)));
    ASSERT_TRUE(context.define_instruction(make_constant_instruction(unrelated_entry, 0x72U)));
    ASSERT_TRUE(context.create_function(selected_entry));
    ASSERT_TRUE(context.create_function(unrelated_entry));

    ConstantPropagationAnalyzer analyzer;
    CancellationToken cancellation;
    const std::array<AnalysisEvent, 1> changed_code{
        AnalysisEvent{.kind = EventKind::code_added, .addresses = {selected_entry}}};
    analyzer.analyze(context, changed_code, cancellation);

    EXPECT_TRUE(std::any_of(context.constant_facts().begin(), context.constant_facts().end(),
                            [&](const ConstantFact& fact) {
                                return fact.function_entry == selected_entry && fact.value == 0x31U;
                            }));
    EXPECT_FALSE(std::any_of(context.constant_facts().begin(), context.constant_facts().end(),
                             [&](const ConstantFact& fact) { return fact.function_entry == unrelated_entry; }));
}

/// Verifies a stored scalar that only maps after adding the PE image base is not emitted as a Ghidra DATA reference.
TEST(ConstantPropagationAnalyzer, DoesNotRebaseStoredScalarAsPeRva) {
    // The shared PE maps RVA 0xCCCC at image-base + 0xCCCC while literal 0xCCCC is outside every loaded address space.
    const auto image_path = std::filesystem::path(ANALYZER_FIXTURE_DIR) / "tests" / "data" /
                            "test_analyzers_integration.exe";
    auto image = pe::PeLoader::load_file(image_path);
    ASSERT_TRUE(image.has_value()) << image.error().message;
    auto context = AnalysisContext(std::move(*image), "x86-64.sla");
    context.options().seed_provider_functions = false;
    context.options().constant_propagation = true;
    constexpr std::uint64_t scalar = 0xCCCCU;
    const auto rebased_target = context.image().rva_to_va(static_cast<pe::Rva>(scalar));
    ASSERT_TRUE(rebased_target.has_value());
    ASSERT_TRUE(context.image().find_memory_region(*rebased_target));
    EXPECT_FALSE(context.image().find_memory_region(scalar));

    const auto executable = std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                                         [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    const Address source = executable->start + 0x300U;
    const sleigh_runtime::Varnode store_address{"register", 0x28U, 8U};
    sleigh_runtime::Instruction instruction;
    instruction.address = source;
    instruction.length = 1U;
    instruction.flow = {sleigh_runtime::FlowKind::none, std::nullopt, true, false};
    instruction.pcode.push_back(sleigh_runtime::PcodeOp{
        sleigh_runtime::PcodeOpcode::store, std::nullopt,
        {sleigh_runtime::Varnode{"const", 0U, 4U}, store_address, sleigh_runtime::Varnode{"const", scalar, 4U}},
        std::nullopt});
    ASSERT_TRUE(context.define_instruction(std::move(instruction)));
    ASSERT_TRUE(context.create_function(source));

    ConstantPropagationAnalyzer analyzer;
    CancellationToken cancellation;
    const std::array changed_code{AnalysisEvent{EventKind::code_added, {source}}};
    analyzer.analyze(context, changed_code, cancellation);

    EXPECT_TRUE(std::none_of(context.references().begin(), context.references().end(), [&](const Reference& reference) {
        return reference.source == source && reference.target == *rebased_target &&
               reference.kind == ReferenceKind::data;
    })) << "SymbolicPropogator makes stored-value references in the active address space without rebasing scalars";
}

/// Reproduces Ghidra's stack-preserving XCHG p-code sequence and verifies a computed tail-jump is materialized.
/// The CALLOTHER lock markers have no output and must preserve RBP; the stack slot then carries the LEA target through
/// RSP adjustments until BRANCHIND consumes it. This catches both call-clobber and symbolic-stack omissions.
TEST(ConstantPropagationAnalyzer, ResolvesIndirectTailJumpThroughCallOtherAndStackSlot) {
    auto context = load_fixture("constant_propagation");
    context.options().seed_provider_functions = false;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    const auto rsp = context.register_storage("RSP");
    const auto rbp = context.register_storage("RBP");
    ASSERT_TRUE(rsp.has_value());
    ASSERT_TRUE(rbp.has_value());

    const Address entry = executable->start + 0x20U;
    const Address target = executable->start + 0x80U;
    ASSERT_TRUE(context.executable_region(target));
    ASSERT_FALSE(context.is_external_iat_address(target));
    /// Builds one hand-authored decoded instruction so the regression can isolate Sleigh p-code state transitions.
    /// @param address Virtual address assigned to this one-byte instruction in the fixture's executable section.
    /// @param operations Ordered p-code operations whose register, stack, and flow semantics are under test.
    /// @param flow Instruction-level flow category and fallthrough contract consumed by function-body construction.
    /// @return A decoded instruction record ready for insertion into AnalysisContext.
    const auto make_instruction = [](Address address, std::vector<sleigh_runtime::PcodeOp> operations,
                                     sleigh_runtime::FlowInfo flow) {
        sleigh_runtime::Instruction instruction;
        instruction.address = address;
        instruction.length = 1U;
        instruction.flow = std::move(flow);
        instruction.pcode = std::move(operations);
        return instruction;
    };

    ASSERT_TRUE(context.define_instruction(make_instruction(
        entry, {sleigh_runtime::PcodeOp{sleigh_runtime::PcodeOpcode::copy, *rbp,
                                        {sleigh_runtime::Varnode{"const", target, 8U}}, std::nullopt}},
        {sleigh_runtime::FlowKind::none, std::nullopt, true, false})));
    const sleigh_runtime::Varnode old_register{"unique", 0x100U, 8U};
    const sleigh_runtime::Varnode exchanged_register{"unique", 0x108U, 8U};
    const sleigh_runtime::Varnode exchange_target{"unique", 0x110U, 8U};
    ASSERT_TRUE(context.define_instruction(make_instruction(
        entry + 1U,
        {sleigh_runtime::PcodeOp{sleigh_runtime::PcodeOpcode::call_other, std::nullopt,
                                 {sleigh_runtime::Varnode{"const", 0x11U, 4U}}, std::nullopt},
         sleigh_runtime::PcodeOp{sleigh_runtime::PcodeOpcode::load, old_register,
                                 {sleigh_runtime::Varnode{"const", 0x1B1U, 4U}, *rsp}, std::nullopt},
         sleigh_runtime::PcodeOp{sleigh_runtime::PcodeOpcode::copy, exchanged_register, {old_register}, std::nullopt},
         sleigh_runtime::PcodeOp{sleigh_runtime::PcodeOpcode::copy, exchange_target, {*rbp}, std::nullopt},
         sleigh_runtime::PcodeOp{sleigh_runtime::PcodeOpcode::store, std::nullopt,
                                 {sleigh_runtime::Varnode{"const", 0x1B1U, 4U}, *rsp, exchange_target},
                                 std::nullopt},
         sleigh_runtime::PcodeOp{sleigh_runtime::PcodeOpcode::copy, *rbp, {exchanged_register}, std::nullopt},
         sleigh_runtime::PcodeOp{sleigh_runtime::PcodeOpcode::call_other, std::nullopt,
                                 {sleigh_runtime::Varnode{"const", 0x12U, 4U}}, std::nullopt}},
        {sleigh_runtime::FlowKind::none, std::nullopt, true, false})));
    const sleigh_runtime::Varnode adjusted_stack{"unique", 0x118U, 8U};
    ASSERT_TRUE(context.define_instruction(make_instruction(
        entry + 2U,
        {sleigh_runtime::PcodeOp{sleigh_runtime::PcodeOpcode::int_add, adjusted_stack,
                                 {sleigh_runtime::Varnode{"const", 8U, 8U}, *rsp}, std::nullopt},
         sleigh_runtime::PcodeOp{sleigh_runtime::PcodeOpcode::copy, *rsp, {adjusted_stack}, std::nullopt}},
        {sleigh_runtime::FlowKind::none, std::nullopt, true, false})));
    const sleigh_runtime::Varnode jump_slot{"unique", 0x120U, 8U};
    const sleigh_runtime::Varnode jump_target{"unique", 0x128U, 8U};
    ASSERT_TRUE(context.define_instruction(make_instruction(
        entry + 3U,
        {sleigh_runtime::PcodeOp{sleigh_runtime::PcodeOpcode::int_add, jump_slot,
                                 {sleigh_runtime::Varnode{"const", std::uint64_t{0xfffffffffffffff8ULL}, 8U}, *rsp},
                                 std::nullopt},
         sleigh_runtime::PcodeOp{sleigh_runtime::PcodeOpcode::load, jump_target,
                                 {sleigh_runtime::Varnode{"const", 0x1B1U, 4U}, jump_slot}, std::nullopt},
         sleigh_runtime::PcodeOp{sleigh_runtime::PcodeOpcode::branch_ind, std::nullopt, {jump_target}, std::nullopt}},
        {sleigh_runtime::FlowKind::indirect_branch, std::nullopt, false, false})));
    ASSERT_TRUE(context.define_instruction(make_instruction(
        target,
        {sleigh_runtime::PcodeOp{sleigh_runtime::PcodeOpcode::return_op, std::nullopt,
                                 {sleigh_runtime::Varnode{"const", 0U, 8U}}, std::nullopt}},
        {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true})));
    ASSERT_TRUE(context.create_function(entry));
    ASSERT_TRUE(context.create_function(target));

    context.options().constant_propagation = true;
    ConstantPropagationAnalyzer analyzer;
    CancellationToken cancellation;
    analyzer.analyze(context, std::span<const AnalysisEvent>{}, cancellation);

    EXPECT_TRUE(std::any_of(context.constant_facts().begin(), context.constant_facts().end(), [&](const ConstantFact& fact) {
        return fact.instruction == entry + 1U && fact.value == target;
    }));
    EXPECT_TRUE(std::any_of(context.constant_facts().begin(), context.constant_facts().end(), [&](const ConstantFact& fact) {
        return fact.instruction == entry + 3U && fact.value == target;
    }));
    EXPECT_TRUE(std::any_of(context.references().begin(), context.references().end(), [&](const Reference& reference) {
        return reference.source == entry + 3U && reference.target == target &&
               reference.kind == ReferenceKind::computed_jump;
    }));
}

/// Verifies Ghidra's two stored-pointer effects together: a direct RAM COPY becomes a constant fact, then its STORE
/// creates a DATA reference from the storing instruction to the pointed-to image bytes.
TEST(ConstantPropagationAnalyzer, ReferencesPointerValueLoadedFromInitializedMemoryAndStoredAgain) {
    auto context = load_fixture("constant_propagation", "test_stored_pointer_reference.exe");
    /// Finds an exported fixture symbol so assertions do not depend on linker section layout.
    /// @param name Exact C symbol spelling emitted by the deterministic fixture linker.
    /// @return Exported symbol record, or the end iterator when the fixture is malformed.
    const auto find_export = [&](std::string_view name) {
        return std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                            [&](const auto& symbol) { return symbol.name && *symbol.name == name; });
    };
    const auto entry = find_export("store_pointer_from_global");
    const auto stored_entry = find_export("store_pointer_without_return");
    const auto target = find_export("stored_reference_text");
    ASSERT_NE(entry, context.image().exported_symbols().end());
    ASSERT_NE(stored_entry, context.image().exported_symbols().end());
    ASSERT_NE(target, context.image().exported_symbols().end());

    context.options() = {};
    context.options().constant_propagation = true;
    context.options().seed_provider_functions = false;
    ASSERT_GT(context.disassemble_flow(entry->address_va), 0U)
        << "The fixture's exported pointer store must decode into a real p-code listing";
    ASSERT_GT(context.disassemble_flow(stored_entry->address_va), 0U)
        << "The fixture's void pointer store must decode into a real p-code listing";
    ASSERT_TRUE(context.create_function(entry->address_va))
        << "Constant Propagation needs the exact function body that owns the pointer load and store";
    ASSERT_TRUE(context.create_function(stored_entry->address_va))
        << "The independent store case needs its own function body for analyzer flow";

    ConstantPropagationAnalyzer analyzer;
    CancellationToken cancellation;
    analyzer.analyze(context, std::span<const AnalysisEvent>{}, cancellation);

    EXPECT_TRUE(std::any_of(context.constant_facts().begin(), context.constant_facts().end(), [&](const ConstantFact& fact) {
        return fact.function_entry == entry->address_va && fact.value == target->address_va;
    })) << "COPY from an initialized RAM varnode must read the relocated pointer stored in the PE image";
    EXPECT_TRUE(std::any_of(context.references().begin(), context.references().end(), [&](const Reference& reference) {
        return reference.analysis_source && reference.source == entry->address_va + 0xEU &&
               reference.target == target->address_va && reference.operand_index == std::optional<std::size_t>{0U} &&
               reference.kind == ReferenceKind::data;
    })) << "A returned pointer must match Ghidra's DATA reference at the last instruction that writes RAX";
    EXPECT_TRUE(std::any_of(context.references().begin(), context.references().end(), [&](const Reference& reference) {
        return reference.analysis_source && reference.source == stored_entry->address_va &&
               reference.target == target->address_va && reference.operand_index == std::optional<std::size_t>{0U} &&
               reference.kind == ReferenceKind::data;
    })) << "A stored pointer must match Ghidra's analysis DATA reference and operand index";
}

/// Verifies Ghidra's stored-pointer reference hook does not require a concrete destination address.
/// The fixture passes the destination as a runtime argument but loads its pointer value from a relocated image cell,
/// so the DATA reference can be emitted even though p-code cannot form a memory key for the STORE destination.
TEST(ConstantPropagationAnalyzer, ReferencesKnownPointerStoredThroughUnknownDestination) {
    auto context = load_fixture("constant_propagation", "test_stored_pointer_reference.exe");
    /// Finds an exported fixture symbol so the check does not depend on linker section placement.
    /// @param name Exact C symbol spelling emitted by the deterministic fixture linker.
    /// @return Exported symbol record, or the end iterator when the fixture is malformed.
    const auto find_export = [&](std::string_view name) {
        return std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                            [&](const auto& symbol) { return symbol.name && *symbol.name == name; });
    };
    const auto store_entry = find_export("store_pointer_through_argument");
    const auto target = find_export("stored_reference_text");
    ASSERT_NE(store_entry, context.image().exported_symbols().end());
    ASSERT_NE(target, context.image().exported_symbols().end());

    context.options() = {};
    context.options().constant_propagation = true;
    context.options().seed_provider_functions = false;
    ASSERT_GT(context.disassemble_flow(store_entry->address_va), 0U)
        << "The fixture must decode a known value written through an unknown caller-owned address";
    ASSERT_TRUE(context.create_function(store_entry->address_va));

    ConstantPropagationAnalyzer analyzer;
    CancellationToken cancellation;
    analyzer.analyze(context, std::span<const AnalysisEvent>{}, cancellation);

    EXPECT_TRUE(std::ranges::any_of(context.references(), [&](const Reference& reference) {
        const auto* owner = context.function_containing(reference.source);
        const auto instruction = context.instructions().find(reference.source);
        const bool is_store = instruction != context.instructions().end() &&
                              std::ranges::any_of(instruction->second.instruction.pcode, [](const auto& operation) {
                                  return operation.opcode == sleigh_runtime::PcodeOpcode::store;
                              });
        return reference.analysis_source && reference.kind == ReferenceKind::data && is_store &&
               reference.target == target->address_va && owner != nullptr && owner->entry == store_entry->address_va;
    })) << "The known pointer value must still create a DATA reference when the destination address is unknown";
}

/// Verifies each feasible predecessor value survives a control-flow join for Ghidra's STORE-side DATA references.
/// A shared unknown destination prevents the test from depending on native memory-store modeling; only the four
/// relocated source pointers and the common final STORE determine whether each target edge is recovered.
TEST(ConstantPropagationAnalyzer, PreservesStoredPointerReferencesAcrossBranchJoin) {
    auto context = load_fixture("constant_propagation", "test_stored_pointer_reference.exe");
    /// Finds an exported fixture symbol so layout changes do not alter the branch entry or expected data targets.
    /// @param name Exact C symbol spelling emitted by the deterministic fixture linker.
    /// @return Exported symbol record, or the end iterator when the fixture is malformed.
    const auto find_export = [&](std::string_view name) {
        return std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                            [&](const auto& symbol) { return symbol.name && *symbol.name == name; });
    };
    const auto store_entry = find_export("store_selected_unicode_pointer_through_argument");
    ASSERT_NE(store_entry, context.image().exported_symbols().end());
    const std::array target_names{"stored_unicode_branch_text_ja", "stored_unicode_branch_text_zh_cn",
                                  "stored_unicode_branch_text_ko", "stored_unicode_branch_text_zh_tw"};
    std::array<Address, target_names.size()> targets{};
    for (std::size_t index = 0; index < target_names.size(); ++index) {
        const auto target = find_export(target_names[index]);
        ASSERT_NE(target, context.image().exported_symbols().end()) << target_names[index];
        targets[index] = target->address_va;
    }

    context.options() = {};
    context.options().constant_propagation = true;
    context.options().seed_provider_functions = false;
    ASSERT_GT(context.disassemble_flow(store_entry->address_va), 0U)
        << "The fixture must decode all four branch paths and their shared STORE";
    ASSERT_TRUE(context.create_function(store_entry->address_va));

    ConstantPropagationAnalyzer analyzer;
    CancellationToken cancellation;
    analyzer.analyze(context, std::span<const AnalysisEvent>{}, cancellation);

    for (const Address target : targets) {
        EXPECT_TRUE(std::ranges::any_of(context.references(), [&](const Reference& reference) {
            return reference.analysis_source && reference.kind == ReferenceKind::data && reference.target == target;
        })) << "Every feasible pointer value reaching the shared STORE must produce a DATA reference";
    }
}

/// Checks that a concrete function pointer loaded from PE RAM reaches CALLIND and resumes flow at its image target.
TEST(ConstantPropagationAnalyzer, ResolvesIndirectCallThroughInitializedFunctionPointerSlot) {
    auto context = load_fixture("constant_propagation", "test_stored_pointer_reference.exe");
    /// Finds an exported fixture symbol so the test remains independent of linker section placement.
    /// @param name Exact C symbol spelling emitted by the deterministic fixture linker.
    /// @return Exported symbol record, or the end iterator when the fixture is malformed.
    const auto find_export = [&](std::string_view name) {
        return std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                            [&](const auto& symbol) { return symbol.name && *symbol.name == name; });
    };
    const auto caller = find_export("call_through_global_function_pointer");
    const auto target = find_export("indirect_call_target");
    ASSERT_NE(caller, context.image().exported_symbols().end());
    ASSERT_NE(target, context.image().exported_symbols().end());

    context.options() = {};
    context.options().constant_propagation = true;
    context.options().seed_provider_functions = false;
    ASSERT_GT(context.disassemble_flow(caller->address_va), 0U)
        << "The caller must materialize a real COPY-from-RAM and CALLIND p-code sequence";
    ASSERT_TRUE(context.create_function(caller->address_va));

    const auto indirect_call = std::find_if(context.instructions().begin(), context.instructions().end(),
                                            [&](const auto& item) {
        return std::ranges::any_of(item.second.instruction.pcode, [](const sleigh_runtime::PcodeOp& operation) {
            return operation.opcode == sleigh_runtime::PcodeOpcode::call_ind;
        });
    });
    ASSERT_NE(indirect_call, context.instructions().end())
        << "The fixture compiler must preserve the indirect call through the volatile function-pointer slot";

    ConstantPropagationAnalyzer analyzer;
    CancellationToken cancellation;
    analyzer.analyze(context, std::span<const AnalysisEvent>{}, cancellation);

    EXPECT_TRUE(std::any_of(context.references().begin(), context.references().end(), [&](const Reference& reference) {
        return reference.source == indirect_call->first && reference.target == target->address_va &&
               reference.kind == ReferenceKind::computed_call && reference.analysis_source;
    })) << "CALLIND should consume the concrete pointer read from initialized RAM";
    EXPECT_TRUE(context.instructions().contains(target->address_va))
        << "A resolved computed call must let Constant Propagation resume disassembly at the mapped target";
}

/// Keeps raw PE RVA values in CALLIND operands inside the code-space offset they represent.
TEST(ConstantPropagationAnalyzer, DoesNotRebaseIndirectCallTargetFromPeRva) {
    auto context = load_fixture("constant_propagation", "test_indirect_rva_call.exe");
    context.options() = {};
    context.options().constant_propagation = true;
    context.options().seed_provider_functions = false;

    const auto entry = context.image().entry_point_va();
    ASSERT_TRUE(entry.has_value());
    ASSERT_GT(context.disassemble_flow(*entry), 0U)
        << "The fixture entry must expose its three direct-call routines to the Listing decoder";

    std::vector<Address> indirect_call_sites;
    for (const auto& [address, decoded] : context.instructions()) {
        // The flow decoder may retain zero-length callback placeholders beside a real call's fall-through. They are
        // not Listing instructions and must not count as independent raw-RVA caller sites in this fixture.
        if (decoded.instruction.length != 0U && !decoded.instruction.assembly.empty() &&
            std::ranges::any_of(decoded.instruction.pcode, [](const sleigh_runtime::PcodeOp& operation) {
                return operation.opcode == sleigh_runtime::PcodeOpcode::call_ind;
            })) {
            indirect_call_sites.push_back(address);
        }
    }
    ASSERT_EQ(indirect_call_sites.size(), 3U)
        << "The fixture must retain exactly three decoded indirect calls through its raw-RVA slots";

    const auto rebased_target = context.image().rva_to_va(static_cast<pe::Rva>(0x1030U));
    ASSERT_TRUE(rebased_target.has_value());
    ASSERT_TRUE(context.executable_region(*rebased_target));
    for (const Address call_site : indirect_call_sites) {
        ASSERT_TRUE(context.create_function(call_site));
    }

    ConstantPropagationAnalyzer analyzer;
    CancellationToken cancellation;
    analyzer.analyze(context, std::span<const AnalysisEvent>{}, cancellation);

    EXPECT_FALSE(std::any_of(context.references().begin(), context.references().end(), [&](const Reference& reference) {
        return std::ranges::find(indirect_call_sites, reference.source) != indirect_call_sites.end() &&
               reference.target == *rebased_target && reference.kind == ReferenceKind::computed_call &&
               reference.analysis_source;
    })) << "A raw RVA is not a Ghidra CALLIND target in the preferred-base RAM space";
    EXPECT_FALSE(context.instructions().contains(*rebased_target))
        << "Constant Propagation must not disassemble a target produced only by adding the PE image base";
}

/// Verifies Ghidra's integration-image CALLIND target and that a late reference does not requeue Subroutine References.
TEST(ConstantPropagationAnalyzer, ResolvesGuardCheckIndirectCallWithoutReferenceTriggeredSubroutineReentry) {
    const auto image_path = std::filesystem::path(ANALYZER_FIXTURE_DIR) / "tests" / "data" /
                            "test_analyzers_integration.exe";
    auto image = pe::PeLoader::load_file(image_path);
    ASSERT_TRUE(image) << image.error().message;
    AnalysisContext context(std::move(*image), "x86-64.sla");
    context.options() = {};
    context.options().constant_propagation = true;
    context.options().seed_provider_functions = false;

    const auto caller = find_pdb_function_address(context, "_guard_check_icall");
    const auto target = find_pdb_function_address(context, "_guard_check_icall_nop");
    ASSERT_TRUE(caller.has_value());
    ASSERT_TRUE(target.has_value());
    const Address caller_entry = *caller;
    const Address expected_target = *target;
    ASSERT_GT(context.disassemble_flow(caller_entry), 0U)
        << "The integration image contains Ghidra's CALL RAX path and must decode it before CP runs";
    ASSERT_TRUE(context.create_function(caller_entry));
    const auto indirect_call = std::ranges::find_if(context.instructions(), [](const auto& item) {
        return std::ranges::any_of(item.second.instruction.pcode, [](const sleigh_runtime::PcodeOp& operation) {
            return operation.opcode == sleigh_runtime::PcodeOpcode::call_ind;
        });
    });
    ASSERT_NE(indirect_call, context.instructions().end()) << "The named function must contain a CALLIND";
    const Address call_source = indirect_call->first;

    std::vector<AnalyzerWorkProgressSnapshot> work_checkpoints;
    context.set_analyzer_work_progress_handler(
        [&](const AnalyzerWorkProgressSnapshot& snapshot) { work_checkpoints.push_back(snapshot); });
    ConstantPropagationAnalyzer analyzer;
    CancellationToken cancellation;
    analyzer.analyze(context, std::span<const AnalysisEvent>{}, cancellation);

    ASSERT_FALSE(work_checkpoints.empty()) << "The analyzer must publish a final checkpoint even for a short pass";
    EXPECT_TRUE(work_checkpoints.back().is_final);
    EXPECT_EQ(work_checkpoints.back().completed, 1U);
    EXPECT_EQ(work_checkpoints.back().total, 1U);
    EXPECT_NE(work_checkpoints.back().phase.find("flow_targets=1"), std::string::npos);
    EXPECT_TRUE(std::any_of(context.references().begin(), context.references().end(), [&](const Reference& reference) {
        return reference.source == call_source && reference.target == expected_target &&
               reference.kind == ReferenceKind::computed_call && reference.analysis_source;
    })) << "The initialized guard-check pointer should resolve to Ghidra's computed-call destination";
    EXPECT_TRUE(context.instructions().contains(expected_target))
        << "A computed call recovered from the pointer cell must resume native disassembly at its target";
}

/// Reproduces the event ordering where code is decoded before Constant Propagation adds its computed CALL reference.
TEST(ConstantPropagationAnalyzer, DoesNotRequeueSubroutineReferencesFromLateComputedCall) {
    const auto image_path = std::filesystem::path(ANALYZER_FIXTURE_DIR) / "tests" / "data" /
                            "test_analyzers_integration.exe";
    auto image = pe::PeLoader::load_file(image_path);
    ASSERT_TRUE(image) << image.error().message;
    AnalysisContext context(std::move(*image), "x86-64.sla");
    context.options() = {};
    context.options().constant_propagation = true;
    context.options().subroutine_references = true;
    context.options().seed_provider_functions = false;

    const auto caller = find_pdb_function_address(context, "_guard_check_icall");
    const auto target = find_pdb_function_address(context, "_guard_check_icall_nop");
    ASSERT_TRUE(caller.has_value());
    ASSERT_TRUE(target.has_value());
    const Address caller_entry = *caller;
    const Address expected_target = *target;
    ASSERT_GT(context.disassemble_flow(caller_entry), 0U);
    ASSERT_TRUE(context.create_function(caller_entry));
    const auto indirect_call = std::ranges::find_if(context.instructions(), [](const auto& item) {
        return std::ranges::any_of(item.second.instruction.pcode, [](const sleigh_runtime::PcodeOp& operation) {
            return operation.opcode == sleigh_runtime::PcodeOpcode::call_ind;
        });
    });
    ASSERT_NE(indirect_call, context.instructions().end()) << "The named function must contain a CALLIND";
    const Address call_source = indirect_call->first;
    const Function* target_function_before_initial_code_event = context.function_at(expected_target);

    SubroutineReferencesAnalyzer subroutine_references;
    ConstantPropagationAnalyzer constant_propagation;
    CancellationToken cancellation;
    const auto descriptor = subroutine_references.descriptor();
    std::vector<Address> initially_decoded_sources;
    initially_decoded_sources.reserve(context.instructions().size());
    for (const auto& [address, instruction] : context.instructions()) {
        static_cast<void>(instruction);
        initially_decoded_sources.push_back(address);
    }
    const std::array initial_code_event{AnalysisEvent{EventKind::code_added, std::move(initially_decoded_sources)}};
    subroutine_references.analyze(context, initial_code_event, cancellation);
    const Function* target_function_after_initial_code_event = context.function_at(expected_target);
    /// Checks the exact computed-call edge this test expects Constant Propagation to add later.
    /// @return True when the CALLIND source already has an analysis or listing call reference to the expected target.
    const auto has_expected_computed_call = [&] {
        return std::any_of(context.references().begin(), context.references().end(), [&](const Reference& reference) {
            return reference.source == call_source && reference.target == expected_target &&
                   reference.kind == ReferenceKind::computed_call;
        });
    };
    ASSERT_FALSE(has_expected_computed_call())
        << "The initial code-added callback must run before Constant Propagation materializes this CALLIND edge";
    EXPECT_EQ(target_function_after_initial_code_event, context.function_at(expected_target))
        << "The test's initial callback must establish the target state before the late computed reference is added";

    std::vector<AnalysisMutation> propagation_mutations;
    context.set_event_observer([&](const AnalysisContext&, const AnalysisMutation& mutation) {
        propagation_mutations.push_back(mutation);
    });
    constant_propagation.analyze(context, std::span<const AnalysisEvent>{}, cancellation);
    std::map<EventKind, std::vector<Address>> scheduled_addresses_by_kind;
    for (const auto& mutation : propagation_mutations) {
        // AutoAnalysisManager subscribes only to descriptor.triggers. The legacy priority_reentry_triggers field is
        // serialized metadata, not a dispatch gate; Ghidra's FunctionAnalyzer is likewise queued by CODE_ADDED.
        if (descriptor.triggers.contains(mutation.kind)) {
            scheduled_addresses_by_kind[mutation.kind].push_back(mutation.address);
        }
    }
    std::vector<AnalysisEvent> scheduled_subroutine_events;
    for (auto& [kind, addresses] : scheduled_addresses_by_kind) {
        scheduled_subroutine_events.push_back(AnalysisEvent{kind, std::move(addresses)});
    }
    ASSERT_TRUE(std::any_of(context.references().begin(), context.references().end(), [&](const Reference& reference) {
        return reference.source == call_source && reference.target == expected_target &&
               reference.kind == ReferenceKind::computed_call;
    })) << "Ghidra's oracle contains a call from CALLIND to _guard_check_icall_nop";
    EXPECT_FALSE(std::any_of(scheduled_subroutine_events.begin(), scheduled_subroutine_events.end(),
                            [&](const AnalysisEvent& event) {
                                return event.kind == EventKind::reference_added &&
                                       std::ranges::find(event.addresses, call_source) != event.addresses.end();
                            })) << "Ghidra does not requeue FunctionAnalyzer from REFERENCE_ADDED; its scheduler listens "
                                   "for CODE_ADDED source addresses";
    EXPECT_FALSE(std::any_of(scheduled_subroutine_events.begin(), scheduled_subroutine_events.end(),
                            [&](const AnalysisEvent& event) {
                                return event.kind == EventKind::code_added &&
                                       std::ranges::find(event.addresses, call_source) != event.addresses.end();
                            })) << "The CALLIND source was already decoded, so a computed reference alone must not "
                                   "re-enter FunctionAnalyzer; only a later CODE_ADDED event containing this source "
                                   "would make Ghidra inspect its outgoing references again";

    subroutine_references.analyze(context, scheduled_subroutine_events, cancellation);
    EXPECT_EQ(context.function_at(expected_target), target_function_after_initial_code_event)
        << "The late computed CALLIND edge must not change this target's function state unless Ghidra's "
           "CODE_ADDED event actually includes the CALLIND source; baseline function state is preserved";
}

/// Verifies call-return stack cleanup prevents a stale return address from becoming a computed function target.
TEST(ConstantPropagationAnalyzer, RestoresCallerStackBeforeResolvingLaterIndirectCall) {
    auto context = load_fixture("constant_propagation", "test_call_return_stack_alias.exe");
    context.options() = {};
    context.options().disassemble_entry_points = true;
    context.options().reference = true;
    context.options().subroutine_references = true;
    context.options().constant_propagation = true;
    context.options().x86_constant_reference = true;
    context.options().seed_provider_functions = false;
    context.options().maximum_disassembly_instructions = 10000;

    std::vector<std::string> candidate_decisions;
    context.set_function_candidate_decision_handler(
        [&](Address address, std::string_view producer, std::string_view outcome, std::string_view reason,
            std::optional<Address> owner) {
            candidate_decisions.push_back(std::format(
                "address=0x{:X} producer={} outcome={} reason={} owner={}", address, producer, outcome, reason,
                owner ? std::format("0x{:X}", *owner) : "none"));
        });

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<DisassembleEntryPointsAnalyzer>());
    manager.register_analyzer(std::make_unique<ReferenceAnalyzer>());
    manager.register_analyzer(std::make_unique<SubroutineReferencesAnalyzer>());
    manager.register_analyzer(std::make_unique<ConstantPropagationAnalyzer>());
    manager.register_analyzer(std::make_unique<X86ConstantReferenceAnalyzer>());
    const auto result = manager.analyze();
    ASSERT_TRUE(result.completed);

    constexpr Address entry = 0x140001000U;
    constexpr Address computed_target = 0x140001009U;
    constexpr Address indirect_call = 0x14000100FU;
    EXPECT_FALSE(std::any_of(context.references().begin(), context.references().end(), [&](const Reference& reference) {
        return reference.source == indirect_call && reference.target == computed_target &&
               reference.kind == ReferenceKind::computed_call;
    })) << "Ghidra's x86 Constant Reference Analyzer leaves [RSP+8] unresolved after the prior calls return";
    EXPECT_EQ(context.function_at(computed_target), nullptr)
        << "The stale return address must not split the caller body into an extra function";
    ASSERT_NE(context.function_at(entry), nullptr)
        << "decoded_entry=" << context.instructions().contains(entry) << "; functions=" << context.functions().size()
        << "; candidate decisions=" << ::testing::PrintToString(candidate_decisions);
    expect_function_bodies(context, std::array{ExpectedFunctionBody{entry, {{entry, 0x140001017U}}}});
    EXPECT_EQ(context.functions().size(), 3U)
        << "Only the entry function and the two direct-call helpers should exist";
}

/// Verifies a stack-resolved indirect jump in unowned code is visible to Shared Return's function callback.
TEST(ConstantPropagationAnalyzer, ResolvesUnownedStackIndirectJumpBeforeSharedReturnOverride) {
    auto context = load_fixture("constant_propagation", "test_indirect_stack_jump.exe");
    context.options() = {};
    context.options().seed_provider_functions = false;
    context.options().constant_propagation = true;
    context.options().shared_return_calls = true;
    context.options().shared_return_assume_contiguous_functions_only = false;

    const auto find_export = [&](std::string_view name) {
        return std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                            [&](const auto& symbol) { return symbol.name && *symbol.name == name; });
    };
    const auto orphan = find_export("orphan_stack_jump");
    const auto jump = find_export("computed_jump_site");
    const auto target = find_export("computed_target");
    ASSERT_NE(orphan, context.image().exported_symbols().end());
    ASSERT_NE(jump, context.image().exported_symbols().end());
    ASSERT_NE(target, context.image().exported_symbols().end());

    ASSERT_GT(context.disassemble_flow(orphan->address_va), 0U);
    ASSERT_GT(context.disassemble_flow(target->address_va), 0U);
    ASSERT_TRUE(context.create_function(target->address_va));
    EXPECT_EQ(context.function_containing(orphan->address_va), nullptr)
        << "The test jump must stay outside every function body, as in the GTA5 source block";

    std::vector<Address> orphan_addresses;
    for (auto instruction = context.instructions().lower_bound(orphan->address_va);
         instruction != context.instructions().end() && instruction->first < target->address_va; ++instruction) {
        if (context.function_containing(instruction->first) == nullptr) {
            orphan_addresses.push_back(instruction->first);
        }
    }
    ASSERT_TRUE(std::ranges::find(orphan_addresses, jump->address_va) != orphan_addresses.end());

    CancellationToken cancellation;
    ConstantPropagationAnalyzer constants;
    const std::array code_event{AnalysisEvent{EventKind::code_added, std::move(orphan_addresses)}};
    constants.analyze(context, code_event, cancellation);
    auto reference = std::find_if(context.references().begin(), context.references().end(), [&](const Reference& item) {
        return item.source == jump->address_va && item.target == target->address_va &&
               item.kind == ReferenceKind::computed_jump;
    });
    ASSERT_NE(reference, context.references().end())
        << "The unowned BRANCHIND over the stored RSP-relative pointer must retain its computed-jump target";

    SharedReturnCallsAnalyzer shared_return;
    const std::array function_event{AnalysisEvent{EventKind::function_added, {target->address_va}}};
    shared_return.analyze(context, function_event, cancellation);

    reference = std::find_if(context.references().begin(), context.references().end(), [&](const Reference& item) {
        return item.source == jump->address_va && item.target == target->address_va;
    });
    ASSERT_NE(reference, context.references().end());
    EXPECT_EQ(reference->kind, ReferenceKind::computed_call);
    EXPECT_EQ(reference->flow_override, FlowOverride::call_return);
}

/// Mirrors the GTA5 stack-value sequence that places an LEA target into [RSP-8] through XCHG.
TEST(ConstantPropagationAnalyzer, ResolvesUnownedXchgStackIndirectJumpBeforeSharedReturnOverride) {
    auto context = load_fixture("constant_propagation", "test_indirect_stack_xchg_jump.exe");
    context.options() = {};
    context.options().seed_provider_functions = false;
    context.options().constant_propagation = true;
    context.options().shared_return_calls = true;
    context.options().shared_return_assume_contiguous_functions_only = false;

    const auto find_export = [&](std::string_view name) {
        return std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                            [&](const auto& symbol) { return symbol.name && *symbol.name == name; });
    };
    const auto orphan = find_export("orphan_stack_jump");
    const auto jump = find_export("computed_jump_site");
    const auto target = find_export("computed_target");
    ASSERT_NE(orphan, context.image().exported_symbols().end());
    ASSERT_NE(jump, context.image().exported_symbols().end());
    ASSERT_NE(target, context.image().exported_symbols().end());

    ASSERT_GT(context.disassemble_flow(orphan->address_va), 0U);
    ASSERT_GT(context.disassemble_flow(target->address_va), 0U);
    ASSERT_TRUE(context.create_function(target->address_va));
    EXPECT_EQ(context.function_containing(orphan->address_va), nullptr)
        << "The XCHG jump source must remain unowned while Constant Propagation analyzes it";

    std::vector<Address> orphan_addresses;
    for (auto instruction = context.instructions().lower_bound(orphan->address_va);
         instruction != context.instructions().end() && instruction->first < target->address_va; ++instruction) {
        if (context.function_containing(instruction->first) == nullptr) {
            orphan_addresses.push_back(instruction->first);
        }
    }
    ASSERT_TRUE(std::ranges::find(orphan_addresses, jump->address_va) != orphan_addresses.end());

    // Leave the code-added events queued so the real manager coalesces and delivers the decoded region to CP.
    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<ConstantPropagationAnalyzer>());
    const std::span<const Address> no_seeds{};
    const auto analysis = manager.analyze(no_seeds);
    ASSERT_TRUE(analysis.completed);
    auto reference = std::find_if(context.references().begin(), context.references().end(), [&](const Reference& item) {
        return item.source == jump->address_va && item.target == target->address_va &&
               item.kind == ReferenceKind::computed_jump;
    });
    ASSERT_NE(reference, context.references().end())
        << "The manager-delivered unowned code_added batch must resolve the XCHG/RSP BRANCHIND like Ghidra";

    SharedReturnCallsAnalyzer shared_return;
    CancellationToken cancellation;
    const std::array function_event{AnalysisEvent{EventKind::function_added, {target->address_va}}};
    shared_return.analyze(context, function_event, cancellation);

    reference = std::find_if(context.references().begin(), context.references().end(), [&](const Reference& item) {
        return item.source == jump->address_va && item.target == target->address_va;
    });
    ASSERT_NE(reference, context.references().end());
    EXPECT_EQ(reference->kind, ReferenceKind::computed_call);
    EXPECT_EQ(reference->flow_override, FlowOverride::call_return);
}

/// Verifies a genuine register-constant CALL target is still materialized after restoring the return stack state.
TEST(ConstantPropagationAnalyzer, PreservesValidComputedCallIntoExistingFunctionBody) {
    auto context = load_fixture("constant_propagation", "test_computed_call_within_parent.exe");
    context.options() = {};
    context.options().disassemble_entry_points = true;
    context.options().reference = true;
    context.options().subroutine_references = true;
    context.options().constant_propagation = true;
    context.options().x86_constant_reference = true;
    context.options().seed_provider_functions = false;
    context.options().maximum_disassembly_instructions = 10000;

    std::vector<std::string> candidate_decisions;
    context.set_function_candidate_decision_handler(
        [&](Address address, std::string_view producer, std::string_view outcome, std::string_view reason,
            std::optional<Address> owner) {
            candidate_decisions.push_back(std::format(
                "address=0x{:X} producer={} outcome={} reason={} owner={}", address, producer, outcome, reason,
                owner ? std::format("0x{:X}", *owner) : "none"));
        });

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<DisassembleEntryPointsAnalyzer>());
    manager.register_analyzer(std::make_unique<ReferenceAnalyzer>());
    manager.register_analyzer(std::make_unique<SubroutineReferencesAnalyzer>());
    manager.register_analyzer(std::make_unique<ConstantPropagationAnalyzer>());
    manager.register_analyzer(std::make_unique<X86ConstantReferenceAnalyzer>());
    const auto result = manager.analyze();
    ASSERT_TRUE(result.completed);

    constexpr Address entry = 0x140001000U;
    constexpr Address computed_target = 0x14000100AU;
    constexpr Address call_site = 0x140001007U;
    EXPECT_TRUE(std::any_of(context.references().begin(), context.references().end(), [&](const Reference& reference) {
        return reference.source == call_site && reference.target == computed_target &&
               reference.kind == ReferenceKind::computed_call;
    })) << "The known LEA/RAX target must remain a real computed-call edge";
    EXPECT_EQ(context.function_at(computed_target), nullptr)
        << "The target is already owned by the caller; Ghidra's ConstantPropagationContextEvaluator will not create "
           "a nested function inside an existing function body; functions="
        << context.functions().size() << "; candidate decisions=" << ::testing::PrintToString(candidate_decisions);
    ASSERT_NE(context.function_containing(computed_target), nullptr);
    EXPECT_EQ(context.function_containing(computed_target)->entry, entry);
    EXPECT_EQ(context.function_at(entry)->body_ranges,
              (std::vector<AddressRange>{{entry, computed_target}}));
}

/// Verifies Ghidra's x64 default calling convention emits a PARAM reference from the last argument write to an
/// interior image pointer passed in RCX, preserving the relationship needed by aligned ASCII string analysis.
TEST(ConstantPropagationAnalyzer, AddsParameterReferenceForInteriorPointerArgument) {
    auto context = load_fixture("constant_propagation", "test_parameter_pointer_reference.exe");
    /// Finds an exported fixture symbol so the regression stays independent of linker section placement.
    /// @param name Exact export spelling emitted by the deterministic MASM fixture.
    /// @return The matching export record, or the end iterator when the fixture is malformed.
    const auto find_export = [&](std::string_view name) {
        return std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                            [&](const auto& symbol) { return symbol.name && *symbol.name == name; });
    };
    const auto entry = find_export("fixture_entry");
    const auto text = find_export("parameter_reference_text");
    const auto text_interior_add = find_export("parameter_reference_text_interior_add");
    const auto partial_text = find_export("parameter_reference_partial_text");
    const auto partial_write = find_export("parameter_reference_partial_write");
    const auto call_partial_text = find_export("parameter_reference_call_partial_text");
    const auto call_partial_write = find_export("parameter_reference_call_partial_write");
    const auto branch_partial_text = find_export("parameter_reference_branch_partial_text");
    const auto branch_partial_decoy = find_export("parameter_reference_branch_partial_decoy");
    const auto branch_text_add = find_export("parameter_reference_branch_text_add");
    const auto branch_decoy_add = find_export("parameter_reference_branch_decoy_add");
    const auto branch_partial_write = find_export("parameter_reference_branch_partial_write");
    const auto branch_no_call_text = find_export("parameter_reference_branch_no_call_text");
    const auto branch_no_call_decoy = find_export("parameter_reference_branch_no_call_decoy");
    const auto branch_no_call_write = find_export("parameter_reference_branch_no_call_write");
    ASSERT_NE(entry, context.image().exported_symbols().end());
    ASSERT_NE(text, context.image().exported_symbols().end());
    ASSERT_NE(text_interior_add, context.image().exported_symbols().end());
    ASSERT_NE(partial_text, context.image().exported_symbols().end());
    ASSERT_NE(partial_write, context.image().exported_symbols().end());
    ASSERT_NE(call_partial_text, context.image().exported_symbols().end());
    ASSERT_NE(call_partial_write, context.image().exported_symbols().end());
    ASSERT_NE(branch_partial_text, context.image().exported_symbols().end());
    ASSERT_NE(branch_partial_decoy, context.image().exported_symbols().end());
    ASSERT_NE(branch_text_add, context.image().exported_symbols().end());
    ASSERT_NE(branch_decoy_add, context.image().exported_symbols().end());
    ASSERT_NE(branch_partial_write, context.image().exported_symbols().end());
    ASSERT_NE(branch_no_call_text, context.image().exported_symbols().end());
    ASSERT_NE(branch_no_call_decoy, context.image().exported_symbols().end());
    ASSERT_NE(branch_no_call_write, context.image().exported_symbols().end());

    context.options() = {};
    context.options().constant_propagation = true;
    context.options().seed_provider_functions = false;
    ASSERT_GT(context.disassemble_flow(entry->address_va), 0U)
        << "The fixture must decode LEA, the interior-pointer ADD, and CALL before propagation";
    ASSERT_TRUE(context.create_function(entry->address_va));
    ASSERT_TRUE(context.instructions().contains(text_interior_add->address_va))
        << "The interior-pointer write should remain a distinct instruction before the call";

    ConstantPropagationAnalyzer analyzer;
    CancellationToken cancellation;
    analyzer.analyze(context, std::span<const AnalysisEvent>{}, cancellation);

    EXPECT_TRUE(std::ranges::any_of(context.references(), [&](const Reference& reference) {
        return reference.source == text_interior_add->address_va && reference.target == text->address_va + 1U &&
               reference.kind == ReferenceKind::parameter && reference.operand_index == 0U &&
               reference.analysis_source;
    })) << "Ghidra adds an analysis PARAM reference from ADD RCX,1 to text + 1 at the following CALL";

    EXPECT_TRUE(std::ranges::any_of(context.references(), [&](const Reference& reference) {
        return reference.source == partial_write->address_va && reference.target == partial_text->address_va + 1U &&
               reference.kind == ReferenceKind::parameter && reference.operand_index == 1U &&
               reference.analysis_source;
    })) << "Ghidra merges MOV DL,1 into the prior RDX pointer and attributes PARAM to that partial-register write";

    EXPECT_TRUE(std::ranges::any_of(context.references(), [&](const Reference& reference) {
        return reference.source == call_partial_write->address_va &&
               reference.target == call_partial_text->address_va + 1U &&
               reference.kind == ReferenceKind::parameter && reference.operand_index == 1U &&
               reference.analysis_source;
    })) << "Ghidra's x64 default killed-by-call set preserves RDX across CALL before merging MOV DL,1";

    /// Checks both branch alternatives at the join and the single post-join partial-write result reported by Ghidra.
    /// @param reference Candidate relation emitted by Constant Propagation for an argument register.
    /// @return True when the relation matches the requested source, target, and kind.
    /// @pre The fixture exports both branch targets and the instruction that writes DL after the join.
    const auto has_parameter_reference = [&](Address source, Address target, std::uint32_t operand_index) {
        return std::ranges::any_of(context.references(), [&](const Reference& reference) {
            return reference.source == source && reference.target == target &&
                   reference.kind == ReferenceKind::parameter && reference.operand_index == operand_index &&
                   reference.analysis_source;
        });
    };
    const auto has_branch_candidate_reference = [&](Address source, Address target) {
        return std::ranges::any_of(context.references(), [&](const Reference& reference) {
            return reference.source == source && reference.target == target &&
                   reference.kind == ReferenceKind::parameter && reference.analysis_source;
        });
    };
    EXPECT_TRUE(has_branch_candidate_reference(branch_text_add->address_va,
                                              branch_partial_text->address_va + 0x18U))
        << "Ghidra emits a branch-path PARAM for the text candidate before the partial-register write";
    EXPECT_TRUE(has_branch_candidate_reference(branch_decoy_add->address_va,
                                              branch_partial_decoy->address_va + 0x18U))
        << "Ghidra emits a branch-path PARAM for the decoy candidate before the partial-register write";
    EXPECT_TRUE(std::ranges::any_of(context.references(), [&](const Reference& reference) {
        return reference.target == branch_partial_text->address_va + 0x18U &&
               reference.source == branch_text_add->address_va && reference.kind == ReferenceKind::parameter &&
               reference.operand_index == 0U && reference.analysis_source;
    })) << "Ghidra assigns the ADD RDX branch candidate to operand index zero";
    EXPECT_TRUE(std::ranges::any_of(context.references(), [&](const Reference& reference) {
        return reference.target == branch_partial_decoy->address_va + 0x18U &&
               reference.source == branch_decoy_add->address_va && reference.kind == ReferenceKind::parameter &&
               reference.operand_index == 0U && reference.analysis_source;
    })) << "Ghidra assigns the decoy ADD RDX branch candidate to operand index zero";
    EXPECT_TRUE(has_parameter_reference(branch_partial_write->address_va,
                                        branch_partial_text->address_va + 0x19U, 1U))
        << "Ghidra carries the selected branch pointer through the join and MOV DL,1";
    EXPECT_FALSE(has_parameter_reference(branch_partial_write->address_va,
                                         branch_partial_decoy->address_va + 0x19U, 1U))
        << "Ghidra does not fan the post-join partial write out to the other branch candidate";
    EXPECT_TRUE(has_parameter_reference(branch_no_call_write->address_va,
                                         branch_no_call_text->address_va + 0x19U, 1U))
        << "Ghidra propagates the fall-through candidate through MOV DL when no earlier call stops the joined path";
    EXPECT_TRUE(has_parameter_reference(branch_no_call_write->address_va,
                                         branch_no_call_decoy->address_va + 0x19U, 1U))
        << "Ghidra propagates the alternate candidate through MOV DL before the first joined call";
}

/// Verifies the reference side channel never drops feasible interior pointers when one join exceeds its fixed capacity.
TEST(ConstantPropagationAnalyzer, PreservesEveryInteriorParameterAcrossWideBranchJoin) {
    auto context = load_fixture("constant_propagation", "test_parameter_pointer_reference.exe");
    /// Finds a deterministic fixture export by its MASM symbol name.
    /// @param name Exact exported spelling of the branch function or string target.
    /// @return Matching export record, or the end iterator when the fixture is malformed.
    const auto find_export = [&](std::string_view name) {
        return std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                            [&](const auto& symbol) { return symbol.name && *symbol.name == name; });
    };
    const auto entry = find_export("parameter_reference_many_branch_entry");
    ASSERT_NE(entry, context.image().exported_symbols().end());
    const std::array target_names{
        "parameter_reference_many_branch_target_00", "parameter_reference_many_branch_target_01",
        "parameter_reference_many_branch_target_02", "parameter_reference_many_branch_target_03",
        "parameter_reference_many_branch_target_04", "parameter_reference_many_branch_target_05",
        "parameter_reference_many_branch_target_06", "parameter_reference_many_branch_target_07",
        "parameter_reference_many_branch_target_08", "parameter_reference_many_branch_target_09",
        "parameter_reference_many_branch_target_10", "parameter_reference_many_branch_target_11",
        "parameter_reference_many_branch_target_12", "parameter_reference_many_branch_target_13",
        "parameter_reference_many_branch_target_14", "parameter_reference_many_branch_target_15",
        "parameter_reference_many_branch_target_16", "parameter_reference_many_branch_target_17",
        "parameter_reference_many_branch_target_18", "parameter_reference_many_branch_target_19"};

    context.options() = {};
    context.options().constant_propagation = true;
    context.options().seed_provider_functions = false;
    ASSERT_GT(context.disassemble_flow(entry->address_va), 0U)
        << "The fixture must decode all twenty pointer alternatives and their shared CALL";
    ASSERT_TRUE(context.create_function(entry->address_va));

    ConstantPropagationAnalyzer analyzer;
    CancellationToken cancellation;
    analyzer.analyze(context, std::span<const AnalysisEvent>{}, cancellation);

    for (const std::string_view name : target_names) {
        const auto target = find_export(name);
        ASSERT_NE(target, context.image().exported_symbols().end()) << name;
        EXPECT_TRUE(std::ranges::any_of(context.references(), [&](const Reference& reference) {
            return reference.kind == ReferenceKind::parameter && reference.target == target->address_va + 1U &&
                   reference.analysis_source;
        })) << "Ghidra retains the interior-pointer PARAM reference for " << name;
    }
}

} // namespace
} // namespace recode::analyzer::tests
