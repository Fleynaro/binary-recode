// Module purpose: Verifies generated global declaration and type-token mapping over bounded source text.
module;

#include <gtest/gtest.h>

export module recode.services.source_materialization.tests.global_source_map_builder;

import recode.core;
import recode.services.source_materialization;
import std;

namespace recode::services::source_materialization::tests {
namespace core = recode::core;

TEST(GlobalSourceMapBuilder, MapsGlobalNameEditableTypeAndReferencedTypeThroughPointerArrayWrappers) {
    const core::GeneratedGlobalSymbol symbol{
        .id = "global.value", .name = "value", .type_id = "pointer", .space = "ram", .address = 0x1000U,
        .size = 4U, .namespace_name = "engine::api"};
    std::map<std::string, core::GeneratedGlobalSymbol> symbols{{symbol.id, symbol}};
    std::unordered_map<std::string, core::DataTypeDescriptor> types;
    types.emplace("pointer", core::DataTypeDescriptor{.id = "pointer", .kind = core::DataTypeKind::pointer,
                                                       .element_type = "array"});
    types.emplace("array", core::DataTypeDescriptor{.id = "array", .kind = core::DataTypeKind::array,
                                                     .element_type = "uint32"});
    types.emplace("uint32", core::DataTypeDescriptor{.id = "uint32", .name = "uint32_t",
                                                      .kind = core::DataTypeKind::unsigned_integer});
    const std::string source =
        "// <recode-global id=\"global.value\">\n"
        "namespace engine {\n"
        "namespace api {\n"
        "uint32_t value;\n"
        "} // namespace api\n"
        "} // namespace engine\n"
        "// </recode-global>\n";
    const core::SourceMaterializationSourceMapContext context{
        .file_id = "file.globals", .relative_path = "ghidra/globals.h", .file_generation = 7U};

    const auto mapped = GlobalSourceMapBuilder::map(
        source, context, [](std::string_view id) { return std::string{id}; },
        [&](std::string_view id) -> const core::GeneratedGlobalSymbol* {
            const auto selected = symbols.find(std::string{id});
            return selected == symbols.end() ? nullptr : std::addressof(selected->second);
        },
        [&](std::string_view id) -> const core::DataTypeDescriptor* {
            const auto selected = types.find(std::string{id});
            return selected == types.end() ? nullptr : std::addressof(selected->second);
        },
        [](const core::GeneratedGlobalSymbol& selected) { return selected.type_id; });

    ASSERT_TRUE(mapped.has_value());
    ASSERT_EQ(mapped->entries.size(), 3U);
    EXPECT_EQ(mapped->marker_count, 1U);
    EXPECT_EQ(mapped->type_lookup_count, 3U);
    const auto& global_name = mapped->entries[0].mapping;
    EXPECT_EQ(global_name.entity_kind, core::SourceMaterializationEntityKind::global);
    EXPECT_EQ(global_name.entity_id, "global.value");
    EXPECT_EQ(global_name.edit_target, "name");
    EXPECT_EQ(global_name.start_line, 3U);
    EXPECT_EQ(source.substr(source.find("value;"), 5U), "value");

    const auto& editable_type = mapped->entries[1];
    EXPECT_EQ(editable_type.mapping.entity_id, "global.value");
    EXPECT_EQ(editable_type.mapping.edit_target, "type");
    EXPECT_EQ(editable_type.declared_type_id, "pointer");
    EXPECT_EQ(editable_type.declared_type_kind, core::DataTypeKind::pointer);
    EXPECT_EQ(editable_type.mapping.start_column, 0U);
    EXPECT_EQ(editable_type.mapping.end_column, 8U);

    const auto& type_navigation = mapped->entries[2].mapping;
    EXPECT_EQ(type_navigation.entity_kind, core::SourceMaterializationEntityKind::data_type);
    EXPECT_EQ(type_navigation.entity_id, "uint32");
    EXPECT_EQ(type_navigation.referenced_type_id, "pointer");
    EXPECT_EQ(type_navigation.file_generation, 7U);
}

TEST(GlobalSourceMapBuilder, UsesPrimitiveFallbackAndSkipsMarkersWithoutSymbolsOrNewline) {
    const core::GeneratedGlobalSymbol symbol{
        .id = "global.byte", .name = "byte_value", .size = 1U};
    const std::map<std::string, core::GeneratedGlobalSymbol> symbols{{symbol.id, symbol}};
    const std::unordered_map<std::string, core::DataTypeDescriptor> types{
        {"type.uint1", core::DataTypeDescriptor{.id = "type.uint1", .name = "uint8_t",
                                                 .kind = core::DataTypeKind::unsigned_integer}}};
    const std::string source =
        "// <recode-global id=\"unknown\">\nuint8_t ignored;\n"
        "// <recode-global id=\"global.byte\">\nuint8_t byte_value;\n"
        "// <recode-global id=\"global.byte\">";
    const core::SourceMaterializationSourceMapContext context{
        .file_id = "file.globals", .relative_path = "ghidra/globals.h"};

    const auto mapped = GlobalSourceMapBuilder::map(
        source, context, [](std::string_view id) { return std::string{id}; },
        [&](std::string_view id) -> const core::GeneratedGlobalSymbol* {
            const auto selected = symbols.find(std::string{id});
            return selected == symbols.end() ? nullptr : std::addressof(selected->second);
        },
        [&](std::string_view id) -> const core::DataTypeDescriptor* {
            const auto selected = types.find(std::string{id});
            return selected == types.end() ? nullptr : std::addressof(selected->second);
        },
        [](const core::GeneratedGlobalSymbol& selected) { return selected.type_id; });

    ASSERT_TRUE(mapped.has_value());
    EXPECT_EQ(mapped->marker_count, 3U);
    ASSERT_EQ(mapped->entries.size(), 3U);
    EXPECT_EQ(mapped->entries[1].declared_type_id, "type.uint1");
    EXPECT_EQ(mapped->entries[1].declared_type_kind, core::DataTypeKind::unsigned_integer);
}

TEST(GlobalSourceMapBuilder, EnforcesSourceAndEntryBudgets) {
    const core::SourceMaterializationSourceMapContext context{
        .file_id = "file.globals", .relative_path = "ghidra/globals.h", .maximum_source_bytes = 8U};
    const auto valid = [](std::string_view id) { return std::string{id}; };
    const auto no_global = [](std::string_view) -> const core::GeneratedGlobalSymbol* { return nullptr; };
    const auto no_type = [](std::string_view) -> const core::DataTypeDescriptor* { return nullptr; };
    const auto no_override = [](const core::GeneratedGlobalSymbol& symbol) { return symbol.type_id; };
    const auto oversized = GlobalSourceMapBuilder::map("012345678", context, valid, no_global, no_type, no_override);
    ASSERT_FALSE(oversized.has_value());
    EXPECT_EQ(oversized.error().code, core::DiagnosticCode::invalid_argument);

    auto zero_entries = context;
    zero_entries.maximum_source_bytes = 16U;
    zero_entries.maximum_entries = 0U;
    const core::GeneratedGlobalSymbol symbol{.id = "g", .name = "global_name"};
    const auto exhausted = GlobalSourceMapBuilder::map(
        "// <recode-global id=\"g\">\nint global_name;\n", zero_entries, valid,
        [&](std::string_view) { return std::addressof(symbol); }, no_type, no_override);
    ASSERT_FALSE(exhausted.has_value());
    EXPECT_EQ(exhausted.error().code, core::DiagnosticCode::invalid_argument);
}

} // namespace recode::services::source_materialization::tests
