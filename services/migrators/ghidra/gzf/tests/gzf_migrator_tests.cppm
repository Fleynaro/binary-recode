// Module purpose: This module verifies that GZF source selection rejects malformed containers before invoking Ghidra
// and accepts the checked-in packed Program used by migration integration coverage.
module;

#include <gtest/gtest.h>
#include <nlohmann/json.hpp>

export module recode.services.migrators.ghidra.gzf.tests;

import recode.services.migrators.ghidra.gzf.archive_reader;
import recode.services.migrators.ghidra.gzf.chained_buffer_reader;
import recode.services.migrators.ghidra.gzf.database_reader;
import recode.services.migrators.ghidra.gzf.bitfield_type_id;
import recode.services.migrators.ghidra.gzf.entity_extractor;
import recode.services.migrators.ghidra.gzf.dynamic_data_types;
import recode.services.migrators.ghidra.gzf.packed_item_reader;
import recode.services.migrators.ghidra.gzf.project_migrator;
import recode.services.migrators.ghidra.gzf.source_file_grouping;
import recode.core.dynamic_data_type;
import recode.core.contracts.migration;
import recode.observability.telemetry;
import std;

namespace recode::services::migrators::ghidra::gzf::tests {

namespace gzf = recode::services::migrators::ghidra::gzf;
namespace telemetry = recode::observability::telemetry;
namespace core = recode::core;

TEST(GzfProgramAddressDecoder, PreservesTypedNonMemoryAddressSpaces) {
    const std::vector<gzf::GzfDatabaseRecord> program_rows{
        {"Image Offset", R"([{"name":"Value","value":"140000000"}])"},
    };
    const std::vector<gzf::GzfDatabaseRecord> address_rows{
        {"0", R"([{"name":"Segment","value":0},{"name":"Space Name","value":"ram"},{"name":"Deleted","value":false}])"},
    };
    const auto decoder = gzf::GzfProgramAddressDecoder::create(program_rows, address_rows);
    ASSERT_TRUE(decoder);

    const auto stack_key = 0x40000000fffffff8ULL;
    const auto stack = decoder->decode_address(stack_key);
    EXPECT_EQ(gzf::GzfProgramAddressDecoder::decode_kind(stack_key), gzf::GzfAddressKind::stack);
    EXPECT_EQ(stack.space, "stack");
    EXPECT_EQ(stack.offset, static_cast<std::uint64_t>(static_cast<std::int64_t>(-8)));

    const auto register_key = 0x3000000300000010ULL;
    const auto register_address = decoder->decode_address(register_key);
    EXPECT_EQ(gzf::GzfProgramAddressDecoder::decode_kind(register_key), gzf::GzfAddressKind::register_location);
    EXPECT_EQ(register_address.space, "register_namespace_3");
    EXPECT_EQ(register_address.offset, 0x10U);

    const auto external_key = 0x5000000200001234ULL;
    const auto external = decoder->decode_address(external_key);
    EXPECT_EQ(gzf::GzfProgramAddressDecoder::decode_kind(external_key), gzf::GzfAddressKind::external);
    EXPECT_EQ(external.space, "external_namespace_2");
    EXPECT_EQ(external.offset, 0x1234U);

    const auto variable_key = 0x6000000000004321ULL;
    EXPECT_EQ(decoder->decode_address(variable_key).space, "variable");
    const auto hash_key = 0x7000123456789abcULL;
    const auto hash = decoder->decode_address(hash_key);
    EXPECT_EQ(hash.space, "hash");
    EXPECT_EQ(hash.offset, 0x000123456789abcULL);

    const auto opaque_key = 0x8000000000000042ULL;
    EXPECT_EQ(gzf::GzfProgramAddressDecoder::decode_kind(opaque_key), gzf::GzfAddressKind::opaque);
    EXPECT_EQ(decoder->decode_address(opaque_key).space, "ghidra-key");
}

/// Verifies the native provider registry resolves GZF dynamic datatypes through the shared domain contract.
TEST(GzfDynamicDataTypeTest, RegistryResolvesUnwindDialogMenuAndRichInstances) {
    const auto registry = gzf::dynamic_data_type_registry();
    ASSERT_NE(registry, nullptr);
    const core::DynamicDataTypeContext context{
        .data_type_id = "ghidra.type.fixture", .address_offset = 0x1000U, .architecture = "x86:LE:64",
        .big_endian = false, .maximum_component_nodes = 128U};

    const std::array unwind_bytes{std::uint8_t{0x01U}, std::uint8_t{0x04U}, std::uint8_t{0x01U},
                                  std::uint8_t{0x00U}, std::uint8_t{0x04U}, std::uint8_t{0x42U}};
    const auto unwind = registry->get_all_components(
        "ghidra.app.util.bin.format.pe.PEx64UnwindInfoDataType", context, unwind_bytes);
    ASSERT_TRUE(unwind) << unwind.error();
    EXPECT_EQ(unwind->display_name, "UNWIND_INFO");
    EXPECT_EQ(unwind->byte_length, 6U);
    const auto unwind_array = std::ranges::find(unwind->components, "UnwindCodes", &core::DynamicDataTypeComponent::name);
    ASSERT_NE(unwind_array, unwind->components.end());
    ASSERT_EQ(unwind_array->children.size(), 1U);
    EXPECT_EQ(unwind_array->children[0].children.size(), 3U);
    EXPECT_EQ(unwind_array->children[0].children[1].display_value, "UWOP_ALLOC_SMALL");
    EXPECT_EQ(unwind_array->children[0].children[2].display_value, "4");

    std::array<std::uint8_t, 24U> dialog_bytes{};
    const auto dialog = registry->get_all_components(
        "ghidra.program.model.data.DialogResourceDataType", context, dialog_bytes);
    ASSERT_TRUE(dialog) << dialog.error();
    EXPECT_EQ(dialog->display_name, "DialogResource");
    EXPECT_EQ(dialog->byte_length, dialog_bytes.size());
    ASSERT_EQ(dialog->components.size(), 4U);
    EXPECT_EQ(dialog->components.front().name, "Dialog Template Structure");
    EXPECT_EQ(dialog->components.front().children.size(), 7U);

    std::array<std::uint8_t, 32U> extended_dialog_bytes{};
    extended_dialog_bytes[0U] = 1U;
    extended_dialog_bytes[2U] = 0xffU;
    extended_dialog_bytes[3U] = 0xffU;
    const auto extended_dialog = registry->get_all_components(
        "ghidra.program.model.data.DialogResourceDataType", context, extended_dialog_bytes);
    ASSERT_TRUE(extended_dialog) << extended_dialog.error();
    EXPECT_EQ(extended_dialog->byte_length, extended_dialog_bytes.size());
    EXPECT_EQ(extended_dialog->components.front().name, "Dialog Template Structure (Extended)");
    EXPECT_EQ(extended_dialog->components.front().children.size(), 10U);

    const std::array menu_bytes{std::uint8_t{0U}, std::uint8_t{0U}, std::uint8_t{0U}, std::uint8_t{0U},
                                std::uint8_t{0x80U}, std::uint8_t{0U}, std::uint8_t{0U}, std::uint8_t{0U},
                                std::uint8_t{0U}, std::uint8_t{0U}};
    const auto menu = registry->get_all_components(
        "ghidra.program.model.data.MenuResourceDataType", context, menu_bytes);
    ASSERT_TRUE(menu) << menu.error();
    EXPECT_EQ(menu->display_name, "MenuResource");
    EXPECT_EQ(menu->byte_length, menu_bytes.size());
    ASSERT_EQ(menu->components.size(), 2U);
    EXPECT_EQ(menu->components[1].length, 6U);
    EXPECT_EQ(menu->components[1].children.size(), 2U);

    constexpr std::uint32_t mask{0xdeadbeefU};
    std::array<std::uint8_t, 32U> rich_bytes{};
    const auto write_u32 = [&](std::size_t offset, std::uint32_t value) {
        for (std::size_t index{}; index < 4U; ++index)
            rich_bytes[offset + index] = static_cast<std::uint8_t>(value >> (index * 8U));
    };
    write_u32(0U, 0x536e6144U ^ mask);
    write_u32(4U, mask);
    write_u32(8U, mask);
    write_u32(12U, mask);
    write_u32(16U, 0x12340056U);
    write_u32(20U, 7U);
    write_u32(24U, 0x68636952U);
    write_u32(28U, mask);
    const auto rich = registry->get_all_components(
        "ghidra.app.util.bin.format.pe.rich.PERichTableDataType", context, rich_bytes);
    ASSERT_TRUE(rich) << rich.error();
    EXPECT_EQ(rich->display_name, "RICH_HEADER");
    EXPECT_EQ(rich->byte_length, rich_bytes.size());
    const auto record = std::ranges::find(rich->components, "product_0", &core::DynamicDataTypeComponent::name);
    ASSERT_NE(record, rich->components.end());
    ASSERT_EQ(record->children.size(), 2U);
    EXPECT_EQ(record->children[0].children.size(), 2U);
}

/// Verifies native resource providers reject malformed samples before returning a partial component tree.
TEST(GzfDynamicDataTypeTest, ResourceProvidersRejectIncompleteAndInvalidHeaders) {
    const auto registry = gzf::dynamic_data_type_registry();
    const core::DynamicDataTypeContext context{
        .data_type_id = "ghidra.type.fixture", .address_offset = 0U, .architecture = "x86:LE:64",
        .big_endian = false, .maximum_component_nodes = 32U};
    const std::array short_dialog{std::uint8_t{0U}, std::uint8_t{0U}};
    EXPECT_FALSE(registry->get_all_components(
        "ghidra.program.model.data.DialogResourceDataType", context, short_dialog));
    const std::array invalid_menu{std::uint8_t{1U}, std::uint8_t{0U}, std::uint8_t{0U}, std::uint8_t{0U}};
    EXPECT_FALSE(registry->get_all_components(
        "ghidra.program.model.data.MenuResourceDataType", context, invalid_menu));
    const std::array invalid_rich{std::uint8_t{0U}, std::uint8_t{0U}, std::uint8_t{0U}, std::uint8_t{0U}};
    EXPECT_FALSE(registry->get_all_components(
        "ghidra.app.util.bin.format.pe.rich.PERichTableDataType", context, invalid_rich));
}

/// Verifies every public built-in Ghidra DynamicDataType class has a GZF provider registration.
TEST(GzfDynamicDataTypeTest, RegistryCoversAllBuiltInDynamicDataTypes) {
    const auto registry = gzf::dynamic_data_type_registry();
    ASSERT_NE(registry, nullptr);
    constexpr std::array provider_ids{
        std::string_view{"ghidra.program.model.data.BitmapResourceDataType"},
        std::string_view{"ghidra.program.model.data.IconResourceDataType"},
        std::string_view{"ghidra.program.model.data.IconMaskResourceDataType"},
        std::string_view{"ghidra.program.model.data.DialogResourceDataType"},
        std::string_view{"ghidra.program.model.data.MenuResourceDataType"},
        std::string_view{"ghidra.program.model.data.RepeatedStringDataType"},
        std::string_view{"ghidra.app.util.datatype.microsoft.WEVTResourceDataType"},
        std::string_view{"ghidra.app.util.datatype.microsoft.RTTI0DataType"},
        std::string_view{"ghidra.app.util.datatype.microsoft.RTTI1DataType"},
        std::string_view{"ghidra.app.util.datatype.microsoft.RTTI2DataType"},
        std::string_view{"ghidra.app.util.datatype.microsoft.RTTI3DataType"},
        std::string_view{"ghidra.app.util.datatype.microsoft.RTTI4DataType"},
        std::string_view{"ghidra.app.util.datatype.microsoft.MUIResourceDataType"},
        std::string_view{"ghidra.app.util.datatype.microsoft.GroupIconResourceDataType"},
        std::string_view{"ghidra.app.util.bin.format.pe.rich.PERichTableDataType"},
        std::string_view{"ghidra.app.util.bin.format.pe.PEx64UnwindInfoDataType"},
        std::string_view{"ghidra.app.util.bin.format.elf.AndroidElfRelocationTableDataType"},
    };
    for (const auto provider_id : provider_ids)
        EXPECT_NE(registry->find(provider_id), nullptr) << provider_id;
}

/// Verifies Android APS2 packed relocation groups become ordinary nested components, including signed LEB128 edges.
TEST(GzfDynamicDataTypeTest, AndroidAps2RelocationsResolveBoundedGroupsAndSignedLeb128) {
    const auto registry = gzf::dynamic_data_type_registry();
    const core::DynamicDataTypeContext context{
        .data_type_id = "ghidra.type.fixture", .address_offset = 0x1000U, .architecture = "ARM:LE:64:v8A",
        .big_endian = false, .maximum_component_nodes = 64U};
    const std::array<std::uint8_t, 10U> bytes{
        'A', 'P', 'S', '2', 1U, 0U, 1U, 0U, 5U, 0U,
    };
    const auto layout = registry->get_all_components(
        "ghidra.app.util.bin.format.elf.AndroidElfRelocationTableDataType", context, bytes);
    ASSERT_TRUE(layout) << layout.error();
    EXPECT_EQ(layout->byte_length, bytes.size());
    ASSERT_EQ(layout->components.size(), 4U);
    EXPECT_EQ(layout->components[0U].display_value, "APS2");
    EXPECT_EQ(layout->components[1U].display_value, "1");
    EXPECT_EQ(layout->components[3U].name, "reloc_group_0");
    ASSERT_EQ(layout->components[3U].children.size(), 4U);
    EXPECT_EQ(layout->components[3U].children[0U].name, "group_size");
    EXPECT_EQ(layout->components[3U].children[2U].name, "reloc_offset_0");
    EXPECT_EQ(layout->components[3U].children[2U].display_value, "5");
    EXPECT_EQ(layout->components[3U].children[3U].name, "reloc_info_0");

    // A ten-byte SLEB128 encodes INT64_MIN; the sign bit must survive the 64-bit boundary.
    std::array<std::uint8_t, 19U> minimum_value_bytes{
        'A', 'P', 'S', '2', 1U, 0U, 1U, 3U,
        0x80U, 0x80U, 0x80U, 0x80U, 0x80U, 0x80U, 0x80U, 0x80U, 0x80U, 0x7fU, 0U,
    };
    // The test stream contains only the fixed group delta; grouped info and offset omit per-relocation values.
    const auto minimum_value = registry->get_all_components(
        "ghidra.app.util.bin.format.elf.AndroidElfRelocationTableDataType", context,
        minimum_value_bytes);
    ASSERT_TRUE(minimum_value) << minimum_value.error();
    ASSERT_EQ(minimum_value->components.size(), 4U);
    ASSERT_EQ(minimum_value->components[3U].children.size(), 4U);
    EXPECT_EQ(minimum_value->components[3U].children[2U].display_value,
              "-9223372036854775808");
}

/// Verifies UNWIND_INFO chooses the handler and chained-function tails from per-instance flags.
TEST(GzfDynamicDataTypeTest, UnwindProviderResolvesOptionalHandlerAndChainedTails) {
    const auto registry = gzf::dynamic_data_type_registry();
    const core::DynamicDataTypeContext context{
        .data_type_id = "ghidra.type.fixture", .address_offset = 0x2000U, .architecture = "x86:LE:64",
        .big_endian = false, .maximum_component_nodes = 32U};
    const std::array handler_bytes{std::uint8_t{0x11U}, std::uint8_t{0U}, std::uint8_t{0U}, std::uint8_t{0U},
                                   std::uint8_t{0x78U}, std::uint8_t{0x56U}, std::uint8_t{0x34U}, std::uint8_t{0x12U}};
    const auto handler = registry->get_all_components(
        "ghidra.app.util.bin.format.pe.PEx64UnwindInfoDataType", context, handler_bytes);
    ASSERT_TRUE(handler) << handler.error();
    EXPECT_EQ(handler->byte_length, 8U);
    EXPECT_EQ(handler->components[6U].name, "ExceptionHandler");
    EXPECT_EQ(handler->components[6U].display_value, "0x12345678");
    EXPECT_EQ(handler->components[7U].name, "ExceptionData");
    EXPECT_EQ(handler->components[7U].length, 0U);

    const std::array chain_bytes{std::uint8_t{0x21U}, std::uint8_t{0U}, std::uint8_t{0U}, std::uint8_t{0U},
                                 std::uint8_t{0x00U}, std::uint8_t{0x10U}, std::uint8_t{0x40U}, std::uint8_t{0x01U},
                                 std::uint8_t{0x20U}, std::uint8_t{0x10U}, std::uint8_t{0x40U}, std::uint8_t{0x01U},
                                 std::uint8_t{0x30U}, std::uint8_t{0x10U}, std::uint8_t{0x40U}, std::uint8_t{0x01U}};
    const auto chained = registry->get_all_components(
        "ghidra.app.util.bin.format.pe.PEx64UnwindInfoDataType", context, chain_bytes);
    ASSERT_TRUE(chained) << chained.error();
    EXPECT_EQ(chained->byte_length, 16U);
    EXPECT_EQ(chained->components[6U].name, "FunctionStartAddress");
    EXPECT_EQ(chained->components[8U].name, "FunctionUnwindInfoAddress");
    EXPECT_FALSE(registry->get_all_components(
        "ghidra.app.util.bin.format.pe.PEx64UnwindInfoDataType", context,
        std::span<const std::uint8_t>{handler_bytes}.first(7U)));
}

/// Verifies one generic lowerer converts nested and repeated provider components to ordinary descriptors.
TEST(GzfDynamicDataTypeTest, MaterializesPerInstanceLayoutsAsOrdinaryTypes) {
    const core::DynamicDataTypeComponent version{
        .id = "version", .name = "Version", .type_id = "type.uint1", .type_name = "byte",
        .offset = 0U, .length = 1U};
    const core::DynamicDataTypeComponent flags{
        .id = "flags", .name = "Flags", .type_id = "type.uint1", .type_name = "byte",
        .offset = 1U, .length = 1U, .bit_offset = 3U, .bit_size = 5U};
    const core::DynamicDataTypeComponent header{
        .id = "header", .name = "Header", .type_id = "ghidra.runtime.header", .type_name = "Header",
        .offset = 0U, .length = 2U, .children = {version, flags}};
    const core::DynamicDataTypeComponent first_code{
        .id = "code-0", .name = "[0]", .type_id = "ghidra.runtime.code", .type_name = "Code",
        .offset = 0U, .length = 2U, .children = {version, flags}};
    const core::DynamicDataTypeComponent second_code{
        .id = "code-1", .name = "[1]", .type_id = "ghidra.runtime.code", .type_name = "Code",
        .offset = 2U, .length = 2U, .children = {version, flags}};
    const core::DynamicDataTypeComponent codes{
        .id = "codes", .name = "Codes", .type_id = "ghidra.runtime.code[]", .type_name = "Code[]",
        .offset = 2U, .length = 4U, .children = {first_code, second_code}};
    const core::DynamicDataTypeLayout layout{
        .display_name = "Fixture", .byte_length = 6U, .alignment = 1U, .components = {header, codes}};
    const auto materialized = gzf::materialize_dynamic_data_type_layout(
        layout, "ghidra.dynamic.instance.7.1400", "Fixture_1400");
    ASSERT_TRUE(materialized) << materialized.error();
    EXPECT_EQ(materialized->root.kind, core::DataTypeKind::structure);
    EXPECT_EQ(materialized->root.name, "Fixture_1400");
    EXPECT_EQ(materialized->root.size, 6U);
    ASSERT_EQ(materialized->root.fields.size(), 2U);
    EXPECT_EQ(materialized->root.fields[0].name, "Header");
    EXPECT_EQ(materialized->root.fields[1].name, "Codes");
    ASSERT_EQ(materialized->supporting_types.size(), 2U);
    const auto nested = std::ranges::find(materialized->supporting_types, core::DataTypeKind::structure,
                                          &core::DataTypeDescriptor::kind);
    ASSERT_NE(nested, materialized->supporting_types.end());
    ASSERT_EQ(nested->fields.size(), 2U);
    EXPECT_EQ(nested->fields[1].bit_offset, 3U);
    EXPECT_EQ(nested->fields[1].bit_size, 5U);
    const auto array = std::ranges::find(materialized->supporting_types, core::DataTypeKind::array,
                                         &core::DataTypeDescriptor::kind);
    ASSERT_NE(array, materialized->supporting_types.end());
    EXPECT_EQ(array->element_count, 2U);
    EXPECT_EQ(array->size, 4U);
    EXPECT_EQ(array->element_type, nested->id);

    auto truncated = layout;
    truncated.components_truncated = true;
    EXPECT_FALSE(gzf::materialize_dynamic_data_type_layout(truncated, "ghidra.dynamic.truncated", "Truncated"));
}

/// Verifies common fixed prefixes and equal nested layouts are shared without baking in a provider-specific type.
TEST(GzfDynamicDataTypeTest, InternsRepeatedLayoutsAndFactorsArrayPrefixesGenerically) {
    const auto bitfield = [](std::string id, std::string name, std::uint32_t offset,
                             std::uint32_t bit_offset, std::uint32_t bit_size) {
        return core::DynamicDataTypeComponent{
            .id = std::move(id), .name = std::move(name), .type_id = "type.uint1", .type_name = "byte",
            .offset = offset, .length = 1U, .bit_offset = bit_offset, .bit_size = bit_size,
        };
    };
    const std::vector<core::DynamicDataTypeComponent> header_fields{
        bitfield("version", "Version", 0U, 0U, 3U),
        bitfield("flags", "Flags", 0U, 3U, 5U),
        {.id = "prolog", .name = "SizeOfProlog", .type_id = "type.uint1", .type_name = "byte",
         .offset = 1U, .length = 1U},
        {.id = "count", .name = "CountOfUnwindCodes", .type_id = "type.uint1", .type_name = "byte",
         .offset = 2U, .length = 1U},
        bitfield("register", "FrameRegister", 3U, 0U, 4U),
        bitfield("frame", "FrameOffset", 3U, 4U, 4U),
    };
    const std::vector<core::DynamicDataTypeComponent> code_fields{
        {.id = "code-offset", .name = "OffsetInProlog", .type_id = "type.uint1", .type_name = "byte",
         .offset = 0U, .length = 1U},
        bitfield("opcode", "UnwindOpCode", 1U, 0U, 4U),
        bitfield("opinfo", "UnwindOpInfo", 1U, 4U, 4U),
    };
    const core::DynamicDataTypeComponent first_code{
        .id = "code-0", .name = "[0]", .type_id = "ghidra.runtime.code", .type_name = "Code",
        .offset = 0U, .length = 2U, .children = code_fields};
    const core::DynamicDataTypeComponent second_code{
        .id = "code-1", .name = "[1]", .type_id = "ghidra.runtime.code", .type_name = "Code",
        .offset = 2U, .length = 2U, .children = code_fields};
    const core::DynamicDataTypeComponent codes{
        .id = "codes", .name = "UnwindCodes", .type_id = "ghidra.runtime.code[]", .type_name = "Code[]",
        .offset = 4U, .length = 4U, .children = {first_code, second_code}};
    const core::DynamicDataTypeLayout layout{
        .display_name = "SamplePacket", .byte_length = 8U, .alignment = 1U,
        .components = [&] {
            auto components = header_fields;
            components.push_back(codes);
            return components;
        }(),
    };

    const auto first = gzf::materialize_dynamic_data_type_layout(
        layout, "ghidra.dynamic.instance.1.1000", "SamplePacket_1000", {}, "sample.dynamic", "SamplePacket");
    const auto second = gzf::materialize_dynamic_data_type_layout(
        layout, "ghidra.dynamic.instance.1.2000", "SamplePacket_2000", {}, "sample.dynamic", "SamplePacket");
    ASSERT_TRUE(first) << first.error();
    ASSERT_TRUE(second) << second.error();
    ASSERT_EQ(first->root.fields.size(), 2U);
    EXPECT_EQ(first->root.fields[0].name, "Header");
    EXPECT_EQ(first->root.fields[0].offset, 0U);
    EXPECT_EQ(first->root.fields[0].length, 4U);
    EXPECT_EQ(first->root.fields[1].name, "UnwindCodes");
    EXPECT_EQ(first->root.fields[1].offset, 4U);
    ASSERT_EQ(first->supporting_types.size(), 3U);
    ASSERT_EQ(second->supporting_types.size(), first->supporting_types.size());

    const auto header = std::ranges::find(first->supporting_types, first->root.fields[0].type_id,
                                          &core::DataTypeDescriptor::id);
    ASSERT_NE(header, first->supporting_types.end());
    ASSERT_EQ(header->fields.size(), 6U);
    EXPECT_EQ(header->fields[0].name, "Version");
    EXPECT_EQ(header->fields[1].bit_offset, 3U);
    EXPECT_EQ(header->fields[1].bit_size, 5U);
    EXPECT_EQ(header->fields[4].bit_size, 4U);
    EXPECT_EQ(header->fields[5].bit_offset, 4U);

    const auto array = std::ranges::find(first->supporting_types, core::DataTypeKind::array,
                                         &core::DataTypeDescriptor::kind);
    ASSERT_NE(array, first->supporting_types.end());
    const auto element = std::ranges::find(first->supporting_types, array->element_type,
                                           &core::DataTypeDescriptor::id);
    ASSERT_NE(element, first->supporting_types.end());
    EXPECT_EQ(element->size, 2U);
    EXPECT_EQ(element->name, "SamplePacket_UnwindCodes_element");

    std::vector<std::string> first_supporting_ids;
    std::vector<std::string> second_supporting_ids;
    for (const auto& type : first->supporting_types)
        first_supporting_ids.push_back(type.id);
    for (const auto& type : second->supporting_types)
        second_supporting_ids.push_back(type.id);
    std::ranges::sort(first_supporting_ids);
    std::ranges::sort(second_supporting_ids);
    EXPECT_EQ(first_supporting_ids, second_supporting_ids);
    EXPECT_NE(first->root.id, second->root.id);
}

/// Verifies equal parent layouts share identity when equivalent nested structures have different source IDs and roles.
TEST(GzfDynamicDataTypeTest, DeduplicatesEquivalentNestedStructuresAcrossComponentRoles) {
    const auto make_layout = [](std::string product_role, std::string source_type_id) {
        core::DynamicDataTypeComponent signature{
            .id = source_type_id + ".signature",
            .name = "signature",
            .type_id = "type.uint4",
            .type_name = "dword",
            .offset = 0U,
            .length = 4U,
        };
        core::DynamicDataTypeComponent product_info{
            .id = source_type_id + ".product-info",
            .name = "productInfo",
            .type_id = source_type_id + ".product-info-type",
            .type_name = source_type_id + "_ProductInfo",
            .offset = 0U,
            .length = 4U,
            .children = {std::move(signature)},
        };
        core::DynamicDataTypeComponent object_count{
            .id = source_type_id + ".object-count",
            .name = "objectCount",
            .type_id = "type.uint1",
            .type_name = "byte",
            .offset = 4U,
            .length = 4U,
        };
        core::DynamicDataTypeComponent element{
            .id = source_type_id + ".element",
            .name = "[0]",
            .type_id = source_type_id,
            .type_name = "Product",
            .offset = 0U,
            .length = 8U,
            .children = {std::move(product_info), std::move(object_count)},
        };
        core::DynamicDataTypeComponent products{
            .id = source_type_id + ".array",
            .name = std::move(product_role),
            .type_id = source_type_id + "[]",
            .type_name = "Product[]",
            .offset = 0U,
            .length = 8U,
            .children = {std::move(element)},
        };
        return core::DynamicDataTypeLayout{
            .display_name = "IMAGE_RICH_HEADER",
            .byte_length = 8U,
            .alignment = 1U,
            .components = {std::move(products)},
        };
    };

    const auto first = gzf::materialize_dynamic_data_type_layout(
        make_layout("product_11", "ghidra.rich.product.11"), "ghidra.dynamic.instance.rich.1000",
        "IMAGE_RICH_HEADER_1000", {}, "ghidra.rich.family", "IMAGE_RICH_HEADER");
    const auto second = gzf::materialize_dynamic_data_type_layout(
        make_layout("product_12", "ghidra.rich.product.12"), "ghidra.dynamic.instance.rich.2000",
        "IMAGE_RICH_HEADER_2000", {}, "ghidra.rich.family", "IMAGE_RICH_HEADER");
    ASSERT_TRUE(first) << first.error();
    ASSERT_TRUE(second) << second.error();
    ASSERT_EQ(first->supporting_types.size(), 4U);
    ASSERT_EQ(second->supporting_types.size(), first->supporting_types.size());

    const auto first_element = std::ranges::find_if(first->supporting_types, [](const auto& type) {
        return type.kind == core::DataTypeKind::structure && type.size == 8U;
    });
    const auto second_element = std::ranges::find_if(second->supporting_types, [](const auto& type) {
        return type.kind == core::DataTypeKind::structure && type.size == 8U;
    });
    ASSERT_NE(first_element, first->supporting_types.end());
    ASSERT_NE(second_element, second->supporting_types.end());
    EXPECT_EQ(first_element->id, second_element->id);
    EXPECT_EQ(first_element->name, "IMAGE_RICH_HEADER_product_11_element");
    ASSERT_EQ(first_element->fields.size(), 2U);
    ASSERT_EQ(second_element->fields.size(), 2U);
    EXPECT_EQ(first_element->fields[0].type_id, second_element->fields[0].type_id);
    EXPECT_EQ(first_element->fields[1].type_id, second_element->fields[1].type_id);
    EXPECT_EQ(first->root.fields[0].type_id, second->root.fields[0].type_id);
    EXPECT_NE(first->root.id, second->root.id);
}

/// Verifies readable names stay unsuffixed unless distinct descriptors really compete for one C++ identifier.
TEST(GzfDynamicDataTypeTest, AddsReadableLayoutOrdinalOnlyOnNameCollision) {
    gzf::GzfDynamicTypeNameAllocator names;
    EXPECT_EQ(names.allocate("IMAGE_RICH_HEADER_product"), "IMAGE_RICH_HEADER_product");
    EXPECT_EQ(names.allocate("IMAGE_RICH_HEADER_product"), "IMAGE_RICH_HEADER_product_layout2");
    EXPECT_EQ(names.allocate("IMAGE_RICH_HEADER_product"), "IMAGE_RICH_HEADER_product_layout3");
    EXPECT_EQ(names.allocate("IMAGE_RICH_HEADER_product_layout2"), "IMAGE_RICH_HEADER_product_layout2_type");
}

/// Verifies per-instance role collisions are not assigned an ordinal before the file-scoped allocator sees them.
TEST(GzfDynamicDataTypeTest, DefersInternedLayoutNamesUntilFileScopeAllocation) {
    const auto make_array = [](std::string id, std::uint32_t offset, std::uint32_t length) {
        core::DynamicDataTypeComponent payload{
            .id = id + ".payload",
            .name = "payload",
            .type_id = "type.uint1",
            .type_name = "byte",
            .offset = 0U,
            .length = length,
        };
        core::DynamicDataTypeComponent element{
            .id = id + ".element",
            .name = "[0]",
            .type_id = id + ".element-type",
            .type_name = "Element",
            .offset = 0U,
            .length = length,
            .children = {std::move(payload)},
        };
        return core::DynamicDataTypeComponent{
            .id = id,
            .name = "RepeatedRole",
            .type_id = id + "[]",
            .type_name = "Element[]",
            .offset = offset,
            .length = length,
            .children = {std::move(element)},
        };
    };
    const core::DynamicDataTypeLayout layout{
        .display_name = "Fixture",
        .byte_length = 5U,
        .alignment = 1U,
        .components = {make_array("first", 0U, 2U), make_array("second", 2U, 3U)},
    };

    const auto materialized = gzf::materialize_dynamic_data_type_layout(
        layout, "ghidra.dynamic.instance.fixture.1000", "Fixture_1000", {}, "fixture.family", "Fixture", true);
    ASSERT_TRUE(materialized) << materialized.error();
    const auto repeated_types = std::ranges::count_if(materialized->supporting_types, [](const auto& type) {
        return type.name.find("Fixture_RepeatedRole") == 0U;
    });
    EXPECT_EQ(repeated_types, 4U);

    gzf::GzfDynamicTypeNameAllocator file_names;
    std::vector<std::string> emitted_names;
    for (const auto& type : materialized->supporting_types)
        emitted_names.push_back(file_names.allocate(type.name));
    EXPECT_EQ(std::ranges::count(emitted_names, "Fixture_RepeatedRole_element"), 1U);
    EXPECT_EQ(std::ranges::count(emitted_names, "Fixture_RepeatedRole_element_layout2"), 1U);
    EXPECT_EQ(std::ranges::count(emitted_names, "Fixture_RepeatedRole_array"), 1U);
    EXPECT_EQ(std::ranges::count(emitted_names, "Fixture_RepeatedRole_array_layout2"), 1U);
}

/// Verifies cross-instance descriptor interning reserves one bounded provider layout before reaching its cap.
TEST(GzfDynamicDataTypeTest, BoundsCrossInstanceLayoutInterningIndex) {
    constexpr auto reserve_per_instance = gzf::maximum_gzf_dynamic_supporting_layouts_per_instance;
    constexpr auto maximum = gzf::maximum_gzf_dynamic_supporting_layouts;
    EXPECT_EQ(reserve_per_instance, core::maximum_dynamic_data_type_component_nodes * 2U + 1U);
    EXPECT_TRUE(gzf::gzf_dynamic_interning_budget_available(0U));
    EXPECT_TRUE(gzf::gzf_dynamic_interning_budget_available(maximum - reserve_per_instance));
    EXPECT_FALSE(gzf::gzf_dynamic_interning_budget_available(maximum - reserve_per_instance + 1U));
    EXPECT_FALSE(gzf::gzf_dynamic_interning_budget_available(maximum));
}

/// Verifies the migration's source switch defaults to ordinary per-instance materialization.
TEST(GzfDynamicDataTypeTest, DynamicPreservationIsExplicitAndDefaultsOff) {
    EXPECT_FALSE(gzf::GzfProjectMigrationOptions{}.preserve_dynamic_data_types);
    EXPECT_TRUE(gzf::GzfProjectMigrationOptions{.preserve_dynamic_data_types = true}.preserve_dynamic_data_types);
}

/// Verifies Ghidra's encoded bitfield IDs retain ranges and resolve their original base-type table identity.
TEST(GzfBitfieldTypeIdTest, DecodesBitRangesAndBaseTypeTables) {
    struct ExpectedBitfield final {
        std::uint64_t source_id;
        std::uint8_t bit_offset;
        std::uint8_t bit_size;
    };
    constexpr std::array packet_control_fields{
        ExpectedBitfield{648518348327354369ULL, 0U, 1U},
        ExpectedBitfield{648518348327354627ULL, 1U, 3U},
        ExpectedBitfield{648518348327355396ULL, 4U, 4U},
        ExpectedBitfield{648518348327354376ULL, 0U, 8U},
    };
    for (const auto& expected : packet_control_fields) {
        const auto decoded = gzf::decode_gzf_bitfield_type_id(expected.source_id);
        ASSERT_TRUE(decoded.has_value()) << expected.source_id;
        EXPECT_EQ(decoded->base_type_kind, gzf::GzfBitfieldBaseTypeKind::integer);
        EXPECT_EQ(decoded->base_type_index, 118U);
        EXPECT_EQ(decoded->bit_offset, expected.bit_offset);
        EXPECT_EQ(decoded->bit_size, expected.bit_size);
        ASSERT_TRUE(decoded->source_base_type_id().has_value());
        EXPECT_EQ(*decoded->source_base_type_id(), 118U);
    }

    constexpr std::uint64_t typedef_id = (9ULL << 56U) | (42ULL << 24U) | (32ULL << 16U) | 3ULL;
    const auto decoded_typedef = gzf::decode_gzf_bitfield_type_id(typedef_id);
    ASSERT_TRUE(decoded_typedef.has_value());
    EXPECT_EQ(decoded_typedef->source_base_type_id(), (5ULL << 56U) | 42ULL);

    constexpr std::uint64_t enum_id = (9ULL << 56U) | (55ULL << 24U) | (64ULL << 16U) | 3ULL;
    const auto decoded_enum = gzf::decode_gzf_bitfield_type_id(enum_id);
    ASSERT_TRUE(decoded_enum.has_value());
    EXPECT_EQ(decoded_enum->source_base_type_id(), (8ULL << 56U) | 55ULL);

    EXPECT_FALSE(gzf::decode_gzf_bitfield_type_id(72057594037928002ULL).has_value());
}

/// Extracts a single decoded schema field for test-side checks of Ghidra's stored-record joins.
/// @param fields_json JSON array emitted by the native record reader for one source row.
/// @param field_name Persisted field name as defined by the row's MasterTable schema.
/// @return Scalar field value, null for a sparse value, or an empty JSON value when the field is absent.
[[nodiscard]] nlohmann::json field_value(std::string_view fields_json, std::string_view field_name) {
    const auto fields = nlohmann::json::parse(fields_json, nullptr, false);
    if (!fields.is_array())
        return nullptr;
    for (const auto& field : fields) {
        if (field.value("name", std::string{}) != field_name)
            continue;
        const auto value = field.value("value", nlohmann::json{});
        return value.is_array() && !value.empty() ? value.front() : value;
    }
    return nullptr;
}

/// Adds record provenance when a fixture exposes malformed or missing JSON payload text.
/// @param json_text JSON returned by the native GZF extractor or record reader.
/// @param context Table/key or entity identity used to locate the malformed fixture row.
/// @return Parsed JSON value, or the original parser diagnostic prefixed with its source context.
[[nodiscard]] nlohmann::json parse_json_with_context(std::string_view json_text, std::string_view context) {
    try {
        return nlohmann::json::parse(json_text);
    } catch (const std::exception& error) {
        throw std::runtime_error("Failed to parse " + std::string{context} + ": " + error.what());
    }
}

/// Owns isolated temporary GZF fixtures so malformed-input checks never edit the checked-in archive.
class GzfArchiveReaderTest : public ::testing::Test {
protected:
    /// Owns one unique output file and removes it even when a fatal test assertion exits early.
    class TemporaryFile final {
    public:
        /// Retains a new test-owned output path.
        /// @param path Unique path that this test may create and remove.
        explicit TemporaryFile(std::filesystem::path path) : path_(std::move(path)) {}

        /// Removes only this fixture's output so test failures do not leave temporary database files behind.
        ~TemporaryFile() {
            std::error_code error;
            std::filesystem::remove(path_, error);
        }

        /// Returns the owned path passed to native GZF extraction.
        /// @return Unique temporary `.gbf` destination.
        [[nodiscard]] const std::filesystem::path& path() const noexcept {
            return path_;
        }

    private:
        /// Unique test-created path removed at fixture scope exit.
        std::filesystem::path path_;
    };

    /// Creates a unique test-owned file path under the operating-system temporary directory.
    /// @param suffix Filename suffix that selects the intended format-validation branch.
    /// @return A path that does not exist yet and is owned by this fixture.
    [[nodiscard]] std::filesystem::path temporary_path(std::string_view suffix) const {
        const auto id = std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
        return std::filesystem::temp_directory_path() / ("recode-gzf-" + id + std::string{suffix});
    }
};

TEST(GzfSourceFileGroupingTest, GroupsByFullNamespaceAndBoundsLargeNamespaceHeaders) {
    EXPECT_EQ(gzf::GzfSourceFileGrouping::root_key("", "Composite Data Types"), "namespace:_global");
    const auto transaction = gzf::GzfSourceFileGrouping::assign(
        "ClassDataTypes::BuyVehicleGameTransactionHttpTask", "Function Definitions", "42", 1U);
    EXPECT_EQ(transaction.category_path, "ClassDataTypes::BuyVehicleGameTransactionHttpTask");
    EXPECT_EQ(transaction.file_stem, "BuyVehicleGameTransactionHttpTask");
    EXPECT_EQ(transaction.key, "namespace:ClassDataTypes::BuyVehicleGameTransactionHttpTask");
    EXPECT_NE(gzf::GzfSourceFileGrouping::root_key(
                  "ClassDataTypes::CAgitatedConditionIsAgitatorArmed", "Composite Data Types"),
              gzf::GzfSourceFileGrouping::root_key(
                  "ClassDataTypes::CAgitatedConditionIsAgitatorArmed::Tunables", "Composite Data Types"));

    // A genuinely large single namespace remains bounded without reverting to unrelated top-level source_### files.
    constexpr std::uint64_t gta_type_count{42'427U};
    const auto shard_count = gzf::GzfSourceFileGrouping::shard_count_for(gta_type_count);
    EXPECT_EQ(shard_count, 83U);
    std::vector<std::uint16_t> first_allocation(shard_count);
    std::vector<std::uint16_t> second_allocation(shard_count);
    std::set<std::string> occupied_shards;
    for (std::uint64_t type_id{}; type_id < gta_type_count; ++type_id) {
        constexpr std::string_view category{"ClassDataTypes"};
        const auto source_key = std::to_string(type_id);
        const auto group = gzf::GzfSourceFileGrouping::assign(
            category, "Composite Data Types", source_key, shard_count, first_allocation);
        const auto repeated = gzf::GzfSourceFileGrouping::assign(
            category, "Composite Data Types", source_key, shard_count, second_allocation);
        EXPECT_EQ(group.category_path, category);
        EXPECT_TRUE(group.file_stem.starts_with("part_"));
        EXPECT_EQ(group.key, repeated.key);
        occupied_shards.emplace(group.key);
    }
    EXPECT_EQ(occupied_shards.size(), shard_count);
    EXPECT_EQ(std::accumulate(first_allocation.begin(), first_allocation.end(), std::uint64_t{}), gta_type_count);
    EXPECT_EQ(*std::ranges::max_element(first_allocation), gzf::GzfSourceFileGrouping::maximum_members_per_file);
    EXPECT_TRUE(std::ranges::equal(first_allocation, second_allocation));
}

/// Verifies prefix support comes from declaration/entity records rather than field type wrappers or scope labels.
TEST(GzfSourceFileGroupingTest, NamespaceInferenceCountsOnlyIndependentEntities) {
    EXPECT_TRUE(gzf::GzfSourceFileGrouping::is_namespace_inference_type_table("Composite Data Types"));
    EXPECT_TRUE(gzf::GzfSourceFileGrouping::is_namespace_inference_type_table("Typedefs"));
    EXPECT_TRUE(gzf::GzfSourceFileGrouping::is_namespace_inference_type_table("Function Definitions"));
    EXPECT_TRUE(gzf::GzfSourceFileGrouping::is_namespace_inference_type_table("Enumeration Data Types"));
    EXPECT_FALSE(gzf::GzfSourceFileGrouping::is_namespace_inference_type_table("Built-in datatypes"));
    EXPECT_FALSE(gzf::GzfSourceFileGrouping::is_namespace_inference_type_table("Arrays"));
    EXPECT_FALSE(gzf::GzfSourceFileGrouping::is_namespace_inference_type_table("Pointers"));
    EXPECT_FALSE(gzf::GzfSourceFileGrouping::is_namespace_inference_type_table("Component Data Types"));

    EXPECT_TRUE(gzf::GzfSourceFileGrouping::is_namespace_inference_symbol(3U));
    EXPECT_TRUE(gzf::GzfSourceFileGrouping::is_namespace_inference_symbol(5U));
    EXPECT_TRUE(gzf::GzfSourceFileGrouping::is_namespace_inference_symbol(8U));
    EXPECT_FALSE(gzf::GzfSourceFileGrouping::is_namespace_inference_symbol(0U));
    EXPECT_FALSE(gzf::GzfSourceFileGrouping::is_namespace_inference_symbol(1U));
    EXPECT_FALSE(gzf::GzfSourceFileGrouping::is_namespace_inference_symbol(4U));
    EXPECT_FALSE(gzf::GzfSourceFileGrouping::is_namespace_inference_symbol(6U));
    EXPECT_FALSE(gzf::GzfSourceFileGrouping::is_namespace_inference_symbol(7U));
}

/// Verifies vfunction field types resolve through bounded pointer/array/typedef wrapper chains.
TEST(GzfSourceFileGroupingTest, ResolvesFunctionDefinitionsThroughDatatypeWrappers) {
    const std::unordered_set<std::uint64_t> function_types{432345564227587997ULL};
    const std::unordered_map<std::uint64_t, std::uint64_t> wrappers{
        {288230376151742590ULL, 288230376151742591ULL},
        {288230376151742591ULL, 432345564227587997ULL},
        {288230376151742592ULL, 288230376151742590ULL},
    };

    EXPECT_EQ(gzf::GzfSourceFileGrouping::resolve_function_signature_type(
                  288230376151742592ULL, function_types, wrappers),
              432345564227587997ULL);
    EXPECT_EQ(gzf::GzfSourceFileGrouping::resolve_function_signature_type(
                  432345564227587997ULL, function_types, wrappers),
              432345564227587997ULL);
    EXPECT_FALSE(gzf::GzfSourceFileGrouping::resolve_function_signature_type(
                     123U, function_types, wrappers)
                     .has_value());

    auto cyclic_wrappers = wrappers;
    cyclic_wrappers.insert_or_assign(7U, 8U);
    cyclic_wrappers.insert_or_assign(8U, 7U);
    EXPECT_FALSE(gzf::GzfSourceFileGrouping::resolve_function_signature_type(
                     7U, function_types, cyclic_wrappers)
                     .has_value());
}

/// Rewrites one row as an indirect DBRecord and checks BufferSubMemoryBlock reads the same chained logical bytes.
TEST_F(GzfArchiveReaderTest, ReadsIndirectLongKeyRecordsThroughChainedBuffers) {
    const TemporaryFile database{temporary_path("-indirect-record.gbf")};
    const auto unpacked = gzf::GzfPackedItemReader::extract_database_file(GZF_TEST_FIXTURE_PATH, database.path());
    ASSERT_TRUE(unpacked.has_value()) << (unpacked ? "" : unpacked.error().message);
    const auto catalog = gzf::GzfDatabaseReader::read_table_catalog(database.path());
    ASSERT_TRUE(catalog.has_value()) << (catalog ? "" : catalog.error().message);
    const auto original_layout = gzf::GzfPackedItemReader::inspect_buffer_file(database.path());
    ASSERT_TRUE(original_layout.has_value()) << (original_layout ? "" : original_layout.error().message);

    // The synthetic leaf and DBBuffer use Ghidra's network-order integer encoding.
    const auto read_u32 = [](std::span<const unsigned char> bytes) {
        return (static_cast<std::uint32_t>(bytes[0]) << 24U) | (static_cast<std::uint32_t>(bytes[1]) << 16U) |
               (static_cast<std::uint32_t>(bytes[2]) << 8U) | static_cast<std::uint32_t>(bytes[3]);
    };
    const auto write_u32 = [](std::span<unsigned char> bytes, std::uint32_t value) {
        bytes[0] = static_cast<unsigned char>(value >> 24U);
        bytes[1] = static_cast<unsigned char>(value >> 16U);
        bytes[2] = static_cast<unsigned char>(value >> 8U);
        bytes[3] = static_cast<unsigned char>(value);
    };

    std::optional<gzf::GzfTableDescriptor> selected_table;
    std::optional<gzf::GzfDatabaseRecord> expected_record;
    std::vector<unsigned char> leaf_node;
    std::size_t record_offset{};
    for (const auto& table : *catalog) {
        // Select a primary long-key table whose whole tree is one leaf so the fixture mutation stays minimal.
        if (table.indexed_column != -1 || table.key_type != 3U || table.record_count == 0U ||
            table.root_buffer_id < 0)
            continue;
        const auto rows = gzf::GzfDatabaseReader::read_table_records(database.path(), table);
        ASSERT_TRUE(rows.has_value()) << table.name << ": " << (rows ? "" : rows.error().message);
        if (rows->empty())
            continue;

        std::ifstream input{database.path(), std::ios::binary};
        ASSERT_TRUE(input.good());
        const auto block_offset =
            (static_cast<std::uint64_t>(table.root_buffer_id) + 1U) * original_layout->block_size;
        input.seekg(static_cast<std::streamoff>(block_offset + 5U), std::ios::beg);
        std::vector<unsigned char> candidate(original_layout->block_size - 5U);
        input.read(reinterpret_cast<char*>(candidate.data()), static_cast<std::streamsize>(candidate.size()));
        ASSERT_EQ(input.gcount(), static_cast<std::streamsize>(candidate.size()));
        if (candidate[0] != 1U || read_u32(std::span{candidate}.subspan(1U, 4U)) == 0U)
            continue;

        constexpr std::size_t leaf_header_size{13U};
        constexpr std::size_t entry_size{13U};
        constexpr std::size_t record_offset_in_entry{8U};
        constexpr std::size_t indirect_flag_in_entry{12U};
        const auto entry = leaf_header_size;
        const auto encoded_offset = std::bit_cast<std::int32_t>(read_u32(
            std::span{candidate}.subspan(entry + record_offset_in_entry, sizeof(std::int32_t))));
        if (candidate[entry + indirect_flag_in_entry] != 0U || encoded_offset < 0 ||
            static_cast<std::size_t>(encoded_offset) >= candidate.size())
            continue;
        const auto payload_offset = static_cast<std::size_t>(encoded_offset);
        const auto payload_size = candidate.size() - payload_offset;
        const auto one_page_payload_limit = original_layout->block_size - 5U - 5U;
        if (payload_size == 0U || payload_size > one_page_payload_limit)
            continue;

        selected_table = table;
        expected_record = rows->front();
        leaf_node = std::move(candidate);
        record_offset = payload_offset;
        break;
    }
    ASSERT_TRUE(selected_table.has_value()) << "The checked-in fixture must contain a single-page long-key leaf row";
    ASSERT_TRUE(expected_record.has_value());
    ASSERT_FALSE(leaf_node.empty());

    const auto indirect_buffer_id = static_cast<std::uint32_t>(original_layout->buffer_count);
    ASSERT_LE(indirect_buffer_id, static_cast<std::uint32_t>(std::numeric_limits<std::int32_t>::max()));
    std::vector<unsigned char> chained_node(original_layout->block_size - 5U);
    chained_node[0] = 9U;
    const auto serialized_record = std::span<const unsigned char>{leaf_node}.subspan(record_offset);
    write_u32(std::span{chained_node}.subspan(1U, sizeof(std::uint32_t)),
              static_cast<std::uint32_t>(serialized_record.size()));
    std::copy(serialized_record.begin(), serialized_record.end(), chained_node.begin() + 5);
    std::array<unsigned char, 5U> buffer_prefix{};
    write_u32(std::span{buffer_prefix}.subspan(1U), indirect_buffer_id);

    // Append one allocated Data node; the record leaf will then point to its DBBuffer ID.
    {
        std::ofstream append{database.path(), std::ios::binary | std::ios::app};
        ASSERT_TRUE(append.good());
        append.write(reinterpret_cast<const char*>(buffer_prefix.data()),
                     static_cast<std::streamsize>(buffer_prefix.size()));
        append.write(reinterpret_cast<const char*>(chained_node.data()),
                     static_cast<std::streamsize>(chained_node.size()));
        append.close();
        ASSERT_TRUE(append.good());
    }
    const auto full_buffer = gzf::GzfChainedBufferReader::read_database_buffer(
        database.path(), static_cast<std::int32_t>(indirect_buffer_id), serialized_record.size());
    ASSERT_TRUE(full_buffer.has_value()) << (full_buffer ? "" : full_buffer.error().message);
    EXPECT_TRUE(std::ranges::equal(*full_buffer, serialized_record));
    ASSERT_GT(serialized_record.size(), 1U);
    const auto partial_buffer = gzf::GzfChainedBufferReader::read_database_buffer(
        database.path(), static_cast<std::int32_t>(indirect_buffer_id), serialized_record.size() - 1U);
    ASSERT_TRUE(partial_buffer.has_value()) << (partial_buffer ? "" : partial_buffer.error().message);
    EXPECT_TRUE(std::ranges::equal(*partial_buffer, serialized_record.first(serialized_record.size() - 1U)));
    {
        std::fstream patch{database.path(), std::ios::binary | std::ios::in | std::ios::out};
        ASSERT_TRUE(patch.good());
        const auto leaf_physical_offset =
            (static_cast<std::uint64_t>(selected_table->root_buffer_id) + 1U) * original_layout->block_size + 5U;
        std::array<unsigned char, 4U> encoded_buffer_id{};
        write_u32(encoded_buffer_id, indirect_buffer_id);
        patch.seekp(static_cast<std::streamoff>(leaf_physical_offset + record_offset), std::ios::beg);
        patch.write(reinterpret_cast<const char*>(encoded_buffer_id.data()),
                    static_cast<std::streamsize>(encoded_buffer_id.size()));
        constexpr std::size_t entry_size{13U};
        constexpr std::size_t indirect_flag_in_entry{12U};
        const auto flag_offset = leaf_physical_offset + entry_size + indirect_flag_in_entry;
        patch.seekp(static_cast<std::streamoff>(flag_offset), std::ios::beg);
        const unsigned char indirect_flag{1U};
        patch.write(reinterpret_cast<const char*>(&indirect_flag), 1);
        patch.close();
        ASSERT_TRUE(patch.good());
    }

    const auto expanded_layout = gzf::GzfPackedItemReader::inspect_buffer_file(database.path());
    ASSERT_TRUE(expanded_layout.has_value()) << (expanded_layout ? "" : expanded_layout.error().message);
    ASSERT_EQ(expanded_layout->buffer_count, original_layout->buffer_count + 1U);
    const auto decoded_rows = gzf::GzfDatabaseReader::read_table_records(database.path(), *selected_table);
    ASSERT_TRUE(decoded_rows.has_value()) << (decoded_rows ? "" : decoded_rows.error().message);
    ASSERT_EQ(decoded_rows->size(), selected_table->record_count);
    const auto decoded = std::ranges::find_if(*decoded_rows, [&](const auto& row) {
        return row.key == expected_record->key;
    });
    ASSERT_NE(decoded, decoded_rows->end());
    EXPECT_EQ(decoded->fields_json, expected_record->fields_json);
}

/// Verifies native decompression, DBHandle parameters, and MasterTable schemas against the real GZF payload.
TEST_F(GzfArchiveReaderTest, ExtractsAndValidatesNativeBufferFile) {
    const TemporaryFile output{temporary_path(".gbf")};
    const auto extracted = gzf::GzfPackedItemReader::extract_database_file(GZF_TEST_FIXTURE_PATH, output.path());
    ASSERT_TRUE(extracted.has_value()) << (extracted ? "" : extracted.error().message);
    EXPECT_GT(extracted->file_size_bytes, 0U);
    EXPECT_GT(extracted->file_id, 0U);
    EXPECT_GE(extracted->block_size, 128U);
    EXPECT_GT(extracted->buffer_count, 0U);
    EXPECT_LE(extracted->parameter_count, 16U);
    EXPECT_EQ(std::filesystem::file_size(output.path()), extracted->file_size_bytes);
    const auto database_parameters = gzf::GzfPackedItemReader::read_database_parameters(output.path());
    ASSERT_TRUE(database_parameters.has_value())
        << (database_parameters ? "" : database_parameters.error().message);
    EXPECT_GE(database_parameters->master_table_root_buffer_id, 0);
    const auto table_catalog = gzf::GzfDatabaseReader::read_table_catalog(output.path());
    ASSERT_TRUE(table_catalog.has_value()) << (table_catalog ? "" : table_catalog.error().message);
    EXPECT_GT(table_catalog->size(), 10U);
    EXPECT_TRUE(std::ranges::any_of(*table_catalog, [](const auto& table) {
        return table.name.find("Program") != std::string::npos;
    }));
    EXPECT_TRUE(std::ranges::all_of(*table_catalog, [&](const auto& table) {
        return table.schema_version >= 0 &&
               (table.root_buffer_id < 0 || static_cast<std::uint64_t>(table.root_buffer_id) < extracted->buffer_count) &&
               table.field_names.size() == static_cast<std::size_t>(table.field_count) + 1U;
    }));

    // The largest frequently-read table is consumed one decoded row at a time so callers need not retain its full
    // record set merely to validate the archive or persist its migration entities.
    const auto instruction_table = std::ranges::find_if(*table_catalog, [](const auto& table) {
        return table.name == "Instructions" && table.indexed_column == -1;
    });
    ASSERT_NE(instruction_table, table_catalog->end());
    std::uint64_t streamed_instruction_count{};
    std::size_t largest_streamed_record{};
    std::uint64_t serial_instruction_hash{14'695'981'039'346'656'037ULL};
    const auto add_row_to_hash = [](std::uint64_t& hash, std::string_view value) {
        for (const auto byte : value) {
            hash ^= static_cast<unsigned char>(byte);
            hash *= 1'099'511'628'211ULL;
        }
        hash ^= 0xffU;
        hash *= 1'099'511'628'211ULL;
    };
    const auto streamed_instructions = gzf::GzfDatabaseReader::for_each_table_record(
        output.path(), *instruction_table, [&](gzf::GzfDatabaseRecord record) {
            ++streamed_instruction_count;
            largest_streamed_record = std::max(largest_streamed_record, record.fields_json.size());
            add_row_to_hash(serial_instruction_hash, record.key);
            add_row_to_hash(serial_instruction_hash, record.fields_json);
            return recode::core::Result<void>{};
        });
    ASSERT_TRUE(streamed_instructions.has_value())
        << (streamed_instructions ? "" : streamed_instructions.error().message);
    EXPECT_EQ(streamed_instruction_count, instruction_table->record_count);
    EXPECT_LT(largest_streamed_record, 1024U * 1024U);
    std::uint64_t parallel_instruction_hash{14'695'981'039'346'656'037ULL};
    const auto parallel_instructions = gzf::GzfDatabaseReader::for_each_table_record_parallel(
        output.path(), *instruction_table, 8U, [&](gzf::GzfDatabaseRecord record) {
            add_row_to_hash(parallel_instruction_hash, record.key);
            add_row_to_hash(parallel_instruction_hash, record.fields_json);
            return recode::core::Result<void>{};
        });
    ASSERT_TRUE(parallel_instructions.has_value())
        << (parallel_instructions ? "" : parallel_instructions.error().message);
    EXPECT_EQ(parallel_instructions->records_completed, streamed_instruction_count);
    EXPECT_EQ(parallel_instruction_hash, serial_instruction_hash);
    EXPECT_GE(parallel_instructions->worker_count, 2U);
    EXPECT_LE(parallel_instructions->worker_count, 8U);
    EXPECT_GE(parallel_instructions->decode_duration_ms, 0.0);
    EXPECT_LE(parallel_instructions->peak_batch_accounted_bytes, 32U * 1024U * 1024U);

    // Resolve persisted symbol IDs to function records before comparing the saved count with Ghidra's public API.
    const auto read_primary_table = [&](std::string_view table_name) {
        const auto descriptor = std::ranges::find_if(*table_catalog, [&](const auto& table) {
            return table.name == table_name && table.indexed_column == -1;
        });
        EXPECT_NE(descriptor, table_catalog->end()) << table_name;
        if (descriptor == table_catalog->end())
            return std::vector<gzf::GzfDatabaseRecord>{};
        const auto rows = gzf::GzfDatabaseReader::read_table_records(output.path(), *descriptor);
        EXPECT_TRUE(rows.has_value()) << table_name << ": " << (rows ? "" : rows.error().message);
        return rows ? std::move(*rows) : std::vector<gzf::GzfDatabaseRecord>{};
    };
    const auto symbols = read_primary_table("Symbols");
    const auto function_data = read_primary_table("Function Data");
    std::map<std::string, std::string> function_symbol_ids;
    std::size_t user_named_function_symbols{};
    for (const auto& symbol : symbols) {
        if (field_value(symbol.fields_json, "Symbol Type") == 5) {
            function_symbol_ids.emplace(symbol.key, field_value(symbol.fields_json, "Name").get<std::string>());
            const auto flags = field_value(symbol.fields_json, "Flags").get<std::uint8_t>();
            user_named_function_symbols += (flags & 0x03U) == 0x03U ? 1U : 0U;
        }
    }
    std::size_t valid_function_rows{};
    for (const auto& function : function_data)
        valid_function_rows += function_symbol_ids.contains(function.key) ? 1U : 0U;
    EXPECT_GT(function_data.size(), 0U);
    EXPECT_EQ(function_symbol_ids.size(), function_data.size());
    EXPECT_EQ(valid_function_rows, function_data.size());
    EXPECT_EQ(user_named_function_symbols, function_data.size());
    EXPECT_TRUE(std::ranges::any_of(function_symbol_ids, [](const auto& entry) {
        return entry.second == "recursive_score";
    }));
    EXPECT_TRUE(std::ranges::any_of(function_symbol_ids, [](const auto& entry) {
        return entry.second == "mutual_alpha";
    }));

    // Match each defined-data type ID against Ghidra's built-in String/Unicode data-type records.
    const auto built_in_types = read_primary_table("Built-in datatypes");
    const auto defined_data = read_primary_table("Data");
    std::set<std::string> string_type_ids;
    for (const auto& type : built_in_types) {
        const auto class_name = field_value(type.fields_json, "Class Name");
        if (class_name.is_string() &&
            (class_name.get<std::string>().find("String") != std::string::npos ||
             class_name.get<std::string>().find("Unicode") != std::string::npos))
            string_type_ids.insert(type.key);
    }
    std::size_t typed_strings{};
    for (const auto& data : defined_data) {
        const auto type_id = field_value(data.fields_json, "Data Type ID");
        if (!type_id.is_number_integer())
            continue;
        typed_strings += string_type_ids.contains(std::to_string(type_id.get<std::int64_t>())) ? 1U : 0U;
    }
    EXPECT_EQ(string_type_ids.size(), 4U);
    EXPECT_GT(typed_strings, 0U);

    std::uint64_t decoded_primary_rows{};
    for (const auto& table : *table_catalog) {
        if (table.indexed_column != -1 || table.key_type > 4U)
            continue;
        const auto records = gzf::GzfDatabaseReader::read_table_records(output.path(), table);
        ASSERT_TRUE(records.has_value()) << table.name << ": "
                                         << (records ? "" : records.error().message);
        ASSERT_EQ(records->size(), table.record_count) << table.name;
        decoded_primary_rows += records->size();
        for (const auto& record : *records) {
            const auto fields = nlohmann::json::parse(record.fields_json, nullptr, false);
            ASSERT_TRUE(fields.is_array()) << table.name << " key=" << record.key;
            ASSERT_EQ(fields.size(), table.field_count) << table.name << " key=" << record.key;
            for (std::size_t field_index = 0; field_index < fields.size(); ++field_index) {
                EXPECT_EQ(fields[field_index].value("name", std::string{}), table.field_names[field_index + 1U]);
                EXPECT_TRUE(fields[field_index].contains("type"));
                EXPECT_TRUE(fields[field_index].contains("value"));
            }
        }
    }
    EXPECT_GT(decoded_primary_rows, 30000U);
    const auto calling_conventions = read_primary_table("Calling Conventions");
    ASSERT_EQ(calling_conventions.size(), 5U);
    EXPECT_TRUE(std::ranges::any_of(calling_conventions, [](const auto& record) {
        return field_value(record.fields_json, "Name") == "__stdcall";
    }));
}

/// Measures archive expansion and bounded GZF entity extraction without retaining the large-archive entity set.
/// Set RECODE_GZF_DIAGNOSTIC_ARCHIVE to an archive path; an optional stop kind measures one expensive stage prefix.
TEST_F(GzfArchiveReaderTest, LargeArchiveStreamingExtractionDiagnostic) {
    const auto* archive_text = std::getenv("RECODE_GZF_DIAGNOSTIC_ARCHIVE");
    if (archive_text == nullptr || *archive_text == '\0')
        GTEST_SKIP() << "Set RECODE_GZF_DIAGNOSTIC_ARCHIVE to run the opt-in large GZF extraction benchmark";
    const auto* stop_after_text = std::getenv("RECODE_GZF_DIAGNOSTIC_STOP_AFTER_KIND");
    const std::string stop_after_kind = stop_after_text == nullptr ? std::string{} : std::string{stop_after_text};
    if (!stop_after_kind.empty() && stop_after_kind != "instruction" && stop_after_kind != "function" &&
        stop_after_kind != "reference")
        FAIL() << "RECODE_GZF_DIAGNOSTIC_STOP_AFTER_KIND accepts instruction, function, or reference";

    const std::filesystem::path archive_path{archive_text};
    gzf::GzfProjectMigrator migrator;
    const auto inspection = migrator.validate(recode::core::contracts::MigrationSource{archive_path});
    ASSERT_TRUE(inspection.has_value()) << (inspection ? "" : inspection.error().message);

    std::uint64_t emitted_entities{};
    std::uint64_t progress_updates{};
    std::uint64_t stop_family_total{};
    std::map<std::string, std::uint64_t> emitted_by_kind;
    bool stop_family_complete{};
    bool stop_requested{};
    const recode::core::contracts::MigrationEntityHandler discard_entity =
        [&](recode::core::contracts::MigrationEntity entity) -> recode::core::Result<void> {
            if (stop_family_complete) {
                stop_requested = true;
                return std::unexpected(recode::core::Error::make(
                    recode::core::DiagnosticCode::cancelled,
                    "The opt-in GZF diagnostic stopped after its requested entity family"));
            }
            // Release each moved payload immediately so this diagnostic also exercises the production streaming sink.
            ++emitted_entities;
            ++emitted_by_kind[entity.kind];
            return {};
        };
    const recode::core::contracts::MigrationProgressHandler observe_progress =
        [&](const recode::core::contracts::MigrationProgressSnapshot& snapshot) {
            ++progress_updates;
            if (stop_after_kind.empty())
                return;
            const auto family = std::ranges::find(snapshot.entities, stop_after_kind,
                                                  &recode::core::contracts::MigrationEntityProgress::kind);
            if (family != snapshot.entities.end() && family->complete) {
                stop_family_total = family->total;
                stop_family_complete = true;
            }
        };
    const auto started = std::chrono::steady_clock::now();
    const auto manifest = migrator.extract(*inspection, discard_entity, observe_progress);
    const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - started);
    if (!stop_after_kind.empty()) {
        ASSERT_TRUE(stop_requested) << (manifest ? "The requested family did not stop the diagnostic"
                                                 : manifest.error().message);
        ASSERT_FALSE(manifest.has_value());
        EXPECT_EQ(manifest.error().code, recode::core::DiagnosticCode::cancelled);
        EXPECT_GT(stop_family_total, 0U);
        EXPECT_EQ(emitted_by_kind[stop_after_kind], stop_family_total);
        EXPECT_GT(progress_updates, 0U);
        std::cout << "Large GZF extraction prefix duration_ms=" << elapsed.count()
                  << " stop_after=" << stop_after_kind << " family_entities=" << stop_family_total
                  << " total_entities=" << emitted_entities << '\n';
        return;
    }

    ASSERT_TRUE(manifest.has_value()) << (manifest ? "" : manifest.error().message);
    ASSERT_EQ(manifest->format_id, "ghidra.gzf");
    std::uint64_t manifest_entities{};
    std::uint64_t function_count{};
    std::uint64_t instruction_count{};
    for (const auto& family : manifest->entities) {
        manifest_entities += family.total;
        if (family.kind == "function")
            function_count = family.total;
        else if (family.kind == "instruction")
            instruction_count = family.total;
    }
    EXPECT_EQ(emitted_entities, manifest_entities);
    EXPECT_GT(function_count, 150'000U);
    EXPECT_GT(instruction_count, 6'000'000U);
    EXPECT_GT(progress_updates, 0U);
    std::cout << "Large GZF extraction-only duration_ms=" << elapsed.count()
              << " entities=" << emitted_entities << " functions=" << function_count
              << " instructions=" << instruction_count << '\n';
}

/// Verifies native ProgramDB extraction preserves category groups and real field offsets while normalizing PDB filler
/// as layout gaps, alongside saved function parameters, direct control-flow targets, and manager records.
TEST_F(GzfArchiveReaderTest, ExtractsNativeProgramEntitiesAndProgress) {
    const TemporaryFile output{temporary_path("-entities.gbf")};
    const auto unpacked = gzf::GzfPackedItemReader::extract_database_file(GZF_TEST_FIXTURE_PATH, output.path());
    ASSERT_TRUE(unpacked.has_value()) << (unpacked ? "" : unpacked.error().message);
    const auto archive = gzf::GzfArchiveReader::inspect(GZF_TEST_FIXTURE_PATH);
    ASSERT_TRUE(archive.has_value()) << (archive ? "" : archive.error().message);
    const auto source_catalog = gzf::GzfDatabaseReader::read_table_catalog(output.path());
    ASSERT_TRUE(source_catalog.has_value()) << (source_catalog ? "" : source_catalog.error().message);
    const auto source_record_count = [&](std::string_view table_name) -> std::uint64_t {
        const auto table = std::ranges::find_if(*source_catalog, [&](const auto& candidate) {
            return candidate.indexed_column == -1 && candidate.name == table_name;
        });
        return table == source_catalog->end() ? 0U : table->record_count;
    };
    const auto source_composite_table = std::ranges::find_if(*source_catalog, [](const auto& table) {
        return table.indexed_column == -1 && table.name == "Composite Data Types";
    });
    ASSERT_NE(source_composite_table, source_catalog->end());
    std::string source_player_id;
    std::set<std::string> source_union_type_ids;
    const auto source_player_scan = gzf::GzfDatabaseReader::for_each_table_record(
        output.path(), *source_composite_table, [&](gzf::GzfDatabaseRecord row) {
            const auto is_union = field_value(row.fields_json, "Is Union");
            if (is_union.is_boolean() && is_union.get<bool>())
                source_union_type_ids.insert("ghidra.type." + row.key);
            if (field_value(row.fields_json, "Name") == "Player")
                source_player_id = row.key;
            return recode::core::Result<void>{};
        });
    ASSERT_TRUE(source_player_scan.has_value())
        << (source_player_scan ? "" : source_player_scan.error().message);
    ASSERT_FALSE(source_player_id.empty()) << "The checked-in archive must contain its engine Player structure";
    const auto source_component_table = std::ranges::find_if(*source_catalog, [](const auto& table) {
        return table.name == "Component Data Types";
    });
    ASSERT_NE(source_component_table, source_catalog->end());
    std::size_t source_player_padding_count{};
    std::size_t source_player_member_count{};
    const auto source_component_scan = gzf::GzfDatabaseReader::for_each_table_record(
        output.path(), *source_component_table, [&](gzf::GzfDatabaseRecord row) {
            const auto parent = field_value(row.fields_json, "Parent");
            if (!parent.is_number_integer() && !parent.is_number_unsigned())
                return recode::core::Result<void>{};
            if (std::to_string(parent.get<std::uint64_t>()) != source_player_id)
                return recode::core::Result<void>{};
            if (field_value(row.fields_json, "Field Name") == "_padding_")
                ++source_player_padding_count;
            else
                ++source_player_member_count;
            return recode::core::Result<void>{};
        });
    ASSERT_TRUE(source_component_scan.has_value())
        << (source_component_scan ? "" : source_component_scan.error().message);

    EXPECT_EQ(source_player_padding_count, 4U)
        << "The source fixture must preserve the four physical PDB filler components in its engine layout";
    EXPECT_FALSE(source_union_type_ids.empty()) << "The checked-in archive must exercise Ghidra union records";

    recode::core::contracts::MigrationSourceInspection inspection;
    inspection.format = recode::core::contracts::MigrationFormat{
        "ghidra.gzf", "Ghidra (GZF)",
        {recode::core::contracts::MigrationSourceKind::file}, {".gzf"}};
    inspection.path = std::filesystem::canonical(GZF_TEST_FIXTURE_PATH);
    inspection.source_kind = recode::core::contracts::MigrationSourceKind::file;
    inspection.source_name = archive->item_name;
    inspection.source_size_bytes = archive->source_size_bytes;
    inspection.metadata_json = "{}";

    std::vector<recode::core::contracts::MigrationEntity> entities;
    std::vector<recode::core::contracts::MigrationProgressSnapshot> progress;
    telemetry::DiagnosticCaptureScope migration_logs;
    // The callback retains each entity and returns a successful project-sink result for this extraction-only test.
    const recode::core::contracts::MigrationEntityHandler accept =
        [&](recode::core::contracts::MigrationEntity entity) -> recode::core::Result<void> {
            entities.push_back(std::move(entity));
            return {};
        };
    const recode::core::contracts::MigrationProgressHandler report =
        [&](const auto& snapshot) { progress.push_back(snapshot); };
    const auto manifest =
        gzf::GzfEntityExtractor::extract(output.path(), inspection, accept, report);
    ASSERT_TRUE(manifest.has_value()) << (manifest ? "" : manifest.error().message);
    const auto manifest_family_total = [&](std::string_view kind) -> std::uint64_t {
        const auto family = std::ranges::find(manifest->entities, kind,
                                              &recode::core::contracts::MigrationEntityProgress::kind);
        return family == manifest->entities.end() ? 0U : family->total;
    };

    ASSERT_GE(entities.size(), 2U);
    EXPECT_EQ(entities[0].kind, "program");
    EXPECT_EQ(entities[1].kind, "memory_file_bytes")
        << "The primary binary must be available before the extractor streams the remaining project entities";
    ASSERT_FALSE(progress.empty());
    EXPECT_EQ(progress.front().phase, "extraction");
    ASSERT_FALSE(progress.front().entities.empty());
    const auto planned_functions = std::ranges::find(
        progress.front().entities, "function", &recode::core::contracts::MigrationEntityProgress::kind);
    const auto manifest_functions = std::ranges::find(
        manifest->entities, "function", &recode::core::contracts::MigrationEntityProgress::kind);
    ASSERT_NE(planned_functions, progress.front().entities.end());
    ASSERT_NE(manifest_functions, manifest->entities.end());
    EXPECT_LE(planned_functions->total, manifest_functions->total)
        << "External imports without Function Data are discovered after source-table totals are planned";
    EXPECT_EQ(planned_functions->completed, 0U);
    const auto completed_function_progress = std::ranges::find(
        progress.back().entities, "function", &recode::core::contracts::MigrationEntityProgress::kind);
    ASSERT_NE(completed_function_progress, progress.back().entities.end());
    EXPECT_EQ(completed_function_progress->total, manifest_functions->total);
    EXPECT_EQ(completed_function_progress->completed, manifest_functions->total);

    // The reference-count scan overlaps source indexing, while the later edge-transform pool reports its own bounded
    // worker and batch metrics after the snapshot sink accepts every relationship in source order.
    const auto reference_table = std::ranges::find_if(*source_catalog, [](const auto& table) {
        return table.indexed_column == -1 && table.name == "FROM REFS";
    });
    const auto expects_reference_worker = reference_table != source_catalog->end() &&
                                          reference_table->record_count >= 256U;
    EXPECT_EQ(std::ranges::any_of(migration_logs.logs(), [](const auto& log) {
        return log.message == "GZF reference counting overlapped with source indexing";
    }), expects_reference_worker);
    if (expects_reference_worker) {
        EXPECT_TRUE(std::ranges::any_of(migration_logs.logs(), [](const auto& log) {
            if (log.message != "GZF migration source scan completed")
                return false;
            const auto phase = std::ranges::find(log.fields, "recode.migration.phase", &telemetry::Field::key);
            const auto completed = std::ranges::find(
                log.fields, "recode.migration.source_rows_completed", &telemetry::Field::key);
            const auto total = std::ranges::find(log.fields, "recode.migration.source_rows_total", &telemetry::Field::key);
            return phase != log.fields.end() && completed != log.fields.end() && total != log.fields.end() &&
                   std::get_if<std::string>(&phase->value) != nullptr &&
                   *std::get_if<std::string>(&phase->value) == "reference_count" &&
                   std::get_if<std::int64_t>(&completed->value) != nullptr &&
                   std::get_if<std::int64_t>(&total->value) != nullptr &&
                   *std::get_if<std::int64_t>(&completed->value) == *std::get_if<std::int64_t>(&total->value);
        }));
    }
    const auto reference_family = std::ranges::find(
        manifest->entities, "reference", &recode::core::contracts::MigrationEntityProgress::kind);
    ASSERT_NE(reference_family, manifest->entities.end());
    const bool expects_parallel_reference_transform = reference_family->total >= 4'096U &&
        std::thread::hardware_concurrency() > 2U;
    const auto reference_import = std::ranges::find_if(migration_logs.logs(), [](const auto& log) {
        return log.message == "GZF reference import completed";
    });
    ASSERT_NE(reference_import, migration_logs.logs().end());
    const auto reference_metric = [&](std::string_view key) -> std::optional<std::int64_t> {
        const auto field = std::ranges::find(reference_import->fields, key, &telemetry::Field::key);
        if (field == reference_import->fields.end())
            return std::nullopt;
        const auto* value = std::get_if<std::int64_t>(&field->value);
        return value == nullptr ? std::nullopt : std::optional<std::int64_t>{*value};
    };
    const auto reference_duration_metric = [&](std::string_view key) -> std::optional<double> {
        const auto field = std::ranges::find(reference_import->fields, key, &telemetry::Field::key);
        if (field == reference_import->fields.end())
            return std::nullopt;
        const auto* value = std::get_if<double>(&field->value);
        return value == nullptr ? std::nullopt : std::optional<double>{*value};
    };
    EXPECT_EQ(reference_metric("recode.migration.reference_entities_completed"),
              static_cast<std::int64_t>(reference_family->total));
    EXPECT_EQ(reference_metric("recode.migration.reference_rows_completed"),
              reference_table == source_catalog->end()
                  ? std::optional<std::int64_t>{0}
                  : std::optional<std::int64_t>{static_cast<std::int64_t>(reference_table->record_count)});
    EXPECT_EQ(reference_metric("recode.migration.reference_worker_count").value_or(0) >= 2,
              expects_parallel_reference_transform);
    EXPECT_EQ(reference_metric("recode.migration.reference_record_decode_worker_count").value_or(0) >= 2,
              expects_parallel_reference_transform);
    if (expects_parallel_reference_transform) {
        const auto workers = reference_metric("recode.migration.reference_worker_count");
        const auto peak_batch_bytes = reference_metric("recode.migration.reference_peak_batch_accounted_bytes");
        const auto decode_workers = reference_metric("recode.migration.reference_record_decode_worker_count");
        const auto decode_peak_batch_bytes = reference_metric(
            "recode.migration.reference_record_decode_peak_batch_accounted_bytes");
        EXPECT_TRUE(workers.has_value());
        EXPECT_LE(workers.value_or(0), 8);
        EXPECT_TRUE(peak_batch_bytes.has_value());
        EXPECT_LE(peak_batch_bytes.value_or(0), 8 * 1024 * 1024);
        EXPECT_TRUE(decode_workers.has_value());
        EXPECT_LE(decode_workers.value_or(0), 8);
        EXPECT_TRUE(decode_peak_batch_bytes.has_value());
        EXPECT_LE(decode_peak_batch_bytes.value_or(0), 32 * 1024 * 1024);
        EXPECT_GE(reference_duration_metric("recode.migration.reference_transform_duration_ms").value_or(-1.0), 0.0);
        EXPECT_GE(reference_duration_metric("recode.migration.reference_emit_duration_ms").value_or(-1.0), 0.0);
        EXPECT_GE(reference_duration_metric("recode.migration.reference_record_decode_duration_ms").value_or(-1.0),
                  0.0);
    }

    // Extraction telemetry must show where time is spent and reconcile planned family totals with emitted entities.
    EXPECT_TRUE(std::ranges::any_of(migration_logs.logs(), [](const auto& log) {
        if (log.message != "GZF migration source scan completed")
            return false;
        const auto phase = std::ranges::find(log.fields, "recode.migration.phase", &telemetry::Field::key);
        const auto table = std::ranges::find(log.fields, "recode.migration.source_table", &telemetry::Field::key);
        const auto completed = std::ranges::find(
            log.fields, "recode.migration.source_rows_completed", &telemetry::Field::key);
        const auto total = std::ranges::find(log.fields, "recode.migration.source_rows_total", &telemetry::Field::key);
        return phase != log.fields.end() && table != log.fields.end() &&
               completed != log.fields.end() && total != log.fields.end() &&
               std::get_if<std::string>(&phase->value) != nullptr &&
               *std::get_if<std::string>(&phase->value) == "entity_table" &&
               std::get_if<std::string>(&table->value) != nullptr &&
               *std::get_if<std::string>(&table->value) == "Instructions" &&
               std::get_if<std::int64_t>(&completed->value) != nullptr &&
               std::get_if<std::int64_t>(&total->value) != nullptr &&
               *std::get_if<std::int64_t>(&completed->value) == *std::get_if<std::int64_t>(&total->value) &&
               *std::get_if<std::int64_t>(&total->value) > 0;
    }));
    EXPECT_TRUE(std::ranges::any_of(migration_logs.logs(), [](const auto& log) {
        if (log.message != "GZF migration extraction progress")
            return false;
        const auto phase = std::ranges::find(log.fields, "recode.migration.phase", &telemetry::Field::key);
        const auto completed = std::ranges::find(log.fields, "recode.migration.completed_work", &telemetry::Field::key);
        const auto total = std::ranges::find(log.fields, "recode.migration.total_work", &telemetry::Field::key);
        return phase != log.fields.end() && completed != log.fields.end() && total != log.fields.end() &&
               std::get_if<std::string>(&phase->value) != nullptr &&
               *std::get_if<std::string>(&phase->value) == "extraction" &&
               std::get_if<std::int64_t>(&completed->value) != nullptr &&
               std::get_if<std::int64_t>(&total->value) != nullptr &&
               *std::get_if<std::int64_t>(&completed->value) > 0 &&
               *std::get_if<std::int64_t>(&completed->value) == *std::get_if<std::int64_t>(&total->value);
    }));
    const auto receiver_type_index_log = std::ranges::find_if(migration_logs.logs(), [](const auto& log) {
        return log.message == "GZF receiver datatype lookup index completed";
    });
    ASSERT_NE(receiver_type_index_log, migration_logs.logs().end());
    const auto receiver_index_count = [&](std::string_view key) -> std::optional<std::int64_t> {
        const auto field = std::ranges::find(receiver_type_index_log->fields, key, &telemetry::Field::key);
        if (field == receiver_type_index_log->fields.end())
            return std::nullopt;
        const auto* value = std::get_if<std::int64_t>(&field->value);
        return value == nullptr ? std::nullopt : std::optional<std::int64_t>{*value};
    };
    EXPECT_GT(receiver_index_count("recode.migration.receiver_class_rows_indexed").value_or(0), 0);
    EXPECT_GT(receiver_index_count("recode.migration.receiver_pointer_rows_indexed").value_or(0), 0);
    EXPECT_TRUE(std::ranges::any_of(migration_logs.logs(), [&](const auto& log) {
        if (log.message != "GZF migration entity family planned")
            return false;
        const auto kind = std::ranges::find(log.fields, "recode.migration.entity_kind", &telemetry::Field::key);
        const auto total = std::ranges::find(log.fields, "recode.migration.family_total", &telemetry::Field::key);
        return kind != log.fields.end() && total != log.fields.end() &&
               std::get_if<std::string>(&kind->value) != nullptr &&
               *std::get_if<std::string>(&kind->value) == "function" &&
               std::get_if<std::int64_t>(&total->value) != nullptr &&
               *std::get_if<std::int64_t>(&total->value) == source_record_count("Function Data");
    }));
    // The bounded immutable datatype lookup maps source identities and registered dynamic providers once.
    EXPECT_TRUE(std::ranges::any_of(migration_logs.logs(), [](const auto& log) {
        if (log.message != "GZF datatype identity lookup completed")
            return false;
        const auto entries = std::ranges::find(
            log.fields, "recode.migration.data_type_lookup_entries", &telemetry::Field::key);
        const auto inferred_arrays = std::ranges::find(
            log.fields, "recode.migration.data_type_lookup_inferred_array_sizes", &telemetry::Field::key);
        const auto unresolved_arrays = std::ranges::find(
            log.fields, "recode.migration.data_type_lookup_unresolved_array_sizes", &telemetry::Field::key);
        const auto dynamic_types_registered = std::ranges::find(
            log.fields, "recode.migration.data_type_lookup_dynamic_types_registered", &telemetry::Field::key);
        return entries != log.fields.end() && std::get_if<std::int64_t>(&entries->value) != nullptr &&
               *std::get_if<std::int64_t>(&entries->value) > 0 &&
               inferred_arrays != log.fields.end() && std::get_if<std::int64_t>(&inferred_arrays->value) != nullptr &&
               *std::get_if<std::int64_t>(&inferred_arrays->value) > 0 &&
               unresolved_arrays != log.fields.end() &&
               std::get_if<std::int64_t>(&unresolved_arrays->value) != nullptr &&
               dynamic_types_registered != log.fields.end() &&
               std::get_if<std::int64_t>(&dynamic_types_registered->value) != nullptr &&
               *std::get_if<std::int64_t>(&dynamic_types_registered->value) > 0;
    }));
    const auto data_type_transform_log = std::ranges::find_if(migration_logs.logs(), [](const auto& log) {
        return log.message == "GZF datatype row transforms completed";
    });
    const bool expects_parallel_data_type_transform = std::thread::hardware_concurrency() > 2U;
    EXPECT_EQ(data_type_transform_log != migration_logs.logs().end(), expects_parallel_data_type_transform);
    if (expects_parallel_data_type_transform && data_type_transform_log != migration_logs.logs().end()) {
        const auto metric = [&](std::string_view key) -> std::optional<std::int64_t> {
            const auto field = std::ranges::find(data_type_transform_log->fields, key, &telemetry::Field::key);
            if (field == data_type_transform_log->fields.end())
                return std::nullopt;
            const auto* value = std::get_if<std::int64_t>(&field->value);
            return value == nullptr ? std::nullopt : std::optional<std::int64_t>{*value};
        };
        EXPECT_GE(metric("recode.migration.data_type_worker_count").value_or(0), 2);
        EXPECT_LE(metric("recode.migration.data_type_worker_count").value_or(0), 8);
        EXPECT_GT(metric("recode.migration.data_type_parallel_rows").value_or(0), 0);
        EXPECT_GT(metric("recode.migration.data_type_parallel_batch_count").value_or(0), 0);
        EXPECT_LE(metric("recode.migration.data_type_parallel_peak_batch_source_bytes").value_or(0),
                  2 * 1024 * 1024);
        EXPECT_GE(metric("recode.migration.data_type_parallel_transform_wall_ms").value_or(-1), 0);
    }
    // Most saved Data rows are not strings; their repeated negative type answers must also avoid repeated SQL probes.
    EXPECT_TRUE(std::ranges::any_of(migration_logs.logs(), [](const auto& log) {
        if (log.message != "GZF string-type resolver cache completed")
            return false;
        const auto negative_hits = std::ranges::find(
            log.fields, "recode.migration.string_type_negative_cache_hits", &telemetry::Field::key);
        const auto misses = std::ranges::find(
            log.fields, "recode.migration.string_type_cache_misses", &telemetry::Field::key);
        return negative_hits != log.fields.end() && misses != log.fields.end() &&
               std::get_if<std::int64_t>(&negative_hits->value) != nullptr &&
               std::get_if<std::int64_t>(&misses->value) != nullptr &&
               *std::get_if<std::int64_t>(&negative_hits->value) > 0 &&
               *std::get_if<std::int64_t>(&misses->value) > 0;
    }));
    // Repeated strings in one saved memory range share one immutable copy within the fixed 32 MiB cache budget.
    EXPECT_TRUE(std::ranges::any_of(migration_logs.logs(), [](const auto& log) {
        if (log.message != "GZF memory-range cache completed")
            return false;
        const auto hits = std::ranges::find(
            log.fields, "recode.migration.memory_range_cache_hits", &telemetry::Field::key);
        const auto peak_bytes = std::ranges::find(
            log.fields, "recode.migration.memory_range_cache_peak_bytes", &telemetry::Field::key);
        const auto limit_bytes = std::ranges::find(
            log.fields, "recode.migration.memory_range_cache_limit_bytes", &telemetry::Field::key);
        return hits != log.fields.end() && peak_bytes != log.fields.end() && limit_bytes != log.fields.end() &&
               std::get_if<std::int64_t>(&hits->value) != nullptr &&
               std::get_if<std::int64_t>(&peak_bytes->value) != nullptr &&
               std::get_if<std::int64_t>(&limit_bytes->value) != nullptr &&
               *std::get_if<std::int64_t>(&hits->value) > 0 &&
               *std::get_if<std::int64_t>(&peak_bytes->value) <= 32 * 1024 * 1024 &&
               *std::get_if<std::int64_t>(&peak_bytes->value) <= *std::get_if<std::int64_t>(&limit_bytes->value);
    }));
    // The native integration fixture is large enough to exercise ordered parallel Data and Function Data imports.
    std::string data_worker_fallback_reason;
    std::string data_worker_plan_summary;
    for (const auto& log : migration_logs.logs()) {
        if (log.message == "GZF Data worker pool initialized") {
            const auto requested = std::ranges::find(
                log.fields, "recode.migration.data_worker_count_requested", &telemetry::Field::key);
            const auto created = std::ranges::find(
                log.fields, "recode.migration.data_worker_count_created", &telemetry::Field::key);
            const auto total = std::ranges::find(
                log.fields, "recode.migration.data_rows_total", &telemetry::Field::key);
            if (requested != log.fields.end() && created != log.fields.end() && total != log.fields.end())
                data_worker_plan_summary = std::to_string(std::get<std::int64_t>(requested->value)) + "/" +
                                           std::to_string(std::get<std::int64_t>(created->value)) + " workers for " +
                                           std::to_string(std::get<std::int64_t>(total->value)) + " rows";
        }
        if (log.message != "GZF parallel Data import unavailable; using serial source joins")
            continue;
        const auto failure = std::ranges::find(
            log.fields, "recode.migration.worker_reader_failure", &telemetry::Field::key);
        if (failure != log.fields.end())
            if (const auto* message = std::get_if<std::string>(&failure->value))
                data_worker_fallback_reason = *message;
    }
    const bool parallel_data_import_completed = std::ranges::any_of(migration_logs.logs(), [&](const auto& log) {
        if (log.message != "GZF Data import completed")
            return false;
        const auto workers = std::ranges::find(
            log.fields, "recode.migration.data_worker_count", &telemetry::Field::key);
        const auto rows = std::ranges::find(
            log.fields, "recode.migration.data_rows_completed", &telemetry::Field::key);
        return workers != log.fields.end() && rows != log.fields.end() &&
               std::get_if<std::int64_t>(&workers->value) != nullptr &&
               std::get_if<std::int64_t>(&rows->value) != nullptr &&
               *std::get_if<std::int64_t>(&workers->value) >= 2 &&
               *std::get_if<std::int64_t>(&workers->value) <= 8 &&
               *std::get_if<std::int64_t>(&rows->value) == source_record_count("Data");
    });
    EXPECT_TRUE(parallel_data_import_completed)
        << "Data worker plan: " << data_worker_plan_summary << "; fallback: " << data_worker_fallback_reason;
    // The native fixture has enough x86-64 instructions to exercise the isolated decoder pool and its worker cap.
    EXPECT_TRUE(std::ranges::any_of(migration_logs.logs(), [&](const auto& log) {
        if (log.message != "GZF instruction decoding completed")
            return false;
        const auto workers = std::ranges::find(
            log.fields, "recode.migration.instruction_worker_count", &telemetry::Field::key);
        const auto rows = std::ranges::find(
            log.fields, "recode.migration.instruction_rows_completed", &telemetry::Field::key);
        return workers != log.fields.end() && rows != log.fields.end() &&
               std::get_if<std::int64_t>(&workers->value) != nullptr &&
               std::get_if<std::int64_t>(&rows->value) != nullptr &&
               *std::get_if<std::int64_t>(&workers->value) >= 2 &&
               *std::get_if<std::int64_t>(&workers->value) <= 15 &&
               *std::get_if<std::int64_t>(&rows->value) == source_record_count("Instructions");
    }));
    const bool parallel_function_import_completed = std::ranges::any_of(migration_logs.logs(), [&](const auto& log) {
        if (log.message != "GZF function import completed")
            return false;
        const auto workers = std::ranges::find(
            log.fields, "recode.migration.function_worker_count", &telemetry::Field::key);
        const auto rows = std::ranges::find(
            log.fields, "recode.migration.function_rows_completed", &telemetry::Field::key);
        return workers != log.fields.end() && rows != log.fields.end() &&
               std::get_if<std::int64_t>(&workers->value) != nullptr &&
               std::get_if<std::int64_t>(&rows->value) != nullptr &&
               *std::get_if<std::int64_t>(&workers->value) >= 2 &&
               *std::get_if<std::int64_t>(&workers->value) <= 12 &&
               *std::get_if<std::int64_t>(&rows->value) == source_record_count("Function Data");
    });
    EXPECT_TRUE(parallel_function_import_completed);
    EXPECT_TRUE(std::ranges::any_of(migration_logs.logs(), [&](const auto& log) {
        if (log.message != "GZF function import completed")
            return false;
        const auto transform = std::ranges::find(
            log.fields, "recode.migration.function_transform_duration_ms", &telemetry::Field::key);
        const auto emission = std::ranges::find(
            log.fields, "recode.migration.function_emit_duration_ms", &telemetry::Field::key);
        const auto* transform_ms = transform == log.fields.end() ? nullptr : std::get_if<double>(&transform->value);
        const auto* emission_ms = emission == log.fields.end() ? nullptr : std::get_if<double>(&emission->value);
        return transform_ms != nullptr && emission_ms != nullptr && *transform_ms >= 0.0 && *emission_ms >= 0.0;
    }));
    // The capped shared cache must eliminate both random function-symbol probes and per-function range queries.
    EXPECT_TRUE(std::ranges::any_of(migration_logs.logs(), [&](const auto& log) {
        if (log.message != "GZF function import completed")
            return false;
        const auto read_count = [&](std::string_view key) -> std::optional<std::int64_t> {
            const auto field = std::ranges::find(log.fields, key, &telemetry::Field::key);
            if (field == log.fields.end())
                return std::nullopt;
            const auto* value = std::get_if<std::int64_t>(&field->value);
            return value == nullptr ? std::nullopt : std::optional<std::int64_t>{*value};
        };
        const auto read_boolean = [&](std::string_view key) -> std::optional<bool> {
            const auto field = std::ranges::find(log.fields, key, &telemetry::Field::key);
            if (field == log.fields.end())
                return std::nullopt;
            const auto* value = std::get_if<bool>(&field->value);
            return value == nullptr ? std::nullopt : std::optional<bool>{*value};
        };
        return read_count("recode.migration.function_symbol_cache_hits").value_or(0) >=
                   static_cast<std::int64_t>(source_record_count("Function Data")) &&
               read_count("recode.migration.function_symbol_cache_misses") == 0 &&
               read_count("recode.migration.function_type_lookup_hits").value_or(0) > 0 &&
               read_count("recode.migration.function_type_lookup_catalog_misses").value_or(-1) >= 0 &&
               read_count("recode.migration.function_type_lookup_fallbacks") == 0 &&
               read_count("recode.migration.function_convention_lookup_hits").value_or(0) > 0 &&
               read_count("recode.migration.function_convention_lookup_catalog_misses").value_or(-1) >= 0 &&
               read_count("recode.migration.function_convention_lookup_fallbacks") == 0 &&
               read_boolean("recode.migration.function_type_lookup_complete") == true &&
               read_boolean("recode.migration.function_convention_lookup_complete") == true &&
               read_count("recode.migration.function_range_cache_complete") == 1 &&
               read_count("recode.migration.function_range_cache_lookups") ==
                   static_cast<std::int64_t>(source_record_count("Function Data")) &&
               read_count("recode.migration.function_parameter_owner_index_complete") == 1 &&
               read_count("recode.migration.function_parameter_owner_index_entries").value_or(0) > 0 &&
               read_count("recode.migration.function_parameter_owner_index_bytes").value_or(0) <=
                   24 * 1024 * 1024 &&
               read_count("recode.migration.function_parameter_empty_owner_skips").value_or(0) > 0;
    }));
    EXPECT_TRUE(std::ranges::any_of(migration_logs.logs(), [](const auto& log) {
        if (log.message != "GZF noncanonical source rows excluded from entity history")
            return false;
        const auto omitted_rows = std::ranges::find(
            log.fields, "recode.migration.raw_payload_rows_omitted", &telemetry::Field::key);
        const auto normalized_side_rows = std::ranges::find(
            log.fields, "recode.migration.normalized_reference_side_rows", &telemetry::Field::key);
        return omitted_rows != log.fields.end() && normalized_side_rows != log.fields.end() &&
               std::get_if<std::int64_t>(&omitted_rows->value) != nullptr &&
               *std::get_if<std::int64_t>(&omitted_rows->value) > 0 &&
               std::get_if<std::int64_t>(&normalized_side_rows->value) != nullptr;
    }));

    // Compare embedded source provenance with the archive rows so direct JSON-byte reuse cannot omit or rewrite fields.
    const auto function_table = std::ranges::find_if(*source_catalog, [](const auto& table) {
        return table.name == "Function Data" && table.indexed_column == -1;
    });
    const auto symbols_table = std::ranges::find_if(*source_catalog, [](const auto& table) {
        return table.name == "Symbols" && table.indexed_column == -1;
    });
    const auto thunk_table = std::ranges::find_if(*source_catalog, [](const auto& table) {
        return table.name == "Thunk Functions" && table.indexed_column == -1;
    });
    ASSERT_NE(function_table, source_catalog->end());
    ASSERT_NE(symbols_table, source_catalog->end());
    ASSERT_NE(thunk_table, source_catalog->end());
    const auto source_function_rows =
        gzf::GzfDatabaseReader::read_table_records(output.path(), *function_table);
    const auto source_symbol_rows =
        gzf::GzfDatabaseReader::read_table_records(output.path(), *symbols_table);
    const auto source_thunk_rows =
        gzf::GzfDatabaseReader::read_table_records(output.path(), *thunk_table);
    ASSERT_TRUE(source_function_rows.has_value());
    ASSERT_TRUE(source_symbol_rows.has_value());
    ASSERT_TRUE(source_thunk_rows.has_value());
    std::map<std::string, nlohmann::json> source_function_fields_by_id;
    std::map<std::string, nlohmann::json> source_symbol_fields_by_id;
    std::map<std::string, std::string> source_thunk_target_ids_by_id;
    for (const auto& row : *source_function_rows)
        source_function_fields_by_id.emplace(
            row.key, parse_json_with_context(row.fields_json, "Function Data row " + row.key));
    for (const auto& row : *source_thunk_rows) {
        const auto linked_id = field_value(row.fields_json, "Linked Function ID");
        ASSERT_TRUE(linked_id.is_number_integer() || linked_id.is_number_unsigned()) << row.key;
        const auto linked_key = linked_id.is_number_unsigned()
                                    ? std::to_string(linked_id.get<std::uint64_t>())
                                    : std::to_string(linked_id.get<std::int64_t>());
        source_thunk_target_ids_by_id.emplace(row.key, linked_key);
    }
    ASSERT_FALSE(source_thunk_target_ids_by_id.empty())
        << "The checked-in GZF fixture must include at least one thunk relation";
    for (const auto& row : *source_symbol_rows)
        if (source_function_fields_by_id.contains(row.key) && field_value(row.fields_json, "Symbol Type") == 5)
            source_symbol_fields_by_id.emplace(
                row.key, parse_json_with_context(row.fields_json, "Symbols row " + row.key));
    ASSERT_EQ(source_function_fields_by_id.size(), source_record_count("Function Data"));
    ASSERT_EQ(source_symbol_fields_by_id.size(), source_function_fields_by_id.size());

    std::map<std::string, std::string> migrated_entries_by_function_id;
    for (const auto& entity : entities) {
        if (entity.kind != "function")
            continue;
        const auto payload = parse_json_with_context(entity.payload_json, entity.kind + " entity " + entity.source_id);
        migrated_entries_by_function_id.emplace(
            payload.value("source_function_id", std::string{}), payload.value("entry", std::string{}));
    }

    std::map<std::string, std::size_t> counts;
    std::set<std::string> function_names;
    std::set<std::string> data_type_kinds;
    std::set<std::string> data_type_ids;
    std::map<std::string, nlohmann::json> data_type_models_by_id;
    std::map<std::string, std::string> generated_source_file_ids_by_type_id;
    std::map<std::string, std::string> generated_source_paths_by_type_id;
    std::map<std::string, std::size_t> generated_source_file_member_counts;
    std::set<std::string> generated_source_file_ids;
    std::set<std::string> generated_source_paths;
    std::size_t pointer_type_count{};
    std::set<std::string> materialized_dynamic_type_names;
    bool unwind_info_static_type_found{};
    bool named_global_symbol_found{};
    std::string named_global_payload;
    bool normalized_void_type_found{};
    bool nominal_ulong_builtin_preserved{};
    bool function_signature_link_found{};
    nlohmann::json wcsncmp_model;
    bool global_namespace_thiscall_receiver_found{};
    bool imported_write_file_library_preserved{};
    std::string imported_write_file_entry;
    std::string imported_write_file_global_address;
    bool imported_write_file_global_found{};
    bool one_byte_ret_body_range_found{};
    std::size_t default_return_sentinel_count{};
    bool generated_source_file_found{};
    std::size_t generated_source_file_members{};
    bool inferred_crt_unique_namespace_type_found{};
    bool inferred_crt_unique_namespace_header_found{};
    bool singleton_generated_category_collapsed{};
    bool update_entity_pointer_parameters_found{};
    bool qsort_parameters_found{};
    bool direct_tail_target_found{};
    bool exported_entry_point_reference_found{};
    bool typed_reference_batch_seen{};
    bool typed_instruction_batch_seen{};
    std::optional<recode::core::Address> previous_migrated_instruction_address;
    std::size_t named_function_count{};
    std::size_t synthesized_import_count{};
    bool enter_critical_section_import_found{};
    std::size_t decoded_instruction_count{};
    std::size_t decoded_string_count{};
    std::size_t typed_defined_data_count{};
    std::size_t sized_defined_data_count{};
    bool rich_header_extent_materialized{};
    std::string rich_header_instance_type_id;
    bool image_header_bytes_found{};
    bool source_file_header_bytes_found{};
    std::string program_payload;
    nlohmann::json update_entity_pointer_model;
    nlohmann::json qsort_model;
    for (const auto& entity : entities) {
        counts[entity.kind] += entity.record_count();
        if (entity.kind == "symbol") {
            const auto payload = parse_json_with_context(entity.payload_json, entity.kind + " entity " + entity.source_id);
            if (payload.value("name", std::string{}) == "__imp_WriteFile" &&
                payload.value("symbol_type", std::string{}) == "GLOBAL_VAR") {
                imported_write_file_global_address = payload.value("address", std::string{});
                imported_write_file_global_found = !imported_write_file_global_address.empty();
            }
        }
        if (entity.kind == "function") {
            const auto payload =
                parse_json_with_context(entity.payload_json, entity.kind + " entity " + entity.source_id);
            const auto name = payload.value("name", std::string{});
            if (name == "wcsncmp")
                wcsncmp_model = payload;
            if (name == "__NLG_Dispatch2") {
                const auto& body_ranges = payload.at("body_ranges");
                ASSERT_EQ(body_ranges.size(), 1U) << payload.dump();
                EXPECT_EQ(body_ranges.front().at("start").get<std::string>(), "0x14000ac00") << payload.dump();
                EXPECT_EQ(body_ranges.front().at("end").get<std::string>(), "0x14000ac00") << payload.dump();
                one_byte_ret_body_range_found = true;
            }
            const auto source_id = payload.value("source_function_id", std::string{});
            if (source_id.starts_with("ghidra.symbol.")) {
                ++synthesized_import_count;
                if (payload.value("name", std::string{}) == "EnterCriticalSection") {
                    EXPECT_EQ(payload.value("entry", std::string{}), "0x14000e0c8");
                    EXPECT_EQ(payload.value("namespace", std::string{}), "KERNEL32.DLL");
                    EXPECT_TRUE(payload.value("external", false));
                    EXPECT_FALSE(payload.contains("return_type_id"));
                    EXPECT_TRUE(payload.at("parameters").empty());
                    enter_critical_section_import_found = true;
                }
                named_function_count += !payload.value("name", std::string{}).empty() ? 1U : 0U;
                continue;
            }
            const auto source_function_fields = source_function_fields_by_id.find(source_id);
            const auto source_symbol_fields = source_symbol_fields_by_id.find(source_id);
            ASSERT_NE(source_function_fields, source_function_fields_by_id.end()) << entity.source_id;
            ASSERT_NE(source_symbol_fields, source_symbol_fields_by_id.end()) << entity.source_id;
            const auto thunk_target_id = source_thunk_target_ids_by_id.find(source_id);
            if (thunk_target_id != source_thunk_target_ids_by_id.end()) {
                ASSERT_TRUE(payload.contains("thunk_target")) << payload.dump();
                ASSERT_TRUE(payload.at("thunk_target").is_string()) << payload.dump();
                const auto expected_target = migrated_entries_by_function_id.find(thunk_target_id->second);
                ASSERT_NE(expected_target, migrated_entries_by_function_id.end()) << payload.dump();
                EXPECT_EQ(payload.at("thunk_target").get<std::string>(), expected_target->second) << payload.dump();
            } else {
                EXPECT_FALSE(payload.contains("thunk_target")) << payload.dump();
            }
            EXPECT_FALSE(payload.contains("function_fields")) << entity.source_id;
            EXPECT_FALSE(payload.contains("symbol_fields")) << entity.source_id;
            const auto saved_return_type =
                field_value(source_function_fields->second.dump(), "Return DataType ID");
            if (saved_return_type.is_number_integer() && saved_return_type.get<std::int64_t>() == 0) {
                ++default_return_sentinel_count;
                EXPECT_FALSE(payload.contains("return_type_id"))
                    << "Ghidra DataType.DEFAULT must not become a synthetic fixed return type: " << payload.dump();
            }
            EXPECT_NE(payload.value("return_type_id", std::string{}), "ghidra.type.0") << payload.dump();
            EXPECT_FALSE(name.empty()) << entity.source_id;
            ASSERT_TRUE(payload.at("namespace").is_string()) << entity.source_id;
            imported_write_file_library_preserved |=
                name == "WriteFile" && payload.value("external", false) &&
                payload.value("namespace", std::string{}) == "KERNEL32.DLL";
            if (name == "WriteFile" && payload.value("external", false) &&
                payload.value("namespace", std::string{}) == "KERNEL32.DLL")
                imported_write_file_entry = payload.value("entry", std::string{});
            ASSERT_TRUE(payload.at("body_ranges").is_array()) << entity.source_id;
            for (const auto& range : payload.at("body_ranges")) {
                ASSERT_TRUE(range.is_object()) << entity.source_id << ": " << range.dump();
                ASSERT_TRUE(range.at("start").is_string()) << entity.source_id << ": " << range.dump();
                ASSERT_TRUE(range.at("end").is_string()) << entity.source_id << ": " << range.dump();
            }
            named_function_count += !name.empty() ? 1U : 0U;
            function_names.insert(name);
            if (name == "get_raw_ptd") {
                EXPECT_EQ(payload.value("calling_convention", std::string{}), "__thiscall") << payload.dump();
                ASSERT_TRUE(payload.contains("parameters")) << payload.dump();
                ASSERT_TRUE(payload.at("parameters").is_array()) << payload.dump();
                EXPECT_TRUE(payload.at("parameters").empty()) << payload.dump();
                global_namespace_thiscall_receiver_found = true;
            }
            if (name == "filler_engine_a")
                function_signature_link_found = payload.value("return_type_id", std::string{}) == "type.void";
            if (name == "update_entity_pointer") {
                update_entity_pointer_model = payload;
                ASSERT_TRUE(payload.contains("parameters")) << payload.dump();
                const auto& parameters = payload.at("parameters");
                ASSERT_TRUE(parameters.is_array()) << payload.dump();
                ASSERT_EQ(parameters.size(), 2U) << payload.dump();
                EXPECT_EQ(parameters[0].value("name", std::string{}), "param_1") << payload.dump();
                EXPECT_EQ(parameters[1].value("name", std::string{}), "param_2") << payload.dump();
                EXPECT_TRUE(parameters[0].contains("type_id")) << payload.dump();
                EXPECT_TRUE(parameters[1].contains("type_id")) << payload.dump();
                update_entity_pointer_parameters_found = true;
            }
            if (name == "qsort") {
                qsort_model = payload;
                ASSERT_TRUE(payload.contains("parameters")) << payload.dump();
                const auto& parameters = payload.at("parameters");
                ASSERT_TRUE(parameters.is_array()) << payload.dump();
                ASSERT_EQ(parameters.size(), 4U) << payload.dump();
                for (std::size_t index{}; index < parameters.size(); ++index) {
                    EXPECT_EQ(parameters[index].value("name", std::string{}), "param_" + std::to_string(index + 1U))
                        << payload.dump();
                    EXPECT_FALSE(parameters[index].value("type_id", std::string{}).empty()) << payload.dump();
                    EXPECT_EQ(parameters[index].value("ordinal", 0U), index) << payload.dump();
                }
                qsort_parameters_found = true;
            }
        } else if (entity.kind == "symbol") {
            const auto payload =
                parse_json_with_context(entity.payload_json, entity.kind + " entity " + entity.source_id);
            ASSERT_TRUE(payload.at("name").is_string()) << entity.source_id;
            EXPECT_FALSE(payload.at("name").get<std::string>().empty()) << entity.source_id;
            ASSERT_TRUE(payload.at("namespace").is_string()) << entity.source_id;
            ASSERT_TRUE(payload.at("symbol_type").is_string()) << entity.source_id;
            ASSERT_TRUE(payload.at("source").is_string()) << entity.source_id;
            EXPECT_TRUE(payload.at("name_status") == "source_name" ||
                        payload.at("name_status") == "source_name_missing") << entity.source_id;
            if (payload.at("name") == "engine_state") {
                named_global_payload = payload.dump();
                named_global_symbol_found = true;
            }
        } else if (entity.kind == "data_type") {
            const auto payload =
                parse_json_with_context(entity.payload_json, entity.kind + " entity " + entity.source_id);
            ASSERT_TRUE(payload.contains("model")) << entity.source_id;
            const auto& model = payload.at("model");
            ASSERT_TRUE(model.is_object()) << entity.source_id;
            ASSERT_TRUE(model.at("id").is_string()) << entity.source_id;
            ASSERT_TRUE(model.at("name").is_string()) << entity.source_id;
            ASSERT_TRUE(model.at("kind").is_string()) << entity.source_id;
            inferred_crt_unique_namespace_type_found |=
                model.value("namespace_name", std::string{}).starts_with("crt::unique::");
            singleton_generated_category_collapsed |=
                model.value("name", std::string{}) == "s_0_u_8" &&
                model.value("namespace_name", std::string{}) == "tag::PROPVARIANT";
            data_type_kinds.emplace(model.at("kind").get<std::string>());
            data_type_ids.emplace(model.at("id").get<std::string>());
            data_type_models_by_id.emplace(model.at("id").get<std::string>(), model);
            const auto dynamic_type_id = model.value("dynamic_type_id", std::string{});
            if (!dynamic_type_id.empty()) {
                ADD_FAILURE() << "Default GZF migration must lower dynamic descriptors: " << model.dump();
            }
            if (model.value("id", std::string{}).starts_with("ghidra.dynamic.instance.")) {
                EXPECT_TRUE(model.value("kind", std::string{}) == "structure" ||
                            model.value("kind", std::string{}) == "array") << model.dump();
                if (model.value("kind", std::string{}) == "structure" &&
                    model.value("size", 0U) > 0U && !model.at("fields").empty())
                    materialized_dynamic_type_names.emplace(model.value("name", std::string{}));
            }
            unwind_info_static_type_found |= model.value("namespace_name", std::string{}) == "UNWIND" &&
                                             model.value("name", std::string{}) == "INFO" &&
                                             model.value("kind", std::string{}) == "structure";
            if (model.value("name", std::string{}) == "ulong") {
                EXPECT_TRUE(model.value("id", std::string{}).starts_with("ghidra.type.")) << model.dump();
                EXPECT_EQ(model.value("kind", std::string{}), "unsigned_integer") << model.dump();
                EXPECT_EQ(model.value("size", 0U), 4U) << model.dump();
                nominal_ulong_builtin_preserved = true;
            }
            if (model.at("kind") == "structure") {
                for (const auto& field : model.at("fields"))
                    EXPECT_NE(field.value("name", std::string{}), "_padding_") << model.dump();
            }
            normalized_void_type_found |= model.at("id") == "type.void" && model.at("name") == "void_t" &&
                                          model.at("kind") == "void";
            if (model.at("kind") == "pointer") {
                // Ghidra's negative default pointer width is metadata, not a byte count; the target architecture
                // must choose the native pointer size when the normalized descriptor keeps this value at zero.
                ++pointer_type_count;
                EXPECT_LE(model.value("size", 0U), 16U) << entity.source_id << ": " << model.dump();
                EXPECT_LE(model.value("alignment", 0U), 16U) << entity.source_id << ": " << model.dump();
            }
        } else if (entity.kind == "defined_data") {
            const auto payload =
                parse_json_with_context(entity.payload_json, entity.kind + " entity " + entity.source_id);
            ASSERT_TRUE(payload.contains("address")) << payload.dump();
            ASSERT_TRUE(payload.contains("data_type_id")) << payload.dump();
            ASSERT_TRUE(payload.contains("is_string_data")) << payload.dump();
            ++typed_defined_data_count;
            if (payload.value("byte_length", 0U) > 0U)
                ++sized_defined_data_count;
            if (payload.value("address", std::string{}) == "0x140000080") {
                rich_header_instance_type_id = payload.value("data_type_id", std::string{});
                rich_header_extent_materialized = payload.value("byte_length", 0U) > 0U &&
                                                  rich_header_instance_type_id.starts_with(
                                                      "ghidra.dynamic.instance.");
            }
        } else if (entity.kind == "generated_source_file") {
            const auto payload =
                parse_json_with_context(entity.payload_json, entity.kind + " entity " + entity.source_id);
            const auto& model = payload.at("model");
            ASSERT_TRUE(model.at("id").is_string());
            ASSERT_TRUE(model.at("relative_path").is_string());
            ASSERT_TRUE(model.at("members").is_array());
            ASSERT_FALSE(model.at("members").empty()) << model.dump();
            const auto file_id = model.at("id").get<std::string>();
            const auto relative_path = model.at("relative_path").get<std::string>();
            inferred_crt_unique_namespace_header_found |=
                relative_path.starts_with("types/ghidra/crt/unique/");
            EXPECT_TRUE(file_id.starts_with("generated-source:")) << model.dump();
            EXPECT_TRUE(relative_path.starts_with("types/ghidra/") ||
                        relative_path.starts_with("types/dynamic_types/")) << model.dump();
            EXPECT_TRUE(relative_path.ends_with(".h")) << model.dump();
            EXPECT_EQ(relative_path.find("ghidra_type_"), std::string::npos) << model.dump();
            EXPECT_EQ(relative_path.find(".."), std::string::npos) << model.dump();
            EXPECT_EQ(relative_path.find('\\'), std::string::npos) << model.dump();
            EXPECT_EQ(model.at("kind"), "header") << model.dump();
            EXPECT_EQ(model.at("order_mode"), "manual") << model.dump();
            EXPECT_TRUE(generated_source_file_ids.emplace(file_id).second) << model.dump();
            EXPECT_TRUE(generated_source_paths.emplace(relative_path).second) << model.dump();
            generated_source_file_member_counts.emplace(file_id, model.at("members").size());
            for (const auto& imported_member : model.at("members")) {
                ASSERT_TRUE(imported_member.is_object()) << model.dump();
                ASSERT_EQ(imported_member.value("entity_kind", std::string{}), "type") << model.dump();
                ASSERT_EQ(imported_member.value("role", std::string{}), "declaration") << model.dump();
                const auto type_id = imported_member.value("entity_id", std::string{});
                ASSERT_FALSE(type_id.empty()) << model.dump();
                EXPECT_TRUE(generated_source_file_ids_by_type_id.emplace(type_id, file_id).second) << model.dump();
                EXPECT_TRUE(generated_source_paths_by_type_id.emplace(type_id, relative_path).second) << model.dump();
                generated_source_file_members++;
            }
            generated_source_file_found = true;
        } else if (entity.kind == "reference") {
            ASSERT_FALSE(entity.reference_batch.empty()) << entity.source_id;
            EXPECT_TRUE(entity.payload_json.empty()) << entity.source_id;
            EXPECT_LE(entity.reference_batch.size(),
                      recode::core::contracts::maximum_migration_reference_batch_rows) << entity.source_id;
            typed_reference_batch_seen = true;
            for (const auto& reference : entity.reference_batch) {
                EXPECT_FALSE(reference.source.space.empty()) << entity.source_id;
                EXPECT_TRUE(reference.target.has_value()) << entity.source_id;
                EXPECT_FALSE(reference.source_reference) << entity.source_id;
                const bool is_ghidra_external_entry_point =
                    reference.kind == recode::core::ReferenceKind::external_reference &&
                    reference.source.space == "ghidra-key" &&
                    reference.source.offset == std::numeric_limits<std::uint64_t>::max() - 1U;
                EXPECT_EQ(reference.entry_point, is_ghidra_external_entry_point) << entity.source_id;
                exported_entry_point_reference_found |= is_ghidra_external_entry_point;
                if (reference.location_kind == recode::core::ReferenceLocationKind::stack) {
                    EXPECT_TRUE(reference.stack_offset.has_value()) << entity.source_id;
                    EXPECT_TRUE(reference.target->space.name().starts_with("stack")) << entity.source_id;
                } else if (reference.location_kind == recode::core::ReferenceLocationKind::register_location) {
                    EXPECT_TRUE(reference.target->space.name().starts_with("register")) << entity.source_id;
                }
                EXPECT_EQ(reference.provenance, "ghidra_gzf") << entity.source_id;
            }
        } else if (entity.kind == "program") {
            program_payload = entity.payload_json;
        } else if (entity.kind == "instruction") {
            ASSERT_FALSE(entity.instruction_batch.empty()) << entity.source_id;
            EXPECT_TRUE(entity.payload_json.empty()) << entity.source_id;
            EXPECT_LE(entity.instruction_batch.size(),
                      recode::core::contracts::maximum_migration_instruction_batch_rows) << entity.source_id;
            EXPECT_EQ(entity.record_count(), entity.instruction_batch.size()) << entity.source_id;
            typed_instruction_batch_seen = true;
            for (const auto& instruction : entity.instruction_batch) {
                EXPECT_FALSE(instruction.key.entity.empty()) << entity.source_id;
                EXPECT_FALSE(instruction.key.address.space.empty()) << entity.source_id;
                EXPECT_GT(instruction.length, 0U) << entity.source_id;
                EXPECT_LE(instruction.length, instruction.bytes.size()) << entity.source_id;
                EXPECT_LE(instruction.length, 16U) << entity.source_id;
                EXPECT_FALSE(instruction.mnemonic.empty()) << entity.source_id;
                if (previous_migrated_instruction_address)
                    EXPECT_LT(*previous_migrated_instruction_address, instruction.key.address) << entity.source_id;
                previous_migrated_instruction_address = instruction.key.address;
                if (instruction.mnemonic != "UNKNOWN")
                    ++decoded_instruction_count;
                const auto address = instruction.key.address.offset;
                const bool ram = instruction.key.address.space == "ram";
                if (ram && address == 0x14000130bULL &&
                    instruction.flow.kind == recode::core::FlowKind::branch) {
                    ASSERT_TRUE(instruction.flow.target.has_value()) << entity.source_id;
                    EXPECT_EQ(instruction.flow.target->offset, 0x1400012b0ULL) << entity.source_id;
                    direct_tail_target_found = true;
                }
            }
        } else if (entity.kind == "string") {
            const auto payload =
                parse_json_with_context(entity.payload_json, entity.kind + " entity " + entity.source_id);
            ASSERT_TRUE(payload.at("string_value_status").is_string()) << entity.source_id;
            const auto status = payload.at("string_value_status").get<std::string>();
            EXPECT_TRUE(status == "decoded_from_saved_memory" || status == "memory_bytes_unavailable")
                << entity.source_id;
            if (status == "decoded_from_saved_memory") {
                ASSERT_TRUE(payload.at("string_value").is_string()) << entity.source_id;
                ++decoded_string_count;
            }
        } else if (entity.kind == "memory_bytes") {
            EXPECT_TRUE(entity.payload_json.empty())
                << "Initialized bytes use the typed memory-region transport: " << entity.source_id;
            ASSERT_TRUE(entity.memory_region.has_value()) << entity.source_id;
            const auto& memory = *entity.memory_region;
            const auto& region = memory.region;
            const auto& bytes = memory.bytes;
            EXPECT_EQ(region.id.value(), entity.source_id);
            EXPECT_TRUE(region.initialized);
            ASSERT_EQ(region.range.start.space, region.range.end.space);
            ASSERT_LE(region.range.start.offset, region.range.end.offset);
            EXPECT_EQ(bytes.size(), region.range.end.offset - region.range.start.offset + 1U) << entity.source_id;
            constexpr std::array<std::uint8_t, 16U> expected_image_header{
                0x4dU, 0x5aU, 0x90U, 0x00U, 0x03U, 0x00U, 0x00U, 0x00U,
                0x04U, 0x00U, 0x00U, 0x00U, 0xffU, 0xffU, 0x00U, 0x00U};
            const std::span<const std::uint8_t> exact_bytes{bytes};
            image_header_bytes_found |= region.range.start.space.name() == "ram" &&
                region.range.start.offset == 0x140000000ULL && exact_bytes.size() >= expected_image_header.size() &&
                std::ranges::equal(expected_image_header, exact_bytes.first(expected_image_header.size()));
        } else if (entity.kind == "memory_file_bytes") {
            const auto payload =
                parse_json_with_context(entity.payload_json, entity.kind + " entity " + entity.source_id);
            ASSERT_TRUE(payload.at("original_bytes_hex").is_string()) << entity.source_id;
            EXPECT_FALSE(payload.contains("modified_bytes_hex"))
                << "Modified bytes are reconstructed from bounded memory sub-blocks and must not be duplicated in the primary-input payload";
            source_file_header_bytes_found =
                payload.at("original_bytes_hex").get<std::string>().starts_with("4d5a90000300000004000000ffff0000");
        }
    }

    EXPECT_EQ(manifest->format_id, "ghidra.gzf");
    EXPECT_EQ(counts["program"], 1U);
    EXPECT_EQ(counts["function"], manifest_functions->total);
    EXPECT_EQ(counts["symbol"], manifest_family_total("symbol"));
    EXPECT_EQ(counts["data_type"], manifest_family_total("data_type"));
    EXPECT_LT(counts["generated_source_file"], data_type_ids.size());
    EXPECT_EQ(counts["defined_data"], manifest_family_total("defined_data"));
    EXPECT_EQ(typed_defined_data_count, counts["defined_data"]);
    EXPECT_GT(sized_defined_data_count, 0U)
        << "Defined data must retain a bounded type-derived extent for address-backed Listing objects";

    const auto context_model = std::ranges::find_if(data_type_models_by_id, [](const auto& entry) {
        return entry.second.value("name", std::string{}) == "_CONTEXT_u_256_s_1" &&
               entry.second.value("kind", std::string{}) == "structure";
    });
    ASSERT_NE(context_model, data_type_models_by_id.end());
    const auto find_field = [](const nlohmann::json& model, std::string_view field_name)
        -> const nlohmann::json* {
        if (!model.contains("fields") || !model.at("fields").is_array())
            return nullptr;
        const auto found = std::ranges::find_if(model.at("fields"), [&](const auto& field) {
            return field.value("name", std::string{}) == field_name;
        });
        return found == model.at("fields").end() ? nullptr : &*found;
    };
    const auto verify_static_array_member = [&](std::string_view field_name, std::uint32_t count,
                                                std::uint32_t expected_size) {
        const auto* field = find_field(context_model->second, field_name);
        ASSERT_NE(field, nullptr) << field_name;
        const auto array_id = field->at("type_id").get<std::string>();
        ASSERT_TRUE(data_type_models_by_id.contains(array_id)) << array_id;
        const auto& array_type = data_type_models_by_id.at(array_id);
        EXPECT_EQ(array_type.value("kind", std::string{}), "array") << array_type.dump();
        EXPECT_EQ(array_type.value("element_count", 0U), count) << array_type.dump();
        EXPECT_EQ(array_type.value("size", 0U), expected_size) << array_type.dump();
        const auto element_id = array_type.value("element_type", std::string{});
        ASSERT_TRUE(data_type_models_by_id.contains(element_id)) << array_type.dump();
        const auto& element_type = data_type_models_by_id.at(element_id);
        EXPECT_EQ(element_type.value("name", std::string{}), "_M128A") << element_type.dump();
        EXPECT_EQ(element_type.value("size", 0U), 16U) << element_type.dump();
    };
    verify_static_array_member("Header", 2U, 32U);
    verify_static_array_member("Legacy", 8U, 128U);

    const auto rich_header_model = std::ranges::find_if(data_type_models_by_id, [](const auto& entry) {
        return entry.second.value("name", std::string{}) == "RICH_HEADER" &&
               entry.second.value("namespace_name", std::string{}) == "IMAGE";
    });
    ASSERT_NE(rich_header_model, data_type_models_by_id.end());
    const auto& rich_header = rich_header_model->second;
    EXPECT_EQ(rich_header.value("kind", std::string{}), "unknown") << rich_header.dump();
    EXPECT_EQ(rich_header.value("size", 0U), 0U) << rich_header.dump();
    EXPECT_TRUE(rich_header.at("fields").empty()) << rich_header.dump();
    EXPECT_TRUE(rich_header.value("dynamic_type_id", std::string{}).empty()) << rich_header.dump();
    EXPECT_TRUE(rich_header_extent_materialized)
        << "The saved RICH_HEADER Data row must point to an address-specific ordinary descriptor";
    ASSERT_TRUE(data_type_models_by_id.contains(rich_header_instance_type_id)) << rich_header_instance_type_id;
    const auto& rich_instance = data_type_models_by_id.at(rich_header_instance_type_id);
    EXPECT_EQ(rich_instance.value("name", std::string{}), "IMAGE_RICH_HEADER_140000080") << rich_instance.dump();
    EXPECT_EQ(rich_instance.value("kind", std::string{}), "structure") << rich_instance.dump();
    EXPECT_GT(rich_instance.value("size", 0U), 0U) << rich_instance.dump();
    EXPECT_FALSE(rich_instance.at("fields").empty()) << rich_instance.dump();

    const auto image_base_offset = std::ranges::find_if(data_type_models_by_id, [](const auto& entry) {
        return entry.second.value("name", std::string{}) == "ImageBaseOffset32";
    });
    ASSERT_NE(image_base_offset, data_type_models_by_id.end());
    EXPECT_EQ(image_base_offset->second.value("kind", std::string{}), "pointer")
        << image_base_offset->second.dump();
    EXPECT_EQ(image_base_offset->second.value("size", 0U), 4U) << image_base_offset->second.dump();
    EXPECT_EQ(image_base_offset->second.value("element_type", std::string{}), "type.void")
        << image_base_offset->second.dump();

    std::size_t recovered_relative_pointer_field_count{};
    std::size_t recovered_relative_pointer_count{};
    for (const auto& [owner_id, owner] : data_type_models_by_id) {
        if (owner.value("kind", std::string{}) != "structure")
            continue;
        const auto* base_class_array = find_field(owner, "pBaseClassArray");
        if (base_class_array == nullptr)
            continue;
        ++recovered_relative_pointer_field_count;
        auto relative_pointer_type_id = base_class_array->at("type_id").get<std::string>();
        for (std::size_t depth{}; depth < 8U; ++depth) {
            const auto type = data_type_models_by_id.find(relative_pointer_type_id);
            ASSERT_NE(type, data_type_models_by_id.end()) << owner_id << " -> " << relative_pointer_type_id;
            const auto kind = type->second.value("kind", std::string{});
            if (kind != "pointer" && kind != "typedef")
                break;
            if (kind == "pointer") {
                ++recovered_relative_pointer_count;
            }
            relative_pointer_type_id = type->second.value("element_type", std::string{});
            ASSERT_FALSE(relative_pointer_type_id.empty()) << type->second.dump();
        }
    }
    EXPECT_GT(recovered_relative_pointer_field_count, 0U)
        << "Expected imported structure fields to retain the source relative-pointer chain";
    EXPECT_GE(recovered_relative_pointer_count, 2U)
        << "Expected imported relative-pointer members to retain their pointer type chain";

    EXPECT_EQ(counts["string"], manifest_family_total("string"));
    EXPECT_GT(decoded_string_count, 0U);
    EXPECT_EQ(counts["instruction"], manifest_family_total("instruction"));
    EXPECT_TRUE(typed_instruction_batch_seen);
    EXPECT_GT(decoded_instruction_count, 0U);
    EXPECT_TRUE(direct_tail_target_found);
    const auto reference_table_row_count = std::ranges::fold_left(
        std::views::filter(*source_catalog, [](const auto& table) {
            return table.indexed_column == -1 && (table.name == "FROM REFS" || table.name == "TO REFS");
        }), std::uint64_t{}, [](std::uint64_t total, const auto& table) { return total + table.record_count; });
    EXPECT_GT(reference_table_row_count, 0U);
    EXPECT_EQ(counts["reference_storage"], 0U);
    EXPECT_EQ(counts["database_record"], 0U);
    EXPECT_GT(counts["reference"], 0U);
    EXPECT_EQ(counts["bookmark"], manifest_family_total("bookmark"));
    EXPECT_EQ(counts["comment"], manifest_family_total("comment"));
    EXPECT_EQ(counts["memory_block"], 10U);
    EXPECT_EQ(counts["memory_sub_block"], 11U);
    EXPECT_EQ(counts["memory_file_bytes"], 1U);
    EXPECT_GT(counts["memory_bytes"], 0U);
    EXPECT_GT(counts["reference"], 0U);
    EXPECT_TRUE(named_global_symbol_found) << named_global_payload;
    ASSERT_FALSE(named_global_payload.empty());
    const auto named_global = parse_json_with_context(named_global_payload, "named global symbol payload");
    EXPECT_EQ(named_global.at("name"), "engine_state");
    EXPECT_EQ(named_global.at("namespace"), "");
    ASSERT_TRUE(named_global.contains("data_type_id")) << named_global_payload;
    EXPECT_EQ(named_global.at("data_type_id"), "type.uint4") << named_global_payload;
    EXPECT_TRUE(normalized_void_type_found);
    EXPECT_TRUE(data_type_kinds.contains("union"))
        << "The GZF Composite Data Types Is Union flag must survive datatype normalization";
    bool migrated_union_found{};
    for (const auto& type_id : source_union_type_ids) {
        const auto model = data_type_models_by_id.find(type_id);
        if (model == data_type_models_by_id.end())
            continue;
        EXPECT_EQ(model->second.at("kind"), "union") << model->second.dump();
        migrated_union_found |= model->second.at("kind") == "union";
    }
    EXPECT_TRUE(migrated_union_found)
        << "At least one source row marked Is Union must be present as a union in the migrated datatype models";
    EXPECT_TRUE(nominal_ulong_builtin_preserved)
        << "Ghidra's Windows `ulong` builtin must keep its nominal identity; a four-byte width alone does not make "
           "it interchangeable with `uint4` in C++ declarations";
    EXPECT_GT(pointer_type_count, 0U);
    EXPECT_TRUE(function_signature_link_found);
    ASSERT_TRUE(wcsncmp_model.is_object()) << "The checked-in GZF fixture must retain its wcsncmp declaration";
    ASSERT_EQ(wcsncmp_model.at("parameters").size(), 3U) << wcsncmp_model.dump();
    for (std::size_t index{}; index < 2U; ++index) {
        const auto parameter_type_id = wcsncmp_model.at("parameters")[index].at("type_id").get<std::string>();
        ASSERT_TRUE(data_type_models_by_id.contains(parameter_type_id)) << wcsncmp_model.dump();
        const auto& pointer_type = data_type_models_by_id.at(parameter_type_id);
        ASSERT_EQ(pointer_type.at("kind"), "pointer") << pointer_type.dump();
        const auto element_type_id = pointer_type.at("element_type").get<std::string>();
        ASSERT_TRUE(data_type_models_by_id.contains(element_type_id)) << pointer_type.dump();
        const auto& wide_character_type = data_type_models_by_id.at(element_type_id);
        EXPECT_TRUE(wide_character_type.value("name", std::string{}) == "wchar_t" ||
                    wide_character_type.value("name", std::string{}) == "wchar16" ||
                    wide_character_type.value("name", std::string{}) == "wchar32" ||
                    wide_character_type.value("name", std::string{}) == "wchar_t_")
            << "Ghidra reports wcsncmp parameters as wchar_t*. The migration input must preserve the wide-character "
               "datatype instead of collapsing it to an integer alias: "
            << wcsncmp_model.dump() << "\n" << wide_character_type.dump();
        auto resolved_character_id = element_type_id;
        auto resolved_character = data_type_models_by_id.find(resolved_character_id);
        for (std::size_t depth{}; depth < 8U && resolved_character != data_type_models_by_id.end() &&
                                   resolved_character->second.value("kind", std::string{}) == "typedef";
             ++depth) {
            resolved_character_id = resolved_character->second.at("element_type").get<std::string>();
            resolved_character = data_type_models_by_id.find(resolved_character_id);
        }
        ASSERT_NE(resolved_character, data_type_models_by_id.end()) << wide_character_type.dump();
        const auto resolved_character_name = resolved_character->second.value("name", std::string{});
        EXPECT_TRUE(resolved_character_name == "wchar_t" || resolved_character_name == "wchar16" ||
                    resolved_character_name == "wchar32")
            << "The wchar_t alias must ultimately resolve to a Ghidra wide-character built-in, not type.intN: "
            << resolved_character->second.dump();
    }
    EXPECT_TRUE(global_namespace_thiscall_receiver_found);
    EXPECT_TRUE(imported_write_file_library_preserved)
        << "The GZF External Manager library namespace must survive function normalization";
    EXPECT_EQ(imported_write_file_entry, imported_write_file_global_address)
        << "An imported GZF FunctionSnapshot must use the corresponding __imp_WriteFile IAT slot";
    EXPECT_TRUE(imported_write_file_global_found)
        << "The __imp_WriteFile IAT slot must be promoted as a searchable global symbol";
    EXPECT_FALSE(materialized_dynamic_type_names.empty())
        << "The GZF fixture must produce ordinary descriptors from its dynamic datatype instances";
    EXPECT_TRUE(unwind_info_static_type_found)
        << "The static UNWIND::INFO header type must remain available alongside the dynamic data type";
    EXPECT_TRUE(one_byte_ret_body_range_found)
        << "Ghidra's one-byte RET function must retain its authoritative body range in the normalized snapshot";
    EXPECT_GT(default_return_sentinel_count, 0U)
        << "The fixture must exercise Ghidra's ID-0 default return-type sentinel";
    EXPECT_TRUE(generated_source_file_found);
    EXPECT_TRUE(inferred_crt_unique_namespace_type_found)
        << "Long GZF namespace components sharing `__crt_unique` must be moved under `crt::unique`";
    EXPECT_TRUE(inferred_crt_unique_namespace_header_found)
        << "Generated GZF headers must use the inferred nested CRT namespace directory";
    EXPECT_TRUE(singleton_generated_category_collapsed)
        << "A generated `u_0` scope should collapse when the inferred type name repeats that component";
    EXPECT_LT(generated_source_file_members, data_type_ids.size());
    EXPECT_LE(generated_source_file_ids.size(), generated_source_file_members);
    EXPECT_EQ(generated_source_file_ids_by_type_id.size(), generated_source_file_members);
    EXPECT_EQ(generated_source_paths_by_type_id.size(), generated_source_file_members);
    EXPECT_EQ(generated_source_paths.size(), generated_source_file_ids.size());
    // Ghidra stores TYPEDESC's generated union helper below a category named after the owner. This storage category
    // must not become a C++ namespace when the owner structure is the only entity associated with its name.
    constexpr std::string_view typedesc_owner_id{"ghidra.type.72057594037928245"};
    constexpr std::string_view typedesc_union_id{"ghidra.type.72057594037928246"};
    const auto composite_table = std::ranges::find_if(*source_catalog, [](const auto& table) {
        return table.name == "Composite Data Types" && table.indexed_column == -1;
    });
    const auto component_table = std::ranges::find_if(*source_catalog, [](const auto& table) {
        return table.name == "Component Data Types" && table.indexed_column == -1;
    });
    ASSERT_NE(composite_table, source_catalog->end());
    ASSERT_NE(component_table, source_catalog->end());
    const auto composite_rows = gzf::GzfDatabaseReader::read_table_records(output.path(), *composite_table);
    const auto component_rows = gzf::GzfDatabaseReader::read_table_records(output.path(), *component_table);
    ASSERT_TRUE(composite_rows.has_value());
    ASSERT_TRUE(component_rows.has_value());
    constexpr std::string_view ghidra_type_prefix{"ghidra.type."};
    const auto owner_row = std::ranges::find(
        *composite_rows, std::string{typedesc_owner_id.substr(ghidra_type_prefix.size())},
        &gzf::GzfDatabaseRecord::key);
    const auto nested_union_row = std::ranges::find(
        *composite_rows, std::string{typedesc_union_id.substr(ghidra_type_prefix.size())},
        &gzf::GzfDatabaseRecord::key);
    ASSERT_NE(owner_row, composite_rows->end());
    ASSERT_NE(nested_union_row, composite_rows->end());
    EXPECT_EQ(field_value(owner_row->fields_json, "Name").get<std::string>(), "tagTYPEDESC");
    EXPECT_EQ(field_value(nested_union_row->fields_json, "Name").get<std::string>(), "tagTYPEDESC_u_0");
    EXPECT_TRUE(std::ranges::any_of(*component_rows, [&](const auto& component) {
        return field_value(component.fields_json, "Parent") ==
                   static_cast<std::uint64_t>(std::stoull(owner_row->key)) &&
               field_value(component.fields_json, "Data Type ID") ==
                   static_cast<std::uint64_t>(std::stoull(nested_union_row->key));
    })) << "The fixture must preserve the owner-to-generated-union component relationship";
    ASSERT_TRUE(data_type_models_by_id.contains(std::string{typedesc_owner_id}));
    ASSERT_TRUE(data_type_models_by_id.contains(std::string{typedesc_union_id}));
    EXPECT_EQ(data_type_models_by_id.at(std::string{typedesc_owner_id}).at("namespace_name").get<std::string>(), "tag");
    EXPECT_EQ(data_type_models_by_id.at(std::string{typedesc_union_id}).at("namespace_name").get<std::string>(), "tag");
    const auto typedesc_union_path = generated_source_paths_by_type_id.find(std::string{typedesc_union_id});
    ASSERT_NE(typedesc_union_path, generated_source_paths_by_type_id.end());
    EXPECT_TRUE(typedesc_union_path->second.starts_with("types/ghidra/tag/"));
    EXPECT_EQ(typedesc_union_path->second.find("/TYPEDESC/"), std::string::npos)
        << "The generated member type's Ghidra category must not become a source directory";
    // This fixture also contains a repeated DEC family. Validate the complete GZF prepass and type-model path,
    // not only the shared prefix planner: the namespace, sibling structures, and anonymous nested helpers must
    // all agree on the consumed DEC prefix.
    std::set<std::string, std::less<>> dec_namespace_type_names;
    for (const auto& [type_id, model] : data_type_models_by_id) {
        static_cast<void>(type_id);
        if (model.value("namespace_name", std::string{}) == "tag::DEC")
            dec_namespace_type_names.emplace(model.value("name", std::string{}));
    }
    std::string dec_namespace_diagnostic;
    for (const auto& [type_id, model] : data_type_models_by_id) {
        const auto name = model.value("name", std::string{});
        const auto namespace_name = model.value("namespace_name", std::string{});
        if (name.find("DEC") != std::string::npos || namespace_name.find("DEC") != std::string::npos)
            dec_namespace_diagnostic += type_id + ": " + namespace_name + "::" + name + "\n";
    }
    EXPECT_TRUE(dec_namespace_type_names.contains("u_2")) << dec_namespace_diagnostic;
    EXPECT_TRUE(dec_namespace_type_names.contains("u_8")) << dec_namespace_diagnostic;
    EXPECT_TRUE(dec_namespace_type_names.contains("u_2_s_0")) << dec_namespace_diagnostic;
    EXPECT_TRUE(dec_namespace_type_names.contains("u_8_s_0")) << dec_namespace_diagnostic;
    for (const auto& type_id : data_type_ids) {
        const auto file = generated_source_file_ids_by_type_id.find(type_id);
        bool expected_file{};
        if (type_id.starts_with("type.")) {
            expected_file = false;
        } else {
            const auto model = data_type_models_by_id.find(type_id);
            if (model != data_type_models_by_id.end() &&
                model->second.value("kind", std::string{}) == "unknown" &&
                model->second.value("size", 0U) == 0U)
                continue;
            expected_file = model == data_type_models_by_id.end() ||
                            !(model->second.value("kind", std::string{}) == "unknown" &&
                              model->second.value("size", 0U) == 0U);
        }
        EXPECT_EQ(file != generated_source_file_ids_by_type_id.end(), expected_file)
            << type_id << (data_type_models_by_id.contains(type_id) ? data_type_models_by_id.at(type_id).dump()
                                                                   : std::string{});
    }
    for (const auto& [type_id, model] : data_type_models_by_id) {
        const auto category = model.value("namespace_name", std::string{});
        if (category.empty())
            continue;
        const auto path = generated_source_paths_by_type_id.find(type_id);
        if (model.value("kind", std::string{}) == "unknown" && model.value("size", 0U) == 0U) {
            EXPECT_EQ(path, generated_source_paths_by_type_id.end()) << model.dump();
            continue;
        }
        ASSERT_NE(path, generated_source_paths_by_type_id.end()) << model.dump();
        EXPECT_TRUE(path->second.starts_with("types/ghidra/") ||
                    path->second.starts_with("types/dynamic_types/")) << model.dump();
    }
    for (const auto& [file_id, member_count] : generated_source_file_member_counts) {
        if (file_id.starts_with("generated-source:types/dynamic_types/"))
            continue;
        EXPECT_LE(member_count, gzf::GzfSourceFileGrouping::maximum_members_per_file) << file_id;
    }
    bool entity_type_has_category_path{};
    for (const auto& [type_id, model] : data_type_models_by_id) {
        if (model.value("name", std::string{}) != "Entity" ||
            model.value("namespace_name", std::string{}) != "engine")
            continue;
        const auto type_path = generated_source_paths_by_type_id.find(type_id);
        ASSERT_NE(type_path, generated_source_paths_by_type_id.end());
        EXPECT_EQ(type_path->second, "types/ghidra/engine/engine.h");
        const auto file_id = generated_source_file_ids_by_type_id.find(type_id);
        ASSERT_NE(file_id, generated_source_file_ids_by_type_id.end());
        const auto file_members = generated_source_file_member_counts.find(file_id->second);
        ASSERT_NE(file_members, generated_source_file_member_counts.end());
        EXPECT_GT(file_members->second, 1U)
            << "Types from the same namespace must share a header: " << model.dump();
        entity_type_has_category_path = true;
        break;
    }
    EXPECT_TRUE(entity_type_has_category_path);
    EXPECT_LT(data_type_ids.size(), counts["data_type"])
        << "Canonical built-ins and duplicate Ghidra aliases must share one type identity";
    // Confirms the checked-in Program archive promotes PacketControlFlags bitfield IDs to real base types and ranges.
    const auto packet_control_flags = std::ranges::find_if(data_type_models_by_id, [](const auto& entry) {
        return entry.second.value("name", std::string{}) == "PacketControlFlags";
    });
    ASSERT_NE(packet_control_flags, data_type_models_by_id.end());
    EXPECT_EQ(packet_control_flags->second.at("size"), 4U);
    const auto& packet_fields = packet_control_flags->second.at("fields");
    ASSERT_EQ(packet_fields.size(), 4U);
    constexpr std::array<std::tuple<std::uint32_t, std::uint32_t, std::uint32_t>, 4> packet_layout{
        std::tuple{0U, 0U, 1U}, std::tuple{0U, 1U, 3U}, std::tuple{0U, 4U, 4U}, std::tuple{1U, 0U, 8U}};
    for (std::size_t index{}; index < packet_layout.size(); ++index) {
        const auto& field = packet_fields[index];
        const auto [byte_offset, bit_offset, bit_size] = packet_layout[index];
        EXPECT_EQ(field.at("offset"), byte_offset);
        EXPECT_EQ(field.at("length"), 1U);
        EXPECT_EQ(field.at("bit_offset"), bit_offset);
        EXPECT_EQ(field.at("bit_size"), bit_size);
        EXPECT_EQ(field.at("type_id"), "type.uint4");
    }
    ASSERT_TRUE(data_type_models_by_id.contains("type.uint4"));
    EXPECT_EQ(data_type_models_by_id.at("type.uint4").at("kind"), "unsigned_integer");
    EXPECT_EQ(data_type_models_by_id.at("type.uint4").at("size"), 4U);

    // Built-in DB rows omit widths that Ghidra resolves through Program DataOrganization; these concrete assertions
    // protect the fields used by Entity layout and the scalar types referenced by imported function signatures.
    ASSERT_TRUE(data_type_models_by_id.contains("type.int4"));
    EXPECT_EQ(data_type_models_by_id.at("type.int4").at("name"), "int4");
    EXPECT_EQ(data_type_models_by_id.at("type.int4").at("kind"), "signed_integer");
    EXPECT_EQ(data_type_models_by_id.at("type.int4").at("size"), 4U);
    ASSERT_TRUE(data_type_models_by_id.contains("type.int8"));
    EXPECT_EQ(data_type_models_by_id.at("type.int8").at("name"), "int8");
    EXPECT_EQ(data_type_models_by_id.at("type.int8").at("kind"), "signed_integer");
    EXPECT_EQ(data_type_models_by_id.at("type.int8").at("size"), 8U);
    ASSERT_TRUE(data_type_models_by_id.contains("ghidra.type.72057594037927958"));
    const auto& entity_type = data_type_models_by_id.at("ghidra.type.72057594037927958");
    EXPECT_EQ(entity_type.at("name"), "Entity");
    EXPECT_EQ(entity_type.at("namespace_name"), "engine");
    EXPECT_EQ(entity_type.at("size"), 24U);
    ASSERT_EQ(entity_type.at("fields").size(), 2U);
    EXPECT_EQ(entity_type.at("fields")[0].at("offset"), 8U)
        << "PDB filler at offset 0 must remain a layout gap before the first real member";
    EXPECT_EQ(entity_type.at("fields")[0].at("type_id"), "type.int4");
    EXPECT_EQ(entity_type.at("fields")[1].at("offset"), 16U)
        << "The real second member must retain its source offset";
    const auto entity_name_type_id = entity_type.at("fields")[1].at("type_id").get<std::string>();
    ASSERT_TRUE(data_type_models_by_id.contains(entity_name_type_id));
    EXPECT_EQ(data_type_models_by_id.at(entity_name_type_id).at("kind"), "pointer");
    EXPECT_EQ(data_type_models_by_id.at(entity_name_type_id).at("size"), 0U);
    const auto player_type = std::ranges::find_if(data_type_models_by_id, [](const auto& entry) {
        return entry.second.value("name", std::string{}) == "Player" &&
               entry.second.value("kind", std::string{}) == "structure";
    });
    ASSERT_NE(player_type, data_type_models_by_id.end());
    EXPECT_EQ(player_type->second.at("size"), 40U);
    const auto& player_fields = player_type->second.at("fields");
    ASSERT_EQ(player_fields.size(), source_player_member_count);
    ASSERT_EQ(player_fields.size(), 1U);
    EXPECT_EQ(player_fields.front().at("name"), "selected_weapon");
    EXPECT_EQ(player_fields.front().at("offset"), 32U)
        << "Removing PDB filler must preserve the real member offset and leave a 32-byte layout gap";
    ASSERT_TRUE(update_entity_pointer_model.is_object());
    EXPECT_EQ(update_entity_pointer_model.value("return_type_id", std::string{}), "type.int4");
    EXPECT_EQ(update_entity_pointer_model.value("calling_convention", std::string{}), "__cdecl");
    const auto& update_parameters = update_entity_pointer_model.at("parameters");
    ASSERT_EQ(update_parameters.size(), 2U);
    const auto update_entity_pointer_type_id = update_parameters[0].at("type_id").get<std::string>();
    ASSERT_TRUE(data_type_models_by_id.contains(update_entity_pointer_type_id));
    const auto& update_entity_pointer_type = data_type_models_by_id.at(update_entity_pointer_type_id);
    EXPECT_EQ(update_entity_pointer_type.at("kind"), "pointer");
    EXPECT_EQ(update_entity_pointer_type.at("element_type"), entity_type.at("id"));
    EXPECT_EQ(update_parameters[1].at("type_id"), "type.int4");

    ASSERT_TRUE(qsort_model.is_object());
    const auto& qsort_parameters = qsort_model.at("parameters");
    ASSERT_EQ(qsort_parameters.size(), 4U);
    EXPECT_EQ(qsort_model.value("return_type_id", std::string{}), "type.void");
    EXPECT_EQ(qsort_model.value("calling_convention", std::string{}), "__cdecl");
    const auto qsort_size_type_id = qsort_parameters[1].at("type_id").get<std::string>();
    ASSERT_TRUE(data_type_models_by_id.contains(qsort_size_type_id));
    const auto& qsort_size_alias = data_type_models_by_id.at(qsort_size_type_id);
    EXPECT_EQ(qsort_size_alias.at("kind"), "typedef");
    EXPECT_EQ(qsort_size_alias.at("name"), "ulong64");
    ASSERT_TRUE(data_type_models_by_id.contains(qsort_size_alias.at("element_type").get<std::string>()));
    const auto& qsort_size_base =
        data_type_models_by_id.at(qsort_size_alias.at("element_type").get<std::string>());
    EXPECT_EQ(qsort_size_base.at("kind"), "unsigned_integer");
    EXPECT_EQ(qsort_size_base.at("size"), 8U);
    const auto callback_pointer_id = qsort_parameters[3].at("type_id").get<std::string>();
    ASSERT_TRUE(data_type_models_by_id.contains(callback_pointer_id));
    const auto& callback_pointer = data_type_models_by_id.at(callback_pointer_id);
    EXPECT_EQ(callback_pointer.at("kind"), "pointer");
    ASSERT_TRUE(data_type_models_by_id.contains(callback_pointer.at("element_type").get<std::string>()));
    const auto& callback_signature =
        data_type_models_by_id.at(callback_pointer.at("element_type").get<std::string>());
    EXPECT_EQ(callback_signature.at("kind"), "function_definition");
    EXPECT_EQ(callback_signature.at("namespace_name"), "func")
        << "Frequent `__func_*` / `func_*` source families are normalized by the generic prefix rule";
    ASSERT_TRUE(callback_signature.at("function_signature").is_object());
    EXPECT_EQ(callback_signature.at("function_signature").at("return_type"), "type.int4");
    EXPECT_EQ(callback_signature.at("function_signature").at("calling_convention"), "__cdecl");
    ASSERT_EQ(callback_signature.at("function_signature").at("parameters").size(), 2U);
    EXPECT_EQ(callback_signature.at("source_archive"), "ghidra.gzf");
    EXPECT_TRUE(data_type_kinds.contains("structure"));
    EXPECT_TRUE(data_type_kinds.contains("union"));
    EXPECT_TRUE(data_type_kinds.contains("enumeration"));
    EXPECT_TRUE(data_type_kinds.contains("function_definition"));
    EXPECT_TRUE(data_type_kinds.contains("typedef"));
    EXPECT_TRUE(data_type_kinds.contains("pointer"));
    EXPECT_TRUE(data_type_kinds.contains("array"));
    EXPECT_TRUE(update_entity_pointer_parameters_found);
    EXPECT_TRUE(qsort_parameters_found);
    EXPECT_TRUE(direct_tail_target_found);
    EXPECT_TRUE(exported_entry_point_reference_found);
    EXPECT_TRUE(typed_reference_batch_seen);
    EXPECT_TRUE(image_header_bytes_found);
    EXPECT_TRUE(source_file_header_bytes_found);
    EXPECT_TRUE(function_names.contains("recursive_score"));
    EXPECT_TRUE(function_names.contains("mutual_alpha"));
    EXPECT_EQ(named_function_count, manifest_family_total("function"));
    EXPECT_GT(synthesized_import_count, 0U);
    EXPECT_TRUE(enter_critical_section_import_found);
    EXPECT_GE(function_names.size(), 356U);
    ASSERT_FALSE(program_payload.empty());
    const auto program = parse_json_with_context(program_payload, "Program entity payload");
    EXPECT_EQ(program.at("image_base"), "0x140000000");
    EXPECT_EQ(program.at("language_id"), "x86:LE:64:default");

    ASSERT_FALSE(progress.empty());
    // Extractor completion is intermediate; only the migration service may publish the terminal complete phase.
    EXPECT_EQ(progress.back().phase, "extraction");
    EXPECT_EQ(progress.back().completed_work, progress.back().total_work);
    EXPECT_TRUE(std::ranges::all_of(progress.back().entities, [](const auto& family) {
        return family.complete && family.completed == family.total;
    }));
    const auto manifest_total = std::accumulate(
        manifest->entities.begin(), manifest->entities.end(), std::uint64_t{},
        [](std::uint64_t total, const auto& family) { return total + family.completed; });
    const auto emitted_record_total = std::accumulate(
        entities.begin(), entities.end(), std::uint64_t{},
        [](std::uint64_t total, const auto& entity) {
            return total + static_cast<std::uint64_t>(entity.record_count());
        });
    EXPECT_EQ(manifest_total, emitted_record_total);
}

/// Verifies the explicit preservation switch still emits the shared dynamic descriptor unchanged.
TEST_F(GzfArchiveReaderTest, ExplicitDynamicPreservationRetainsProviderIdentity) {
    const TemporaryFile output{temporary_path("-preserve-dynamic.gbf")};
    const auto unpacked = gzf::GzfPackedItemReader::extract_database_file(GZF_TEST_FIXTURE_PATH, output.path());
    ASSERT_TRUE(unpacked.has_value()) << (unpacked ? "" : unpacked.error().message);
    const auto archive = gzf::GzfArchiveReader::inspect(GZF_TEST_FIXTURE_PATH);
    ASSERT_TRUE(archive.has_value()) << (archive ? "" : archive.error().message);
    recode::core::contracts::MigrationSourceInspection inspection;
    inspection.format = recode::core::contracts::MigrationFormat{
        "ghidra.gzf", "Ghidra (GZF)",
        {recode::core::contracts::MigrationSourceKind::file}, {".gzf"}};
    inspection.path = std::filesystem::canonical(GZF_TEST_FIXTURE_PATH);
    inspection.source_kind = recode::core::contracts::MigrationSourceKind::file;
    inspection.source_name = archive->item_name;
    inspection.source_size_bytes = archive->source_size_bytes;
    inspection.metadata_json = "{}";

    bool dynamic_descriptor_seen{};
    const recode::core::contracts::MigrationEntityHandler accept =
        [&](recode::core::contracts::MigrationEntity entity) -> recode::core::Result<void> {
            if (entity.kind != "data_type")
                return {};
            const auto payload = parse_json_with_context(entity.payload_json, "preserved dynamic datatype");
            const auto& model = payload.at("model");
            if (!model.contains("dynamic_type_id"))
                return {};
            EXPECT_EQ(model.value("kind", std::string{}), "unknown") << model.dump();
            EXPECT_EQ(model.value("size", 0U), 0U) << model.dump();
            EXPECT_FALSE(model.value("dynamic_type_id", std::string{}).empty()) << model.dump();
            dynamic_descriptor_seen = true;
            return std::unexpected(recode::core::Error::make(
                recode::core::DiagnosticCode::cancelled,
                "Stop once the preserved dynamic descriptor has been observed"));
        };
    const auto result = gzf::GzfEntityExtractor::extract(output.path(), inspection, accept, {}, true);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().code, recode::core::DiagnosticCode::cancelled);
    EXPECT_TRUE(dynamic_descriptor_seen);
}

/// Verifies native unpacking rejects a corrupt streamed ZIP descriptor and removes its partial database output.
TEST_F(GzfArchiveReaderTest, RejectsCorruptDataDescriptor) {
    const TemporaryFile damaged{temporary_path("-damaged.gzf")};
    const TemporaryFile output{temporary_path("-damaged.gbf")};
    std::ifstream input{GZF_TEST_FIXTURE_PATH, std::ios::binary};
    ASSERT_TRUE(input);
    std::vector<char> bytes(std::filesystem::file_size(GZF_TEST_FIXTURE_PATH));
    input.read(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    ASSERT_EQ(input.gcount(), static_cast<std::streamsize>(bytes.size()));
    bytes.back() ^= 0x01;
    {
        std::ofstream corrupted{damaged.path(), std::ios::binary};
        ASSERT_TRUE(corrupted);
        corrupted.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
        ASSERT_TRUE(corrupted);
    }

    const auto extracted = gzf::GzfPackedItemReader::extract_database_file(damaged.path(), output.path());
    ASSERT_FALSE(extracted.has_value());
    EXPECT_NE(extracted.error().message.find("data descriptor"), std::string::npos);
    EXPECT_FALSE(std::filesystem::exists(output.path()));
}

/// Verifies the checked-in source uses the expected Ghidra Program container and retains its declared expansion size.
TEST_F(GzfArchiveReaderTest, AcceptsPackedProgramHeader) {
    const auto inspected = gzf::GzfArchiveReader::inspect(GZF_TEST_FIXTURE_PATH);
    ASSERT_TRUE(inspected.has_value()) << (inspected ? "" : inspected.error().message);
    EXPECT_EQ(inspected->content_type, "Program");
    EXPECT_EQ(inspected->item_name, "test_analyzers_integration.exe");
        EXPECT_GT(inspected->uncompressed_size_bytes, 0U);
    EXPECT_GT(inspected->zip_offset, 0U);
    EXPECT_GT(inspected->source_size_bytes, 0U);
}

/// Verifies a misleading `.gzf` suffix cannot bypass the Java stream and packed-item signature checks.
TEST_F(GzfArchiveReaderTest, RejectsWrongPackedItemMagic) {
    const auto path = temporary_path(".gzf");
    {
        std::ofstream output(path, std::ios::binary);
        ASSERT_TRUE(output);
        std::array<char, 96U> bytes{};
        bytes.fill('x');
        output.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    }
    const auto inspected = gzf::GzfArchiveReader::inspect(path);
    std::error_code cleanup_error;
    std::filesystem::remove(path, cleanup_error);
    ASSERT_FALSE(inspected.has_value());
    EXPECT_NE(inspected.error().message.find("ObjectStream header"), std::string::npos);
}

/// Verifies the GZF provider accepts only one file and does not mistake a folder for an archive source.
TEST_F(GzfArchiveReaderTest, RejectsDirectorySources) {
    const auto path = std::filesystem::temp_directory_path() /
                      ("recode-gzf-folder-" +
                       std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::error_code filesystem_error;
    ASSERT_TRUE(std::filesystem::create_directory(path, filesystem_error));
    const auto inspected = gzf::GzfArchiveReader::inspect(path);
    std::filesystem::remove(path, filesystem_error);
    ASSERT_FALSE(inspected.has_value());
    EXPECT_NE(inspected.error().message.find("regular file"), std::string::npos);
}


} // namespace recode::services::migrators::ghidra::gzf::tests
