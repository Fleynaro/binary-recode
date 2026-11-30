// Module purpose: This module verifies data-type descriptor invariants and canonical serialization behavior. The checks
// protect the shared core contracts that runtime persistence and analysis depend on.
module;

#include <gtest/gtest.h>

export module recode.core.tests.data_types;

import recode.core;
import std;

namespace recode::core::tests {
namespace {

/// Minimal provider used to verify the generic dynamic datatype contract independently from GZF and RPC.
class TestDynamicDataType final : public DynamicDataType {
public:
    /// Creates a test provider with a chosen identity and optional deliberately invalid extent.
    /// @param provider_id Stable registry identity used by the test.
    /// @param malformed When true, reports a layout extending beyond the supplied sample.
    explicit TestDynamicDataType(std::string provider_id, bool malformed = false)
        : provider_id_(std::move(provider_id)), malformed_(malformed) {}

    /// Returns the test provider identity for registry lookup.
    /// @return A view into the provider-owned identity string.
    [[nodiscard]] std::string_view provider_id() const noexcept override { return provider_id_; }
    /// Returns the bounded header sample expected by this fixture.
    /// @return Four bytes.
    [[nodiscard]] std::size_t maximum_read_size() const noexcept override { return 4U; }
    /// Emits one fixed header node so registry layout validation can be tested independently from GZF.
    /// @param context Instance identity used to make the component ID stable and scoped.
    /// @param bytes Sample that must contain the complete four-byte header.
    /// @return One valid header layout or a truncated-sample diagnostic.
    [[nodiscard]] std::expected<DynamicDataTypeLayout, std::string> get_all_components(
        const DynamicDataTypeContext& context, std::span<const std::uint8_t> bytes) const override {
        if (bytes.size() < 4U)
            return std::unexpected("The sample is shorter than the header");
        DynamicDataTypeLayout result;
        result.display_name = "TestDynamic";
        result.byte_length = malformed_ ? 5U : 4U;
        result.components.push_back(DynamicDataTypeComponent{
            .id = std::string{context.data_type_id} + ".header",
            .name = "Header",
            .type_id = "type.uint4",
            .type_name = "dword",
            .offset = 0U,
            .length = 4U,
        });
        return result;
    }

private:
    /// Identity retained for the lifetime of this test provider.
    std::string provider_id_;
    /// Test switch that exercises rejection of a provider overclaiming its instance extent.
    bool malformed_{};
};

/// Verifies a dynamic provider resolves one address-specific component tree through the shared registry.
TEST(CoreDynamicDataTypeTest, RegistryResolvesAndValidatesProviderLayouts) {
    DynamicDataTypeRegistry registry;
    const auto registered = registry.register_type(std::make_shared<TestDynamicDataType>("test.dynamic"));
    ASSERT_TRUE(registered.has_value());

    const std::array bytes{std::uint8_t{1U}, std::uint8_t{2U}, std::uint8_t{3U}, std::uint8_t{4U}};
    const DynamicDataTypeContext context{
        .data_type_id = "type.record", .address_offset = 0x1000U, .architecture = "x86:LE:64",
        .big_endian = false, .maximum_component_nodes = 8U};
    const auto layout = registry.get_all_components("test.dynamic", context, bytes);
    ASSERT_TRUE(layout.has_value()) << layout.error();
    EXPECT_EQ(layout->display_name, "TestDynamic");
    EXPECT_EQ(layout->byte_length, 4U);
    ASSERT_EQ(layout->components.size(), 1U);
    EXPECT_EQ(layout->components.front().id, "type.record.header");
    EXPECT_EQ(layout->components.front().length, 4U);
}

/// Verifies registration and resolution reject duplicate IDs, excessive samples, and invalid provider extents.
TEST(CoreDynamicDataTypeTest, RegistryRejectsDuplicateProvidersAndInvalidLayouts) {
    DynamicDataTypeRegistry registry;
    ASSERT_TRUE(registry.register_type(std::make_shared<TestDynamicDataType>("test.dynamic")));
    EXPECT_FALSE(registry.register_type(std::make_shared<TestDynamicDataType>("test.dynamic")));

    const std::array bytes{std::uint8_t{1U}, std::uint8_t{2U}, std::uint8_t{3U}, std::uint8_t{4U}};
    const DynamicDataTypeContext context{
        .data_type_id = "type.record", .address_offset = 0U, .architecture = "x86:LE:64",
        .big_endian = false, .maximum_component_nodes = 8U};
    EXPECT_FALSE(registry.get_all_components("missing.dynamic", context, bytes));
    const std::array oversized_sample{std::uint8_t{1U}, std::uint8_t{2U}, std::uint8_t{3U}, std::uint8_t{4U},
                                      std::uint8_t{5U}};
    EXPECT_FALSE(registry.get_all_components("test.dynamic", context, oversized_sample));

    DynamicDataTypeRegistry invalid_registry;
    ASSERT_TRUE(invalid_registry.register_type(std::make_shared<TestDynamicDataType>("test.invalid", true)));
    EXPECT_FALSE(invalid_registry.get_all_components("test.invalid", context, bytes));
}

/// Verifies component offsets are parent-relative, zero-length tail components are valid, and invalid bit ranges fail.
TEST(CoreDynamicDataTypeTest, LayoutValidationChecksNestedAndBitFieldBounds) {
    DynamicDataTypeLayout layout{
        .display_name = "Nested",
        .byte_length = 4U,
        .alignment = 4U,
        .components = {DynamicDataTypeComponent{
            .id = "root.inner", .name = "Inner", .type_id = "type.inner", .type_name = "Inner",
            .offset = 0U, .length = 4U,
            .children = {DynamicDataTypeComponent{
                .id = "root.inner.tail", .name = "Tail", .type_id = "type.uint1", .type_name = "byte",
                .offset = 4U, .length = 0U,
            }},
        }},
    };
    EXPECT_FALSE(validate_dynamic_data_type_layout(layout, 4U, 8U));

    layout.components.front().children.front().offset = 5U;
    EXPECT_TRUE(validate_dynamic_data_type_layout(layout, 4U, 8U).has_value());
    EXPECT_FALSE(dynamic_data_type_component_count(layout.components, 1U).has_value());

    layout.components.front().children.clear();
    layout.components.front().bit_offset = 31U;
    layout.components.front().bit_size = 2U;
    EXPECT_TRUE(validate_dynamic_data_type_layout(layout, 4U, 8U).has_value());
}

/// Verifies stable dynamic provider identity survives the canonical type event codec.
TEST(CoreDynamicDataTypeTest, TypeEventPreservesDynamicProviderIdentity) {
    DataTypeDescriptor type;
    type.id = "ghidra.type.dynamic-unwind";
    type.name = "PEx64_UnwindInfo";
    type.kind = DataTypeKind::unknown;
    type.dynamic_type_id = "ghidra.app.util.bin.format.pe.PEx64UnwindInfoDataType";

    const auto fields = events::decode_fields(events::encode_data_type(ProjectId{"test-project"}, type));
    EXPECT_EQ(fields.at("dynamic_type_id"), type.dynamic_type_id);
    EXPECT_TRUE(events::has_supported_type_event_schema(events::type_event_schema_version, fields));
    EXPECT_FALSE(events::has_supported_type_event_schema(6U, fields));
}

/// Verifies that a complete structure graph survives the deterministic event field codec.
/// Stable child IDs and layout metadata are asserted because replay must not reconstruct them from display text.
TEST(CoreDataTypeTest, CompleteStructurePayloadPreservesStableChildren) {
    DataTypeDescriptor type;
    type.id = "type.player";
    type.path = "game";
    type.name = "Player";
    type.kind = DataTypeKind::structure;
    type.size = 16;
    type.alignment = 8;
    type.fields.push_back(DataTypeField{"field.health", "health", "type.uint64", 8, 8, 0, 0, 1, "Health points"});
    type.enum_values.push_back(DataTypeEnumValue{"enum.unused", "Unused", -1, 0, "Sentinel"});
    type.function_signature = DataTypeFunctionSignature{
        "type.void", {{"parameter.callback", "callback", "type.callback", 0, "rcx", "Callback argument"}},
        "cdecl",     true,
        false,       false,
        false,       ""};

    const auto fields = events::decode_fields(events::encode_data_type(ProjectId{"test-project"}, type));
    EXPECT_EQ(fields.at("id"), "type.player");
    EXPECT_EQ(fields.at("field.0.id"), "field.health");
    EXPECT_EQ(fields.at("field.0.offset"), "8");
    EXPECT_EQ(fields.at("field.0.bit_offset"), "0");
    EXPECT_EQ(fields.at("field.0.bit_size"), "0");
    EXPECT_EQ(fields.at("field.0.comment"), "Health points");
    EXPECT_EQ(fields.at("enum.0.value"), "-1");
    EXPECT_EQ(fields.at("enum.0.comment"), "Sentinel");
    EXPECT_EQ(fields.at("signature.parameter.0.type_id"), "type.callback");
    EXPECT_EQ(fields.at("signature.parameter.0.comment"), "Callback argument");
}

/// Verifies unions retain their independent type kind through core serialization and composite validation.
TEST(CoreDataTypeTest, UnionPayloadPreservesKindAndOverlappingMembers) {
    DataTypeDescriptor type;
    type.id = "type.value-overlay";
    type.name = "ValueOverlay";
    type.kind = DataTypeKind::union_type;
    type.size = 8U;
    type.alignment = 8U;
    type.fields = {DataTypeField{"field.pointer", "value", "type.pointer", 0U, 8U, 0U, 0U, 0U, {}},
                   DataTypeField{"field.integer", "value", "type.uint64", 0U, 8U, 0U, 0U, 1U, {}}};

    resolve_data_type_field_names(type);
    EXPECT_EQ(type.fields[0].name, "value");
    EXPECT_EQ(type.fields[1].name, "value_");
    EXPECT_FALSE(validate_data_type_layout(type).has_value());

    const auto fields = events::decode_fields(events::encode_data_type(ProjectId{"test-project"}, type));
    EXPECT_EQ(fields.at("kind"), "union");
    EXPECT_EQ(events::parse_data_type_kind(fields.at("kind")), DataTypeKind::union_type);
    EXPECT_EQ(fields.at("field.1.offset"), "0");
}

/// Verifies bitfields sharing storage, overlapping bit alternatives, and overlapping ordinary fields remain valid data.
TEST(CoreDataTypeTest, CompositeLayoutAllowsBitFieldAndOrdinaryOverlapAlternatives) {
    DataTypeDescriptor type;
    type.id = "type.flags";
    type.name = "Flags";
    type.kind = DataTypeKind::structure;
    type.size = 8;
    type.alignment = 4;
    type.fields = {
        {"field.ready", "ready", "type.uint32", 0, 4, 0, 1, 0, "Ready flag"},
        {"field.mode", "mode", "type.uint32", 0, 4, 1, 3, 1, "Mode bits"},
        {"field.count", "count", "type.uint32", 4, 4, 0, 0, 2, "Item count"},
    };

    EXPECT_FALSE(validate_data_type_layout(type).has_value());

    type.fields[1].bit_offset = 0;
    EXPECT_FALSE(validate_data_type_layout(type).has_value());

    type.fields[1].bit_size = 0;
    type.fields[1].bit_offset = 0;
    EXPECT_FALSE(validate_data_type_layout(type).has_value());
}

/// Verifies a generated file owns mixed entity membership and deterministic manual layout metadata.
TEST(CoreGeneratedSourceTest, FileLayoutKeepsMixedMembersAndOrderPolicy) {
    GeneratedSourceFile file;
    file.id = "source-file.module-header";
    file.relative_path = "modules/player.h";
    file.kind = GeneratedSourceFileKind::header;
    file.order_mode = GeneratedSourceOrderMode::manual;
    file.sort_key = "name";
    file.group_by_namespace = true;
    file.namespace_order = {"game", "game::detail"};
    file.members = {
        {GeneratedSourceEntityKind::function, "function.open", GeneratedSourceEntityRole::declaration},
        {GeneratedSourceEntityKind::data_type, "type.player", GeneratedSourceEntityRole::declaration},
        {GeneratedSourceEntityKind::function, "function.close", GeneratedSourceEntityRole::declaration},
        {GeneratedSourceEntityKind::global, "global.count", GeneratedSourceEntityRole::declaration},
    };

    EXPECT_FALSE(validate_generated_source_file(file).has_value());
    const auto draft = events::generated_source_file_state_changed(
        ProjectId{"project"}, file, CorrelationId{"correlation"}, true);
    const auto fields = events::decode_fields(draft.payload);
    EXPECT_EQ(draft.event_type, "GeneratedSourceFileStateChanged");
    EXPECT_EQ(fields.at("relative_path"), "modules/player.h");
    EXPECT_EQ(fields.at("order_mode"), "manual");
    EXPECT_EQ(fields.at("namespace.0"), "game");
    EXPECT_EQ(fields.at("member_count"), "4");
    EXPECT_EQ(fields.at("member.1.kind"), "type");
    EXPECT_EQ(fields.at("member.2.id"), "function.close");
    EXPECT_EQ(fields.at("member.3.role"), "declaration");
}

/// Verifies namespace directories preserve readable source spelling and normalize unsafe path components stably.
TEST(CoreGeneratedSourceTest, NamespacePathsMatchSourceNamesAndBoundUnsafeComponents) {
    EXPECT_EQ(generated_source_namespace_path("ClassDataTypes::BuyVehicleGameTransactionHttpTask"),
              (std::vector<std::string>{"ClassDataTypes", "BuyVehicleGameTransactionHttpTask"}));
    EXPECT_EQ(generated_source_namespace_path(""), (std::vector<std::string>{"_global"}));
    const auto unsafe = generated_source_path_component("Invalid Namespace/Name");
    EXPECT_LE(unsafe.size(), 48U);
    EXPECT_EQ(unsafe, generated_source_path_component("Invalid Namespace/Name"));
    EXPECT_EQ(unsafe.find('/'), std::string::npos);
}

/// Verifies the complete header path, including its filename, is shortened when a nested namespace exceeds the limit.
TEST(CoreGeneratedSourceTest, DeepNamespaceTypeHeaderPathsUseStableBoundedFallbacks) {
    const std::vector<std::string> ordinary_components{"ClassDataTypes", "BuyVehicleGameTransactionHttpTask"};
    const auto ordinary = generated_source_type_header_relative_path(
        "types/ghidra", ordinary_components, "BuyVehicleGameTransactionHttpTask.h", "ordinary_namespace");
    EXPECT_EQ(ordinary.generic_string(),
              "types/ghidra/ClassDataTypes/BuyVehicleGameTransactionHttpTask/BuyVehicleGameTransactionHttpTask.h");

    std::vector<std::string> deep_components;
    for (std::size_t index{}; index < 10U; ++index)
        deep_components.push_back("NamespaceComponentLong_" + std::to_string(index));
    const auto shortened = generated_source_type_header_relative_path(
        "types/ghidra", deep_components, "DeepType.h", "long::namespace::identity");
    EXPECT_LE(shortened.generic_string().size(), 150U);
    EXPECT_TRUE(shortened.generic_string().starts_with("types/ghidra/_nested_"));
    EXPECT_TRUE(shortened.generic_string().ends_with("/DeepType.h"));
    EXPECT_EQ(shortened,
              generated_source_type_header_relative_path("types/ghidra", deep_components, "DeepType.h",
                                                         "long::namespace::identity"));
}

/// Verifies bounded namespace paths retain the function's address-shard and per-function directory suffix.
TEST(CoreGeneratedSourceTest, DeepNamespaceGeneratedPathsPreserveNestedFunctionShards) {
    std::vector<std::string> deep_components;
    for (std::size_t index{}; index < 10U; ++index)
        deep_components.push_back("NamespaceComponentLong_" + std::to_string(index));
    const std::filesystem::path function_suffix{"FUN_1400/FUN_140001000/FUN_140001000.cpp"};
    const auto bounded = generated_source_namespaced_relative_path(
        "functions", deep_components, function_suffix, "stable.namespace.id");
    EXPECT_LE(bounded.generic_string().size(), 150U);
    EXPECT_TRUE(bounded.generic_string().starts_with("functions/_nested_"));
    EXPECT_TRUE(bounded.generic_string().ends_with(function_suffix.generic_string()));
    EXPECT_EQ(bounded, generated_source_namespaced_relative_path(
                           "functions", deep_components, function_suffix, "stable.namespace.id"));
}

/// Verifies recovered global headers share namespace path rules beneath their PE section directories.
TEST(CoreGeneratedSourceTest, GlobalHeaderPathsReuseNamespaceSanitationAndBoundedFallbacks) {
    EXPECT_EQ(generated_source_global_header_relative_path(".data", "engine::Player", "default.h", "ns.player")
                  .generic_string(),
              "globals/data/engine/Player/default.h");
    EXPECT_EQ(generated_source_global_header_relative_path(".pdata", "", "default_0001.h", "global")
                  .generic_string(),
              "globals/pdata/_global/default_0001.h");
    EXPECT_EQ(generated_source_global_header_relative_path("", "", "default.h", "unmapped")
                  .generic_string(),
              "globals/_unmapped/_global/default.h");
    std::vector<std::string> deep_namespace;
    std::string namespace_name;
    for (std::size_t index{}; index < 10U; ++index) {
        if (!namespace_name.empty())
            namespace_name += "::";
        namespace_name += "NamespaceComponentLong_" + std::to_string(index);
    }
    const auto bounded = generated_source_global_header_relative_path(".data", namespace_name,
                                                                      "default.h", "stable.namespace.id");
    EXPECT_LE(bounded.generic_string().size(), 150U);
    EXPECT_TRUE(bounded.generic_string().starts_with("globals/data/_nested_"));
}

/// Verifies global definitions are placed beside their declaration headers.
TEST(CoreGeneratedSourceTest, GlobalDefinitionPathPairsDefaultAndCustomHeaders) {
    EXPECT_EQ(generated_global_definition_relative_path("globals/default.h").generic_string(),
              "globals/default.cpp");
    EXPECT_EQ(generated_global_definition_relative_path("globals/shards/part_02.h").generic_string(),
              "globals/shards/part_02.cpp");
    EXPECT_EQ(generated_global_definition_relative_path("classes/Ped/Ped_.h").generic_string(),
              "classes/Ped/Ped_.cpp");
    EXPECT_EQ(generated_global_definition_relative_path("functions/main.h").generic_string(),
              "functions/main.cpp");
    EXPECT_TRUE(generated_global_definition_relative_path("globals/../functions/main.h").empty());
    EXPECT_TRUE(generated_global_definition_relative_path("../source/main.h").empty());
}

/// Verifies a private callback declaration moves into its sole owner's header while a shared one stays in place.
TEST(CoreGeneratedSourceTest, UniqueFunctionTypesStayBesideTheirOnlyOwningType) {
    GeneratedSourceFile owner_file;
    owner_file.id = "source.owner";
    owner_file.relative_path = "types/game/Owner/Owner.h";
    owner_file.order_mode = GeneratedSourceOrderMode::manual;
    owner_file.members = {
        {GeneratedSourceEntityKind::data_type, "type.owner", GeneratedSourceEntityRole::declaration},
        {GeneratedSourceEntityKind::data_type, "type.other", GeneratedSourceEntityRole::declaration},
    };
    GeneratedSourceFile callback_file;
    callback_file.id = "source.callbacks";
    callback_file.relative_path = "types/game/Callbacks/Callbacks.h";
    callback_file.order_mode = GeneratedSourceOrderMode::manual;
    callback_file.members = {
        {GeneratedSourceEntityKind::data_type, "type.private_callback", GeneratedSourceEntityRole::declaration},
        {GeneratedSourceEntityKind::data_type, "type.shared_callback", GeneratedSourceEntityRole::declaration},
    };
    GeneratedSourceFile second_owner_file;
    second_owner_file.id = "source.other";
    second_owner_file.relative_path = "types/game/Other/Other.h";
    second_owner_file.order_mode = GeneratedSourceOrderMode::manual;
    second_owner_file.members = {
        {GeneratedSourceEntityKind::data_type, "type.second_owner", GeneratedSourceEntityRole::declaration},
    };
    std::vector files{owner_file, callback_file, second_owner_file};
    const std::array function_types{std::string{"type.private_callback"}, std::string{"type.shared_callback"}};
    const std::array owners{
        GeneratedTypeFunctionOwner{"type.owner", "type.private_callback"},
        GeneratedTypeFunctionOwner{"type.owner", "type.shared_callback"},
        GeneratedTypeFunctionOwner{"type.second_owner", "type.shared_callback"},
    };

    localize_unique_generated_function_types(files, function_types, owners);

    ASSERT_EQ(files.size(), 3U);
    const auto owner = std::ranges::find(files, "source.owner", &GeneratedSourceFile::id);
    ASSERT_NE(owner, files.end());
    ASSERT_EQ(owner->members.size(), 3U);
    EXPECT_EQ(owner->members[0].entity_id, "type.private_callback");
    EXPECT_EQ(owner->members[1].entity_id, "type.owner");
    EXPECT_EQ(owner->members[2].entity_id, "type.other");
    const auto callbacks = std::ranges::find(files, "source.callbacks", &GeneratedSourceFile::id);
    ASSERT_NE(callbacks, files.end());
    ASSERT_EQ(callbacks->members.size(), 1U);
    EXPECT_EQ(callbacks->members[0].entity_id, "type.shared_callback");
}

/// Verifies adding or moving a generated-source member persists only one indexed owner row.
TEST(CoreGeneratedSourceTest, MemberAssignmentEventsAreIncrementalAndValidated) {
    const GeneratedSourceFileMember member{
        GeneratedSourceEntityKind::global, "global.score", GeneratedSourceEntityRole::declaration};
    const auto assigned = events::generated_source_member_state_changed(
        ProjectId{"project"}, "global-shard-0001", member, 3U, CorrelationId{"move"});
    const auto assigned_fields = events::decode_fields(assigned.payload);
    EXPECT_EQ(assigned.event_type, "GeneratedSourceMemberStateChanged");
    EXPECT_TRUE(events::has_supported_generated_source_member_state_fields_v1(assigned_fields));
    EXPECT_EQ(assigned_fields.at("entity_id"), "global.score");
    EXPECT_EQ(assigned_fields.at("ordinal"), "3");

    const auto removed = events::generated_source_member_removed(
        ProjectId{"project"}, "global-shard-0000", member, CorrelationId{"move"});
    const auto removed_fields = events::decode_fields(removed.payload);
    EXPECT_EQ(removed.event_type, "GeneratedSourceMemberRemoved");
    EXPECT_TRUE(events::has_supported_generated_source_member_removed_fields_v1(removed_fields));
}

/// Rejects generated-source paths and function role/extension mismatches before event persistence.
TEST(CoreGeneratedSourceTest, FileLayoutRejectsEscapesAndInvalidFunctionRoles) {
    GeneratedSourceFile file;
    file.id = "source-file.bad";
    file.relative_path = "../outside.cpp";
    file.kind = GeneratedSourceFileKind::implementation;
    EXPECT_TRUE(validate_generated_source_file(file).has_value());

    file.relative_path = "functions/f.h";
    file.kind = GeneratedSourceFileKind::header;
    file.members = {{GeneratedSourceEntityKind::function, "function.f", GeneratedSourceEntityRole::definition}};
    ASSERT_TRUE(validate_generated_source_file(file).has_value());
}

/// Verifies same-structure overlapping ranges are retained as alternative views while out-of-bounds fields fail.
TEST(CoreDataTypeTest, CompositeLayoutAllowsOverlapsAndRejectsOutOfBoundsFields) {
    DataTypeDescriptor type;
    type.id = "type.layout";
    type.name = "Layout";
    type.kind = DataTypeKind::structure;
    type.size = 8;
    type.fields = {
        {"field.first", "first", "type.uint32", 0, 4, 0, 0, 0, ""},
        {"field.second", "second", "type.uint32", 2, 4, 0, 0, 1, ""},
    };
    EXPECT_FALSE(validate_data_type_layout(type).has_value());

    type.fields[1].offset = 6;
    const auto out_of_bounds = validate_data_type_layout(type);
    ASSERT_TRUE(out_of_bounds.has_value());
    EXPECT_NE(out_of_bounds->find("declared type size"), std::string::npos);

    type.fields[1].offset = 4;
    EXPECT_FALSE(validate_data_type_layout(type).has_value());
}

/// Verifies canonical structure field names are unique and suffixes skip names already used by other fields.
TEST(CoreDataTypeTest, ResolvesRepeatedStructureFieldNamesBeforePersistence) {
    DataTypeDescriptor type;
    type.id = "type.duplicate-fields";
    type.name = "DuplicateFields";
    type.kind = DataTypeKind::structure;
    type.fields = {
        {"field.first", "value", "type.int32", 0U, 4U, 0U, 0U, 0U, {}},
        {"field.second", "value", "type.int32", 4U, 4U, 0U, 0U, 1U, {}},
        {"field.natural-suffix", "value_", "type.int32", 8U, 4U, 0U, 0U, 2U, {}},
        {"field.third", "value", "type.int32", 12U, 4U, 0U, 0U, 3U, {}},
    };

    EXPECT_TRUE(validate_data_type_layout(type).has_value());
    resolve_data_type_field_names(type);
    ASSERT_EQ(type.fields.size(), 4U);
    EXPECT_EQ(type.fields[0].name, "value");
    EXPECT_EQ(type.fields[1].name, "value_");
    EXPECT_EQ(type.fields[2].name, "value__");
    EXPECT_EQ(type.fields[3].name, "value_2");
    EXPECT_FALSE(validate_data_type_layout(type).has_value());
}

/// Verifies the canonical type-event factory resolves names even for callers that bypass project upsert commands.
TEST(CoreDataTypeTest, TypeEventsPersistResolvedStructureFieldNames) {
    DataTypeDescriptor type;
    type.id = "type.direct-event";
    type.name = "DirectEvent";
    type.kind = DataTypeKind::structure;
    type.fields = {
        {"field.first", "member", "type.int32", 0U, 4U, 0U, 0U, 0U, {}},
        {"field.second", "member", "type.int32", 4U, 4U, 0U, 0U, 1U, {}},
    };

    const auto event = events::type_state_changed(ProjectId{"project"}, type, CorrelationId{"field-uniqueness"});
    const auto fields = events::decode_fields(event.payload);
    EXPECT_EQ(fields.at("field.0.name"), "member");
    EXPECT_EQ(fields.at("field.1.name"), "member_");
    EXPECT_EQ(type.fields[1].name, "member") << "Event normalization must not mutate the caller's snapshot";
}

/// Verifies enum values are checked against their declared signed underlying width and duplicate identifiers fail.
TEST(CoreDataTypeTest, EnumValidationRejectsDuplicateNamesAndUnderlyingRangeErrors) {
    DataTypeDescriptor type;
    type.id = "type.small-enum";
    type.name = "SmallEnum";
    type.kind = DataTypeKind::enumeration;
    type.size = 1;
    type.alignment = 1;
    type.signed_value = true;
    type.enum_values = {{"enum.low", "Low", -128, 0, ""}, {"enum.high", "High", 127, 1, ""}};
    EXPECT_FALSE(validate_data_type_layout(type).has_value());

    type.enum_values[1].value = 128;
    ASSERT_TRUE(validate_data_type_layout(type).has_value());
    EXPECT_NE(validate_data_type_layout(type)->find("underlying type range"), std::string::npos);

    type.enum_values[1].name = "Low";
    type.enum_values[1].value = 0;
    ASSERT_TRUE(validate_data_type_layout(type).has_value());
    EXPECT_NE(validate_data_type_layout(type)->find("duplicated"), std::string::npos);
}

/// Verifies fixed enum storage rejects unsupported widths and unsigned negative constants.
TEST(CoreDataTypeTest, EnumValidationRejectsUnsupportedWidthAndNegativeUnsignedValues) {
    DataTypeDescriptor type;
    type.id = "type.wide-enum";
    type.name = "WideEnum";
    type.kind = DataTypeKind::enumeration;
    type.size = 3;
    type.alignment = 1;
    ASSERT_TRUE(validate_data_type_layout(type).has_value());
    EXPECT_NE(validate_data_type_layout(type)->find("size must be 1, 2, 4, or 8"), std::string::npos);

    type.size = 2;
    type.alignment = 2;
    type.enum_values = {{"enum.negative", "Negative", -1, 0, ""}};
    ASSERT_TRUE(validate_data_type_layout(type).has_value());
    EXPECT_NE(validate_data_type_layout(type)->find("unsigned underlying type range"), std::string::npos);
}

/// Verifies separately recovered bitfields with overlapping storage extents are retained as alternate views.
TEST(CoreDataTypeTest, CompositeLayoutAllowsOverlappingBitFieldStorageAlternatives) {
    DataTypeDescriptor type;
    type.id = "type.storage-units";
    type.name = "StorageUnits";
    type.kind = DataTypeKind::structure;
    type.size = 8;
    type.alignment = 4;
    type.fields = {
        {"field.low", "low", "type.uint32", 0, 4, 0, 1, 0, ""},
        {"field.high", "high", "type.uint32", 1, 4, 0, 1, 1, ""},
    };
    EXPECT_FALSE(validate_data_type_layout(type).has_value());
}

} // namespace
} // namespace recode::core::tests
