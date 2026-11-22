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
    EXPECT_EQ(element.expression, "reinterpret_cast<std::uint32_t*>(::numbers)");

    const auto whole_array = plan_pointer("global.array_pointer", "type.u32_pair_pointer", true);
    EXPECT_TRUE(whole_array.complete);
    EXPECT_EQ(whole_array.expression, "reinterpret_cast<std::uint32_t (*)[2]>(&::numbers)");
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
