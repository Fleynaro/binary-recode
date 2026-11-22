// Module purpose: Exercises bounded, deterministic composition of complete function translation units.
module;

#include <gtest/gtest.h>

export module recode.services.source_materialization.tests.function_source_composer;

import recode.core;
import recode.services.source_materialization;
import std;

namespace recode::services::source_materialization::tests {
namespace service = recode::services::source_materialization;

TEST(SourceMaterializationFunctionSource, OrdersAndDeduplicatesIncludesAndPlacesCommentsInsideNamespace) {
    const service::SourceMaterializationService renderer;
    core::FunctionSignature signature;
    signature.comment = "Updates the value\nwithout creating another line";
    signature.parameters = {core::FunctionParameter{.name = "value", .comment = "Input\rvalue"}};

    core::SourceMaterializationFunctionSourceRequest request;
    request.source = "void tick(int value)\n{\n    return;\n}\n";
    request.function_name = "tick";
    request.function_namespace = "game";
    request.signature = &signature;
    request.own_header_path = "functions/game/tick.h";
    request.function_type_header_paths = {"types/locals.h"};
    request.callee_header_paths = {"functions/game/callee.h", "functions/game/tick.h"};
    request.global_header_paths = {"globals/default.h", "functions/game/callee.h"};
    request.imported_library_header_paths = {"types/libs/kernel32.h", "types/libs/kernel32.h"};

    auto result = renderer.compose_function_source(std::move(request));

    ASSERT_TRUE(result.has_value());
    const auto& source = result->source;
    EXPECT_EQ(source.find("#include \"functions/game/tick.h\""), 0U);
    EXPECT_NE(source.find("#include \"functions/game/callee.h\""), std::string::npos);
    EXPECT_NE(source.find("#include \"globals/default.h\""), std::string::npos);
    EXPECT_NE(source.find("#include \"types/libs/kernel32.h\""), std::string::npos);
    EXPECT_NE(source.find("#include \"types/locals.h\""), std::string::npos);
    EXPECT_EQ(source.find("functions/game/callee.h"), source.rfind("functions/game/callee.h"));
    EXPECT_EQ(source.find("functions/game/tick.h"), source.rfind("functions/game/tick.h"));
    EXPECT_EQ(source.find("types/libs/kernel32.h"), source.rfind("types/libs/kernel32.h"));
    EXPECT_NE(source.find("namespace game {"), std::string::npos);
    EXPECT_NE(source.find("// Function comment: Updates the value without creating another line"),
              std::string::npos);
    EXPECT_NE(source.find("// Parameter comment (value): Input value"), std::string::npos);
    EXPECT_EQ(source.find("// Function comment"), result->source_body_offset);
    EXPECT_EQ(result->function_declaration_search_start, source.find("void tick(int value)"));
    EXPECT_EQ(source.find("extern "), std::string::npos);
    EXPECT_NE(source.find("} // namespace game"), std::string::npos);
}

TEST(SourceMaterializationFunctionSource, LeavesMemberFunctionOutsideNamespaceWrapper) {
    const service::SourceMaterializationService renderer;
    core::SourceMaterializationFunctionSourceRequest request;
    request.source = "void Asset::tick()\n{\n}\n";
    request.function_name = "tick";
    request.function_namespace = "game";
    request.member_function = true;

    const auto result = renderer.compose_function_source(std::move(request));

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->source.find("namespace game"), std::string::npos);
    EXPECT_NE(result->source.find("void Asset::tick()"), std::string::npos);
    EXPECT_EQ(result->source_body_offset, result->source.find("void Asset::tick()"));
}

TEST(SourceMaterializationFunctionSource, DeclaresValidatedImplicitGlobalsBeforeNamespaceAndFunction) {
    const service::SourceMaterializationService renderer;
    core::SourceMaterializationFunctionSourceRequest request;
    request.source = "void tick() { DAT_140001100 = 1; }\n";
    request.function_name = "tick";
    request.function_namespace = "engine";
    request.implicit_global_integer_names = {"DAT_140001100", "DAT_140001100"};

    const auto result = renderer.compose_function_source(std::move(request));

    ASSERT_TRUE(result.has_value());
    const auto include = result->source.find("#include <cstdint>");
    const auto declaration = result->source.find("inline ::std::uintptr_t DAT_140001100{};");
    const auto namespace_open = result->source.find("namespace engine {");
    const auto function = result->source.find("void tick()");
    ASSERT_NE(include, std::string::npos) << result->source;
    ASSERT_NE(declaration, std::string::npos) << result->source;
    ASSERT_NE(namespace_open, std::string::npos) << result->source;
    ASSERT_NE(function, std::string::npos) << result->source;
    EXPECT_LT(include, declaration);
    EXPECT_LT(declaration, namespace_open);
    EXPECT_LT(namespace_open, function);
    EXPECT_EQ(declaration, result->source.rfind("inline ::std::uintptr_t DAT_140001100{};"));
}

TEST(SourceMaterializationFunctionSource, RejectsUnsafeImplicitGlobalNames) {
    const service::SourceMaterializationService renderer;
    core::SourceMaterializationFunctionSourceRequest request;
    request.source = "void tick() {}\n";
    request.function_name = "tick";
    request.implicit_global_integer_names = {"DAT_140001100; int injected"};

    const auto result = renderer.compose_function_source(std::move(request));

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().code, core::DiagnosticCode::invalid_argument);
}

TEST(SourceMaterializationFunctionSource, RewritesVerifiedImportsAtTheTranslationUnitBoundary) {
    const service::SourceMaterializationService renderer;
    core::SourceMaterializationFunctionSourceRequest request;
    request.source = "int write() { return __imp_WriteFile(handle, bytes, count, written, nullptr); }\n";
    request.function_name = "write";
    request.imported_function_calls = {{"WriteFile", "KERNEL32_DLL::WriteFile", "KERNEL32_DLL",
                                        "types/libs/kernel32.h"}};
    request.imported_library_header_paths = {"types/libs/kernel32.h"};

    const auto result = renderer.compose_function_source(std::move(request));

    ASSERT_TRUE(result.has_value());
    EXPECT_NE(result->source.find("#include \"types/libs/kernel32.h\""), std::string::npos);
    EXPECT_NE(result->source.find("KERNEL32_DLL::WriteFile(handle, bytes, count, written, nullptr)"),
              std::string::npos);
    EXPECT_EQ(result->source.find("recode_materialized_import_detail::function(__imp_WriteFile)"),
              std::string::npos);
}

/// Ordinary function publication must use canonical parameter and global types before writing a standalone file.
/// The scenario covers a pointer alias parameter, a native stable-ID local, and an already-compatible field.
TEST(SourceMaterializationFunctionSource, UsesCanonicalRootsForPointerConversions) {
    const service::SourceMaterializationService renderer;
    const std::array types{
        core::DataTypeDescriptor{.id = "address", .name = "uint8", .kind = core::DataTypeKind::unsigned_integer},
        core::DataTypeDescriptor{.id = "ptr", .name = "address_ptr", .kind = core::DataTypeKind::pointer,
                                 .element_type = "address"},
        core::DataTypeDescriptor{.id = "alias", .name = "Handle", .kind = core::DataTypeKind::typedef_type,
                                 .element_type = "ptr"},
        core::DataTypeDescriptor{.id = "entry", .name = "Entry", .kind = core::DataTypeKind::structure,
                                 .fields = {{.name = "value", .type_id = "address"},
                                            {.name = "pointer", .type_id = "alias"}}},
        core::DataTypeDescriptor{.id = "row", .name = "entry_ptr", .kind = core::DataTypeKind::pointer,
                                 .element_type = "entry"},
        core::DataTypeDescriptor{.id = "table", .name = "entries", .kind = core::DataTypeKind::array,
                                 .element_type = "row"},
    };
    core::SourceMaterializationFunctionSourceRequest request;
    request.source = "void f(Handle out, Entry* entry) {\n"
                     "  type.pdb.primitive.void_pointer local;\n"
                     "  out = ::data::entries[index[0]][2].value;\n"
                     "  local = ::data::entries[(int8)index[0] >> 2][2].value;\n"
                     "  platform::Use(reinterpret_cast<Handle>(123U), entry->value);\n"
                     "  platform::Use(out, entry->pointer);\n"
                     "}";
    request.function_name = "f";
    request.expression_roots = {{"out", "alias"}, {"entry", "row"}, {"data::entries", "table"}};
    request.find_expression_type = [&types](auto id) -> const core::DataTypeDescriptor* {
        const auto found = std::ranges::find(types, id, &core::DataTypeDescriptor::id);
        return found == types.end() ? nullptr : std::addressof(*found);
    };
    request.imported_function_calls = {{"Use", "platform::Use", "platform", "types/libs/platform.h",
                                        {"Handle", "Handle"}, {false, false}, {true, true}}};

    const auto result = renderer.compose_function_source(std::move(request));

    ASSERT_TRUE(result.has_value());
    EXPECT_TRUE(result->source.contains("out = reinterpret_cast<decltype(out)>(::data::entries[index[0]][2].value);"))
        << result->source;
    EXPECT_TRUE(result->source.contains("void_t* local;")) << result->source;
    EXPECT_TRUE(result->source.contains(
        "local = reinterpret_cast<decltype(local)>(::data::entries[(int8)index[0] >> 2][2].value);")) << result->source;
    EXPECT_TRUE(result->source.contains(
        "platform::Use(reinterpret_cast<Handle>(123U), reinterpret_cast<Handle>(entry->value));")) << result->source;
    EXPECT_TRUE(result->source.contains("platform::Use(out, entry->pointer);")) << result->source;
}

TEST(SourceMaterializationFunctionSource, RejectsUnsafeIncludePathsAndBudgetViolations) {
    const service::SourceMaterializationService renderer;
    core::SourceMaterializationFunctionSourceRequest unsafe_path;
    unsafe_path.source = "void tick() {}\n";
    unsafe_path.function_name = "tick";
    unsafe_path.own_header_path = "../outside.h";

    const auto unsafe_result = renderer.compose_function_source(std::move(unsafe_path));
    ASSERT_FALSE(unsafe_result.has_value());
    EXPECT_EQ(unsafe_result.error().code, core::DiagnosticCode::invalid_argument);

    core::SourceMaterializationFunctionSourceRequest too_many_includes;
    too_many_includes.source = "void tick() {}\n";
    too_many_includes.function_name = "tick";
    too_many_includes.own_header_path = "functions/tick.h";
    too_many_includes.callee_header_paths = {"functions/callee.h"};
    too_many_includes.maximum_include_count = 1U;

    const auto include_result = renderer.compose_function_source(std::move(too_many_includes));
    ASSERT_FALSE(include_result.has_value());
    EXPECT_EQ(include_result.error().code, core::DiagnosticCode::invalid_argument);

    core::SourceMaterializationFunctionSourceRequest too_small_output;
    too_small_output.source = "xy";
    too_small_output.function_name = "tick";
    too_small_output.maximum_output_bytes = 2U;

    const auto output_result = renderer.compose_function_source(std::move(too_small_output));
    ASSERT_FALSE(output_result.has_value());
    EXPECT_EQ(output_result.error().code, core::DiagnosticCode::invalid_argument);
}

} // namespace recode::services::source_materialization::tests
