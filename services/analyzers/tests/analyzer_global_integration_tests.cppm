module;

#include <gtest/gtest.h>

export module analyzer_global_integration_tests;

import analyzer_test_support;
import analyzer_non_returning_functions_discovered;
import analyzer_non_returning_functions_known;
import analyzer_cancellation_token;
import analyzer_pdb_universal;
import std;

namespace recode::analyzer::tests {
namespace {

/// Loads the one integration PE from the aggregate analyzer fixture directory.
[[nodiscard]] AnalysisContext load_integration_fixture() {
    const auto path = std::filesystem::path(ANALYZER_FIXTURE_DIR) / "tests" / "data" /
                      "test_analyzers_integration_core.exe";
    auto image = pe::PeLoader::load_file(path);
    if (!image)
        throw std::runtime_error(image.error().message);
    return AnalysisContext(std::move(*image), "x86-64.sla");
}

/// Enables every native analyzer option while retaining explicit no-input
/// behavior for optional archives, pattern files, and PDB providers.
void configure_complete_pipeline(AnalysisContext& context) {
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
    options.undefined_function_coverage = true;
    options.non_returning_functions = true;
    options.known_non_returning_functions = true;
    options.discovered_non_returning_functions = true;
    options.pdb_msdia = false;
    options.pdb_universal = false;
    options.reference = true;
    options.scalar_operand_references = true;
    options.shared_return_calls = true;
    options.stack = true;
    options.subroutine_references = true;
    options.create_thunks_early = true;
    options.variadic_function_signature_override = true;
    options.windows_pe_x86_propagate_external_parameters = true;
    options.windows_resource_reference = true;
    options.x86_constant_reference = true;
    options.address_table_alignment = 8U;
    options.address_table_minimum_entries = 4U;
    options.address_table_auto_label = true;
    options.create_stack_parameters = true;
    options.aggressive_minimum_functions = 20U;
    options.ascii_minimum_length = 5U;
    options.ascii_require_null_termination = true;
    options.ascii_end_alignment = 4U;
    // Ghidra 12.3's first Auto pass selects 0xCC for this fixture, but a second Auto callback excludes its now-defined
    // AlignmentDataType samples and selects the remaining 0x90 observations. Pin the observed first-pass value here so
    // this test checks pipeline idempotence under unchanged explicit options; a focused CFB test checks Auto reselection.
    options.filler_auto_detect = false;
    options.filler_byte = 0xCCU;
    options.filler_minimum_length = 1U;
    options.maximum_disassembly_instructions = 200000U;
    options.maximum_events = 300000U;

    const auto root = std::filesystem::path(ANALYZER_FIXTURE_DIR);
    options.no_return_names_file =
        root / ".." / ".." / ".." / "Ghidra" / "Features" / "Base" / "data" / "PEFunctionsThatDoNotReturn";
    // PDB providers remain registered and are covered by their focused tests,
    // but this aggregate image deliberately has no PDB input. Keeping debug
    // symbols out of the shared run lets ASCII/data/address-table analyzers
    // consume the same raw initialized storage instead of PDB-defined objects.
    options.pdb_path.clear();
    options.pdb_universal = false;
    options.pdb_msdia = false;
}

/// Loads the PDB-backed executable used by the complete function-report integration test.
/// @return A fresh AMD64 analysis context for the checked-in analyzer integration image.
[[nodiscard]] AnalysisContext load_report_fixture() {
    const auto path = std::filesystem::path(ANALYZER_FIXTURE_DIR) / "tests" / "data" /
                      "test_analyzers_integration.exe";
    auto image = pe::PeLoader::load_file(path);
    if (!image) {
        throw std::runtime_error(image.error().message);
    }
    return AnalysisContext(std::move(*image), "x86-64.sla");
}

/// Returns the native spelling used in stable reference fingerprints.
[[nodiscard]] std::string reference_kind_name(ReferenceKind kind) {
    switch (kind) {
        case ReferenceKind::fallthrough:
            return "fallthrough";
        case ReferenceKind::conditional_jump:
            return "conditional_jump";
        case ReferenceKind::unconditional_jump:
            return "unconditional_jump";
        case ReferenceKind::conditional_call:
            return "conditional_call";
        case ReferenceKind::unconditional_call:
            return "unconditional_call";
        case ReferenceKind::computed_jump:
            return "computed_jump";
        case ReferenceKind::computed_call:
            return "computed_call";
        case ReferenceKind::data:
            return "data";
        case ReferenceKind::scalar:
            return "scalar";
        case ReferenceKind::stack:
            return "stack";
        case ReferenceKind::external:
            return "external";
        case ReferenceKind::parameter:
            return "parameter";
    }
    return "unknown";
}

/// Captures all mutable artifact identities needed to prove repeat stability.
struct AnalysisFingerprint {
    std::vector<std::string> functions;
    std::vector<std::string> data;
    std::vector<std::string> references;
    std::vector<std::string> strings;
    std::vector<std::string> symbols;
    std::vector<std::string> bookmarks;
    std::vector<std::string> tables;
    std::vector<std::string> media;
    std::vector<std::string> constants;

    /// Supports exact comparison of deterministic aggregate analysis state.
    friend bool operator==(const AnalysisFingerprint&, const AnalysisFingerprint&) = default;
};

/// Renders one complete final-state fingerprint without depending on the oracle report.
[[nodiscard]] AnalysisFingerprint fingerprint(const AnalysisContext& context) {
    AnalysisFingerprint result;
    for (const auto& [entry, function] : context.functions()) {
        std::ostringstream row;
        row << std::hex << entry << ':' << function.name << ':' << function.body.size() << ':'
            << function.instruction_starts.size() << ':' << function.stack_variables.size() << ':' << function.no_return
            << ':' << function.parameter_id_complete << ':' << function.switch_recovered << ':'
            << function.calling_convention << ':' << function.return_type;
        for (const auto& range : function.body_ranges)
            row << ':' << range.start << '-' << range.end;
        result.functions.push_back(row.str());
    }
    for (const auto& [address, data] : context.data()) {
        std::ostringstream row;
        row << std::hex << address << ':' << data.size << ':' << data.type << ':' << data.value;
        result.data.push_back(row.str());
    }
    for (const auto& reference : context.references()) {
        std::ostringstream row;
        row << std::hex << reference.source << ':' << reference.target << ':' << reference_kind_name(reference.kind)
            << ':' << static_cast<unsigned>(reference.flow_override) << ':';
        if (reference.operand_index)
            row << *reference.operand_index;
        else
            row << '-';
        row << ':';
        if (reference.stack_offset)
            row << *reference.stack_offset;
        else
            row << '-';
        result.references.push_back(row.str());
    }
    for (const auto& string : context.strings()) {
        std::ostringstream row;
        row << std::hex << string.address << ':' << string.size << ':' << string.value;
        result.strings.push_back(row.str());
    }
    for (const auto& symbol : context.symbols()) {
        std::ostringstream row;
        row << std::hex << symbol.address << ':' << symbol.mangled_name << ':' << symbol.demangled_name << ':'
            << symbol.kind;
        result.symbols.push_back(row.str());
    }
    for (const auto& bookmark : context.bookmarks()) {
        std::ostringstream row;
        row << std::hex << bookmark.address << ':' << bookmark.category << ':' << bookmark.comment;
        result.bookmarks.push_back(row.str());
    }
    for (const auto& table : context.address_tables()) {
        std::ostringstream row;
        row << std::hex << table.address << ':' << table.entry_size;
        for (const auto target : table.targets)
            row << ':' << target;
        result.tables.push_back(row.str());
    }
    for (const auto& media : context.embedded_media()) {
        std::ostringstream row;
        row << std::hex << media.address << ':' << media.size << ':' << media.type << ':' << media.validated;
        result.media.push_back(row.str());
    }
    for (const auto& fact : context.constant_facts()) {
        std::ostringstream row;
        row << std::hex << fact.instruction << ':' << fact.location.space.name() << ':' << fact.location.offset << ':'
            << fact.value << ':' << fact.path_stable << ':' << fact.function_entry;
        result.constants.push_back(row.str());
    }
    return result;
}

/// Finds a recovered function by its fixture-owned exported name.
[[nodiscard]] const Function* function_named(const AnalysisContext& context, std::string_view name) {
    const auto iterator = std::find_if(context.functions().begin(), context.functions().end(),
                                       [&](const auto& item) { return item.second.name == name; });
    return iterator == context.functions().end() ? nullptr : &iterator->second;
}

/// Resolves a PDB symbol by its readable or decorated name and returns the matching analyzed function.
[[nodiscard]] const Function* function_for_symbol(const AnalysisContext& context, std::string_view name) {
    const auto symbol = std::find_if(context.symbols().begin(), context.symbols().end(), [&](const SymbolRecord& item) {
        return item.kind == "function" && (item.demangled_name == name || item.mangled_name == name);
    });
    if (symbol != context.symbols().end())
        return context.function_at(symbol->address);
    const auto pdb_symbol = std::find_if(context.pdb_symbols().begin(), context.pdb_symbols().end(),
                                         [&](const auto& item) { return item.function && item.name == name; });
    return pdb_symbol == context.pdb_symbols().end() ? nullptr : context.function_at(pdb_symbol->address);
}

/// Resolves one private fixture procedure through its sibling PDB instead of encoding its image address in a test.
[[nodiscard]] std::optional<Address> pdb_function_address(const AnalysisContext& context, std::string_view name) {
    auto pdb_path = context.image().source_path();
    pdb_path.replace_extension(".pdb");
    const auto parsed = recode::pdb::universal::PdbReader::parse(pdb_path);
    if (!parsed)
        return std::nullopt;
    const auto procedure = std::find_if(parsed->symbols.begin(), parsed->symbols.end(), [&](const auto& symbol) {
        return symbol.function && symbol.name == name;
    });
    if (procedure == parsed->symbols.end() || procedure->section == 0U ||
        procedure->section > context.image().sections().size())
        return std::nullopt;
    const auto& section = context.image().sections()[procedure->section - 1U];
    const auto rva = static_cast<std::uint64_t>(section.virtual_address) + procedure->offset;
    const auto address = context.image().rva_to_va(static_cast<pe::Rva>(rva));
    return address ? std::optional<Address>{*address} : std::nullopt;
}

/// Finds the function at a fixture export without assuming compiler addresses
/// or assuming that an earlier flow pass preserved the export's display name.
[[nodiscard]] const Function* function_at_export(const AnalysisContext& context, std::string_view name) {
    const auto symbol =
        std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                     [&](const auto& item) { return item.name && *item.name == name; });
    return symbol == context.image().exported_symbols().end() ? nullptr : context.function_at(symbol->address_va);
}

/// Returns whether one fixture-owned string value was recovered by ASCII analysis.
[[nodiscard]] bool has_string(const AnalysisContext& context, std::string_view value) {
    return std::any_of(context.strings().begin(), context.strings().end(),
                       [&](const StringRecord& string) { return string.value == value; });
}

/// Returns whether a bookmark category was produced by one analyzer phase.
[[nodiscard]] bool has_bookmark_category(const AnalysisContext& context, std::string_view category) {
    return std::any_of(context.bookmarks().begin(), context.bookmarks().end(),
                       [&](const Bookmark& bookmark) { return bookmark.category == category; });
}

/// Counts analysis-created data references from one function that land inside parsed PE resource payloads.
/// @param context Completed analyzer state containing references and PE resource leaves.
/// @param function Resource-calling function whose resolved references are counted.
/// @return Number of analysis-created reference records from `function` that target a resource leaf.
[[nodiscard]] std::size_t resource_data_reference_count(const AnalysisContext& context, const Function& function) {
    const auto resources = context.image().resources();
    if (!resources) {
        return 0U;
    }
    std::size_t count = 0U;
    for (const auto& reference : context.references()) {
        if (context.function_containing(reference.source) != &function || reference.kind != ReferenceKind::data ||
            !reference.analysis_source) {
            continue;
        }
        bool points_into_resource = false;
        for (const auto& leaf : resources->leaves) {
            const auto base = context.image().rva_to_va(leaf.data_rva);
            if (base && reference.target >= *base && reference.target - *base < leaf.size) {
                points_into_resource = true;
                break;
            }
        }
        if (points_into_resource) {
            ++count;
        }
    }
    return count;
}

/// Returns whether a reference of a given kind targets a data or code object.
[[nodiscard]] bool has_reference_kind(const AnalysisContext& context, ReferenceKind kind) {
    return std::any_of(context.references().begin(), context.references().end(),
                       [&](const Reference& reference) { return reference.kind == kind; });
}

/// Verifies that every recovered function and body range is mapped executable code.
[[nodiscard]] bool has_valid_function_bodies(const AnalysisContext& context) {
    for (const auto& [entry, function] : context.functions()) {
        if (!context.image().is_executable(entry) || function.body.empty() || function.instruction_starts.empty())
            return false;
        for (const auto& range : function.body_ranges) {
            if (range.start > range.end || !context.image().is_executable(range.start) ||
                !context.image().is_executable(range.end))
                return false;
        }
    }
    return true;
}

/// Verifies the complete analyzer-owned reference identity stays unique after all event-driven passes.
[[nodiscard]] bool has_unique_references(const AnalysisContext& context) {
    std::set<std::string> identities;
    for (const auto& reference : context.references()) {
        std::ostringstream row;
        row << reference.source << ':' << reference.target << ':' << static_cast<unsigned>(reference.kind) << ':'
            << static_cast<unsigned>(reference.flow_override) << ':';
        if (reference.operand_index)
            row << *reference.operand_index;
        else
            row << '-';
        row << ':';
        if (reference.stack_offset)
            row << *reference.stack_offset;
        else
            row << '-';
        if (!identities.insert(row.str()).second)
            return false;
    }
    return true;
}

/// Returns whether the function body ranges of two distinct functions overlap.
[[nodiscard]] bool has_overlapping_functions(const AnalysisContext& context) {
    for (auto left = context.functions().begin(); left != context.functions().end(); ++left) {
        auto right = left;
        ++right;
        for (; right != context.functions().end(); ++right) {
            for (const auto& left_range : left->second.body_ranges)
                for (const auto& right_range : right->second.body_ranges)
                    if (left_range.start <= right_range.end && right_range.start <= left_range.end)
                        return true;
        }
    }
    return false;
}

/// Verifies the PE loader creates the imported Guard CF dispatch function before analyzer scheduling starts.
/// The fixture's CodeView/PDB metadata is not needed for this assertion; the entry is derived from the Guard CF
/// function-pointer slot, matching Ghidra's `ControlFlowGuard.markupCfgFunction()` loader path.
TEST(AnalyzerGlobalIntegrationTest, ImportsGuardControlFlowDispatchTargetFromLoadConfig) {
    auto context = load_report_fixture();
    const auto& load_config = context.image().load_config();
    ASSERT_TRUE(load_config.has_value());
    ASSERT_NE(load_config->guard_cf_dispatch_function_pointer, 0U);

    const std::size_t pointer_width = context.image().optional_header().pe32_plus ? 8U : 4U;
    const auto pointer_bytes = context.image().read_memory(load_config->guard_cf_dispatch_function_pointer, pointer_width);
    ASSERT_TRUE(pointer_bytes.has_value()) << pointer_bytes.error().message;
    std::uint64_t target = 0U;
    for (std::size_t byte_index = 0; byte_index < pointer_bytes->size(); ++byte_index) {
        target |= static_cast<std::uint64_t>((*pointer_bytes)[byte_index]) << (byte_index * 8U);
    }

    const auto* function = context.function_at(target);
    ASSERT_NE(function, nullptr)
        << "Ghidra marks Guard CF dispatch targets as functions during PE import, before analyzers run";
    EXPECT_EQ(function->name, "_guard_dispatch_icall");
    EXPECT_EQ(function->name_source, SymbolSource::imported);
    EXPECT_TRUE(std::ranges::any_of(context.symbols(), [](const SymbolRecord& symbol) {
        return symbol.demangled_name == "_guard_dispatch_icall" &&
               symbol.kind == "function" && symbol.primary && symbol.source == SymbolSource::imported;
    }));
}

/// Verifies Ghidra resolves a wrapper's indirect jump through an already-marked local pointer CodeUnit.
/// The integration image's Guard CF dispatch stub jumps through the loader-defined slot, and
/// `CreateThunkFunctionCmd.getFlowingAddress()` follows its unique DATA reference to the target.
TEST(AnalyzerGlobalIntegrationTest, ResolvesThunkThroughLoaderMarkedLocalPointer) {
    auto context = load_report_fixture();
    const auto* target_function = function_for_symbol(context, "_guard_dispatch_icall");
    ASSERT_NE(target_function, nullptr);
    const Address expected_target = target_function->entry;
    const auto wrapper_symbol = pdb_function_address(context, "_guard_dispatch_icall");
    ASSERT_TRUE(wrapper_symbol.has_value());
    const Address wrapper_entry = *wrapper_symbol;

    ASSERT_EQ(context.disassemble_flow(wrapper_entry), 1U);
    ASSERT_TRUE(context.create_function(wrapper_entry, "guard_dispatch_wrapper"));

    const auto* wrapper = context.function_at(wrapper_entry);
    ASSERT_NE(wrapper, nullptr);
    EXPECT_TRUE(wrapper->thunk);
    EXPECT_EQ(wrapper->thunk_target, expected_target);
    ASSERT_TRUE(context.set_function_call_fixup(expected_target, "guard_dispatch_icall", true));
    EXPECT_EQ(context.effective_call_fixup_name(*wrapper), "guard_dispatch_icall");
}

/// Loads the aggregate PE, enables the full analyzer profile, and verifies its cross-analyzer artifacts.
/// Captured stage snapshots must identify real running/completed work, while a throwing observer on re-analysis must
/// be isolated so the same artifact fingerprint remains stable.
TEST(AnalyzerGlobalIntegrationTest, RunsCompleteBuiltinPipelineAndRemainsStable) {
    auto context = load_integration_fixture();
    configure_complete_pipeline(context);
    // Ghidra 12.3's first Auto pass selects 0xCC for this fixture, but a repeated Auto callback excludes those now-
    // defined AlignmentDataType samples and selects the remaining 0x90 observations. Pin the observed first-pass value
    // here so this test checks reanalysis stability under unchanged explicit filler settings; a focused CFB test checks
    // Java-equivalent Auto reselection separately.
    context.options().filler_auto_detect = false;
    context.options().filler_byte = 0xccU;
    AutoAnalysisManager manager(context);
    manager.register_builtin_analyzers();
    std::vector<AnalysisProgressSnapshot> progress_snapshots;
    manager.set_progress_handler([&](const AnalysisProgressSnapshot& progress) {
        progress_snapshots.push_back(progress);
    });

    ASSERT_EQ(manager.registry().analyzers().size(), 37U);
    const auto first = manager.analyze();
    ASSERT_TRUE(first.completed) << std::accumulate(
        first.errors.begin(), first.errors.end(), std::string{},
        [](std::string left, const std::string& right) { return left.empty() ? right : left + "; " + right; });
    EXPECT_TRUE(first.errors.empty());
    EXPECT_FALSE(first.executed_analyzers.empty());
    ASSERT_FALSE(progress_snapshots.empty());
    EXPECT_EQ(progress_snapshots.front().stage, "analyzer_pipeline");
    EXPECT_EQ(progress_snapshots.back().phase, AnalysisProgressPhase::finalizing);
    EXPECT_TRUE(std::ranges::any_of(progress_snapshots, [](const AnalysisProgressSnapshot& progress) {
        return progress.active_analyzer_id.has_value() && progress.phase == AnalysisProgressPhase::running;
    }));
    EXPECT_TRUE(std::ranges::any_of(progress_snapshots, [](const AnalysisProgressSnapshot& progress) {
        return std::ranges::any_of(progress.analyzers, [](const AnalyzerProgressEntry& analyzer) {
            return analyzer.state == AnalyzerProgressState::completed;
        });
    }));
    // The terminal scheduler snapshot must retain actual callback time, consumed events, and artifact growth for the
    // report view; these counters are collected at analyzer boundaries rather than inferred from selected IDs.
    EXPECT_TRUE(std::ranges::any_of(progress_snapshots.back().analyzers, [](const AnalyzerProgressEntry& analyzer) {
        return analyzer.state == AnalyzerProgressState::completed && analyzer.elapsed_microseconds > 0U &&
               analyzer.input_event_count > 0U && analyzer.input_address_count > 0U;
    }));
    EXPECT_TRUE(std::ranges::any_of(progress_snapshots.back().analyzers, [](const AnalyzerProgressEntry& analyzer) {
        return analyzer.entity_delta.functions > 0 || analyzer.entity_delta.instructions > 0 ||
               analyzer.entity_delta.references > 0 || analyzer.entity_delta.strings > 0;
    }));
    for (const auto& analyzer : manager.registry().analyzers()) {
        const auto& name = analyzer->descriptor().name;
        // The aggregate fixture deliberately leaves post-code/data pattern scans and both PDB readers disabled;
        // those optional callbacks must not be required in a run that explicitly has no such inputs.
        const bool deliberately_disabled_without_input =
            (name == "Function Start Search After Code" && !context.options().function_start_after_code) ||
            (name == "Function Start Search After Data" && !context.options().function_start_after_data) ||
            (name == "PDB Universal" && !context.options().pdb_universal) ||
            (name == "PDB MSDIA" && !context.options().pdb_msdia);
        if (deliberately_disabled_without_input) {
            continue;
        }
        EXPECT_TRUE(std::find(first.executed_analyzers.begin(), first.executed_analyzers.end(), name) !=
                    first.executed_analyzers.end())
            << "registered analyzer was never scheduled: " << name;
    }

    // Function discovery, body construction, stack analysis, and decompilation
    // consume one another's events in the completed scheduler run.
    EXPECT_GT(context.instructions().size(), 100U);
    EXPECT_GE(context.functions().size(), 20U);
    EXPECT_TRUE(has_valid_function_bodies(context));
    EXPECT_FALSE(has_overlapping_functions(context));
    EXPECT_NE(function_at_export(context, "fixture_entry"), nullptr);
    EXPECT_NE(function_at_export(context, "engine_tick"), nullptr);
    EXPECT_NE(function_at_export(context, "recursive_score"), nullptr);
    EXPECT_NE(function_at_export(context, "mutual_alpha"), nullptr);
    EXPECT_NE(function_at_export(context, "switch_mode"), nullptr);
    const auto* resource_lookup = function_at_export(context, "resource_lookup");
    ASSERT_NE(resource_lookup, nullptr);
    EXPECT_EQ(function_named(context, "not_a_fixture_function"), nullptr);

    // The compiled bitfield mutator must remain a complete function in the aggregate PE so runtime RPC can assign its
    // parameter a user-created bitfield type and inspect the real field accesses.
    const auto* bitfield_mutator = function_at_export(context, "update_packet_control_flags");
    ASSERT_NE(bitfield_mutator, nullptr);
    EXPECT_FALSE(bitfield_mutator->body.empty());
    EXPECT_FALSE(bitfield_mutator->instruction_starts.empty());

    // The stack, calling-convention, and switch passes must leave their supported state on earlier functions. The
    // parameter port now commits the structured native prototype atomically, even when this fixture has no useful
    // parameter measurements to add.
    const auto* tick = function_at_export(context, "engine_tick");
    ASSERT_NE(tick, nullptr);
    EXPECT_FALSE(tick->stack_variables.empty());
    EXPECT_TRUE(tick->parameter_id_attempted);
    EXPECT_TRUE(tick->parameter_id_complete);
    EXPECT_TRUE(tick->parameters.empty());
    EXPECT_TRUE(std::any_of(context.functions().begin(), context.functions().end(),
                            [](const auto& item) { return !item.second.calling_convention.empty(); }));
    const auto* dense_switch = function_at_export(context, "switch_mode");
    ASSERT_NE(dense_switch, nullptr);
    EXPECT_TRUE(dense_switch->switch_recovered ||
                std::any_of(context.references().begin(), context.references().end(), [&](const Reference& reference) {
                    return reference.kind == ReferenceKind::computed_jump &&
                           context.function_containing(reference.source) == dense_switch;
                }));

    // Code/data analyzers exchange facts without turning data pointers into
    // function-body edges or duplicating references.
    EXPECT_FALSE(context.data().empty());
    EXPECT_FALSE(context.strings().empty());
    EXPECT_FALSE(context.constant_facts().empty());
    EXPECT_TRUE(has_reference_kind(context, ReferenceKind::data));
    EXPECT_NE(std::ranges::find(first.executed_analyzers, "Scalar Operand References"),
              first.executed_analyzers.end());
    EXPECT_TRUE(has_reference_kind(context, ReferenceKind::stack));
    EXPECT_TRUE(has_reference_kind(context, ReferenceKind::unconditional_call));
    const auto load_string_import = std::ranges::find_if(context.external_symbols(), [](const ExternalSymbol& symbol) {
        return symbol.name == "LoadStringW";
    });
    ASSERT_NE(load_string_import, context.external_symbols().end());
    EXPECT_TRUE(std::ranges::any_of(context.references(), [&](const Reference& reference) {
        return reference.target == load_string_import->iat_address && reference.kind == ReferenceKind::data &&
               context.instructions().contains(reference.source) &&
               context.instructions().at(reference.source).instruction.flow.kind ==
                   sleigh_runtime::FlowKind::indirect_call;
    })) << "Indirect imported calls retain the loader's pointer-cell READ relation";
    EXPECT_TRUE(has_unique_references(context));
    EXPECT_TRUE(has_string(context, "GTA-like native analysis integration fixture"));
    EXPECT_TRUE(has_string(context, "tick=%d entity=%s score=%u"));
    EXPECT_FALSE(has_string(context, "tiny"));

    // The media scanner, address-table scanner, PE resource scanner, and
    // demangler all consume initialized non-code data from the same image.
    EXPECT_GE(context.embedded_media().size(), 5U);
    EXPECT_TRUE(
        std::any_of(context.embedded_media().begin(), context.embedded_media().end(),
                    [](const EmbeddedMediaRecord& media) { return media.type.find("GIF") != std::string::npos; }));
    EXPECT_FALSE(context.address_tables().empty());
    EXPECT_TRUE(std::any_of(
        context.address_tables().begin(), context.address_tables().end(), [&](const AddressTableRecord& table) {
            return std::any_of(table.targets.begin(), table.targets.end(),
                               [&](Address target) { return context.function_at(target) != nullptr; });
        }));
    EXPECT_TRUE(context.image().resources().has_value());
    EXPECT_TRUE(has_bookmark_category(context, "Embedded Media"));
    EXPECT_TRUE(has_bookmark_category(context, "Address Table"));
    EXPECT_TRUE(has_bookmark_category(context, "WindowsResourceReference"));
    // Both compiler-produced LoadStringW calls calculate their IDs with `lea edx, [r9 + displacement]`.
    EXPECT_EQ(resource_data_reference_count(context, *resource_lookup), 2U);
    EXPECT_TRUE(std::any_of(context.symbols().begin(), context.symbols().end(), [](const SymbolRecord& symbol) {
        return symbol.mangled_name.find("?add@Calculator@demangle_fixture") != std::string::npos &&
               symbol.demangled_name == "add";
    }));

    // Imported APIs and no-return paths prove that IAT slots remain external symbols without turning their pointer
    // reads into direct local call edges, and that call-flow repair survives the pass.
    EXPECT_TRUE(std::any_of(context.external_symbols().begin(), context.external_symbols().end(),
                            [](const ExternalSymbol& symbol) { return symbol.name == "LoadStringW"; }));
    const auto* abort_function = function_at_export(context, "engine_abort");
    ASSERT_NE(abort_function, nullptr);
    EXPECT_TRUE(abort_function->no_return);
    EXPECT_TRUE(std::any_of(context.functions().begin(), context.functions().end(),
                            [](const auto& item) { return item.second.no_return; }));

    const auto before_repeat = fingerprint(context);
    // The manager must isolate observer errors so a disposed progress surface cannot interrupt a re-analysis.
    manager.set_progress_handler([](const AnalysisProgressSnapshot&) {
        throw std::runtime_error("progress observer is unavailable");
    });
    const auto repeated = manager.re_analyze_all();
    ASSERT_TRUE(repeated.completed) << std::accumulate(
        repeated.errors.begin(), repeated.errors.end(), std::string{},
        [](std::string left, const std::string& right) { return left.empty() ? right : left + "; " + right; });
    EXPECT_TRUE(repeated.errors.empty());
    const auto after_repeat = fingerprint(context);
    EXPECT_EQ(after_repeat.functions, before_repeat.functions) << "Function state changed during re-analysis.";
    EXPECT_EQ(after_repeat.data, before_repeat.data) << "Data/alignment state changed during re-analysis.";
    EXPECT_EQ(after_repeat.references, before_repeat.references) << "Reference state changed during re-analysis.";
    EXPECT_EQ(after_repeat.strings, before_repeat.strings) << "String state changed during re-analysis.";
    EXPECT_EQ(after_repeat.symbols, before_repeat.symbols) << "Symbol state changed during re-analysis.";
    EXPECT_EQ(after_repeat.bookmarks, before_repeat.bookmarks) << "Bookmark state changed during re-analysis.";
    EXPECT_EQ(after_repeat.tables, before_repeat.tables) << "Address-table state changed during re-analysis.";
    EXPECT_EQ(after_repeat.media, before_repeat.media) << "Embedded-media state changed during re-analysis.";
    EXPECT_EQ(after_repeat.constants, before_repeat.constants) << "Constant state changed during re-analysis.";
    EXPECT_TRUE(has_unique_references(context));
    EXPECT_FALSE(has_overlapping_functions(context));
}

/// Verifies PDB application preserves returning CRT and member-function contracts, including hidden receivers and
/// constructor results, while creating the three imported jump wrappers as ordinary local functions.
TEST(AnalyzerGlobalIntegrationTest, PdbMetadataPreservesCrtReturnAndImportWrapperContracts) {
    auto context = load_report_fixture();
    configure_complete_pipeline(context);
    auto pdb_path = std::filesystem::path(ANALYZER_FIXTURE_DIR) / "tests" / "data" /
                    "test_analyzers_integration.pdb";
    ASSERT_TRUE(std::filesystem::is_regular_file(pdb_path)) << pdb_path.string();
    context.options().pdb_path = pdb_path;
    context.options().pdb_universal = true;

    AutoAnalysisManager manager(context);
    manager.register_builtin_analyzers();
    const auto result = manager.analyze();
    ASSERT_TRUE(result.completed) << std::accumulate(
        result.errors.begin(), result.errors.end(), std::string{},
        [](std::string left, const std::string& right) { return left.empty() ? right : left + "; " + right; });
    EXPECT_TRUE(result.errors.empty());

    constexpr std::array<std::pair<std::string_view, std::size_t>, 3> import_stubs{{
        {"__acrt_FlsGetValue", 1U},
        {"__acrt_FlsSetValue", 2U},
        {"__acrt_InitializeCriticalSectionEx", 3U},
    }};
    for (const auto& [expected_name, parameter_count] : import_stubs) {
        const auto* function = function_for_symbol(context, expected_name);
        ASSERT_NE(function, nullptr) << expected_name;
        const Address entry = function->entry;
        EXPECT_EQ(function->name, expected_name);
        EXPECT_FALSE(function->thunk) << expected_name;
        EXPECT_EQ(function->instruction_starts.size(), 1U) << expected_name;
        EXPECT_EQ(function->body_ranges, (std::vector<AddressRange>{{entry, entry + 6U}})) << expected_name;
        EXPECT_EQ(function->parameters.size(), parameter_count) << expected_name;
        EXPECT_FALSE(function->return_type.empty()) << expected_name;
        EXPECT_EQ(function->calling_convention, "__cdecl") << expected_name;
        EXPECT_EQ(function->signature_source, SymbolSource::imported) << expected_name;
    }

    // LF_MFUNCTION stores the receiver outside LF_ARGLIST; the imported signature must restore it before explicit
    // parameters so downstream x64 rendering and decompilation model the same positional ABI as Ghidra.
    const auto* add = function_for_symbol(context, "demangle_fixture::Calculator::add");
    ASSERT_NE(add, nullptr);
    EXPECT_EQ(add->return_type, "int");
    EXPECT_EQ(add->calling_convention, "__thiscall");
    ASSERT_EQ(add->parameters.size(), 3U);
    EXPECT_EQ(add->parameters[0].name, "this");
    EXPECT_NE(add->parameters[0].type.find("Calculator"), std::string::npos);
    EXPECT_NE(add->parameters[0].type.find('*'), std::string::npos);
    EXPECT_EQ(add->parameters[1].type, "int");
    EXPECT_EQ(add->parameters[2].type, "int");
    EXPECT_EQ(add->signature_source, SymbolSource::imported);

    // CodeView stores a constructor's raw return as void, but its constructor flag requires Ghidra's receiver-pointer
    // result type to preserve the callable constructor contract in the native function signature.
    const auto* asset_constructor = function_for_symbol(context, "engine::Asset::Asset");
    ASSERT_NE(asset_constructor, nullptr);
    EXPECT_EQ(asset_constructor->return_type, "engine::Asset *");
    EXPECT_EQ(asset_constructor->calling_convention, "__thiscall");
    ASSERT_EQ(asset_constructor->parameters.size(), 2U);
    EXPECT_EQ(asset_constructor->parameters[0].name, "this");
    EXPECT_EQ(asset_constructor->parameters[0].type, "engine::Asset *");
    EXPECT_EQ(asset_constructor->parameters[1].type, "unsigned int");

    const auto* entity_kind = function_for_symbol(context, "engine::Entity::kind");
    ASSERT_NE(entity_kind, nullptr);
    EXPECT_EQ(entity_kind->return_type, "char *");
    EXPECT_EQ(entity_kind->calling_convention, "__thiscall");
    ASSERT_EQ(entity_kind->parameters.size(), 1U);
    EXPECT_EQ(entity_kind->parameters[0].name, "this");
    EXPECT_EQ(entity_kind->parameters[0].type, "engine::Entity *");

    const auto* getptd_function = function_for_symbol(context, "__vcrt_getptd_noexit");
    ASSERT_NE(getptd_function, nullptr);
    const auto& getptd = *getptd_function;

    // The CRT implementation returns on the non-null result of __vcrt_getptd_noexit and calls abort only on the
    // alternate null branch. Its callers also reach no-return terminate calls before padding traps; those traps must
    // not be attributed to the earlier getptd call.
    const auto return_instruction = std::find_if(context.instructions().begin(), context.instructions().end(),
                                                  [&](const auto& item) {
                                                      return getptd.instruction_starts.contains(item.first) &&
                                                             item.second.instruction.flow.kind ==
                                                                 sleigh_runtime::FlowKind::return_op;
                                                  });
    ASSERT_NE(return_instruction, context.instructions().end());
    EXPECT_EQ(return_instruction->second.instruction.flow.kind, sleigh_runtime::FlowKind::return_op);
    // The isolated predicate receives the same explicit inputs as the analyzer phase; this returning function must
    // remain classified as returning even when no imported external targets are available.
    const std::unordered_set<Address> no_return_external_targets;
    CancellationToken cancellation;
    EXPECT_FALSE(DiscoveredNoReturnFunctionsAnalyzer::target_only_calls_no_return(
        context, getptd, no_return_external_targets, cancellation));
    EXPECT_FALSE(getptd.no_return);

    // The paired PDB marks these six runtime functions as non-returning in their CodeView procedure records; their
    // imported flags must survive the later PDB phase without changing the separate returning __vcrt_getptd path.
    std::size_t pdb_no_return_functions = 0U;
    for (const auto& symbol : context.pdb_symbols()) {
        if (!symbol.function || !symbol.no_return)
            continue;
        const auto* function = function_for_symbol(context, symbol.name);
        ASSERT_NE(function, nullptr) << symbol.name;
        EXPECT_TRUE(function->no_return) << symbol.name;
        ++pdb_no_return_functions;
    }
    EXPECT_GE(pdb_no_return_functions, 6U);

}

/// Verifies separately compiled exception handlers retain both PDB symbols and PE unwind rows without perturbing
/// the broad integration fixture's established address map.
TEST(AnalyzerGlobalIntegrationTest, PdbMetadataFindsBothExceptionFixtureFunctions) {
    const auto fixture_path = std::filesystem::path(ANALYZER_FIXTURE_DIR) / "tests" / "data" /
                              "test_analyzers_integration.exe";
    auto image = pe::PeLoader::load_file(fixture_path);
    ASSERT_TRUE(image) << image.error().message;
    AnalysisContext context(std::move(*image), "x86-64.sla");
    auto pdb_path = fixture_path;
    pdb_path.replace_extension(".pdb");
    ASSERT_TRUE(std::filesystem::is_regular_file(pdb_path)) << pdb_path.string();
    context.options().pdb_path = pdb_path;
    context.options().pdb_universal = true;

    PdbUniversalAnalyzer analyzer;
    CancellationToken cancellation;
    analyzer.analyze(context, {}, cancellation);

    const auto* throwing_fixture = function_for_symbol(context, "exception_throwing_fixture");
    ASSERT_NE(throwing_fixture, nullptr);
    const auto* handling_fixture = function_at_export(context, "exception_handling_fixture");
    ASSERT_NE(handling_fixture, nullptr);
    EXPECT_NE(handling_fixture->entry, throwing_fixture->entry);
    EXPECT_TRUE(context.image().is_executable(throwing_fixture->entry));
    EXPECT_TRUE(context.image().is_executable(handling_fixture->entry));
    for (const auto* function : {throwing_fixture, handling_fixture}) {
        EXPECT_TRUE(std::ranges::any_of(context.image().exception_functions(), [&](const pe::RuntimeFunction& row) {
            return row.begin_va == function->entry && row.unwind_info_va != 0U;
        })) << function->name << " must have a .pdata row with unwind metadata";
    }
}

} // namespace
} // namespace recode::analyzer::tests
