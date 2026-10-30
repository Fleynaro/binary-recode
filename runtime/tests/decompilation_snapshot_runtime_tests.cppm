// Module purpose: Verifies source-derived dependency extraction independently from SQLite index and task-queue behavior.
// It exercises exact nested field paths and the conservative coverage state used by decompilation snapshots.
module;

#include <gtest/gtest.h>

export module recode.runtime.tests.decompilation_snapshot;

import recode.core;
import recode.runtime.decompilation_index.index;
import recode.runtime.decompilation_index.snapshot;
import std;

namespace recode::runtime::tests {
namespace decompilation_index = recode::runtime::decompilation_index;
/// Verifies the runtime extractor preserves nested pointer, field, and array steps while ignoring comments and literals.
TEST(RuntimeDependencyExtractor, NestedPointerFieldsAndArrayIndexesProduceStableEdges) {
    const std::vector<core::DataTypeDescriptor> types{
        core::DataTypeDescriptor{.id = "type.node-pointer", .kind = core::DataTypeKind::pointer,
                                 .element_type = "type.outer"},
        core::DataTypeDescriptor{.id = "type.outer", .kind = core::DataTypeKind::structure,
                                 .fields = {core::DataTypeField{.id = "field.outer.field1", .name = "field1",
                                                               .type_id = "type.inner-pointer"}}},
        core::DataTypeDescriptor{.id = "type.inner-pointer", .kind = core::DataTypeKind::pointer,
                                 .element_type = "type.inner"},
        core::DataTypeDescriptor{.id = "type.inner", .kind = core::DataTypeKind::structure,
                                 .fields = {core::DataTypeField{.id = "field.inner.field2", .name = "field2",
                                                               .type_id = "type.leaf-array"}}},
        core::DataTypeDescriptor{.id = "type.leaf-array", .kind = core::DataTypeKind::array,
                                 .element_type = "type.leaf", .element_count = 32U},
        core::DataTypeDescriptor{.id = "type.leaf", .kind = core::DataTypeKind::unsigned_integer, .size = 4U}};
    const std::array<decompilation_index::DependencyVariableType, 1> variables{
        decompilation_index::DependencyVariableType{"function:nested.parameter.0", "p", "type.node-pointer"}};
    const auto extracted = decompilation_index::DecompilationDependencyExtractor::extract_source_field_paths(
        "function:nested", "unsigned int read_value(Node *p) { /* p->missing */ "
                           "const char *text = \"p->also_missing\"; return p->field1->field2[23]; }",
        types, variables);
    ASSERT_TRUE(extracted) << (extracted ? "" : extracted.error().message);
    ASSERT_EQ(extracted->access_sites.size(), 1U);
    const auto& site = extracted->access_sites.front();
    EXPECT_EQ(site.root_identity, "function:nested.parameter.0");
    ASSERT_EQ(site.path.size(), 5U);
    EXPECT_EQ(site.path[0].kind, decompilation_index::AccessPathSegmentKind::pointer_dereference);
    EXPECT_EQ(site.path[1].field_identity, "field.outer.field1");
    EXPECT_EQ(site.path[2].kind, decompilation_index::AccessPathSegmentKind::pointer_dereference);
    EXPECT_EQ(site.path[3].field_identity, "field.inner.field2");
    EXPECT_EQ(site.path[4].kind, decompilation_index::AccessPathSegmentKind::array_index);
    EXPECT_EQ(site.path[4].array_index, "23");
    ASSERT_EQ(extracted->dependencies.size(), 3U);
    EXPECT_EQ(extracted->dependencies[0].key.entity_id, "field.outer.field1");
    EXPECT_EQ(extracted->dependencies[1].key.entity_id, "field.inner.field2");
    EXPECT_EQ(extracted->dependencies[2].key.entity_kind, decompilation_index::DependencyEntityKind::data_type);
    EXPECT_EQ(extracted->dependencies[2].key.entity_id, "type.leaf");
    EXPECT_EQ(extracted->coverage, decompilation_index::DependencyCoverage::complete);
}

/// Verifies duplicate parameter/local bindings with one canonical type preserve field dependencies, while type
/// conflicts remain incomplete instead of guessing which structure layout a same-spelled source variable denotes.
TEST(RuntimeDependencyExtractor, EquivalentVariableBindingsKeepFieldReferencesResolvable) {
    const std::vector<core::DataTypeDescriptor> types{
        core::DataTypeDescriptor{.id = "type.entity-pointer", .kind = core::DataTypeKind::pointer,
                                 .element_type = "type.entity"},
        core::DataTypeDescriptor{.id = "type.entity", .kind = core::DataTypeKind::structure,
                                 .fields = {core::DataTypeField{.id = "field.entity.name", .name = "name",
                                                               .type_id = "type.char-pointer"}}},
        core::DataTypeDescriptor{.id = "type.char-pointer", .kind = core::DataTypeKind::pointer,
                                 .element_type = "type.char"},
        core::DataTypeDescriptor{.id = "type.char", .kind = core::DataTypeKind::signed_integer, .size = 1U},
        core::DataTypeDescriptor{.id = "type.other", .kind = core::DataTypeKind::structure},
    };
    const std::array equivalent_bindings{
        decompilation_index::DependencyVariableType{"function:entity.parameter.this", "this", "type.entity-pointer"},
        decompilation_index::DependencyVariableType{"function:entity.recovered.this", "this", "type.entity-pointer"},
    };
    const auto resolved = decompilation_index::DecompilationDependencyExtractor::extract_source_field_paths(
        "function:entity", "Entity *Entity(Entity *this, char *name) { this->name = name; return this; }", types,
        equivalent_bindings);

    ASSERT_TRUE(resolved) << (resolved ? "" : resolved.error().message);
    ASSERT_EQ(resolved->access_sites.size(), 1U);
    EXPECT_EQ(resolved->access_sites.front().root_identity, "function:entity.parameter.this");
    EXPECT_EQ(resolved->dependencies.front().key.entity_kind, decompilation_index::DependencyEntityKind::structure_field);
    EXPECT_EQ(resolved->dependencies.front().key.entity_id, "field.entity.name");
    EXPECT_EQ(resolved->coverage, decompilation_index::DependencyCoverage::complete);

    auto conflicting_bindings = equivalent_bindings;
    conflicting_bindings[1].type_identity = "type.other";
    const auto unresolved = decompilation_index::DecompilationDependencyExtractor::extract_source_field_paths(
        "function:entity", "Entity *Entity(Entity *this) { return this->name; }", types, conflicting_bindings);
    ASSERT_TRUE(unresolved) << (unresolved ? "" : unresolved.error().message);
    EXPECT_TRUE(unresolved->dependencies.empty());
    EXPECT_EQ(unresolved->coverage, decompilation_index::DependencyCoverage::partial);
}

/// Verifies Ghidra's quoted vtable pseudo-symbol does not cause the scanner to hide later generated field accesses.
TEST(RuntimeDependencyExtractor, QuotedVtableSymbolPreservesFollowingFieldReferences) {
    const std::vector<core::DataTypeDescriptor> types{
        core::DataTypeDescriptor{.id = "type.entity-pointer", .kind = core::DataTypeKind::pointer,
                                 .element_type = "type.entity"},
        core::DataTypeDescriptor{.id = "type.entity", .kind = core::DataTypeKind::structure,
                                 .fields = {core::DataTypeField{.id = "field.entity.id", .name = "id",
                                                               .type_id = "type.int4"},
                                            core::DataTypeField{.id = "field.entity.name", .name = "name",
                                                               .type_id = "type.char-pointer"}}},
        core::DataTypeDescriptor{.id = "type.char-pointer", .kind = core::DataTypeKind::pointer,
                                 .element_type = "type.char"},
        core::DataTypeDescriptor{.id = "type.char", .kind = core::DataTypeKind::signed_integer, .size = 1U},
        core::DataTypeDescriptor{.id = "type.int4", .kind = core::DataTypeKind::signed_integer, .size = 4U},
    };
    const std::array variables{
        decompilation_index::DependencyVariableType{"function:entity.parameter.this", "this", "type.entity-pointer"},
        decompilation_index::DependencyVariableType{"function:entity.parameter.id", "param_1", "type.int4"},
        decompilation_index::DependencyVariableType{"function:entity.parameter.name", "param_2", "type.char-pointer"},
    };
    const auto source = R"(Entity *Entity(Entity *this, int param_1, char *param_2) {
    this->id = param_1;
    *(PdbFunctionType_4196* **)this = engine::Entity::`vftable';
    this->name = param_2;
    return this;
})";

    const auto extracted = decompilation_index::DecompilationDependencyExtractor::extract_source_field_paths(
        "function:entity", source, types, variables);

    ASSERT_TRUE(extracted) << (extracted ? "" : extracted.error().message);
    ASSERT_EQ(extracted->access_sites.size(), 2U);
    ASSERT_EQ(extracted->dependencies.size(), 4U);
    EXPECT_EQ(extracted->dependencies[0].key.entity_id, "field.entity.id");
    EXPECT_EQ(extracted->dependencies[1].key.entity_id, "type.int4");
    EXPECT_EQ(extracted->dependencies[2].key.entity_id, "field.entity.name");
    EXPECT_EQ(extracted->dependencies[3].key.entity_id, "type.char-pointer");
    EXPECT_EQ(extracted->coverage, decompilation_index::DependencyCoverage::complete);
}

/// Verifies nested member extraction has no fixed field-depth limit and preserves every stable field identity.
TEST(RuntimeDependencyExtractor, ArbitrarilyNestedFieldPathRetainsEverySegment) {
    constexpr std::size_t field_count = 96U;
    std::vector<core::DataTypeDescriptor> types;
    types.reserve(field_count + 2U);
    types.push_back(core::DataTypeDescriptor{.id = "type.pointer", .kind = core::DataTypeKind::pointer,
                                             .element_type = "type.level.0"});
    std::string expression{"p->"};
    for (std::size_t index = 0; index < field_count; ++index) {
        const auto field_name = "field" + std::to_string(index);
        const auto field_identity = "field.identity." + std::to_string(index);
        const auto next_type = index + 1U == field_count ? "type.leaf" : "type.level." + std::to_string(index + 1U);
        types.push_back(core::DataTypeDescriptor{
            .id = "type.level." + std::to_string(index),
            .kind = core::DataTypeKind::structure,
            .fields = {core::DataTypeField{.id = field_identity, .name = field_name, .type_id = next_type}},
        });
        if (index != 0U)
            expression.push_back('.');
        expression += field_name;
    }
    types.push_back(core::DataTypeDescriptor{.id = "type.leaf", .kind = core::DataTypeKind::unsigned_integer,
                                             .size = 4U});
    const std::array<decompilation_index::DependencyVariableType, 1> variables{
        decompilation_index::DependencyVariableType{"function:deep.parameter.0", "p", "type.pointer"}};
    const auto source = "unsigned int access(Node *p) { return " + expression + "; }";

    const auto extracted = decompilation_index::DecompilationDependencyExtractor::extract_source_field_paths(
        "function:deep", source, types, variables);

    ASSERT_TRUE(extracted) << (extracted ? "" : extracted.error().message);
    ASSERT_EQ(extracted->access_sites.size(), 1U);
    EXPECT_EQ(extracted->access_sites.front().path.size(), field_count + 1U);
    EXPECT_EQ(extracted->access_sites.front().path.front().kind,
              decompilation_index::AccessPathSegmentKind::pointer_dereference);
    EXPECT_EQ(extracted->access_sites.front().path[1].field_identity, "field.identity.0");
    EXPECT_EQ(extracted->access_sites.front().path[field_count].field_identity,
              "field.identity." + std::to_string(field_count - 1U));
    EXPECT_EQ(extracted->coverage, decompilation_index::DependencyCoverage::complete);
}

/// Verifies an unresolved pointer member chain stays visibly partial instead of looking like a verified empty index.
TEST(RuntimeDependencyExtractor, UnknownMemberRootKeepsCoveragePartial) {
    const std::vector<core::DataTypeDescriptor> types;
    const std::array<decompilation_index::DependencyVariableType, 0> variables{};
    const auto extracted = decompilation_index::DecompilationDependencyExtractor::extract_source_field_paths(
        "function:unknown", "unsigned int access(void) { return unavailable->field; }", types, variables);

    ASSERT_TRUE(extracted) << (extracted ? "" : extracted.error().message);
    EXPECT_TRUE(extracted->access_sites.empty());
    EXPECT_TRUE(extracted->dependencies.empty());
    EXPECT_EQ(extracted->coverage, decompilation_index::DependencyCoverage::partial);
}

/// Verifies the indexed type resolver retains only descriptors touched by one function's member expression.
TEST(RuntimeDependencyExtractor, IndexedTypeLookupDoesNotEnumerateUnrelatedTypes) {
    const std::map<std::string, core::DataTypeDescriptor, std::less<>> types{
        {"type.pointer", core::DataTypeDescriptor{.id = "type.pointer", .kind = core::DataTypeKind::pointer,
                                                   .element_type = "type.root"}},
        {"type.root", core::DataTypeDescriptor{.id = "type.root", .kind = core::DataTypeKind::structure,
                                                .fields = {core::DataTypeField{.id = "field.root.value",
                                                                              .name = "value",
                                                                              .type_id = "type.leaf"}}}},
        {"type.unrelated", core::DataTypeDescriptor{.id = "type.unrelated", .kind = core::DataTypeKind::structure}},
    };
    std::set<std::string, std::less<>> requested_type_ids;
    const auto lookup = [&types, &requested_type_ids](std::string_view id)
        -> std::optional<core::DataTypeDescriptor> {
        requested_type_ids.emplace(id);
        const auto found = types.find(id);
        return found == types.end() ? std::nullopt : std::optional<core::DataTypeDescriptor>{found->second};
    };
    const std::array variables{
        decompilation_index::DependencyVariableType{"function:scoped.parameter.0", "p", "type.pointer"}};

    const auto extracted = decompilation_index::DecompilationDependencyExtractor::extract_source_field_paths_with_lookup(
        "function:scoped", "int read_value(Node *p) { return p->value; }", lookup, variables);

    ASSERT_TRUE(extracted) << (extracted ? "" : extracted.error().message);
    ASSERT_EQ(extracted->access_sites.size(), 1U);
    ASSERT_EQ(extracted->dependencies.size(), 2U);
    EXPECT_EQ(extracted->dependencies.front().key.entity_id, "field.root.value");
    EXPECT_EQ(extracted->dependencies.back().key.entity_id, "type.leaf");
    EXPECT_EQ(requested_type_ids, (std::set<std::string, std::less<>>{"type.pointer", "type.root"}));
}

} // namespace recode::runtime::tests
