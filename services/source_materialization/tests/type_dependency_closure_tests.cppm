// Module purpose: Verifies bounded generated-source type dependency traversal and provider response validation.
module;

#include <gtest/gtest.h>

export module recode.services.source_materialization.tests.type_dependency_closure;

import recode.core;
import recode.services.source_materialization;
import std;

namespace recode::services::source_materialization::tests {
namespace core = recode::core;

TEST(TypeDependencyClosure, FollowsOwnerDeclarationsAndExternalPointerArrayTypedefWrappers) {
    std::unordered_map<std::string, core::DataTypeDescriptor> catalog;
    core::DataTypeDescriptor owner;
    owner.id = "owner";
    owner.kind = core::DataTypeKind::structure;
    owner.element_type = "owner_element";
    owner.fields.push_back({.id = "field.pointer", .type_id = "pointer"});
    owner.fields.push_back({.id = "field.missing", .type_id = "missing"});
    owner.function_signature = core::DataTypeFunctionSignature{
        .return_type = "return_type",
        .parameters = {{.id = "parameter", .type_id = "parameter_type"}},
    };
    catalog.emplace(owner.id, owner);
    catalog.emplace("pointer", core::DataTypeDescriptor{.id = "pointer",
                                                        .kind = core::DataTypeKind::pointer,
                                                        .element_type = "array"});
    catalog.emplace("array", core::DataTypeDescriptor{.id = "array",
                                                      .kind = core::DataTypeKind::array,
                                                      .element_type = "typedef"});
    catalog.emplace("typedef", core::DataTypeDescriptor{.id = "typedef",
                                                        .kind = core::DataTypeKind::typedef_type,
                                                        .element_type = "scalar"});
    catalog.emplace("scalar", core::DataTypeDescriptor{.id = "scalar",
                                                       .kind = core::DataTypeKind::unsigned_integer});
    catalog.emplace("owner_element", core::DataTypeDescriptor{.id = "owner_element"});
    catalog.emplace("return_type", core::DataTypeDescriptor{.id = "return_type"});
    catalog.emplace("parameter_type", core::DataTypeDescriptor{.id = "parameter_type"});

    std::unordered_set<std::string> owners{"owner"};
    std::unordered_map<std::string, std::optional<core::DataTypeDescriptor>> cache;
    std::vector<std::string> requested;
    const auto result = TypeDependencyClosure::resolve(
        owners, {"owner"}, cache,
        [&](std::span<const std::string> ids) -> core::Result<std::vector<core::DataTypeDescriptor>> {
            std::vector<core::DataTypeDescriptor> selected;
            for (const auto& id : ids) {
                requested.push_back(id);
                if (const auto found = catalog.find(id); found != catalog.end())
                    selected.push_back(found->second);
            }
            return selected;
        },
        [](std::string_view) -> std::optional<core::DataTypeDescriptor> { return std::nullopt; });

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->batch_count, 5U);
    EXPECT_EQ(result->requested_count, 9U);
    EXPECT_EQ(result->result_count, 8U);
    EXPECT_EQ(result->fallback_lookup_count, 0U);
    for (const auto* id : {"owner", "owner_element", "pointer", "array", "typedef", "scalar", "return_type",
                           "parameter_type"})
        EXPECT_TRUE(cache.at(id).has_value()) << id;
    ASSERT_TRUE(cache.contains("missing"));
    EXPECT_FALSE(cache.at("missing").has_value());
    EXPECT_EQ(requested.size(), result->requested_count);
}

/// A callback reached through a function parameter still needs its signature types to render the header declaration.
TEST(TypeDependencyClosure, FollowsSignatureTypesForNonOwnerFunctionPointers) {
    std::unordered_map<std::string, core::DataTypeDescriptor> catalog;
    catalog.emplace("callback_pointer", core::DataTypeDescriptor{.id = "callback_pointer",
                                                                  .kind = core::DataTypeKind::pointer,
                                                                  .element_type = "callback",
                                                                  .source_archive = "ghidra.gzf"});
    catalog.emplace("callback", core::DataTypeDescriptor{
                                     .id = "callback",
                                     .name = "Callback",
                                     .kind = core::DataTypeKind::function_definition,
                                     .function_signature = core::DataTypeFunctionSignature{
                                         .return_type = "type.int4",
                                         .parameters = {{.id = "callback.param", .type_id = "type.uint4"}},
                                         .calling_convention = "cdecl",
                                     },
                                     .source_archive = "ghidra.gzf"});
    catalog.emplace("type.int4", core::DataTypeDescriptor{.id = "type.int4",
                                                            .name = "int4",
                                                            .kind = core::DataTypeKind::signed_integer,
                                                            .size = 4U});
    catalog.emplace("type.uint4", core::DataTypeDescriptor{.id = "type.uint4",
                                                             .name = "uint4",
                                                             .kind = core::DataTypeKind::unsigned_integer,
                                                             .size = 4U});

    std::unordered_map<std::string, std::optional<core::DataTypeDescriptor>> cache;
    const auto result = TypeDependencyClosure::resolve(
        {}, {"callback_pointer"}, cache,
        [&](std::span<const std::string> ids) -> core::Result<std::vector<core::DataTypeDescriptor>> {
            std::vector<core::DataTypeDescriptor> selected;
            for (const auto& id : ids)
                if (const auto found = catalog.find(id); found != catalog.end())
                    selected.push_back(found->second);
            return selected;
        },
        [](std::string_view) -> std::optional<core::DataTypeDescriptor> { return std::nullopt; });

    ASSERT_TRUE(result.has_value());
    for (const auto* id : {"callback_pointer", "callback", "type.int4", "type.uint4"})
        ASSERT_TRUE(cache.contains(id)) << id;
    EXPECT_EQ(cache.at("type.int4")->name, "int4");
    EXPECT_EQ(cache.at("type.uint4")->name, "uint4");

    const auto resolve = [&cache](std::string_view id) -> std::optional<core::DataTypeDescriptor> {
        const auto found = cache.find(std::string{id});
        return found == cache.end() ? std::nullopt : found->second;
    };
    EXPECT_EQ(TypeRendering::source_declaration("callback_pointer", "param_4", resolve),
              "int4 (__cdecl *param_4)(uint4)");
}

/// A non-owner union's field descriptors are needed by layout-based source repairs that inspect its members.
TEST(TypeDependencyClosure, FollowsMemberTypesForReferencedNonOwnerUnions) {
    std::unordered_map<std::string, core::DataTypeDescriptor> catalog;
    catalog.emplace("integer_alias", core::DataTypeDescriptor{.id = "integer_alias",
                                                                 .kind = core::DataTypeKind::typedef_type,
                                                                 .element_type = "integer_union"});
    catalog.emplace("integer_union", core::DataTypeDescriptor{
                                         .id = "integer_union",
                                         .kind = core::DataTypeKind::union_type,
                                         .fields = {{.id = "field.quad", .name = "QuadPart",
                                                     .type_id = "long_long", .length = 8U}},
                                     });
    catalog.emplace("long_long", core::DataTypeDescriptor{.id = "long_long",
                                                            .kind = core::DataTypeKind::typedef_type,
                                                            .element_type = "int8"});
    catalog.emplace("int8", core::DataTypeDescriptor{.id = "int8",
                                                       .kind = core::DataTypeKind::signed_integer,
                                                       .size = 8U});

    std::unordered_set<std::string> owners{"integer_alias"};
    std::unordered_map<std::string, std::optional<core::DataTypeDescriptor>> cache;
    const auto result = TypeDependencyClosure::resolve(
        owners, {"integer_alias"}, cache,
        [&catalog](std::span<const std::string> ids) -> core::Result<std::vector<core::DataTypeDescriptor>> {
            std::vector<core::DataTypeDescriptor> selected;
            for (const auto& id : ids)
                if (const auto found = catalog.find(id); found != catalog.end())
                    selected.push_back(found->second);
            return selected;
        },
        [](std::string_view) -> std::optional<core::DataTypeDescriptor> { return std::nullopt; });

    ASSERT_TRUE(result.has_value());
    for (const auto* id : {"integer_alias", "integer_union", "long_long", "int8"})
        ASSERT_TRUE(cache.contains(id)) << id;
    EXPECT_EQ(cache.at("int8")->size, 8U);
}

/// Expands only selected inlined aggregates so their recovered member types survive bounded header materialization.
TEST(TypeDependencyClosure, FollowsMemberTypesForExplicitlyExpandedNonOwnerStructures) {
    std::unordered_map<std::string, core::DataTypeDescriptor> catalog;
    catalog.emplace("owner", core::DataTypeDescriptor{
                                  .id = "owner",
                                  .kind = core::DataTypeKind::structure,
                                  .fields = {{.id = "owner.aggregate", .name = "Header",
                                              .type_id = "omitted_aggregate"}},
                              });
    catalog.emplace("omitted_aggregate", core::DataTypeDescriptor{
                                               .id = "omitted_aggregate",
                                               .kind = core::DataTypeKind::structure,
                                               .fields = {{.id = "aggregate.field", .name = "Low",
                                                           .type_id = "field_alias"}},
                                           });
    catalog.emplace("field_alias", core::DataTypeDescriptor{.id = "field_alias",
                                                               .kind = core::DataTypeKind::typedef_type,
                                                               .element_type = "field_scalar"});
    catalog.emplace("field_scalar", core::DataTypeDescriptor{.id = "field_scalar",
                                                                .kind = core::DataTypeKind::unsigned_integer,
                                                                .size = 8U});

    const std::unordered_set<std::string> owners{"owner"};
    const std::unordered_set<std::string> expanded_aggregates{"omitted_aggregate"};
    std::unordered_map<std::string, std::optional<core::DataTypeDescriptor>> cache;
    const auto result = TypeDependencyClosure::resolve(
        owners, {"owner"}, cache,
        [&catalog](std::span<const std::string> ids) -> core::Result<std::vector<core::DataTypeDescriptor>> {
            std::vector<core::DataTypeDescriptor> selected;
            for (const auto& id : ids)
                if (const auto found = catalog.find(id); found != catalog.end())
                    selected.push_back(found->second);
            return selected;
        },
        [](std::string_view) -> std::optional<core::DataTypeDescriptor> { return std::nullopt; },
        expanded_aggregates);

    ASSERT_TRUE(result.has_value());
    for (const auto* id : {"owner", "omitted_aggregate", "field_alias", "field_scalar"})
        ASSERT_TRUE(cache.contains(id)) << id;
    ASSERT_TRUE(cache.at("field_scalar").has_value());
    EXPECT_EQ(cache.at("field_scalar")->size, 8U);
}

TEST(TypeDependencyClosure, UsesSingleLookupOnlyWhenBatchLookupIsUnsupported) {
    const auto descriptor = core::DataTypeDescriptor{.id = "selected"};
    std::unordered_map<std::string, std::optional<core::DataTypeDescriptor>> cache;
    std::size_t fallback_calls{};
    const auto result = TypeDependencyClosure::resolve(
        {}, {"selected", "absent"}, cache,
        [](std::span<const std::string>) -> core::Result<std::vector<core::DataTypeDescriptor>> {
            return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported, "batch lookup unavailable"));
        },
        [&](std::string_view id) -> std::optional<core::DataTypeDescriptor> {
            ++fallback_calls;
            return id == descriptor.id ? std::optional{descriptor} : std::nullopt;
        });

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->batch_count, 1U);
    EXPECT_EQ(result->requested_count, 2U);
    EXPECT_EQ(result->result_count, 1U);
    EXPECT_EQ(result->fallback_lookup_count, 2U);
    EXPECT_EQ(fallback_calls, 2U);
    EXPECT_EQ(cache.at("selected")->id, "selected");
    EXPECT_FALSE(cache.at("absent").has_value());
}

TEST(TypeDependencyClosure, PropagatesIndexedLookupErrorsAndRejectsUnexpectedIdentities) {
    std::unordered_map<std::string, std::optional<core::DataTypeDescriptor>> cache;
    const auto provider_error = core::Error::make(core::DiagnosticCode::io_failure, "query failed");
    const auto failed = TypeDependencyClosure::resolve(
        {}, {"selected"}, cache,
        [&](std::span<const std::string>) -> core::Result<std::vector<core::DataTypeDescriptor>> {
            return std::unexpected(provider_error);
        },
        [](std::string_view) -> std::optional<core::DataTypeDescriptor> { return std::nullopt; });
    ASSERT_FALSE(failed.has_value());
    EXPECT_EQ(failed.error().code, provider_error.code);
    EXPECT_EQ(failed.error().message, provider_error.message);

    const auto corrupt = TypeDependencyClosure::resolve(
        {}, {"selected"}, cache,
        [](std::span<const std::string>) -> core::Result<std::vector<core::DataTypeDescriptor>> {
            return std::vector<core::DataTypeDescriptor>{core::DataTypeDescriptor{.id = "unexpected"}};
        },
        [](std::string_view) -> std::optional<core::DataTypeDescriptor> { return std::nullopt; });
    ASSERT_FALSE(corrupt.has_value());
    EXPECT_EQ(corrupt.error().code, core::DiagnosticCode::event_corrupt);
}

TEST(TypeDependencyClosure, RejectsClosuresOverFiftyThousandUniqueTypesBeforeQuerying) {
    std::vector<std::string> pending;
    pending.reserve(50'001U);
    for (std::size_t index{}; index < 50'001U; ++index)
        pending.push_back("type." + std::to_string(index));
    std::unordered_map<std::string, std::optional<core::DataTypeDescriptor>> cache;
    bool queried{};

    const auto result = TypeDependencyClosure::resolve(
        {}, std::move(pending), cache,
        [&](std::span<const std::string>) -> core::Result<std::vector<core::DataTypeDescriptor>> {
            queried = true;
            return std::vector<core::DataTypeDescriptor>{};
        },
        [](std::string_view) -> std::optional<core::DataTypeDescriptor> { return std::nullopt; });

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().code, core::DiagnosticCode::invalid_argument);
    EXPECT_FALSE(queried);
}

TEST(TypeDependencyClosure, HonorsCallerSelectedBudgetAndDiagnosticCodeBeforeQuerying) {
    std::unordered_map<std::string, std::optional<core::DataTypeDescriptor>> cache;
    bool queried{};
    TypeDependencyClosureOptions options;
    options.maximum_type_count = 1U;
    options.limit_error_code = core::DiagnosticCode::resource_unavailable;

    const auto result = TypeDependencyClosure::resolve(
        {}, {"first", "second"}, cache,
        [&](std::span<const std::string>) -> core::Result<std::vector<core::DataTypeDescriptor>> {
            queried = true;
            return std::vector<core::DataTypeDescriptor>{};
        },
        {}, {}, options);

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().code, core::DiagnosticCode::resource_unavailable);
    EXPECT_FALSE(queried);
}

TEST(TypeDependencyClosure, CanExpandEveryAggregateFieldForClosedRenderInputs) {
    const std::unordered_map<std::string, core::DataTypeDescriptor> catalog{
        {"root", core::DataTypeDescriptor{.id = "root", .kind = core::DataTypeKind::structure,
                                           .fields = {{.id = "root.nested", .type_id = "nested"}}}},
        {"nested", core::DataTypeDescriptor{.id = "nested", .kind = core::DataTypeKind::structure,
                                             .fields = {{.id = "nested.value", .type_id = "scalar"}}}},
        {"scalar", core::DataTypeDescriptor{.id = "scalar", .kind = core::DataTypeKind::unsigned_integer}},
    };
    std::unordered_map<std::string, std::optional<core::DataTypeDescriptor>> cache;
    TypeDependencyClosureOptions options;
    options.expand_all_aggregate_fields = true;

    const auto result = TypeDependencyClosure::resolve(
        {}, {"root"}, cache,
        [&](std::span<const std::string> ids) -> core::Result<std::vector<core::DataTypeDescriptor>> {
            std::vector<core::DataTypeDescriptor> descriptors;
            for (const auto& id : ids)
                if (const auto found = catalog.find(id); found != catalog.end())
                    descriptors.push_back(found->second);
            return descriptors;
        },
        {}, {}, options);

    ASSERT_TRUE(result.has_value());
    for (const auto* id : {"root", "nested", "scalar"})
        EXPECT_TRUE(cache.at(id).has_value()) << id;
}

TEST(TypeDependencyClosure, HonorsCancellationBeforeReadingTheNextBatch) {
    std::stop_source cancellation;
    cancellation.request_stop();
    TypeDependencyClosureOptions options;
    options.stop_token = cancellation.get_token();
    std::unordered_map<std::string, std::optional<core::DataTypeDescriptor>> cache;
    bool queried{};

    const auto result = TypeDependencyClosure::resolve(
        {}, {"selected"}, cache,
        [&](std::span<const std::string>) -> core::Result<std::vector<core::DataTypeDescriptor>> {
            queried = true;
            return std::vector<core::DataTypeDescriptor>{};
        },
        {}, {}, options);

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().code, core::DiagnosticCode::cancelled);
    EXPECT_FALSE(queried);
}

} // namespace recode::services::source_materialization::tests
