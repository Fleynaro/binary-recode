// Module purpose: This test module exercises legacy analyzer function-body discovery at its semantic boundaries,
// including flow filtering, duplicate entries, overlap carving, and exact instruction evidence needed by candidate
// publication.
module;

#include <gtest/gtest.h>

export module function_body_tests;

import analyzer_test_support;
import std;

namespace recode::analyzer::tests {
/// Captures coalesced event addresses so scheduler tests can verify their order and duplicate policy.
class EventAddressCaptureAnalyzer final : public Analyzer {
public:
    /// Returns a stable trigger contract for code creation and reference updates.
    /// @return Descriptor used by the test manager to route the two event families.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override {
        return {"Event Address Capture", 10, {EventKind::code_added, EventKind::reference_added}, {}};
    }

    /// Retains event addresses in delivery order without changing the analysis context.
    /// @param context Read-only-use analysis state; this test analyzer does not mutate it.
    /// @param events Coalesced add events scheduled by the manager.
    /// @param cancellation Cooperative stop token, unused because the capture is bounded by fixture setup.
    void analyze(AnalysisContext&, std::span<const AnalysisEvent> events, CancellationToken&) override {
        for (const auto& event : events) {
            auto& addresses = addresses_by_kind[event.kind];
            addresses.insert(addresses.end(), event.addresses.begin(), event.addresses.end());
            source_event_counts_by_kind[event.kind] += event.source_event_count;
            last_sequences_by_kind[event.kind] = event.last_sequence;
        }
    }

    /// Address batches captured for each triggered event family, preserving manager delivery order.
    std::map<EventKind, std::vector<Address>> addresses_by_kind;
    /// Original mutation counts reported by each coalesced event family.
    std::map<EventKind, std::uint64_t> source_event_counts_by_kind;
    /// Last known source sequence for each delivered event family; zero marks a partial batch.
    std::map<EventKind, std::uint64_t> last_sequences_by_kind;
};

/// Verifies instruction-byte telemetry stays exact as listing records are accepted and duplicate inserts are rejected.
TEST(AnalysisContextInstructionStorageTest, TracksRetainedInstructionByteCountIncrementally) {
    auto context = load_shared_fixture("function_body");
    const auto executable = std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                                         [](const pe::MemoryRegion& region) {
                                             return region.executable && region.size >= 4U;
                                         });
    ASSERT_NE(executable, context.image().memory_regions().end());

    sleigh_runtime::Instruction first;
    first.address = executable->start;
    first.length = 1U;
    first.bytes = {0x90U};
    ASSERT_TRUE(context.define_instruction(std::move(first)));

    sleigh_runtime::Instruction second;
    second.address = executable->start + 1U;
    second.length = 2U;
    second.bytes = {0x48U, 0x89U};
    ASSERT_TRUE(context.define_instruction(std::move(second)));

    sleigh_runtime::Instruction duplicate;
    duplicate.address = executable->start;
    duplicate.length = 1U;
    duplicate.bytes = {0x90U};
    EXPECT_FALSE(context.define_instruction(std::move(duplicate)));

    std::size_t retained_bytes{};
    for (const auto& [address, record] : context.instructions()) {
        static_cast<void>(address);
        retained_bytes += record.instruction.bytes.size();
    }
    EXPECT_EQ(context.instruction_byte_count(), retained_bytes);
    EXPECT_EQ(context.instruction_byte_count(), 3U);
}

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

/// Verifies reference identity indexes follow mutable flow kinds through apply, deduplication, and restoration.
TEST(AnalysisContextReferenceTest, ReindexesReferenceIdentityAcrossFlowOverride) {
    auto context = load_shared_fixture("function_body");
    constexpr Address source = 0x140001100ULL;
    constexpr Address target = 0x140001200ULL;
    const Reference jump{source, target, ReferenceKind::unconditional_jump, std::nullopt, std::nullopt,
                         FlowOverride::none, false};
    ASSERT_TRUE(context.add_reference(jump));

    ASSERT_TRUE(context.set_flow_override(source, FlowOverride::call_return, target));
    EXPECT_EQ(context.references().front().kind, ReferenceKind::unconditional_call);
    EXPECT_FALSE(context.add_reference(
        Reference{source, target, ReferenceKind::unconditional_call, std::nullopt, std::nullopt,
                  FlowOverride::none, false}));

    ASSERT_TRUE(context.set_flow_override(source, FlowOverride::none, target));
    EXPECT_EQ(context.references().front().kind, ReferenceKind::unconditional_jump);
    EXPECT_FALSE(context.add_reference(jump));
    EXPECT_EQ(context.references().size(), 1U);
}

/// Verifies provider references recorded before decoding are attached to both source and lazily built target indexes,
/// and that later inserts extend the target index without disturbing stable source relations.
TEST(AnalysisContextReferenceTest, AttachesPendingReferencesWhenSourceInstructionIsDefined) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    const Address source = executable->start + 0x600U;
    const Address target = source + 0x20U;
    const Address unrelated_source = source + 0x40U;
    const Address unrelated_target = source + 0x60U;
    const Reference source_jump{source, target, ReferenceKind::unconditional_jump, std::nullopt, std::nullopt,
                                FlowOverride::none, false};
    const Reference unrelated_jump{unrelated_source, unrelated_target, ReferenceKind::unconditional_jump,
                                   std::nullopt, std::nullopt, FlowOverride::none, false};
    ASSERT_TRUE(context.add_reference(source_jump));
    ASSERT_TRUE(context.add_reference(unrelated_jump));
    const auto* incoming = context.reference_indices_to(target);
    ASSERT_NE(incoming, nullptr);
    ASSERT_EQ(incoming->size(), 1U);
    EXPECT_EQ(incoming->front(), 0U);
    const auto* unrelated_incoming = context.reference_indices_to(unrelated_target);
    ASSERT_NE(unrelated_incoming, nullptr);
    ASSERT_EQ(unrelated_incoming->size(), 1U);
    EXPECT_EQ(unrelated_incoming->front(), 1U);
    ASSERT_TRUE(context.add_reference(Reference{source + 0x80U, target, ReferenceKind::unconditional_jump,
                                                std::nullopt, std::nullopt, FlowOverride::none, false}));
    incoming = context.reference_indices_to(target);
    ASSERT_NE(incoming, nullptr);
    ASSERT_EQ(incoming->size(), 2U);
    EXPECT_EQ(incoming->front(), 0U);
    EXPECT_EQ(incoming->back(), 2U);

    sleigh_runtime::Instruction instruction;
    instruction.address = source;
    instruction.length = 2U;
    instruction.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(instruction)));

    ASSERT_TRUE(context.set_flow_override(source, FlowOverride::call_return, target));
    EXPECT_EQ(context.references()[0].kind, ReferenceKind::unconditional_call);
    EXPECT_EQ(context.references()[1].kind, ReferenceKind::unconditional_jump);
    ASSERT_TRUE(context.set_flow_override(source, FlowOverride::none, target));
    EXPECT_EQ(context.references()[0].kind, ReferenceKind::unconditional_jump);
}

/// Verifies event coalescing keeps code discovery order and removes repeated reference-source addresses.
TEST(AnalysisContextEventDispatchTest, CoalescesLargeAddressFamiliesInFirstSeenOrder) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    std::vector<AnalysisMutation> observed_mutations;
    context.set_event_observer([&](const AnalysisContext&, const AnalysisMutation& event) {
        observed_mutations.push_back(event);
    });
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    const std::array<Address, 3> code_addresses{executable->start + 0x220U, executable->start + 0x200U,
                                                 executable->start + 0x210U};
    for (const Address address : code_addresses) {
        sleigh_runtime::Instruction instruction;
        instruction.address = address;
        instruction.length = 1U;
        instruction.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
        ASSERT_TRUE(context.define_instruction(std::move(instruction)));
    }
    ASSERT_TRUE(context.add_reference(
        Reference{code_addresses.front(), code_addresses[1], ReferenceKind::unconditional_jump, std::nullopt,
                  std::nullopt, FlowOverride::none, false}));
    ASSERT_TRUE(context.add_reference(
        Reference{code_addresses.front(), code_addresses[2], ReferenceKind::unconditional_jump, std::nullopt,
                  std::nullopt, FlowOverride::none, false}));
    ASSERT_EQ(observed_mutations.size(), 5U);
    const std::array<Address, 5> expected_mutation_addresses{code_addresses[0], code_addresses[1], code_addresses[2],
                                                              code_addresses[0], code_addresses[0]};
    for (std::size_t index = 0; index < expected_mutation_addresses.size(); ++index) {
        EXPECT_EQ(observed_mutations[index].address, expected_mutation_addresses[index]);
    }

    AutoAnalysisManager manager{context};
    auto capture = std::make_unique<EventAddressCaptureAnalyzer>();
    auto* captured = capture.get();
    manager.register_analyzer(std::move(capture));
    const auto result = manager.analyze();

    ASSERT_TRUE(result.completed);
    ASSERT_EQ(captured->addresses_by_kind[EventKind::code_added].size(), code_addresses.size());
    EXPECT_TRUE(std::equal(captured->addresses_by_kind[EventKind::code_added].begin(),
                           captured->addresses_by_kind[EventKind::code_added].end(), code_addresses.begin()));
    EXPECT_EQ(captured->addresses_by_kind[EventKind::reference_added],
              (std::vector<Address>{code_addresses.front()}));
    EXPECT_EQ(captured->source_event_counts_by_kind[EventKind::code_added], 3U);
    EXPECT_EQ(captured->source_event_counts_by_kind[EventKind::reference_added], 2U);
    EXPECT_EQ(captured->last_sequences_by_kind[EventKind::code_added], 3U);
    EXPECT_EQ(captured->last_sequences_by_kind[EventKind::reference_added], 5U);
}

/// Verifies a batched event is truncated at the original mutation boundary when the scheduler event budget is reached.
TEST(AnalysisContextEventDispatchTest, PreservesPartialEventBudgetWhenDispatchingBatches) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    const std::array<Address, 3> code_addresses{executable->start + 0x320U, executable->start + 0x300U,
                                                 executable->start + 0x310U};
    for (const Address address : code_addresses) {
        sleigh_runtime::Instruction instruction;
        instruction.address = address;
        instruction.length = 1U;
        instruction.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
        ASSERT_TRUE(context.define_instruction(std::move(instruction)));
    }
    ASSERT_TRUE(context.add_reference(
        Reference{code_addresses.front(), code_addresses[1], ReferenceKind::unconditional_jump, std::nullopt,
                  std::nullopt, FlowOverride::none, false}));
    ASSERT_TRUE(context.add_reference(
        Reference{code_addresses.front(), code_addresses[2], ReferenceKind::unconditional_jump, std::nullopt,
                  std::nullopt, FlowOverride::none, false}));
    context.options().maximum_events = 4U;

    AutoAnalysisManager manager{context};
    auto capture = std::make_unique<EventAddressCaptureAnalyzer>();
    auto* captured = capture.get();
    manager.register_analyzer(std::move(capture));
    const std::array<Address, 1> seeds{executable->start};
    const auto result = manager.analyze(seeds);

    EXPECT_FALSE(result.completed);
    ASSERT_EQ(result.errors.size(), 1U);
    EXPECT_EQ(result.errors.front(), "AutoAnalysisManager: maximum event count exceeded");
    ASSERT_EQ(captured->addresses_by_kind[EventKind::code_added].size(), code_addresses.size());
    EXPECT_EQ(captured->addresses_by_kind[EventKind::reference_added],
              (std::vector<Address>{code_addresses.front()}));
    EXPECT_EQ(captured->source_event_counts_by_kind[EventKind::code_added], 3U);
    EXPECT_EQ(captured->source_event_counts_by_kind[EventKind::reference_added], 1U);
    EXPECT_EQ(captured->last_sequences_by_kind[EventKind::code_added], 3U);
    EXPECT_EQ(captured->last_sequences_by_kind[EventKind::reference_added], 0U);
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

/// Verifies the iterator-based fall-through fast path keeps exact lookup semantics when decoded instructions have gaps.
TEST(AnalyzerPipelineTest, DoesNotFollowFallthroughAcrossUndecodedGaps) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    const Address entry = executable->start;
    const Address after_gap = entry + 2U;

    // The next map node is not the architectural fall-through address. The fast path must reject it just as an exact
    // key lookup did, otherwise sparse decoded regions would become fabricated straight-line function bodies.
    sleigh_runtime::Instruction first;
    first.address = entry;
    first.length = 1U;
    first.bytes = {0x90U};
    first.flow = {sleigh_runtime::FlowKind::none, std::nullopt, true, false};
    sleigh_runtime::Instruction later;
    later.address = after_gap;
    later.length = 1U;
    later.bytes = {0xc3U};
    later.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(first)));
    ASSERT_TRUE(context.define_instruction(std::move(later)));
    ASSERT_TRUE(context.create_function(entry));

    const auto& function = context.functions().at(entry);
    EXPECT_TRUE(function.instruction_starts.contains(entry));
    EXPECT_FALSE(function.instruction_starts.contains(after_gap));
}

/// Verifies an overlapping map neighbor cannot hide a separately decoded architectural fall-through instruction.
TEST(AnalyzerPipelineTest, FollowsExactFallthroughPastOverlappingInstructionStarts) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    const Address entry = executable->start;
    const Address overlapping_start = entry + 1U;
    const Address exact_fallthrough = entry + 2U;

    // A permissive direct insertion may place an alternate one-byte decode inside the first code unit. The ordered
    // instruction map then puts that alternate before the architectural next address even though the exact target is
    // present, so body discovery must fall back to a keyed lookup instead of ending the flow walk.
    sleigh_runtime::Instruction first;
    first.address = entry;
    first.length = 2U;
    first.bytes = {0x48U, 0x89U};
    first.flow = {sleigh_runtime::FlowKind::none, std::nullopt, true, false};
    sleigh_runtime::Instruction overlapping;
    overlapping.address = overlapping_start;
    overlapping.length = 1U;
    overlapping.bytes = {0x90U};
    overlapping.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    sleigh_runtime::Instruction target;
    target.address = exact_fallthrough;
    target.length = 1U;
    target.bytes = {0xc3U};
    target.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(first)));
    ASSERT_TRUE(context.define_instruction(std::move(overlapping)));
    ASSERT_TRUE(context.define_instruction(std::move(target)));
    ASSERT_TRUE(context.create_function(entry));

    const auto& function = context.functions().at(entry);
    EXPECT_TRUE(function.instruction_starts.contains(entry));
    EXPECT_FALSE(function.instruction_starts.contains(overlapping_start));
    EXPECT_TRUE(function.instruction_starts.contains(exact_fallthrough));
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
    ASSERT_NE(context.function_containing(shared), nullptr);
    EXPECT_EQ(context.function_containing(shared)->entry, first);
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
    const Address shared = first + 2;

    sleigh_runtime::Instruction first_instruction;
    first_instruction.address = first;
    first_instruction.length = 2;
    first_instruction.bytes = {0x90U, 0x90U};
    first_instruction.flow = {sleigh_runtime::FlowKind::none, std::nullopt, true, false};
    sleigh_runtime::Instruction shared_instruction;
    shared_instruction.address = shared;
    shared_instruction.length = 3;
    shared_instruction.bytes = {0xc3U, 0x90U, 0x90U};
    shared_instruction.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(first_instruction)));
    ASSERT_TRUE(context.define_instruction(std::move(shared_instruction)));
    ASSERT_TRUE(context.create_function(first));
    ASSERT_TRUE(context.functions().at(first).body.contains(shared));
    EXPECT_TRUE(context.functions().at(first).body.contains(shared + 2U));
    ASSERT_TRUE(context.create_function(shared));
    EXPECT_FALSE(context.functions().at(first).body.contains(shared));
    EXPECT_FALSE(context.functions().at(first).body.contains(shared + 2U));
    EXPECT_TRUE(context.functions().at(shared).body.contains(shared));
    EXPECT_TRUE(context.functions().at(shared).body.contains(shared + 2U));
    ASSERT_NE(context.function_containing(shared), nullptr);
    EXPECT_EQ(context.function_containing(shared)->entry, shared);
    // The runtime migration adapter needs the first complete proposal even though the selected map carved its tail.
    const auto& proposals = context.function_candidate_proposals();
    ASSERT_EQ(proposals.size(), 2U);
    EXPECT_EQ(proposals.front().entry, first);
    EXPECT_TRUE(
        std::ranges::any_of(proposals.front().body_ranges, [&](const auto& range) { return range.contains(shared); }));
    EXPECT_EQ(proposals.front().instruction_evidence.size(), proposals.front().instruction_starts.size());
    EXPECT_EQ(proposals.front().instruction_evidence.back().bytes,
              (std::vector<std::uint8_t>{0xc3U, 0x90U, 0x90U}));
    EXPECT_FALSE(std::ranges::any_of(context.functions().at(first).body_ranges,
                                     [&](const auto& range) { return range.contains(shared); }));
}

/// Verifies overlap planning leaves an owner unchanged when its shared interior lies beyond the carve window.
TEST(AnalyzerPipelineTest, KeepsUnchangedOwnerForInteriorSharedReachability) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());

    const Address candidate_entry = executable->start;
    const Address owner_entry = candidate_entry + 2U;
    const Address shared = candidate_entry + 0x20U;
    // Conditional branches avoid the direct-jump thunk shortcut and make both owners traverse the shared interior.
    const auto define_conditional_branch = [&](Address entry) {
        sleigh_runtime::Instruction branch;
        branch.address = entry;
        branch.length = 1U;
        branch.flow =
            {sleigh_runtime::FlowKind::conditional_branch, sleigh_runtime::Varnode{"ram", shared, 8U}, true, false};
        return context.define_instruction(std::move(branch));
    };
    const auto define_return = [&](Address address) {
        sleigh_runtime::Instruction instruction;
        instruction.address = address;
        instruction.length = 1U;
        instruction.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
        return context.define_instruction(std::move(instruction));
    };
    ASSERT_TRUE(define_conditional_branch(owner_entry));
    ASSERT_TRUE(define_return(owner_entry + 1U));
    ASSERT_TRUE(define_return(shared));
    ASSERT_TRUE(define_conditional_branch(candidate_entry));
    ASSERT_TRUE(define_return(candidate_entry + 1U));
    ASSERT_TRUE(context.create_function(owner_entry));
    const auto owner_body_before = context.functions().at(owner_entry).body_ranges;
    ASSERT_EQ(owner_body_before,
              (std::vector<AddressRange>{{owner_entry, owner_entry + 1U}, {shared, shared}}));

    // The new candidate reaches the owner's interior from a separate entry. Its carve window excludes that interior,
    // so the owner keeps its exact body while the candidate retains its entry and fall-through instruction.
    ASSERT_TRUE(context.create_function(candidate_entry));
    EXPECT_EQ(context.functions().at(owner_entry).body_ranges, owner_body_before);
    EXPECT_EQ(context.functions().at(candidate_entry).body_ranges,
              (std::vector<AddressRange>{{candidate_entry, candidate_entry + 1U}}));
    ASSERT_NE(context.function_containing(shared), nullptr);
    EXPECT_EQ(context.function_containing(shared)->entry, owner_entry);
}

/// Verifies candidate carving can skip a large-body scan when an owner overlaps only inside the preserved interval.
TEST(AnalyzerPipelineTest, SkipsCandidateCarveForOwnerOverlapInsidePreservedInterval) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());

    const Address candidate_entry = executable->start;
    const Address owner_entry = candidate_entry + 2U;
    const Address outside_target = candidate_entry + 0x20U;
    // Build branch records that share the same decoded target but retain distinct function entry points.
    const auto define_conditional_branch = [&](Address entry, Address target) {
        sleigh_runtime::Instruction branch;
        branch.address = entry;
        branch.length = 1U;
        branch.flow = {sleigh_runtime::FlowKind::conditional_branch,
                       sleigh_runtime::Varnode{"ram", target, 8U}, true, false};
        return context.define_instruction(std::move(branch));
    };
    // Return records terminate each synthetic path so no unrelated bytes enter either body.
    const auto define_return = [&](Address address) {
        sleigh_runtime::Instruction instruction;
        instruction.address = address;
        instruction.length = 1U;
        instruction.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
        return context.define_instruction(std::move(instruction));
    };

    // The owner reaches only the candidate's second byte, while the candidate has a separate range beyond the keep
    // interval. That shape forces the owner-specific no-op check rather than the whole-candidate fast path.
    ASSERT_TRUE(define_conditional_branch(owner_entry, candidate_entry + 1U));
    ASSERT_TRUE(define_return(owner_entry + 1U));
    ASSERT_TRUE(define_conditional_branch(candidate_entry, outside_target));
    ASSERT_TRUE(define_return(candidate_entry + 1U));
    ASSERT_TRUE(define_return(outside_target));
    ASSERT_TRUE(context.create_function(owner_entry));
    ASSERT_EQ(context.functions().at(owner_entry).body_ranges,
              (std::vector<AddressRange>{{candidate_entry + 1U, owner_entry + 1U}}));

    // Carving removes the shared byte from the old owner but leaves every candidate range untouched.
    ASSERT_TRUE(context.create_function(candidate_entry));
    EXPECT_EQ(context.functions().at(owner_entry).body_ranges,
              (std::vector<AddressRange>{{owner_entry, owner_entry + 1U}}));
    EXPECT_EQ(context.functions().at(candidate_entry).body_ranges,
              (std::vector<AddressRange>{{candidate_entry, candidate_entry + 1U},
                                         {outside_target, outside_target}}));
}

/// Verifies page-local overlap queries clip a large multi-page body without losing the exact carve boundary.
TEST(AnalyzerPipelineTest, FindsLargeOverlapsAcrossPageBoundaries) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    constexpr std::size_t instruction_count = 4500U;
    constexpr Address first = 0x500000000ULL;
    const Address second = first + 4095U;
    const Address last = first + instruction_count - 1U;
    ASSERT_LT(second, last);

    // Synthetic decoded records outside the fixture image isolate page-index semantics from its short executable
    // sections while preserving the same ordered instruction and fall-through contract used by the body walker.
    for (std::size_t index = 0U; index < instruction_count; ++index) {
        sleigh_runtime::Instruction instruction;
        instruction.address = first + index;
        instruction.length = 1U;
        instruction.bytes = {0x90U};
        instruction.flow = {sleigh_runtime::FlowKind::none, std::nullopt, index + 1U < instruction_count,
                            index + 1U == instruction_count};
        ASSERT_TRUE(context.define_instruction(std::move(instruction))) << index;
    }

    ASSERT_TRUE(context.create_function(first));
    ASSERT_EQ(context.functions().at(first).body_ranges, (std::vector<AddressRange>{{first, last}}));
    ASSERT_TRUE(context.create_function(second));

    EXPECT_EQ(context.functions().at(first).body_ranges, (std::vector<AddressRange>{{first, second - 1U}}));
    EXPECT_EQ(context.functions().at(second).body_ranges, (std::vector<AddressRange>{{second, last}}));
    ASSERT_NE(context.function_containing(second - 1U), nullptr);
    EXPECT_EQ(context.function_containing(second - 1U)->entry, first);
    ASSERT_NE(context.function_containing(second), nullptr);
    EXPECT_EQ(context.function_containing(second)->entry, second);
}

/// Verifies broad multi-owner carving edits only indexed ranges while preserving all unclaimed candidate instructions.
TEST(AnalyzerPipelineTest, CarvesBroadCandidateThroughMutableRangeIndex) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    const Address candidate_entry = executable->start;
    const auto leaf_region =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) {
                         return !region.executable && !region.headers && region.size >= 159U;
                     });
    ASSERT_NE(leaf_region, context.image().memory_regions().end());
    context.options().respect_execute_flag = false;
    constexpr std::size_t branch_count = 80U;
    constexpr std::size_t owner_count = 64U;
    const Address owner_entry_base = candidate_entry + branch_count;
    const Address leaf_base = leaf_region->start;
    // Keep terminal leaves disjoint so the test exercises many independent interval removals.
    const auto leaf_address = [leaf_base](std::size_t index) {
        return leaf_base + static_cast<Address>(index) * 2U;
    };

    // A contiguous branch ladder reaches a separate mapped terminal range for each owner, producing a disjoint body.
    for (std::size_t index = 0U; index < branch_count; ++index) {
        sleigh_runtime::Instruction branch;
        branch.address = candidate_entry + static_cast<Address>(index);
        branch.length = 1U;
        branch.flow = {sleigh_runtime::FlowKind::conditional_branch,
                       sleigh_runtime::Varnode{"ram", leaf_address(index), 8U}, true, false};
        ASSERT_TRUE(context.define_instruction(std::move(branch))) << index;

        sleigh_runtime::Instruction leaf;
        leaf.address = leaf_address(index);
        leaf.length = 1U;
        leaf.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
        ASSERT_TRUE(context.define_instruction(std::move(leaf))) << index;
    }

    // Each existing owner claims one non-executable mapped leaf from a separate entry after the ladder. Disabling the
    // execute-only guard is limited to this synthetic test so the native flow contract can cover mapped data regions.
    for (std::size_t index = 0U; index < owner_count; ++index) {
        const Address owner_entry = owner_entry_base + static_cast<Address>(index);
        sleigh_runtime::Instruction branch;
        branch.address = owner_entry;
        branch.length = 1U;
        branch.flow = {sleigh_runtime::FlowKind::conditional_branch,
                       sleigh_runtime::Varnode{"ram", leaf_address(index), 8U}, false, false};
        ASSERT_TRUE(context.define_instruction(std::move(branch))) << index;
        ASSERT_TRUE(context.create_function(owner_entry)) << index;
        ASSERT_EQ(context.functions().at(owner_entry).body_ranges,
                  (std::vector<AddressRange>{{owner_entry, owner_entry},
                                             {leaf_address(index), leaf_address(index)}}))
            << index;
    }

    // The map path is selected for 65 candidate ranges and 64 page-index overlaps; the interval removals must match
    // the ordered vector semantics exactly at both sides of the carved leaf set.
    ASSERT_TRUE(context.create_function(candidate_entry));
    std::vector<AddressRange> expected{{candidate_entry, candidate_entry + branch_count - 1U}};
    for (std::size_t index = owner_count; index < branch_count; ++index) {
        expected.push_back(AddressRange{leaf_address(index), leaf_address(index)});
    }
    EXPECT_EQ(context.functions().at(candidate_entry).body_ranges, expected);
    for (std::size_t index = 0U; index < owner_count; ++index) {
        ASSERT_NE(context.function_containing(leaf_address(index)), nullptr);
        EXPECT_EQ(context.function_containing(leaf_address(index))->entry,
                  owner_entry_base + static_cast<Address>(index));
    }
}

/// Verifies range-only benchmark storage preserves exact ownership and overlap carving without allocating byte sets.
TEST(AnalysisContextFunctionStorageTest, KeepsExactRangeMembershipWithoutExpandedBodyBytes) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    context.set_materialize_function_body_bytes(false);
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    const Address first = executable->start;
    const Address second = first + 2U;

    sleigh_runtime::Instruction first_instruction;
    first_instruction.address = first;
    first_instruction.length = 2U;
    first_instruction.bytes = {0x90U, 0x90U};
    first_instruction.flow = {sleigh_runtime::FlowKind::none, std::nullopt, true, false};
    sleigh_runtime::Instruction second_instruction;
    second_instruction.address = second;
    second_instruction.length = 3U;
    second_instruction.bytes = {0xc3U, 0x90U, 0x90U};
    second_instruction.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(first_instruction)));
    ASSERT_TRUE(context.define_instruction(std::move(second_instruction)));

    ASSERT_TRUE(context.create_function(first));
    ASSERT_TRUE(context.functions().at(first).body.empty());
    EXPECT_EQ(context.functions().at(first).body_ranges, (std::vector<AddressRange>{{first, second + 2U}}));
    EXPECT_EQ(context.functions().at(first).instruction_starts, (std::set<Address>{first, second}));
    ASSERT_NE(context.function_containing(second), nullptr);
    EXPECT_EQ(context.function_containing(second)->entry, first);

    // The compact body index must still discover overlap so a later exact entry carves the earlier function identically.
    ASSERT_TRUE(context.create_function(second));
    EXPECT_TRUE(context.functions().at(first).body.empty());
    EXPECT_TRUE(context.functions().at(second).body.empty());
    EXPECT_EQ(context.functions().at(first).body_ranges, (std::vector<AddressRange>{{first, first + 1U}}));
    EXPECT_EQ(context.functions().at(second).body_ranges, (std::vector<AddressRange>{{second, second + 2U}}));
    ASSERT_NE(context.function_containing(second), nullptr);
    EXPECT_EQ(context.function_containing(second)->entry, second);
}

/// Verifies removing a function also removes its exact-entry traversal barrier so a later body can flow through it.
TEST(AnalysisContextFunctionCreationTest, RemovesFunctionEntryFromBodyTraversalIndex) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    const Address first = executable->start;
    const Address second = first + 1U;

    // The first decoded instruction flows directly into the second; deleting the second function should restore that
    // exact path to the next function-body traversal rather than leaving a stale membership-index boundary.
    sleigh_runtime::Instruction first_instruction;
    first_instruction.address = first;
    first_instruction.length = 1U;
    first_instruction.bytes = {0x90U};
    first_instruction.flow = {sleigh_runtime::FlowKind::none, std::nullopt, true, false};
    sleigh_runtime::Instruction second_instruction;
    second_instruction.address = second;
    second_instruction.length = 1U;
    second_instruction.bytes = {0xc3U};
    second_instruction.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(first_instruction)));
    ASSERT_TRUE(context.define_instruction(std::move(second_instruction)));

    ASSERT_TRUE(context.create_function(second));
    ASSERT_TRUE(context.remove_function(second));
    ASSERT_TRUE(context.create_function(first));

    const auto* function = context.function_at(first);
    ASSERT_NE(function, nullptr);
    EXPECT_TRUE(function->instruction_starts.contains(first));
    EXPECT_TRUE(function->instruction_starts.contains(second));
    EXPECT_EQ(function->body_ranges, (std::vector<AddressRange>{{first, second}}));
}

/// Verifies exact range intersection leaves an unrelated function untouched when it lies in a gap between body ranges.
TEST(AnalyzerPipelineTest, PreservesFunctionInsideGapBetweenDiscoveredBodyRanges) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    const Address entry = executable->start;
    const Address fallthrough = entry + 1U;
    const Address unrelated = entry + 5U;
    const Address branch_target = entry + 10U;

    // The pre-existing function occupies an address between two disjoint regions reached by the candidate flow.
    sleigh_runtime::Instruction unrelated_instruction;
    unrelated_instruction.address = unrelated;
    unrelated_instruction.length = 1U;
    unrelated_instruction.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    sleigh_runtime::Instruction branch;
    branch.address = entry;
    branch.length = 1U;
    branch.flow = {sleigh_runtime::FlowKind::conditional_branch,
                   sleigh_runtime::Varnode{"ram", branch_target, 8U}, true, false};
    sleigh_runtime::Instruction fallthrough_instruction;
    fallthrough_instruction.address = fallthrough;
    fallthrough_instruction.length = 1U;
    fallthrough_instruction.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    sleigh_runtime::Instruction target_instruction;
    target_instruction.address = branch_target;
    target_instruction.length = 1U;
    target_instruction.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(unrelated_instruction)));
    ASSERT_TRUE(context.define_instruction(std::move(branch)));
    ASSERT_TRUE(context.define_instruction(std::move(fallthrough_instruction)));
    ASSERT_TRUE(context.define_instruction(std::move(target_instruction)));
    ASSERT_TRUE(context.create_function(unrelated));

    ASSERT_TRUE(context.create_function(entry));
    ASSERT_EQ(context.functions().size(), 2U);
    EXPECT_TRUE(context.functions().at(unrelated).body.contains(unrelated));
    EXPECT_FALSE(context.functions().at(entry).body.contains(unrelated));
    ASSERT_NE(context.function_containing(unrelated), nullptr);
    EXPECT_EQ(context.function_containing(unrelated)->entry, unrelated);
    // The later disjoint range belongs to the earlier map entry even though the gap owner is the nearest entry.
    ASSERT_NE(context.function_containing(branch_target), nullptr);
    EXPECT_EQ(context.function_containing(branch_target)->entry, entry);
    EXPECT_EQ(context.functions().at(entry).body_ranges.size(), 2U);
}

/// Verifies the coarse body-page index tracks new and carved functions before the next overlap decision.
TEST(AnalyzerPipelineTest, ReindexesFunctionBodiesAfterSequentialOverlapCarving) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    const Address first = executable->start;
    const Address second = first + 1U;
    const Address third = first + 2U;

    // A straight-line body lets each later entry carve the prior owner while remaining on one index page.
    sleigh_runtime::Instruction first_instruction;
    first_instruction.address = first;
    first_instruction.length = 1U;
    first_instruction.flow = {sleigh_runtime::FlowKind::none, std::nullopt, true, false};
    sleigh_runtime::Instruction second_instruction;
    second_instruction.address = second;
    second_instruction.length = 1U;
    second_instruction.flow = {sleigh_runtime::FlowKind::none, std::nullopt, true, false};
    sleigh_runtime::Instruction third_instruction;
    third_instruction.address = third;
    third_instruction.length = 1U;
    third_instruction.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(first_instruction)));
    ASSERT_TRUE(context.define_instruction(std::move(second_instruction)));
    ASSERT_TRUE(context.define_instruction(std::move(third_instruction)));

    ASSERT_TRUE(context.create_function(first));
    ASSERT_TRUE(context.create_function(second));
    ASSERT_TRUE(context.create_function(third));

    EXPECT_TRUE(context.functions().at(first).body.contains(first));
    EXPECT_FALSE(context.functions().at(first).body.contains(second));
    EXPECT_FALSE(context.functions().at(first).body.contains(third));
    EXPECT_TRUE(context.functions().at(second).body.contains(second));
    EXPECT_FALSE(context.functions().at(second).body.contains(third));
    EXPECT_TRUE(context.functions().at(third).body.contains(third));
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

/// Verifies distinct producers remain separate evidence while an exact repeated proposal is suppressed by the entry index.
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
    // Repeating the same producer, name, body, decoder, and bytes must match the indexed proposal identity.
    EXPECT_FALSE(context.create_function(entry, "second_name", "producer-b"));
    EXPECT_EQ(context.function_candidate_proposals().size(), 2U);
    ASSERT_EQ(context.functions().size(), 1U);
    EXPECT_EQ(context.functions().at(entry).name, "first_name");
}

/// Verifies transient benchmark mode counts distinct candidate identities without retaining large body evidence.
TEST(AnalysisContextFunctionStorageTest, CountsCandidateProposalsWithoutRetainingTheirBodies) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    context.set_retain_function_candidate_proposals(false);
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    const Address entry = executable->start;

    // Complete byte evidence is available, so both names should contribute to the metric while only a compact digest
    // remains in memory; repeating the second identity must not increment the distinct-proposal count again.
    sleigh_runtime::Instruction instruction;
    instruction.address = entry;
    instruction.length = 1U;
    instruction.bytes = {0xc3U};
    instruction.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(instruction)));
    ASSERT_TRUE(context.create_function(entry, "first", "producer-a"));
    EXPECT_FALSE(context.create_function(entry, "second", "producer-b"));
    EXPECT_FALSE(context.create_function(entry, "second", "producer-b"));

    EXPECT_TRUE(context.function_candidate_proposals().empty());
    EXPECT_EQ(context.function_candidate_proposal_count(), 2U);
    ASSERT_NE(context.function_at(entry), nullptr);
    EXPECT_EQ(context.function_at(entry)->name, "first");
    EXPECT_EQ(context.function_at(entry)->body_ranges, (std::vector<AddressRange>{{entry, entry}}));
}

/// Verifies the exact-entry pointer index stays valid across ordered-map insertion and is cleared on function removal.
TEST(AnalysisContextFunctionStorageTest, ExactEntryIndexTracksStableFunctionNodes) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());

    const Address stable_entry = executable->start;
    sleigh_runtime::Instruction stable_instruction;
    stable_instruction.address = stable_entry;
    stable_instruction.length = 1U;
    stable_instruction.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(stable_instruction)));
    ASSERT_TRUE(context.create_function(stable_entry));
    const Function* const stable_function = context.function_at(stable_entry);
    ASSERT_NE(stable_function, nullptr);
    AnalysisContext moved_context{std::move(context)};
    EXPECT_EQ(moved_context.function_at(stable_entry), stable_function);

    // A terminal instruction keeps the inserted body to one byte, isolating map-node lifetime from flow traversal.
    const Address inserted_entry = stable_entry + 0x10U;
    ASSERT_TRUE(moved_context.image().find_memory_region(inserted_entry).has_value());
    sleigh_runtime::Instruction inserted_instruction;
    inserted_instruction.address = inserted_entry;
    inserted_instruction.length = 1U;
    inserted_instruction.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(moved_context.define_instruction(std::move(inserted_instruction)));
    ASSERT_TRUE(moved_context.create_function(inserted_entry));
    EXPECT_EQ(moved_context.function_at(stable_entry), stable_function);
    ASSERT_NE(moved_context.function_at(inserted_entry), nullptr);

    ASSERT_TRUE(moved_context.remove_function(inserted_entry));
    EXPECT_EQ(moved_context.function_at(inserted_entry), nullptr);
    EXPECT_EQ(moved_context.function_at(stable_entry), stable_function);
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

/// Verifies the hash index rejects only complete duplicate identities and retains facts in their original order.
TEST(AnalysisContextConstantFactTest, HashIndexPreservesExactDuplicateSemantics) {
    auto context = load_shared_fixture("function_body");
    const ConstantFact original{0x1010U, sleigh_runtime::Varnode{"register", 0x20U, 4U}, 0x1234U, true,
                                0x1000U};

    EXPECT_TRUE(context.add_constant_fact(original));
    EXPECT_FALSE(context.add_constant_fact(original));

    ConstantFact changed_instruction = original;
    changed_instruction.instruction += 1U;
    EXPECT_TRUE(context.add_constant_fact(changed_instruction));

    ConstantFact changed_space = original;
    changed_space.location.space = std::string{"unique"};
    EXPECT_TRUE(context.add_constant_fact(changed_space));

    ConstantFact changed_offset = original;
    changed_offset.location.offset += 1U;
    EXPECT_TRUE(context.add_constant_fact(changed_offset));

    ConstantFact changed_size = original;
    changed_size.location.size += 1U;
    EXPECT_TRUE(context.add_constant_fact(changed_size));

    ConstantFact changed_value = original;
    changed_value.value += 1U;
    EXPECT_TRUE(context.add_constant_fact(changed_value));

    ConstantFact changed_path_precision = original;
    changed_path_precision.path_stable = false;
    EXPECT_TRUE(context.add_constant_fact(changed_path_precision));

    ConstantFact changed_function = original;
    changed_function.function_entry += 1U;
    EXPECT_TRUE(context.add_constant_fact(changed_function));

    EXPECT_FALSE(context.add_constant_fact(original));
    ASSERT_EQ(context.constant_facts().size(), 8U);
    EXPECT_EQ(context.constant_facts().front().instruction, original.instruction);
    EXPECT_EQ(context.constant_facts().back().function_entry, changed_function.function_entry);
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

/// Verifies data overlap checks inspect only neighboring ordered code units in a normal non-overlapping listing.
TEST(AnalysisContextDataOverlapTest, UsesOrderedCodeUnitNeighborsForDataRanges) {
    auto context = load_shared_fixture("function_body");
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable && region.size >= 16U; });
    ASSERT_NE(executable, context.image().memory_regions().end());

    sleigh_runtime::Instruction first;
    first.address = executable->start;
    first.length = 5U;
    first.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(first)));

    sleigh_runtime::Instruction next;
    next.address = executable->start + 10U;
    next.length = 1U;
    next.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(next)));

    // The public guard and data admission must agree at the inclusive end byte and across the following gap.
    EXPECT_TRUE(context.instruction_range_overlaps(executable->start + 4U, executable->start + 4U));
    EXPECT_FALSE(context.instruction_range_overlaps(executable->start + 5U, executable->start + 6U));
    EXPECT_FALSE(context.add_data(DataObject{executable->start + 4U, 1U, "overlapping byte"}));
    EXPECT_TRUE(context.add_data(DataObject{executable->start + 5U, 2U, "non-code bytes"}));
    EXPECT_TRUE(context.data().contains(executable->start + 5U));
}

/// Verifies overlapping code units use exact page-index checks and later direct insertions remain visible.
TEST(AnalysisContextDataOverlapTest, IndexesDirectInstructionOverlapsForDataChecks) {
    auto context = load_shared_fixture("function_body");
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable && region.size >= 32U; });
    ASSERT_NE(executable, context.image().memory_regions().end());

    sleigh_runtime::Instruction long_instruction;
    long_instruction.address = executable->start;
    long_instruction.length = 16U;
    long_instruction.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(long_instruction)));

    sleigh_runtime::Instruction overlapping_instruction;
    overlapping_instruction.address = executable->start + 4U;
    overlapping_instruction.length = 1U;
    overlapping_instruction.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(overlapping_instruction)));

    // The nearest preceding instruction ends before this byte, but the older long unit still covers it; this query
    // forces the lazy index to preserve the exact intersection behavior without walking the whole listing.
    EXPECT_TRUE(context.instruction_range_overlaps(executable->start + 8U, executable->start + 8U));
    EXPECT_EQ(context.instruction_overlap_query_count(), 1U);
    EXPECT_FALSE(context.add_data(DataObject{executable->start + 8U, 1U, "inside older code unit"}));
    EXPECT_TRUE(context.data().empty());
    EXPECT_EQ(context.instruction_overlap_query_count(), 2U);
    EXPECT_GT(context.instruction_overlap_index_page_count(), 0U);
    EXPECT_GE(context.instruction_overlap_indexed_interval_count(), 2U);

    // Direct insertions are permitted after index construction, so the page bucket must receive the new interval.
    sleigh_runtime::Instruction inserted_after_index;
    inserted_after_index.address = executable->start + 20U;
    inserted_after_index.length = 4U;
    inserted_after_index.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(inserted_after_index)));
    EXPECT_FALSE(context.add_data(DataObject{executable->start + 22U, 1U, "inside later code unit"}));
    EXPECT_EQ(context.instruction_overlap_query_count(), 3U);
}

} // namespace
} // namespace recode::analyzer::tests
