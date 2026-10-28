// Module purpose: This module validates signature-to-PUSH selection against Ghidra's reverse traversal, thunk path,
// nested-call skips, and primary-symbol boundary without fabricating native listing comments or parameter symbols.
module;

#include <gtest/gtest.h>

export module windows_pe_x86_propagate_external_parameters_tests;

import analyzer_test_support;
import analyzer_reference;
import analyzer_windows_pe_x86_propagate_external_parameters;
import std;

namespace recode::analyzer::tests {
namespace {

/// Supplies the fixture's existing MessageBox signature and caller Function before the analyzer is invoked.
/// @param context Loaded PE fixture whose existing code, imports, and IAT are used for the test.
/// @param external_iat Receives the fixture's MessageBoxA IAT slot after its signature is installed.
/// @post The caller at 0x00401010 and imported function at the IAT are available through AnalysisContext lookups.
::testing::AssertionResult prepare_parameter_fixture(AnalysisContext& context, Address& external_iat) {
    context.options().seed_provider_functions = false;
    const auto entry = context.image().entry_point_va();
    if (!entry) {
        return ::testing::AssertionFailure() << "fixture PE has no entry point";
    }
    if (context.disassemble_flow(*entry) == 0U) {
        return ::testing::AssertionFailure() << "fixture entry produced no decoded flow";
    }
    const auto external = std::find_if(context.external_symbols().begin(), context.external_symbols().end(),
                                       [](const ExternalSymbol& symbol) { return symbol.name == "MessageBoxA"; });
    if (external == context.external_symbols().end()) {
        return ::testing::AssertionFailure() << "fixture import table has no MessageBoxA";
    }
    sleigh_runtime::Instruction external_stub;
    external_stub.address = external->iat_address;
    external_stub.length = 1;
    external_stub.mnemonic = "NOP";
    if (!context.define_instruction(std::move(external_stub)) || !context.create_function(*entry) ||
        !context.create_function(external->iat_address) ||
        !context.create_function(0x401010ULL, "propagate_parameters")) {
        return ::testing::AssertionFailure() << "fixture functions or IAT stub could not be initialized";
    }
    if (!context.set_function_signature(external->iat_address, "__stdcall", "int",
                                        {FunctionParameter{"window", "void *", "stack", 0, 4, false},
                                         FunctionParameter{"text", "char *", "stack", 4, 4, false},
                                         FunctionParameter{"caption", "char *", "stack", 8, 4, false},
                                         FunctionParameter{"type", "int", "stack", 12, 4, false}},
                                        false)) {
        return ::testing::AssertionFailure() << "fixture MessageBoxA signature could not be installed";
    }
    CancellationToken cancellation;
    ReferenceAnalyzer reference_analyzer;
    reference_analyzer.analyze(context, {}, cancellation);
    external_iat = external->iat_address;
    return ::testing::AssertionSuccess();
}

/// Returns the exact sorted primary-symbol addresses used to model CodeUnit.getLabel() in the native context.
/// @param context Analysis context whose symbols are the test's label source.
/// @return Sorted unique addresses carrying a primary symbol.
std::vector<Address> primary_symbols_for_test(const AnalysisContext& context) {
    std::vector<Address> addresses;
    for (const auto& symbol : context.symbols()) {
        if (symbol.primary) {
            addresses.push_back(symbol.address);
        }
    }
    std::ranges::sort(addresses);
    addresses.erase(std::unique(addresses.begin(), addresses.end()), addresses.end());
    return addresses;
}

/// Collects transient call/PUSH assignments from the same visitor used by the production analyzer.
/// @param context Analysis state supplying the caller body and nested-call references.
/// @param caller Function body whose preceding PUSH instructions are visited.
/// @param call_address Outer call instruction whose arguments are being selected.
/// @param parameter_count Number of target formal parameters.
/// @param labels Sorted primary-symbol addresses that terminate the reverse walk after that instruction.
/// @param cancellation Cooperative token passed to the analyzer helper.
/// @return Assignments in formal parameter order; no comments, symbols, or bookmarks are created.
std::vector<ParameterPushAssignment> collect_call_assignments(const AnalysisContext& context, const Function& caller,
                                                              Address call_address, std::size_t parameter_count,
                                                              std::span<const Address> labels,
                                                              CancellationToken& cancellation) {
    std::vector<ParameterPushAssignment> assignments;
    WindowsPeX86PropagateExternalParametersAnalyzer::visit_call_pushes(
        context, caller, call_address, parameter_count, labels, cancellation,
        [&](const ParameterPushAssignment& assignment) { assignments.push_back(assignment); });
    return assignments;
}

/// Finds an executable range large enough for isolated synthetic call and branch tests.
/// @param context Loaded fixture supplying mapped executable regions and decoded instruction extents.
/// @param required_bytes Minimum contiguous mapped bytes needed by the test sequence.
/// @return First free decoded-listing gap that fits, or zero when no such range exists.
Address find_synthetic_code_start(const AnalysisContext& context, std::size_t required_bytes) {
    if (required_bytes == 0U) {
        return 0U;
    }
    for (const auto& region : context.image().memory_regions()) {
        if (!region.executable || region.size < required_bytes) {
            continue;
        }
        const Address region_end = region.start + region.size - 1U;
        Address candidate = region.start;
        for (const auto& [address, record] : context.instructions()) {
            if (address < region.start || address > region_end) {
                continue;
            }
            if (address > candidate && address - candidate >= required_bytes) {
                return candidate;
            }
            const Address next = address + std::max<std::uint32_t>(record.instruction.length, 1U);
            candidate = std::max(candidate, next);
        }
        if (candidate <= region_end && required_bytes - 1U <= region_end - candidate) {
            return candidate;
        }
    }
    return 0U;
}

/// Creates one controlled instruction record for call-selection tests without decoding fixture bytes.
/// @param address Mapped executable address assigned to the instruction.
/// @param mnemonic Exact display mnemonic consumed by the port's Java-equivalent checks.
/// @param length Instruction extent used to prevent overlap in the listing model.
/// @param flow Flow category used by function creation when this record is a call or return.
/// @param target Optional RAM target recorded for call/jump fixture instructions.
/// @return Synthetic instruction ready for `AnalysisContext::define_instruction`.
sleigh_runtime::Instruction synthetic_instruction(Address address, std::string mnemonic, std::uint32_t length,
                                                  sleigh_runtime::FlowKind flow,
                                                  std::optional<Address> target = std::nullopt) {
    sleigh_runtime::Instruction instruction;
    instruction.address = address;
    instruction.mnemonic = std::move(mnemonic);
    instruction.length = length;
    if (target) {
        instruction.flow = {flow, sleigh_runtime::Varnode{"ram", *target, 4U}, true, false};
    } else if (flow == sleigh_runtime::FlowKind::return_op) {
        instruction.flow = {flow, std::nullopt, false, true};
    } else {
        instruction.flow.kind = flow;
    }
    return instruction;
}

/// Adds a reference only when the fixture does not already contain its exact source/destination pair.
/// @param context Analysis state whose indexed reference relation is extended only when absent.
/// @param source Call or thunk instruction address.
/// @param target Callee entry or imported IAT address.
/// @param kind Native relation type corresponding to the modeled flow.
/// @return True when the edge already existed or was successfully inserted.
bool ensure_reference(AnalysisContext& context, Address source, Address target, ReferenceKind kind) {
    const auto existing = std::ranges::find_if(context.references(), [&](const Reference& reference) {
        return reference.source == source && reference.target == target;
    });
    return existing != context.references().end() ||
           context.add_reference(Reference{source, target, kind, std::nullopt, std::nullopt, FlowOverride::none, true});
}

/// Verifies the checked-in signature maps nearest-to-call PUSHes to formal parameters in Java order.
TEST(WindowsPeX86PropagateExternalParametersAnalyzerTest, SelectsDirectCallArgumentsInFormalOrder) {
    auto context = load_fixture("windows_pe_x86_propagate_external_parameters");
    Address external_iat{};
    ASSERT_TRUE(prepare_parameter_fixture(context, external_iat));
    const Function* const caller = context.function_containing(0x401021ULL);
    const Function* const external_function = context.function_at(external_iat);
    ASSERT_NE(caller, nullptr);
    ASSERT_NE(external_function, nullptr);
    for (const Address expected_push : {0x401013ULL, 0x401015ULL, 0x40101aULL, 0x40101fULL}) {
        // The Ghidra fixture records these four PUSHes in the caller CodeBlock; missing starts implicate body carving.
        ASSERT_TRUE(caller->instruction_starts.contains(expected_push)) << std::format("{:#x}", expected_push);
        ASSERT_TRUE(context.instructions().contains(expected_push)) << std::format("{:#x}", expected_push);
    }
    const auto labels = primary_symbols_for_test(context);
    CancellationToken cancellation;
    EXPECT_EQ(collect_call_assignments(context, *caller, 0x401021ULL, external_function->parameters.size(), labels,
                                       cancellation),
              (std::vector<ParameterPushAssignment>{{0x401021ULL, 0x40101fULL, 0U},
                                                    {0x401021ULL, 0x40101aULL, 1U},
                                                    {0x401021ULL, 0x401015ULL, 2U},
                                                    {0x401021ULL, 0x401013ULL, 3U}}));
    WindowsPeX86PropagateExternalParametersAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);
    EXPECT_TRUE(std::ranges::none_of(context.bookmarks(), [](const Bookmark& bookmark) {
        return bookmark.category == "External Parameter";
    }));
    EXPECT_TRUE(std::ranges::none_of(context.symbols(), [](const SymbolRecord& symbol) {
        return symbol.kind == "external_parameter";
    }));
}

/// Verifies an imported JMP thunk resolves its incoming CALL using the target-indexed reference API.
TEST(WindowsPeX86PropagateExternalParametersAnalyzerTest, FollowsImportedThunkBackToCaller) {
    auto context = load_fixture("windows_pe_x86_propagate_external_parameters");
    Address external_iat{};
    ASSERT_TRUE(prepare_parameter_fixture(context, external_iat));
    constexpr Address thunk_entry = 0x401000ULL;
    constexpr Address caller_call = 0x401021ULL;
    if (!context.instructions().contains(thunk_entry)) {
        ASSERT_TRUE(context.define_instruction(synthetic_instruction(thunk_entry, "JMP", 6U,
                                                                    sleigh_runtime::FlowKind::indirect_branch,
                                                                    external_iat)));
    }
    ASSERT_TRUE(context.create_function(thunk_entry, "fixture_message_box_thunk") ||
                context.function_at(thunk_entry) != nullptr);
    if (context.function_at(thunk_entry) != nullptr && !context.function_at(thunk_entry)->thunk) {
        ASSERT_TRUE(context.set_function_thunk(thunk_entry, true));
    }
    ASSERT_TRUE(ensure_reference(context, thunk_entry, external_iat, ReferenceKind::external));
    ASSERT_TRUE(ensure_reference(context, caller_call, thunk_entry, ReferenceKind::unconditional_call));

    const auto external = std::find_if(context.external_symbols().begin(), context.external_symbols().end(),
                                       [external_iat](const ExternalSymbol& symbol) {
                                           return symbol.iat_address == external_iat;
                                       });
    ASSERT_NE(external, context.external_symbols().end());
    const Function* const external_function = context.function_at(external_iat);
    ASSERT_NE(external_function, nullptr);
    ASSERT_NE(context.function_containing(caller_call), nullptr);

    std::vector<ParameterPushAssignment> assignments;
    const auto labels = primary_symbols_for_test(context);
    CancellationToken cancellation;
    WindowsPeX86PropagateExternalParametersAnalyzer::visit_external_parameter_pushes(
        context, *external, *external_function, labels, cancellation,
        [&](const ParameterPushAssignment& assignment) { assignments.push_back(assignment); });

    EXPECT_EQ(assignments,
              (std::vector<ParameterPushAssignment>{{caller_call, 0x40101fULL, 0U},
                                                    {caller_call, 0x40101aULL, 1U},
                                                    {caller_call, 0x401015ULL, 2U},
                                                    {caller_call, 0x401013ULL, 3U}}));
}

/// Verifies nested CALL arguments are skipped and propagation stops after processing a primary-symbol code unit.
TEST(WindowsPeX86PropagateExternalParametersAnalyzerTest, SkipsNestedArgumentsAndStopsAtLabel) {
    auto context = load_fixture("windows_pe_x86_propagate_external_parameters");
    const auto entry = context.image().entry_point_va();
    ASSERT_TRUE(entry.has_value());
    ASSERT_GT(context.disassemble_flow(*entry), 0U);
    const Address scratch = find_synthetic_code_start(context, 0xD0U);
    ASSERT_NE(scratch, 0U);
    constexpr Address spacing = 8U;
    const Address nested_call = scratch + 5U * spacing;
    const Address outer_call = scratch + 9U * spacing;
    const Address nested_function = scratch + 0xC0U;

    const std::array<std::pair<Address, std::string_view>, 9> nested_sequence{{
        {scratch, "PUSH"}, {scratch + spacing, "PUSH"}, {scratch + 2U * spacing, "PUSH"},
        {scratch + 3U * spacing, "PUSH"}, {scratch + 4U * spacing, "PUSH"}, {nested_call, "CALL"},
        {scratch + 6U * spacing, "PUSH"}, {scratch + 7U * spacing, "PUSH"}, {outer_call, "CALL"}}};
    Function nested_caller;
    nested_caller.entry = scratch;
    for (const auto& [address, mnemonic] : nested_sequence) {
        const bool is_nested_call = address == nested_call;
        const bool is_outer_call = address == outer_call;
        const Address target = is_nested_call ? nested_function : 0U;
        ASSERT_TRUE(context.define_instruction(synthetic_instruction(
            address, std::string{mnemonic}, is_nested_call || is_outer_call ? 5U : 1U,
            is_nested_call || is_outer_call ? sleigh_runtime::FlowKind::call : sleigh_runtime::FlowKind::none,
            is_nested_call ? std::optional<Address>{target} : std::nullopt)));
        nested_caller.instruction_starts.insert(address);
    }
    ASSERT_TRUE(context.define_instruction(synthetic_instruction(nested_function, "RET", 1U,
                                                                sleigh_runtime::FlowKind::return_op)));
    ASSERT_TRUE(context.create_function(nested_function, "nested_callee"));
    ASSERT_TRUE(context.set_function_signature(
        nested_function, "__cdecl", "int",
        {FunctionParameter{"first", "int", "stack", 0U, 4U, false},
         FunctionParameter{"second", "int", "stack", 4U, 4U, false},
         FunctionParameter{"third", "int", "stack", 8U, 4U, false}},
        false));
    ASSERT_TRUE(ensure_reference(context, nested_call, nested_function, ReferenceKind::unconditional_call));

    const Address branch_scratch = scratch + 0x80U;
    const Address labeled_push = branch_scratch + 2U * spacing;
    const Address branch_call = branch_scratch + 4U * spacing;
    Function branch_caller;
    branch_caller.entry = branch_scratch;
    const std::array<Address, 5> branch_starts{branch_scratch, branch_scratch + spacing, labeled_push,
                                              branch_scratch + 3U * spacing, branch_call};
    for (const Address address : branch_starts) {
        const bool is_call = address == branch_call;
        ASSERT_TRUE(context.define_instruction(synthetic_instruction(
            address, is_call ? "CALL" : "PUSH", is_call ? 5U : 1U,
            is_call ? sleigh_runtime::FlowKind::call : sleigh_runtime::FlowKind::none)));
        branch_caller.instruction_starts.insert(address);
    }
    ASSERT_TRUE(context.add_symbol(SymbolRecord{labeled_push, {}, "parameter_boundary", {}, "label", false, true}));

    Function external_function;
    external_function.parameters = {FunctionParameter{"window", "void *", "stack", 0U, 4U, false},
                                    FunctionParameter{"text", "char *", "stack", 4U, 4U, false},
                                    FunctionParameter{"caption", "char *", "stack", 8U, 4U, false},
                                    FunctionParameter{"type", "int", "stack", 12U, 4U, false}};
    const auto labels = primary_symbols_for_test(context);
    CancellationToken cancellation;
    EXPECT_EQ(collect_call_assignments(context, nested_caller, outer_call, external_function.parameters.size(), labels,
                                       cancellation),
              (std::vector<ParameterPushAssignment>{{outer_call, scratch + 7U * spacing, 0U},
                                                    {outer_call, scratch + 6U * spacing, 1U},
                                                    {outer_call, scratch + spacing, 2U},
                                                    {outer_call, scratch, 3U}}));
    EXPECT_EQ(collect_call_assignments(context, branch_caller, branch_call, external_function.parameters.size(), labels,
                                       cancellation),
              (std::vector<ParameterPushAssignment>{{branch_call, branch_scratch + 3U * spacing, 0U},
                                                    {branch_call, labeled_push, 1U}}));
}

/// Verifies missing public external signatures produce no invented parameter comments, symbols, or bookmarks.
TEST(WindowsPeX86PropagateExternalParametersAnalyzerTest, DoesNotInventMissingSignatures) {
    auto context = load_fixture("windows_pe_x86_propagate_external_parameters");
    CancellationToken cancellation;
    WindowsPeX86PropagateExternalParametersAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);
    EXPECT_TRUE(context.bookmarks().empty());
    EXPECT_TRUE(context.symbols().empty());
}

} // namespace
} // namespace recode::analyzer::tests
