// Module purpose: Verifies bounded generated-source function signature recovery.
// Project type resolution is provided as a narrow callback, so these tests exercise source policy without runtime I/O.
module;

#include <gtest/gtest.h>

export module recode.services.source_materialization.tests.function_signature_recovery;

import recode.core;
import recode.services.source_materialization;
import std;

namespace recode::services::source_materialization::tests {
namespace core = recode::core;

TEST(FunctionSignatureRecovery, ResolvesReturnAndParameterTypesFromGeneratedDefinition) {
    const auto resolve_spelling = [](std::string_view spelling) -> std::optional<core::DataTypeId> {
        if (spelling == "engine::Player")
            return core::DataTypeId{"type.player"};
        return std::nullopt;
    };
    const auto exists = [](std::string_view identity) { return identity == "type.project_handle"; };

    SourceMaterializationService service;
    const auto recovered = service.recover_function_signature(
        {.source = "// engine::update(uint32_t wrong) is only a comment\n"
                   "__thiscall uint32_t\nengine::update(engine::Player* actor, type.project_handle handle) {\n}\n",
         .function_name = "engine::update",
         .resolve_project_type_spelling = resolve_spelling,
         .project_type_identity_exists = exists});

    ASSERT_TRUE(recovered.has_value());
    ASSERT_TRUE(recovered->has_value());
    EXPECT_EQ(recovered->value().signature.return_type.value(), "type.uint32");
    ASSERT_EQ(recovered->value().signature.parameters.size(), 2U);
    EXPECT_EQ(recovered->value().signature.parameters[0].name, "actor");
    EXPECT_EQ(recovered->value().signature.parameters[0].type.value(), "engine::Player*");
    EXPECT_EQ(recovered->value().signature.parameters[1].name, "handle");
    EXPECT_EQ(recovered->value().signature.parameters[1].type.value(), "type.project_handle");
    EXPECT_EQ(recovered->value().signature.source, "generated_source");
}

TEST(FunctionSignatureRecovery, AcceptsBoundedNativePointerToArrayParameterSpelling) {
    SourceMaterializationService service;
    const auto recovered = service.recover_function_signature(
        {.source = "void update(int4 (*matrix)[8]) {\n}\n", .function_name = "update"});

    ASSERT_TRUE(recovered.has_value());
    ASSERT_TRUE(recovered->has_value());
    ASSERT_EQ(recovered->value().signature.parameters.size(), 1U);
    EXPECT_EQ(recovered->value().signature.parameters[0].type.value(), "int4(*)[8]");
}

TEST(FunctionSignatureRecovery, ResolvesNativeAddressLabelsIndependentOfHexCase) {
    SourceMaterializationService service;
    const auto recovered = service.recover_function_signature(
        {.source = "// int8 FUN_14000ABC0(int8 wrong) { }\n"
                   "int4 FUN_14000abc0(int8 value) { return 0; }",
         .function_name = "FUN_14000ABC0"});
    ASSERT_TRUE(recovered.has_value()) << (recovered.has_value() ? "" : recovered.error().message);
    ASSERT_TRUE(recovered->has_value());
    EXPECT_EQ((*recovered)->signature.return_type.value(), "type.int4");
    ASSERT_EQ((*recovered)->signature.parameters.size(), 1U);
    EXPECT_EQ((*recovered)->signature.parameters.front().name, "value");

    for (const auto name : {"FUN_14000ABC1", "FUN_14000ABC", "Compute"}) {
        const auto unmatched = service.recover_function_signature(
            {.source = "int4 FUN_14000abc0(int8 value) { return 0; }\nint4 compute() { return 0; }",
             .function_name = name});
        ASSERT_TRUE(unmatched);
        EXPECT_FALSE(*unmatched) << name;
    }
}

TEST(FunctionSignatureRecovery, RecoversCLinkageDeclarationWithDifferentStableIdentity) {
    SourceMaterializationService service;
    const auto recovered = service.recover_function_signature(
        {.source = "extern \"C\" int8 _malloc_base(uint8 param_1) { return 0; }",
         .function_name = "FUN_140004CB0"});

    ASSERT_TRUE(recovered.has_value()) << (recovered.has_value() ? "" : recovered.error().message);
    ASSERT_TRUE(recovered->has_value());
    EXPECT_EQ((*recovered)->declaration_name, "_malloc_base");
    EXPECT_TRUE((*recovered)->c_linkage);
    EXPECT_EQ((*recovered)->signature.return_type.value(), "type.int8");
    ASSERT_EQ((*recovered)->signature.parameters.size(), 1U);
    EXPECT_EQ((*recovered)->signature.parameters.front().type.value(), "type.uint8");
}

TEST(FunctionSignatureRecovery, CanonicalizesGeneratedArrayWrapperPointers) {
    SourceMaterializationService service;
    const auto recovered = service.recover_function_signature(
        {.source = "/* decompiler warning */\n"
                   "::re::array<undefined1, 16U>* FUN_140005C80("
                   "::re::array<undefined1, 16U>* param_1, uint1 param_2, uint8 param_3) { return param_1; }",
         .function_name = "FUN_140005C80"});

    ASSERT_TRUE(recovered.has_value()) << (recovered.has_value() ? "" : recovered.error().message);
    ASSERT_TRUE(recovered->has_value());
    EXPECT_EQ((*recovered)->signature.return_type.value(), "undefined1(*)[16]");
    ASSERT_EQ((*recovered)->signature.parameters.size(), 3U);
    EXPECT_EQ((*recovered)->signature.parameters[0].type.value(), "undefined1(*)[16]");
    EXPECT_EQ((*recovered)->signature.parameters[1].type.value(), "type.uint1");
    EXPECT_EQ((*recovered)->signature.parameters[2].type.value(), "type.uint8");
}

TEST(FunctionSignatureRecovery, PreservesPointerToArrayReturnInsteadOfElementType) {
    SourceMaterializationService service;
    const auto recovered = service.recover_function_signature(
        {.source = "::undefined1 (*__fastcall select(int4 value))[32] { return 0; }",
         .function_name = "select"});
    ASSERT_TRUE(recovered.has_value()) << (recovered.has_value() ? "" : recovered.error().message);
    ASSERT_TRUE(recovered->has_value());
    EXPECT_EQ((*recovered)->signature.return_type.value(), "::undefined1(*)[32]");
    ASSERT_EQ((*recovered)->signature.parameters.size(), 1U);
    EXPECT_EQ((*recovered)->signature.parameters[0].type.value(), "type.int4");

    const auto malformed = service.recover_function_signature(
        {.source = "undefined1 (*select(int4 value))[0] { return 0; }", .function_name = "select"});
    ASSERT_TRUE(malformed);
    EXPECT_FALSE(*malformed);
}

TEST(FunctionSignatureRecovery, AcceptsTransientDecompilerCodePointerParameter) {
    SourceMaterializationService service;
    const auto recovered = service.recover_function_signature(
        {.source = "void update(code* instruction) {\n}\n", .function_name = "update"});

    ASSERT_TRUE(recovered.has_value());
    ASSERT_TRUE(recovered->has_value());
    ASSERT_EQ(recovered->value().signature.parameters.size(), 1U);
    EXPECT_EQ(recovered->value().signature.parameters[0].type.value(), "code*");
}

TEST(FunctionSignatureRecovery, KeepsEveryIndirectionOfKnownQualifiedTypes) {
    SourceMaterializationService service;
    const auto resolve = [](std::string_view name) -> std::optional<core::DataTypeId> {
        if (name == "api::Entry")
            return core::DataTypeId{"type.entry"};
        return std::nullopt;
    };
    const auto recovered = service.recover_function_signature(
        {.source = "::api::Entry** update(::api::Entry ***entries, ::void_t **context) { return *entries; }",
         .function_name = "update", .resolve_project_type_spelling = resolve});
    ASSERT_TRUE(recovered && *recovered);
    EXPECT_EQ((*recovered)->signature.return_type.value(), "::api::Entry**");
    ASSERT_EQ((*recovered)->signature.parameters.size(), 2U);
    EXPECT_EQ((*recovered)->signature.parameters[0].type.value(), "::api::Entry***");
    EXPECT_EQ((*recovered)->signature.parameters[1].type.value(), "::void_t**");

    const auto unresolved = service.recover_function_signature(
        {.source = "void update(Missing** value) { }", .function_name = "update"});
    ASSERT_TRUE(unresolved);
    EXPECT_FALSE(*unresolved);
}

TEST(FunctionSignatureRecovery, ResolvesCompilerVoidPointerWithoutAProjectTypeRow) {
    SourceMaterializationService service;
    const auto recovered = service.recover_function_signature(
        {.source = "type.pdb.primitive.void_pointer copy(type.pdb.primitive.void_pointer input) { return input; }",
         .function_name = "copy"});
    ASSERT_TRUE(recovered && *recovered);
    EXPECT_EQ((*recovered)->signature.return_type.value(), "type.pdb.primitive.void_pointer");
    ASSERT_EQ((*recovered)->signature.parameters.size(), 1U);
    EXPECT_EQ((*recovered)->signature.parameters.front().type.value(), "type.pdb.primitive.void_pointer");
}

TEST(FunctionSignatureRecovery, PreservesPointerIndirectionOnCompilerVoidPointerTypes) {
    SourceMaterializationService service;
    const auto recovered = service.recover_function_signature(
        {.source = "void update(type.pdb.primitive.void_pointer *param_1, "
                   "type.pdb.primitive.void_pointer **param_2) { }",
         .function_name = "update"});

    ASSERT_TRUE(recovered && *recovered);
    ASSERT_EQ((*recovered)->signature.parameters.size(), 2U);
    EXPECT_EQ((*recovered)->signature.parameters[0].type.value(), "type.pdb.primitive.void_pointer*");
    EXPECT_EQ((*recovered)->signature.parameters[1].type.value(), "type.pdb.primitive.void_pointer**");
}

TEST(FunctionSignatureRecovery, RequiresEveryParameterTypeToResolve) {
    SourceMaterializationService service;
    const auto recovered = service.recover_function_signature(
        {.source = "void update(unknown_type value) {\n}\n", .function_name = "update"});

    ASSERT_TRUE(recovered.has_value());
    EXPECT_FALSE(recovered->has_value());
}

TEST(FunctionSignatureRecovery, RecoversFixedAndEllipsisOnlyPrototypes) {
    SourceMaterializationService service;
    const auto fixed = service.recover_function_signature(
        {.source = "int4 update(int4 value, ...) { return value; }", .function_name = "update"});
    ASSERT_TRUE(fixed && *fixed);
    EXPECT_TRUE((*fixed)->signature.variadic);
    ASSERT_EQ((*fixed)->signature.parameters.size(), 1U);
    EXPECT_EQ((*fixed)->signature.parameters.front().name, "value");

    for (const auto* declaration : {"int4 update(...) { return 0; }",
                                    "int4 update(void...) { return 0; }"}) {
        const auto empty = service.recover_function_signature(
            {.source = declaration, .function_name = "update"});
        ASSERT_TRUE(empty && *empty) << declaration;
        EXPECT_TRUE((*empty)->signature.variadic);
        EXPECT_TRUE((*empty)->signature.parameters.empty());
    }
    for (const auto* declaration : {"int4 update(int4 value...) { return value; }",
                                    "int4 update(, ...) { return 0; }",
                                    "int4 update(void, ...) { return 0; }"}) {
        const auto malformed = service.recover_function_signature(
            {.source = declaration, .function_name = "update"});
        ASSERT_TRUE(malformed);
        EXPECT_FALSE(*malformed) << declaration;
    }
}

TEST(FunctionSignatureRecovery, RejectsSourceAboveItsExplicitByteBudget) {
    SourceMaterializationService service;
    const auto recovered = service.recover_function_signature(
        {.source = "void update() {\n}\n", .function_name = "update", .maximum_source_bytes = 4U});

    ASSERT_FALSE(recovered.has_value());
    EXPECT_EQ(recovered.error().code, core::DiagnosticCode::invalid_argument);
}

} // namespace recode::services::source_materialization::tests
