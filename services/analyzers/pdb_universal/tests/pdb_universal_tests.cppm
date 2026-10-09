// Module purpose: Validates the native PDB Universal reader and names-only application contract against a repository
// fixture, including malformed-input handling and the function/global records used by the analyzer.
module;

#include <gtest/gtest.h>

export module analyzer_pdb_universal_tests;

import analyzer_pdb_universal;
import analyzer_test_support;
import std;

namespace {

/// Returns the checked-in PDB fixture used to test MSF and CodeView parsing without depending on the process working
/// directory.
/// @return An absolute path to the analyzer's checked-in PDB fixture.
[[nodiscard]] std::filesystem::path fixture_path() {
    return std::filesystem::path(ANALYZER_FIXTURE_DIR) / "pdb_universal" / "tests" / "data" / "test_pdb_universal.pdb";
}

} // namespace

/// Verifies identity, named records, procedure symbols, and global data symbols from the real fixture.
TEST(PdbUniversal, ParsesSupportedMsfCodeViewRecords) {
    const auto parsed = recode::pdb::universal::PdbReader::parse(fixture_path());
    ASSERT_TRUE(parsed) << (parsed ? "" : parsed.error().message);
    EXPECT_EQ(parsed->identity.age, 12U);
    EXPECT_EQ(parsed->identity.guid_string(), "4d1a0d5b-567a-67c8-83ba-d3f22c4b9fbf");
    const auto record = std::find_if(parsed->types.begin(), parsed->types.end(),
                                     [](const auto& type) { return type.name == "PdbUniversalRecord"; });
    ASSERT_NE(record, parsed->types.end());
    EXPECT_EQ(record->kind, "struct");
    EXPECT_EQ(record->size, 24U);
    EXPECT_EQ(parsed->type_name(record->index), "PdbUniversalRecord");
    ASSERT_EQ(record->fields.size(), 3U);
    EXPECT_EQ(record->fields[0].first, "identifier");
    EXPECT_EQ(record->fields[1].first, "quantity");
    EXPECT_EQ(record->fields[2].first, "label");
    const auto function = std::find_if(parsed->symbols.begin(), parsed->symbols.end(),
                                       [](const auto& symbol) { return symbol.name == "pdb_universal_compute"; });
    ASSERT_NE(function, parsed->symbols.end());
    EXPECT_TRUE(function->function);
    EXPECT_EQ(function->section, 1U);
    EXPECT_EQ(function->offset, 0U);
    ASSERT_TRUE(parsed->procedure_signature(function->type_index));
    EXPECT_EQ(parsed->procedure_signature(function->type_index)->second.size(), 2U);
    const auto global = std::ranges::find(parsed->symbols, "pdb_universal_global", &recode::pdb::universal::PdbSymbol::name);
    ASSERT_NE(global, parsed->symbols.end());
    EXPECT_FALSE(global->function);
    EXPECT_TRUE(global->global);
    EXPECT_EQ(global->kind, "data");
    EXPECT_EQ(global->section, 3U);
    EXPECT_EQ(global->offset, 0U);
}

/// Verifies that LF_MFUNCTION records retain class receiver identity and explicit arguments for snapshot ABI recovery.
TEST(PdbUniversal, ParsesX64MemberFunctionAbiEvidence) {
    const auto parsed =
        recode::pdb::universal::PdbReader::parse(std::filesystem::path{ANALYZER_PDB_SNAPSHOT_FIXTURE_PATH});
    ASSERT_TRUE(parsed) << (parsed ? "" : parsed.error().message);
    const auto update_symbol = std::ranges::find_if(parsed->symbols, [](const auto& symbol) {
        return symbol.function && symbol.name == "engine::Player::update";
    });
    ASSERT_NE(update_symbol, parsed->symbols.end());
    const auto update = parsed->member_function_signature(update_symbol->type_index);
    ASSERT_TRUE(update);
    EXPECT_NE(update->class_type.find("Player"), std::string::npos);
    EXPECT_EQ(update->return_type, "int");
    ASSERT_EQ(update->parameter_types.size(), 1U);
    EXPECT_EQ(update->parameter_types.front(), "int");
    EXPECT_EQ(update->calling_convention, "__cdecl");
    EXPECT_FALSE(update->variadic);
    EXPECT_FALSE(update->has_this_adjustment);

    const auto kind_symbol = std::ranges::find_if(parsed->symbols, [](const auto& symbol) {
        return symbol.function && symbol.name == "engine::Player::kind";
    });
    ASSERT_NE(kind_symbol, parsed->symbols.end());
    const auto kind = parsed->member_function_signature(kind_symbol->type_index);
    ASSERT_TRUE(kind);
    EXPECT_NE(kind->return_type.find('*'), std::string::npos);
    EXPECT_TRUE(kind->parameter_types.empty());
}

/// Verifies ordinary exported callbacks keep explicit LF_PROCEDURE ABI data for indirect-call target recovery.
TEST(PdbUniversal, ParsesX64ProcedureAbiEvidence) {
    const auto parsed =
        recode::pdb::universal::PdbReader::parse(std::filesystem::path{ANALYZER_PDB_SNAPSHOT_FIXTURE_PATH});
    ASSERT_TRUE(parsed) << (parsed ? "" : parsed.error().message);

    for (const std::string_view callback_name : {"callback_add", "callback_rotate"}) {
        const auto symbol = std::ranges::find_if(parsed->symbols, [callback_name](const auto& candidate) {
            return candidate.function && candidate.name == callback_name;
        });
        ASSERT_NE(symbol, parsed->symbols.end()) << callback_name;
        const auto signature = parsed->procedure_abi_signature(symbol->type_index);
        ASSERT_TRUE(signature) << callback_name;
        EXPECT_EQ(signature->return_type, "unsigned int");
        ASSERT_EQ(signature->parameter_types.size(), 1U);
        EXPECT_EQ(signature->parameter_types.front(), "unsigned int");
        EXPECT_EQ(signature->calling_convention, "__cdecl");
        EXPECT_FALSE(signature->variadic);
    }
}

/// Verifies that malformed input fails with a diagnostic instead of being treated as a name-only PDB.
TEST(PdbUniversal, RejectsNonPdbInput) {
    const auto parsed = recode::pdb::universal::PdbReader::parse(
        std::filesystem::path(ANALYZER_FIXTURE_DIR) / "pdb_universal" / "tests" / "data" / "test_pdb_universal.cpp");
    ASSERT_FALSE(parsed);
    EXPECT_NE(parsed.error().message.find("not a Microsoft PDB"), std::string::npos);
}

/// Verifies that PDB application imports function and global names while leaving signatures and types untouched.
TEST(PdbUniversal, AppliesRecordsToAnalysisContext) {
    auto context = recode::analyzer::tests::load_fixture("pdb_universal");
    context.options().pdb_universal = true;
    context.options().pdb_path = fixture_path();
    recode::analyzer::PdbUniversalAnalyzer analyzer;
    recode::analyzer::CancellationToken cancellation;
    analyzer.analyze(context, {}, cancellation);
    const auto* function = context.function_at(0x140001000ULL);
    ASSERT_NE(function, nullptr);
    EXPECT_EQ(function->name, "pdb_universal_compute");
    EXPECT_TRUE(function->parameters.empty());
    EXPECT_TRUE(context.pdb_types().empty());
    const auto global = std::ranges::find_if(context.pdb_symbols(),
                                             [](const auto& symbol) { return symbol.name == "pdb_universal_global"; });
    ASSERT_NE(global, context.pdb_symbols().end());
    EXPECT_FALSE(global->function);
    EXPECT_EQ(global->address, 0x140003000ULL);
    ASSERT_FALSE(context.bookmarks().empty());
    EXPECT_NE(context.bookmarks().back().comment.find("PDB Loaded: 4d1a0d5b"), std::string::npos);
}

/// Verifies a focused procedure filter excludes unrelated code while preserving global PDB name records.
TEST(PdbUniversal, RestrictsProcedureCreationToSelectedRvas) {
    auto context = recode::analyzer::tests::load_fixture("pdb_universal");
    context.options().pdb_universal = true;
    context.options().pdb_path = fixture_path();
    context.options().pdb_function_rvas = {0x2000U};
    recode::analyzer::PdbUniversalAnalyzer analyzer;
    recode::analyzer::CancellationToken cancellation;
    analyzer.analyze(context, {}, cancellation);

    EXPECT_EQ(context.function_at(0x140001000ULL), nullptr);
    EXPECT_TRUE(std::ranges::any_of(context.pdb_symbols(), [](const auto& symbol) {
        return symbol.name == "pdb_universal_global" && !symbol.function;
    }));
}
