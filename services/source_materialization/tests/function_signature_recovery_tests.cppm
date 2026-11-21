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

TEST(FunctionSignatureRecovery, RequiresEveryParameterTypeToResolve) {
    SourceMaterializationService service;
    const auto recovered = service.recover_function_signature(
        {.source = "void update(unknown_type value) {\n}\n", .function_name = "update"});

    ASSERT_TRUE(recovered.has_value());
    EXPECT_FALSE(recovered->has_value());
}

TEST(FunctionSignatureRecovery, RejectsSourceAboveItsExplicitByteBudget) {
    SourceMaterializationService service;
    const auto recovered = service.recover_function_signature(
        {.source = "void update() {\n}\n", .function_name = "update", .maximum_source_bytes = 4U});

    ASSERT_FALSE(recovered.has_value());
    EXPECT_EQ(recovered.error().code, core::DiagnosticCode::invalid_argument);
}

} // namespace recode::services::source_materialization::tests
