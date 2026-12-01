// Module purpose: Verifies structure-method selection, path policy, and bounded ownership planning.
// Inputs are core snapshots; the tests do not open a project, SQLite database, RPC server, or filesystem.
module;

#include <gtest/gtest.h>

export module recode.services.source_materialization.tests.structure_method_planner;

import recode.core;
import recode.services.source_materialization;
import std;

namespace recode::services::source_materialization::tests {
namespace core = recode::core;

namespace {

[[nodiscard]] core::FunctionSnapshot function_with_first_parameter(std::string id, std::string type_id) {
    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{id}, core::Address{core::AddressSpaceId{"ram"}, 0x1000U}};
    core::FunctionSignature signature;
    signature.parameters.push_back(core::FunctionParameter{.name = "self", .type = core::DataTypeId{type_id}});
    function.signature = std::move(signature);
    return function;
}

} // namespace

TEST(StructureMethodPlanner, SelectsOnlyTheFirstPointerParameterAndSortsByIdentity) {
    auto later = function_with_first_parameter("function.zeta", "type.pointer_actor");
    auto earlier = function_with_first_parameter("function.alpha", "type.pointer_actor");
    auto direct = function_with_first_parameter("function.direct", "type.actor");
    auto other_pointer = function_with_first_parameter("function.other", "type.pointer_vehicle");
    auto second_parameter = function_with_first_parameter("function.second", "type.void");
    second_parameter.signature->parameters.push_back(
        core::FunctionParameter{.name = "value", .type = core::DataTypeId{"type.pointer_actor"}, .ordinal = 1U});
    auto no_signature = function_with_first_parameter("function.no_signature", "type.pointer_actor");
    no_signature.signature.reset();
    const std::vector<core::FunctionSnapshot> functions{later, direct, other_pointer, second_parameter, earlier,
                                                        no_signature};

    core::DataTypeDescriptor actor_pointer;
    actor_pointer.id = "type.pointer_actor";
    actor_pointer.kind = core::DataTypeKind::pointer;
    actor_pointer.element_type = "type.actor";
    core::DataTypeDescriptor vehicle_pointer;
    vehicle_pointer.id = "type.pointer_vehicle";
    vehicle_pointer.kind = core::DataTypeKind::pointer;
    vehicle_pointer.element_type = "type.vehicle";
    const std::vector<core::DataTypeDescriptor> parameter_types{actor_pointer, vehicle_pointer};

    SourceMaterializationService service;
    const auto selected = service.select_structure_method_candidates(
        {.structure_type_id = "type.actor",
         .candidate_functions = std::span<const core::FunctionSnapshot>{functions},
         .candidate_parameter_types = std::span<const core::DataTypeDescriptor>{parameter_types}});

    ASSERT_TRUE(selected.has_value());
    EXPECT_EQ(*selected, (std::vector<std::size_t>{4U, 0U}));
}

TEST(StructureMethodPlanner, UsesNamespaceDerivedPathsAndPreservesValidatedOverrides) {
    core::DataTypeDescriptor actor;
    actor.id = "type.actor";
    actor.name = "Actor";
    actor.namespace_name = "engine::actors";
    actor.kind = core::DataTypeKind::structure;

    SourceMaterializationService service;
    const auto defaults = service.structure_method_file_paths(actor, std::nullopt);
    ASSERT_TRUE(defaults.has_value());
    EXPECT_EQ(defaults->header_relative_path, "functions/structures/engine/actors/Actor.h");
    EXPECT_EQ(defaults->implementation_relative_path, "functions/structures/engine/actors/Actor.cpp");

    const auto override = service.structure_method_file_paths(actor, "custom/actor_methods.h");
    ASSERT_TRUE(override.has_value());
    EXPECT_EQ(override->header_relative_path, "custom/actor_methods.h");
    EXPECT_EQ(override->implementation_relative_path, "custom/actor_methods.cpp");
}

TEST(StructureMethodPlanner, RejectsUnsafeExplicitHeaderPathsBeforeOwnershipPlanning) {
    core::DataTypeDescriptor actor;
    actor.id = "type.actor";
    actor.name = "Actor";
    actor.kind = core::DataTypeKind::structure;
    SourceMaterializationService service;

    for (const auto path : {std::string_view{}, std::string_view{"..\\escape.h"},
                            std::string_view{"nested/../escape.h"}, std::string_view{"nested/./escape.h"},
                            std::string_view{"rooted\\escape.h.cpp"}, std::string_view{"C:\\escape.h"},
                            std::string_view{"nested:escape.h"}, std::string_view{"nested\\escape.cpp"}})
        EXPECT_FALSE(service.structure_method_file_paths(actor, path).has_value()) << path;

    std::string too_many_components;
    for (std::size_t index{}; index < 128U; ++index)
        too_many_components += "a/";
    too_many_components += "methods.h";
    EXPECT_FALSE(service.structure_method_file_paths(actor, too_many_components).has_value());

    std::string oversized(4097U, 'a');
    oversized += ".h";
    EXPECT_FALSE(service.structure_method_file_paths(actor, oversized).has_value());
}

TEST(StructureMethodPlanner, PlansTargetMembershipAndPrunesEmptyOldFiles) {
    auto function = function_with_first_parameter("function.actor_update", "type.pointer_actor");
    const std::vector<core::FunctionSnapshot> functions{function};
    const core::GeneratedSourceFileMember declaration{core::GeneratedSourceEntityKind::function,
                                                       "function.actor_update",
                                                       core::GeneratedSourceEntityRole::declaration};
    const core::GeneratedSourceFileMember definition{core::GeneratedSourceEntityKind::function,
                                                     "function.actor_update",
                                                     core::GeneratedSourceEntityRole::definition};
    const core::GeneratedSourceFileMember retained{core::GeneratedSourceEntityKind::data_type,
                                                   "type.unrelated",
                                                   core::GeneratedSourceEntityRole::declaration};

    core::GeneratedSourceFile header;
    header.id = "group.header";
    header.relative_path = "functions/structures/Actor.h";
    header.kind = core::GeneratedSourceFileKind::header;
    header.members.push_back({core::GeneratedSourceEntityKind::data_type, "type.actor",
                              core::GeneratedSourceEntityRole::declaration});
    core::GeneratedSourceFile implementation;
    implementation.id = "group.implementation";
    implementation.relative_path = "functions/structures/Actor.cpp";
    implementation.kind = core::GeneratedSourceFileKind::implementation;

    core::GeneratedSourceFile old_header;
    old_header.id = "old.header";
    old_header.relative_path = "functions/Actor.h";
    old_header.kind = core::GeneratedSourceFileKind::header;
    old_header.members = {declaration, retained};
    core::GeneratedSourceFile old_implementation;
    old_implementation.id = "old.implementation";
    old_implementation.relative_path = "functions/Actor.cpp";
    old_implementation.kind = core::GeneratedSourceFileKind::implementation;
    old_implementation.members = {definition};
    const std::vector<core::GeneratedSourceFile> existing_files{old_header, old_implementation};
    const std::vector<core::SourceMaterializationGeneratedSourceMemberOwner> owners{
        {.member = declaration, .file_id = old_header.id, .relative_path = old_header.relative_path},
        {.member = definition, .file_id = old_implementation.id, .relative_path = old_implementation.relative_path},
    };

    core::SourceMaterializationStructureMethodFilePlanRequest request{
        .structure_type_id = "type.actor",
        .target_header = header,
        .target_implementation = implementation,
        .member_owners = std::span<const core::SourceMaterializationGeneratedSourceMemberOwner>{owners},
        .existing_files = std::span<const core::GeneratedSourceFile>{existing_files},
        .current_type_header_path = "types/Actor.h",
    };

    SourceMaterializationService service;
    const auto selected_members = service.structure_method_members(
        {.structure_type_id = "type.actor", .functions = std::span<const core::FunctionSnapshot>{functions}});
    ASSERT_TRUE(selected_members.has_value());
    request.selected_members = *selected_members;
    request.selected_function_count = functions.size();
    const auto plan = service.plan_structure_method_files(request);

    ASSERT_TRUE(plan.has_value());
    ASSERT_EQ(plan->preflight_header.members.size(), 2U);
    EXPECT_TRUE(std::ranges::find(plan->preflight_header.members, declaration) != plan->preflight_header.members.end());
    ASSERT_EQ(plan->files_to_upsert.size(), 3U);
    EXPECT_EQ(plan->files_to_upsert[0].id, "old.header");
    EXPECT_EQ(plan->files_to_upsert[0].members, (std::vector<core::GeneratedSourceFileMember>{retained}));
    EXPECT_EQ(plan->files_to_upsert[1].id, "group.header");
    EXPECT_EQ(plan->files_to_upsert[1].members.size(), 2U);
    EXPECT_EQ(plan->files_to_upsert[2].id, "group.implementation");
    EXPECT_EQ(plan->files_to_upsert[2].members, (std::vector<core::GeneratedSourceFileMember>{definition}));
    EXPECT_EQ(plan->file_ids_to_remove, (std::vector<std::string>{"old.implementation"}));
    EXPECT_TRUE(plan->publish_implementation);
    EXPECT_TRUE(plan->superseded_function_header_paths.contains("types/Actor.h"));
    EXPECT_TRUE(plan->superseded_function_header_paths.contains("functions/Actor.h"));
}

TEST(StructureMethodPlanner, RejectsCandidateAndMutationBudgetsBeforePlanning) {
    SourceMaterializationService service;
    const auto candidates = service.select_structure_method_candidates(
        {.structure_type_id = "type.actor", .maximum_candidates = 0U});
    EXPECT_FALSE(candidates.has_value());

    core::SourceMaterializationStructureMethodFilePlanRequest request;
    request.structure_type_id = "type.actor";
    request.target_header.id = "header";
    request.target_header.relative_path = "functions/Actor.h";
    request.target_header.kind = core::GeneratedSourceFileKind::header;
    request.target_implementation.id = "implementation";
    request.target_implementation.relative_path = "functions/Actor.cpp";
    request.target_implementation.kind = core::GeneratedSourceFileKind::implementation;
    request.maximum_file_mutations = 257U;
    EXPECT_FALSE(service.plan_structure_method_files(request).has_value());
}

} // namespace recode::services::source_materialization::tests
