// Module purpose: Verifies bounded generated-header marker scanning and stable member-order recovery.
module;

#include <gtest/gtest.h>

export module recode.services.source_materialization.tests.generated_source_layout_scanner;

import recode.core;
import recode.services.source_materialization;
import std;

namespace recode::services::source_materialization::tests {
namespace core = recode::core;

TEST(GeneratedSourceLayoutScanner, RecoversDeclarationIdsAndPhysicalMemberOrder) {
    std::istringstream input{
        "// <recode-function id=\"function.f\">\n"
        "void f() {}\n"
        "// </recode-function>\n"
        "// <recode-type id=\"type.a\">\n"
        "// descriptive comment\n"
        "struct A {};\n"
        "// </recode-type>\n"
        "// <recode-global id=\"global.x\">\n"
        "int x;\n"
        "// </recode-global>\n"};
    core::GeneratedSourceFile layout;
    layout.kind = core::GeneratedSourceFileKind::header;
    layout.members = {
        {core::GeneratedSourceEntityKind::global, "global.x", core::GeneratedSourceEntityRole::declaration},
        {core::GeneratedSourceEntityKind::data_type, "type.a", core::GeneratedSourceEntityRole::declaration},
        {core::GeneratedSourceEntityKind::function, "function.f", core::GeneratedSourceEntityRole::declaration},
    };
    const std::vector<std::string> unresolved_type_ids{"type.a", "type.missing"};

    const auto scan = GeneratedSourceLayoutScanner::scan_header(
        input, unresolved_type_ids, &layout, 1024U, 128U, 50'000U, 200'000U);

    ASSERT_TRUE(scan.has_value());
    ASSERT_EQ(scan->declared_type_ids, (std::vector<std::string>{"type.a"}));
    EXPECT_TRUE(scan->declaration_cacheable);
    EXPECT_EQ(scan->member_order, (std::vector<std::size_t>{2U, 1U, 0U}));
}

TEST(GeneratedSourceLayoutScanner, CommentsAndDirectivesDoNotCountAsTypeDeclarations) {
    std::istringstream input{
        "// <recode-type id=\"type.pointer\">\n"
        "// pointer comment only\n"
        "#if defined(FOO)\n"
        "// </recode-type>\n"
        "// <recode-type id=\"type.value\">\n"
        "#pragma once\n"
        "class Value {};\n"
        "// </recode-type>\n"};
    const std::vector<std::string> unresolved_type_ids{"type.pointer", "type.value"};

    const auto scan = GeneratedSourceLayoutScanner::scan_header(
        input, unresolved_type_ids, nullptr, 1024U, 128U, 1U, 200'000U);

    ASSERT_TRUE(scan.has_value());
    ASSERT_EQ(scan->declared_type_ids, (std::vector<std::string>{"type.value"}));
    EXPECT_TRUE(scan->declaration_cacheable);
}

TEST(GeneratedSourceLayoutScanner, MarksAnOversizedDeclarationSummaryAsNotCacheable) {
    std::istringstream input{
        "// <recode-type id=\"type.one\">\nclass One {};\n// </recode-type>\n"
        "// <recode-type id=\"type.two\">\nclass Two {};\n// </recode-type>\n"};
    const std::vector<std::string> unresolved_type_ids{"type.one", "type.two"};

    const auto scan = GeneratedSourceLayoutScanner::scan_header(
        input, unresolved_type_ids, nullptr, 1024U, 128U, 1U, 200'000U);

    ASSERT_TRUE(scan.has_value());
    EXPECT_EQ(scan->declared_type_ids.size(), 2U);
    EXPECT_FALSE(scan->declaration_cacheable);
}

TEST(GeneratedSourceLayoutScanner, RejectsByteLineAndLayoutBudgets) {
    const std::vector<std::string> no_types;
    std::istringstream oversized{"12345"};
    EXPECT_FALSE(GeneratedSourceLayoutScanner::scan_header(
                     oversized, no_types, nullptr, 4U, 10U, 10U, 10U)
                     .has_value());

    std::istringstream too_many_lines{"a\nb\nc\n"};
    EXPECT_FALSE(GeneratedSourceLayoutScanner::scan_header(
                     too_many_lines, no_types, nullptr, 16U, 2U, 10U, 10U)
                     .has_value());

    core::GeneratedSourceFile layout;
    layout.members.resize(2U);
    std::istringstream oversized_layout{};
    EXPECT_FALSE(GeneratedSourceLayoutScanner::scan_header(
                     oversized_layout, no_types, &layout, 16U, 2U, 10U, 1U)
                     .has_value());
}

TEST(GeneratedSourceLayoutScanner, ReadsOneBoundedFunctionMemberAndReturnsItsLineBase) {
    std::istringstream input{
        "// prelude\n"
        "// <recode-function id=\"function.f\">\n"
        "int target() { return 1; }\n"
        "// </recode-function>\n"
        "// unrelated tail\n"};

    const auto member = GeneratedSourceLayoutScanner::read_function_member(input, "function.f", 1024U, 32U);
    ASSERT_TRUE(member.has_value());
    EXPECT_EQ(member->line_offset, 2U);
    EXPECT_EQ(member->source, "int target() { return 1; }\n");

    std::istringstream line_input{
        "// prelude\n// <recode-function id=\"function.f\">\nint target() {}\n"};
    EXPECT_EQ(GeneratedSourceLayoutScanner::function_member_line_offset(line_input, "function.f", 1024U, 32U), 2U);
}

TEST(GeneratedSourceLayoutScanner, SelectsOnlyFunctionBlocksContainingRequestedLines) {
    std::istringstream input{
        "// prelude\n"
        "// <recode-function id=\"function.first\">\n"
        "int first() {\n"
        "    return 1;\n"
        "}\n"
        "// </recode-function>\n"
        "// separator\n"
        "// <recode-function id=\"function.second\">\n"
        "int second() { return 2; }\n"
        "// </recode-function>\n"};
    const std::array requested_lines{3U, 8U, 12U};

    const auto selection = GeneratedSourceLayoutScanner::functions_covering_source_lines(
        input, requested_lines, 1024U, 32U, 8U);

    ASSERT_TRUE(selection.has_value()) << selection.error().message;
    EXPECT_EQ(selection->function_ids, (std::vector<std::string>{"function.first", "function.second"}));
    EXPECT_EQ(selection->matched_line_count, 2U);
}

TEST(GeneratedSourceLayoutScanner, RejectsMalformedOrOutOfBudgetFunctionLineSelections) {
    const std::array requested_lines{1U};
    std::istringstream nested{
        "// <recode-function id=\"function.first\">\n"
        "// <recode-function id=\"function.second\">\n"
        "// </recode-function>\n"};
    EXPECT_FALSE(GeneratedSourceLayoutScanner::functions_covering_source_lines(
                     nested, requested_lines, 1024U, 32U, 8U)
                     .has_value());

    std::istringstream oversized{"12345"};
    EXPECT_FALSE(GeneratedSourceLayoutScanner::functions_covering_source_lines(
                     oversized, requested_lines, 4U, 32U, 8U)
                     .has_value());

    const std::array duplicate_lines{1U, 1U};
    std::istringstream empty{};
    EXPECT_FALSE(GeneratedSourceLayoutScanner::functions_covering_source_lines(
                     empty, duplicate_lines, 1024U, 32U, 8U)
                     .has_value());
}

TEST(GeneratedSourceLayoutScanner, AlignsToTheDefinitionInsteadOfARecursiveCall) {
    constexpr std::string_view source{
        "void caller() {\n"
        "    target();\n"
        "}\n"
        "int target(int value) { return value; }\n"};
    const auto expected_name_offset = source.find("target", source.find("int target"));
    EXPECT_EQ(GeneratedSourceLayoutScanner::find_function_definition_name(source, "target", 0U),
              expected_name_offset);

    std::istringstream published{
        "// common prelude\n"
        "// <recode-function id=\"function.target\">\n"
        "int target(int value) { return value; }\n"
        "// </recode-function>\n"};
    EXPECT_EQ(GeneratedSourceLayoutScanner::function_source_line_offset(
                  published, "function.target", "int target(int value) { return value; }\n", "target", 1024U, 32U),
              2U);
}

TEST(GeneratedSourceLayoutScanner, StopsWhenFunctionMemberExceedsItsByteBudget) {
    std::istringstream input{
        "// <recode-function id=\"function.f\">\n"
        "int target() { return 1; }\n"
        "// </recode-function>\n"};
    EXPECT_FALSE(GeneratedSourceLayoutScanner::read_function_member(input, "function.f", 16U, 32U).has_value());
}

} // namespace recode::services::source_materialization::tests
