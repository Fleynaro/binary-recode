module;

#include <gtest/gtest.h>

export module function_id_analyzer_tests;

import analyzer_function_id;
import analyzer_call_fixup_installer;
import analyzer_manager;
import analyzer_test_support;
import std;

namespace recode::analyzer::tests {
namespace {

/// Returns the fixture function entry exported under a stable test name.
[[nodiscard]] Address fixture_export(const AnalysisContext& context, std::string_view name) {
    const auto& exports = context.image().exported_symbols();
    const auto exported = std::ranges::find_if(exports, [&](const auto& symbol) {
        return !symbol.forwarded && symbol.name == name;
    });
    return exported == exports.end() ? Address{} : exported->address_va;
}

/// Verifies FID's descriptor retains Ghidra's BYTE priority and one-time notification contract.
TEST(FunctionIdAnalyzerTest, UsesGhidraByteOneTimeSchedule) {
    const FunctionIdAnalyzer analyzer;
    const auto descriptor = analyzer.descriptor();
    EXPECT_EQ(descriptor.priority, 799);
    EXPECT_EQ(descriptor.triggers, (std::set<EventKind>{EventKind::memory_added, EventKind::external_added}));
    EXPECT_TRUE(descriptor.one_time);
}

/// Verifies Ghidra's raw and leading-underscore name strategies choose labels without inventing demangler results.
TEST(FunctionIdAnalyzerTest, ResolvesNamesUsingRawAndUnderscoreStrategies) {
    const std::vector<std::string> underscore_variants{"foo", "_foo", "__foo", "foo"};
    const auto common_name = analyze_function_id_match_names(underscore_variants);
    ASSERT_EQ(common_name.names, (std::vector<std::string>{"__foo"}));
    ASSERT_TRUE(common_name.unique_name.has_value());
    EXPECT_EQ(*common_name.unique_name, "__foo");
    EXPECT_EQ(common_name.most_optimistic_count, 1U);

    const std::vector<std::string> distinct_names{"foo", "bar", "_foo"};
    const auto ambiguous_names = analyze_function_id_match_names(distinct_names);
    EXPECT_EQ(ambiguous_names.names, (std::vector<std::string>{"bar", "foo"}));
    EXPECT_FALSE(ambiguous_names.unique_name.has_value());
    EXPECT_EQ(ambiguous_names.most_optimistic_count, 2U);
}

/// Verifies a real checked-in packed FID database labels the byte-identical fixture function.
TEST(FunctionIdAnalyzerTest, AppliesRealDatabaseMatch) {
    auto context = load_fixture("function_id");
    context.options().seed_provider_functions = false;
    context.options().fid_database_paths = {std::filesystem::path(ANALYZER_FIXTURE_DIR) / "function_id" / "tests" /
                                            "data" / "test_function_id.fidb"};
    for (const auto& exported : context.image().exported_symbols()) {
        if (!exported.forwarded && context.image().is_executable(exported.address_va)) {
            static_cast<void>(context.disassemble_flow(exported.address_va));
            static_cast<void>(context.create_function(exported.address_va));
        }
    }
    context.options().function_id_minimum_instructions = 4;
    CancellationToken cancellation;
    FunctionIdAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    ASSERT_NE(context.function_at(0x140001000ULL), nullptr);
    EXPECT_EQ(context.function_at(0x140001000ULL)->name, "known_library_function");
    EXPECT_TRUE(std::any_of(context.bookmarks().begin(), context.bookmarks().end(), [](const Bookmark& bookmark) {
        return bookmark.address == 0x140001000ULL && bookmark.category == "Function ID Analyzer";
    }));
}

/// Verifies Ghidra's default four-code-unit floor and call-family relation evidence identify a short caller.
/// `fixture_entry` is intentionally shorter than the old native ten-instruction prefilter. Its FID record relies on
/// the hash of `known_library_function`, which is called from the fixture entry and contributes relation score.
TEST(FunctionIdAnalyzerTest, MatchesShortFunctionUsingDefaultHashFloorAndCallRelation) {
    auto context = load_fixture("function_id");
    context.options().seed_provider_functions = false;
    context.options().fid_database_paths = {std::filesystem::path(ANALYZER_FIXTURE_DIR) / "function_id" / "tests" /
                                            "data" / "test_function_id.fidb"};
    for (const auto& exported : context.image().exported_symbols()) {
        if (!exported.forwarded && context.image().is_executable(exported.address_va)) {
            static_cast<void>(context.disassemble_flow(exported.address_va));
            static_cast<void>(context.create_function(exported.address_va));
        }
    }
    ASSERT_EQ(context.options().function_id_minimum_instructions, 4U);

    CancellationToken cancellation;
    FunctionIdAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    constexpr Address short_entry = 0x1400010E4ULL;
    ASSERT_NE(context.function_at(short_entry), nullptr);
    EXPECT_EQ(context.function_at(short_entry)->name, "fixture_entry");
    EXPECT_TRUE(std::any_of(context.bookmarks().begin(), context.bookmarks().end(), [](const Bookmark& bookmark) {
        return bookmark.address == short_entry && bookmark.category == "Function ID Analyzer" &&
               bookmark.comment.find("fixture_entry") != std::string::npos;
    }));
}

/// Verifies Java's multi-name score threshold suppresses every FID mutation for ambiguous low-score matches.
TEST(FunctionIdAnalyzerTest, SuppressesAmbiguousMatchesBelowTheMultipleNameThreshold) {
    auto context = load_fixture("function_id");
    context.options().seed_provider_functions = false;
    context.options().fid_database_paths = {std::filesystem::path(ANALYZER_FIXTURE_DIR) / "function_id" / "tests" /
                                            "data" / "test_function_id.fidb"};
    for (const auto& exported : context.image().exported_symbols()) {
        if (!exported.forwarded && context.image().is_executable(exported.address_va)) {
            static_cast<void>(context.disassemble_flow(exported.address_va));
            static_cast<void>(context.create_function(exported.address_va));
        }
    }

    constexpr std::array ambiguous_names{"fid_ambiguous_alpha", "fid_ambiguous_beta"};
    std::array<Address, ambiguous_names.size()> entries{};
    std::array<std::string, ambiguous_names.size()> original_names{};
    for (std::size_t index = 0; index < ambiguous_names.size(); ++index) {
        entries[index] = fixture_export(context, ambiguous_names[index]);
        ASSERT_NE(entries[index], Address{}) << ambiguous_names[index] << " export is missing from the PE fixture";
        ASSERT_NE(context.function_at(entries[index]), nullptr);
        original_names[index] = context.function_at(entries[index])->name;
    }

    CancellationToken cancellation;
    FunctionIdAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    for (std::size_t index = 0; index < entries.size(); ++index) {
        const auto* function = context.function_at(entries[index]);
        ASSERT_NE(function, nullptr);
        EXPECT_EQ(function->name, original_names[index]);
        EXPECT_TRUE(std::none_of(context.symbols().begin(), context.symbols().end(), [&](const SymbolRecord& symbol) {
            return symbol.address == entries[index] && symbol.kind == "function_id";
        })) << ambiguous_names[index] << " received an FID symbol below the multiple-name score threshold";
        EXPECT_TRUE(std::none_of(context.bookmarks().begin(), context.bookmarks().end(), [&](const Bookmark& bookmark) {
            return bookmark.address == entries[index] && bookmark.category == "Function ID Analyzer";
        })) << ambiguous_names[index] << " received an FID bookmark below the multiple-name score threshold";
    }
}

/// Verifies a late FID name change does not wake Ghidra's earlier Call-Fixup analyzer.
/// Function names are not FUNCTION_MODIFIERS notifications, so the one-time FID rename cannot install a late fixup.
TEST(FunctionIdAnalyzerTest, FIDNameChangeDoesNotRequeueCallFixupInstaller) {
    auto context = load_fixture("function_id");
    context.options().seed_provider_functions = false;
    context.options().fid_database_paths = {std::filesystem::path(ANALYZER_FIXTURE_DIR) / "function_id" / "tests" /
                                            "data" / "test_function_id.fidb"};
    context.options().call_fixup_rules = {
        CallFixupRule{"known_library_function", "fixture_call_fixup", false, true},
    };
    for (const auto& exported : context.image().exported_symbols()) {
        if (!exported.forwarded && context.image().is_executable(exported.address_va)) {
            static_cast<void>(context.disassemble_flow(exported.address_va));
            static_cast<void>(context.create_function(exported.address_va));
        }
    }
    constexpr Address entry = 0x140001000ULL;
    AutoAnalysisManager manager{context};
    manager.register_analyzer(std::make_unique<CallFixupInstallerAnalyzer>(context.options().call_fixup_rules));
    manager.register_analyzer(std::make_unique<FunctionIdAnalyzer>());
    const auto result = manager.analyze(std::array<Address, 1>{entry});

    ASSERT_TRUE(result.completed) << (result.errors.empty() ? "" : result.errors.front());
    ASSERT_NE(context.function_at(entry), nullptr);
    EXPECT_EQ(context.function_at(entry)->name, "known_library_function");
    EXPECT_FALSE(context.function_at(entry)->call_fixup_name.has_value());
}

/// Verifies metadata-only function events reuse a database result without hashing the unchanged body again.
/// The test first obtains a genuine match, then promotes the function name to user-defined priority and delivers only
/// that function's change event. Reapplying the cached answer must preserve the trusted alias and report zero decoded
/// instructions inspected, which proves the event-scoped path avoided both body assembly and FID database queries.
TEST(FunctionIdAnalyzerTest, ReusesUnchangedBodyForFunctionChangeEvent) {
    auto context = load_fixture("function_id");
    context.options().seed_provider_functions = false;
    context.options().fid_database_paths = {std::filesystem::path(ANALYZER_FIXTURE_DIR) / "function_id" / "tests" /
                                            "data" / "test_function_id.fidb"};
    for (const auto& exported : context.image().exported_symbols()) {
        if (!exported.forwarded && context.image().is_executable(exported.address_va)) {
            static_cast<void>(context.disassemble_flow(exported.address_va));
            static_cast<void>(context.create_function(exported.address_va));
        }
    }
    constexpr Address entry = 0x140001000ULL;
    context.options().function_id_minimum_instructions = 4;
    CancellationToken cancellation;
    FunctionIdAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    ASSERT_NE(context.function_at(entry), nullptr);
    ASSERT_EQ(context.function_at(entry)->name, "known_library_function");
    ASSERT_TRUE(context.set_function_name(entry, "trusted_user_alias", SymbolSource::user_defined));
    std::vector<AnalyzerWorkProgressSnapshot> progress;
    context.set_analyzer_work_progress_handler(
        [&](const AnalyzerWorkProgressSnapshot& snapshot) { progress.push_back(snapshot); });
    const std::array changed_function{AnalysisEvent{.kind = EventKind::function_changed, .addresses = {entry}}};

    analyzer.analyze(context, changed_function, cancellation);

    ASSERT_NE(context.function_at(entry), nullptr);
    EXPECT_EQ(context.function_at(entry)->name, "trusted_user_alias");
    ASSERT_FALSE(progress.empty());
    EXPECT_EQ(progress.back().instructions_examined, 0U);
    EXPECT_EQ(progress.back().functions_examined, 2U);
    EXPECT_EQ(progress.back().phase, "affected function identification complete");
}

/// Verifies changing the source-language filter invalidates cached positive and negative database answers globally.
/// The triggering event names only one function; a complete pass is required because every cached result was filtered
/// using the previous program source-language set.
TEST(FunctionIdAnalyzerTest, SourceLanguageChangeForcesFullDatabaseRescan) {
    auto context = load_fixture("function_id");
    context.options().seed_provider_functions = false;
    context.options().fid_database_paths = {std::filesystem::path(ANALYZER_FIXTURE_DIR) / "function_id" / "tests" /
                                            "data" / "test_function_id.fidb"};
    for (const auto& exported : context.image().exported_symbols()) {
        if (!exported.forwarded && context.image().is_executable(exported.address_va)) {
            static_cast<void>(context.disassemble_flow(exported.address_va));
            static_cast<void>(context.create_function(exported.address_va));
        }
    }
    constexpr Address entry = 0x140001000ULL;
    CancellationToken cancellation;
    FunctionIdAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);
    ASSERT_NE(context.function_at(entry), nullptr);
    ASSERT_EQ(context.function_at(entry)->name, "known_library_function");

    context.options().source_language = "Changed Source Filter";
    std::vector<AnalyzerWorkProgressSnapshot> progress;
    context.set_analyzer_work_progress_handler(
        [&](const AnalyzerWorkProgressSnapshot& snapshot) { progress.push_back(snapshot); });
    const std::array changed_function{AnalysisEvent{.kind = EventKind::function_changed, .addresses = {entry}}};
    analyzer.analyze(context, changed_function, cancellation);

    ASSERT_FALSE(progress.empty());
    EXPECT_EQ(progress.back().phase, "full function identification complete");
    EXPECT_EQ(progress.back().functions_examined, context.functions().size());
}

/// Verifies cancellation during initial database preparation leaves no partial markup and permits a later full retry.
TEST(FunctionIdAnalyzerTest, CancellationBeforeDatabaseLoadCanRetryFullScan) {
    auto context = load_fixture("function_id");
    context.options().seed_provider_functions = false;
    context.options().fid_database_paths = {std::filesystem::path(ANALYZER_FIXTURE_DIR) / "function_id" / "tests" /
                                            "data" / "test_function_id.fidb"};
    for (const auto& exported : context.image().exported_symbols()) {
        if (!exported.forwarded && context.image().is_executable(exported.address_va)) {
            static_cast<void>(context.disassemble_flow(exported.address_va));
            static_cast<void>(context.create_function(exported.address_va));
        }
    }
    constexpr Address entry = 0x140001000ULL;
    CancellationToken cancellation;
    FunctionIdAnalyzer analyzer;
    cancellation.cancel();
    analyzer.analyze(context, {}, cancellation);

    EXPECT_TRUE(std::none_of(context.symbols().begin(), context.symbols().end(), [](const SymbolRecord& symbol) {
        return symbol.kind == "function_id";
    }));
    EXPECT_TRUE(std::none_of(context.bookmarks().begin(), context.bookmarks().end(), [](const Bookmark& bookmark) {
        return bookmark.category == "Function ID Analyzer";
    }));

    cancellation.reset();
    analyzer.analyze(context, {}, cancellation);

    ASSERT_NE(context.function_at(entry), nullptr);
    EXPECT_EQ(context.function_at(entry)->name, "known_library_function");
}

/// Verifies a valid database match cannot replace an imported function name or primary symbol.
TEST(FunctionIdAnalyzerTest, PreservesImportedFunctionName) {
    auto context = load_fixture("function_id");
    context.options().seed_provider_functions = false;
    context.options().fid_database_paths = {std::filesystem::path(ANALYZER_FIXTURE_DIR) / "function_id" / "tests" /
                                            "data" / "test_function_id.fidb"};
    for (const auto& exported : context.image().exported_symbols()) {
        if (!exported.forwarded && context.image().is_executable(exported.address_va)) {
            static_cast<void>(context.disassemble_flow(exported.address_va));
            static_cast<void>(context.create_function(exported.address_va));
        }
    }
    constexpr Address entry = 0x140001000ULL;
    ASSERT_TRUE(context.add_symbol(
        SymbolRecord{entry, {}, "trusted_import_name", {}, "function", false, true, SymbolSource::imported}));
    ASSERT_TRUE(context.set_function_name(entry, "trusted_import_name", SymbolSource::imported));
    context.options().function_id_minimum_instructions = 4;

    CancellationToken cancellation;
    FunctionIdAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    const auto* function = context.function_at(entry);
    ASSERT_NE(function, nullptr);
    EXPECT_EQ(function->name, "trusted_import_name");
    EXPECT_EQ(function->name_source, SymbolSource::imported);
    EXPECT_TRUE(std::any_of(context.symbols().begin(), context.symbols().end(), [&](const SymbolRecord& symbol) {
        return symbol.address == entry && symbol.demangled_name == "trusted_import_name" && symbol.primary &&
               symbol.source == SymbolSource::imported;
    }));
}

/// Verifies imported function names suppress the entire FID markup operation, including aliases and bookmarks.
/// The byte-identical fixture produces a genuine database match, so the assertions distinguish Ghidra's trusted
/// symbol guard from a false negative caused by a missing hash or database entry.
TEST(FunctionIdAnalyzerTest, SkipsMarkupWhenTrustedImportedSymbolExists) {
    auto context = load_fixture("function_id");
    context.options().seed_provider_functions = false;
    context.options().fid_database_paths = {std::filesystem::path(ANALYZER_FIXTURE_DIR) / "function_id" / "tests" /
                                            "data" / "test_function_id.fidb"};
    for (const auto& exported : context.image().exported_symbols()) {
        if (!exported.forwarded && context.image().is_executable(exported.address_va)) {
            static_cast<void>(context.disassemble_flow(exported.address_va));
            static_cast<void>(context.create_function(exported.address_va));
        }
    }
    constexpr Address entry = 0x140001000ULL;
    ASSERT_TRUE(context.add_symbol(
        SymbolRecord{entry, {}, "trusted_import_name", {}, "function", false, true, SymbolSource::imported}));
    ASSERT_TRUE(context.set_function_name(entry, "trusted_import_name", SymbolSource::imported));
    context.options().function_id_minimum_instructions = 4;

    CancellationToken cancellation;
    FunctionIdAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    EXPECT_TRUE(std::none_of(context.symbols().begin(), context.symbols().end(), [&](const SymbolRecord& symbol) {
        return symbol.address == entry && symbol.kind == "function_id";
    }));
    EXPECT_TRUE(std::none_of(context.bookmarks().begin(), context.bookmarks().end(), [&](const Bookmark& bookmark) {
        return bookmark.address == entry && bookmark.category == "Function ID Analyzer";
    }));
}

/// Verifies the explicit Ghidra override can attach FID output despite an imported symbol at the function entry.
/// This guards the opt-in option against default trusted-symbol suppression accidentally becoming unconditional.
TEST(FunctionIdAnalyzerTest, AppliesMarkupWhenAlwaysApplyFidLabelsIsEnabled) {
    auto context = load_fixture("function_id");
    context.options().seed_provider_functions = false;
    context.options().fid_database_paths = {std::filesystem::path(ANALYZER_FIXTURE_DIR) / "function_id" / "tests" /
                                            "data" / "test_function_id.fidb"};
    for (const auto& exported : context.image().exported_symbols()) {
        if (!exported.forwarded && context.image().is_executable(exported.address_va)) {
            static_cast<void>(context.disassemble_flow(exported.address_va));
            static_cast<void>(context.create_function(exported.address_va));
        }
    }
    constexpr Address entry = 0x140001000ULL;
    ASSERT_TRUE(context.add_symbol(
        SymbolRecord{entry, {}, "trusted_import_name", {}, "function", false, true, SymbolSource::imported}));
    ASSERT_TRUE(context.set_function_name(entry, "trusted_import_name", SymbolSource::imported));
    context.options().function_id_minimum_instructions = 4;
    context.options().function_id_always_apply_labels = true;

    CancellationToken cancellation;
    FunctionIdAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    EXPECT_TRUE(std::any_of(context.symbols().begin(), context.symbols().end(), [&](const SymbolRecord& symbol) {
        return symbol.address == entry && symbol.kind == "function_id" &&
               symbol.demangled_name == "known_library_function";
    }));
    EXPECT_TRUE(std::any_of(context.bookmarks().begin(), context.bookmarks().end(), [&](const Bookmark& bookmark) {
        return bookmark.address == entry && bookmark.category == "Function ID Analyzer";
    }));
}

/// Verifies the real database match is not applied to a thunk, matching ApplyFidEntriesCommand's explicit guard.
TEST(FunctionIdAnalyzerTest, SkipsThunkFunctions) {
    auto context = load_fixture("function_id");
    context.options().seed_provider_functions = false;
    context.options().fid_database_paths = {std::filesystem::path(ANALYZER_FIXTURE_DIR) / "function_id" / "tests" /
                                            "data" / "test_function_id.fidb"};
    for (const auto& exported : context.image().exported_symbols()) {
        if (!exported.forwarded && context.image().is_executable(exported.address_va)) {
            static_cast<void>(context.disassemble_flow(exported.address_va));
            static_cast<void>(context.create_function(exported.address_va));
        }
    }
    constexpr Address entry = 0x140001000ULL;
    const auto* original = context.function_at(entry);
    ASSERT_NE(original, nullptr);
    const std::string original_name = original->name;
    ASSERT_TRUE(context.set_function_thunk(entry, true));
    context.options().function_id_minimum_instructions = 4;

    CancellationToken cancellation;
    FunctionIdAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    const auto* function = context.function_at(entry);
    ASSERT_NE(function, nullptr);
    EXPECT_EQ(function->name, original_name);
    EXPECT_FALSE(std::any_of(context.bookmarks().begin(), context.bookmarks().end(), [](const Bookmark& bookmark) {
        return bookmark.address == entry && bookmark.category == "Function ID Analyzer";
    }));
}

/// Verifies the analyzer does not mutate state when the feature option is disabled.
TEST(FunctionIdAnalyzerTest, HonorsDisableOption) {
    auto context = load_fixture("function_id");
    context.options().function_id = false;
    CancellationToken cancellation;
    FunctionIdAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);
    EXPECT_TRUE(context.symbols().empty());
    EXPECT_TRUE(context.bookmarks().empty());
}

} // namespace
} // namespace recode::analyzer::tests
