module;

#include <gtest/gtest.h>

export module recode.services.source_materialization.tests.global_initializer_planner;

import recode.core;
import recode.services.source_materialization;
import std;

namespace recode::services::source_materialization::tests {

TEST(GlobalInitializerPlanner, EmitsPrintableAsciiDirectlyAndEscapesNarrowStringBytesExactly) {
    const std::array bytes{static_cast<std::uint8_t>('_'), static_cast<std::uint8_t>('\\'),
                           static_cast<std::uint8_t>(0x7fU), static_cast<std::uint8_t>(0U)};

    const auto literal = GlobalInitializerPlanner::render_terminated_c_string_literal(bytes);

    ASSERT_TRUE(literal.has_value());
    EXPECT_EQ(*literal, "\"_\\\\\\177\"");
    EXPECT_FALSE(GlobalInitializerPlanner::render_terminated_c_string_literal(
                     std::span<const std::uint8_t>{bytes}.first(2U))
                     .has_value());
}

TEST(GlobalInitializerPlanner, RendersAsciiRttiNamesAsReadableStringLiterals) {
    constexpr std::string_view rtti_name{" Base Class Array'"};
    std::vector<std::uint8_t> bytes;
    bytes.reserve(rtti_name.size() + 1U);
    for (const auto character : rtti_name)
        bytes.push_back(static_cast<std::uint8_t>(character));
    bytes.push_back(0U);

    const auto literal = GlobalInitializerPlanner::render_terminated_c_string_literal(bytes);

    ASSERT_TRUE(literal.has_value());
    EXPECT_EQ(*literal, "\" Base Class Array'\"");
}

TEST(GlobalInitializerPlanner, EscapesQuotesAndLeavesNonAsciiBytesAsFixedWidthOctal) {
    const std::array bytes{static_cast<std::uint8_t>('A'), static_cast<std::uint8_t>('"'),
                           static_cast<std::uint8_t>(0xc3U), static_cast<std::uint8_t>(0xa9U),
                           static_cast<std::uint8_t>(0U)};

    const auto literal = GlobalInitializerPlanner::render_terminated_c_string_literal(bytes);

    ASSERT_TRUE(literal.has_value());
    EXPECT_EQ(*literal, "\"A\\\"\\303\\251\"");
}

TEST(GlobalInitializerPlanner, EmitsTypedFiniteFloatArrayValuesFromBinaryBytes) {
    core::DataTypeDescriptor scalar;
    scalar.id = "type.float";
    scalar.name = "float";
    scalar.kind = core::DataTypeKind::floating_point;
    scalar.size = 4U;

    core::DataTypeDescriptor array;
    array.id = "type.float_pair";
    array.name = "float_pair";
    array.kind = core::DataTypeKind::array;
    array.element_type = scalar.id;
    array.element_count = 2U;
    array.size = 8U;

    core::GeneratedGlobalSymbol global;
    global.id = "global.sum_coefficients";
    global.type_id = array.id;
    global.space = "ram";
    global.address = 0x1000U;
    global.size = 8U;

    core::SourceMaterializationGlobalInitializer snapshot;
    snapshot.global_id = global.id;
    snapshot.bytes = {0x00U, 0x00U, 0xc0U, 0x3fU, 0x00U, 0x00U, 0x00U, 0x3fU};
    snapshot.bytes_complete = true;
    snapshot.pointer_size = 8U;

    const std::array types{scalar, array};
    const auto plan = GlobalInitializerPlanner::plan(global, snapshot, types, [](std::string_view id) {
        if (id == "type.float")
            return std::string{"float"};
        return std::string{"float[2]"};
    });

    EXPECT_TRUE(plan.complete);
    EXPECT_EQ(plan.expression, "{1.5f, 0.5f}");
    EXPECT_TRUE(plan.diagnostics.empty());
}

TEST(GlobalInitializerPlanner, InfersZeroSizedPointerStorageAndResolvesAFunctionReference) {
    core::DataTypeDescriptor void_type;
    void_type.id = "type.void";
    void_type.name = "void";
    void_type.kind = core::DataTypeKind::void_type;

    core::DataTypeDescriptor pointer;
    pointer.id = "type.void_pointer";
    pointer.name = "void *";
    pointer.kind = core::DataTypeKind::pointer;
    pointer.element_type = void_type.id;
    // Imported Ghidra void-pointer descriptors may omit their size even when the target is x64.

    core::GeneratedGlobalSymbol global;
    global.id = "Symbols:871";
    global.name = "xfg_check_icall_fptr";
    global.type_id = pointer.id;
    global.space = "ram";
    global.address = 0x14000c1f0U;

    core::SourceMaterializationGlobalInitializer snapshot;
    snapshot.global_id = global.id;
    snapshot.bytes = {0x40U, 0x50U, 0x00U, 0x40U, 0x01U, 0x00U, 0x00U, 0x00U};
    snapshot.bytes_complete = true;
    snapshot.pointer_size = 8U;
    snapshot.pointer_targets = {{.slot_offset = 0U,
                                 .target_id = "function.check_icall_nop",
                                 .target_kind = core::GeneratedSourceEntityKind::function,
                                 .target_expression = "engine::check_icall_nop",
                                 .declaration_header_path = "functions/FUN_140005040/FUN_140005040.h",
                                 .target_space = "ram",
                                 .target_address = 0x140005040U,
                                 .type_compatible = true}};

    const std::array types{void_type, pointer};
    const auto plan = GlobalInitializerPlanner::plan(global, snapshot, types, [](std::string_view id) {
        return id == "type.void_pointer" ? std::string{"void*"} : std::string{};
    });

    ASSERT_TRUE(plan.complete) << "diagnostic count: " << plan.diagnostics.size();
    EXPECT_NE(plan.expression.find("&::engine::check_icall_nop"), std::string::npos) << plan.expression;
    EXPECT_EQ(plan.declaration_header_paths,
              (std::vector<std::string>{"functions/FUN_140005040/FUN_140005040.h"}));
    EXPECT_EQ(plan.dependency_entity_ids, (std::vector<std::string>{"function.check_icall_nop"}));
}

TEST(GlobalInitializerPlanner, InfersNestedArrayPointerExtentsAndSlotsFromCurrentTypeLayout) {
    core::DataTypeDescriptor integer;
    integer.id = "type.u32";
    integer.kind = core::DataTypeKind::unsigned_integer;
    integer.size = 4U;

    core::DataTypeDescriptor void_type;
    void_type.id = "type.void";
    void_type.kind = core::DataTypeKind::void_type;

    core::DataTypeDescriptor pointer;
    pointer.id = "type.void_pointer";
    pointer.kind = core::DataTypeKind::pointer;
    pointer.element_type = void_type.id;

    core::DataTypeDescriptor pointer_array;
    pointer_array.id = "type.pointer_pair";
    pointer_array.kind = core::DataTypeKind::array;
    pointer_array.element_type = pointer.id;
    pointer_array.element_count = 2U;

    core::DataTypeDescriptor inner;
    inner.id = "type.inner";
    inner.kind = core::DataTypeKind::structure;
    inner.fields = {{.id = "field.inner.pointers", .name = "pointers", .type_id = pointer_array.id,
                     .offset = 4U, .length = 0U}};

    core::DataTypeDescriptor outer;
    outer.id = "type.outer";
    outer.kind = core::DataTypeKind::structure;
    outer.fields = {{.id = "field.outer.count", .name = "count", .type_id = integer.id,
                     .offset = 0U, .length = 4U},
                    {.id = "field.outer.inner", .name = "inner", .type_id = inner.id,
                     .offset = 4U, .length = 0U}};

    const std::array types{integer, void_type, pointer, pointer_array, inner, outer};
    EXPECT_EQ(GlobalInitializerPlanner::infer_storage_extent(outer.id, types, 8U), std::optional<std::size_t>{24U});

    const auto slots = GlobalInitializerPlanner::collect_pointer_slots(outer.id, 24U, types, 8U);
    ASSERT_EQ(slots.size(), 2U);
    EXPECT_EQ(slots[0].offset, 8U);
    EXPECT_EQ(slots[1].offset, 16U);
}

TEST(GlobalInitializerPlanner, RetainsNarrowPointerStorageWidthForImageRelativeSlots) {
    core::DataTypeDescriptor target;
    target.id = "type.target";
    target.kind = core::DataTypeKind::structure;
    target.size = 8U;

    core::DataTypeDescriptor image_relative_pointer;
    image_relative_pointer.id = "type.image_relative_pointer";
    image_relative_pointer.kind = core::DataTypeKind::pointer;
    image_relative_pointer.element_type = target.id;
    image_relative_pointer.size = 4U;

    const std::array types{target, image_relative_pointer};
    const auto slots = GlobalInitializerPlanner::collect_pointer_slots(
        image_relative_pointer.id, 4U, types, 8U);

    ASSERT_EQ(slots.size(), 1U);
    EXPECT_EQ(slots.front().offset, 0U);
    EXPECT_EQ(slots.front().storage_width, 4U);
}

TEST(GlobalInitializerPlanner, InitializesNonNativePointerWidthAsUnsignedStorage) {
    core::DataTypeDescriptor target;
    target.id = "type.target";
    target.kind = core::DataTypeKind::structure;
    target.size = 8U;

    core::DataTypeDescriptor image_relative_pointer;
    image_relative_pointer.id = "type.image_relative_pointer";
    image_relative_pointer.kind = core::DataTypeKind::pointer;
    image_relative_pointer.element_type = target.id;
    image_relative_pointer.size = 4U;

    core::GeneratedGlobalSymbol global;
    global.id = "global.relative_pointer";
    global.type_id = image_relative_pointer.id;
    global.space = "ram";
    global.address = 0x1000U;
    global.size = 4U;

    core::SourceMaterializationGlobalInitializer snapshot;
    snapshot.global_id = global.id;
    snapshot.bytes = {0x10U, 0x20U, 0x30U, 0x40U};
    snapshot.bytes_complete = true;
    snapshot.pointer_size = 8U;

    const std::array types{target, image_relative_pointer};
    const auto plan = GlobalInitializerPlanner::plan(global, snapshot, types, [](std::string_view id) {
        if (id == "type.image_relative_pointer")
            return std::string{"uint4"};
        return std::string{"::Target"};
    });

    ASSERT_TRUE(plan.complete) << "diagnostic count: " << plan.diagnostics.size();
    EXPECT_EQ(plan.expression, "static_cast<uint4>(1076895760)");
}

TEST(GlobalInitializerPlanner, InitializesResolvedImageRelativePointersAsIntegralAliases) {
    core::DataTypeDescriptor target;
    target.id = "type.target";
    target.kind = core::DataTypeKind::structure;
    target.size = 8U;

    core::DataTypeDescriptor image_relative_pointer;
    image_relative_pointer.id = "type.image_relative_pointer";
    image_relative_pointer.kind = core::DataTypeKind::pointer;
    image_relative_pointer.element_type = target.id;
    image_relative_pointer.size = 4U;

    core::DataTypeDescriptor pointer_array;
    pointer_array.id = "type.pointer_array";
    pointer_array.kind = core::DataTypeKind::array;
    pointer_array.element_type = image_relative_pointer.id;
    pointer_array.element_count = 2U;
    pointer_array.size = 8U;

    core::GeneratedGlobalSymbol global;
    global.id = "global.base_class_array";
    global.type_id = pointer_array.id;
    global.space = "ram";
    global.address = 0x140010000ULL;
    global.size = 8U;

    core::SourceMaterializationGlobalInitializer snapshot;
    snapshot.global_id = global.id;
    snapshot.bytes = {0xf8U, 0x3bU, 0x01U, 0x00U, 0x78U, 0x3bU, 0x01U, 0x00U};
    snapshot.bytes_complete = true;
    snapshot.pointer_size = 8U;
    snapshot.pointer_targets = {
        {.slot_offset = 0U,
         .target_id = "global.base_class_descriptor.0",
         .target_kind = core::GeneratedSourceEntityKind::global,
         .target_expression = "rtti::BaseClassDescriptor0",
         .declaration_header_path = "globals/rtti.h",
         .target_space = "ram",
         .target_address = 0x140013bf8ULL,
         .image_relative_base = 0x140000000ULL,
         .type_compatible = true},
        {.slot_offset = 4U,
         .target_id = "global.base_class_descriptor.1",
         .target_kind = core::GeneratedSourceEntityKind::global,
         .target_expression = "rtti::BaseClassDescriptor1",
         .declaration_header_path = "globals/rtti.h",
         .target_space = "ram",
         .target_address = 0x140013b78ULL,
         .image_relative_base = 0x140000000ULL,
         .type_compatible = true},
    };

    const std::array types{target, image_relative_pointer, pointer_array};
    const auto plan = GlobalInitializerPlanner::plan(global, snapshot, types, [](std::string_view id) {
        if (id == "type.image_relative_pointer")
            return std::string{"::RTTI::BaseClassDescriptor_32____image_base_relative"};
        if (id == "type.pointer_array")
            return std::string{"::RTTI::BaseClassDescriptorArray"};
        return std::string{"::Target"};
    });

    ASSERT_TRUE(plan.complete) << "diagnostic count: " << plan.diagnostics.size();
    EXPECT_EQ(plan.expression,
              "{static_cast<::RTTI::BaseClassDescriptor_32____image_base_relative>(80888), "
              "static_cast<::RTTI::BaseClassDescriptor_32____image_base_relative>(80760)}");
    EXPECT_EQ(plan.declaration_header_paths, (std::vector<std::string>{"globals/rtti.h"}));
    EXPECT_EQ(plan.dependency_entity_ids,
              (std::vector<std::string>{"global.base_class_descriptor.0", "global.base_class_descriptor.1"}));
}

TEST(GlobalInitializerPlanner, PreservesBytesForUnusualNonNativePointerWidth) {
    core::DataTypeDescriptor target;
    target.id = "type.target";
    target.kind = core::DataTypeKind::structure;
    target.size = 8U;

    core::DataTypeDescriptor relative_storage;
    relative_storage.id = "type.relative_storage";
    relative_storage.kind = core::DataTypeKind::pointer;
    relative_storage.element_type = target.id;
    relative_storage.size = 3U;

    core::GeneratedGlobalSymbol global;
    global.id = "global.relative_storage";
    global.type_id = relative_storage.id;
    global.space = "ram";
    global.address = 0x1000U;
    global.size = 3U;

    core::SourceMaterializationGlobalInitializer snapshot;
    snapshot.global_id = global.id;
    snapshot.bytes = {0x10U, 0x20U, 0x30U};
    snapshot.bytes_complete = true;
    snapshot.pointer_size = 8U;

    const std::array types{target, relative_storage};
    const auto plan = GlobalInitializerPlanner::plan(global, snapshot, types, [](std::string_view id) {
        if (id == "type.relative_storage")
            return std::string{"::re::unknown_bytes<3U>"};
        return std::string{"::Target"};
    });

    ASSERT_TRUE(plan.complete) << "diagnostic count: " << plan.diagnostics.size();
    EXPECT_EQ(plan.expression,
              "{{::std::byte{0x10}, ::std::byte{0x20}, ::std::byte{0x30}}}");
}

TEST(GlobalInitializerPlanner, RecursesIntoStructureFieldsAndResolvesFunctionPointerArrays) {
    core::DataTypeDescriptor integer;
    integer.id = "type.u32";
    integer.name = "uint32_t";
    integer.kind = core::DataTypeKind::unsigned_integer;
    integer.size = 4U;

    core::DataTypeDescriptor function;
    function.id = "type.function";
    function.name = "function";
    function.kind = core::DataTypeKind::function_definition;

    core::DataTypeDescriptor function_pointer;
    function_pointer.id = "type.function_pointer";
    function_pointer.name = "function_pointer";
    function_pointer.kind = core::DataTypeKind::pointer;
    function_pointer.element_type = function.id;
    function_pointer.size = 8U;

    core::DataTypeDescriptor handlers;
    handlers.id = "type.handlers";
    handlers.name = "handlers";
    handlers.kind = core::DataTypeKind::array;
    handlers.element_type = function_pointer.id;
    handlers.element_count = 2U;
    handlers.size = 16U;

    core::DataTypeDescriptor object;
    object.id = "type.dispatch";
    object.name = "Dispatch";
    object.kind = core::DataTypeKind::structure;
    object.size = 20U;
    object.fields = {{.id = "field.count", .name = "count", .type_id = integer.id, .offset = 0U,
                      .length = 4U, .ordinal = 0U},
                     {.id = "field.handlers", .name = "handlers", .type_id = handlers.id, .offset = 4U,
                      .length = 16U, .ordinal = 1U}};

    core::GeneratedGlobalSymbol global;
    global.id = "global.dispatch";
    global.type_id = object.id;
    global.space = "ram";
    global.address = 0x1000U;
    global.size = 20U;

    core::SourceMaterializationGlobalInitializer snapshot;
    snapshot.global_id = global.id;
    snapshot.bytes = {0x07U, 0x00U, 0x00U, 0x00U,
                      0x00U, 0x20U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U,
                      0x00U, 0x30U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U};
    snapshot.bytes_complete = true;
    snapshot.pointer_size = 8U;
    snapshot.pointer_targets = {{.slot_offset = 4U,
                                 .target_id = "function.update",
                                 .target_kind = core::GeneratedSourceEntityKind::function,
                                 .target_expression = "engine::update",
                                 .declaration_header_path = "functions/update.h",
                                 .target_space = "ram",
                                 .target_address = 0x2000U,
                                 .type_compatible = true},
                                {.slot_offset = 12U,
                                 .target_id = "function.destroy",
                                 .target_kind = core::GeneratedSourceEntityKind::function,
                                 .target_expression = "engine::destroy",
                                 .declaration_header_path = "functions/destroy.h",
                                 .target_space = "ram",
                                 .target_address = 0x3000U,
                                 .type_compatible = true}};

    const std::array types{integer, function, function_pointer, handlers, object};
    const auto plan = GlobalInitializerPlanner::plan(global, snapshot, types, [](std::string_view id) {
        if (id == "type.u32")
            return std::string{"std::uint32_t"};
        if (id == "type.function_pointer")
            return std::string{"void (*)()"};
        return std::string{};
    });

    EXPECT_TRUE(plan.complete);
    EXPECT_EQ(plan.expression, "{static_cast<std::uint32_t>(7), {&::engine::update, &::engine::destroy}}");
    EXPECT_EQ(plan.declaration_header_paths,
              (std::vector<std::string>{"functions/destroy.h", "functions/update.h"}));
    EXPECT_EQ(plan.dependency_entity_ids,
              (std::vector<std::string>{"function.destroy", "function.update"}));
}

TEST(GlobalInitializerPlanner, DistinguishesArrayDecayFromPointersToArrayObjects) {
    core::DataTypeDescriptor integer;
    integer.id = "type.u32";
    integer.kind = core::DataTypeKind::unsigned_integer;
    integer.size = 4U;

    core::DataTypeDescriptor array;
    array.id = "type.u32_pair";
    array.kind = core::DataTypeKind::array;
    array.element_type = integer.id;
    array.element_count = 2U;
    array.size = 8U;

    core::DataTypeDescriptor element_pointer;
    element_pointer.id = "type.u32_pointer";
    element_pointer.kind = core::DataTypeKind::pointer;
    element_pointer.element_type = integer.id;
    element_pointer.size = 8U;

    core::DataTypeDescriptor array_pointer;
    array_pointer.id = "type.u32_pair_pointer";
    array_pointer.kind = core::DataTypeKind::pointer;
    array_pointer.element_type = array.id;
    array_pointer.size = 8U;

    const auto plan_pointer = [&](std::string id, std::string pointer_type_id,
                                  bool points_to_array_object) {
        core::GeneratedGlobalSymbol global;
        global.id = std::move(id);
        global.type_id = pointer_type_id;
        global.space = "ram";
        global.address = 0x1000U;
        global.size = 8U;

        core::SourceMaterializationGlobalInitializer snapshot;
        snapshot.global_id = global.id;
        snapshot.bytes = {0x00U, 0x20U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U};
        snapshot.bytes_complete = true;
        snapshot.pointer_size = 8U;
        snapshot.pointer_targets = {{.slot_offset = 0U,
                                     .target_id = "global.u32_pair",
                                     .target_kind = core::GeneratedSourceEntityKind::global,
                                     .target_expression = "numbers",
                                     .declaration_header_path = "globals/default.h",
                                     .target_space = "ram",
                                     .target_address = 0x2000U,
                                     .target_is_array = true,
                                     .target_pointer_to_array = points_to_array_object,
                                     .type_compatible = true}};

        const std::array types{integer, array, element_pointer, array_pointer};
        return GlobalInitializerPlanner::plan(global, snapshot, types, [&](std::string_view type_id) {
            if (type_id == element_pointer.id)
                return std::string{"std::uint32_t*"};
            if (type_id == array_pointer.id)
                return std::string{"std::uint32_t (*)[2]"};
            return std::string{};
        });
    };

    const auto element = plan_pointer("global.element_pointer", "type.u32_pointer", false);
    EXPECT_TRUE(element.complete);
    EXPECT_EQ(element.expression,
              "reinterpret_cast<std::uint32_t*>(const_cast<std::uint8_t*>("
              "reinterpret_cast<const std::uint8_t*>(::numbers)))");

    const auto whole_array = plan_pointer("global.array_pointer", "type.u32_pair_pointer", true);
    EXPECT_TRUE(whole_array.complete);
    EXPECT_EQ(whole_array.expression,
              "reinterpret_cast<std::uint32_t (*)[2]>(const_cast<std::uint8_t*>("
              "reinterpret_cast<const std::uint8_t*>(&::numbers)))");
}

TEST(GlobalInitializerPlanner, ResolvesPointersToConstStringStorageWithoutTakingTheArrayAddress) {
    core::DataTypeDescriptor byte;
    byte.id = "type.int1";
    byte.name = "int1";
    byte.kind = core::DataTypeKind::signed_integer;
    byte.size = 1U;

    core::DataTypeDescriptor pointer;
    pointer.id = "type.int1_pointer";
    pointer.name = "int1*";
    pointer.kind = core::DataTypeKind::pointer;
    pointer.element_type = byte.id;
    pointer.size = 8U;

    core::GeneratedGlobalSymbol global;
    global.id = "global.string_pointer";
    global.type_id = pointer.id;
    global.space = "ram";
    global.address = 0x1000U;
    global.size = 8U;

    core::SourceMaterializationGlobalInitializer snapshot;
    snapshot.global_id = global.id;
    snapshot.bytes = {0x00U, 0x20U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U};
    snapshot.bytes_complete = true;
    snapshot.pointer_size = 8U;
    snapshot.pointer_targets = {{.slot_offset = 0U,
                                 .target_id = "global.string",
                                 .target_kind = core::GeneratedSourceEntityKind::global,
                                 .target_expression = "text",
                                 .declaration_header_path = "globals/default.h",
                                 .target_space = "ram",
                                 .target_address = 0x2000U,
                                 .target_is_array = true,
                                 .target_is_string_storage = true,
                                 .type_compatible = true}};

    const std::array types{byte, pointer};
    const auto plan = GlobalInitializerPlanner::plan(global, snapshot, types, [&](std::string_view type_id) {
        return type_id == pointer.id ? std::string{"int1*"} : std::string{};
    });

    EXPECT_TRUE(plan.complete);
    EXPECT_EQ(plan.expression,
              "reinterpret_cast<int1*>(const_cast<void*>(static_cast<const void*>("
              "reinterpret_cast<const std::uint8_t*>(::text))))");
}

TEST(GlobalInitializerPlanner, AccountsForSyntheticPaddingInRecoveredStructInitializers) {
    core::DataTypeDescriptor integer;
    integer.id = "type.u32";
    integer.kind = core::DataTypeKind::unsigned_integer;
    integer.size = 4U;

    core::DataTypeDescriptor byte;
    byte.id = "type.int1";
    byte.kind = core::DataTypeKind::signed_integer;
    byte.size = 1U;

    core::DataTypeDescriptor pointer;
    pointer.id = "type.int1_pointer";
    pointer.kind = core::DataTypeKind::pointer;
    pointer.element_type = byte.id;
    pointer.size = 8U;

    core::DataTypeDescriptor structure;
    structure.id = "type.padded_entry";
    structure.kind = core::DataTypeKind::structure;
    structure.size = 16U;
    structure.fields = {{.id = "field.id", .name = "id", .type_id = integer.id,
                         .offset = 0U, .length = 4U, .ordinal = 0U},
                        {.id = "field.name", .name = "name", .type_id = pointer.id,
                         .offset = 8U, .length = 8U, .ordinal = 1U}};

    core::GeneratedGlobalSymbol global;
    global.id = "global.padded_entry";
    global.type_id = structure.id;
    global.space = "ram";
    global.address = 0x1000U;
    global.size = 16U;

    core::SourceMaterializationGlobalInitializer snapshot;
    snapshot.global_id = global.id;
    snapshot.bytes = {1U, 0U, 0U, 0U, 0U, 0U, 0U, 0U,
                      0x00U, 0x20U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U};
    snapshot.bytes_complete = true;
    snapshot.pointer_size = 8U;
    snapshot.pointer_targets = {{.slot_offset = 8U,
                                 .target_id = "global.string",
                                 .target_kind = core::GeneratedSourceEntityKind::global,
                                 .target_expression = "text",
                                 .declaration_header_path = "globals/default.h",
                                 .target_space = "ram",
                                 .target_address = 0x2000U,
                                 .target_is_array = true,
                                 .target_is_string_storage = true,
                                 .type_compatible = true}};

    const std::array types{integer, byte, pointer, structure};
    const auto plan = GlobalInitializerPlanner::plan(global, snapshot, types, [&](std::string_view type_id) {
        if (type_id == pointer.id)
            return std::string{"int1*"};
        if (type_id == integer.id)
            return std::string{"std::uint32_t"};
        return std::string{};
    });

    EXPECT_TRUE(plan.complete);
    EXPECT_EQ(plan.expression,
              "{static_cast<std::uint32_t>(1), {}, "
              "reinterpret_cast<int1*>(const_cast<void*>(static_cast<const void*>("
              "reinterpret_cast<const std::uint8_t*>(::text))))}");
}

TEST(GlobalInitializerPlanner, SelectsAnOverloadedFunctionByItsGeneratedSignatureBeforeReinterpreting) {
    core::DataTypeDescriptor function;
    function.id = "type.function";
    function.kind = core::DataTypeKind::function_definition;

    core::DataTypeDescriptor pointer;
    pointer.id = "type.function_pointer";
    pointer.kind = core::DataTypeKind::pointer;
    pointer.element_type = function.id;
    pointer.size = 8U;

    core::GeneratedGlobalSymbol global;
    global.id = "global.function_pointer";
    global.type_id = pointer.id;
    global.space = "ram";
    global.address = 0x1000U;
    global.size = 8U;

    core::SourceMaterializationGlobalInitializer snapshot;
    snapshot.global_id = global.id;
    snapshot.bytes = {0x00U, 0x20U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U};
    snapshot.bytes_complete = true;
    snapshot.pointer_size = 8U;
    snapshot.pointer_targets = {{.slot_offset = 0U,
                                 .target_id = "function.memcpy",
                                 .target_function_signature_type = "void_t (__cdecl *)(void)",
                                 .target_kind = core::GeneratedSourceEntityKind::function,
                                 .target_expression = "memcpy",
                                 .declaration_header_path = "functions/memcpy.h",
                                 .target_space = "ram",
                                 .target_address = 0x2000U,
                                 .type_compatible = false}};

    const std::array types{function, pointer};
    const auto plan = GlobalInitializerPlanner::plan(global, snapshot, types, [](std::string_view type_id) {
        return type_id == "type.function_pointer" ? std::string{"void_t (__cdecl *)(uint8)"} : std::string{};
    });

    EXPECT_EQ(plan.expression,
              "reinterpret_cast<void_t (__cdecl *)(uint8)>"
              "(static_cast<void_t (__cdecl *)(void)>(&::memcpy))");
}

TEST(GlobalInitializerPlanner, ReportsNonzeroUnresolvedPointersAndKeepsACompileableFallback) {
    core::DataTypeDescriptor integer;
    integer.id = "type.u32";
    integer.kind = core::DataTypeKind::unsigned_integer;
    integer.size = 4U;

    core::DataTypeDescriptor pointer;
    pointer.id = "type.u32_pointer";
    pointer.kind = core::DataTypeKind::pointer;
    pointer.element_type = integer.id;
    pointer.size = 8U;

    core::GeneratedGlobalSymbol global;
    global.id = "global.unresolved";
    global.type_id = pointer.id;
    global.space = "ram";
    global.address = 0x1000U;
    global.size = 8U;

    core::SourceMaterializationGlobalInitializer snapshot;
    snapshot.global_id = global.id;
    snapshot.bytes = {0x34U, 0x12U, 0x00U, 0x40U, 0x00U, 0x00U, 0x00U, 0x00U};
    snapshot.bytes_complete = true;
    snapshot.pointer_size = 8U;

    const std::array types{integer, pointer};
    const auto plan = GlobalInitializerPlanner::plan(global, snapshot, types, [](std::string_view) {
        return std::string{"std::uint32_t*"};
    });

    EXPECT_FALSE(plan.complete);
    EXPECT_NE(plan.expression.find("reinterpret_cast<std::uint32_t*>") , std::string::npos);
    EXPECT_NE(plan.expression.find("0x40001234ULL"), std::string::npos) << plan.expression;
    ASSERT_FALSE(plan.diagnostics.empty());
    EXPECT_NE(plan.diagnostics.front().find("no resolved project target"), std::string::npos);
}

} // namespace recode::services::source_materialization::tests
