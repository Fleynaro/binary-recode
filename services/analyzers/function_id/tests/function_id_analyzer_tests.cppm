module;

#include <gtest/gtest.h>

export module function_id_analyzer_tests;

import analyzer_function_id;
import analyzer_test_support;
import std;

namespace recode::analyzer::tests {
namespace {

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
    EXPECT_EQ(progress.back().functions_examined, 1U);
    EXPECT_EQ(progress.back().phase, "affected function identification complete");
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
