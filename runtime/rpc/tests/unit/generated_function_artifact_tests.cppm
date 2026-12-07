// Module purpose: Verifies canonical generated-function declarations, field mappings, native-name fallback, and caller reports.
// Its focused builder helper and project fixture support declaration/report contracts without server transport setup.
module;

#include <gtest/gtest.h>

export module recode.runtime.rpc.tests.generated_function_artifact;

import recode.runtime.rpc.tests;
import recode.runtime.rpc.tests.scoped_rpc_project;
import recode.runtime.decompilation_index.snapshot;
import recode.runtime.source_materialization.providers;
import recode.services.source_materialization;
import recode.source_materialization.msvc_name_mangler;
import recode.runtime.rpc.service.backend_source_rpc;
import recode.runtime.rpc.service.source.project_metadata;
import std;

namespace recode::runtime::rpc::tests {
namespace protocol = recode::runtime::rpc::protocol;
namespace core = recode::core;
namespace decompilation_index = recode::runtime::decompilation_index;
namespace source = recode::runtime::rpc::service::source;
namespace debugger_dto = recode::runtime::rpc::debugger::dto;
namespace debugger_model = recode::core::debugger;
namespace http = recode::runtime::rpc::http;
namespace rpc_service = recode::runtime::rpc::service;

/// Rejects cached generated C++ when its persisted typed prototype no longer matches the current project snapshot.
TEST(RuntimeRpcGeneratedFunctionArtifact, DurableSourceCacheRequiresMatchingTypedSignature) {
    core::FunctionSignature persisted_signature;
    persisted_signature.return_type = core::DataTypeId{"type.uint32"};
    persisted_signature.comment = "Original function comment";
    core::FunctionParameter parameter;
    parameter.id = "parameter-0";
    parameter.name = "value";
    parameter.type = core::DataTypeId{"type.uint32"};
    parameter.comment = "Original parameter comment";
    persisted_signature.parameters.push_back(std::move(parameter));

    source::GeneratedFunctionArtifact artifact;
    artifact.signature = persisted_signature;
    const auto presentation = artifact.to_json();

    EXPECT_TRUE(source::GeneratedFunctionArtifact::source_signature_matches(presentation, persisted_signature));

    auto different_origin = persisted_signature;
    different_origin.source = "archive";
    EXPECT_TRUE(source::GeneratedFunctionArtifact::source_signature_matches(presentation, different_origin));

    auto changed_comment = persisted_signature;
    changed_comment.comment = "Updated function comment";
    EXPECT_FALSE(source::GeneratedFunctionArtifact::source_signature_matches(presentation, changed_comment));

    auto changed_parameter_comment = persisted_signature;
    changed_parameter_comment.parameters.front().comment = "Updated parameter comment";
    EXPECT_FALSE(source::GeneratedFunctionArtifact::source_signature_matches(presentation,
                                                                               changed_parameter_comment));

    EXPECT_TRUE(source::GeneratedFunctionArtifact::source_signature_matches(presentation, std::nullopt));
}

/// Resolves an imported GZF pointer spelling to its canonical pointee for function-header source mapping.
TEST(RuntimeRpcSourceMapTypeClosure, ResolvesImportedPointerSpellingToCanonicalType) {
    ScopedRpcProject project;
    core::DataTypeDescriptor ped;
    ped.id = "type.engine.ped";
    ped.name = "Ped";
    ped.namespace_name = "engine";
    ped.kind = core::DataTypeKind::structure;
    ASSERT_TRUE(project.facade()->upsert_data_type(std::move(ped)));

    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{"type.void"};
    signature.this_call = true;
    signature.parameters = {core::FunctionParameter{.name = "this",
                                                    .type = core::DataTypeId{"engine::Ped_*"},
                                                    .ordinal = 0U,
                                                    .id = "FUN_140002080.parameter.0"}};
    const auto types = recode::runtime::source_materialization::source_map_signature_type_closure(
        project.facade()->query(), signature, 16U);
    ASSERT_TRUE(types.has_value()) << types.error().message;

    const auto pointer = std::ranges::find(*types, "engine::Ped_*", &core::DataTypeDescriptor::id);
    ASSERT_NE(pointer, types->end());
    EXPECT_EQ(pointer->kind, core::DataTypeKind::pointer);
    EXPECT_EQ(pointer->element_type, "type.engine.ped");

    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{"FUN_140002080"},
                                     core::Address{core::AddressSpaceId{"ram"}, 0x140002080U}};
    function.name = "damage";
    function.namespace_name = "engine::Ped";
    const auto source_type_name = [](const core::DataTypeDescriptor& type) {
        return type.id == "type.engine.ped" ? std::string{"Ped_"} : type.name;
    };
    const core::SourceMaterializationSourceMapContext map_context{
        .file_id = "functions.engine.Ped.damage.header",
        .relative_path = "functions/engine/Ped/FUN_140002080.h",
        .file_generation = 1U,
        .source_type_name = source_type_name,
    };
    constexpr std::string_view header = "void_t __thiscall engine::Ped::damage(engine::Ped_* this_);\n";
    const auto entries = recode::services::source_materialization::SourceMapBuilder::map_function_declaration(
        header, function, signature, *types, map_context);
    ASSERT_TRUE(entries.has_value()) << entries.error().message;
    const auto receiver_type = std::ranges::find_if(*entries, [](const auto& entry) {
        return entry.entity_kind == core::SourceMaterializationEntityKind::data_type &&
               entry.related_entity_id == "FUN_140002080.parameter.0" && entry.edit_target == "type";
    });
    ASSERT_NE(receiver_type, entries->end());
    EXPECT_EQ(receiver_type->entity_id, "engine::Ped_*");
    EXPECT_EQ(receiver_type->referenced_type_id, "engine::Ped_*");
    EXPECT_EQ(receiver_type->related_entity_id, "FUN_140002080.parameter.0");
}

/// Keeps globally qualified typedef pointers resolvable through the runtime provider used by MASM mangling.
TEST(RuntimeRpcSourceMaterializationInputProvider, LoadsQualifiedTypedefClosureForFunctionMangling) {
    ScopedRpcProject project;
    core::DataTypeDescriptor windows_ulong;
    windows_ulong.id = "ghidra.type.129";
    windows_ulong.name = "ulong";
    windows_ulong.kind = core::DataTypeKind::unsigned_integer;
    windows_ulong.size = 4U;
    windows_ulong.source_name = "ulong";
    ASSERT_TRUE(project.facade()->upsert_data_type(std::move(windows_ulong)));

    core::DataTypeDescriptor dword;
    dword.id = "ghidra.type.360287970189639690";
    dword.name = "DWORD";
    dword.namespace_name = "WinDef_h";
    dword.kind = core::DataTypeKind::typedef_type;
    dword.element_type = "ghidra.type.129";
    dword.size = 4U;
    ASSERT_TRUE(project.facade()->upsert_data_type(std::move(dword)));

    core::DataTypeDescriptor dword_pointer;
    dword_pointer.id = "ghidra.type.288230376151711760";
    dword_pointer.name = "DWORD*";
    dword_pointer.namespace_name = "WinDef_h";
    dword_pointer.kind = core::DataTypeKind::pointer;
    dword_pointer.element_type = "ghidra.type.360287970189639690";
    dword_pointer.size = 8U;
    ASSERT_TRUE(project.facade()->upsert_data_type(std::move(dword_pointer)));

    core::FunctionSignature canonical_signature;
    canonical_signature.return_type = core::DataTypeId{"ghidra.type.288230376151711760"};
    canonical_signature.parameters = {
        core::FunctionParameter{.name = "value", .type = core::DataTypeId{"ghidra.type.288230376151711760"},
                                .ordinal = 0U},
    };
    core::FunctionSnapshot canonical_function;
    canonical_function.key = core::FunctionKey{core::EntityId{"FUN_14000a650"},
                                               core::Address{core::AddressSpaceId{"ram"}, 0x14000a650U}};
    canonical_function.signature = canonical_signature;
    const auto query = project.facade()->query();
    core::SourceMaterializationInput canonical_input;
    canonical_input.project_revision = query->current_revision().value;
    canonical_input.file.kind = core::GeneratedSourceFileKind::implementation;
    canonical_input.functions.push_back(std::move(canonical_function));
    // Simulate a stale cached declaration carrying the right stable identity but the wrong persisted shape.
    // Provider reads from its pinned project snapshot must replace it before the mangler sees the descriptor.
    core::DataTypeDescriptor stale_dword;
    stale_dword.id = "ghidra.type.360287970189639690";
    stale_dword.name = "DWORD";
    stale_dword.namespace_name = "WinDef_h";
    stale_dword.kind = core::DataTypeKind::structure;
    stale_dword.size = 4U;
    canonical_input.types.push_back(std::move(stale_dword));
    const auto provider = project.facade()->source_materialization_input_provider(query);
    const auto canonical_populated = provider.populate(canonical_input, {});
    ASSERT_TRUE(canonical_populated) << canonical_populated.error().message;
    EXPECT_NE(std::ranges::find(canonical_input.types, "ghidra.type.288230376151711760",
                                &core::DataTypeDescriptor::id), canonical_input.types.end());
    EXPECT_NE(std::ranges::find(canonical_input.types, "ghidra.type.360287970189639690",
                                &core::DataTypeDescriptor::id), canonical_input.types.end());
    EXPECT_NE(std::ranges::find(canonical_input.types, "ghidra.type.129", &core::DataTypeDescriptor::id),
              canonical_input.types.end());
    const auto canonical_dword = std::ranges::find(canonical_input.types, "ghidra.type.360287970189639690",
                                                   &core::DataTypeDescriptor::id);
    ASSERT_NE(canonical_dword, canonical_input.types.end());
    EXPECT_EQ(canonical_dword->kind, core::DataTypeKind::typedef_type);
    EXPECT_EQ(canonical_dword->element_type, "ghidra.type.129");
    const auto canonical_decorated = recode::source_materialization::masm::MsvcNameMangler{}.function(
        "FUN_14000a650", &canonical_signature, canonical_input.types);
    ASSERT_TRUE(canonical_decorated) << canonical_decorated.error().message;
    EXPECT_EQ(*canonical_decorated, "?FUN_14000a650@@YAPEAKPEAK@Z");

    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{"::WinDef_h::DWORD*"};
    signature.parameters = {
        core::FunctionParameter{.name = "param_1", .type = core::DataTypeId{"::WinDef_h::DWORD*"}, .ordinal = 0U},
        core::FunctionParameter{.name = "param_2", .type = core::DataTypeId{"uint4"}, .ordinal = 1U},
        core::FunctionParameter{.name = "param_3", .type = core::DataTypeId{"int1*"}, .ordinal = 2U},
        core::FunctionParameter{.name = "param_4", .type = core::DataTypeId{"uint8"}, .ordinal = 3U},
    };
    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{"FUN_14000a650"},
                                     core::Address{core::AddressSpaceId{"ram"}, 0x14000a650U}};
    function.signature = signature;

    core::SourceMaterializationInput input;
    input.project_revision = query->current_revision().value;
    input.file.kind = core::GeneratedSourceFileKind::implementation;
    input.functions.push_back(std::move(function));
    const auto populated = provider.populate(input, {});
    ASSERT_TRUE(populated) << populated.error().message;

    EXPECT_NE(std::ranges::find(input.types, "ghidra.type.360287970189639690", &core::DataTypeDescriptor::id),
              input.types.end());
    EXPECT_NE(std::ranges::find(input.types, "ghidra.type.129", &core::DataTypeDescriptor::id), input.types.end());
    const auto decorated = recode::source_materialization::masm::MsvcNameMangler{}.function(
        "FUN_14000a650", &signature, input.types);
    ASSERT_TRUE(decorated) << decorated.error().message;
    EXPECT_EQ(*decorated, "?FUN_14000a650@@YAPEAKPEAKIPEAC_K@Z");
}

/// Verifies a call-site ABI lookup can recover source from the native artifact before RPC presentation publication.
TEST(RuntimeRpcRecoveredSignatureSource, UsesNativeSourceWhenRpcPresentationIsAbsent) {
    constexpr std::string_view native_source{
        "uint8 FUN_1411daf10(int8 *param_1,int4 param_2) { return 0; }"};
    const auto envelope = JsonValue::parse(
        R"({"source":"uint8 FUN_1411daf10(int8 *param_1,int4 param_2) { return 0; }","rpcBuildInput":{}})");

    const auto source = rpc_service::BackendSourceRpcService::durable_source_for_signature_recovery(envelope);

    ASSERT_TRUE(source);
    EXPECT_EQ(*source, native_source);
}

/// Never selects generated ReCode C++ for signature recovery, even when the original native source is absent.
TEST(RuntimeRpcRecoveredSignatureSource, NeverParsesGeneratedPresentationForSignatureRecovery) {
    const auto current = JsonValue::parse(
        R"({"source":"native","rpcArtifact":{"source":"presented"}})");
    const auto generated_only = JsonValue::parse(
        R"({"rpcArtifact":{"source":"uint32_t GeneratedName(uint64_t value) { return value; }"}})");
    const auto empty_native_with_generated = JsonValue::parse(
        R"({"source":"","rpcArtifact":{"source":"presented"}})");

    const auto current_source = rpc_service::BackendSourceRpcService::durable_source_for_signature_recovery(current);
    const auto generated_only_source =
        rpc_service::BackendSourceRpcService::durable_source_for_signature_recovery(generated_only);
    const auto empty_native_source =
        rpc_service::BackendSourceRpcService::durable_source_for_signature_recovery(empty_native_with_generated);

    ASSERT_TRUE(current_source);
    EXPECT_EQ(*current_source, "native");
    EXPECT_FALSE(generated_only_source);
    EXPECT_FALSE(empty_native_source);
}

/// Keeps queued cache invalidation from pinning the project state mutex while source publication is busy.
TEST(RuntimeRpcGeneratedFunctionInvalidation, ReleasesProjectStateWhileWaitingForPublicationMutex) {
    ScopedRpcProject project;
    rpc_service::BackendProjectState project_state;
    project_state.facade = project.facade();
    rpc_service::BackendQueryState query_state;
    rpc_service::BackendListingState listing_state;
    rpc_service::BackendSourceState source_state;
    std::jthread generation_worker;
    std::shared_mutex state_mutex;
    std::atomic_uint32_t queued_task_waiters{};
    std::shared_mutex source_publication_mutex;
    std::atomic_uint32_t invalidated_function_count{};
    const auto materialization_service =
        std::make_shared<const recode::services::source_materialization::SourceMaterializationService>();
    rpc_service::BackendSourceRpcContext context{
        .project_state = project_state,
        .query_state = query_state,
        .listing_state = listing_state,
        .source_state = source_state,
        .materialization_service = materialization_service,
        .generation_worker = generation_worker,
        .state_mutex = state_mutex,
        .queued_task_waiters = queued_task_waiters,
        .source_publication_mutex = source_publication_mutex,
        .invalidate_function_source_artifacts = [&](std::string_view) {
            invalidated_function_count.fetch_add(1U, std::memory_order_relaxed);
        },
    };
    rpc_service::BackendSourceRpcService source_rpc{std::move(context)};

    std::unique_lock publication_lock{source_publication_mutex};
    std::atomic_bool invalidation_started{};
    const std::array function_ids{std::string{"function-1"}};
    std::jthread invalidator([&] {
        invalidation_started.store(true, std::memory_order_release);
        source_rpc.invalidate_queued_function_sources(function_ids);
    });
    while (!invalidation_started.load(std::memory_order_acquire))
        std::this_thread::yield();
    std::this_thread::sleep_for(std::chrono::milliseconds{20});

    bool state_mutex_available_while_publication_is_held{};
    const auto state_probe_deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds{250};
    while (std::chrono::steady_clock::now() < state_probe_deadline) {
        {
            std::unique_lock state_probe{state_mutex, std::try_to_lock};
            if (state_probe.owns_lock()) {
                state_mutex_available_while_publication_is_held = true;
                break;
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds{1});
    }

    publication_lock.unlock();
    invalidator.join();

    EXPECT_TRUE(state_mutex_available_while_publication_is_held);
    EXPECT_EQ(invalidated_function_count.load(std::memory_order_relaxed), 1U);
}

/// Keeps sibling artifacts produced after a coordinator run starts out of that run's signature inputs.
TEST(RuntimeRpcRecoveredSignatureSource, ExcludesArtifactsAtOrAfterCoordinatorRunWatermark) {
    using rpc_service::BackendSourceRpcService;

    EXPECT_TRUE(BackendSourceRpcService::signature_artifact_precedes_run_watermark(40U, 41U));
    EXPECT_FALSE(BackendSourceRpcService::signature_artifact_precedes_run_watermark(41U, 41U));
    EXPECT_FALSE(BackendSourceRpcService::signature_artifact_precedes_run_watermark(42U, 41U));
    EXPECT_TRUE(BackendSourceRpcService::signature_artifact_precedes_run_watermark(42U, 0U));
}

/// Verifies source recovery maps native primitives and retains pointers to indexed project types.
TEST(RuntimeRpcRecoveredSignatureSource, ParsesAllParametersFromNativeDecompilerSource) {
    ScopedRpcProject project;
    core::DataTypeDescriptor vtable_type;
    vtable_type.id = "type.test.savegame_load_montage_vftable";
    vtable_type.name = "CSavegameQueuedOperation_LoadMontage_vftable";
    vtable_type.namespace_name = "ClassDataTypes::CSavegameQueuedOperation_LoadMontage";
    vtable_type.kind = core::DataTypeKind::structure;
    vtable_type.size = 40U;
    vtable_type.alignment = 8U;
    ASSERT_TRUE(project.facade()->upsert_data_type(std::move(vtable_type)));

    rpc_service::BackendProjectState project_state;
    project_state.facade = project.facade();
    rpc_service::BackendQueryState query_state;
    rpc_service::BackendListingState listing_state;
    rpc_service::BackendSourceState source_state;
    std::jthread generation_worker;
    std::shared_mutex state_mutex;
    std::atomic_uint32_t queued_task_waiters{};
    std::shared_mutex source_publication_mutex;
    const auto materialization_service =
        std::make_shared<const recode::services::source_materialization::SourceMaterializationService>();
    rpc_service::BackendSourceRpcContext context{
        .project_state = project_state,
        .query_state = query_state,
        .listing_state = listing_state,
        .source_state = source_state,
        .materialization_service = materialization_service,
        .generation_worker = generation_worker,
        .state_mutex = state_mutex,
        .queued_task_waiters = queued_task_waiters,
        .source_publication_mutex = source_publication_mutex,
    };
    rpc_service::BackendSourceRpcService source_rpc{std::move(context)};

    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{"function-1"},
                                     core::Address{core::AddressSpaceId{"ram"}, 0x1411daf10ULL}};
    function.name = "FUN_1411daf10";
    constexpr std::string_view native_source{
        "bool FUN_1411daf10(undefined8 param_1, "
        "ClassDataTypes::CSavegameQueuedOperation_LoadMontage::CSavegameQueuedOperation_LoadMontage_vftable *param_2, "
        "code *param_3) "
        "{ return param_1 != 0; }"};
    const auto signature =
        source_rpc.function_signature_for_source(function, native_source, project.facade()->query());

    ASSERT_TRUE(signature);
    EXPECT_EQ(signature->return_type, core::DataTypeId{"bool"});
    ASSERT_EQ(signature->parameters.size(), 3U);
    EXPECT_EQ(signature->parameters[0].name, "param_1");
    EXPECT_EQ(signature->parameters[0].type, core::DataTypeId{"type.undefined8"});
    EXPECT_EQ(signature->parameters[1].name, "param_2");
    EXPECT_EQ(signature->parameters[1].type,
              core::DataTypeId{
                  "ClassDataTypes::CSavegameQueuedOperation_LoadMontage::CSavegameQueuedOperation_LoadMontage_vftable*"});
    EXPECT_EQ(signature->parameters[2].name, "param_3");
    EXPECT_EQ(signature->parameters[2].type, core::DataTypeId{"code*"});
}

/// Repairs non-authoritative placeholder prototypes but preserves explicit PDB prototypes.
TEST(RuntimeRpcRecoveredSignatureSource, RecoversParametersMissingFromWeakSignatures) {
    ScopedRpcProject project;
    rpc_service::BackendProjectState project_state;
    project_state.facade = project.facade();
    rpc_service::BackendQueryState query_state;
    rpc_service::BackendListingState listing_state;
    rpc_service::BackendSourceState source_state;
    std::jthread generation_worker;
    std::shared_mutex state_mutex;
    std::atomic_uint32_t queued_task_waiters{};
    std::shared_mutex source_publication_mutex;
    const auto materialization_service =
        std::make_shared<const recode::services::source_materialization::SourceMaterializationService>();
    rpc_service::BackendSourceRpcContext context{
        .project_state = project_state,
        .query_state = query_state,
        .listing_state = listing_state,
        .source_state = source_state,
        .materialization_service = materialization_service,
        .generation_worker = generation_worker,
        .state_mutex = state_mutex,
        .queued_task_waiters = queued_task_waiters,
        .source_publication_mutex = source_publication_mutex,
    };
    rpc_service::BackendSourceRpcService source_rpc{std::move(context)};

    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{"function-lock"},
                                     core::Address{core::AddressSpaceId{"ram"}, 0x140003A44ULL}};
    function.name = "lock";
    constexpr std::string_view native_source{"void_t lock(int4 param_1) { return; }"};

    for (const auto source : {"analysis", "ghidra.gzf"}) {
        core::FunctionSignature placeholder;
        placeholder.return_type = core::DataTypeId{"void_t"};
        placeholder.source = source;
        function.signature = std::move(placeholder);

        const auto signature =
            source_rpc.function_signature_for_source(function, native_source, project.facade()->query());

        ASSERT_TRUE(signature) << source;
        EXPECT_EQ(signature->return_type, core::DataTypeId{"type.void"}) << source;
        ASSERT_EQ(signature->parameters.size(), 1U) << source;
        EXPECT_EQ(signature->parameters.front().name, "param_1") << source;
        EXPECT_EQ(signature->parameters.front().type, core::DataTypeId{"type.int4"}) << source;
    }

    core::FunctionSignature archived_signature;
    archived_signature.return_type = core::DataTypeId{"void_t"};
    archived_signature.source = "ghidra.gzf";
    archived_signature.parameters = {
        {.name = "param_1", .type = core::DataTypeId{"type.int4"}, .ordinal = 0U, .id = "archive.parameter.0"},
        {.name = "param_2", .type = core::DataTypeId{"type.uint8"}, .ordinal = 1U, .id = "archive.parameter.1"},
    };
    function.signature = std::move(archived_signature);
    const auto signature_withUnusedTrailingArgument =
        source_rpc.function_signature_for_source(function, native_source, project.facade()->query());
    ASSERT_TRUE(signature_withUnusedTrailingArgument);
    ASSERT_EQ(signature_withUnusedTrailingArgument->parameters.size(), 2U);
    EXPECT_EQ(signature_withUnusedTrailingArgument->parameters[1].name, "param_2");
    EXPECT_EQ(signature_withUnusedTrailingArgument->parameters[1].type, core::DataTypeId{"type.uint8"});
    EXPECT_EQ(signature_withUnusedTrailingArgument->parameters[1].id, "archive.parameter.1");

    core::FunctionSignature pdb_signature;
    pdb_signature.return_type = core::DataTypeId{"type.void"};
    pdb_signature.source = "pdb";
    function.signature = std::move(pdb_signature);
    const auto preserved_pdb_signature =
        source_rpc.function_signature_for_source(function, native_source, project.facade()->query());
    ASSERT_TRUE(preserved_pdb_signature);
    EXPECT_TRUE(preserved_pdb_signature->parameters.empty());
}

/// Keeps a concrete archived receiver type when native C recovery has erased the derived receiver to its base.
TEST(RuntimeRpcRecoveredSignatureSource, PreservesConcreteArchivedParameterTypesDuringRecovery) {
    ScopedRpcProject project;
    const auto add_type = [&](core::DataTypeDescriptor type) {
        return project.facade()->upsert_data_type(std::move(type));
    };
    ASSERT_TRUE(add_type(core::DataTypeDescriptor{.id = "type.asset",
                                                  .name = "Asset_",
                                                  .namespace_name = "engine",
                                                  .kind = core::DataTypeKind::structure,
                                                  .size = 16U,
                                                  .alignment = 8U}));
    ASSERT_TRUE(add_type(core::DataTypeDescriptor{.id = "type.script_asset",
                                                  .name = "ScriptAsset_",
                                                  .namespace_name = "engine",
                                                  .kind = core::DataTypeKind::structure,
                                                  .size = 24U,
                                                  .alignment = 8U}));
    ASSERT_TRUE(add_type(core::DataTypeDescriptor{.id = "type.asset_ptr",
                                                  .name = "Asset_*",
                                                  .namespace_name = "engine",
                                                  .kind = core::DataTypeKind::pointer,
                                                  .size = 8U,
                                                  .element_type = "type.asset"}));
    ASSERT_TRUE(add_type(core::DataTypeDescriptor{.id = "type.script_asset_ptr",
                                                  .name = "ScriptAsset_*",
                                                  .namespace_name = "engine",
                                                  .kind = core::DataTypeKind::pointer,
                                                  .size = 8U,
                                                  .element_type = "type.script_asset"}));

    rpc_service::BackendProjectState project_state;
    project_state.facade = project.facade();
    rpc_service::BackendQueryState query_state;
    rpc_service::BackendListingState listing_state;
    rpc_service::BackendSourceState source_state;
    std::jthread generation_worker;
    std::shared_mutex state_mutex;
    std::atomic_uint32_t queued_task_waiters{};
    std::shared_mutex source_publication_mutex;
    const auto materialization_service =
        std::make_shared<const recode::services::source_materialization::SourceMaterializationService>();
    rpc_service::BackendSourceRpcContext context{
        .project_state = project_state,
        .query_state = query_state,
        .listing_state = listing_state,
        .source_state = source_state,
        .materialization_service = materialization_service,
        .generation_worker = generation_worker,
        .state_mutex = state_mutex,
        .queued_task_waiters = queued_task_waiters,
        .source_publication_mutex = source_publication_mutex,
    };
    rpc_service::BackendSourceRpcService source_rpc{std::move(context)};

    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{"script-asset-destructor"},
                                     core::Address{core::AddressSpaceId{"ram"}, 0x140002030ULL}};
    function.name = "_ScriptAsset";
    function.namespace_name = "engine::ScriptAsset";
    core::FunctionSignature archived_signature;
    archived_signature.return_type = core::DataTypeId{"type.void"};
    archived_signature.source = "ghidra.gzf";
    archived_signature.this_call = true;
    archived_signature.parameters = {
        core::FunctionParameter{.name = "this", .type = core::DataTypeId{"type.script_asset_ptr"}, .ordinal = 0U},
    };
    function.signature = std::move(archived_signature);
    constexpr std::string_view native_source{
        "void_t __thiscall engine::ScriptAsset::_ScriptAsset(engine::Asset_* this_) { return; }"};

    const auto recovered = source_rpc.function_signature_for_source(function, native_source, project.facade()->query());

    ASSERT_TRUE(recovered);
    ASSERT_EQ(recovered->parameters.size(), 1U);
    EXPECT_EQ(recovered->parameters.front().type, core::DataTypeId{"type.script_asset_ptr"});

    // GZF can carry a named intrinsic as `unknown` while still preserving its usable C++ source type.
    // Native decompiler C may lower that ABI type to an equal-width integer, which must not erase the archive type.
    ASSERT_TRUE(add_type(core::DataTypeDescriptor{.id = "ghidra.type.wchar",
                                                  .name = "wchar_t_",
                                                  .kind = core::DataTypeKind::unknown,
                                                  .size = 2U,
                                                  .source_archive = "ghidra.gzf"}));
    function.name = "put_character";
    core::FunctionSignature archived_character_signature;
    archived_character_signature.return_type = core::DataTypeId{"type.uint2"};
    archived_character_signature.source = "ghidra.gzf";
    archived_character_signature.parameters = {
        core::FunctionParameter{.name = "param_1", .type = core::DataTypeId{"ghidra.type.wchar"}, .ordinal = 0U},
    };
    function.signature = std::move(archived_character_signature);
    constexpr std::string_view lowered_native_source{
        "uint2 __cdecl put_character(uint2 param_1) { return param_1; }"};

    const auto recovered_character = source_rpc.function_signature_for_source(
        function, lowered_native_source, project.facade()->query());

    ASSERT_TRUE(recovered_character);
    ASSERT_EQ(recovered_character->parameters.size(), 1U);
    EXPECT_EQ(recovered_character->parameters.front().type, core::DataTypeId{"ghidra.type.wchar"});
}

/// Aligns native source parameters after ABI-only hidden-return and implicit receiver parameters.
TEST(RuntimeRpcRecoveredSignatureSource, PreservesArchivedTypesAfterHiddenReturnAndThisParameters) {
    ScopedRpcProject project;
    const auto add_type = [&](std::string id, std::string name, core::DataTypeKind kind,
                              std::string element_type = {}) {
        core::DataTypeDescriptor type;
        type.id = std::move(id);
        type.name = std::move(name);
        type.kind = kind;
        type.size = kind == core::DataTypeKind::pointer ? 8U : 16U;
        type.alignment = 8U;
        type.element_type = std::move(element_type);
        return project.facade()->upsert_data_type(std::move(type));
    };
    ASSERT_TRUE(add_type("type.result", "Result_", core::DataTypeKind::structure));
    ASSERT_TRUE(add_type("type.result_ptr", "Result_*", core::DataTypeKind::pointer, "type.result"));
    ASSERT_TRUE(add_type("type.owner", "Owner_", core::DataTypeKind::structure));
    ASSERT_TRUE(add_type("type.owner_ptr", "Owner_*", core::DataTypeKind::pointer, "type.owner"));
    ASSERT_TRUE(add_type("type.input", "Input_", core::DataTypeKind::structure));
    ASSERT_TRUE(add_type("type.input_ptr", "Input_*", core::DataTypeKind::pointer, "type.input"));

    rpc_service::BackendProjectState project_state;
    project_state.facade = project.facade();
    rpc_service::BackendQueryState query_state;
    rpc_service::BackendListingState listing_state;
    rpc_service::BackendSourceState source_state;
    std::jthread generation_worker;
    std::shared_mutex state_mutex;
    std::atomic_uint32_t queued_task_waiters{};
    std::shared_mutex source_publication_mutex;
    const auto materialization_service =
        std::make_shared<const recode::services::source_materialization::SourceMaterializationService>();
    rpc_service::BackendSourceRpcContext context{
        .project_state = project_state,
        .query_state = query_state,
        .listing_state = listing_state,
        .source_state = source_state,
        .materialization_service = materialization_service,
        .generation_worker = generation_worker,
        .state_mutex = state_mutex,
        .queued_task_waiters = queued_task_waiters,
        .source_publication_mutex = source_publication_mutex,
    };
    rpc_service::BackendSourceRpcService source_rpc{std::move(context)};

    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{"function-hidden-this-return"},
                                     core::Address{core::AddressSpaceId{"ram"}, 0x140001234ULL}};
    function.name = "build";
    function.namespace_name = "Owner";
    core::FunctionSignature archived_signature;
    archived_signature.return_type = core::DataTypeId{"type.result"};
    archived_signature.source = "ghidra.gzf";
    archived_signature.calling_convention.name = "__thiscall";
    archived_signature.this_call = true;
    archived_signature.parameters = {
        core::FunctionParameter{.name = "param_1",
                                .type = core::DataTypeId{"type.input_ptr"},
                                .ordinal = 0U,
                                .id = "archived.parameter.0"},
    };
    function.signature = std::move(archived_signature);
    constexpr std::string_view native_source{
        "Result_* __thiscall Owner::build(Result_* rethidden, Owner_* this_, Input_* param_1) "
        "{ return rethidden; }"};

    const auto recovered = source_rpc.function_signature_for_source(
        function, native_source, project.facade()->query(), nullptr, false, true);

    ASSERT_TRUE(recovered);
    ASSERT_EQ(recovered->parameters.size(), 3U);
    EXPECT_EQ(recovered->parameters[0].name, "rethidden");
    EXPECT_EQ(recovered->parameters[0].type, core::DataTypeId{"Result_*"});
    EXPECT_EQ(recovered->parameters[1].name, "this_");
    EXPECT_EQ(recovered->parameters[1].type, core::DataTypeId{"Owner_*"});
    EXPECT_EQ(recovered->parameters[2].name, "param_1");
    EXPECT_EQ(recovered->parameters[2].type, core::DataTypeId{"type.input_ptr"});
    EXPECT_EQ(recovered->parameters[2].id, "archived.parameter.0");
}

/// Recovers a class receiver when generated source omits its unique archive namespace, while rejecting ambiguity.
TEST(RuntimeRpcRecoveredSignatureSource, ResolvesUniqueUnqualifiedClassReceiverType) {
    ScopedRpcProject project;
    const auto add_structure = [&](std::string id, std::string name, std::string name_space) {
        core::DataTypeDescriptor type;
        type.id = std::move(id);
        type.name = std::move(name);
        type.namespace_name = std::move(name_space);
        type.kind = core::DataTypeKind::structure;
        type.size = 8U;
        type.alignment = 8U;
        return project.facade()->upsert_data_type(std::move(type));
    };
    ASSERT_TRUE(add_structure("type.test.class_data_types.receiver", "CNetShopTransactionBase",
                              "ClassDataTypes::CNetShopTransactionBase"));
    ASSERT_TRUE(add_structure("type.test.namespace_a.shared_receiver", "SharedReceiver", "NamespaceA"));
    ASSERT_TRUE(add_structure("type.test.namespace_b.shared_receiver", "SharedReceiver", "NamespaceB"));

    rpc_service::BackendProjectState project_state;
    project_state.facade = project.facade();
    rpc_service::BackendQueryState query_state;
    rpc_service::BackendListingState listing_state;
    rpc_service::BackendSourceState source_state;
    std::jthread generation_worker;
    std::shared_mutex state_mutex;
    std::atomic_uint32_t queued_task_waiters{};
    std::shared_mutex source_publication_mutex;
    const auto materialization_service =
        std::make_shared<const recode::services::source_materialization::SourceMaterializationService>();
    rpc_service::BackendSourceRpcContext context{
        .project_state = project_state,
        .query_state = query_state,
        .listing_state = listing_state,
        .source_state = source_state,
        .materialization_service = materialization_service,
        .generation_worker = generation_worker,
        .state_mutex = state_mutex,
        .queued_task_waiters = queued_task_waiters,
        .source_publication_mutex = source_publication_mutex,
    };
    rpc_service::BackendSourceRpcService source_rpc{std::move(context)};

    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{"function-141798067"},
                                     core::Address{core::AddressSpaceId{"ram"}, 0x141798067ULL}};
    function.name = "FUN_141798067";
    constexpr std::string_view receiver_source{
        "void __thiscall FUN_141798067(CNetShopTransactionBase * this) { return; }"};
    const auto signature =
        source_rpc.function_signature_for_source(function, receiver_source, project.facade()->query());

    ASSERT_TRUE(signature);
    ASSERT_EQ(signature->parameters.size(), 1U);
    EXPECT_EQ(signature->parameters.front().name, "this");
    EXPECT_EQ(signature->parameters.front().type, core::DataTypeId{"CNetShopTransactionBase*"});
    // Function artifact builds supply partial metadata without an index of every source spelling.
    const source::SourceProjectMetadata partial_metadata;
    const auto artifact_signature = source_rpc.function_signature_for_source(
        function, receiver_source, project.facade()->query(), &partial_metadata);
    ASSERT_TRUE(artifact_signature);
    ASSERT_EQ(artifact_signature->parameters.size(), 1U);
    EXPECT_EQ(artifact_signature->parameters.front().type, signature->parameters.front().type);
    const auto ambiguous = project.facade()->query()->data_type_by_unqualified_name("SharedReceiver");
    ASSERT_TRUE(ambiguous);
    EXPECT_FALSE(ambiguous->has_value());
    constexpr std::string_view ambiguous_source{
        "void FUN_2000(SharedReceiver * this) { return; }"};
    function.name = "FUN_2000";
    const auto ambiguous_signature =
        source_rpc.function_signature_for_source(function, ambiguous_source, project.facade()->query(),
                                                 &partial_metadata);
    EXPECT_FALSE(ambiguous_signature);
}

namespace {
/// Builds one generated-function artifact with production declaration rendering and isolated empty project state.
/// @param function Canonical function snapshot whose name and optional signature should appear in the artifact.
/// @param decompilation Native C source that may still contain an address-derived fallback name.
/// @param data_types Optional project types needed to resolve member accesses while building source-map entries.
/// @param durable_envelope Optional persisted native artifact used to verify cold-session reconstruction.
/// @param read_readonly_global_bytes Optional fixture mirror of the verified read-only image bytes callback.
/// @return Generated source after the production text builder reconciles its declaration.
[[nodiscard]] source::GeneratedFunctionArtifact build_named_function_artifact(
    const core::FunctionSnapshot& function, const core::Decompilation& decompilation,
    std::span<const core::DataTypeDescriptor> data_types = {}, const JsonValue* durable_envelope = nullptr,
    std::function<const core::DataObject*(std::string_view, std::uint64_t)> find_data_object = {},
    std::function<const core::Symbol*(std::string_view, std::uint64_t)> find_named_global_symbol = {},
    std::span<const core::FunctionSnapshot> callees = {},
    std::function<std::optional<std::string>(const core::GeneratedGlobalSymbol&)> global_file_path = {},
    std::map<std::string, std::string> local_symbol_names = {},
    source::GeneratedFunctionArtifactBuildMode mode = source::GeneratedFunctionArtifactBuildMode::complete,
    std::function<std::string(std::string_view)> source_namespace_name = {},
    std::shared_ptr<const core::NamespacePathMappingIndex> namespace_path_mappings = {},
    std::map<std::string, std::string> type_names = {},
    std::map<std::string, std::string> type_source_paths = {},
    std::span<const core::Symbol> symbols = {},
    std::function<const core::Symbol*(std::string_view, std::uint64_t)> find_typed_global_symbol = {},
    std::span<const core::DataObject> data_objects = {},
    std::function<std::optional<core::Bytes>(std::uint64_t, std::uint32_t)> read_readonly_global_bytes = {},
    bool typed_call_boundaries = false) {
    const std::map<std::string, std::pair<std::string, std::string>> variable_renames;
    const std::map<std::string, std::pair<std::string, std::string>> global_renames;
    const std::map<std::string, std::pair<std::string, std::string>> function_renames;
    const std::map<std::string, std::string> global_type_overrides;
    // Empty local overlays keep this helper focused on function declaration rendering while satisfying borrowed refs.
    const std::map<std::string, std::string> local_type_overrides;
    const std::map<std::string, core::VariableDescription> local_variable_type_bindings;
    std::map<std::string, std::string> global_symbol_names;
    std::map<std::string, std::string> parameter_symbol_names;
    // Stable test descriptors preserve the production builder's borrowed lookup lifetime without a project database.
    auto synthetic_types = std::make_shared<std::unordered_map<std::string, core::DataTypeDescriptor>>();
    const auto find_type = [synthetic_types, data_types](std::string_view type_id)
        -> const core::DataTypeDescriptor* {
        const auto project_type = std::ranges::find(data_types, type_id, &core::DataTypeDescriptor::id);
        if (project_type != data_types.end())
            return std::addressof(*project_type);
        const auto key = std::string{type_id};
        auto [entry, inserted] = synthetic_types->try_emplace(key);
        if (inserted) {
            entry->second.id = key;
            entry->second.name = key;
        }
        return std::addressof(entry->second);
    };
    // The generated declaration only needs a predictable type token for these scalar test descriptors.
    const auto source_type_declaration = [data_types](std::string_view type_id, std::string declarator) {
        const auto descriptor = std::ranges::find(data_types, type_id, &core::DataTypeDescriptor::id);
        std::string result = descriptor != data_types.end() && !descriptor->name.empty()
                                 ? descriptor->name
                                 : std::string{type_id};
        if (!declarator.empty())
            result += " " + declarator;
        return result;
    };
    const source::GeneratedSourceTextContext text_context{
        .source_namespace_name = source_namespace_name,
        .find_type = find_type,
        .source_type_declaration = source_type_declaration,
    };
    const recode::services::source_materialization::SourceMaterializationService materialization_service;
    // Empty project overlays and relationships isolate the declaration while satisfying the production builder.
    const source::GeneratedFunctionArtifactBuildContext build_context{
        .materialization_service = std::addressof(materialization_service),
        .data_types = data_types,
        .target_pointer_size = typed_call_boundaries ? 8U : 0U,
        .namespace_path_mappings = std::move(namespace_path_mappings),
        .data_objects = data_objects,
        .symbols = symbols,
        .find_typed_global_symbol = std::move(find_typed_global_symbol),
        .find_data_object = std::move(find_data_object),
        .read_readonly_global_bytes = std::move(read_readonly_global_bytes),
        .find_named_global_symbol = std::move(find_named_global_symbol),
        .variable_renames = variable_renames,
        .global_renames = global_renames,
        .function_renames = function_renames,
        .global_type_overrides = global_type_overrides,
        .local_type_overrides = local_type_overrides,
        .local_variable_type_bindings = local_variable_type_bindings,
        .global_symbol_names = global_symbol_names,
        .parameter_symbol_names = parameter_symbol_names,
        .local_symbol_names = local_symbol_names,
        // Preserve the canonical snapshot signature so both native and signature-backed paths use production logic.
        .signature_for_source = [&function](const core::FunctionSnapshot&,
                                            std::string_view, bool)
            -> std::optional<core::SourceMaterializationFunctionSignatureRecovery> {
            if (!function.signature)
                return std::nullopt;
            return core::SourceMaterializationFunctionSignatureRecovery{
                .signature = *function.signature,
                .declaration_name = function.name,
            };
        },
        // Route every artifact through the real declaration renderer under test.
        .render_function_declaration =
            [&text_context](const core::FunctionSnapshot& target, std::string_view generated_source,
                            const std::optional<core::FunctionSignature>& signature, bool has_hidden_return_parameter) {
                return source::GeneratedSourceTextBuilder::render_function_declaration(target, generated_source,
                                                                                       signature, text_context,
                                                                                       has_hidden_return_parameter);
            },
        .type_name = [type_names = std::move(type_names)](std::string_view type_id) {
            const auto found = type_names.find(std::string{type_id});
            return found == type_names.end() ? std::string{type_id} : found->second;
        },
        .source_parameter_type = typed_call_boundaries
            ? std::function<std::string(std::string_view)>{[&source_type_declaration](std::string_view id) {
                return source_type_declaration(id, {});
            }}
            : std::function<std::string(std::string_view)>{},
        .type_source_path = [type_source_paths = std::move(type_source_paths)](
                                std::string_view type_id) -> std::optional<std::string> {
            const auto found = type_source_paths.find(std::string{type_id});
            return found == type_source_paths.end() ? std::nullopt : std::optional<std::string>{found->second};
        },
        .source_namespace_name = std::move(source_namespace_name),
        .global_file_path = std::move(global_file_path),
        .register_name = typed_call_boundaries
            ? std::function<std::string(std::string_view, std::uint64_t, std::uint32_t)>{
                [](std::string_view space, std::uint64_t offset, std::uint32_t width) {
                    return space == "register" && offset == 0U && width == 8U ? std::string{"RAX"} : std::string{};
                }}
            : std::function<std::string(std::string_view, std::uint64_t, std::uint32_t)>{},
        // Direct callee snapshots let focused cases exercise namespace qualification without a project database.
        .called_functions = [callees](const core::FunctionSnapshot&) {
            return std::vector<core::FunctionSnapshot>{callees.begin(), callees.end()};
        },
        // Stable placeholder paths meet the artifact contract without introducing unrelated generated-file state.
        .function_source_relative_path =
            [](const core::FunctionSnapshot& target, std::string_view extension) {
                return std::filesystem::path{"functions"} / target.key.entity.value() /
                       (target.key.entity.value() + std::string{extension});
            },
        .function_source_name = [](const core::FunctionSnapshot& target) { return target.name; },
        .append_declaration_entries = [](JsonValue::Array&, const core::FunctionSnapshot&,
                                         const std::optional<core::FunctionSignature>&, std::string_view,
                                         std::size_t) {},
    };
    return durable_envelope != nullptr
               ? source::GeneratedFunctionArtifactBuilder::build_from_durable(function, *durable_envelope,
                                                                                build_context, mode)
               : source::GeneratedFunctionArtifactBuilder::build(function, decompilation, build_context, mode);
}

/// Rewrites stale qualified type names while rebuilding source presentation from a durable native artifact.
TEST(RuntimeRpcGeneratedFunctionArtifact, RewritesDurableTypeNamespacesThroughCurrentNamespaceMap) {
    const core::AddressSpaceId ram{"ram"};
    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{"durable-renamed-type-namespace"},
                                     core::Address{ram, 0x140001100U}};
    function.name = "update_ped";
    // Namespace ownership is already current in the selected function snapshot; the durable native body is stale.
    function.namespace_name = "eng";

    core::Decompilation decompilation;
    decompilation.function = function.key;
    decompilation.c_source =
        "void FUN_140001100(void) {\n"
        "    engine::Entity::update((engine::Ped*)this_);\n"
        "    const char* label = \"engine::Entity\";\n"
        "    return;\n"
        "}\n";
    const auto durable_envelope = object({
        {"readRevision", std::int64_t{11828}},
        {"rpcBuildInput", JsonValue::parse(decompilation_index::DecompilationSnapshotBuilder::rpc_build_input(
                              decompilation))},
    });
    auto namespace_paths = std::make_shared<core::NamespacePathMappingIndex>();
    namespace_paths->current_by_original.emplace("engine", "eng");

    const auto artifact = build_named_function_artifact(
        function, {}, {}, &durable_envelope, {}, {}, {}, {}, {},
        source::GeneratedFunctionArtifactBuildMode::source_text,
        [](std::string_view name_space) {
            return name_space == "engine" ? std::string{"eng"} : std::string{name_space};
        },
        namespace_paths);

    EXPECT_NE(artifact.source.find("namespace eng {"), std::string::npos) << artifact.source;
    EXPECT_NE(artifact.source.find("eng::Entity::update((eng::Ped*)this_);"), std::string::npos)
        << artifact.source;
    EXPECT_NE(artifact.source.find("\"engine::Entity\""), std::string::npos) << artifact.source;
    EXPECT_EQ(artifact.source.find("engine::Entity::update"), std::string::npos) << artifact.source;
    EXPECT_EQ(artifact.source.find("engine::Ped"), std::string::npos) << artifact.source;
}

/// Ensures a recovered project name replaces the native address label in generated function source.
TEST(RuntimeRpcGeneratedFunctionArtifact, UsesCanonicalNameInPlaceOfNativeAddressLabel) {
    const core::AddressSpaceId ram{"ram"};
    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{"errno-map-os-error"}, core::Address{ram, 0x140002AB4U}};
    function.name = "__acrt_errno_map_os_error_ptd";
    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{"void_t"};
    signature.calling_convention.name = "__cdecl";
    signature.parameters.push_back(core::FunctionParameter{.name = "param_1", .type = core::DataTypeId{"uint8"}});
    function.signature = signature;

    core::Decompilation decompilation;
    decompilation.function = function.key;
    decompilation.c_source = "void_t __cdecl FUN_140002AB4(uint8 param_1)\n{\n  return;\n}\n";

    const auto artifact = build_named_function_artifact(function, decompilation);

    EXPECT_NE(artifact.source.find("void_t __cdecl __acrt_errno_map_os_error_ptd(uint8 param_1)"), std::string::npos)
        << artifact.source;
    EXPECT_EQ(artifact.source.find("FUN_140002AB4"), std::string::npos) << artifact.source;
}

TEST(RuntimeRpcGeneratedFunctionArtifact, RepairsDirectCallWithRecoveredDeclaratorTypeIds) {
    const core::AddressSpaceId ram{"ram"};
    core::FunctionSnapshot caller;
    caller.key = {core::EntityId{"FUN_140001000"}, core::Address{ram, 0x140001000U}};
    caller.name = "caller";
    core::FunctionSnapshot callee;
    callee.key = {core::EntityId{"FUN_140001100"}, core::Address{ram, 0x140001100U}};
    callee.name = "consume";
    callee.namespace_name = "api";
    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{"void_t**"};
    signature.parameters = {
        core::FunctionParameter{.name = "address", .type = core::DataTypeId{"int8"}, .ordinal = 0U},
        core::FunctionParameter{.name = "pointer", .type = core::DataTypeId{"void_t**"}, .ordinal = 1U},
    };
    callee.signature = signature;
    core::Decompilation decompilation;
    decompilation.function = caller.key;
    decompilation.c_source = "void caller() {\n"
        "  undefined8 storage[4];\n"
        "  undefined1** result;\n"
        "  result = consume(storage, (undefined1**)0x1234);\n"
        "}";
    const std::array callees{callee};
    const std::array types{core::DataTypeDescriptor{.id = "type.int8", .name = "int8",
        .kind = core::DataTypeKind::signed_integer, .size = 8U}};
    const auto artifact = build_named_function_artifact(
        caller, decompilation, types, nullptr, {}, {}, callees, {}, {},
        source::GeneratedFunctionArtifactBuildMode::source_text, {}, {}, {}, {}, {}, {}, {}, {}, true);
    EXPECT_NE(artifact.source.find("reinterpret_cast<::std::uintptr_t>(storage)"), std::string::npos)
        << artifact.source;
    EXPECT_NE(artifact.source.find("reinterpret_cast<void_t**>((undefined1**)0x1234)"), std::string::npos)
        << artifact.source;
    EXPECT_NE(artifact.source.find("reinterpret_cast<decltype(result)>(api::consume("), std::string::npos)
        << artifact.source;
}

/// Uses a compact-through-void static_cast only when direct thiscall receiver structures differ.
TEST(RuntimeRpcGeneratedFunctionArtifact, CastsMismatchedDirectObjectReceiverDuringMaterialization) {
    const core::AddressSpaceId ram{"ram"};
    core::FunctionSnapshot caller;
    caller.key = core::FunctionKey{core::EntityId{"function.script_asset_destructor"},
                                   core::Address{ram, 0x140002030U}};
    caller.name = "_ScriptAsset";
    caller.namespace_name = "engine::ScriptAsset";
    core::FunctionSignature caller_signature;
    caller_signature.return_type = core::DataTypeId{"type.void"};
    caller_signature.calling_convention.name = "__thiscall";
    caller_signature.this_call = true;
    caller_signature.parameters = {
        core::FunctionParameter{.name = "this", .type = core::DataTypeId{"type.script_asset_ptr"}, .ordinal = 0U},
    };
    caller.signature = std::move(caller_signature);

    core::FunctionSnapshot callee;
    callee.key = core::FunctionKey{core::EntityId{"function.asset_destructor"},
                                   core::Address{ram, 0x140001FD0U}};
    callee.name = "_Asset";
    callee.namespace_name = "engine::Asset";
    core::FunctionSignature callee_signature;
    callee_signature.return_type = core::DataTypeId{"type.void"};
    callee_signature.calling_convention.name = "__thiscall";
    callee_signature.this_call = true;
    callee_signature.parameters = {
        core::FunctionParameter{.name = "this", .type = core::DataTypeId{"type.asset_ptr"}, .ordinal = 0U},
    };
    callee.signature = std::move(callee_signature);

    std::vector<core::DataTypeDescriptor> data_types{
        core::DataTypeDescriptor{.id = "type.asset",
                                 .name = "Asset_",
                                 .namespace_name = "engine",
                                 .kind = core::DataTypeKind::structure,
                                 .size = 16U,
                                 .alignment = 8U},
        core::DataTypeDescriptor{.id = "type.script_asset",
                                 .name = "ScriptAsset_",
                                 .namespace_name = "engine",
                                 .kind = core::DataTypeKind::structure,
                                 .size = 24U,
                                 .alignment = 8U},
        core::DataTypeDescriptor{.id = "type.asset_ptr",
                                 .name = "Asset_*",
                                 .namespace_name = "engine",
                                 .kind = core::DataTypeKind::pointer,
                                 .element_type = "type.asset"},
        core::DataTypeDescriptor{.id = "type.script_asset_ptr",
                                 .name = "ScriptAsset_*",
                                 .namespace_name = "engine",
                                 .kind = core::DataTypeKind::pointer,
                                 .element_type = "type.script_asset"},
    };
    core::Decompilation decompilation;
    decompilation.function = caller.key;
    decompilation.c_source =
        "void_t __thiscall engine::ScriptAsset::_ScriptAsset(engine::ScriptAsset_* this_) {\n"
        "  engine::Asset::_Asset(this_);\n"
        "  return;\n"
        "}\n";
    const std::array callees{callee};

    const auto artifact = build_named_function_artifact(
        caller, decompilation, data_types, nullptr, {}, {}, callees, {}, {},
        source::GeneratedFunctionArtifactBuildMode::source_text, {}, {},
        {{"type.asset_ptr", "engine::Asset_*"}, {"type.script_asset_ptr", "engine::ScriptAsset_*"}});

    EXPECT_NE(artifact.source.find(
                  "engine::Asset::_Asset(static_cast<engine::Asset_*>(static_cast<void*>(this_)))"),
              std::string::npos)
        << artifact.source;
}

/// Resolves imported character pointer typedefs by their base type and leaves unrelated pointer arguments unchanged.
TEST(RuntimeRpcGeneratedFunctionArtifact, AdaptsStringLiteralOnlyWhenPointerConversionIsRequired) {
    const core::AddressSpaceId ram{"ram"};
    core::FunctionSnapshot caller;
    caller.key = core::FunctionKey{core::EntityId{"string-argument-caller"}, core::Address{ram, 0x140003000U}};
    caller.name = "string_argument_caller";

    core::FunctionSnapshot imported;
    imported.key = core::FunctionKey{core::EntityId{"import-output-debug-string"},
                                     core::Address{core::AddressSpaceId{"ram"}, 0x14000C010U}};
    imported.name = "OutputDebugStringA";
    core::FunctionSignature imported_signature;
    imported_signature.return_type = core::DataTypeId{"type.void"};
    imported_signature.parameters = {
        core::FunctionParameter{.name = "message", .type = core::DataTypeId{"type.lpcstr"}, .ordinal = 0U},
    };
    imported.signature = std::move(imported_signature);

    core::FunctionSnapshot object_api;
    object_api.key = core::FunctionKey{core::EntityId{"object-api"}, core::Address{ram, 0x14000C020U}};
    object_api.name = "takes_object";
    core::FunctionSignature object_signature;
    object_signature.return_type = core::DataTypeId{"type.void"};
    object_signature.parameters = {
        core::FunctionParameter{.name = "object", .type = core::DataTypeId{"type.object.pointer"}, .ordinal = 0U},
    };
    object_api.signature = std::move(object_signature);

    std::vector<core::DataTypeDescriptor> types{
        core::DataTypeDescriptor{.id = "type.void", .name = "void_t", .kind = core::DataTypeKind::void_type},
        core::DataTypeDescriptor{.id = "type.int1", .name = "int1", .kind = core::DataTypeKind::signed_integer,
                                 .size = 1U},
        core::DataTypeDescriptor{.id = "type.char", .name = "CHAR", .kind = core::DataTypeKind::typedef_type,
                                 .size = 1U, .element_type = "type.int1"},
        core::DataTypeDescriptor{.id = "type.char.pointer", .name = "CHAR*", .kind = core::DataTypeKind::pointer,
                                 .size = 8U, .element_type = "type.char"},
        core::DataTypeDescriptor{.id = "type.lpcstr", .name = "LPCSTR", .kind = core::DataTypeKind::typedef_type,
                                 .size = 8U, .element_type = "type.char.pointer"},
        core::DataTypeDescriptor{.id = "type.object", .name = "Object", .kind = core::DataTypeKind::structure,
                                 .size = 8U, .alignment = 8U},
        core::DataTypeDescriptor{.id = "type.object.pointer", .name = "Object*", .kind = core::DataTypeKind::pointer,
                                 .size = 8U, .element_type = "type.object"},
    };
    core::Decompilation decompilation;
    decompilation.function = caller.key;
    decompilation.c_source =
        "void FUN_140003000(void) { Object* object; OutputDebugStringA(\"message\"); takes_object(object); }";
    const std::array callees{imported, object_api};
    const auto artifact = build_named_function_artifact(
        caller, decompilation, types, nullptr, {}, {}, callees, {}, {},
        source::GeneratedFunctionArtifactBuildMode::source_text, {}, {},
        {{"type.int1", "int1"}, {"type.object", "Object"}, {"type.object.pointer", "Object*"}});

    EXPECT_NE(artifact.source.find(
                  "OutputDebugStringA(reinterpret_cast<int1*>(const_cast<char*>(\"message\")))"),
              std::string::npos)
        << artifact.source;
    EXPECT_NE(artifact.source.find("takes_object(object)"), std::string::npos) << artifact.source;
    EXPECT_EQ(artifact.source.find("reinterpret_cast<Object*>(const_cast<char*>(object))"), std::string::npos)
        << artifact.source;
}

/// Includes a recovered temporary's owning type header even when the function declaration has its own header.
TEST(RuntimeRpcGeneratedFunctionArtifact, IncludesHeaderForRecoveredTemporaryType) {
    const core::AddressSpaceId ram{"ram"};
    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{"recovered-temp-header"}, core::Address{ram, 0x140001375U}};
    function.name = "uses_recovered_temporary";

    core::Decompilation decompilation;
    decompilation.function = function.key;
    decompilation.c_source = "void FUN_140001375(void) { return; }";
    decompilation.recovered_variables.push_back(core::VariableDescription{
        .id = core::EntityId{"recovered-temp-header.local.temporary"},
        .name = "temporary",
        .type = core::DataTypeId{"type.generated_temporary"},
    });

    const auto artifact = build_named_function_artifact(
        function, decompilation, {}, nullptr, {}, {}, {}, {}, {},
        source::GeneratedFunctionArtifactBuildMode::source_text, {}, {}, {},
        {{"type.generated_temporary", "types/ghidra/generated_temporary.h"}});

    EXPECT_NE(artifact.source.find("#include \"types/ghidra/generated_temporary.h\""), std::string::npos)
        << artifact.source;
}

/// Finds aggregate-cast candidates from the function's reachable types and fixes Ghidra's C-only zero cast.
TEST(RuntimeRpcGeneratedFunctionArtifact, ValueInitializesZeroCastsToReferencedAggregateTypes) {
    const core::AddressSpaceId ram{"ram"};
    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{"aggregate-zero-cast"}, core::Address{ram, 0x140001380U}};
    function.name = "clear_stream_data";
    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{"type.void"};
    signature.parameters = {
        core::FunctionParameter{.name = "param_1", .type = core::DataTypeId{"type.stream_data.pointer"}},
    };
    function.signature = signature;

    core::DataTypeDescriptor aggregate{
        .id = "type.stream_data_union",
        .name = "__crt_stdio_stream_data_u_0",
        .namespace_name = "__crt_stdio_stream_data",
        .kind = core::DataTypeKind::structure,
        .size = 8U,
        .alignment = 8U,
        .fields = {
            core::DataTypeField{.id = "field.stream_data_union.bytes", .name = "_public_file",
                                .type_id = "type.bytes", .offset = 0U, .length = 8U, .ordinal = 0U},
            core::DataTypeField{.id = "field.stream_data_union.pointer", .name = "_ptr",
                                .type_id = "type.char.pointer", .offset = 0U, .length = 8U, .ordinal = 1U},
        },
    };
    core::DataTypeDescriptor wrapper{
        .id = "type.stream_data",
        .name = "stream_data",
        .kind = core::DataTypeKind::structure,
        .size = 8U,
        .alignment = 8U,
        .fields = {core::DataTypeField{.id = "field.stream_data.union", .name = "field_0",
                                       .type_id = aggregate.id, .offset = 0U, .length = 8U}},
    };
    core::DataTypeDescriptor pointer{
        .id = "type.stream_data.pointer",
        .name = "stream_data_ptr",
        .kind = core::DataTypeKind::pointer,
        .size = 8U,
        .element_type = wrapper.id,
    };
    const std::array data_types{aggregate, wrapper, pointer};

    core::Decompilation decompilation;
    decompilation.function = function.key;
    decompilation.c_source =
        "void FUN_140001380(stream_data* param_1) { "
        "param_1->field_0 = (__crt_stdio_stream_data::__crt_stdio_stream_data_u_0)0x0; }";

    const auto artifact = build_named_function_artifact(
        function, decompilation, data_types, nullptr, {}, {}, {}, {}, {},
        source::GeneratedFunctionArtifactBuildMode::source_text, {}, {},
        {{aggregate.id, "__crt_stdio_stream_data::__crt_stdio_stream_data_u_0"}});

    EXPECT_NE(artifact.source.find(
                  "param_1->field_0 = __crt_stdio_stream_data::__crt_stdio_stream_data_u_0{};"),
              std::string::npos)
        << artifact.source;
}

/// Ensures punctuation-heavy function names use readable identifiers inside their actual namespace.
TEST(RuntimeRpcGeneratedFunctionArtifact, SanitizesFunctionNamesWithoutSyntheticNamespaceWrappers) {
    const core::AddressSpaceId ram{"ram"};
    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{"punctuation-heavy-function"}, core::Address{ram, 0x140001000U}};
    function.name = "$fun";
    function.namespace_name = "class";

    core::Decompilation decompilation;
    decompilation.function = function.key;
    decompilation.c_source = "void FUN_140001000(void) { return; }\n";

    const auto artifact = build_named_function_artifact(function, decompilation);
    EXPECT_NE(artifact.source.find("namespace class_ {"), std::string::npos) << artifact.source;
    EXPECT_NE(artifact.source.find("void fun(void)"), std::string::npos) << artifact.source;
    EXPECT_EQ(artifact.source.find("namespace recode_function_namespace_"), std::string::npos) << artifact.source;
    EXPECT_EQ(artifact.source.find("recode_encoded_"), std::string::npos) << artifact.source;
    EXPECT_EQ(artifact.source.find("void $fun("), std::string::npos) << artifact.source;
}

/// Replaces archive-era function namespace wrappers with the resolved namespace while preserving the body.
TEST(RuntimeRpcGeneratedFunctionArtifact, NormalizesArchivedNamespaceWrappersAgainstResolvedFunctionNamespace) {
    const core::AddressSpaceId ram{"ram"};
    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{"archived-namespace-function"},
                                     core::Address{ram, 0x140001080U}};
    function.name = "guarded_call_fixture";
    function.namespace_name = "crt_seh_guarded_call_void_";

    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{"void_t"};
    signature.calling_convention.name = "__thiscall";
    signature.this_call = true;
    function.signature = signature;

    core::Decompilation decompilation;
    decompilation.function = function.key;
    decompilation.c_source =
        "namespace __crt_seh_guarded_call_void {\n"
        "void_t __thiscall guarded_call_fixture(void)\n"
        "{\n"
        "  int body_marker = 17;\n"
        "  (void)body_marker;\n"
        "  return;\n"
        "}\n"
        "} // namespace __crt_seh_guarded_call_void\n";

    const auto artifact = build_named_function_artifact(function, decompilation);

    EXPECT_NE(artifact.source.find("crt_seh_guarded_call_void_::guarded_call_fixture(void_t* this_)"),
              std::string::npos)
        << artifact.source;
    EXPECT_EQ(artifact.source.find("namespace crt_seh_guarded_call_void_ {"), std::string::npos) << artifact.source;
    EXPECT_EQ(artifact.source.find("namespace __crt_seh_guarded_call_void {"), std::string::npos)
        << artifact.source;
    EXPECT_NE(artifact.source.find("int body_marker = 17;\n  (void)body_marker;\n  return;"), std::string::npos)
        << artifact.source;
}

/// Rewrites a qualified native free-function definition into its collision-resolved namespace and preserves its body.
TEST(RuntimeRpcGeneratedFunctionArtifact, RewritesNativeFreeFunctionQualificationInsideResolvedNamespace) {
    const core::AddressSpaceId ram{"ram"};
    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{"resolved-free-function"}, core::Address{ram, 0x140001090U}};
    function.name = "GetRangeOfTrysToCheck";
    function.namespace_name = "__FrameHandler3";

    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{"pair_pointer"};
    signature.calling_convention.name = "__cdecl";
    signature.parameters = {
        core::FunctionParameter{.name = "rethidden", .type = core::DataTypeId{"pair_pointer"}},
        core::FunctionParameter{.name = "param_1", .type = core::DataTypeId{"try_block_map_pointer"}},
    };
    function.signature = signature;

    core::Decompilation decompilation;
    decompilation.function = function.key;
    decompilation.c_source =
        "namespace __FrameHandler3 {\n"
        "pair_pointer * __cdecl\n"
        "__FrameHandler3::GetRangeOfTrysToCheck(pair_pointer *rethidden, try_block_map_pointer param_1)\n"
        "{\n"
        "  return rehidden;\n"
        "}\n"
        "} // namespace __FrameHandler3\n";

    const auto render_namespace = [](std::string_view name_space) {
        return name_space == "__FrameHandler3" ? std::string{"FrameHandler3_ns"}
                                                : std::string{name_space};
    };
    const auto artifact = build_named_function_artifact(
        function, decompilation, {}, nullptr, {}, {}, {}, {}, {},
        source::GeneratedFunctionArtifactBuildMode::complete, render_namespace);

    EXPECT_NE(artifact.source.find("namespace FrameHandler3_ns"), std::string::npos) << artifact.source;
    EXPECT_EQ(artifact.source.find("__FrameHandler3::GetRangeOfTrysToCheck"), std::string::npos) << artifact.source;
    EXPECT_EQ(artifact.source.find("FrameHandler3_ns::GetRangeOfTrysToCheck"), std::string::npos)
        << artifact.source;
    EXPECT_NE(artifact.source.find("__cdecl GetRangeOfTrysToCheck("), std::string::npos) << artifact.source;
    EXPECT_NE(artifact.source.find("return rehidden;"), std::string::npos) << artifact.source;
}

/// Preserves the ABI's hidden result pointer as a direct first parameter and uses ordinary direct calls.
TEST(RuntimeRpcGeneratedFunctionArtifact, EmitsHiddenAggregateReturnStorageAsFirstParameterAndUsesOrdinaryCallAbi) {
    const core::AddressSpaceId ram{"ram"};
    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{"hidden-return-abi"}, core::Address{ram, 0x140001080U}};
    function.name = "GetRangeOfTrysToCheck";
    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{"type.test.return_pair"};
    signature.calling_convention.name = "__cdecl";
    signature.parameters = {
        core::FunctionParameter{.name = "param_1", .type = core::DataTypeId{"type.test.map_ptr"}, .ordinal = 0U},
        core::FunctionParameter{.name = "param_2", .type = core::DataTypeId{"type.int4"}, .ordinal = 1U},
    };
    function.signature = signature;

    core::DataTypeDescriptor return_type;
    return_type.id = "type.test.return_pair";
    return_type.name = "return_pair";
    return_type.kind = core::DataTypeKind::structure;
    return_type.size = 16U;
    return_type.alignment = 8U;
    const std::array data_types{return_type};

    core::Decompilation decompilation;
    decompilation.function = function.key;
    decompilation.has_hidden_return_parameter = true;
    decompilation.hidden_return_parameter_name = "rethidden";
    decompilation.c_source =
        "return_pair __cdecl GetRangeOfTrysToCheck(map_type* param_1, int4 param_2) {\n"
        "  rethidden->first = param_1;\n"
        "  rethidden->second = param_2;\n"
        "  return rethidden;\n"
        "}\n";

    const auto artifact = build_named_function_artifact(
        function, decompilation, data_types, nullptr, {}, {}, {}, {}, {},
        source::GeneratedFunctionArtifactBuildMode::complete, {}, {},
        {{"type.test.return_pair", "return_pair"}, {"type.test.map_ptr", "map_type*"}});

    EXPECT_NE(artifact.source.find(
                  "return_pair* __cdecl GetRangeOfTrysToCheck(return_pair* __return_storage_ptr__, "
                  "type.test.map_ptr param_1, type.int4 param_2)"),
              std::string::npos)
        << artifact.source;
    EXPECT_NE(artifact.source.find("__return_storage_ptr__->first = param_1;"), std::string::npos) << artifact.source;
    EXPECT_NE(artifact.source.find("return __return_storage_ptr__;"), std::string::npos) << artifact.source;
    EXPECT_EQ(artifact.source.find("__recode_return_storage"), std::string::npos) << artifact.source;
    EXPECT_EQ(artifact.source.find("reinterpret_cast<"), std::string::npos) << artifact.source;

    core::FunctionSnapshot caller;
    caller.key = core::FunctionKey{core::EntityId{"hidden-return-caller"}, core::Address{ram, 0x1400010A0U}};
    caller.name = "caller";
    core::FunctionSignature caller_signature;
    caller_signature.return_type = core::DataTypeId{"type.void"};
    caller.signature = caller_signature;
    core::Decompilation caller_decompilation;
    caller_decompilation.function = caller.key;
    caller_decompilation.c_source =
        "void caller() { return_pair storage; GetRangeOfTrysToCheck(&storage, map, 1); }\n";
    const std::array callees{function};
    const auto caller_artifact = build_named_function_artifact(caller, caller_decompilation, data_types, nullptr,
                                                               {}, {}, callees, {}, {},
                                                               source::GeneratedFunctionArtifactBuildMode::complete,
                                                               {}, {},
                                                               {{"type.test.return_pair", "return_pair"},
                                                                {"type.test.map_ptr", "map_type*"}});
    EXPECT_NE(caller_artifact.source.find("GetRangeOfTrysToCheck(&storage, map, 1)"), std::string::npos)
        << caller_artifact.source;
    EXPECT_EQ(caller_artifact.source.find("reinterpret_cast<"), std::string::npos) << caller_artifact.source;
}

/// Queue file publication keeps final source and ABI while avoiding debugger-only graph materialization.
TEST(RuntimeRpcGeneratedFunctionArtifact, SourceTextModeOmitsDebuggerGraphWithoutChangingGeneratedSource) {
    const core::AddressSpaceId ram{"ram"};
    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{"source-only-function"}, core::Address{ram, 0x140001000U}};
    function.name = "source_only_function";

    core::Decompilation decompilation;
    decompilation.function = function.key;
    decompilation.c_source = "int FUN_140001000(void) { return 7; }\n";
    decompilation.high_pcode = "return constant 7";
    decompilation.pcode_provenance.push_back(core::DecompilationPcodeOperationProvenance{
        .sequence = 1U, .opcode = "RETURN", .address_space = "ram", .address = 0x140001000U});
    decompilation.instruction_provenance.push_back(core::DecompilationInstructionProvenance{
        .address_space = "ram", .address = 0x140001000U, .length = 1U, .pcode_operations = {1U}});
    decompilation.high_control_flow_blocks.push_back(
        core::DecompilationHighControlFlowBlock{.id = 0U, .address_space = "ram", .entry_address = 0x140001000U});

    core::VariableDescription recovered_local;
    recovered_local.id = core::EntityId{"source-only-function.local.value"};
    recovered_local.name_state = core::FactState::present;
    recovered_local.name = "value";
    recovered_local.type_state = core::FactState::present;
    recovered_local.type = core::DataTypeId{"type.int4"};
    recovered_local.storage_state = core::FactState::empty;
    decompilation.recovered_variables.push_back(std::move(recovered_local));

    const auto complete = build_named_function_artifact(function, decompilation);
    const auto source_only = build_named_function_artifact(
        function, decompilation, {}, nullptr, {}, {}, {}, {}, {},
        source::GeneratedFunctionArtifactBuildMode::source_text);

    EXPECT_EQ(source_only.source, complete.source);
    EXPECT_TRUE(complete.high_pcode_complete);
    EXPECT_FALSE(source_only.high_pcode_complete);
    EXPECT_EQ(source_only.signature.has_value(), complete.signature.has_value());
    EXPECT_TRUE(source_only.high_pcode.empty());
    EXPECT_TRUE(source_only.high_pcode_operations.empty());
    EXPECT_TRUE(source_only.high_pcode_values.empty());
    EXPECT_TRUE(source_only.high_pcode_local_variables.empty());
    ASSERT_EQ(source_only.source_local_types.size(), 1U);
    EXPECT_EQ(source_only.source_local_types.front().at("typeId").string(), "type.int4");
    EXPECT_TRUE(source_only.high_pcode_instructions.empty());
    EXPECT_TRUE(source_only.high_control_flow_blocks.empty());
    EXPECT_TRUE(source_only.high_control_flow_edges.empty());
    EXPECT_TRUE(source_only.high_pcode_source_nodes.empty());
    ASSERT_EQ(complete.local_symbol_bindings.size(), 1U);
    EXPECT_TRUE(source_only.local_symbol_bindings.empty());
    const auto restored_source_only =
        source::GeneratedFunctionArtifact::from_json(JsonValue::parse(source_only.to_json().stringify()));
    EXPECT_FALSE(restored_source_only.high_pcode_complete);
    EXPECT_EQ(restored_source_only.source, source_only.source);
    EXPECT_TRUE(restored_source_only.high_pcode_operations.empty());
}

/// Ensures source calls retain their canonical namespace when native C emits a class constructor without it.
TEST(RuntimeRpcGeneratedFunctionArtifact, PreservesNamespaceOnConstructorCalls) {
    const core::AddressSpaceId ram{"ram"};
    core::FunctionSnapshot caller;
    caller.key = core::FunctionKey{core::EntityId{"namespaced-caller"}, core::Address{ram, 0x140001000U}};
    caller.name = "CreateAsset";

    core::FunctionSnapshot constructor;
    constructor.key = core::FunctionKey{core::EntityId{"engine-asset-constructor"}, core::Address{ram, 0x140001100U}};
    constructor.name = "Asset";
    constructor.namespace_name = "engine::Asset";
    const std::array callees{constructor};

    core::Decompilation decompilation;
    decompilation.function = caller.key;
    decompilation.c_source = "void FUN_140001000(void) { Asset::Asset(); }\n";

    const auto artifact = build_named_function_artifact(caller, decompilation, {}, nullptr, {}, {}, callees);
    EXPECT_NE(artifact.source.find("engine::Asset::Asset();"), std::string::npos) << artifact.source;
    EXPECT_EQ(artifact.source.find("recode_function_namespace_"), std::string::npos) << artifact.source;
    EXPECT_EQ(artifact.source.find("recode_encoded_"), std::string::npos) << artifact.source;

    decompilation.c_source = "void FUN_140001000(void) { engine::Asset::Asset(); }\n";
    const auto already_qualified =
        build_named_function_artifact(caller, decompilation, {}, nullptr, {}, {}, callees);
    EXPECT_NE(already_qualified.source.find("engine::Asset::Asset();"), std::string::npos)
        << already_qualified.source;
    EXPECT_EQ(already_qualified.source.find("recode_function_namespace_"), std::string::npos)
        << already_qualified.source;
}

/// Ensures the source-only path used to publish generated files applies generic lambda-address normalization.
TEST(RuntimeRpcGeneratedFunctionArtifact, NormalizesLambdaOperatorQualifiersInSourceOnlyBuild) {
    const core::AddressSpaceId ram{"ram"};
    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{"lambda-address-caller"}, core::Address{ram, 0x140001000U}};
    function.name = "lambda_address_caller";

    core::Decompilation decompilation;
    decompilation.function = function.key;
    decompilation.c_source =
        "void FUN_140001000(void) { (*reinterpret_cast<void (__cdecl *)(...)>(&::::owner::__l2::"
        "_lambda_0123456789abcdef::operator__))(closure); "
        "::::common_exit::__l2::_lambda_0123456789abcdef::operator__(closure); }\n";

    const auto artifact = build_named_function_artifact(function, decompilation, {}, nullptr, {}, {}, {}, {}, {},
                                                        source::GeneratedFunctionArtifactBuildMode::source_text);

    EXPECT_NE(artifact.source.find("reinterpret_cast<void (__cdecl *)(...)>(&::_lambda_0123456789abcdef::operator__)"),
              std::string::npos)
        << artifact.source;
    EXPECT_NE(artifact.source.find("::_lambda_0123456789abcdef::operator__(closure)"), std::string::npos)
        << artifact.source;
    EXPECT_EQ(artifact.source.find("::::"), std::string::npos) << artifact.source;
}

/// Ensures a resolved class destructor keeps its existing namespace and destructor marker.
TEST(RuntimeRpcGeneratedFunctionArtifact, PreservesNamespaceOnDestructorCalls) {
    const core::AddressSpaceId ram{"ram"};
    core::FunctionSnapshot caller;
    caller.key = core::FunctionKey{core::EntityId{"namespaced-destructor-caller"},
                                   core::Address{ram, 0x140001000U}};
    caller.name = "ReleaseAsset";

    core::FunctionSnapshot destructor;
    destructor.key = core::FunctionKey{core::EntityId{"engine-script-asset-destructor"},
                                       core::Address{ram, 0x140001100U}};
    destructor.name = "ScriptAsset";
    destructor.namespace_name = "engine::ScriptAsset";
    const std::array callees{destructor};

    core::Decompilation decompilation;
    decompilation.function = caller.key;
    decompilation.c_source = "void FUN_140001000(void) { engine::ScriptAsset::~ScriptAsset(&asset); }\n";

    const auto artifact = build_named_function_artifact(caller, decompilation, {}, nullptr, {}, {}, callees);

    EXPECT_NE(artifact.source.find("engine::ScriptAsset::ScriptAsset(&asset);"), std::string::npos)
        << artifact.source;
    EXPECT_EQ(artifact.source.find("recode_function_namespace_"), std::string::npos) << artifact.source;
}

/// Ensures function-scoped global lookup callbacks provide names without a project-wide symbol snapshot.
TEST(RuntimeRpcGeneratedFunctionArtifact, UsesFunctionScopedGlobalSymbolLookup) {
    const core::AddressSpaceId ram{"ram"};
    constexpr std::uint64_t global_address{0x140001100U};
    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{"function-scoped-global"}, core::Address{ram, 0x140001000U}};
    function.name = "function_scoped_global";

    core::Symbol global_symbol;
    global_symbol.id = core::EntityId{"global.counter"};
    global_symbol.name = "global_counter";
    global_symbol.kind = core::SymbolKind::data;
    global_symbol.address = core::Address{ram, global_address};

    core::Decompilation decompilation;
    decompilation.function = function.key;
    decompilation.c_source = "int FUN_140001000(void) { return DAT_140001100; }\n";
    core::DecompilationVarnodeProvenance global_varnode;
    global_varnode.create_index = 1U;
    global_varnode.space = "ram";
    global_varnode.offset = global_address;
    global_varnode.size = 4U;
    global_varnode.high_variable_name = "DAT_140001100";
    decompilation.varnode_provenance.push_back(global_varnode);

    const auto find_global = [&global_symbol](std::string_view space, std::uint64_t offset) {
        return space == "ram" && offset == global_address ? std::addressof(global_symbol) : nullptr;
    };
    const auto artifact = build_named_function_artifact(function, decompilation, {}, nullptr, {}, find_global);

    ASSERT_EQ(artifact.high_pcode_values.size(), 1U);
    EXPECT_EQ(artifact.high_pcode_values.front().at("symbolName").string(), "global_counter");
    EXPECT_NE(artifact.source.find("global_counter"), std::string::npos) << artifact.source;
    EXPECT_EQ(artifact.source.find("inline ::std::uintptr_t DAT_140001100{};"), std::string::npos)
        << artifact.source;
}

/// Ensures address globals with native auto-labels but no project symbol remain declared and shared by generated TUs.
TEST(RuntimeRpcGeneratedFunctionArtifact, DeclaresUnmodeledAddressGlobalsInTheTranslationUnitPreamble) {
    const core::AddressSpaceId ram{"ram"};
    constexpr std::uint64_t global_address{0x140001100U};
    constexpr std::string_view global_name{"DAT_140001100"};
    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{"unmodeled-address-global"},
                                    core::Address{ram, 0x140001000U}};
    function.name = "unmodeled_address_global";

    core::Decompilation decompilation;
    decompilation.function = function.key;
    decompilation.c_source = "void FUN_140001000(void) { DAT_140001100 = 0x140002000; }\n";
    decompilation.varnode_provenance.push_back(core::DecompilationVarnodeProvenance{
        .create_index = 1U,
        .space = "ram",
        .offset = global_address,
        .size = 8U,
        .high_variable_name = std::string{global_name},
    });

    const auto artifact = build_named_function_artifact(function, decompilation);
    const auto declaration = artifact.source.find("inline ::std::uintptr_t DAT_140001100{};");
    const auto function_definition = artifact.source.find("void unmodeled_address_global(void)");

    ASSERT_NE(declaration, std::string::npos) << artifact.source;
    ASSERT_NE(function_definition, std::string::npos) << artifact.source;
    EXPECT_LT(declaration, function_definition) << artifact.source;
    EXPECT_NE(artifact.source.find("DAT_140001100 = 0x140002000;"), std::string::npos) << artifact.source;
}

/// Keeps two interior references on the same image-backed object; an unavailable byte read must not fabricate data.
TEST(RuntimeRpcGeneratedFunctionArtifact, PreservesExactReadOnlyBytesForNativeSlices) {
    const core::AddressSpaceId ram{"ram"};
    core::FunctionSnapshot function;
    function.key = {core::EntityId{"slice-reader"}, {ram, 0x1000U}};
    function.name = "read_slices";
    core::Decompilation decompilation;
    decompilation.function = function.key;
    decompilation.c_source = "void FUN_1000(void) { consume(DAT_2000._0_8_, DAT_2000._8_8_); }\n";
    constexpr std::string_view mapping{"mapped.ram.8192.16.unknown"};
    std::uint32_t index{};
    for (const auto offset : {0x2000U, 0x2008U})
        decompilation.varnode_provenance.push_back({.create_index = ++index, .space = "ram", .offset = offset, .size = 8U,
            .high_variable_name = "DAT_2000",
            .stable_symbol_identity = std::to_string(mapping.size()) + "." + std::string{mapping} + "."});
    const auto unavailable = build_named_function_artifact(function, decompilation);
    EXPECT_FALSE(unavailable.source.contains("inline constexpr unsigned char DAT_2000"));
    const auto reader = [](std::uint64_t base, std::uint32_t size) -> std::optional<core::Bytes> {
        EXPECT_EQ(base, 0x2000U);
        EXPECT_EQ(size, 16U);
        std::vector<core::Byte> bytes(size, 0U);
        bytes[0] = 0x12U;
        bytes[8] = 0xabU;
        return core::Bytes{std::move(bytes)};
    };
    const auto artifact = build_named_function_artifact(function, decompilation, {}, nullptr, {}, {}, {}, {}, {},
        source::GeneratedFunctionArtifactBuildMode::complete, {}, {}, {}, {}, {}, {}, {}, reader);
    EXPECT_TRUE(artifact.source.contains("inline constexpr unsigned char DAT_2000[]{0x12, 0x00")) << artifact.source;
    EXPECT_TRUE(artifact.source.contains("0xab, 0x00")) << artifact.source;
    EXPECT_FALSE(artifact.source.contains("uintptr_t DAT_2000")) << artifact.source;
}

TEST(RuntimeRpcGeneratedFunctionArtifact, AvoidsImplicitGlobalWhenNativeNameAlsoBelongsToLocalValue) {
    const core::AddressSpaceId ram{"ram"};
    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{"ambiguous-address-label"}, core::Address{ram, 0x140001000U}};
    function.name = "ambiguous_address_label";

    core::Decompilation decompilation;
    decompilation.function = function.key;
    decompilation.c_source = "void FUN_140001000(void) { int DAT_140001100 = 0; (void)DAT_140001100; }\n";
    decompilation.varnode_provenance.push_back(core::DecompilationVarnodeProvenance{
        .create_index = 1U,
        .space = "ram",
        .offset = 0x140001100U,
        .size = 8U,
        .high_variable_name = "DAT_140001100",
    });
    decompilation.varnode_provenance.push_back(core::DecompilationVarnodeProvenance{
        .create_index = 2U,
        .space = "register",
        .offset = 1U,
        .size = 4U,
        .high_variable_name = "DAT_140001100",
    });

    const auto artifact = build_named_function_artifact(function, decompilation);

    EXPECT_EQ(artifact.source.find("inline ::std::uintptr_t DAT_140001100{};"), std::string::npos)
        << artifact.source;
}

/// Ensures generated implementations include the assigned global header instead of the historical default file.
TEST(RuntimeRpcGeneratedFunctionArtifact, IncludesCurrentGlobalOwnerPath) {
    const core::AddressSpaceId ram{"ram"};
    constexpr std::uint64_t global_address{0x140001100U};
    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{"function-global-owner-path"}, core::Address{ram, 0x140001000U}};
    function.name = "function_global_owner_path";

    core::Decompilation decompilation;
    decompilation.function = function.key;
    decompilation.c_source = "int FUN_140001000(void) { return DAT_140001100; }\n";
    core::DecompilationVarnodeProvenance global_varnode;
    global_varnode.create_index = 1U;
    global_varnode.space = "ram";
    global_varnode.offset = global_address;
    global_varnode.size = 4U;
    global_varnode.high_variable_name = "DAT_140001100";
    decompilation.varnode_provenance.push_back(global_varnode);
    core::DecompilationMarkupNode global_markup;
    global_markup.id = 2U;
    global_markup.element = "variable";
    global_markup.content = "DAT_140001100";
    global_markup.selectable = true;
    global_markup.varnode_ref = 1U;
    decompilation.markup_nodes.push_back(global_markup);

    const auto artifact = build_named_function_artifact(
        function, decompilation, {}, nullptr, {}, {}, {}, [global_address](const core::GeneratedGlobalSymbol& global) {
            EXPECT_EQ(global.id, "global.ram.0x140001100");
            EXPECT_EQ(global.space, "ram");
            EXPECT_EQ(global.address, global_address);
            return std::optional<std::string>{"globals/custom/engine_state.h"};
        });

    EXPECT_NE(artifact.source.find("#include \"globals/custom/engine_state.h\""), std::string::npos)
        << artifact.source;
    EXPECT_EQ(artifact.source.find("#include \"globals/default.h\""), std::string::npos) << artifact.source;
}

/// Ensures a project Symbol is the generated identity when a decompiler varnode names the same RAM address.
TEST(RuntimeRpcGeneratedFunctionArtifact, UsesProjectSymbolIdentityForKnownGlobalReferences) {
    const core::AddressSpaceId ram{"ram"};
    constexpr std::uint64_t global_address{0x140001100U};
    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{"function-canonical-global-identity"},
                                    core::Address{ram, 0x140001000U}};
    function.name = "function_canonical_global_identity";

    core::Decompilation decompilation;
    decompilation.function = function.key;
    decompilation.c_source = "int FUN_140001000(void) { return engine_state; }\n";
    core::DecompilationVarnodeProvenance global_varnode;
    global_varnode.create_index = 1U;
    global_varnode.space = "ram";
    global_varnode.offset = global_address;
    global_varnode.size = 4U;
    global_varnode.high_variable_name = "engine_state";
    decompilation.varnode_provenance.push_back(global_varnode);
    core::DecompilationMarkupNode global_markup;
    global_markup.id = 2U;
    global_markup.element = "variable";
    global_markup.content = "engine_state";
    global_markup.selectable = true;
    global_markup.varnode_ref = 1U;
    decompilation.markup_nodes.push_back(global_markup);

    core::Symbol project_symbol;
    project_symbol.id = core::EntityId{"Symbols:306"};
    project_symbol.kind = core::SymbolKind::data;
    project_symbol.name = "engine_state";
    project_symbol.address = core::Address{ram, global_address};
    project_symbol.data_type = core::DataTypeId{"type.uint4"};
    const auto artifact = build_named_function_artifact(
        function, decompilation, {}, nullptr, {},
        [&project_symbol](std::string_view space, std::uint64_t offset) -> const core::Symbol* {
            return space == "ram" && offset == 0x140001100U ? std::addressof(project_symbol) : nullptr;
        });

    ASSERT_EQ(artifact.globals.size(), 1U);
    EXPECT_EQ(artifact.globals.front().id, "Symbols:306");
    const auto reference = std::ranges::find_if(artifact.entries, [](const auto& entry) {
        return entry.at("entityType").string() == "global" && entry.at("name").string() == "engine_state";
    });
    ASSERT_NE(reference, artifact.entries.end());
    EXPECT_EQ(reference->at("entityId").string(), "Symbols:306");
}

/// Resolves an interior P-Code address to its typed global owner when the indexed callback is exact-address only.
TEST(RuntimeRpcGeneratedFunctionArtifact, ResolvesInteriorGlobalReferenceToContainingTypedSymbol) {
    const core::AddressSpaceId ram{"ram"};
    constexpr std::uint64_t global_address{0x140001100U};
    constexpr std::uint64_t member_address{global_address + 0x18U};
    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{"interior-typed-global"}, core::Address{ram, 0x140001000U}};
    function.name = "interior_typed_global";

    core::DataTypeDescriptor global_type;
    global_type.id = "type.test.function_pointer_table";
    global_type.name = "function_pointer_table";
    global_type.kind = core::DataTypeKind::array;
    global_type.size = 0x100U;

    core::Symbol global;
    global.id = core::EntityId{"Symbols:960"};
    global.kind = core::SymbolKind::data;
    global.name = "function_pointers_2";
    global.address = core::Address{ram, global_address};
    global.data_type = core::DataTypeId{global_type.id};

    core::Decompilation decompilation;
    decompilation.function = function.key;
    decompilation.c_source = "void FUN_140001000(void) { (void)function_pointers_2[3]; return; }\n";
    decompilation.varnode_provenance.push_back(core::DecompilationVarnodeProvenance{
        .create_index = 1U,
        .space = "ram",
        .offset = member_address,
        .size = 8U,
        .high_variable_name = "function_pointers_2",
    });
    decompilation.markup_nodes.push_back(core::DecompilationMarkupNode{
        .id = 1U,
        .element = "variable",
        .content = "function_pointers_2",
        .selectable = true,
        .varnode_ref = 1U,
    });
    const std::array types{global_type};
    const std::array symbols{global};
    const std::array data_objects{core::DataObject{
        .id = core::EntityId{"DataObjects:960"},
        .range = core::AddressRange{core::Address{ram, global_address},
                                    core::Address{ram, global_address + 0xffU}},
        .type_state = core::FactState::present,
        .type = core::DataTypeId{global_type.id},
    }};
    const auto artifact = build_named_function_artifact(
        function, decompilation, types, nullptr, {}, {}, {},
        [global_address](const core::GeneratedGlobalSymbol& selected) -> std::optional<std::string> {
            EXPECT_EQ(selected.id, "Symbols:960");
            EXPECT_EQ(selected.address, global_address);
            return "globals/data/engine/Player/default.h";
        }, {}, source::GeneratedFunctionArtifactBuildMode::complete, {}, {}, {}, {}, symbols,
        [global_address, &global](std::string_view space, std::uint64_t offset) -> const core::Symbol* {
            return space == "ram" && offset == global_address ? std::addressof(global) : nullptr;
        }, data_objects);

    ASSERT_EQ(artifact.globals.size(), 1U);
    EXPECT_EQ(artifact.globals.front().id, "Symbols:960");
    EXPECT_NE(artifact.source.find("#include \"globals/data/engine/Player/default.h\""), std::string::npos)
        << artifact.source;
    EXPECT_NE(artifact.source.find("function_pointers_2[3]"), std::string::npos) << artifact.source;
}

/// Ensures standalone artifacts retain canonical type evidence for an exact-address symbol with an unknown extent.
/// The pointer store needs a conversion, but the use of the same field as an integer must remain unchanged.
TEST(RuntimeRpcGeneratedFunctionArtifact, RepairsStandalonePointerStoresFromKnownGlobalFields) {
    const core::AddressSpaceId ram{"ram"};
    constexpr std::uint64_t global_address{0x140001100U};
    core::FunctionSnapshot function;
    function.key = {core::EntityId{"global-member-pointer-store"}, core::Address{ram, 0x140001000U}};
    function.name = "read_address";

    const std::array types{
        core::DataTypeDescriptor{.id = "type.address.integer", .name = "uint8", .kind = core::DataTypeKind::unsigned_integer,
                                 .size = 8U},
        core::DataTypeDescriptor{.id = "type.address.entry", .name = "address_entry", .kind = core::DataTypeKind::structure,
                                 .size = 8U, .fields = {{.name = "value", .type_id = "type.address.integer"}}},
        core::DataTypeDescriptor{.id = "type.address.table", .name = "address_table", .kind = core::DataTypeKind::array,
                                 .element_type = "type.address.entry", .element_count = 2U},
    };
    core::Symbol global;
    global.id = core::EntityId{"Symbols:410"};
    global.kind = core::SymbolKind::data;
    global.name = "entries";
    global.namespace_name = "table_data";
    global.address = core::Address{ram, global_address};
    global.data_type = core::DataTypeId{"type.address.table"};

    core::Decompilation decompilation;
    decompilation.function = function.key;
    decompilation.c_source = "void FUN_140001000(void)\n{\n"
                             "  type.pdb.primitive.void_pointer ptr;\n"
                             "  uint8 count;\n"
                             "  ptr = entries[1].value;\n"
                             "  count = entries[1].value;\n"
                             "}\n";
    decompilation.varnode_provenance.push_back(core::DecompilationVarnodeProvenance{
        .create_index = 1U, .space = "ram", .offset = global_address, .size = 16U,
        .high_variable_name = "entries"});
    decompilation.markup_nodes.push_back(core::DecompilationMarkupNode{
        .id = 1U, .element = "variable", .content = "entries", .selectable = true, .varnode_ref = 1U});

    const auto artifact = build_named_function_artifact(
        function, decompilation, types, nullptr, {},
        [&global](std::string_view space, std::uint64_t offset) -> const core::Symbol* {
            return space == "ram" && offset == global_address ? std::addressof(global) : nullptr;
        }, {}, {}, {}, source::GeneratedFunctionArtifactBuildMode::source_text);

    ASSERT_EQ(artifact.globals.size(), 1U);
    EXPECT_TRUE(artifact.source.contains("ptr = reinterpret_cast<decltype(ptr)>(table_data::entries[1].value);"))
        << artifact.source;
    EXPECT_TRUE(artifact.source.contains("count = table_data::entries[1].value;")) << artifact.source;
}

/// Ensures an unmarked address constant resolves through its project symbol to a namespace and header.
TEST(RuntimeRpcGeneratedFunctionArtifact, QualifiesUnmarkedNamespacedConstantGlobalReferences) {
    const core::AddressSpaceId ram{"ram"};
    constexpr std::uint64_t global_address{0x140001200U};
    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{"unmarked-namespaced-global"},
                                    core::Address{ram, 0x140001000U}};
    function.name = "unmarked_namespaced_global";

    core::Symbol global_symbol;
    global_symbol.id = core::EntityId{"pdb-vftable"};
    global_symbol.name = "vftable";
    global_symbol.namespace_name = "engine::Asset";
    global_symbol.kind = core::SymbolKind::data;
    global_symbol.address = core::Address{ram, global_address};

    core::Decompilation decompilation;
    decompilation.function = function.key;
    decompilation.c_source = "void FUN_140001000(void) { vftable = 0; }\n";
    decompilation.varnode_provenance.push_back(core::DecompilationVarnodeProvenance{
        .create_index = 1U,
        .space = "const",
        .offset = global_address,
        .size = 8U,
    });
    const auto find_global = [&global_symbol](std::string_view space, std::uint64_t offset) {
        return space == "ram" && offset == global_address ? std::addressof(global_symbol) : nullptr;
    };
    const auto render_namespace = [](std::string_view name_space) {
        return name_space == "engine::Asset" ? std::string{"engine::Asset_"} : std::string{name_space};
    };
    const auto artifact = build_named_function_artifact(
        function, decompilation, {}, nullptr, {}, find_global, {},
        [](const core::GeneratedGlobalSymbol& global) {
            EXPECT_EQ(global.id, "pdb-vftable");
            EXPECT_EQ(global.namespace_name, "engine::Asset");
            return std::optional<std::string>{"globals/data/engine/Asset/default.h"};
        }, {}, source::GeneratedFunctionArtifactBuildMode::complete, render_namespace);

    ASSERT_EQ(artifact.globals.size(), 1U);
    EXPECT_NE(artifact.source.find("#include \"globals/data/engine/Asset/default.h\""), std::string::npos)
        << artifact.source;
    EXPECT_NE(artifact.source.find("engine::Asset_::vftable"), std::string::npos) << artifact.source;
    EXPECT_EQ(artifact.source.find("{ vftable = 0; }"), std::string::npos) << artifact.source;
}

/// Ensures a direct member use receives a stable field mapping even when native decompiler markup omits field nodes.
TEST(RuntimeRpcGeneratedFunctionArtifact, MapsTypedMemberUsesWithoutNativeFieldMarkup) {
    const core::AddressSpaceId ram{"ram"};
    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{"field-access-without-markup"}, core::Address{ram, 0x140001320U}};
    function.name = "snapshot_damage";
    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{"type.int4"};
    signature.parameters.push_back(
        core::FunctionParameter{.name = "param_1", .type = core::DataTypeId{"type.pointer.ped"}});
    function.signature = signature;

    core::DataTypeDescriptor ped;
    ped.id = "type.ped";
    ped.name = "Ped";
    ped.kind = core::DataTypeKind::structure;
    ped.fields.push_back(core::DataTypeField{.id = "field.ped.health",
                                             .name = "health",
                                             .type_id = "type.int4",
                                             .offset = 24U,
                                             .length = 4U});
    core::DataTypeDescriptor ped_pointer;
    ped_pointer.id = "type.pointer.ped";
    ped_pointer.name = "PedPointer";
    ped_pointer.kind = core::DataTypeKind::pointer;
    ped_pointer.size = 8U;
    ped_pointer.element_type = ped.id;
    const std::array data_types{ped, ped_pointer};

    core::Decompilation decompilation;
    decompilation.function = function.key;
    decompilation.c_source =
        "int4 FUN_140001320(Ped* param_1)\n{\n  // The same spelling in comments is not an editable field use.\n"
        "  const char* note = \"param_1->health\";\n  return param_1->health;\n}\n";

    const auto artifact = build_named_function_artifact(function, decompilation, data_types);
    const auto field_entry = std::ranges::find_if(artifact.entries, [](const auto& entry) {
        return entry.at("entityType").string() == "field" && entry.at("entityId").string() == "field.ped.health";
    });

    ASSERT_NE(field_entry, artifact.entries.end()) << artifact.source;
    EXPECT_EQ(field_entry->at("name").string(), "health");
    EXPECT_EQ(field_entry->at("typeId").string(), "type.int4");
    EXPECT_EQ(field_entry->at("parentTypeId").string(), "type.ped");
    EXPECT_EQ(std::ranges::count_if(artifact.entries, [](const auto& entry) {
                  return entry.at("entityType").string() == "field" &&
                         entry.at("entityId").string() == "field.ped.health";
              }),
              1U);
}

/// Ensures runtime resolves a field-markup node to its owning parameter type before the service maps the field token.
TEST(RuntimeRpcGeneratedFunctionArtifact, MapsNativeFieldMarkupThroughTheMaterializationService) {
    const core::AddressSpaceId ram{"ram"};
    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{"field-markup"}, core::Address{ram, 0x140001360U}};
    function.name = "read_health";
    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{"type.void"};
    signature.parameters.push_back(
        core::FunctionParameter{.name = "param_1", .type = core::DataTypeId{"type.pointer.ped"}});
    function.signature = signature;

    core::DataTypeDescriptor ped;
    ped.id = "type.ped";
    ped.name = "Ped";
    ped.kind = core::DataTypeKind::structure;
    ped.fields.push_back(core::DataTypeField{.id = "field.ped.health",
                                             .name = "health",
                                             .type_id = "type.int4",
                                             .offset = 24U,
                                             .length = 4U});
    core::DataTypeDescriptor ped_pointer;
    ped_pointer.id = "type.pointer.ped";
    ped_pointer.name = "PedPointer";
    ped_pointer.kind = core::DataTypeKind::pointer;
    ped_pointer.size = 8U;
    ped_pointer.element_type = ped.id;
    const std::array data_types{ped, ped_pointer};

    core::Decompilation decompilation;
    decompilation.function = function.key;
    decompilation.c_source =
        "void FUN_140001360(Ped* param_1)\n{\n  return param_1->health;\n}\n";
    decompilation.varnode_provenance.push_back(core::DecompilationVarnodeProvenance{
        .create_index = 1U,
        .space = "register",
        .high_variable_name = "param_1",
    });
    decompilation.markup_nodes.push_back(core::DecompilationMarkupNode{
        .id = 8U,
        .element = "field",
        .content = "health",
        .selectable = true,
        .varnode_ref = 1U,
    });

    const auto artifact = build_named_function_artifact(function, decompilation, data_types);
    const auto field_entries = std::ranges::count_if(artifact.entries, [](const auto& entry) {
        return entry.at("entityType").string() == "field" && entry.at("entityId").string() == "field.ped.health";
    });
    ASSERT_EQ(field_entries, 1U) << artifact.source << "\n" << JsonValue{artifact.entries}.stringify();
    const auto field_entry = std::ranges::find_if(artifact.entries, [](const auto& entry) {
        return entry.at("entityType").string() == "field" && entry.at("entityId").string() == "field.ped.health";
    });
    ASSERT_NE(field_entry, artifact.entries.end());
    EXPECT_EQ(field_entry->at("typeId").string(), "type.int4");
    EXPECT_EQ(field_entry->at("parentTypeId").string(), "type.ped");
    const auto& range = field_entry->at("range");
    EXPECT_EQ(range.at("endCharacter").integer() - range.at("startCharacter").integer(), 6);
    const auto member_access_start = artifact.source.find("->health");
    ASSERT_NE(member_access_start, std::string::npos);
    const auto expected_field_start = member_access_start + 2U;
    const auto previous_newline = artifact.source.rfind('\n', expected_field_start);
    const auto expected_line = std::ranges::count(artifact.source.begin(),
                                                  artifact.source.begin() + expected_field_start, '\n');
    const auto expected_character =
        expected_field_start - (previous_newline == std::string::npos ? 0U : previous_newline + 1U);
    EXPECT_EQ(range.at("startLine").integer(), expected_line);
    EXPECT_EQ(range.at("startCharacter").integer(), expected_character);
}

/// Ensures runtime passes local declaration identities to the service and adapts returned declarator-type metadata.
TEST(RuntimeRpcGeneratedFunctionArtifact, DelegatesLocalDeclarationAndTypeMappingsToMaterializationService) {
    const core::AddressSpaceId ram{"ram"};
    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{"local-map"}, core::Address{ram, 0x140001350U}};
    function.name = "map_local_declaration";
    core::VariableDescription local;
    local.id = core::EntityId{"local-map.local.matrix"};
    local.name = "matrix";
    local.type = core::DataTypeId{"type.int4"};
    function.variables.push_back(local);

    core::Decompilation decompilation;
    decompilation.function = function.key;
    decompilation.c_source =
        "int4 FUN_140001350(void)\n{\n  int matrix[2][3] = {};\n  return matrix[0][0];\n}\n";
    std::map<std::string, std::string> local_names{{local.id.value(), local.name}};

    const auto artifact = build_named_function_artifact(function, decompilation, {}, nullptr, {}, {}, {}, {},
                                                        std::move(local_names));
    std::vector<std::string> type_tokens;
    for (const auto& entry : artifact.entries) {
        if (entry.at("entityId").string() != local.id.value() || entry.find("editTarget") == nullptr ||
            entry.at("editTarget").string() != "type")
            continue;
        EXPECT_EQ(entry.at("entityType").string(), "local");
        EXPECT_EQ(entry.at("typeId").string(), "type.int4");
        const auto start_line = entry.at("range").at("startLine").integer();
        const auto start_column = entry.at("range").at("startCharacter").integer();
        const auto end_line = entry.at("range").at("endLine").integer();
        const auto end_column = entry.at("range").at("endCharacter").integer();
        ASSERT_EQ(start_line, end_line);
        const auto line_start = artifact.source.rfind('\n', artifact.source.find("matrix[2][3]"));
        const auto offset = line_start == std::string::npos ? 0U : line_start + 1U;
        type_tokens.push_back(artifact.source.substr(offset + static_cast<std::size_t>(start_column),
                                                     static_cast<std::size_t>(end_column - start_column)));
    }
    std::ranges::sort(type_tokens);
    EXPECT_EQ(type_tokens, (std::vector<std::string>{"[2][3]", "int"})) << artifact.source;
}

/// Verifies the durable presentation schema preserves source graphs, stable symbols, local ABI storage, and mappings.
TEST(RuntimeRpcGeneratedFunctionArtifact, DurableJsonRoundTripRestoresEveryPresentationField) {
    const core::AddressSpaceId ram{"ram"};
    source::GeneratedFunctionArtifact artifact;
    artifact.source = "int calculate(void) { return 7; }";
    artifact.has_hidden_return_parameter = true;
    artifact.high_pcode = "RETURN 7";
    artifact.high_pcode_operations.push_back(object({{"sequence", std::int64_t{4}}, {"opcode", "RETURN"}}));
    artifact.high_pcode_values.push_back(object({{"id", std::int64_t{19}}, {"name", "result"}}));
    artifact.high_pcode_local_variables.push_back(object({{"id", "local.result"}, {"type", "type.int4"}}));
    artifact.high_pcode_instructions.push_back(object({{"address", "0x140001000"}}));
    artifact.high_control_flow_blocks.push_back(object({{"id", std::int64_t{1}}, {"start", "0x140001000"}}));
    artifact.high_control_flow_edges.push_back(
        object({{"source", std::int64_t{1}}, {"target", std::int64_t{2}}}));
    artifact.high_pcode_source_nodes.push_back(object({{"node", std::int64_t{7}}, {"address", "0x140001000"}}));
    artifact.globals.push_back(core::GeneratedGlobalSymbol{"global.counter", "counter", "type.int4", "ram",
                                                              0x140001040U, 4U, "engine"});
    artifact.entries.push_back(object({{"entityType", "function"}, {"entityId", "function:calculate"}}));
    artifact.instruction_mappings.push_back(
        object({{"instruction", "0x140001000"}, {"line", std::int64_t{1}}}));
    artifact.instruction_coverage_mappings.push_back(object({{"start", "0x140001000"}, {"end", "0x140001004"}}));

    core::VariableDescription local;
    local.id = core::EntityId{"function:calculate.local.result"};
    local.name_state = core::FactState::present;
    local.name = "result";
    local.type_state = core::FactState::present;
    local.type = core::DataTypeId{"type.int4"};
    local.storage_state = core::FactState::present;
    local.storage.pieces.emplace_back(core::AddressSpaceId{"stack"}, 0x20U, 4U);
    local.live_ranges_state = core::FactState::present;
    local.live_ranges.push_back(core::AddressRange{core::Address{ram, 0x140001000U},
                                                   core::Address{ram, 0x140001004U}});
    local.source = "native";
    local.isolated = true;
    local.committed = false;
    local.first_use_address = 0x140001001U;
    artifact.local_symbol_bindings.emplace("function:calculate.local.result", local);

    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{"type.int4"};
    signature.calling_convention.name = "cdecl";
    signature.source = "durable_inferred";
    signature.parameters = {core::FunctionParameter{.name = "native_arg",
                                                    .type = core::DataTypeId{"type.native_arg"},
                                                    .ordinal = 0U,
                                                    .id = "function:calculate.parameter.0"}};
    artifact.signature = signature;

    const auto serialized = artifact.to_json().stringify();
    const auto decoded = JsonValue::parse(serialized);
    EXPECT_EQ(decoded.at("schemaVersion").integer(), source::GeneratedFunctionArtifact::presentation_schema_version);
    auto fallback_signature = signature;
    fallback_signature.return_type = core::DataTypeId{"type.canonical_fallback"};
    const auto restored = source::GeneratedFunctionArtifact::from_json(decoded, fallback_signature);
    ASSERT_EQ(restored.globals.size(), 1U);
    EXPECT_EQ(restored.globals.front().namespace_name, "engine");
    EXPECT_EQ(decoded.at("globals").array().front().at("namespaceName").string(), "engine");
    auto legacy_decoded = decoded;
    legacy_decoded.object()["schemaVersion"] = std::int64_t{1};
    // Version-one rows remain readable during migration, while production reads rebuild them from retained native
    // input.
    EXPECT_NO_THROW(static_cast<void>(source::GeneratedFunctionArtifact::from_json(legacy_decoded, signature)));
    legacy_decoded.object().erase("highPcodeComplete");
    EXPECT_TRUE(source::GeneratedFunctionArtifact::from_json(legacy_decoded, signature).high_pcode_complete);
    const auto serialize_array = [](const JsonValue::Array& values) { return JsonValue{values}.stringify(); };

    EXPECT_EQ(restored.source, artifact.source);
    EXPECT_TRUE(restored.has_hidden_return_parameter);
    EXPECT_TRUE(restored.high_pcode_complete);
    EXPECT_EQ(restored.high_pcode, artifact.high_pcode);
    EXPECT_EQ(serialize_array(restored.high_pcode_operations), serialize_array(artifact.high_pcode_operations));
    EXPECT_EQ(serialize_array(restored.high_pcode_values), serialize_array(artifact.high_pcode_values));
    EXPECT_EQ(serialize_array(restored.high_pcode_local_variables),
              serialize_array(artifact.high_pcode_local_variables));
    artifact.source_local_types.push_back(object({{"typeId", "type.int4"}, {"displayType", "int4"}}));
    const auto serialized_with_local_types = artifact.to_json().stringify();
    const auto restored_with_local_types = source::GeneratedFunctionArtifact::from_json(
        JsonValue::parse(serialized_with_local_types), signature);
    EXPECT_EQ(serialize_array(restored_with_local_types.source_local_types),
              serialize_array(artifact.source_local_types));
    EXPECT_EQ(serialize_array(restored.high_pcode_instructions), serialize_array(artifact.high_pcode_instructions));
    EXPECT_EQ(serialize_array(restored.high_control_flow_blocks), serialize_array(artifact.high_control_flow_blocks));
    EXPECT_EQ(serialize_array(restored.high_control_flow_edges), serialize_array(artifact.high_control_flow_edges));
    EXPECT_EQ(serialize_array(restored.high_pcode_source_nodes), serialize_array(artifact.high_pcode_source_nodes));
    ASSERT_EQ(restored.globals.size(), 1U);
    EXPECT_EQ(restored.globals.front().address, artifact.globals.front().address);
    EXPECT_EQ(serialize_array(restored.entries), serialize_array(artifact.entries));
    EXPECT_EQ(serialize_array(restored.instruction_mappings), serialize_array(artifact.instruction_mappings));
    EXPECT_EQ(serialize_array(restored.instruction_coverage_mappings),
              serialize_array(artifact.instruction_coverage_mappings));
    ASSERT_TRUE(restored.signature.has_value());
    EXPECT_EQ(restored.signature->return_type, signature.return_type);
    ASSERT_EQ(restored.signature->parameters.size(), 1U);
    EXPECT_EQ(restored.signature->parameters.front().name, "native_arg");
    EXPECT_EQ(restored.signature->parameters.front().type, core::DataTypeId{"type.native_arg"});
    ASSERT_EQ(restored.local_symbol_bindings.size(), 1U);
    const auto& restored_local = restored.local_symbol_bindings.at("function:calculate.local.result");
    EXPECT_EQ(restored_local.name, local.name);
    EXPECT_EQ(restored_local.type, local.type);
    EXPECT_EQ(restored_local.storage.pieces, local.storage.pieces);
    EXPECT_EQ(restored_local.live_ranges, local.live_ranges);
    EXPECT_EQ(restored_local.first_use_address, local.first_use_address);
    EXPECT_TRUE(restored_local.isolated);
}

/// Keeps verified import signatures in durable source artifacts for the later grouped-translation-unit pass.
TEST(RuntimeRpcGeneratedFunctionArtifact, DurableJsonRoundTripPreservesImportedFunctionCallBindings) {
    source::GeneratedFunctionArtifact artifact;
    artifact.source = "void write(void) { KERNEL32_DLL::WriteFile(handle, bytes, count, written, nullptr); }";
    auto serialized = artifact.to_json();
    serialized.object()["importedFunctionCalls"] = JsonValue::Array{
        object({{"importedSymbolName", "WriteFile"},
                {"callName", "KERNEL32_DLL::WriteFile"},
                {"libraryName", "KERNEL32.DLL"},
                {"libraryHeaderPath", "libs/kernel32.h"},
                {"parameterTypeSpellings", JsonValue::Array{"WinDef_h::HANDLE", "WinDef_h::LPCVOID"}},
                {"typedObjectPointerParameters", JsonValue::Array{false, true}},
                {"pointerParameters", JsonValue::Array{true, true}},
                {"pointerPointeeTypeSpellings", JsonValue::Array{"void_t", "void_t"}},
                {"voidPointerParameters", JsonValue::Array{true, true}},
                {"pointerReturn", false},
                {"integralUnionMemberNames", JsonValue::Array{"", ""}}})};

    const auto restored = source::GeneratedFunctionArtifact::from_json(serialized);
    const auto round_trip = restored.to_json();
    const auto* imported_calls = round_trip.find("importedFunctionCalls");

    ASSERT_NE(imported_calls, nullptr) << round_trip.stringify();
    ASSERT_TRUE(imported_calls->is_array());
    ASSERT_EQ(imported_calls->array().size(), 1U);
    EXPECT_EQ(imported_calls->array().front().at("callName").string(), "KERNEL32_DLL::WriteFile");
    EXPECT_EQ(imported_calls->array().front().at("parameterTypeSpellings").array().size(), 2U);
    EXPECT_TRUE(imported_calls->array().front().at("pointerParameters").array().front().boolean());
}

/// Keeps the C-linkage ABI fact on the source-only durable cache path used by MASM companion generation.
TEST(RuntimeRpcGeneratedFunctionArtifact, SourceTextPresentationRestoresCLinkageWithoutLoadingGraphData) {
    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{"type.native_return"};
    signature.source = "native_decompiler";
    signature.parameters = {core::FunctionParameter{.name = "native_parameter",
                                                    .type = core::DataTypeId{"type.native_parameter"},
                                                    .ordinal = 0U,
                                                    .id = "exported_api.parameter.0"}};
    source::GeneratedFunctionArtifact generated;
    generated.source = "extern \"C\" int exported_api(int native_parameter) { return native_parameter; }";
    generated.signature = signature;
    generated.c_linkage = true;
    generated.high_pcode_complete = false;
    generated.globals.push_back({"global.ram.0x1234", "state", "type.undefined4", "ram", 0x1234U, 4U, ""});
    core::SourceMaterializationImportedFunctionCall binding;
    binding.call_name = "api::consume";
    binding.imported_symbol_name = "consume";
    binding.exact_direct_call = true;
    binding.return_pointer_type = "void_t**";
    binding.return_type_id = "type.example.pointer";
    binding.parameter_type_spellings = {"int8", "uint4"};
    binding.pointer_width_scalar_parameters = {true, false};
    generated.imported_function_calls.push_back(binding);
    auto presentation = generated.to_json();
    presentation.object().insert_or_assign(
        "highPcodeOperations", JsonValue::Array{object({{"largeGraph", true}})});
    presentation.object().insert_or_assign(
        "highPcodeLocalVariables", JsonValue::Array{object({{"name", "local"}})});
    presentation.object().insert_or_assign(
        "sourceLocalTypes", JsonValue::Array{object({{"typeId", "type.int4"}})});
    auto fallback_signature = signature;
    fallback_signature.return_type = core::DataTypeId{"type.fallback"};
    const std::vector<source::GeneratedFunctionCalleeDependency> dependencies{
        {"callee-1", "callee", "ns", "ns::callee", "ns/callee.h"}};

    const auto restored = source::GeneratedFunctionArtifact::from_source_text_json(
        presentation, fallback_signature, dependencies);

    EXPECT_TRUE(restored.c_linkage);
    EXPECT_FALSE(restored.high_pcode_complete);
    EXPECT_EQ(restored.source,
              "extern \"C\" int exported_api(int native_parameter) { return native_parameter; }");
    ASSERT_TRUE(restored.signature.has_value());
    EXPECT_EQ(restored.signature->return_type, core::DataTypeId{"type.native_return"});
    ASSERT_EQ(restored.signature->parameters.size(), 1U);
    EXPECT_EQ(restored.signature->parameters.front().name, "native_parameter");
    EXPECT_EQ(restored.signature->parameters.front().type, core::DataTypeId{"type.native_parameter"});
    ASSERT_EQ(restored.callee_dependencies.size(), 1U);
    EXPECT_EQ(restored.callee_dependencies.front().function_id, "callee-1");
    ASSERT_EQ(restored.high_pcode_local_variables.size(), 1U);
    ASSERT_EQ(restored.source_local_types.size(), 1U);
    ASSERT_EQ(restored.globals.size(), 1U);
    EXPECT_EQ(restored.globals.front().type_id, "type.undefined4");
    EXPECT_EQ(restored.globals.front().size, 4U);
    ASSERT_EQ(restored.imported_function_calls.size(), 1U);
    EXPECT_EQ(restored.imported_function_calls.front().call_name, "api::consume");
    EXPECT_TRUE(restored.imported_function_calls.front().exact_direct_call);
    EXPECT_EQ(restored.imported_function_calls.front().return_pointer_type, "void_t**");
    EXPECT_EQ(restored.imported_function_calls.front().return_type_id, "type.example.pointer");
    EXPECT_EQ(restored.imported_function_calls.front().pointer_width_scalar_parameters,
              (std::vector<bool>{true, false}));
    EXPECT_TRUE(restored.high_pcode_operations.empty());
}

/// Ensures cached source from an older generation schema is never treated as current after source-rule changes.
TEST(RuntimeRpcGeneratedFunctionArtifact, DetectsStalePresentationSchema) {
    const auto stale = object({{"schemaVersion",
                                source::GeneratedFunctionArtifact::presentation_schema_version - 1},
                               {"source", "old generated source"}});
    const auto current = object({{"schemaVersion", source::GeneratedFunctionArtifact::presentation_schema_version},
                                 {"source", "current generated source"}});

    EXPECT_FALSE(source::GeneratedFunctionArtifact::has_current_presentation_schema(stale));
    EXPECT_TRUE(source::GeneratedFunctionArtifact::has_current_presentation_schema(current));
    EXPECT_FALSE(source::GeneratedFunctionArtifact::has_current_presentation_schema(JsonValue{"not an object"}));
}

/// Verifies a cold RPC source build restores saved native provenance instead of requiring a decompiler result.
TEST(RuntimeRpcGeneratedFunctionArtifact, RebuildsSourceMapsAndHighPcodeFromDurableNativeProvenance) {
    const core::AddressSpaceId ram{"ram"};
    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{"durable-native-function"}, core::Address{ram, 0x140001000U}};
    function.name = "durable_native_function";
    const auto durable_input = object(
        {{"version", std::int64_t{2}},
         {"cSource", "int FUN_140001000(void) { return 7; }"},
         {"hasHiddenReturnParameter", false},
         {"hiddenReturnParameterName", ""},
         {"highPcode", "r0 = COPY r1\nRETURN r0"},
         {"markupNodes", JsonValue::Array{object({{"id", "10"},
                                                  {"element", "statement"},
                                                  {"content", "return 7;"},
                                                  {"selectable", true},
                                                  {"parentId", JsonValue{}},
                                                  {"statementId", "9"},
                                                  {"varnodeRef", JsonValue{}},
                                                  {"fieldOffset", JsonValue{}},
                                                  {"primaryOperationRef", JsonValue{}},
                                                  {"operationRefs", JsonValue::Array{}},
                                                  {"originatingAddresses", JsonValue::Array{}}})}},
         {"varnodes", JsonValue::Array{object({{"createIndex", std::int64_t{1}},
                                               {"space", "register"},
                                               {"offset", "4"},
                                               {"size", std::int64_t{4}},
                                               {"definingOp", "1"},
                                               {"name", "result"},
                                               {"clangNodeIds", JsonValue::Array{std::int64_t{9}}},
                                               {"referencedOperation", JsonValue{}},
                                               {"symbolIdentity", "durable-native-function.local.result"},
                                               {"symbolFirstUseAddress", "5368713220"}}),
                                       object({{"createIndex", std::int64_t{2}},
                                               {"space", "register"},
                                               {"offset", "8"},
                                               {"size", std::int64_t{4}},
                                               {"definingOp", JsonValue{}},
                                               {"name", "input"},
                                               {"clangNodeIds", JsonValue::Array{}},
                                               {"referencedOperation", JsonValue{}},
                                               {"symbolIdentity", ""},
                                               {"symbolFirstUseAddress", JsonValue{}}})}},
         {"pcodeOperations", JsonValue::Array{object({{"sequence", "1"},
                                                      {"opcode", "COPY"},
                                                      {"opcodeValue", std::int64_t{1}},
                                                      {"addressSpace", "ram"},
                                                      {"address", "5368713216"},
                                                      {"outputVarnode", std::int64_t{1}},
                                                      {"inputVarnodes", JsonValue::Array{std::int64_t{2}}},
                                                      {"clangNodeIds", JsonValue::Array{std::int64_t{9}}},
                                                      {"parentBlock", std::int64_t{0}},
                                                      {"phiInputs", JsonValue::Array{}},
                                                      {"memorySpace", JsonValue{}},
                                                      {"callTargetSpace", JsonValue{}},
                                                      {"callTargetAddress", JsonValue{}}})}},
         {"instructionProvenance", JsonValue::Array{object({{"addressSpace", "ram"},
                                                            {"address", "5368713216"},
                                                            {"length", std::int64_t{1}},
                                                            {"pcodeOperations", JsonValue::Array{"1"}},
                                                            {"clangNodeIds", JsonValue::Array{std::int64_t{9}}}})}},
         {"debugMappings", JsonValue::Array{object({{"address", "5368713216"},
                                                    {"length", std::int64_t{1}},
                                                    {"sourceAnchorId", "9"},
                                                    {"kind", "semantic"}})}},
         {"recoveredVariables",
          JsonValue::Array{
              object({{"id", "durable-native-function.local.result"},
                      {"nameState", "present"},
                      {"name", "result"},
                      {"typeState", "present"},
                      {"type", "type.int4"},
                      {"storageState", "present"},
                      {"storage",
                       JsonValue::Array{object({{"space", "register"}, {"offset", "4"}, {"size", std::int64_t{4}}})}},
                      {"liveRangesState", "empty"},
                      {"liveRanges", JsonValue::Array{}},
                      {"source", "native"},
                      {"isolated", true},
                      {"committed", false},
                      {"firstUseAddress", "5368713220"}})}},
         {"controlFlowBlocks",
          JsonValue::Array{object({{"id", std::int64_t{0}}, {"addressSpace", "ram"}, {"entryAddress", "5368713216"}})}},
         {"controlFlowEdges", JsonValue::Array{}}});
    const auto envelope = object({{"readRevision", std::int64_t{4}}, {"rpcBuildInput", durable_input}});
    const core::Decompilation unused_native_result;

    const auto artifact = build_named_function_artifact(function, unused_native_result, {}, &envelope);
    auto source_text_envelope = envelope;
    auto& source_text_input = source_text_envelope.object().at("rpcBuildInput").object();
    source_text_input["pcodeOperations"] = "graph evidence is not restored for source-only builds";
    source_text_input["instructionProvenance"] = "graph evidence is not restored for source-only builds";
    source_text_input["debugMappings"] = "graph evidence is not restored for source-only builds";
    source_text_input["controlFlowBlocks"] = "graph evidence is not restored for source-only builds";
    source_text_input["controlFlowEdges"] = "graph evidence is not restored for source-only builds";
    source_text_input["highPcode"] = "graph evidence is not restored for source-only builds";
    const auto source_only = build_named_function_artifact(function, unused_native_result, {}, &source_text_envelope,
                                                           {}, {}, {}, {}, {},
                                                           source::GeneratedFunctionArtifactBuildMode::source_text);

    EXPECT_NE(artifact.source.find("durable_native_function"), std::string::npos);
    ASSERT_EQ(artifact.high_pcode_operations.size(), 1U);
    ASSERT_EQ(artifact.high_pcode_values.size(), 2U);
    ASSERT_EQ(artifact.high_pcode_instructions.size(), 1U);
    ASSERT_EQ(artifact.instruction_mappings.size(), 1U);
    ASSERT_EQ(artifact.local_symbol_bindings.size(), 1U);
    EXPECT_EQ(artifact.local_symbol_bindings.begin()->second.name, "result");
    // A source-only rebuild must retain the exact CALL output storage and callee identity
    // without restoring the debugger graph. Otherwise weak-void call adapters lose their evidence.
    auto call_envelope = envelope;
    auto& call_input = call_envelope.object().at("rpcBuildInput").object();
    auto call = call_input.at("pcodeOperations").array().front();
    call.object()["opcode"] = "CALL";
    call.object()["callTargetSpace"] = "ram";
    call.object()["callTargetAddress"] = "5368717312";
    call_input["pcodeOperations"] = JsonValue::Array{std::move(call)};
    const auto restored_call = source::GeneratedFunctionArtifactBuilder::restore_from_durable(
        function, call_envelope, source::GeneratedFunctionArtifactBuildMode::source_text);
    ASSERT_EQ(restored_call.pcode_provenance.size(), 1U);
    const auto& operation = restored_call.pcode_provenance.front();
    EXPECT_EQ(operation.opcode, "CALL");
    ASSERT_TRUE(operation.call_target_address);
    EXPECT_EQ(*operation.call_target_address, 5368717312ULL);
    ASSERT_TRUE(operation.call_target_space);
    EXPECT_EQ(*operation.call_target_space, "ram");
    ASSERT_TRUE(operation.output_varnode);
    EXPECT_EQ(*operation.output_varnode, 1U);
    ASSERT_EQ(restored_call.varnode_provenance.size(), 2U);
    EXPECT_EQ(restored_call.varnode_provenance.front().space, "register");
    EXPECT_EQ(restored_call.varnode_provenance.front().size, 4U);
    EXPECT_TRUE(restored_call.high_control_flow_blocks.empty());

    EXPECT_EQ(source_only.source, artifact.source);
    EXPECT_FALSE(source_only.high_pcode_complete);
    EXPECT_TRUE(source_only.high_pcode.empty());
    EXPECT_TRUE(source_only.high_pcode_operations.empty());
    EXPECT_TRUE(source_only.high_pcode_values.empty());
    EXPECT_TRUE(source_only.high_pcode_instructions.empty());
    EXPECT_TRUE(source_only.high_control_flow_blocks.empty());
    EXPECT_TRUE(source_only.local_symbol_bindings.empty());
}

TEST(RuntimeRpcGeneratedFunctionArtifact, RepairsObservedVoidResultInColdSourceOnlyBuild) {
    const core::AddressSpaceId ram{"ram"};
    core::FunctionSnapshot caller;
    caller.key = {core::EntityId{"FUN_140001000"}, core::Address{ram, 0x140001000U}};
    caller.name = "caller";
    core::FunctionSnapshot callee;
    callee.key = {core::EntityId{"FUN_140001100"}, core::Address{ram, 0x140001100U}};
    callee.name = "target";
    core::FunctionSignature signature;
    signature.source = "generated_source";
    signature.return_type = core::DataTypeId{"void_t"};
    callee.signature = signature;
    core::Decompilation native;
    native.function = caller.key;
    native.read_revision = core::Revision{4U};
    native.status = core::DecompilationStatus::complete;
    native.c_source = "void caller() {\n  uint8 result;\n"
                      "  result = target(1,2);\n  target(1,2);\n}";
    core::DecompilationVarnodeProvenance result;
    result.create_index = 1U;
    result.space = "register";
    result.offset = 0U;
    result.size = 8U;
    result.high_variable_name = "result";
    native.varnode_provenance.push_back(result);
    core::DecompilationPcodeOperationProvenance call;
    call.opcode = "CALL";
    call.sequence = 1U;
    call.address_space = "ram";
    call.address = 0x140001010U;
    call.output_varnode = 1U;
    call.call_target_space = "ram";
    call.call_target_address = callee.key.entry.offset;
    native.pcode_provenance.push_back(call);
    const auto serialized = decompilation_index::DecompilationSnapshotBuilder::rpc_build_input(native);
    const auto envelope = object({{"readRevision", std::int64_t{4}},
                                  {"rpcBuildInput", JsonValue::parse(serialized)}});
    const std::array callees{callee};
    const auto build = [&](const JsonValue* persisted) {
        return build_named_function_artifact(
            caller, native, {}, persisted, {}, {}, callees, {}, {},
            source::GeneratedFunctionArtifactBuildMode::source_text, {}, {}, {}, {}, {}, {}, {}, {}, true);
    };
    const auto live = build(nullptr);
    const auto cold = build(&envelope);
    EXPECT_EQ(live.source, cold.source);
    EXPECT_NE(cold.source.find("::re::register_result_cast<decltype(result)>"), std::string::npos) << cold.source;
    EXPECT_NE(cold.source.find("reinterpret_cast<::std::uint64_t (*)(...)>"), std::string::npos) << cold.source;
    EXPECT_NE(cold.source.find("reinterpret_cast<void_t (*)(...)>"), std::string::npos) << cold.source;
    EXPECT_FALSE(cold.high_pcode_complete);
}

/// Verifies the production durable serializer and RPC decoder preserve full operation and CFG provenance.
TEST(RuntimeRpcGeneratedFunctionArtifact, DurableNativeProvenanceSerializerRoundTripsBuilderInputs) {
    const core::AddressSpaceId ram{"ram"};
    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{"durable-provenance-roundtrip"}, core::Address{ram, 0x140001000U}};
    core::Decompilation native;
    native.function = function.key;
    native.read_revision = core::Revision{17U};
    native.status = core::DecompilationStatus::complete;
    native.has_hidden_return_parameter = true;
    native.hidden_return_parameter_name = "rethidden";
    native.c_source = "int FUN_140001000(void) { return 1; }";
    native.high_pcode = "r0 = COPY r1";
    core::DecompilationMarkupNode markup;
    markup.id = 7U;
    markup.element = "statement";
    markup.content = "return 1;";
    markup.selectable = true;
    markup.statement_id = 6U;
    markup.operation_refs = {3U, 4U};
    markup.originating_addresses = {0x140001000U};
    native.markup_nodes.push_back(markup);
    core::DecompilationPcodeOperationProvenance operation;
    operation.sequence = 3U;
    operation.opcode = "MULTIEQUAL";
    operation.opcode_value = 15U;
    operation.address_space = "ram";
    operation.address = 0x140001000U;
    operation.output_varnode = 1U;
    operation.input_varnodes = {2U, 3U};
    operation.clang_node_ids = {7U};
    operation.parent_block = 1U;
    operation.phi_inputs.push_back(core::DecompilationPhiInputProvenance{
        .operand_ordinal = 0U, .predecessor_block = 0U, .predecessor_outgoing_ordinal = 1U, .incoming_ordinal = 0U});
    operation.memory_space = "ram";
    native.pcode_provenance.push_back(operation);
    core::DecompilationVarnodeProvenance varnode;
    varnode.create_index = 1U;
    varnode.space = "register";
    varnode.offset = std::numeric_limits<std::uint64_t>::max();
    varnode.size = 8U;
    varnode.defining_op = 3U;
    varnode.high_variable_name = "wide_value";
    varnode.clang_node_ids = {7U};
    varnode.referenced_operation = 4U;
    varnode.stable_symbol_identity = "durable-provenance-roundtrip.local.wide_value";
    varnode.symbol_first_use_address = std::numeric_limits<std::uint64_t>::max() - 1U;
    native.varnode_provenance.push_back(varnode);
    native.instruction_provenance.push_back(core::DecompilationInstructionProvenance{
        .address_space = "ram", .address = 0x140001000U, .length = 4U, .pcode_operations = {3U},
        .clang_node_ids = {7U}});
    native.debug_instruction_mappings.push_back(core::DecompilationDebugInstructionMapping{
        .address = 0x140001000U, .length = 4U, .source_anchor_id = 6U,
        .kind = core::DecompilationDebugMappingKind::coverage});
    native.high_control_flow_blocks.push_back(core::DecompilationHighControlFlowBlock{
        .id = 1U, .address_space = "ram", .entry_address = 0x140001000U});
    core::DecompilationHighControlFlowEdge edge;
    edge.source_block = 0U;
    edge.target_block = 1U;
    edge.back_edge = true;
    edge.loop_edge = true;
    edge.irreducible = true;
    edge.goto_edge = true;
    edge.loop_exit = true;
    edge.default_switch = true;
    edge.condition_state = core::DecompilationHighControlFlowConditionState::cbranch;
    edge.branch_condition_value = 9U;
    edge.native_true_edge = false;
    edge.condition_boolean_flip = true;
    edge.fallthrough_when_true = false;
    native.high_control_flow_edges.push_back(edge);

    const auto serialized_input = decompilation_index::DecompilationSnapshotBuilder::rpc_build_input(native);
    const auto envelope = object({{"readRevision", std::int64_t{17}},
                                  {"rpcBuildInput", JsonValue::parse(serialized_input)}});
    const auto restored = source::GeneratedFunctionArtifactBuilder::restore_from_durable(function, envelope);

    EXPECT_TRUE(restored.has_hidden_return_parameter);
    EXPECT_EQ(restored.hidden_return_parameter_name, "rethidden");
    ASSERT_EQ(restored.markup_nodes.size(), 1U);
    EXPECT_EQ(restored.markup_nodes.front().operation_refs, markup.operation_refs);
    ASSERT_EQ(restored.pcode_provenance.size(), 1U);
    EXPECT_EQ(restored.pcode_provenance.front().phi_inputs, operation.phi_inputs);
    EXPECT_EQ(restored.pcode_provenance.front().memory_space, operation.memory_space);
    ASSERT_EQ(restored.varnode_provenance.size(), 1U);
    EXPECT_EQ(restored.varnode_provenance.front().offset, varnode.offset);
    EXPECT_EQ(restored.varnode_provenance.front().symbol_first_use_address, varnode.symbol_first_use_address);
    EXPECT_EQ(restored.debug_instruction_mappings.front().kind, core::DecompilationDebugMappingKind::coverage);
    EXPECT_EQ(restored.high_control_flow_edges.front(), edge);
}

/// Ensures a known project name is retained in generated C even when no analyzed signature is available.
TEST(RuntimeRpcGeneratedFunctionArtifact, UsesCanonicalNameWithoutProjectSignature) {
    const core::AddressSpaceId ram{"ram"};
    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{"named-unknown-signature"}, core::Address{ram, 0x140002AB4U}};
    function.name = "known_function_name";

    core::Decompilation decompilation;
    decompilation.function = function.key;
    decompilation.c_source = "void FUN_140002AB4()\n{\n  return;\n}\n";

    const auto artifact = build_named_function_artifact(function, decompilation);

    EXPECT_NE(artifact.source.find("void known_function_name()"), std::string::npos) << artifact.source;
    EXPECT_EQ(artifact.source.find("FUN_140002AB4"), std::string::npos) << artifact.source;
}

/// Ensures a semantic project name replaces the generated entry label when native parameters wrap across lines.
TEST(RuntimeRpcGeneratedFunctionArtifact, UsesCanonicalNameInMultilineDeclaration) {
    const core::AddressSpaceId ram{"ram"};
    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{"eight-argument-caller"}, core::Address{ram, 0x140001BF0U}};
    function.name = "snapshot_eight_argument_caller";

    core::Decompilation decompilation;
    decompilation.function = function.key;
    decompilation.c_source =
        "uint4 __cdecl\nFUN_140001BF0(uint4 param_1, uint4 param_2,\n             uint4 param_3)\n{\n  return param_1;\n}\n";

    const auto artifact = build_named_function_artifact(function, decompilation);

    EXPECT_NE(artifact.source.find("snapshot_eight_argument_caller("), std::string::npos) << artifact.source;
    EXPECT_EQ(artifact.source.find("FUN_140001BF0("), std::string::npos) << artifact.source;
}

/// Ensures class-scoped operator spellings become legal namespace-scoped generated function identifiers.
TEST(RuntimeRpcGeneratedFunctionArtifact, SanitizesCanonicalCallOperatorName) {
    const core::AddressSpaceId ram{"ram"};
    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{"lambda-call-operator"}, core::Address{ram, 0x140003044U}};
    function.name = "<lambda_fixture>::operator()";

    core::Decompilation decompilation;
    decompilation.function = function.key;
    decompilation.c_source = "void <lambda_fixture>::operator()(undefined8 *param_1)\n{\n  return;\n}\n";

    const auto artifact = build_named_function_artifact(function, decompilation);

    const auto emitted_operator = source::TypeRendering::source_function_identifier("operator()");
    EXPECT_NE(artifact.source.find("void " + emitted_operator + "(undefined8 *param_1)"), std::string::npos)
        << artifact.source;
    EXPECT_EQ(artifact.source.find("<lambda_fixture>"), std::string::npos) << artifact.source;
    EXPECT_EQ(artifact.source.find("operator()"), std::string::npos) << artifact.source;
}

/// Ensures MSVC backtick-quoted scoped globals use their generated declaration and include.
TEST(RuntimeRpcGeneratedFunctionArtifact, SanitizesScopedMsvcGlobalNames) {
    const core::AddressSpaceId ram{"ram"};
    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{"scoped-msvc-global"}, core::Address{ram, 0x140003055U}};
    function.name = "scoped_msvc_global_fixture";

    core::Decompilation decompilation;
    decompilation.function = function.key;
    decompilation.c_source = "void scoped_msvc_global_fixture(void) { "
                             "(void)engine::Asset::`vftable'; }\n";

    const auto render_namespace = [](std::string_view name_space) {
        return name_space == "engine::Asset" ? std::string{"engine::Asset_"} : std::string{name_space};
    };
    const auto artifact = build_named_function_artifact(
        function, decompilation, {}, nullptr, {}, {}, {}, {}, {},
        source::GeneratedFunctionArtifactBuildMode::complete, render_namespace);

    EXPECT_EQ(artifact.source.find("#include \"globals/default.h\""), std::string::npos) << artifact.source;
    EXPECT_NE(artifact.source.find("engine::Asset_::vftable"), std::string::npos) << artifact.source;
    EXPECT_EQ(artifact.source.find("engine::Asset::vftable"), std::string::npos) << artifact.source;
    EXPECT_EQ(artifact.source.find("engine::Asset::`vftable'"), std::string::npos) << artifact.source;
}

/// Verifies an inter-function tail branch is reported as a callee while a branch inside the current body is not.
TEST(RuntimeRpcFunctionReport, ReportsCrossFunctionTailBranchesAsCallees) {
    ScopedRpcProject project;
    ASSERT_TRUE(project.facade());

    const core::AddressSpaceId ram{"ram"};
    core::FunctionSnapshot caller;
    caller.key = core::FunctionKey{core::EntityId{"report-tail-branch-caller"}, core::Address{ram, 0x1000U}};
    caller.name = "__acrt_AppPolicyGetProcessTerminationMethodInternal";
    caller.body.add(core::AddressRange{caller.key.entry, caller.key.entry});
    caller.instruction_starts.push_back(caller.key.entry.offset);

    core::FunctionSnapshot callee;
    callee.key = core::FunctionKey{core::EntityId{"report-tail-branch-callee"}, core::Address{ram, 0x2000U}};
    callee.name = "_guard_dispatch_icall";
    std::vector<core::FunctionSnapshot> functions{caller, callee};

    core::Instruction branch;
    branch.key = core::InstructionKey{core::EntityId{"report-tail-branch-instruction"}, caller.key.entry};
    branch.length = 5U;
    branch.mnemonic = "JMP";
    branch.assembly = "0x2000";
    branch.flow.kind = core::FlowKind::branch;
    branch.flow.target = callee.key.entry;
    std::vector<core::Instruction> instructions{branch};
    const std::vector<std::vector<std::size_t>> function_instruction_indices{{0U}, {}};
    const std::string image_id{"report-tail-branch-image"};
    const std::uint64_t listing_version{};
    const std::string project_id{"report-tail-branch-project"};
    std::map<std::string, std::pair<std::string, std::string>> variable_renames;
    std::map<std::string, std::string> parameter_symbol_names;
    std::uint64_t source_revision{};

    // Resolve only the two stable fixture identities requested or reached by this report.
    const auto find_function = [&functions](std::string_view requested_id) -> const core::FunctionSnapshot& {
        const auto found = std::ranges::find_if(functions, [requested_id](const auto& function) {
            return function.key.entity.value() == requested_id;
        });
        if (found == functions.end())
            throw std::out_of_range("Unknown report fixture function");
        return *found;
    };
    // Keep relationship links deterministic by using the same uppercase hexadecimal form as production reports.
    const auto address_string = [](const core::Address& address) {
        return std::format("0x{:X}", address.offset);
    };
    rpc_service::FunctionRpcContext context{
        .functions = functions,
        .instructions = instructions,
        .function_instruction_indices = function_instruction_indices,
        .image_id = image_id,
        .listing_version = listing_version,
        .facade = project.facade(),
        .find_function = find_function,
        // A stable minimal signature lets this test focus on caller/callee relationship rendering.
        .function_metadata = [](const core::FunctionSnapshot& function,
                                std::shared_ptr<const core::contracts::IProjectQuery>,
                                std::span<const core::Instruction>) {
            return object({{"signature", "void " + function.name + "(void)"}});
        },
        .address_string = address_string,
        .project_id = project_id,
        .variable_renames = variable_renames,
        .parameter_symbol_names = parameter_symbol_names,
        .source_revision = source_revision,
        // A minimal source body keeps decompilation output from obscuring the relationship assertions.
        .generated_source = [](const core::FunctionSnapshot& function, bool& cache_hit,
                               std::span<const core::Instruction>,
                               std::shared_ptr<const core::contracts::IProjectQuery>) {
            cache_hit = false;
            return rpc_service::GeneratedFunctionSourceArtifact{
                .source = "void " + function.name + "(void)\n{\n  return;\n}\n",
                .signature = function.signature};
        },
    };
    rpc_service::FunctionRpcService endpoint{std::move(context)};
    // Restrict the export to the caller so the target must be linked as a relationship instead of another report.
    const auto generate_caller_report = [&endpoint, &functions] {
        return endpoint.function_reports_generate(
            object({{"functionIds", JsonValue::Array{JsonValue{functions.front().key.entity.value()}}}}));
    };
    const std::string callee_link{"- [FUN_2000.md](FUN_2000.md)"};

    const auto tail_branch = generate_caller_report();
    ASSERT_EQ(tail_branch.at("generatedFunctionCount").integer(), 1);
    const auto& tail_branch_markdown = tail_branch.at("reports").array().front().at("markdown").string();
    EXPECT_NE(tail_branch_markdown.find(callee_link), std::string::npos) << tail_branch_markdown;
    EXPECT_NE(tail_branch_markdown.find("_guard_dispatch_icall"), std::string::npos) << tail_branch_markdown;

    // Overlapping function bodies identify this same destination as local flow, so it must not become a call edge.
    functions.front().body.add(core::AddressRange{caller.key.entry, callee.key.entry});
    const auto in_body_branch = generate_caller_report();
    EXPECT_EQ(in_body_branch.at("reports").array().front().at("markdown").string().find(callee_link),
              std::string::npos);

    // Ordinary decoded CALL flow remains a callee relationship independent of body overlap.
    instructions.front().flow.kind = core::FlowKind::call;
    const auto direct_call = generate_caller_report();
    EXPECT_NE(direct_call.at("reports").array().front().at("markdown").string().find(callee_link), std::string::npos);
}

/// Ensures a synthetic snapshot label does not erase a semantic name already present in native output.
TEST(RuntimeRpcGeneratedFunctionArtifact, RetainsNativeNameWhenSnapshotHasOnlyAddressFallback) {
    const core::AddressSpaceId ram{"ram"};
    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{"native-named-function"}, core::Address{ram, 0x140002AB4U}};
    function.name = "FUN_140002AB4";

    core::Decompilation decompilation;
    decompilation.function = function.key;
    decompilation.c_source = "void native_symbol_name()\n{\n  return;\n}\n";

    const auto artifact = build_named_function_artifact(function, decompilation);

    EXPECT_NE(artifact.source.find("void native_symbol_name()"), std::string::npos) << artifact.source;
    EXPECT_EQ(artifact.source.find("FUN_140002AB4()"), std::string::npos) << artifact.source;
}
} // namespace
} // namespace recode::runtime::rpc::tests
