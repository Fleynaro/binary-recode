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
    request.imported_library_header_paths = {"libs/kernel32.h", "libs/kernel32.h"};

    auto result = renderer.compose_function_source(std::move(request));

    ASSERT_TRUE(result.has_value());
    const auto& source = result->source;
    EXPECT_EQ(source.find("#include \"functions/game/tick.h\""), 0U);
    EXPECT_NE(source.find("#include \"functions/game/callee.h\""), std::string::npos);
    EXPECT_NE(source.find("#include \"globals/default.h\""), std::string::npos);
    EXPECT_NE(source.find("#include \"libs/kernel32.h\""), std::string::npos);
    EXPECT_NE(source.find("#include \"types/locals.h\""), std::string::npos);
    EXPECT_EQ(source.find("functions/game/callee.h"), source.rfind("functions/game/callee.h"));
    EXPECT_EQ(source.find("functions/game/tick.h"), source.rfind("functions/game/tick.h"));
    EXPECT_EQ(source.find("libs/kernel32.h"), source.rfind("libs/kernel32.h"));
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
                                        "libs/kernel32.h"}};
    request.imported_library_header_paths = {"libs/kernel32.h"};

    const auto result = renderer.compose_function_source(std::move(request));

    ASSERT_TRUE(result.has_value());
    EXPECT_NE(result->source.find("#include \"libs/kernel32.h\""), std::string::npos);
    EXPECT_NE(result->source.find("KERNEL32_DLL::WriteFile(handle, bytes, count, written, nullptr)"),
              std::string::npos);
    EXPECT_EQ(result->source.find("recode_materialized_import_detail::function(__imp_WriteFile)"),
              std::string::npos);
}

/// Ordinary function publication must use canonical parameter and global types before writing a standalone file.
/// The scenario covers a pointer alias parameter, an unsized pointer field proven by the target ABI, a native local,
/// and rejection of partial-width byte stores even when the destination is pointer-typed.
TEST(SourceMaterializationFunctionSource, UsesCanonicalRootsForPointerConversions) {
    const service::SourceMaterializationService renderer;
    const std::array types{
        core::DataTypeDescriptor{.id = "address", .name = "uint8", .kind = core::DataTypeKind::unsigned_integer},
        core::DataTypeDescriptor{.id = "ptr", .name = "address_ptr", .kind = core::DataTypeKind::pointer, .size = 8,
                                 .element_type = "address"},
        core::DataTypeDescriptor{.id = "unsized_ptr", .name = "unsized_address_ptr",
                                 .kind = core::DataTypeKind::pointer, .element_type = "address"},
        core::DataTypeDescriptor{.id = "archive_ptr", .name = "archive_address_ptr", .kind = core::DataTypeKind::pointer,
                                 .size = 4, .element_type = "address"},
        core::DataTypeDescriptor{.id = "alias", .name = "Handle", .kind = core::DataTypeKind::typedef_type,
                                 .element_type = "ptr"},
        core::DataTypeDescriptor{.id = "entry", .name = "Entry", .kind = core::DataTypeKind::structure,
                                 .fields = {{.name = "value", .type_id = "address"},
                                            {.name = "pointer", .type_id = "alias"},
                                            {.name = "unsized_pointer", .type_id = "unsized_ptr"},
                                            {.name = "archive_pointer", .type_id = "archive_ptr", .length = 8}}},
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
                     "  entry->pointer = re::subpiece<0U, 8U>(data);\n"
                     "  entry->unsized_pointer = re::subpiece<8U, 8U>(data);\n"
                     "  entry->unsized_pointer = re::subpiece<0U, 4U>(data);\n"
                     "  entry->archive_pointer = data._8_8_;\n"
                     "  entry->archive_pointer = re::subpiece<0U, 4U>(data);\n"
                     "  entry->pointer = re::subpiece<0U, 4U>(data);\n"
                     "  entry->value = re::subpiece<0U, 8U>(data);\n"
                     "}";
    request.function_name = "f";
    request.target_pointer_size = 8U;
    request.expression_roots = {{"out", "alias"}, {"entry", "row"}, {"data::entries", "table"}};
    request.find_expression_type = [&types](auto id) -> const core::DataTypeDescriptor* {
        const auto found = std::ranges::find(types, id, &core::DataTypeDescriptor::id);
        return found == types.end() ? nullptr : std::addressof(*found);
    };
    request.imported_function_calls = {{"Use", "platform::Use", "platform", "libs/platform.h",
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
    EXPECT_TRUE(result->source.contains(
        "entry->pointer = reinterpret_cast<decltype(entry->pointer)>(static_cast<uint8>(re::subpiece<0U, 8U>(data)));"))
        << result->source;
    EXPECT_TRUE(result->source.contains(
        "entry->unsized_pointer = reinterpret_cast<decltype(entry->unsized_pointer)>(static_cast<uint8>(re::subpiece<8U, 8U>(data)));"))
        << result->source;
    EXPECT_TRUE(result->source.contains("entry->unsized_pointer = re::subpiece<0U, 4U>(data);")) << result->source;
    EXPECT_TRUE(result->source.contains(
        "entry->archive_pointer = reinterpret_cast<decltype(entry->archive_pointer)>(static_cast<uint8>(re::subpiece<8U, 8U>(data)));"))
        << result->source;
    EXPECT_TRUE(result->source.contains("entry->archive_pointer = re::subpiece<0U, 4U>(data);")) << result->source;
    EXPECT_TRUE(result->source.contains("entry->pointer = re::subpiece<0U, 4U>(data);")) << result->source;
    EXPECT_TRUE(result->source.contains("entry->value = re::subpiece<0U, 8U>(data);")) << result->source;
}

/// Checks both directions at the boundary between native address bits and a verified pointer ABI. The composer
/// must use its own preamble declaration as evidence without changing a compatible pointer or integer use.
TEST(SourceMaterializationFunctionSource, UsesFallbackAddressStorageAtVerifiedPointerBoundaries) {
    const service::SourceMaterializationService renderer;
    core::SourceMaterializationFunctionSourceRequest request;
    request.source = "void update(void* live) {\n"
                     "  void* cached;\n"
                     "  address_cell = platform::Acquire();\n"
                     "  cached = address_cell;\n"
                     "  platform::Consume(address_cell);\n"
                     "  platform::Consume(live);\n"
                     "  address_cell = address_cell + 1;\n"
                     "  unrelated = platform::Acquire();\n"
                     "}";
    request.function_name = "update";
    request.implicit_global_integer_names = {"address_cell"};
    request.imported_function_calls = {
        {"Acquire", "platform::Acquire", "platform", "libs/platform.h"},
        {"Consume", "platform::Consume", "platform", "libs/platform.h",
         {"void*"}, {false}, {true}}};
    request.imported_function_calls.front().pointer_return = true;
    request.imported_function_calls.back().void_pointer_parameters = {true};

    const auto result = renderer.compose_function_source(std::move(request));

    ASSERT_TRUE(result.has_value());
    const auto& text = result->source;
    EXPECT_TRUE(text.contains("address_cell = reinterpret_cast<decltype(address_cell)>(platform::Acquire());")) << text;
    EXPECT_TRUE(text.contains("cached = reinterpret_cast<decltype(cached)>(address_cell);")) << text;
    EXPECT_TRUE(text.contains("platform::Consume(reinterpret_cast<void*>(address_cell));")) << text;
    EXPECT_TRUE(text.contains("platform::Consume(live);")) << text;
    EXPECT_TRUE(text.contains("address_cell = address_cell + 1;")) << text;
    EXPECT_TRUE(text.contains("unrelated = platform::Acquire();")) << text;
}

/// Mixed native address comparisons need an explicit pointer-to-bits conversion, not pointer ordering or a
/// guessed reinterpretation of numeric-only operands. Both operand orders and switch-label separation matter.
TEST(SourceMaterializationFunctionSource, ComparesVerifiedPointerOperandsAsAddressBits) {
    const service::SourceMaterializationService renderer;
    core::SourceMaterializationFunctionSourceRequest request;
    request.source = "bool test(void* ptr, uint8 index, uint8 unverified) {\n"
                     "  if (ptr != address_cell) return false;\n"
                     "  if (*(void**)(index + 8) == address_cell) return false;\n"
                     "  if (address_cell < (abi::Handle)0xffffffffffffffff) return false;\n"
                     "  if (unverified != ptr) return false;\n"
                     "  if (address_cell + 1 < index) return false;\n"
                     "  return address_cell != index;\n"
                     "}";
    request.function_name = "test";
    request.implicit_global_integer_names = {"address_cell"};
    request.imported_function_calls = {{"Consume", "abi::Consume", "abi", "libs/abi.h",
                                        {"::abi::Handle"}, {false}, {true}}};

    const auto result = renderer.compose_function_source(std::move(request));

    ASSERT_TRUE(result.has_value());
    EXPECT_TRUE(result->source.contains("reinterpret_cast<::std::uintptr_t>(ptr) != address_cell")) << result->source;
    EXPECT_TRUE(result->source.contains("reinterpret_cast<::std::uintptr_t>(*(void**)(index + 8)) == address_cell"))
        << result->source;
    EXPECT_TRUE(result->source.contains("address_cell < reinterpret_cast<::std::uintptr_t>((abi::Handle)0xffffffffffffffff)"))
        << result->source;
    EXPECT_TRUE(result->source.contains("unverified != ptr")) << result->source;
    EXPECT_TRUE(result->source.contains("address_cell + 1 < index")) << result->source;
    EXPECT_TRUE(result->source.contains("address_cell != index")) << result->source;
}

TEST(SourceMaterializationFunctionSource, ConvertsUnknownByteCallResultUsingCanonicalResultType) {
    const service::SourceMaterializationService renderer;
    const core::DataTypeDescriptor unknown{.id = "type.native.unknown", .name = "undefined8",
                                           .kind = core::DataTypeKind::unknown, .size = 8U};
    core::SourceMaterializationFunctionSourceRequest request;
    request.source = "void f() {\n  uint2* p;\n  p = reinterpret_cast<uint2*>(native_call());\n}";
    request.function_name = "f";
    request.target_pointer_size = 8U;
    request.find_expression_type = [&](std::string_view id) -> const core::DataTypeDescriptor* {
        return id == unknown.id ? &unknown : nullptr;
    };
    core::SourceMaterializationImportedFunctionCall binding;
    binding.call_name = "native_call";
    binding.exact_direct_call = true;
    binding.return_type_id = unknown.id;
    request.imported_function_calls.push_back(std::move(binding));
    const auto result = renderer.compose_function_source(std::move(request));
    ASSERT_TRUE(result) << (result ? "" : result.error().message);
    EXPECT_NE(result->source.find("static_cast<uint2*>( native_call() )"), std::string::npos) << result->source;
}

TEST(SourceMaterializationFunctionSource, ConvertsExplicitUnknownByteLoadsToPointerValues) {
    const service::SourceMaterializationService renderer;
    core::SourceMaterializationFunctionSourceRequest request;
    request.source = "void f(int8 base) {\n  uint2* p;\n"
                     "  p = reinterpret_cast<uint2*>(*(undefined8 *)(base + 8));\n"
                     "  p = reinterpret_cast<uint2*>(static_cast<undefined8>(base));\n}";
    request.function_name = "f";
    request.target_pointer_size = 8U;
    request.find_expression_type = [](std::string_view) -> const core::DataTypeDescriptor* { return nullptr; };
    const auto result = renderer.compose_function_source(std::move(request));
    ASSERT_TRUE(result) << (result ? "" : result.error().message);
    EXPECT_NE(result->source.find("static_cast<uint2*>( *(undefined8 *)(base + 8) )"), std::string::npos)
        << result->source;
    EXPECT_NE(result->source.find("static_cast<uint2*>( static_cast<undefined8>(base) )"), std::string::npos)
        << result->source;
}

TEST(SourceMaterializationFunctionSource, StoresAddressOfVerifiedGlobalAsIntegerBits) {
    const service::SourceMaterializationService renderer;
    const core::DataTypeDescriptor scalar{.id = "type.u32", .name = "uint4",
                                          .kind = core::DataTypeKind::unsigned_integer, .size = 4U};
    core::SourceMaterializationFunctionSourceRequest request;
    request.source = "void f() {\n  uint8 bits;\n  bits = &ns::global;\n}";
    request.function_name = "f";
    request.target_pointer_size = 8U;
    request.expression_roots = {{"ns::global", scalar.id}};
    request.find_expression_type = [&](std::string_view id) -> const core::DataTypeDescriptor* {
        return id == scalar.id ? &scalar : nullptr;
    };
    const auto result = renderer.compose_function_source(std::move(request));
    ASSERT_TRUE(result) << (result ? "" : result.error().message);
    EXPECT_NE(result->source.find("bits = reinterpret_cast<::std::uintptr_t>(&ns::global);"), std::string::npos)
        << result->source;
}

TEST(SourceMaterializationFunctionSource, PreservesAddressesInPrimitiveGlobalFallbacksWithoutTypeDescriptors) {
    const service::SourceMaterializationService renderer;
    core::SourceMaterializationFunctionSourceRequest request;
    request.source = "void f(uint4* p) {\n  ns::published = p;\n  ns::narrow = p;\n"
                     "  ns::array = p;\n}";
    request.function_name = "f";
    request.target_pointer_size = 8U;
    request.expression_roots = {{"ns::published", "type.uint8"}, {"ns::narrow", "type.uint4"},
                                {"ns::array", "uint8[2]"}};
    request.find_expression_type = [](std::string_view) -> const core::DataTypeDescriptor* { return nullptr; };
    const auto result = renderer.compose_function_source(std::move(request));
    ASSERT_TRUE(result) << (result ? "" : result.error().message);
    EXPECT_NE(result->source.find("ns::published = reinterpret_cast<::std::uintptr_t>(p);"),
              std::string::npos) << result->source;
    EXPECT_NE(result->source.find("ns::narrow = p;"), std::string::npos) << result->source;
    EXPECT_NE(result->source.find("ns::array = p;"), std::string::npos) << result->source;
}

TEST(SourceMaterializationFunctionSource, ResolvesUnqualifiedPointerWidthGlobalsInEmittedNamespace) {
    const service::SourceMaterializationService renderer;
    const core::DataTypeDescriptor word{.id = "type.uint8", .name = "uint8",
                                        .kind = core::DataTypeKind::unsigned_integer, .size = 8U};
    for (const bool descriptor_available : {false, true}) {
        core::SourceMaterializationFunctionSourceRequest request;
        request.source = "void f() {\n"
                         "  uint4 *p;\n"
                         "  uint4 *shadow;\n"
                         "  p = (uint4 *)(*::re::unverified_call_target("
                         "reinterpret_cast<undefined8 (*)(undefined8)>(&KERNEL32_DLL::LocalAlloc)))(0x40);\n"
                         "  *p = 0x345;\n"
                         "  published = p;\n"
                         "  graph = p;\n"
                         "  snapshot::published = p;\n"
                         "  narrow = p;\n"
                         "  array = p;\n"
                         "  foreign = p;\n"
                         "  ::graph = p;\n"
                         "  shadow = p;\n"
                         "}";
        request.function_name = "f";
        request.function_namespace = "snapshot";
        request.target_pointer_size = 8U;
        request.expression_roots = {{"snapshot::published", word.id}, {"snapshot::graph", word.id},
                                    {"snapshot::narrow", "type.uint4"}, {"snapshot::array", "uint8[2]"},
                                    {"other::foreign", word.id}, {"snapshot::shadow", word.id}};
        request.find_expression_type = [&](std::string_view id) -> const core::DataTypeDescriptor* {
            return descriptor_available && id == word.id ? &word : nullptr;
        };
        const auto result = renderer.compose_function_source(std::move(request));
        ASSERT_TRUE(result) << (result ? "" : result.error().message);
        EXPECT_NE(result->source.find("  published = reinterpret_cast<::std::uintptr_t>(p);"), std::string::npos)
            << result->source;
        EXPECT_NE(result->source.find("  graph = reinterpret_cast<::std::uintptr_t>(p);"), std::string::npos)
            << result->source;
        EXPECT_NE(result->source.find("snapshot::published = reinterpret_cast<::std::uintptr_t>(p);"), std::string::npos)
            << result->source;
        for (const auto* unchanged : {"narrow = p;", "array = p;", "foreign = p;", "::graph = p;", "shadow = p;"})
            EXPECT_NE(result->source.find(unchanged), std::string::npos) << result->source;
    }
}

TEST(SourceMaterializationFunctionSource, DefersAddressStoresToActualGlobalDeclarations) {
    const service::SourceMaterializationService renderer;
    const core::DataTypeDescriptor stale_pointer{.id = "type.stale_pointer", .name = "uint4*",
                                                 .kind = core::DataTypeKind::pointer, .size = 8U};
    core::SourceMaterializationFunctionSourceRequest request;
    request.function_name = "publish";
    request.function_namespace = "snapshot";
    request.target_pointer_size = 8U;
    request.source = "uint4 __fastcall publish(void)\n{\n"
                     "  uint4 *puVar1;\n"
                     "  uint4 *shadow;\n"
                     "  puVar1 = (uint4 *)(*::re::unverified_call_target\n"
                     "    (reinterpret_cast<undefined8 (*)(undefined8)>(&KERNEL32_DLL::LocalAlloc)))(0x40);\n"
                     "  if (puVar1 == 0) { return 0; }\n"
                     "  *puVar1 = 0x345;\n"
                     "  puVar1[1] = 0x789;\n"
                     "  published = puVar1;\n"
                     "  graph = puVar1;\n"
                     "  snapshot::graph = puVar1;\n"
                     "  shadow = puVar1;\n"
                     "  foreign = puVar1;\n"
                     "  return puVar1[1] ^ *puVar1;\n"
                     "}";
    request.expression_roots = {{"snapshot::published", "", true},
                                {"snapshot::graph", stale_pointer.id, true},
                                {"snapshot::shadow", "", true},
                                {"other::foreign", "", true}};
    request.find_expression_type = [&](std::string_view id) -> const core::DataTypeDescriptor* {
        return id == stale_pointer.id ? &stale_pointer : nullptr;
    };
    const auto result = renderer.compose_function_source(std::move(request));
    ASSERT_TRUE(result) << (result ? "" : result.error().message);
    for (const auto* expected : {
             "published = ::re::address_store_value<decltype(published)>(puVar1);",
             "graph = ::re::address_store_value<decltype(graph)>(puVar1);",
             "snapshot::graph = ::re::address_store_value<decltype(snapshot::graph)>(puVar1);",
             "shadow = puVar1;", "foreign = puVar1;", "*puVar1 = 0x345;", "puVar1[1] = 0x789;"})
        EXPECT_NE(result->source.find(expected), std::string::npos) << result->source;
}

TEST(SourceMaterializationFunctionSource, AdaptsAddressStoresWithOnlyGlobalHeaderEvidence) {
    const service::SourceMaterializationService renderer;
    // The function's bounded metadata can omit a global which is nonetheless declared in its
    // generated header. Reproduce both heap-publishing shapes without any global expression root.
    const std::array<std::string, 2> bodies{
        "uint4 __fastcall publish(void)\n"
        "{\n"
        "  uint4 *puVar1;\n\n"
        "  puVar1 = (uint4 *)(*::re::unverified_call_target\n"
        "                                (reinterpret_cast<undefined8 (*)(undefined8)>(&KERNEL32_DLL::LocalAlloc)))\n"
        "                              (0x40);\n"
        "  if (puVar1 == 0) {\n"
        "    return 0;\n"
        "  }\n"
        "  *puVar1 = 0x345;\n"
        "  puVar1[1] = 0x789;\n"
        "  published = puVar1;\n"
        "  return puVar1[1] ^ *puVar1;\n"
        "}\n",
        "uint4 __fastcall publish_graph(void)\n"
        "{\n"
        "  uint4 *puVar1;\n"
        "  undefined4 *pxVar2;\n\n"
        "  puVar1 = (uint4 *)(*::re::unverified_call_target\n"
        "                                (reinterpret_cast<undefined8 (*)(undefined8)>(&KERNEL32_DLL::LocalAlloc)))\n"
        "                              (0x40);\n"
        "  pxVar2 = (undefined4 *)\n"
        "           (*::re::unverified_call_target\n"
        "                       (reinterpret_cast<undefined8 (*)(undefined8)>(&KERNEL32_DLL::LocalAlloc)))(0x40);\n"
        "  if ((puVar1 == 0) || (pxVar2 == 0)) {\n"
        "    return 0;\n"
        "  }\n"
        "  *puVar1 = 0x135;\n"
        "  *pxVar2 = 0x246;\n"
        "  *(undefined4 **)(puVar1 + 2) = pxVar2;\n"
        "  published = puVar1;\n"
        "  return **(uint4 **)(puVar1 + 2) ^ *puVar1;\n"
        "}\n"};
    for (const auto& body : bodies) {
        for (const bool has_lookup : {false, true}) {
            core::SourceMaterializationFunctionSourceRequest request;
            request.source = body;
            request.function_name = "publish";
            request.function_namespace = "snapshot";
            request.target_pointer_size = 8U;
            request.global_header_paths = {"globals/data/snapshot/default.h"};
            if (has_lookup)
                request.find_expression_type = [](std::string_view) -> const core::DataTypeDescriptor* {
                    return nullptr;
                };
            const auto result = renderer.compose_function_source(std::move(request));
            ASSERT_TRUE(result) << (result ? "" : result.error().message);
            EXPECT_NE(result->source.find("published = ::re::address_store_value<decltype(published)>(puVar1);"),
                      std::string::npos) << result->source;
            EXPECT_NE(result->source.find("#include \"types/builtins.h\""), std::string::npos);
            EXPECT_EQ(result->source.find("published = puVar1;"), std::string::npos) << result->source;
            if (body.contains("pxVar2"))
                EXPECT_NE(result->source.find("*(undefined4 **)(puVar1 + 2) = pxVar2;"),
                          std::string::npos) << result->source;
        }
    }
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
