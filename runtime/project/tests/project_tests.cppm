// Module purpose: This module verifies project-session loading, analysis, mutation, and lifecycle behavior so event
// history and owned resources remain consistent.
module;

#include <gtest/gtest.h>

export module recode.runtime.project.tests;

import recode.core;
import recode.runtime.api.project;
import recode.runtime.event_bus;
import recode.runtime.event_store.log;
import recode.runtime.project.config;
import recode.runtime.project.state;
import recode.runtime.project.session;
import recode.runtime.project.analysis.legacy_analysis_adapter;
import recode.runtime.project.runtime_core;
import recode.runtime.decompilation_index.index;
import recode.runtime.decompilation_index.snapshot;
import recode.runtime.task_queue.sqlite_store;
import recode.runtime.storage.sqlite_connection;
import recode.runtime.workers.task;
import recode.runtime.analysis.read_set_currentness;
import recode.runtime.workers.pool;
import recode.observability.telemetry;
import analyzer;
import std;

namespace recode::runtime::project::tests {
namespace {

namespace telemetry = recode::observability::telemetry;
namespace storage = recode::runtime::storage;

/// Creates a deterministic copy-on-test project path under the platform temp directory.
[[nodiscard]] std::filesystem::path test_directory() {
    const auto path = std::filesystem::temp_directory_path() / "recode-end-to-end-project";
    std::error_code error;
    std::filesystem::remove_all(path, error);
    std::filesystem::create_directories(path, error);
    return path;
}

/// Replaces fixture placeholders with the exact source identity required by promoted legacy read-set validation.
/// @param config Project configuration whose primary artifact names the fixture path and stores its content identity.
/// @throws std::runtime_error when the fixture cannot be read completely.
void set_primary_test_artifact_identity(recode::runtime::project::ProjectConfig& config) {
    std::ifstream input{config.primary_artifact.locator, std::ios::binary};
    // A complete-profile publication must never use placeholder artifact metadata as its immutable read identity.
    if (!input)
        throw std::runtime_error("Could not open the primary test artifact for identity calculation");
    const std::vector<char> source{std::istreambuf_iterator<char>{input}, std::istreambuf_iterator<char>{}};
    // A partial fixture read would make both the stored size and digest falsely authoritative.
    if (input.bad())
        throw std::runtime_error("Could not read the primary test artifact completely");
    std::vector<std::uint8_t> bytes;
    bytes.reserve(source.size());
    for (const char value : source)
        bytes.push_back(static_cast<std::uint8_t>(static_cast<unsigned char>(value)));
    config.primary_artifact.byte_size = static_cast<std::uint64_t>(bytes.size());
    config.primary_artifact.sha256 = core::sha256_digest_hex(std::span<const std::uint8_t>{bytes});
}

/// Registers bounded test-only function source layouts so project-session coordinators can discover physical files.
[[nodiscard]] core::Result<core::Revision> prepare_test_function_source_layouts(
    ProjectSession& session, std::span<const core::FunctionSnapshot> functions, core::Revision expected_revision) {
    std::vector<core::GeneratedSourceFile> files;
    files.reserve(functions.size() * 2U);
    for (const auto& function : functions) {
        const auto identity = function.key.entity.value();
        const auto token = core::sha256_digest_hex(identity);
        core::GeneratedSourceFile header;
        header.id = "test-function-header:" + token + ".h";
        header.relative_path = "functions/test/" + token + ".h";
        header.kind = core::GeneratedSourceFileKind::header;
        header.members.push_back({core::GeneratedSourceEntityKind::function, identity,
                                  core::GeneratedSourceEntityRole::declaration});
        files.push_back(std::move(header));

        core::GeneratedSourceFile implementation;
        implementation.id = "test-function-implementation:" + token + ".cpp";
        implementation.relative_path = "functions/test/" + token + ".cpp";
        implementation.kind = core::GeneratedSourceFileKind::implementation;
        implementation.members.push_back({core::GeneratedSourceEntityKind::function, identity,
                                          core::GeneratedSourceEntityRole::definition});
        files.push_back(std::move(implementation));
    }
    if (files.empty())
        return expected_revision;
    return session.mutate_generated_source_files(std::move(files), {}, expected_revision, false);
}

/// Waits until the committed-event analysis drain has returned the project to a stable idle state.
/// @param facade Project exposing its synchronized lifecycle snapshot.
/// @param workers Runtime pool whose queued and deferred lanes can still contain automatic analysis work.
/// @param timeout Maximum time to wait before reporting that automatic analysis did not quiesce.
/// @param stable_idle Required uninterrupted idle interval that covers the worker dequeue/status transition.
/// @return Whether the project stayed ready with both worker queues empty for the requested interval.
[[nodiscard]] bool wait_for_project_analysis_quiescence(
    const recode::runtime::api::ProjectFacade& facade,
    const std::shared_ptr<recode::runtime::workers::WorkerPool>& workers, std::chrono::milliseconds timeout,
    std::chrono::milliseconds stable_idle) {
    const auto deadline = std::chrono::steady_clock::now() + timeout;
    auto idle_since = std::chrono::steady_clock::time_point{};
    while (std::chrono::steady_clock::now() < deadline) {
        const auto now = std::chrono::steady_clock::now();
        const auto ready = facade.state().status == recode::runtime::project::ProjectStatus::ready;
        const auto no_queued_work = workers->queued() == 0U && workers->deferred() == 0U;
        if (ready && no_queued_work) {
            // A just-dequeued automatic job is absent from both queues, so require a quiet interval after status settles.
            if (idle_since == std::chrono::steady_clock::time_point{})
                idle_since = now;
            if (now - idle_since >= stable_idle)
                return true;
        } else {
            idle_since = {};
        }
        std::this_thread::sleep_for(std::chrono::milliseconds{10});
    }
    return false;
}

/// Reads the complete committed event history through the production append-only log reader.
/// @param config Project configuration whose event file is being inspected.
/// @return Ordered event envelopes or the first recovery/read diagnostic.
[[nodiscard]] core::Result<std::vector<core::events::EventEnvelope>>
read_project_event_history(const recode::runtime::project::ProjectConfig& config) {
    auto opened = recode::runtime::event_store::AppendOnlyLog::open(config.directory / "events.log");
    if (!opened)
        return std::unexpected(opened.error());
    auto history = (*opened)->read(config.id, core::Revision{1});
    (*opened)->close();
    if (!history)
        return std::unexpected(history.error());
    return std::move(history->events);
}

/// Verifies namespace identity survives rename and that its released spelling can belong to a different identity.
TEST(ProjectRuntimeTest, RenamedNamespaceKeepsTypeIdentityWhileItsOldPathIsReused) {
    ProjectConfig config;
    config.id = core::ProjectId{"namespace-identity-path-reuse-project"};
    config.directory = std::filesystem::temp_directory_path() /
                       ("recode-namespace-identity-path-reuse-" +
                        std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    config.automatic_analysis_enabled = false;
    config.defer_task_dispatch_until_callbacks_registered = true;
    std::error_code filesystem_error;
    std::filesystem::remove_all(config.directory, filesystem_error);
    ASSERT_FALSE(filesystem_error) << filesystem_error.message();

    auto workers = std::make_shared<recode::runtime::workers::WorkerPool>(
        recode::runtime::workers::WorkerPoolConfig{2U, 32U});
    auto opened = ProjectSession::open(config, workers, std::make_shared<recode::runtime::event_bus::EventBus>());
    ASSERT_TRUE(opened) << (opened ? "" : opened.error().message);
    auto session = std::move(*opened);

    const auto original_namespace = session->create_namespace("engine");
    ASSERT_TRUE(original_namespace) << (original_namespace ? "" : original_namespace.error().message);
    EXPECT_EQ(original_namespace->id.value().find("engine"), std::string::npos);
    core::DataTypeDescriptor original_type;
    original_type.id = "type.original-engine-entity";
    original_type.name = "Entity";
    original_type.kind = core::DataTypeKind::structure;
    original_type.size = 4U;
    original_type.alignment = 4U;
    original_type.namespace_name = "engine";
    original_type.namespace_id = original_namespace->id;
    const auto original_type_saved = session->upsert_data_type(original_type);
    ASSERT_TRUE(original_type_saved) << (original_type_saved ? "" : original_type_saved.error().message);
    const auto nested_namespace = session->create_namespace("engine::types");
    ASSERT_TRUE(nested_namespace) << (nested_namespace ? "" : nested_namespace.error().message);
    core::DataTypeDescriptor nested_type = original_type;
    nested_type.id = "type.original-engine-nested-entity";
    nested_type.namespace_name = "engine::types";
    nested_type.namespace_id = nested_namespace->id;
    const auto nested_type_saved = session->upsert_data_type(nested_type);
    ASSERT_TRUE(nested_type_saved) << (nested_type_saved ? "" : nested_type_saved.error().message);
    const auto nested_namespace_id = session->query()->namespace_id_by_current_path_checked("engine::types");
    ASSERT_TRUE(nested_namespace_id);
    ASSERT_TRUE(nested_namespace_id->has_value());
    EXPECT_EQ(nested_namespace->id, nested_namespace_id->value());
    const auto namespace_subtree = session->query()->namespace_ids_in_current_subtree_checked("engine");
    ASSERT_TRUE(namespace_subtree);
    EXPECT_TRUE(std::ranges::contains(*namespace_subtree, original_namespace->id));
    EXPECT_TRUE(std::ranges::contains(*namespace_subtree, nested_namespace_id->value()));
    const auto type_family_revision_before_rename =
        session->query()->project_model_family_revision(core::contracts::ProjectModelFamily::types);
    ASSERT_TRUE(type_family_revision_before_rename);

    core::SourceMaterializationNamespaceRenameRefreshPlan rename_plan;
    rename_plan.namespace_id = original_namespace->id;
    rename_plan.rename = {"engine", "eng", false};
    rename_plan.project_revision = session->query()->current_revision().value;
    rename_plan.refresh.coverage = core::SourceDependencyCoverage::complete;
    for (const auto& affected_namespace_id : *namespace_subtree)
        rename_plan.refresh.dependency_seeds.push_back(
            {core::SourceDependencyEntityKind::namespace_id, affected_namespace_id.value(), {}});
    auto stale_rename_plan = rename_plan;
    ++stale_rename_plan.project_revision;
    const auto stale_rename = session->rename_namespace(stale_rename_plan);
    ASSERT_FALSE(stale_rename);
    EXPECT_EQ(stale_rename.error().code, core::DiagnosticCode::conflict);
    const auto renamed = session->rename_namespace(rename_plan);
    ASSERT_TRUE(renamed) << (renamed ? "" : renamed.error().message);
    const auto type_family_revision_after_rename =
        session->query()->project_model_family_revision(core::contracts::ProjectModelFamily::types);
    ASSERT_TRUE(type_family_revision_after_rename);
    EXPECT_GT(*type_family_revision_after_rename, *type_family_revision_before_rename);
    session->close();
    session.reset();
    auto reopened = ProjectSession::open(config, workers, std::make_shared<recode::runtime::event_bus::EventBus>());
    ASSERT_TRUE(reopened) << (reopened ? "" : reopened.error().message);
    session = std::move(*reopened);
    const auto renamed_path_owner = session->query()->namespace_id_by_current_path_checked("eng");
    ASSERT_TRUE(renamed_path_owner);
    ASSERT_TRUE(renamed_path_owner->has_value());
    EXPECT_EQ(renamed_path_owner->value(), original_namespace->id);
    const auto reused_namespace = session->create_namespace("engine");
    ASSERT_TRUE(reused_namespace) << (reused_namespace ? "" : reused_namespace.error().message);
    EXPECT_NE(reused_namespace->id, original_namespace->id);

    const auto original_type_after_rename = session->query()->data_type(original_type.id);
    ASSERT_TRUE(original_type_after_rename);
    EXPECT_EQ(original_type_after_rename->namespace_id, original_namespace->id);
    EXPECT_EQ(original_type_after_rename->namespace_name, "eng");
    const auto nested_type_after_rename = session->query()->data_type(nested_type.id);
    ASSERT_TRUE(nested_type_after_rename);
    EXPECT_EQ(nested_type_after_rename->namespace_id, nested_namespace_id->value());
    EXPECT_EQ(nested_type_after_rename->namespace_name, "eng::types");

    core::DataTypeDescriptor reused_type;
    reused_type.id = "type.reused-engine-entity";
    reused_type.name = "Entity";
    reused_type.kind = core::DataTypeKind::structure;
    reused_type.size = 8U;
    reused_type.alignment = 8U;
    reused_type.namespace_name = "engine";
    const auto reused_type_saved = session->upsert_data_type(reused_type);
    ASSERT_TRUE(reused_type_saved) << (reused_type_saved ? "" : reused_type_saved.error().message);

    const auto reused_type_after_commit = session->query()->data_type(reused_type.id);
    ASSERT_TRUE(reused_type_after_commit);
    EXPECT_EQ(reused_type_after_commit->namespace_id, reused_namespace->id);
    EXPECT_EQ(reused_type_after_commit->namespace_name, "engine");

    const auto original_by_current_name = session->query()->data_type_by_name("eng", "Entity");
    ASSERT_TRUE(original_by_current_name) << (original_by_current_name ? "" : original_by_current_name.error().message);
    ASSERT_TRUE(original_by_current_name->has_value());
    EXPECT_EQ(original_by_current_name->value().id, original_type.id);
    const auto reused_by_current_name = session->query()->data_type_by_name("engine", "Entity");
    ASSERT_TRUE(reused_by_current_name) << (reused_by_current_name ? "" : reused_by_current_name.error().message);
    ASSERT_TRUE(reused_by_current_name->has_value());
    EXPECT_EQ(reused_by_current_name->value().id, reused_type.id);

    session->close();
    session.reset();
    workers->shutdown();
    std::filesystem::remove_all(config.directory, filesystem_error);
    EXPECT_FALSE(filesystem_error) << filesystem_error.message();
}

/// Verifies namespace creation flattens template punctuation in direct paths and imported entity namespaces.
TEST(ProjectRuntimeTest, NamespaceCreationSanitizesTemplatePunctuation) {
    ProjectConfig config;
    config.id = core::ProjectId{"namespace-sanitization-project"};
    config.directory = std::filesystem::temp_directory_path() /
                       ("recode-namespace-sanitization-" +
                        std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    config.automatic_analysis_enabled = false;
    config.defer_task_dispatch_until_callbacks_registered = true;
    std::error_code filesystem_error;
    std::filesystem::remove_all(config.directory, filesystem_error);
    ASSERT_FALSE(filesystem_error) << filesystem_error.message();

    auto workers = std::make_shared<recode::runtime::workers::WorkerPool>(
        recode::runtime::workers::WorkerPoolConfig{2U, 32U});
    auto opened = ProjectSession::open(config, workers, std::make_shared<recode::runtime::event_bus::EventBus>());
    ASSERT_TRUE(opened) << (opened ? "" : opened.error().message);
    auto session = std::move(*opened);

    const auto direct_namespace = session->create_namespace("ClassDataTypes::GASPrototype<GASBitmapData,GASEnvironment>");
    ASSERT_TRUE(direct_namespace) << (direct_namespace ? "" : direct_namespace.error().message);
    EXPECT_EQ(direct_namespace->name, "GASPrototype_GASBitmapData_GASEnvironment");
    const auto direct_path = session->query()->namespace_id_by_current_path_checked(
        "ClassDataTypes::GASPrototype_GASBitmapData_GASEnvironment");
    ASSERT_TRUE(direct_path);
    ASSERT_TRUE(direct_path->has_value());
    EXPECT_EQ(direct_path->value(), direct_namespace->id);

    core::DataTypeDescriptor imported_type;
    imported_type.id = "type.namespace-sanitization-import";
    imported_type.name = "SanitizedType";
    imported_type.kind = core::DataTypeKind::structure;
    imported_type.size = 4U;
    imported_type.alignment = 4U;
    imported_type.namespace_name = "Imported<GASBitmapData,GASEnvironment>";
    const auto type_saved = session->upsert_data_type(imported_type);
    ASSERT_TRUE(type_saved) << (type_saved ? "" : type_saved.error().message);
    const auto stored_type = session->query()->data_type(imported_type.id);
    ASSERT_TRUE(stored_type);
    EXPECT_EQ(stored_type->namespace_name, "Imported_GASBitmapData_GASEnvironment");

    session->close();
    session.reset();
    workers->shutdown();
    std::filesystem::remove_all(config.directory, filesystem_error);
    EXPECT_FALSE(filesystem_error) << filesystem_error.message();
}

/// Verifies reopening a project cannot reuse a committed type-batch correlation key for different event contents.
TEST(ProjectRuntimeTest, TypeBatchCorrelationDoesNotRepeatAfterProjectReopen) {
    ProjectConfig config;
    config.id = core::ProjectId{"type-batch-reopen-correlation-project"};
    config.directory = std::filesystem::temp_directory_path() /
                       ("recode-type-batch-reopen-correlation-" +
                        std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    config.automatic_analysis_enabled = false;
    config.defer_task_dispatch_until_callbacks_registered = true;
    std::error_code filesystem_error;
    std::filesystem::remove_all(config.directory, filesystem_error);
    ASSERT_FALSE(filesystem_error) << filesystem_error.message();

    auto workers = std::make_shared<recode::runtime::workers::WorkerPool>(
        recode::runtime::workers::WorkerPoolConfig{2U, 32U});
    auto opened = ProjectSession::open(config, workers, std::make_shared<recode::runtime::event_bus::EventBus>());
    ASSERT_TRUE(opened) << (opened ? "" : opened.error().message);
    auto session = std::move(*opened);

    core::DataTypeDescriptor type;
    type.id = "type.batch-reopen-correlation";
    type.name = "BatchBeforeReopen";
    type.kind = core::DataTypeKind::structure;
    type.size = 4U;
    type.alignment = 4U;
    const auto initial = session->upsert_data_type(type);
    ASSERT_TRUE(initial) << (initial ? "" : initial.error().message);

    session->close();
    session.reset();
    auto reopened = ProjectSession::open(config, workers, std::make_shared<recode::runtime::event_bus::EventBus>());
    ASSERT_TRUE(reopened) << (reopened ? "" : reopened.error().message);
    session = std::move(*reopened);

    for (const auto& name : {"BatchAfterReopen1", "BatchAfterReopen2"}) {
        auto current = session->query()->data_type(type.id);
        ASSERT_TRUE(current);
        current->name = name;
        const auto updated = session->upsert_data_type(std::move(*current));
        ASSERT_TRUE(updated) << (updated ? "" : updated.error().message);
    }
    const auto final_type = session->query()->data_type(type.id);
    ASSERT_TRUE(final_type);
    EXPECT_EQ(final_type->name, "BatchAfterReopen2");

    session->close();
    session.reset();
    workers->shutdown();
    std::filesystem::remove_all(config.directory, filesystem_error);
    EXPECT_FALSE(filesystem_error) << filesystem_error.message();
}

/// Verifies imported PDB prototypes, including the hidden receiver on `__thiscall` members, map to canonical types
/// without changing the project's intentional integer aliases or accepting incomplete signatures.
TEST(ProjectRuntimeTest, ImportedPdbFunctionSignatureConvertsSupportedTypesAndFailsClosed) {
    /// Builds the standard descriptors that the project seeds before analysis begins.
    const auto make_type = [](std::string id, std::string name, core::DataTypeKind kind, std::uint32_t size,
                              bool signed_value = false) {
        core::DataTypeDescriptor type;
        type.id = std::move(id);
        type.name = std::move(name);
        type.kind = kind;
        type.size = size;
        type.alignment = std::max<std::uint32_t>(size, 1U);
        type.signed_value = signed_value;
        return type;
    };
    const std::map<std::string, core::DataTypeDescriptor> known_types{
        {"type.void", make_type("type.void", "void_t", core::DataTypeKind::void_type, 0U)},
        {"type.int4", make_type("type.int4", "int4", core::DataTypeKind::signed_integer, 4U, true)},
        {"type.uint4", make_type("type.uint4", "uint4", core::DataTypeKind::unsigned_integer, 4U)},
        {"type.uint8", make_type("type.uint8", "uint8", core::DataTypeKind::unsigned_integer, 8U)},
    };
    recode::analyzer::Function imported;
    imported.signature_committed = true;
    imported.signature_source = recode::analyzer::SymbolSource::imported;
    imported.calling_convention = "__cdecl";
    imported.return_type = "void *";
    imported.no_return = false;
    imported.parameters = {recode::analyzer::FunctionParameter{"index", "unsigned long", "RCX", 0, 4U, false},
                           recode::analyzer::FunctionParameter{"value", "void*", "RDX", 0, 8U, false},
                           recode::analyzer::FunctionParameter{"name", "const wchar_t* const", "R8", 0, 8U, false}};

    const auto converted = recode::runtime::project::analysis::LegacyAnalysisAdapter::import_legacy_signature(
        imported, known_types, 8U, "windows-x64");
    ASSERT_TRUE(converted);
    ASSERT_EQ(converted->signature.parameters.size(), 3U);
    EXPECT_EQ(converted->signature.source, "pdb");
    EXPECT_EQ(converted->signature.calling_convention.name, "__cdecl");
    EXPECT_EQ(converted->signature.calling_convention.compiler_spec_id, "windows-x64");
    EXPECT_EQ(converted->signature.return_type, converted->signature.parameters[1].type);
    EXPECT_EQ(converted->signature.parameters[0].type.value(), "type.uint4");
    EXPECT_EQ(converted->signature.parameters[1].name, "value");
    const auto pointer = std::ranges::find_if(converted->synthesized_types, [](const auto& item) {
        return item.second.kind == core::DataTypeKind::pointer && item.second.element_type == "type.void";
    });
    ASSERT_NE(pointer, converted->synthesized_types.end());
    EXPECT_EQ(pointer->second.element_type, "type.void");
    EXPECT_EQ(pointer->second.size, 8U);
    const auto qualified_pointer_id = converted->signature.parameters[2].type.value();
    const auto qualified_pointer = converted->synthesized_types.find(qualified_pointer_id);
    ASSERT_NE(qualified_pointer, converted->synthesized_types.end());
    EXPECT_EQ(qualified_pointer->second.kind, core::DataTypeKind::pointer);
    const auto qualified_pointee = converted->synthesized_types.find(qualified_pointer->second.element_type);
    ASSERT_NE(qualified_pointee, converted->synthesized_types.end());
    EXPECT_EQ(qualified_pointee->second.name, "wchar_t");

    // Member PDB signatures arrive with an explicit receiver row for display, while the canonical flag tells ABI
    // consumers that this first row is the implicit C++ object pointer.
    auto member = imported;
    member.calling_convention = "__thiscall";
    member.return_type = "Asset *";
    member.parameters = {recode::analyzer::FunctionParameter{"this", "Asset *", {}, 0U, 8U, false},
                         recode::analyzer::FunctionParameter{"param_1", "unsigned int", {}, 0U, 4U, false}};
    const auto converted_member = recode::runtime::project::analysis::LegacyAnalysisAdapter::import_legacy_signature(
        member, known_types, 8U, "windows-x64");
    ASSERT_TRUE(converted_member);
    EXPECT_TRUE(converted_member->signature.this_call);
    EXPECT_EQ(converted_member->signature.calling_convention.name, "__thiscall");
    ASSERT_EQ(converted_member->signature.parameters.size(), 2U);
    EXPECT_EQ(converted_member->signature.parameters.front().name, "this");
    EXPECT_EQ(converted_member->signature.parameters.front().type, converted_member->signature.return_type);
    EXPECT_EQ(converted_member->signature.parameters.back().type.value(), "type.uint4");

    // Imported PDB must reject an unsupported by-value spelling, while analyzer recovery retains it as an opaque type.
    imported.parameters.push_back(recode::analyzer::FunctionParameter{"opaque", "unmapped_value_type", "R8", 0,
                                                                       8U, false});
    EXPECT_FALSE(recode::runtime::project::analysis::LegacyAnalysisAdapter::import_legacy_signature(
        imported, known_types, 8U, "windows-x64"));
    imported.signature_source = recode::analyzer::SymbolSource::analysis;
    imported.parameters.pop_back();
    imported.parameters.push_back(recode::analyzer::FunctionParameter{"opaque", "unmapped_value_type", "R8", 0,
                                                                       8U, false});
    const auto converted_analyzer_signature =
        recode::runtime::project::analysis::LegacyAnalysisAdapter::import_legacy_signature(
            imported, known_types, 8U, "windows-x64");
    ASSERT_TRUE(converted_analyzer_signature);
    EXPECT_EQ(converted_analyzer_signature->signature.source, "analysis");
    EXPECT_EQ(converted_analyzer_signature->signature.parameters.back().type.value(),
              "type.analysis.signature.opaque." +
                  core::sha256_digest_hex("unmapped_value_type"));

    auto analyzer_defaults = imported;
    analyzer_defaults.return_type = "int4";
    analyzer_defaults.calling_convention = "__cdecl";
    analyzer_defaults.parameters = {
        recode::analyzer::FunctionParameter{"param_0", "int4", "RCX", 0U, 4U, false},
        recode::analyzer::FunctionParameter{"param_1", "int4", "RDX", 0U, 4U, false},
    };
    const auto normalized_analyzer_signature =
        recode::runtime::project::analysis::LegacyAnalysisAdapter::import_legacy_signature(
            analyzer_defaults, known_types, 8U, "windows-x64");
    ASSERT_TRUE(normalized_analyzer_signature);
    EXPECT_EQ(normalized_analyzer_signature->signature.parameters[0].name, "param_1");
    EXPECT_EQ(normalized_analyzer_signature->signature.parameters[1].name, "param_2");
    analyzer_defaults.parameters.clear();
    EXPECT_FALSE(recode::runtime::project::analysis::LegacyAnalysisAdapter::import_legacy_signature(
        analyzer_defaults, known_types, 8U, "windows-x64"))
        << "An analysis-only empty signature must leave decompiler parameter recovery available";
}

/// Verifies spelling-based PDB member signatures follow prefix namespaces inferred for named PDB types.
TEST(ProjectRuntimeTest, ImportedPdbFallbackSignatureUsesInferredTypeNamespace) {
    const std::vector<recode::core::EntityNamespaceInferenceObservation> observations{
        {"__acrt_get_begin", {}, false}, {"__acrt_get_end", {}, false}, {"__acrt_get_current", {}, false},
        {"__acrt_get_value", {}, false}, {"__acrt_get_state", {}, false}, {"__acrt_get_context", {}, false},
    };
    const auto namespace_plan = recode::core::EntityNamespaceInferencePlan::build(observations);
    ASSERT_TRUE(namespace_plan.supports("acrt"));

    recode::core::DataTypeDescriptor imported_type;
    imported_type.id = "type.pdb.named.acrt.ptd";
    imported_type.name = "ptd";
    imported_type.namespace_name = "acrt";
    imported_type.kind = recode::core::DataTypeKind::structure;
    imported_type.size = 16U;
    imported_type.alignment = 8U;
    const std::map<std::string, recode::core::DataTypeDescriptor> known_types{{imported_type.id, imported_type}};

    recode::analyzer::Function member;
    member.signature_committed = true;
    member.signature_source = recode::analyzer::SymbolSource::imported;
    member.calling_convention = "__thiscall";
    member.return_type = "__acrt_ptd *";
    member.parameters = {recode::analyzer::FunctionParameter{"this", "__acrt_ptd *", {}, 0U, 8U, false}};

    const auto converted = recode::runtime::project::analysis::LegacyAnalysisAdapter::import_legacy_signature(
        member, known_types, 8U, "windows-x64", &namespace_plan);
    ASSERT_TRUE(converted);
    const auto return_pointer = converted->synthesized_types.find(converted->signature.return_type.value());
    ASSERT_NE(return_pointer, converted->synthesized_types.end());
    EXPECT_EQ(return_pointer->second.kind, recode::core::DataTypeKind::pointer);
    EXPECT_EQ(return_pointer->second.element_type, imported_type.id);
    ASSERT_EQ(converted->signature.parameters.size(), 1U);
    EXPECT_EQ(converted->signature.parameters.front().type, converted->signature.return_type);
}

/// Verifies imported PDB signatures resolve primitive pointers and function-pointer returns from CodeView TPI indexes.
TEST(ProjectRuntimeTest, ImportedPdbSignatureUsesExactTypeIndicesForPointerAndCallbackTypes) {
    recode::analyzer::Function imported;
    imported.signature_committed = true;
    imported.signature_source = recode::analyzer::SymbolSource::imported;
    imported.calling_convention = "__cdecl";
    imported.return_type = "unknown";
    imported.pdb_signature_type_index = 0x1400U;
    imported.parameters = {recode::analyzer::FunctionParameter{"destination", "type_0x671", "RCX", 0, 8U, true},
                           recode::analyzer::FunctionParameter{"source", "type_0x623", "RDX", 0, 8U, true}};

    recode::analyzer::PdbTypeRecord procedure;
    procedure.type_index = 0x1400U;
    procedure.kind = "procedure";
    procedure.return_type_index = 0x1402U;
    procedure.parameter_type_indices = {0x0671U, 0x0623U};
    recode::analyzer::PdbTypeRecord function_pointer;
    function_pointer.type_index = 0x1402U;
    function_pointer.kind = "pointer";
    function_pointer.element_type_index = 0x1403U;
    recode::analyzer::PdbTypeRecord callback_procedure;
    callback_procedure.type_index = 0x1403U;
    callback_procedure.kind = "procedure";
    callback_procedure.return_type_index = 0x0074U;
    callback_procedure.parameter_type_indices = {0x0023U};
    const std::array<recode::analyzer::PdbTypeRecord, 3> records{procedure, function_pointer,
                                                                 callback_procedure};
    constexpr std::array<std::uint32_t, 1> signature_indexes{0x1400U};
    const std::map<std::string, core::DataTypeDescriptor> known_types;
    const auto imported_types = recode::runtime::project::analysis::LegacyAnalysisAdapter::import_pdb_type_graph(
        records, known_types, 8U, signature_indexes);

    const auto converted = recode::runtime::project::analysis::LegacyAnalysisAdapter::import_pdb_signature_by_type_index(
        imported, records, imported_types.type_ids_by_index, "windows-x64");
    ASSERT_TRUE(converted);
    ASSERT_EQ(converted->signature.parameters.size(), 2U);
    EXPECT_EQ(converted->signature.calling_convention.compiler_spec_id, "windows-x64");
    EXPECT_EQ(converted->signature.parameters[0].name, "destination");
    EXPECT_EQ(converted->signature.parameters[1].name, "source");

    const auto returned_pointer = imported_types.descriptors.find(converted->signature.return_type.value());
    ASSERT_NE(returned_pointer, imported_types.descriptors.end());
    EXPECT_EQ(returned_pointer->second.kind, core::DataTypeKind::pointer);
    const auto callback_type = imported_types.descriptors.find(returned_pointer->second.element_type);
    ASSERT_NE(callback_type, imported_types.descriptors.end());
    EXPECT_EQ(callback_type->second.kind, core::DataTypeKind::function_definition);
    ASSERT_TRUE(callback_type->second.function_signature);
    EXPECT_EQ(callback_type->second.function_signature->return_type, "type.int4");
    ASSERT_EQ(callback_type->second.function_signature->parameters.size(), 1U);
    EXPECT_EQ(callback_type->second.function_signature->parameters.front().type_id, "type.uint8");

    const auto wide_pointer_id = imported_types.type_ids_by_index.find(0x0671U);
    ASSERT_NE(wide_pointer_id, imported_types.type_ids_by_index.end());
    const auto wide_pointer = imported_types.descriptors.find(wide_pointer_id->second);
    ASSERT_NE(wide_pointer, imported_types.descriptors.end());
    EXPECT_EQ(wide_pointer->second.kind, core::DataTypeKind::pointer);
    const auto wide_character = imported_types.descriptors.find(wide_pointer->second.element_type);
    ASSERT_NE(wide_character, imported_types.descriptors.end());
    EXPECT_EQ(wide_character->second.name, "wchar_t");
}

/// Verifies a signature-reachable C++ specialization keeps its PDB identity without generating a fake system header.
TEST(ProjectRuntimeTest, ImportedPdbSignatureRetainsNamedTemplateReturnType) {
    recode::analyzer::Function imported;
    imported.signature_committed = true;
    imported.signature_source = recode::analyzer::SymbolSource::imported;
    imported.calling_convention = "__cdecl";
    imported.pdb_signature_type_index = 0x1400U;

    recode::analyzer::PdbTypeRecord procedure;
    procedure.type_index = 0x1400U;
    procedure.kind = "procedure";
    procedure.return_type_index = 0x1401U;
    recode::analyzer::PdbTypeRecord pair;
    pair.type_index = 0x1401U;
    pair.name = "pair<Left, Right>";
    pair.namespace_name = "std";
    pair.kind = "struct";
    pair.size = 16U;
    const std::array records{procedure, pair};
    constexpr std::array<std::uint32_t, 1> signature_indexes{0x1400U};

    const auto imported_types = recode::runtime::project::analysis::LegacyAnalysisAdapter::import_pdb_type_graph(
        records, std::map<std::string, core::DataTypeDescriptor>{}, 8U, signature_indexes);
    const auto converted = recode::runtime::project::analysis::LegacyAnalysisAdapter::import_pdb_signature_by_type_index(
        imported, records, imported_types.type_ids_by_index, "windows-x64");

    ASSERT_TRUE(converted);
    const auto pair_id = imported_types.type_ids_by_index.find(pair.type_index);
    ASSERT_NE(pair_id, imported_types.type_ids_by_index.end());
    EXPECT_EQ(converted->signature.return_type.value(), pair_id->second);
    const auto descriptor = imported_types.descriptors.find(pair_id->second);
    ASSERT_NE(descriptor, imported_types.descriptors.end());
    EXPECT_EQ(descriptor->second.name, "pair<Left, Right>");
    EXPECT_EQ(descriptor->second.namespace_name, "std");
    EXPECT_EQ(descriptor->second.kind, core::DataTypeKind::structure);
    EXPECT_TRUE(imported_types.generated_source_files.empty());
}

/// Verifies an anonymous global array root imports its pointer element graph even when no function signature uses it.
TEST(ProjectRuntimeTest, ImportedPdbGlobalArrayMaterializesItsAnonymousElementTypes) {
    recode::analyzer::PdbTypeRecord pointer;
    pointer.type_index = 0x1700U;
    pointer.kind = "pointer";
    pointer.element_type_index = 0x0003U;
    pointer.size = 8U;
    recode::analyzer::PdbTypeRecord array;
    array.type_index = 0x1716U;
    array.kind = "array";
    array.element_type_index = pointer.type_index;
    array.size = 256U;
    const std::array records{pointer, array};
    const std::array<std::uint32_t, 1> data_symbol_type_indices{array.type_index};
    const std::map<std::string, core::DataTypeDescriptor> known_types;
    const auto imported = recode::runtime::project::analysis::LegacyAnalysisAdapter::import_pdb_type_graph(
        records, known_types, 8U, std::span<const std::uint32_t>{}, data_symbol_type_indices);

    const auto array_id = imported.type_ids_by_index.find(array.type_index);
    ASSERT_NE(array_id, imported.type_ids_by_index.end());
    const auto imported_array = imported.descriptors.find(array_id->second);
    ASSERT_NE(imported_array, imported.descriptors.end());
    EXPECT_EQ(imported_array->second.kind, core::DataTypeKind::array);
    EXPECT_EQ(imported_array->second.size, 256U);
    EXPECT_EQ(imported_array->second.element_count, 32U);
    const auto imported_pointer = imported.descriptors.find(imported_array->second.element_type);
    ASSERT_NE(imported_pointer, imported.descriptors.end());
    EXPECT_EQ(imported_pointer->second.kind, core::DataTypeKind::pointer);
    EXPECT_EQ(imported_pointer->second.element_type, "type.void");
}

/// Verifies PDB namespaces form manual headers and a private vfunction signature is placed before its only owner.
TEST(ProjectRuntimeTest, ImportedPdbTypeHeadersFollowNamespacesAndLocalizePrivateVfunctions) {
    recode::analyzer::PdbTypeRecord callback;
    callback.type_index = 0x1700U;
    callback.name = "vfunction1";
    callback.namespace_name = "ClassDataTypes::VehicleTask";
    callback.kind = "procedure";
    callback.return_type_index = 0x0074U;

    recode::analyzer::PdbTypeRecord callback_pointer;
    callback_pointer.type_index = 0x1706U;
    callback_pointer.kind = "pointer";
    callback_pointer.element_type_index = callback.type_index;
    callback_pointer.size = 8U;

    recode::analyzer::PdbTypeRecord owner;
    owner.type_index = 0x1710U;
    owner.name = "VehicleTask";
    owner.namespace_name = "ClassDataTypes::VehicleTask";
    owner.kind = "struct";
    owner.size = 8U;
    owner.fields = {{"vfunction1", callback_pointer.type_index, 0U}};

    const std::array records{callback, callback_pointer, owner};
    const auto imported = recode::runtime::project::analysis::LegacyAnalysisAdapter::import_pdb_type_graph(
        records, std::map<std::string, core::DataTypeDescriptor>{}, 8U);

    const auto callback_type = std::ranges::find_if(imported.descriptors, [](const auto& entry) {
        return entry.second.name == "vfunction1" && entry.second.kind == core::DataTypeKind::function_definition;
    });
    const auto owner_type = std::ranges::find_if(imported.descriptors, [](const auto& entry) {
        return entry.second.name == "VehicleTask" && entry.second.kind == core::DataTypeKind::structure;
    });
    ASSERT_NE(callback_type, imported.descriptors.end());
    ASSERT_NE(owner_type, imported.descriptors.end());
    ASSERT_EQ(imported.generated_source_files.size(), 1U);
    const auto& generated_file = imported.generated_source_files.front();
    EXPECT_EQ(generated_file.relative_path, "types/pdb/ClassDataTypes/VehicleTask/VehicleTask.h");
    EXPECT_EQ(generated_file.order_mode, core::GeneratedSourceOrderMode::manual);
    ASSERT_EQ(generated_file.members.size(), 2U);
    EXPECT_EQ(generated_file.members[0].entity_id, callback_type->first);
    EXPECT_EQ(generated_file.members[1].entity_id, owner_type->first);
}

/// Verifies PDB type materialization normalizes an arbitrary frequent prefix without changing its source identity.
TEST(ProjectRuntimeTest, ImportedPdbTypeUsesSharedEntityNamespacePlanWithoutChangingItsIdentity) {
    const std::array observations{
        core::EntityNamespaceInferenceObservation{"__acrt_get_actor", {}, false},
        core::EntityNamespaceInferenceObservation{"__acrt_get_step", {}, false},
        core::EntityNamespaceInferenceObservation{"__acrt_get_state", {}, false},
        core::EntityNamespaceInferenceObservation{"__acrt_get_shape", {}, false},
        core::EntityNamespaceInferenceObservation{"__acrt_get_world", {}, false},
        core::EntityNamespaceInferenceObservation{"__acrt_get", {}, true},
    };
    const auto namespace_plan = core::EntityNamespaceInferencePlan::build(observations);
    EXPECT_TRUE(namespace_plan.supports("acrt"));
    EXPECT_FALSE(namespace_plan.supports("get"));
    EXPECT_FALSE(namespace_plan.supports("acrt_get"));

    recode::analyzer::PdbTypeRecord material;
    material.type_index = 0x1700U;
    material.name = "__acrt_get_material";
    material.kind = "struct";
    material.size = 8U;
    const std::array records{material};
    const auto imported = recode::runtime::project::analysis::LegacyAnalysisAdapter::import_pdb_type_graph(
        records, std::map<std::string, core::DataTypeDescriptor>{}, 8U,
        std::span<const std::uint32_t>{}, std::span<const std::uint32_t>{}, &namespace_plan);

    const auto type_id = "type.pdb.named." + core::sha256_digest_hex("__acrt_get_material");
    const auto descriptor = imported.descriptors.find(type_id);
    ASSERT_NE(descriptor, imported.descriptors.end());
    EXPECT_EQ(descriptor->second.name, "get_material");
    EXPECT_EQ(descriptor->second.namespace_name, "acrt");
    ASSERT_EQ(imported.generated_source_files.size(), 1U);
    EXPECT_NE(imported.generated_source_files.front().relative_path.find("types/pdb/acrt/"), std::string::npos);
}

/// Verifies PDB type promotion moves a frequent case-delimited prefix into both the type scope and header path.
TEST(ProjectRuntimeTest, ImportedPdbTypeUsesSharedPlanForUnseparatedCasePrefixes) {
    const std::array observations{
        core::EntityNamespaceInferenceObservation{"tagBSTRBLOB", {}, false},
        core::EntityNamespaceInferenceObservation{"tagRECT", {}, false},
        core::EntityNamespaceInferenceObservation{"tagPOINT", {}, false},
        core::EntityNamespaceInferenceObservation{"tagWNDCLASS", {}, false},
        core::EntityNamespaceInferenceObservation{"tagEvent", {}, true},
        core::EntityNamespaceInferenceObservation{"tagMessage", {}, true},
    };
    const auto namespace_plan = core::EntityNamespaceInferencePlan::build(observations);
    ASSERT_TRUE(namespace_plan.supports("tag"));

    recode::analyzer::PdbTypeRecord material;
    material.type_index = 0x1710U;
    material.name = "tagBSTRBLOB";
    material.kind = "struct";
    material.size = 16U;
    const std::array records{material};
    const auto imported = recode::runtime::project::analysis::LegacyAnalysisAdapter::import_pdb_type_graph(
        records, std::map<std::string, core::DataTypeDescriptor>{}, 8U,
        std::span<const std::uint32_t>{}, std::span<const std::uint32_t>{}, &namespace_plan);

    const auto type_id = "type.pdb.named." + core::sha256_digest_hex("tagBSTRBLOB");
    const auto descriptor = imported.descriptors.find(type_id);
    ASSERT_NE(descriptor, imported.descriptors.end());
    EXPECT_EQ(descriptor->second.name, "BSTRBLOB");
    EXPECT_EQ(descriptor->second.namespace_name, "tag");
    ASSERT_EQ(imported.generated_source_files.size(), 1U);
    EXPECT_NE(imported.generated_source_files.front().relative_path.find("types/pdb/tag/"), std::string::npos);
}

/// Verifies PDB import collapses a generated ordinal scope after leading entity prefixes are inferred.
TEST(ProjectRuntimeTest, ImportedPdbTypeCollapsesRepeatedOrdinalScopePrefix) {
    const std::array observations{
        core::EntityNamespaceInferenceObservation{"tagVARIANT_u_0_s_0_u_8", "tag::VARIANT::u_0", false},
        core::EntityNamespaceInferenceObservation{"tagVARIANT_u_0_s_1_u_8", "tag::VARIANT::u_0", false},
        core::EntityNamespaceInferenceObservation{"tagVARIANT_u_0_s_2_u_8", "tag::VARIANT::u_0", false},
        core::EntityNamespaceInferenceObservation{"tagVARIANT_u_0_s_3_u_8", "tag::VARIANT::u_0", false},
        core::EntityNamespaceInferenceObservation{"tagVARIANT_u_0_s_4_u_8", "tag::VARIANT::u_0", false},
        core::EntityNamespaceInferenceObservation{"tagVARIANT_u_0_s_5_u_8", "tag::VARIANT::u_0", false},
    };
    const auto namespace_plan = core::EntityNamespaceInferencePlan::build(observations);
    ASSERT_TRUE(namespace_plan.supports("tag"));
    ASSERT_TRUE(namespace_plan.supports("VARIANT"));

    recode::analyzer::PdbTypeRecord material;
    material.type_index = 0x1720U;
    material.name = "tagVARIANT_u_0_s_0_u_8";
    material.namespace_name = "tag::VARIANT::u_0";
    material.kind = "union";
    material.size = 16U;
    const std::array records{material};
    const auto imported = recode::runtime::project::analysis::LegacyAnalysisAdapter::import_pdb_type_graph(
        records, std::map<std::string, core::DataTypeDescriptor>{}, 8U,
        std::span<const std::uint32_t>{}, std::span<const std::uint32_t>{}, &namespace_plan);

    const auto descriptor = std::ranges::find_if(imported.descriptors, [](const auto& entry) {
        return entry.second.name == "s_0_u_8" && entry.second.namespace_name == "tag::VARIANT";
    });
    ASSERT_NE(descriptor, imported.descriptors.end());
    EXPECT_EQ(descriptor->second.name, "s_0_u_8");
    EXPECT_EQ(descriptor->second.namespace_name, "tag::VARIANT");
}

/// Verifies PDB namespace components are normalized as one path so inference cannot duplicate scopes across segments.
TEST(ProjectRuntimeTest, ImportedPdbNamespaceInferenceDoesNotRepeatComponentsAcrossQualifiedPath) {
    std::vector<core::EntityNamespaceInferenceObservation> observations;
    std::vector<std::string> observation_names;
    observations.reserve(12U);
    observation_names.reserve(12U);
    for (std::size_t index{}; index < 6U; ++index) {
        observation_names.push_back("__crt_stdio_output_entity_" + std::to_string(index));
        observations.push_back({observation_names.back(), "__crt_stdio_output", false});
        observation_names.push_back("stream_output_entity_" + std::to_string(index));
        observations.push_back({observation_names.back(), "stream_output", false});
    }
    const auto namespace_plan = core::EntityNamespaceInferencePlan::build(observations);
    ASSERT_TRUE(namespace_plan.supports("crt_stdio"));

    recode::analyzer::PdbTypeRecord nested_type;
    nested_type.type_index = 0x1820U;
    nested_type.name = "FunctionSignature";
    nested_type.namespace_name =
        "__crt_stdio_output::output::processor_char___crt_stdio_output::stream_output::"
        "adapter_char___crt_stdio_output::positional::parameter::base_char___crt_stdio_output::"
        "stream_output::adapter_char____";
    nested_type.kind = "struct";
    nested_type.size = 1U;
    const std::array records{nested_type};
    const auto imported = recode::runtime::project::analysis::LegacyAnalysisAdapter::import_pdb_type_graph(
        records, std::map<std::string, core::DataTypeDescriptor>{}, 8U,
        std::span<const std::uint32_t>{}, std::span<const std::uint32_t>{}, &namespace_plan);

    const auto type_id = "type.pdb.named." + core::sha256_digest_hex(
        nested_type.namespace_name + "::" + nested_type.name);
    const auto descriptor = imported.descriptors.find(type_id);
    ASSERT_NE(descriptor, imported.descriptors.end());
    EXPECT_EQ(descriptor->second.namespace_name,
              "crt::stdio::output::processor_char___crt_stdio_output::stream::"
              "adapter_char___crt_stdio_output::positional::parameter::base_char___crt_stdio_output::"
              "adapter_char____");
}

/// Verifies repeated members cannot turn a PDB class scope into a C++ namespace during path inference.
TEST(ProjectRuntimeTest, ImportedPdbTypeNamespaceInferencePreservesClassScopes) {
    const std::array observations{
        core::EntityNamespaceInferenceObservation{"ChildType0", "rage_graphics", false},
        core::EntityNamespaceInferenceObservation{"ChildType1", "rage_graphics", false},
        core::EntityNamespaceInferenceObservation{"ChildType2", "rage_graphics", false},
        core::EntityNamespaceInferenceObservation{"ChildType3", "rage_graphics", false},
        core::EntityNamespaceInferenceObservation{"ChildType4", "rage_graphics", false},
        core::EntityNamespaceInferenceObservation{"ChildType5", "rage_graphics", false},
    };
    const auto namespace_plan = core::EntityNamespaceInferencePlan::build(observations);
    ASSERT_FALSE(namespace_plan.supports("rage_graphics"));

    recode::analyzer::PdbTypeRecord class_scope;
    class_scope.type_index = 0x1800U;
    class_scope.name = "rage_graphics";
    class_scope.kind = "struct";
    class_scope.size = 1U;
    recode::analyzer::PdbTypeRecord nested_type;
    nested_type.type_index = 0x1801U;
    nested_type.name = "ChildType0";
    nested_type.namespace_name = "rage_graphics";
    nested_type.kind = "struct";
    nested_type.size = 1U;
    const std::array records{class_scope, nested_type};
    const auto imported = recode::runtime::project::analysis::LegacyAnalysisAdapter::import_pdb_type_graph(
        records, std::map<std::string, core::DataTypeDescriptor>{}, 8U,
        std::span<const std::uint32_t>{}, std::span<const std::uint32_t>{}, &namespace_plan);

    const auto nested_id = "type.pdb.named." + core::sha256_digest_hex("rage_graphics::ChildType0");
    const auto descriptor = imported.descriptors.find(nested_id);
    ASSERT_NE(descriptor, imported.descriptors.end());
    EXPECT_EQ(descriptor->second.namespace_name, "rage_graphics");
    const auto class_type_id = "type.pdb.named." + core::sha256_digest_hex("rage_graphics");
    const auto imported_class = imported.descriptors.find(class_type_id);
    ASSERT_NE(imported_class, imported.descriptors.end());
    EXPECT_EQ(imported_class->second.name, "rage_graphics");
}

/// Verifies normalizing a system CRT namespace does not make its type eligible for a duplicate generated header.
TEST(ProjectRuntimeTest, ImportedPdbTypeNamespaceInferencePreservesSystemHeaderExclusions) {
    const std::array observations{
        core::EntityNamespaceInferenceObservation{"__crt_simd_Vector0", {}, false},
        core::EntityNamespaceInferenceObservation{"__crt_simd_Vector1", {}, false},
        core::EntityNamespaceInferenceObservation{"__crt_simd_Vector2", {}, false},
        core::EntityNamespaceInferenceObservation{"__crt_simd_Vector3", {}, false},
        core::EntityNamespaceInferenceObservation{"__crt_simd_Vector4", {}, false},
        core::EntityNamespaceInferenceObservation{"__crt_simd_Vector5", {}, false},
    };
    const auto namespace_plan = core::EntityNamespaceInferencePlan::build(observations);
    ASSERT_TRUE(namespace_plan.supports("crt_simd"));

    recode::analyzer::PdbTypeRecord system_type;
    system_type.type_index = 0x1810U;
    system_type.name = "Vector";
    system_type.namespace_name = "__crt_simd";
    system_type.kind = "struct";
    system_type.size = 16U;
    const std::array records{system_type};
    const auto imported = recode::runtime::project::analysis::LegacyAnalysisAdapter::import_pdb_type_graph(
        records, std::map<std::string, core::DataTypeDescriptor>{}, 8U,
        std::span<const std::uint32_t>{}, std::span<const std::uint32_t>{}, &namespace_plan);

    const auto type_id = "type.pdb.named." + core::sha256_digest_hex("__crt_simd::Vector");
    const auto descriptor = imported.descriptors.find(type_id);
    ASSERT_NE(descriptor, imported.descriptors.end());
    EXPECT_EQ(descriptor->second.namespace_name, "crt::simd");
    EXPECT_TRUE(imported.generated_source_files.empty());
}

/// Verifies CodeView primitive encodings preserve Windows widths while mapping to the project's established aliases.
TEST(ProjectRuntimeTest, ImportedPdbTypeGraphMapsWindowsLongAndQuadWidthsCorrectly) {
    const auto make_primitive = [](std::string id, std::string name, core::DataTypeKind kind,
                                   std::uint32_t size, bool signed_value = false) {
        core::DataTypeDescriptor type;
        type.id = std::move(id);
        type.name = std::move(name);
        type.kind = kind;
        type.size = size;
        type.alignment = size;
        type.signed_value = signed_value;
        return type;
    };
    const std::map<std::string, core::DataTypeDescriptor> known_types{
        {"type.int4", make_primitive("type.int4", "int4", core::DataTypeKind::signed_integer, 4U, true)},
        {"type.uint4", make_primitive("type.uint4", "uint4", core::DataTypeKind::unsigned_integer, 4U)},
        {"type.int8", make_primitive("type.int8", "int8", core::DataTypeKind::signed_integer, 8U, true)},
        {"type.uint8", make_primitive("type.uint8", "uint8", core::DataTypeKind::unsigned_integer, 8U)},
    };
    recode::analyzer::PdbTypeRecord layout;
    layout.type_index = 0x1000U;
    layout.name = "WindowsIntegerWidths";
    layout.kind = "struct";
    layout.size = 24U;
    layout.fields = {{"signedLong", 0x0012U, 0U}, {"unsignedLong", 0x0022U, 4U},
                     {"signedQuad", 0x0013U, 8U}, {"unsignedQuad", 0x0023U, 16U}};

    const std::array<recode::analyzer::PdbTypeRecord, 1> records{layout};
    const auto imported = recode::runtime::project::analysis::LegacyAnalysisAdapter::import_pdb_type_graph(
        records, known_types, 8U);
    const auto descriptor = std::ranges::find_if(imported.descriptors, [](const auto& item) {
        return item.second.name == "WindowsIntegerWidths";
    });
    ASSERT_NE(descriptor, imported.descriptors.end());
    ASSERT_EQ(descriptor->second.fields.size(), 4U);
    EXPECT_EQ(descriptor->second.fields[0].type_id, "type.int4");
    EXPECT_EQ(descriptor->second.fields[0].length, 4U);
    EXPECT_EQ(descriptor->second.fields[1].type_id, "type.uint4");
    EXPECT_EQ(descriptor->second.fields[1].length, 4U);
    EXPECT_EQ(descriptor->second.fields[2].type_id, "type.int8");
    EXPECT_EQ(descriptor->second.fields[2].length, 8U);
    EXPECT_EQ(descriptor->second.fields[3].type_id, "type.uint8");
    EXPECT_EQ(descriptor->second.fields[3].length, 8U);
}

/// Verifies adjacent PDB bytes enter the durable read set and that parsing uses a disposable verified snapshot.
TEST(ProjectRuntimeTest, OptionalPdbBytesChangeDurableLegacyReadSetAndCleanupStaging) {
    const auto fixture_directory = std::filesystem::path(RECODE_PROJECT_FIXTURE_DIR) / "services" / "analyzers" /
                                   "pdb_universal" / "tests" / "data";
    const auto fixture_executable = fixture_directory / "test_pdb_universal.exe";
    const auto fixture_pdb = fixture_directory / "test_pdb_universal.pdb";
    const auto specification =
        std::filesystem::path(RECODE_PROJECT_FIXTURE_DIR) / "services" / "sleigh" / "specifications" / "x86-64.sla";
    ASSERT_TRUE(std::filesystem::is_regular_file(fixture_executable));
    ASSERT_TRUE(std::filesystem::is_regular_file(fixture_pdb));

    const auto root = test_directory() / "optional-pdb";
    std::error_code filesystem_error;
    std::filesystem::create_directories(root, filesystem_error);
    ASSERT_FALSE(filesystem_error) << filesystem_error.message();
    const auto executable = root / "pdb-input.exe";
    const auto adjacent_pdb = root / "pdb-input.pdb";
    std::filesystem::copy_file(fixture_executable, executable, std::filesystem::copy_options::overwrite_existing,
                               filesystem_error);
    ASSERT_FALSE(filesystem_error) << filesystem_error.message();

    ProjectConfig config;
    config.id = core::ProjectId{"optional-pdb-currentness-project"};
    config.directory = root / "project";
    config.promote_legacy_analysis = true;
    config.primary_artifact = core::BinaryArtifact{core::ArtifactId{"optional-pdb-input"}, "pdb-input.exe", "PE",
                                                   executable.string(), 0U, "optional-pdb-input", "x86-64", true};
    set_primary_test_artifact_identity(config);
    config.sleigh_specification = specification;

    auto runtime = std::make_shared<RuntimeCore>(RuntimeConfig{recode::runtime::workers::WorkerPoolConfig{2, 64}});
    auto opened = recode::runtime::api::ProjectFacade::open(runtime, config);
    ASSERT_TRUE(opened) << (opened ? "" : opened.error().message);
    auto facade = std::move(*opened);
    const auto loaded = facade->load();
    ASSERT_TRUE(loaded) << (loaded ? "" : loaded.error().message);
    ASSERT_TRUE(wait_for_project_analysis_quiescence(*facade, runtime->workers(), std::chrono::seconds{10},
                                                     std::chrono::milliseconds{250}));

    /// Reads the latest durable reference-set token and its correlation to check both identity and temp cleanup.
    const auto latest_reference_publication = [&]()
        -> core::Result<std::pair<std::string, core::CorrelationId>> {
        const auto history = read_project_event_history(config);
        if (!history)
            return std::unexpected(history.error());
        const core::events::EventEnvelope* latest{};
        // A complete publication activates staged parts through its manifest, so retain the latest manifest row.
        for (const auto& event : *history)
            if (event.event_type == core::events::analyzer_reference_set_manifest_event_type)
                latest = &event;
        if (!latest)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "The completed legacy profile did not persist an analyzer-reference output set"));
        // Decode before the local history vector leaves scope; only stable token/correlation values escape the helper.
        const auto decoded = core::events::decode_analyzer_reference_set_manifest(
            latest->event_type, latest->schema_version, latest->payload);
        if (!decoded)
            return std::unexpected(decoded.error());
        return std::pair{decoded->read_set_fingerprint, latest->correlation};
    };

    const auto without_pdb = facade->analyze();
    ASSERT_TRUE(without_pdb) << (without_pdb ? "" : without_pdb.error().message);
    const auto initial_publication = latest_reference_publication();
    ASSERT_TRUE(initial_publication) << (initial_publication ? "" : initial_publication.error().message);
    ASSERT_TRUE(wait_for_project_analysis_quiescence(*facade, runtime->workers(), std::chrono::seconds{10},
                                                     std::chrono::milliseconds{250}));

    // Installing the adjacent sidecar changes the effective analyzer input, so the next complete output owns a new
    // content token while reusing the same PE and project identity.
    std::filesystem::copy_file(fixture_pdb, adjacent_pdb, std::filesystem::copy_options::overwrite_existing,
                               filesystem_error);
    ASSERT_FALSE(filesystem_error) << filesystem_error.message();
    const auto with_pdb = facade->analyze();
    ASSERT_TRUE(with_pdb) << (with_pdb ? "" : with_pdb.error().message);
    const auto pdb_publication = latest_reference_publication();
    ASSERT_TRUE(pdb_publication) << (pdb_publication ? "" : pdb_publication.error().message);
    EXPECT_NE(pdb_publication->first, initial_publication->first)
        << "A newly consumed PDB must change the complete profile's typed input fingerprint";
    EXPECT_TRUE(std::filesystem::is_regular_file(adjacent_pdb))
        << "Analysis must leave the caller-owned sidecar untouched";
    const auto staging_prefix = "recode-legacy-inputs-" +
                                core::sha256_digest_hex(pdb_publication->second.value()) + "-";
    bool leaked_staging_directory{};
    std::error_code staging_scan_error;
    const auto temporary_root = std::filesystem::temp_directory_path(staging_scan_error);
    ASSERT_FALSE(staging_scan_error) << staging_scan_error.message();
    // The suffix distinguishes this run's cleaned directory from older unsuffixed paths left by interrupted runs.
    for (std::filesystem::directory_iterator iterator{temporary_root, staging_scan_error}, end;
         !staging_scan_error && iterator != end; iterator.increment(staging_scan_error)) {
        if (iterator->is_directory(staging_scan_error) &&
            iterator->path().filename().string().starts_with(staging_prefix)) {
            leaked_staging_directory = true;
            break;
        }
    }
    ASSERT_FALSE(staging_scan_error) << staging_scan_error.message();
    EXPECT_FALSE(leaked_staging_directory)
        << "The private byte-verified copy must be removed after the analyzer pass";

    facade->close();
    runtime->shutdown();
}

/// Verifies a PE replacement during the unlocked legacy phase rejects output instead of publishing stale facts.

/// Verifies a project that supplies only a PE path binds its exact bytes before promoting legacy analyzer output.




/// Verifies that generic analyzer data objects, demangled symbols, and recovered stack variables survive analysis
/// context teardown, SQLite projection, and a repeated full-profile run.
TEST(ProjectRuntimeTest, LegacyAnalyzerEntitiesArePromotedAndStable) {
    const auto fixture = std::filesystem::path(RECODE_PROJECT_FIXTURE_DIR) / "services" / "analyzers" / "tests" /
                         "data" / "test_analyzers_integration.exe";
    const auto specification =
        std::filesystem::path(RECODE_PROJECT_FIXTURE_DIR) / "services" / "sleigh" / "specifications" / "x86-64.sla";
    ProjectConfig config;
    config.id = core::ProjectId{"legacy-analyzer-entity-project"};
    config.directory = test_directory();
    config.promote_legacy_analysis = true;
    config.automatic_analysis_enabled = false;
    config.primary_artifact = core::BinaryArtifact{
        core::ArtifactId{"primary"}, "test.exe", "PE", fixture.string(), 0, "fixture", "x86-64", true};
    set_primary_test_artifact_identity(config);
    config.sleigh_specification = specification;

    auto runtime = std::make_shared<RuntimeCore>(RuntimeConfig{recode::runtime::workers::WorkerPoolConfig{2, 64}});
    const auto opened = recode::runtime::api::ProjectFacade::open(runtime, config);
    ASSERT_TRUE(opened) << (opened ? "" : opened.error().message);
    const auto facade = *opened;
    const auto loaded = facade->load();
    ASSERT_TRUE(loaded) << (loaded ? "" : loaded.error().message);
    telemetry::SpanCaptureScope first_legacy_profile_spans{"analysis.legacy_profile"};
    const auto analyzed = facade->analyze();
    ASSERT_TRUE(analyzed) << (analyzed ? "" : analyzed.error().message);
    ASSERT_TRUE(wait_for_project_analysis_quiescence(*facade, runtime->workers(), std::chrono::seconds{10},
                                                     std::chrono::milliseconds{250}));
    const auto first_legacy_profile_span = std::ranges::find_if(
        first_legacy_profile_spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
            return span.name == "analysis.legacy_profile" &&
                   std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                       return attribute.key == "recode.analysis.pe_metadata_cache";
                   });
        });
    ASSERT_NE(first_legacy_profile_span, first_legacy_profile_spans.spans().end())
        << "Captured " << first_legacy_profile_spans.spans().size()
        << " same-operation spans, but none records the compatibility PE metadata cache";
    const auto describe_captured_attributes = [](const auto& attributes) {
        std::string description;
        for (const auto& attribute : attributes) {
            if (!description.empty())
                description += ", ";
            description += attribute.key;
            if (const auto* value = std::get_if<std::string>(&attribute.value)) {
                description += "=";
                description += *value;
            }
        }
        return description;
    };
    const auto first_pe_cache_attribute = std::ranges::find(first_legacy_profile_span->attributes,
                                                            "recode.analysis.pe_metadata_cache",
                                                            &telemetry::Field::key);
    ASSERT_NE(first_pe_cache_attribute, first_legacy_profile_span->attributes.end())
        << describe_captured_attributes(first_legacy_profile_span->attributes);
    const auto* first_pe_cache_status = std::get_if<std::string>(&first_pe_cache_attribute->value);
    ASSERT_NE(first_pe_cache_status, nullptr);
    EXPECT_EQ(*first_pe_cache_status, "loaded_and_cached");
    const auto first_memory_source_attribute = std::ranges::find(
        first_legacy_profile_span->attributes, "recode.analysis.legacy_memory_source", &telemetry::Field::key);
    ASSERT_NE(first_memory_source_attribute, first_legacy_profile_span->attributes.end());
    const auto* first_memory_source = std::get_if<std::string>(&first_memory_source_attribute->value);
    ASSERT_NE(first_memory_source, nullptr);
    EXPECT_EQ(*first_memory_source, "project_memory_provider");
    const auto first_project_query_attribute = std::ranges::find(
        first_legacy_profile_span->attributes, "recode.analysis.project_model_read_source.query_bound",
        &telemetry::Field::key);
    ASSERT_NE(first_project_query_attribute, first_legacy_profile_span->attributes.end());
    const auto* first_project_query_bound = std::get_if<bool>(&first_project_query_attribute->value);
    ASSERT_NE(first_project_query_bound, nullptr);
    EXPECT_TRUE(*first_project_query_bound);

    const auto first_event_history = read_project_event_history(config);
    ASSERT_TRUE(first_event_history) << (first_event_history ? "" : first_event_history.error().message);
    const auto durable_data_event_count = static_cast<std::size_t>(std::ranges::count_if(
        *first_event_history, [](const core::events::EventEnvelope& event) {
            return event.event_type == "DataObjectStateChanged";
        }));
    ASSERT_GT(durable_data_event_count, 0U);
    // The listing lookup is bounded by distinct event-derived addresses instead of materializing the project-wide map.
    std::vector<core::Address> generic_data_addresses;
    constexpr std::string_view generic_data_id_prefix{"data.analysis.object.0x"};
    for (const auto& event : *first_event_history) {
        if (event.event_type != "DataObjectStateChanged" || event.aggregate_kind != "data_object" ||
            !event.aggregate_id.starts_with(generic_data_id_prefix))
            continue;
        const auto encoded_address = std::string_view{event.aggregate_id}.substr(generic_data_id_prefix.size());
        std::uint64_t address_offset{};
        const auto [end, error] =
            std::from_chars(encoded_address.data(), encoded_address.data() + encoded_address.size(), address_offset, 16);
        if (error == std::errc{} && end == encoded_address.data() + encoded_address.size())
            generic_data_addresses.emplace_back(core::AddressSpaceId{"ram"}, address_offset);
    }
    std::ranges::sort(generic_data_addresses);
    generic_data_addresses.erase(std::unique(generic_data_addresses.begin(), generic_data_addresses.end()),
                                 generic_data_addresses.end());
    ASSERT_GT(generic_data_addresses.size(), 0U);
    if (generic_data_addresses.size() > core::contracts::maximum_listing_query_page_size)
        generic_data_addresses.resize(core::contracts::maximum_listing_query_page_size);
    const auto generic_data_roots = facade->query()->data_objects_starting_at(generic_data_addresses, true);
    ASSERT_TRUE(generic_data_roots) << (generic_data_roots ? "" : generic_data_roots.error().message);
    EXPECT_TRUE(std::ranges::any_of(*generic_data_roots, [](const core::DataObject& data) {
        return data.provenance.starts_with("legacy-analysis:") && !data.string_value &&
               (!data.display.empty() || !data.value.empty());
    })) << "Analyzer-created pointer/media data must be available through the bounded address query";

    // The fixture is rebuilt with the active compiler, so a fixed PE VA is not a stable identity for this PDB global.
    // Select one typed PDB root from the bounded event-derived address set collected above.
    const auto typed_string_root = std::ranges::find_if(*generic_data_roots, [](const core::DataObject& data) {
        return data.provenance == "legacy-analysis:13:PDB Universal" && data.type_state == core::FactState::present;
    });
    ASSERT_NE(typed_string_root, generic_data_roots->end()) << "PDB's declared global array is a typed data root";
    const auto string_address = typed_string_root->range.start;
    const std::array<core::Address, 2> repeated_string_addresses{string_address, string_address};
    const auto typed_string_roots = facade->query()->data_objects_starting_at(repeated_string_addresses);
    ASSERT_TRUE(typed_string_roots) << (typed_string_roots ? "" : typed_string_roots.error().message);
    ASSERT_EQ(typed_string_roots->size(), 1U) << "PDB's declared global array is a typed data root";
    EXPECT_EQ(typed_string_roots->front().provenance, "legacy-analysis:13:PDB Universal");
    EXPECT_EQ(typed_string_roots->front().type_state, core::FactState::present);
    const auto string_roots = facade->query()->data_objects_starting_at(repeated_string_addresses, true);
    ASSERT_TRUE(string_roots) << (string_roots ? "" : string_roots.error().message);
    ASSERT_EQ(string_roots->size(), 1U) << "Repeated address inputs must deduplicate to one root";
    EXPECT_EQ(string_roots->front().id, typed_string_roots->front().id);

    const auto string_root_page = facade->query()->data_objects_in_range_page(
        {string_address, string_address}, std::nullopt, 8U);
    ASSERT_TRUE(string_root_page) << (string_root_page ? "" : string_root_page.error().message);
    ASSERT_EQ(string_root_page->objects.size(), 1U);
    EXPECT_EQ(string_root_page->objects.front().id, typed_string_roots->front().id);
    EXPECT_FALSE(string_root_page->has_more);

    const core::Address string_interior{core::AddressSpaceId{"ram"}, string_address.offset + 1U};
    const std::array covering_addresses{string_interior};
    const auto covering_data_objects = facade->query()->data_objects_covering_addresses(covering_addresses);
    ASSERT_TRUE(covering_data_objects)
        << (covering_data_objects ? "" : covering_data_objects.error().message);
    EXPECT_TRUE(std::ranges::any_of(*covering_data_objects, [&](const core::DataObject& data) {
        return data.range.start == string_address && data.range.end.offset >= string_interior.offset;
    })) << "A bounded interior-address lookup must find the selected data object's named-symbol root";

    const auto user_selection_target = std::ranges::find_if(*generic_data_roots, [](const core::DataObject& data) {
        return data.provenance.starts_with("legacy-analysis:") && !data.string_value;
    });
    ASSERT_NE(user_selection_target, generic_data_roots->end());
    core::DataObject user_override = *user_selection_target;
    user_override.id = core::EntityId{"user-selected-over-analyzer-test"};
    user_override.display = "User-selected data interpretation";
    user_override.value = "user-owned-value";
    user_override.value_state = core::FactState::present;
    user_override.provenance = "user-test";
    const core::contracts::CommandRequest user_selection_request{
        core::CommandId{"legacy-analysis-user-selection-command"}, config.id,
        core::CorrelationId{"legacy-analysis-user-selection-correlation"}, std::nullopt, facade->state().revision,
        core::contracts::DefineData{user_override}};
    const auto user_selection = facade->execute(user_selection_request);
    ASSERT_TRUE(user_selection) << (user_selection ? "" : user_selection.error().message);

    // Seed an analyzer-owned row that is absent from the fixture's next complete profile. Reconciliation must retire
    // it through a durable tombstone while leaving this user-selected interpretation intact.
    core::DataObject stale_data;
    stale_data.id = core::EntityId{"data.analysis.object.0x7FFF00000000"};
    stale_data.range = {core::Address{core::AddressSpaceId{"ram"}, 0x7FFF00000000ULL},
                        core::Address{core::AddressSpaceId{"ram"}, 0x7FFF00000000ULL}};
    stale_data.display = "stale analyzer candidate";
    stale_data.value = "stale analyzer value";
    stale_data.value_state = core::FactState::present;
    stale_data.selection = core::CandidateSelectionState::selected;
    stale_data.provenance = "legacy-analysis";
    const core::contracts::CommandRequest stale_data_request{
        core::CommandId{"legacy-analysis-stale-data-command"}, config.id,
        core::CorrelationId{"legacy-analysis-stale-data-correlation"}, std::nullopt, facade->state().revision,
        core::contracts::DefineData{stale_data}};
    const auto stale_data_commit = facade->execute(stale_data_request);
    ASSERT_TRUE(stale_data_commit) << (stale_data_commit ? "" : stale_data_commit.error().message);

    const auto first_symbols = facade->query()->symbols();
    // Imported PE symbols are already loader-owned; this helper counts only identities emitted by the adapter.
    const auto count_legacy_symbols = [](const std::vector<core::Symbol>& symbols) {
        return static_cast<std::size_t>(std::ranges::count_if(
            symbols, [](const core::Symbol& symbol) { return symbol.id.value().starts_with("symbol.legacy-analysis."); }));
    };
    const auto first_legacy_symbol_count = count_legacy_symbols(first_symbols);
    ASSERT_GT(first_legacy_symbol_count, 0U);
    EXPECT_TRUE(std::ranges::any_of(first_symbols, [](const core::Symbol& symbol) {
        return symbol.id.value().starts_with("symbol.legacy-analysis.") && symbol.name == "add" &&
               symbol.source == core::SymbolSource::analysis && symbol.kind == core::SymbolKind::function;
    })) << "Demangled analyzer symbols must survive independently of the temporary context";

    const auto first_functions = facade->query()->functions();
    std::size_t complete_signature_count{};
    std::size_t analysis_signature_count{};
    for (const auto& function : first_functions)
        if (function.signature && !function.signature->parameters.empty()) {
            ++complete_signature_count;
            analysis_signature_count += static_cast<std::size_t>(function.signature->source == "analysis");
        }
    EXPECT_TRUE(std::ranges::any_of(first_functions, [](const core::FunctionSnapshot& function) {
        return function.signature && !function.signature->parameters.empty();
    })) << "Complete analyzer or imported PDB prototypes must be retained in FunctionSnapshot. Signatures: "
        << complete_signature_count << " complete, " << analysis_signature_count << " from analysis";
    EXPECT_FALSE(std::ranges::any_of(first_functions, [](const core::FunctionSnapshot& function) {
        return function.signature && function.signature->source == "analysis" &&
               function.signature->parameters.empty();
    })) << "An empty analysis placeholder must not block native decompiler prototype recovery";
    std::vector<std::pair<core::FunctionKey, core::FunctionSignature>> imported_signatures;
    for (const auto& function : first_functions)
        if (function.signature && function.signature->source == "pdb")
            imported_signatures.emplace_back(function.key, *function.signature);
    ASSERT_FALSE(imported_signatures.empty())
        << "The checked-in fixture PDB must yield at least one canonical imported function signature";
    const auto engine_tick = std::ranges::find_if(first_functions, [](const core::FunctionSnapshot& function) {
        return function.name == "tick" && function.namespace_name == "engine";
    });
    ASSERT_NE(engine_tick, first_functions.end());
    // Only committed legacy stack locations represent the adapter's durable variable facts.
    const auto count_legacy_stack_variables = [](const std::vector<core::FunctionSnapshot>& functions) {
        std::size_t count{};
        for (const auto& function : functions)
            count += static_cast<std::size_t>(std::ranges::count_if(
                function.variables, [](const core::VariableDescription& variable) {
                    return variable.source.starts_with("legacy-analysis-") && variable.committed &&
                           variable.storage_state == core::FactState::present;
                }));
        return count;
    };
    const auto first_stack_variable_count = count_legacy_stack_variables(first_functions);
    ASSERT_GT(first_stack_variable_count, 0U);

    telemetry::SpanCaptureScope repeated_analysis_spans{"analysis.legacy_profile",
                                                        "analysis.legacy_listing_chunks"};
    const auto repeated = facade->analyze();
    ASSERT_TRUE(repeated) << (repeated ? "" : repeated.error().message);
    ASSERT_TRUE(wait_for_project_analysis_quiescence(*facade, runtime->workers(), std::chrono::seconds{10},
                                                     std::chrono::milliseconds{250}));
    const auto repeated_legacy_profile_span = std::ranges::find_if(
        repeated_analysis_spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
            return span.name == "analysis.legacy_profile" &&
                   std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                       return attribute.key == "recode.analysis.pe_metadata_cache";
                   });
        });
    ASSERT_NE(repeated_legacy_profile_span, repeated_analysis_spans.spans().end())
        << "Captured " << repeated_analysis_spans.spans().size()
        << " same-operation spans, but none records the compatibility PE metadata cache";
    const auto repeated_pe_cache_attribute = std::ranges::find(repeated_legacy_profile_span->attributes,
                                                                "recode.analysis.pe_metadata_cache",
                                                                &telemetry::Field::key);
    ASSERT_NE(repeated_pe_cache_attribute, repeated_legacy_profile_span->attributes.end());
    const auto* repeated_pe_cache_status = std::get_if<std::string>(&repeated_pe_cache_attribute->value);
    ASSERT_NE(repeated_pe_cache_status, nullptr);
    EXPECT_EQ(*repeated_pe_cache_status, "session_reuse");
    const auto repeated_memory_source_attribute = std::ranges::find(
        repeated_legacy_profile_span->attributes, "recode.analysis.legacy_memory_source", &telemetry::Field::key);
    ASSERT_NE(repeated_memory_source_attribute, repeated_legacy_profile_span->attributes.end());
    const auto* repeated_memory_source = std::get_if<std::string>(&repeated_memory_source_attribute->value);
    ASSERT_NE(repeated_memory_source, nullptr);
    EXPECT_EQ(*repeated_memory_source, "project_memory_provider");
    const auto repeated_project_query_attribute = std::ranges::find(
        repeated_legacy_profile_span->attributes, "recode.analysis.project_model_read_source.query_bound",
        &telemetry::Field::key);
    ASSERT_NE(repeated_project_query_attribute, repeated_legacy_profile_span->attributes.end());
    const auto* repeated_project_query_bound = std::get_if<bool>(&repeated_project_query_attribute->value);
    ASSERT_NE(repeated_project_query_bound, nullptr);
    EXPECT_TRUE(*repeated_project_query_bound);
    const auto repeated_listing_chunk_span = std::ranges::find_if(
        repeated_analysis_spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
            return span.name == "analysis.legacy_listing_chunks";
        });
    ASSERT_NE(repeated_listing_chunk_span, repeated_analysis_spans.spans().end())
        << "Captured " << repeated_analysis_spans.spans().size()
        << " listing reconciliation spans, but none belongs to the repeated profile";
    const auto repeated_chunk_event_count_attribute = std::ranges::find(
        repeated_listing_chunk_span->attributes, "recode.storage.listing.chunk_event_count", &telemetry::Field::key);
    ASSERT_NE(repeated_chunk_event_count_attribute, repeated_listing_chunk_span->attributes.end());
    const auto* repeated_chunk_event_count =
        std::get_if<std::int64_t>(&repeated_chunk_event_count_attribute->value);
    ASSERT_NE(repeated_chunk_event_count, nullptr);
    EXPECT_EQ(*repeated_chunk_event_count, 0)
        << "A converged full profile must not republish unchanged Listing scopes";
    const auto repeated_listing_added_attribute = std::ranges::find(
        repeated_listing_chunk_span->attributes, "recode.storage.listing.added_instruction_count",
        &telemetry::Field::key);
    ASSERT_NE(repeated_listing_added_attribute, repeated_listing_chunk_span->attributes.end());
    const auto* repeated_listing_added = std::get_if<std::int64_t>(&repeated_listing_added_attribute->value);
    ASSERT_NE(repeated_listing_added, nullptr);
    EXPECT_EQ(*repeated_listing_added, 0);
    const auto repeated_listing_changed_attribute = std::ranges::find(
        repeated_listing_chunk_span->attributes, "recode.storage.listing.changed_instruction_count",
        &telemetry::Field::key);
    ASSERT_NE(repeated_listing_changed_attribute, repeated_listing_chunk_span->attributes.end());
    const auto* repeated_listing_changed = std::get_if<std::int64_t>(&repeated_listing_changed_attribute->value);
    ASSERT_NE(repeated_listing_changed, nullptr);
    const auto repeated_listing_first_difference_attribute = std::ranges::find(
        repeated_listing_chunk_span->attributes, "recode.storage.listing.first_changed_instruction_field",
        &telemetry::Field::key);
    const auto* repeated_listing_first_difference =
        repeated_listing_first_difference_attribute == repeated_listing_chunk_span->attributes.end()
            ? nullptr
            : std::get_if<std::string>(&repeated_listing_first_difference_attribute->value);
    const auto repeated_listing_first_address_attribute = std::ranges::find(
        repeated_listing_chunk_span->attributes, "recode.storage.listing.first_changed_instruction_address",
        &telemetry::Field::key);
    const auto* repeated_listing_first_address =
        repeated_listing_first_address_attribute == repeated_listing_chunk_span->attributes.end()
            ? nullptr
            : std::get_if<std::int64_t>(&repeated_listing_first_address_attribute->value);
    const auto repeated_listing_first_detail_attribute = std::ranges::find(
        repeated_listing_chunk_span->attributes, "recode.storage.listing.first_changed_instruction_detail",
        &telemetry::Field::key);
    const auto* repeated_listing_first_detail =
        repeated_listing_first_detail_attribute == repeated_listing_chunk_span->attributes.end()
            ? nullptr
            : std::get_if<std::string>(&repeated_listing_first_detail_attribute->value);
    EXPECT_EQ(*repeated_listing_changed, 0)
        << "Changed listing address="
        << (repeated_listing_first_address ? std::to_string(*repeated_listing_first_address) : "<not reported>")
        << " field=" << (repeated_listing_first_difference ? *repeated_listing_first_difference : "<not reported>")
        << " detail=" << (repeated_listing_first_detail ? *repeated_listing_first_detail : "<not reported>");
    const auto repeated_event_history = read_project_event_history(config);
    ASSERT_TRUE(repeated_event_history) << (repeated_event_history ? "" : repeated_event_history.error().message);
    EXPECT_GE(std::ranges::count_if(*repeated_event_history, [](const core::events::EventEnvelope& event) {
                  return event.event_type == "DataObjectStateChanged";
              }),
              durable_data_event_count + 3U)
        << "The two explicit definitions and at least one analyzer selection-state update append snapshots";
    const std::array selected_root_address{user_selection_target->range.start};
    const auto selected_root = facade->query()->data_objects_starting_at(selected_root_address, true);
    ASSERT_TRUE(selected_root) << (selected_root ? "" : selected_root.error().message);
    ASSERT_EQ(selected_root->size(), 1U);
    EXPECT_EQ(selected_root->front().id.value(), "user-selected-over-analyzer-test");
    EXPECT_EQ(selected_root->front().display, "User-selected data interpretation");
    EXPECT_TRUE(std::ranges::any_of(*repeated_event_history, [](const core::events::EventEnvelope& event) {
        return event.event_type == "DataObjectRemoved" &&
               event.aggregate_id == "data.analysis.object.0x7FFF00000000";
    })) << "A missing analyzer-owned data object must be removed from current state";
    EXPECT_EQ(count_legacy_symbols(facade->query()->symbols()), first_legacy_symbol_count)
        << "Stable symbol snapshot IDs must not duplicate analyzer symbols on repeated analysis";
    EXPECT_EQ(count_legacy_stack_variables(facade->query()->functions()), first_stack_variable_count)
        << "Analyzer-owned variables must be replaced by identity instead of accumulating";
    const auto repeated_functions = facade->query()->functions();
    for (const auto& [key, signature] : imported_signatures) {
        const auto repeated_function = std::ranges::find(repeated_functions, key, &core::FunctionSnapshot::key);
        ASSERT_NE(repeated_function, repeated_functions.end());
        ASSERT_TRUE(repeated_function->signature);
        EXPECT_EQ(repeated_function->signature->source, "pdb");
        EXPECT_EQ(repeated_function->signature->parameters.size(), signature.parameters.size());
        for (std::size_t parameter = 0U; parameter < signature.parameters.size(); ++parameter) {
            EXPECT_EQ(repeated_function->signature->parameters[parameter].name, signature.parameters[parameter].name);
            EXPECT_EQ(repeated_function->signature->parameters[parameter].type,
                      signature.parameters[parameter].type);
        }
    }

    telemetry::SpanCaptureScope third_analysis_spans{"analysis.legacy_profile", "analysis.legacy_listing_chunks"};
    const auto third_repeated = facade->analyze();
    ASSERT_TRUE(third_repeated) << (third_repeated ? "" : third_repeated.error().message);
    ASSERT_TRUE(wait_for_project_analysis_quiescence(*facade, runtime->workers(), std::chrono::seconds{10},
                                                     std::chrono::milliseconds{250}));
    const auto third_listing_span = std::ranges::find_if(
        third_analysis_spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
            return span.name == "analysis.legacy_listing_chunks";
        });
    ASSERT_NE(third_listing_span, third_analysis_spans.spans().end());
    const auto third_chunk_count_attribute = std::ranges::find(
        third_listing_span->attributes, "recode.storage.listing.chunk_event_count", &telemetry::Field::key);
    ASSERT_NE(third_chunk_count_attribute, third_listing_span->attributes.end());
    const auto* third_chunk_count = std::get_if<std::int64_t>(&third_chunk_count_attribute->value);
    ASSERT_NE(third_chunk_count, nullptr);
    const auto third_changed_count_attribute = std::ranges::find(
        third_listing_span->attributes, "recode.storage.listing.changed_instruction_count", &telemetry::Field::key);
    ASSERT_NE(third_changed_count_attribute, third_listing_span->attributes.end());
    const auto* third_changed_count = std::get_if<std::int64_t>(&third_changed_count_attribute->value);
    ASSERT_NE(third_changed_count, nullptr);
    EXPECT_EQ(*third_chunk_count, 0);
    EXPECT_EQ(*third_changed_count, 0);

    const auto string_before_partial = facade->query()->data_objects_starting_at(repeated_string_addresses, true);
    ASSERT_TRUE(string_before_partial) << (string_before_partial ? "" : string_before_partial.error().message);
    ASSERT_EQ(string_before_partial->size(), 1U);
    EXPECT_EQ(string_before_partial->front().provenance, "legacy-analysis:13:PDB Universal");
    constexpr std::string_view legacy_analysis_symbol_prefix{"symbol.legacy-analysis."};
    std::set<std::string> legacy_symbol_ids_before_partial;
    for (const auto& symbol : facade->query()->symbols())
        if (symbol.id.value().starts_with(legacy_analysis_symbol_prefix))
            legacy_symbol_ids_before_partial.insert(symbol.id.value());
    ASSERT_FALSE(legacy_symbol_ids_before_partial.empty());
    const auto reference_data_before_partial = facade->query()->data_objects_by_provenance_page(
        "legacy-analysis:9:Reference", {}, core::contracts::maximum_project_model_enumeration_page_size);
    ASSERT_TRUE(reference_data_before_partial)
        << (reference_data_before_partial ? "" : reference_data_before_partial.error().message);
    ASSERT_FALSE(reference_data_before_partial->empty())
        << "The complete profile should persist Reference-owned data for the partial-run preservation check";
    const auto event_history_before_partial = read_project_event_history(config);
    ASSERT_TRUE(event_history_before_partial)
        << (event_history_before_partial ? "" : event_history_before_partial.error().message);
    const auto last_event_sequence_before_partial = event_history_before_partial->empty()
                                                        ? std::uint64_t{}
                                                        : event_history_before_partial->back().global_sequence;
    std::set<std::string> reference_data_ids_before_partial;
    for (const auto& data : *reference_data_before_partial)
        reference_data_ids_before_partial.insert(data.id.value());
    recode::analyzer::AnalysisOptions selected_profile;
    selected_profile.ascii_minimum_length = 1024U;
    const auto partial = facade->analyze(selected_profile);
    ASSERT_TRUE(partial) << (partial ? "" : partial.error().message);
    ASSERT_TRUE(wait_for_project_analysis_quiescence(*facade, runtime->workers(), std::chrono::seconds{10},
                                                     std::chrono::milliseconds{250}));
    const auto string_after_partial = facade->query()->data_objects_starting_at(repeated_string_addresses, true);
    ASSERT_TRUE(string_after_partial) << (string_after_partial ? "" : string_after_partial.error().message);
    ASSERT_EQ(string_after_partial->size(), 1U)
        << "The partial profile must leave one selected interpretation at this address";
    EXPECT_TRUE(string_after_partial->front().provenance.starts_with("legacy-analysis:"));
    const auto user_root_after_partial = facade->query()->data_objects_starting_at(selected_root_address, true);
    ASSERT_TRUE(user_root_after_partial) << (user_root_after_partial ? "" : user_root_after_partial.error().message);
    ASSERT_EQ(user_root_after_partial->size(), 1U);
    EXPECT_EQ(user_root_after_partial->front().id.value(), "user-selected-over-analyzer-test");
    const auto symbols_after_partial = facade->query()->symbols();
    const auto partial_event_history = read_project_event_history(config);
    ASSERT_TRUE(partial_event_history) << (partial_event_history ? "" : partial_event_history.error().message);
    const auto reference_data_after_partial = facade->query()->data_objects_by_provenance_page(
        "legacy-analysis:9:Reference", {}, core::contracts::maximum_project_model_enumeration_page_size);
    ASSERT_TRUE(reference_data_after_partial)
        << (reference_data_after_partial ? "" : reference_data_after_partial.error().message);
    std::set<std::string> reference_data_ids_after_partial;
    for (const auto& data : *reference_data_after_partial)
        reference_data_ids_after_partial.insert(data.id.value());
    for (const auto& data_id : reference_data_ids_before_partial) {
        EXPECT_TRUE(reference_data_ids_after_partial.contains(data_id))
            << "A selected profile must preserve omitted durable Reference data: " << data_id;
        EXPECT_FALSE(std::ranges::any_of(*partial_event_history, [&](const auto& event) {
            return event.global_sequence > last_event_sequence_before_partial &&
                   event.event_type == "DataObjectRemoved" && event.aggregate_id == data_id;
        })) << "A partial analyzer context cannot prove that an omitted Reference output was deleted: " << data_id;
    }
    for (const auto& symbol_id : legacy_symbol_ids_before_partial) {
        EXPECT_TRUE(std::ranges::any_of(symbols_after_partial, [&](const core::Symbol& symbol) {
            return symbol.id.value() == symbol_id;
        })) << "A partial analyzer context cannot retire a previously persisted legacy symbol";
        const auto prior_event_count = std::ranges::count_if(*repeated_event_history, [&](const auto& event) {
            return event.event_type == "SymbolStateChanged" && event.aggregate_id == symbol_id;
        });
        const auto current_event_count = std::ranges::count_if(*partial_event_history, [&](const auto& event) {
            return event.event_type == "SymbolStateChanged" && event.aggregate_id == symbol_id;
        });
        EXPECT_EQ(current_event_count, prior_event_count)
            << "An identical content-addressed symbol must not receive another persisted event";
    }

    facade->close();
    runtime->shutdown();
}

/// Exercises PE loading, function/listing persistence, reanalysis stability, rename, and decompilation.
TEST(ProjectRuntimeTest, RealExecutableCompletesNativePipeline) {
    const auto fixture = std::filesystem::path(RECODE_PROJECT_FIXTURE_DIR) / "services" / "analyzers" / "tests" /
                         "data" / "test_analyzers_integration_core.exe";
    const auto specification =
        std::filesystem::path(RECODE_PROJECT_FIXTURE_DIR) / "services" / "sleigh" / "specifications" / "x86-64.sla";
    ProjectConfig config;
    config.id = core::ProjectId{"end-to-end-project"};
    config.directory = test_directory();
    config.promote_legacy_analysis = true;
    config.automatic_analysis_enabled = false;
    config.preserve_existing_listing_scopes = true;
    config.primary_artifact = core::BinaryArtifact{
        core::ArtifactId{"primary"}, "test.exe", "PE", fixture.string(), 0, "fixture", "x86-64", true};
    set_primary_test_artifact_identity(config);
    config.sleigh_specification = specification;
    auto runtime = std::make_shared<RuntimeCore>(RuntimeConfig{recode::runtime::workers::WorkerPoolConfig{2, 64}});
    auto opened = recode::runtime::api::ProjectFacade::open(runtime, config);
    ASSERT_TRUE(opened) << (opened ? "" : opened.error().message);
    auto facade = *opened;
    const auto loaded = facade->load();
    ASSERT_TRUE(loaded) << (loaded ? "" : loaded.error().message);
    EXPECT_GT(loaded->memory_regions, 0U);
    EXPECT_GT(loaded->decoded_instructions, 0U);
    ASSERT_TRUE(loaded->entry_function);
    const auto collect_listing_instructions = [&](const auto& query) -> core::Result<std::vector<core::Instruction>> {
        std::vector<core::Instruction> instructions;
        std::optional<core::contracts::ListingQueryCursor> cursor;
        do {
            auto page = query->listing_cursor_page(
                std::nullopt, cursor, core::contracts::maximum_listing_query_page_size,
                core::contracts::ListingQueryDirection::forward, {},
                core::contracts::QueryAccessPattern::sequential_scan);
            if (!page)
                return std::unexpected(page.error());
            instructions.reserve(instructions.size() + page->records.size());
            for (const auto& record : page->records)
                instructions.push_back(record.instruction);
            if (!page->has_more)
                break;
            if (!page->next_cursor)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::projection_failure,
                    "Listing cursor omitted its continuation while initial instructions were captured"));
            cursor = page->next_cursor;
        } while (true);
        return instructions;
    };
    const auto initial_listing_instructions = collect_listing_instructions(facade->query());
    ASSERT_TRUE(initial_listing_instructions)
        << (initial_listing_instructions ? "" : initial_listing_instructions.error().message);
    ASSERT_FALSE(initial_listing_instructions->empty());
    const auto initial_entry_listing = facade->query()->lookup_listing_address(loaded->entry_function->entry);
    ASSERT_TRUE(initial_entry_listing) << (initial_entry_listing ? "" : initial_entry_listing.error().message);
    ASSERT_TRUE(initial_entry_listing->instruction)
        << "PrimaryBinaryLoader should publish one canonical entry instruction before the full profile runs";
    const auto initial_entry_instruction = initial_entry_listing->instruction->instruction;
    ASSERT_TRUE(wait_for_project_analysis_quiescence(*facade, runtime->workers(), std::chrono::seconds{10},
                                                     std::chrono::milliseconds{250}));

    const auto analysis_begin = facade->state().revision;
    const auto analyzed = facade->analyze();
    ASSERT_TRUE(analyzed) << (analyzed ? "" : analyzed.error().message);
    ASSERT_TRUE(wait_for_project_analysis_quiescence(*facade, runtime->workers(), std::chrono::seconds{10},
                                                     std::chrono::milliseconds{250}));
    const auto analyzer_bookmarks = facade->listing_bookmarks_page(std::nullopt, {}, 512U);
    ASSERT_TRUE(analyzer_bookmarks) << (analyzer_bookmarks ? "" : analyzer_bookmarks.error().message);
    ASSERT_TRUE(std::ranges::any_of(analyzer_bookmarks->items, [](const auto& bookmark) {
        return bookmark.source == "analysis";
    })) << "Legacy analyzer bookmarks must be promoted into the durable project projection";
    const auto first_analysis_bookmark_count = analyzer_bookmarks->items.size();
    const auto promoted_entry_listing = facade->query()->lookup_listing_address(loaded->entry_function->entry);
    ASSERT_TRUE(promoted_entry_listing) << (promoted_entry_listing ? "" : promoted_entry_listing.error().message);
    ASSERT_TRUE(promoted_entry_listing->instruction)
        << "The completed compatibility profile must update the canonical decode, not add a duplicate candidate";
    EXPECT_EQ(promoted_entry_listing->instruction->instruction.key.address,
              initial_entry_instruction.key.address);
    EXPECT_EQ(promoted_entry_listing->instruction->instruction.length, initial_entry_instruction.length);
    EXPECT_EQ(promoted_entry_listing->instruction->instruction.mnemonic, initial_entry_instruction.mnemonic);
    EXPECT_EQ(promoted_entry_listing->instruction->instruction.bytes.values(),
              initial_entry_instruction.bytes.values());
    const auto promoted_listing_instructions = collect_listing_instructions(facade->query());
    ASSERT_TRUE(promoted_listing_instructions)
        << (promoted_listing_instructions ? "" : promoted_listing_instructions.error().message);
    std::map<std::uint64_t, std::vector<const core::Instruction*>> promoted_by_address;
    for (const auto& instruction : *promoted_listing_instructions)
        promoted_by_address[instruction.key.address.offset].push_back(&instruction);
    std::set<std::uint64_t> no_return_fallthrough_addresses;
    for (const auto& instruction : *initial_listing_instructions) {
        if ((instruction.flow.kind != core::FlowKind::call &&
             instruction.flow.kind != core::FlowKind::conditional_call) ||
            !instruction.flow.target || instruction.length == 0U ||
            instruction.key.address.offset > std::numeric_limits<std::uint64_t>::max() - instruction.length)
            continue;
        const auto callee = facade->query()->function_at(*instruction.flow.target);
        if (callee && callee->no_return)
            no_return_fallthrough_addresses.emplace(instruction.key.address.offset + instruction.length);
    }
    for (const auto& initial : *initial_listing_instructions) {
        const auto at_address = promoted_by_address.find(initial.key.address.offset);
        if (initial.key.address.space.name() == "ram" &&
            no_return_fallthrough_addresses.contains(initial.key.address.offset)) {
            EXPECT_EQ(at_address, promoted_by_address.end())
                << "Default analysis should remove the loader's speculative instruction after a non-returning call at "
                << core::format_address(initial.key.address);
            continue;
        }
        ASSERT_NE(at_address, promoted_by_address.end())
            << "The canonical analysis stream must retain the initial loader address "
            << core::format_address(initial.key.address);
        EXPECT_EQ(at_address->second.size(), 1U)
            << "Listing must expose one instruction candidate per address after analysis at "
            << core::format_address(initial.key.address);
        std::size_t identical_rows{};
        identical_rows = static_cast<std::size_t>(std::ranges::count_if(
            at_address->second, [&](const auto* current) {
                return current->key.address.space == initial.key.address.space && current->length == initial.length &&
                       current->mnemonic == initial.mnemonic && current->bytes == initial.bytes;
            }));
        EXPECT_EQ(identical_rows, 1U)
            << "Initial loader instruction at " << core::format_address(initial.key.address)
            << " must survive once after the complete profile";
    }
    const auto first_functions = facade->query()->functions();
    ASSERT_FALSE(first_functions.empty());
    const auto repeated = facade->analyze();
    ASSERT_TRUE(repeated) << (repeated ? "" : repeated.error().message);
    ASSERT_TRUE(wait_for_project_analysis_quiescence(*facade, runtime->workers(), std::chrono::seconds{10},
                                                     std::chrono::milliseconds{250}));
    const auto repeated_analyzer_bookmarks = facade->listing_bookmarks_page(std::nullopt, {}, 512U);
    ASSERT_TRUE(repeated_analyzer_bookmarks)
        << (repeated_analyzer_bookmarks ? "" : repeated_analyzer_bookmarks.error().message);
    EXPECT_EQ(repeated_analyzer_bookmarks->items.size(), first_analysis_bookmark_count)
        << "Stable analyzer bookmark identities must update existing rows instead of duplicating them";
    const auto repeated_entry_listing = facade->query()->lookup_listing_address(loaded->entry_function->entry);
    ASSERT_TRUE(repeated_entry_listing) << (repeated_entry_listing ? "" : repeated_entry_listing.error().message);
    ASSERT_TRUE(repeated_entry_listing->instruction)
        << "Repeated full profiles must keep reusing the canonical candidate owner";
    const auto analysis_end = facade->state().revision;
    const auto repeated_functions = facade->query()->functions();
    ASSERT_EQ(repeated_functions.size(), first_functions.size())
        << "Repeated analysis added " << (repeated_functions.size() > first_functions.size()
                                              ? repeated_functions.size() - first_functions.size()
                                              : 0U)
        << " functions; first keys="
        << ([&] {
               std::string keys;
               for (const auto& function : first_functions) {
                   if (!keys.empty()) keys += ", ";
                   keys += function.key.entity.value() + "@" + core::format_address(function.key.entry);
               }
               return keys;
           })()
        << "; repeated-only keys="
        << ([&] {
               std::string keys;
               for (const auto& function : repeated_functions) {
                   if (std::ranges::none_of(first_functions, [&](const auto& first) {
                           return first.key == function.key;
                       })) {
                       if (!keys.empty()) keys += ", ";
                       keys += function.key.entity.value() + "@" + core::format_address(function.key.entry);
                   }
               }
               return keys;
           })();
    for (std::size_t index = 0; index < first_functions.size(); ++index) {
        EXPECT_EQ(repeated_functions[index].key, first_functions[index].key);
        EXPECT_EQ(repeated_functions[index].body.ranges(), first_functions[index].body.ranges());
    }
    const auto selected = repeated_functions.front();
    const auto instructions = facade->query()->instructions_in(selected.body);
    ASSERT_FALSE(instructions.empty());
    EXPECT_TRUE(std::ranges::all_of(instructions, [&](const auto& instruction) {
        return selected.body.contains(instruction.key.address);
    }));

    // Reopening an imported project may seed a bounded native entry/export window, but it must not unpublish the
    // other canonical listing scopes produced by the complete project analysis.
    const auto before_reload = collect_listing_instructions(facade->query());
    ASSERT_TRUE(before_reload) << (before_reload ? "" : before_reload.error().message);
    ASSERT_FALSE(before_reload->empty());
    const auto retained_instruction = before_reload->back();
    const auto reloaded = facade->load();
    ASSERT_TRUE(reloaded) << (reloaded ? "" : reloaded.error().message);
    const auto after_reload = collect_listing_instructions(facade->query());
    ASSERT_TRUE(after_reload) << (after_reload ? "" : after_reload.error().message);
    EXPECT_TRUE(std::ranges::any_of(*after_reload, [&](const auto& instruction) {
        return instruction.key.address == retained_instruction.key.address &&
               instruction.bytes == retained_instruction.bytes;
    })) << "Reopening a migrated project must retain listing chunks outside the native seed windows; address="
        << core::format_address(retained_instruction.key.address)
        << ", before_count=" << before_reload->size() << ", after_count=" << after_reload->size();

    const core::contracts::CommandRequest rename{
        core::CommandId{"rename-command"}, config.id, core::CorrelationId{"rename-correlation"}, std::nullopt,
        facade->state().revision,
        core::contracts::RenameFunction{selected.key, "entry<renamed>", "user"}};
    const auto renamed = facade->execute(rename);
    ASSERT_TRUE(renamed) << (renamed ? "" : renamed.error().message);
    ASSERT_TRUE(facade->query()->function_at(selected.key.entry));
    EXPECT_EQ(facade->query()->function_at(selected.key.entry)->name, "entry_renamed");
    EXPECT_EQ(facade->query()->function_at(selected.key.entry)->source_name, "entry<renamed>");

    auto decompilation = facade->decompile(selected.key);
    const auto result = decompilation.get();
    ASSERT_TRUE(result) << (result ? "" : result.error().message);
    EXPECT_EQ(decompilation.control()->status(), recode::runtime::workers::OperationStatus::completed);
    EXPECT_EQ(result->function, selected.key);
    EXPECT_FALSE(result->c_source.empty());
    EXPECT_FALSE(result->markup_nodes.empty());
    EXPECT_FALSE(result->instruction_provenance.empty());

    // Force one durable successor to cover pending coalescing, running-successor generation fencing, and atomic
    // artifact publication through the runtime queue rather than a transient RPC decompiler task.
    const auto durable_artifact = facade->materialize_durable_artifact(
        selected.key.entity.value(), std::chrono::minutes{2}, true);
    ASSERT_TRUE(durable_artifact) << (durable_artifact ? "" : durable_artifact.error().message);
    EXPECT_EQ(durable_artifact->function_identity, selected.key.entity.value());
    EXPECT_NE(durable_artifact->artifact_json.find("rpcBuildInput"), std::string::npos);
    const auto cached_durable_artifact = facade->materialize_durable_artifact(selected.key.entity.value());
    ASSERT_TRUE(cached_durable_artifact)
        << (cached_durable_artifact ? "" : cached_durable_artifact.error().message);
    EXPECT_EQ(cached_durable_artifact->task_id, durable_artifact->task_id);

    std::vector<core::FunctionSnapshot> batch_functions;
    const auto batch_count = std::min<std::size_t>(5U, repeated_functions.size());
    batch_functions.reserve(batch_count);
    for (std::size_t index = 0; index < batch_count; ++index)
        batch_functions.push_back(repeated_functions[index]);
    std::vector<std::size_t> wave_sizes;
    std::vector<core::EntityId> batched_functions;
    const auto batch = facade->decompile_batch(batch_functions, [&](std::size_t offset,
                                                                std::span<const core::Decompilation> wave) {
        EXPECT_EQ(offset, batched_functions.size());
        wave_sizes.push_back(wave.size());
        for (const auto& item : wave) {
            EXPECT_FALSE(item.c_source.empty());
            batched_functions.push_back(item.function.entity);
        }
        return core::Result<void>{};
    });
    ASSERT_TRUE(batch) << (batch ? "" : batch.error().message);
    ASSERT_EQ(batched_functions.size(), batch_functions.size());
    EXPECT_EQ(wave_sizes, (std::vector<std::size_t>{2U, 2U, 1U}));
    for (std::size_t index = 0; index < batch_functions.size(); ++index)
        EXPECT_EQ(batched_functions[index], batch_functions[index].key.entity);

    facade->close();
    runtime->shutdown();
    const auto history = read_project_event_history(config);
    ASSERT_TRUE(history) << (history ? "" : history.error().message);
    bool direct_function_snapshot_written{};
    for (const auto& event : *history) {
        if (event.global_sequence <= analysis_begin.value || event.global_sequence > analysis_end.value)
            continue;
        direct_function_snapshot_written |= event.event_type == "FunctionStateChanged";
    }
    EXPECT_TRUE(direct_function_snapshot_written)
        << "A full analyzer run must persist its function bodies as ordinary FunctionSnapshot state";
    std::error_code error;
    std::filesystem::remove_all(config.directory, error);
    EXPECT_FALSE(error) << error.message();
}

TEST(ProjectRuntimeTest, FreshOnboardingDefersAutomaticAnalysisUntilExplicitProfileCompletes) {
    const auto fixture = std::filesystem::path{RECODE_PROJECT_FIXTURE_DIR} / "services" / "analyzers" / "tests" /
                         "data" / "test_analyzers_integration_core.exe";
    const auto specification =
        std::filesystem::path{RECODE_PROJECT_FIXTURE_DIR} / "services" / "sleigh" / "specifications" / "x86-64.sla";
    ProjectConfig config;
    config.id = core::ProjectId{"onboarding-deferred-analysis-project"};
    config.directory = std::filesystem::temp_directory_path() /
                       ("recode-onboarding-deferred-analysis-" +
                        std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    config.primary_artifact = core::BinaryArtifact{
        core::ArtifactId{"primary"}, "test.exe", "PE", fixture.string(), 0U, "fixture", "x86-64", true};
    set_primary_test_artifact_identity(config);
    config.sleigh_specification = specification;
    config.automatic_analysis_enabled = false;

    std::error_code filesystem_error;
    std::filesystem::remove_all(config.directory, filesystem_error);
    ASSERT_FALSE(filesystem_error) << filesystem_error.message();

    auto workers = std::make_shared<recode::runtime::workers::WorkerPool>(
        recode::runtime::workers::WorkerPoolConfig{2U, 64U});
    auto bus = std::make_shared<recode::runtime::event_bus::EventBus>();
    std::mutex observed_mutex;
    std::condition_variable observed_condition;
    std::size_t analysis_run_event_count{};
    const auto observer = bus->subscribe(config.id, [&](const core::events::EventEnvelope& event) {
        if (event.event_type != "AnalysisRunStateChanged")
            return;
        {
            std::scoped_lock lock(observed_mutex);
            ++analysis_run_event_count;
        }
        observed_condition.notify_all();
    });
    auto opened = recode::runtime::project::ProjectSession::open(config, workers, bus);
    ASSERT_TRUE(opened) << (opened ? "" : opened.error().message);
    auto session = std::move(*opened);

    const auto loaded = session->load_primary_binary();
    ASSERT_TRUE(loaded) << (loaded ? "" : loaded.error().message);
    ASSERT_GT(loaded->decoded_instructions, 0U);
    {
        std::unique_lock lock(observed_mutex);
        EXPECT_FALSE(observed_condition.wait_for(lock, std::chrono::milliseconds{300},
                                                 [&] { return analysis_run_event_count != 0U; }))
            << "Project creation and binary loading must not start analysis before the user selects Analyze";
        EXPECT_EQ(analysis_run_event_count, 0U);
    }

    bus->unsubscribe(observer);
    session->close();
    session.reset();
    workers->shutdown();
    std::filesystem::remove_all(config.directory, filesystem_error);
    EXPECT_FALSE(filesystem_error) << filesystem_error.message();
}

/// Verifies a 16-worker pool allows fourteen decompilers while keeping capacity outside the background queue.
TEST(ProjectRuntimeTest, DurableDecompilationQueueReservesSharedWorkersForProjectOperations) {
    ProjectConfig config;
    config.id = core::ProjectId{"durable-decompilation-interactive-reserve-project"};
    config.directory = std::filesystem::temp_directory_path() /
                       ("recode-decompilation-fourteen-worker-" +
                        std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::error_code filesystem_error;
    std::filesystem::remove_all(config.directory, filesystem_error);
    ASSERT_FALSE(filesystem_error) << filesystem_error.message();

    auto workers = std::make_shared<recode::runtime::workers::WorkerPool>(
        recode::runtime::workers::WorkerPoolConfig{16U, 64U});
    auto bus = std::make_shared<recode::runtime::event_bus::EventBus>();
    auto opened = recode::runtime::project::ProjectSession::open(config, workers, bus);
    ASSERT_TRUE(opened) << (opened ? "" : opened.error().message);
    auto session = std::move(*opened);

    const auto configuration = session->runtime_task_configuration();
    ASSERT_TRUE(configuration) << (configuration ? "" : configuration.error().message);
    EXPECT_EQ(configuration->concurrency_limit, 14U);

    session->close();
    session.reset();
    workers->shutdown();
    std::filesystem::remove_all(config.directory, filesystem_error);
    EXPECT_FALSE(filesystem_error) << filesystem_error.message();
}

/// Verifies project-open indexing does not admit decompilation work before explicit user action.
TEST(ProjectRuntimeTest, BackfillIndexesFunctionsWithoutAutomaticDecompilationAdmission) {
    const auto fixture = std::filesystem::path{RECODE_PROJECT_FIXTURE_DIR} / "services" / "analyzers" / "tests" /
                         "data" / "test_analyzers_integration_core.exe";
    const auto specification =
        std::filesystem::path{RECODE_PROJECT_FIXTURE_DIR} / "services" / "sleigh" / "specifications" / "x86-64.sla";
    ProjectConfig config;
    config.id = core::ProjectId{"deferred-decompilation-no-auto-admission-project"};
    config.directory = std::filesystem::temp_directory_path() /
                       ("recode-deferred-decompilation-no-auto-admission-" +
                        std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    config.primary_artifact = core::BinaryArtifact{
        core::ArtifactId{"primary"}, "test.exe", "PE", fixture.string(), 0U, "fixture", "x86-64", true};
    set_primary_test_artifact_identity(config);
    config.sleigh_specification = specification;
    config.automatic_analysis_enabled = false;
    config.defer_task_dispatch_until_callbacks_registered = true;

    std::error_code filesystem_error;
    std::filesystem::remove_all(config.directory, filesystem_error);
    ASSERT_FALSE(filesystem_error) << filesystem_error.message();
    auto workers = std::make_shared<recode::runtime::workers::WorkerPool>(
        recode::runtime::workers::WorkerPoolConfig{2U, 64U});
    auto opened = recode::runtime::project::ProjectSession::open(
        config, workers, std::make_shared<recode::runtime::event_bus::EventBus>());
    ASSERT_TRUE(opened) << (opened ? "" : opened.error().message);
    auto session = std::move(*opened);
    const auto loaded = session->load_primary_binary();
    ASSERT_TRUE(loaded) << (loaded ? "" : loaded.error().message);
    const auto functions = session->query()->functions();
    const auto local_function_count = std::ranges::count_if(
        functions, [](const auto& function) { return !function.external; });
    ASSERT_GT(local_function_count, 2U);

    session->set_generated_project_headers_publisher([] { return core::Result<void>{}; });
    const auto enabled = session->enable_decompilation_processing();
    ASSERT_TRUE(enabled) << (enabled ? "" : enabled.error().message);

    bool enumeration_complete{};
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds{10};
    while (!enumeration_complete && std::chrono::steady_clock::now() < deadline) {
        const auto progress = session->runtime_dependency_backfill_progress();
        ASSERT_TRUE(progress) << (progress ? "" : progress.error().message);
        if (progress->has_value())
            enumeration_complete = progress->value().enumeration_complete;
        if (!enumeration_complete)
            std::this_thread::sleep_for(std::chrono::milliseconds{20});
    }
    EXPECT_TRUE(enumeration_complete) << "The dependency index scan must finish even when task admission is deferred";
    const auto backfill_progress = session->runtime_dependency_backfill_progress();
    ASSERT_TRUE(backfill_progress) << (backfill_progress ? "" : backfill_progress.error().message);
    ASSERT_TRUE(backfill_progress->has_value());
    EXPECT_EQ(backfill_progress->value().automatic_admission_count, 0U);
    const auto counts = session->runtime_task_counts();
    ASSERT_TRUE(counts) << (counts ? "" : counts.error().message);
    EXPECT_EQ(counts->pending + counts->running + counts->retry_wait + counts->completed + counts->failed +
                  counts->cancelled + counts->superseded + counts->paused,
              0U) << "Backfill must index function inputs without creating decompilation tasks";

    core::DataTypeDescriptor metadata_type;
    metadata_type.id = "backfill-safe-metadata-type";
    metadata_type.name = "BackfillSafeMetadataType";
    metadata_type.kind = core::DataTypeKind::structure;
    metadata_type.size = 4U;
    metadata_type.alignment = 4U;
    const auto metadata_revision = session->upsert_data_type(metadata_type);
    ASSERT_TRUE(metadata_revision) << (metadata_revision ? "" : metadata_revision.error().message);
    const auto after_metadata = session->runtime_dependency_backfill_progress();
    ASSERT_TRUE(after_metadata) << (after_metadata ? "" : after_metadata.error().message);
    ASSERT_TRUE(after_metadata->has_value());
    EXPECT_EQ(after_metadata->value().project_revision, metadata_revision->value);
    EXPECT_TRUE(after_metadata->value().enumeration_complete)
        << "A type-only edit must not restart the complete function registry scan";
    EXPECT_EQ(after_metadata->value().cursor_function_identity, backfill_progress->value().cursor_function_identity);

    session->close();
    session.reset();
    workers->shutdown();
    std::filesystem::remove_all(config.directory, filesystem_error);
    EXPECT_FALSE(filesystem_error) << filesystem_error.message();
}

/// Verifies data-like sections use a separate durable queue with bounded pool-derived concurrency.
TEST(ProjectRuntimeTest, QueuesDataLikeSectionsOnTheBoundedMasmLane) {
    const auto fixture = std::filesystem::path{RECODE_PROJECT_FIXTURE_DIR} / "services" / "analyzers" / "tests" /
                         "data" / "test_analyzers_integration_core.exe";
    const auto specification =
        std::filesystem::path{RECODE_PROJECT_FIXTURE_DIR} / "services" / "sleigh" / "specifications" / "x86-64.sla";
    ProjectConfig config;
    config.id = core::ProjectId{"masm-data-section-queue-project"};
    config.directory = std::filesystem::temp_directory_path() /
                       ("recode-masm-data-section-queue-" +
                        std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    config.primary_artifact = core::BinaryArtifact{
        core::ArtifactId{"primary"}, "test.exe", "PE", fixture.string(), 0U, "fixture", "x86-64", true};
    set_primary_test_artifact_identity(config);
    config.sleigh_specification = specification;
    config.automatic_analysis_enabled = false;
    config.defer_task_dispatch_until_callbacks_registered = true;

    std::error_code filesystem_error;
    std::filesystem::remove_all(config.directory, filesystem_error);
    ASSERT_FALSE(filesystem_error) << filesystem_error.message();
    auto workers = std::make_shared<recode::runtime::workers::WorkerPool>(
        recode::runtime::workers::WorkerPoolConfig{8U, 64U});
    auto opened = recode::runtime::project::ProjectSession::open(
        config, workers, std::make_shared<recode::runtime::event_bus::EventBus>());
    ASSERT_TRUE(opened.has_value()) << (opened ? "" : opened.error().message);
    auto session = std::move(*opened);
    const auto loaded = session->load_primary_binary();
    ASSERT_TRUE(loaded.has_value()) << (loaded ? "" : loaded.error().message);

    auto snapshot = session->query()->pinned_snapshot();
    ASSERT_TRUE(snapshot);
    const auto expected_revision = snapshot->current_revision().value;
    const auto regions = snapshot->memory_regions();
    // Native loaders can represent the zero-fill end of a PE data section as a second mapped range. Expect it
    // only if it has captured bytes and is immediately adjacent to its same-name file-backed parent.
    const auto is_data_like = [&regions](const core::MemoryRegion& region) {
        if (!region.initialized || !region.permissions.readable || region.permissions.executable)
            return false;
        if (region.file_backed)
            return true;
        return region.range.start.offset != 0U && !region.content_object_id.empty() &&
               std::ranges::any_of(regions, [&](const auto& parent) {
                   return parent.file_backed && parent.initialized && parent.permissions.readable &&
                          !parent.permissions.executable && !parent.headers && parent.name == region.name &&
                          parent.permissions.writable == region.permissions.writable &&
                          parent.range.end == core::Address{region.range.start.space, region.range.start.offset - 1U};
               });
    };
    const auto expected_sections = static_cast<std::size_t>(std::ranges::count_if(regions, is_data_like));
    ASSERT_GE(expected_sections, 2U) << "The PE fixture should contain multiple initialized non-code sections";
    const auto expected_parts = static_cast<std::uint32_t>(
        2U * std::ranges::count_if(regions, [&](const auto& region) {
            return is_data_like(region) && region.range.end.offset > region.range.start.offset;
        }) + std::ranges::count_if(regions, [&](const auto& region) {
            return is_data_like(region) && region.range.end.offset == region.range.start.offset;
        }));

    std::atomic_uint32_t active_publishers{};
    std::atomic_uint32_t maximum_active_publishers{};
    std::atomic_uint32_t completed_publishers{};
    session->set_generated_masm_data_section_task_publisher(
        [&](const core::MemoryRegion& region, std::string_view artifact_name, std::uint64_t revision,
            std::string_view fingerprint, std::uint32_t part_index, std::uint32_t part_count,
            std::optional<std::pair<std::uint64_t, std::uint64_t>> part_range,
            const std::function<core::Result<bool>()>& publication_gate, std::stop_token stop)
            -> core::Result<std::vector<std::pair<std::uint64_t, std::uint64_t>>> {
            EXPECT_TRUE(is_data_like(region));
            EXPECT_FALSE(artifact_name.empty());
            if (!region.file_backed)
                EXPECT_EQ(artifact_name, region.name + "_rva_" + std::format("{:x}", region.range.start.offset));
            EXPECT_EQ(revision, expected_revision);
            EXPECT_FALSE(fingerprint.empty());
            EXPECT_FALSE(stop.stop_requested());
            if (part_index != 0U || part_count != 0U) {
                if (!publication_gate)
                    return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                             "MASM part publication gate is missing"));
                const auto current_plan = publication_gate();
                if (!current_plan)
                    return std::unexpected(current_plan.error());
                if (!*current_plan)
                    return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                             "MASM section plan changed during test publication"));
            }
            const auto section_size = region.range.end.offset - region.range.start.offset + 1U;
            if (part_index == 0U && part_count == 0U && !part_range) {
                const auto midpoint = section_size / 2U;
                if (midpoint == 0U)
                    return std::vector<std::pair<std::uint64_t, std::uint64_t>>{{0U, section_size}};
                return std::vector<std::pair<std::uint64_t, std::uint64_t>>{{0U, midpoint}, {midpoint, section_size}};
            }
            if (part_index == 0U && part_count != 0U && !part_range)
                return std::vector<std::pair<std::uint64_t, std::uint64_t>>{};
            EXPECT_GT(part_index, 0U);
            const auto midpoint = section_size / 2U;
            const auto expected_part_count = midpoint == 0U ? 1U : 2U;
            EXPECT_EQ(part_count, expected_part_count);
            if (!part_range)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "part range was absent"));
            EXPECT_EQ(part_range->first,
                      expected_part_count == 1U || part_index == 1U ? 0U : midpoint);
            EXPECT_EQ(part_range->second,
                      expected_part_count == 1U || part_index == 2U ? section_size : midpoint);
            const auto active = active_publishers.fetch_add(1U, std::memory_order_acq_rel) + 1U;
            auto maximum = maximum_active_publishers.load(std::memory_order_relaxed);
            while (active > maximum &&
                   !maximum_active_publishers.compare_exchange_weak(maximum, active, std::memory_order_relaxed)) {}
            // Hold the first part briefly so another dispatcher slot has time to claim an independent sibling.
            const auto parallel_probe_deadline =
                std::chrono::steady_clock::now() + std::chrono::milliseconds{100};
            while (maximum_active_publishers.load(std::memory_order_acquire) < 2U &&
                   std::chrono::steady_clock::now() < parallel_probe_deadline)
                std::this_thread::sleep_for(std::chrono::milliseconds{1});
            std::this_thread::sleep_for(std::chrono::milliseconds{5});
            active_publishers.fetch_sub(1U, std::memory_order_acq_rel);
            completed_publishers.fetch_add(1U, std::memory_order_release);
            return std::vector<std::pair<std::uint64_t, std::uint64_t>>{};
        });

    const auto queued = session->enqueue_masm_data_section_generation(expected_revision);
    ASSERT_TRUE(queued.has_value()) << (queued ? "" : queued.error().message);
    EXPECT_EQ(*queued, expected_sections);
    const auto lane = session->runtime_task_queue()->configuration("masm_generation");
    ASSERT_TRUE(lane.has_value()) << (lane ? "" : lane.error().message);
    EXPECT_GE(lane->concurrency_limit, 1U);
    EXPECT_LE(lane->concurrency_limit, 4U);
    const auto companion_lane = session->runtime_task_queue()->configuration("masm_companion_generation");
    ASSERT_TRUE(companion_lane.has_value()) << (companion_lane ? "" : companion_lane.error().message);
    EXPECT_EQ(companion_lane->concurrency_limit, 8U);

    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds{10};
    std::vector<recode::runtime::task_queue::TaskPageRecord> tasks;
    while (std::chrono::steady_clock::now() < deadline) {
        const auto page = session->runtime_task_queue()->list("masm_generation", 0, 500U);
        ASSERT_TRUE(page.has_value()) << (page ? "" : page.error().message);
        tasks = *page;
        const auto complete = std::ranges::count_if(tasks, [](const auto& task) {
            return task.task_kind == "regenerate_masm_data_section" && task.status == "completed";
        });
        if (static_cast<std::size_t>(complete) == expected_sections)
            break;
        std::this_thread::sleep_for(std::chrono::milliseconds{10});
    }
    auto coordinators = tasks | std::views::filter([](const auto& task) {
                            return task.task_kind == "regenerate_masm_data_section";
                        });
    EXPECT_EQ(std::ranges::distance(coordinators), expected_sections);
    std::string task_diagnostics;
    for (const auto& task : tasks) {
        if (task.task_kind == "regenerate_masm_data_section" ||
            task.task_kind == "regenerate_masm_data_section_part") {
            task_diagnostics += std::format("{}#{} status={} error={}; ", task.task_kind,
                                            task.function_identity, task.status, task.last_error);
            EXPECT_NE(task.task_name.find("asm/"), std::string::npos) << task.task_name;
            if (task.task_kind == "regenerate_masm_data_section_part")
                EXPECT_TRUE(task.task_name.ends_with(".asm") || task.task_name.ends_with(".inc"))
                    << task.task_name;
        }
    }
    EXPECT_TRUE(std::ranges::all_of(coordinators, [](const auto& task) { return task.status == "completed"; }))
        << task_diagnostics;
    EXPECT_EQ(completed_publishers.load(std::memory_order_acquire), expected_parts);
    EXPECT_GE(maximum_active_publishers.load(std::memory_order_acquire),
              std::min<std::uint32_t>(lane->concurrency_limit,
                                      expected_parts));

    const auto forced_regeneration = session->enqueue_masm_data_section_generation(
        expected_revision, 0U, 42U);
    ASSERT_TRUE(forced_regeneration.has_value())
        << (forced_regeneration ? "" : forced_regeneration.error().message);
    EXPECT_EQ(*forced_regeneration, expected_sections);
    const auto forced_deadline = std::chrono::steady_clock::now() + std::chrono::seconds{10};
    while (completed_publishers.load(std::memory_order_acquire) < expected_parts * 2U &&
           std::chrono::steady_clock::now() < forced_deadline)
        std::this_thread::sleep_for(std::chrono::milliseconds{10});
    EXPECT_EQ(completed_publishers.load(std::memory_order_acquire), expected_parts * 2U)
        << "A full-regeneration watermark must rerun all PE section `.asm` and `.inc` publishers";
    const auto wait_for_masm_idle = [&](std::chrono::milliseconds timeout) {
        const auto idle_deadline = std::chrono::steady_clock::now() + timeout;
        while (std::chrono::steady_clock::now() < idle_deadline) {
            const auto current = session->runtime_task_queue()->list("masm_generation", 0, 500U);
            if (!current)
                return false;
            const bool active = std::ranges::any_of(*current, [](const auto& task) {
                return task.status == "pending" || task.status == "running" || task.status == "retry_wait";
            });
            if (!active)
                return true;
            std::this_thread::sleep_for(std::chrono::milliseconds{10});
        }
        return false;
    };
    ASSERT_TRUE(wait_for_masm_idle(std::chrono::seconds{10}))
        << "A completed publisher count must correspond to settled MASM section tasks";

    const auto selected_region = std::ranges::find_if(regions, is_data_like);
    ASSERT_NE(selected_region, regions.end());
    const auto targeted_refresh = session->enqueue_masm_data_sections_for_symbol_address(
        selected_region->range.start, expected_revision);
    ASSERT_TRUE(targeted_refresh.has_value())
        << (targeted_refresh ? "" : targeted_refresh.error().message);
    EXPECT_GE(*targeted_refresh, 1U);
    ASSERT_TRUE(wait_for_masm_idle(std::chrono::seconds{10}))
        << "An identical targeted refresh must either coalesce or settle without stopping an active publisher";
    EXPECT_EQ(completed_publishers.load(std::memory_order_acquire), expected_parts * 2U)
        << "An identical targeted section refresh should coalesce with its completed full-regeneration output";

    snapshot.reset();
    session->close();
    session.reset();
    workers->shutdown();
    std::filesystem::remove_all(config.directory, filesystem_error);
    EXPECT_FALSE(filesystem_error) << filesystem_error.message();
}

/// Verifies backfill waits for composition and explicit bulk work uses the persistent queue coordinator.
TEST(ProjectRuntimeTest, DeferredBackfillRequiresExplicitFullSourceRegeneration) {
    const auto fixture = std::filesystem::path{RECODE_PROJECT_FIXTURE_DIR} / "services" / "analyzers" / "tests" /
                         "data" / "test_analyzers_integration_core.exe";
    const auto specification =
        std::filesystem::path{RECODE_PROJECT_FIXTURE_DIR} / "services" / "sleigh" / "specifications" / "x86-64.sla";
    ProjectConfig config;
    config.id = core::ProjectId{"deferred-decompilation-backfill-project"};
    config.directory = std::filesystem::temp_directory_path() /
                       ("recode-deferred-decompilation-backfill-" +
                        std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    config.primary_artifact = core::BinaryArtifact{
        core::ArtifactId{"primary"}, "test.exe", "PE", fixture.string(), 0U, "fixture", "x86-64", true};
    set_primary_test_artifact_identity(config);
    config.sleigh_specification = specification;
    config.automatic_analysis_enabled = false;
    config.defer_task_dispatch_until_callbacks_registered = true;

    std::error_code filesystem_error;
    std::filesystem::remove_all(config.directory, filesystem_error);
    ASSERT_FALSE(filesystem_error) << filesystem_error.message();
    auto workers = std::make_shared<recode::runtime::workers::WorkerPool>(
        recode::runtime::workers::WorkerPoolConfig{2U, 64U});
    auto opened = recode::runtime::project::ProjectSession::open(
        config, workers, std::make_shared<recode::runtime::event_bus::EventBus>());
    ASSERT_TRUE(opened) << (opened ? "" : opened.error().message);
    auto session = std::move(*opened);

    const auto loaded = session->load_primary_binary();
    ASSERT_TRUE(loaded) << (loaded ? "" : loaded.error().message);
    const auto functions = session->query()->functions();
    const auto local_function_count = static_cast<std::uint64_t>(std::ranges::count_if(
        functions, [](const auto& function) { return !function.external; }));
    ASSERT_GT(local_function_count, 1U);
    const auto preexisting_function = std::ranges::find_if(functions, [](const auto& function) {
        return !function.external;
    });
    ASSERT_NE(preexisting_function, functions.end());
    const auto preexisting_function_id = preexisting_function->key.entity.value();
    const auto preexisting_function_token = core::sha256_digest_hex(preexisting_function_id);
    const auto preexisting_header_id = "test-function-header:" + preexisting_function_token + ".h";
    const auto preexisting_implementation_id = "test-function-implementation:" + preexisting_function_token + ".cpp";
    std::atomic_uint32_t project_header_callback_count{};
    std::atomic_bool project_headers_published{};
    std::atomic_bool source_file_published_before_headers{};
    std::atomic_bool source_file_published_before_initial_backfill{};
    std::atomic_bool source_file_published_before_function_tasks_settled{};
    std::atomic_bool preexisting_function_source_published{};
    std::atomic_uint32_t source_file_publication_count{};
    std::atomic_uint32_t cpp_source_publication_count{};
    std::atomic_uint32_t masm_companion_publication_count{};
    std::atomic_uint32_t masm_section_part_publication_count{};
    std::atomic_bool masm_started_before_all_cpp_sources{};
    std::atomic_bool all_function_companions_deferred_dependency_refresh{};
    std::atomic_bool unexpected_masm_source_identity{};
    auto* const session_observer = session.get();
    session->set_generated_project_headers_publisher([&] {
        project_header_callback_count.fetch_add(1U, std::memory_order_relaxed);
        project_headers_published.store(true, std::memory_order_release);
        return core::Result<void>{};
    });
    session->set_generated_project_header_queue_callbacks(
        [](std::stop_token) { return core::Result<void>{}; },
        [](std::uint64_t) { return core::Result<void>{}; });
    session->set_generated_source_file_task_publisher(
        [&](const auto& identity, std::uint64_t, std::string_view, std::uint64_t, bool, std::stop_token) {
        if (identity.id == preexisting_header_id || identity.id == preexisting_implementation_id)
            preexisting_function_source_published.store(true, std::memory_order_release);
        if (!project_headers_published.load(std::memory_order_acquire))
            source_file_published_before_headers.store(true, std::memory_order_release);
        const auto function_tasks = session_observer->runtime_task_page(0U, 500U, std::nullopt, std::nullopt,
                                                                         std::nullopt, "decompile_function");
        if (!function_tasks || std::ranges::any_of(*function_tasks, [](const auto& task) {
                return task.status == "pending" || task.status == "running" || task.status == "retry_wait" ||
                       task.status == "paused";
            }))
            source_file_published_before_function_tasks_settled.store(true, std::memory_order_release);
        const auto progress = session_observer->runtime_dependency_backfill_progress();
        if (!progress || !progress->has_value() || !progress->value().enumeration_complete)
            source_file_published_before_initial_backfill.store(true, std::memory_order_release);
        if (identity.id.starts_with("test-function-implementation:")) {
            const auto cpp_count = cpp_source_publication_count.fetch_add(1U, std::memory_order_acq_rel) + 1U;
            if (cpp_count == 2U) {
                const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds{5};
                while (masm_companion_publication_count.load(std::memory_order_acquire) == 0U &&
                       std::chrono::steady_clock::now() < deadline)
                    std::this_thread::sleep_for(std::chrono::milliseconds{2});
            }
        }
        source_file_publication_count.fetch_add(1U, std::memory_order_release);
        return core::Result<void>{};
    });
    session->set_generated_masm_companion_task_publisher(
        [&](const core::SourceFileIdentity& identity, std::uint64_t, std::string_view,
            bool source_dependencies_refresh_requested, std::stop_token) {
            if (!identity.id.starts_with("test-function-implementation:"))
                unexpected_masm_source_identity.store(true, std::memory_order_release);
            if (source_dependencies_refresh_requested)
                all_function_companions_deferred_dependency_refresh.store(true, std::memory_order_release);
            if (cpp_source_publication_count.load(std::memory_order_acquire) < local_function_count)
                masm_started_before_all_cpp_sources.store(true, std::memory_order_release);
            masm_companion_publication_count.fetch_add(1U, std::memory_order_release);
            return core::Result<bool>{true};
        });
    session->set_generated_masm_data_section_task_publisher(
        [&](const core::MemoryRegion& region, std::string_view, std::uint64_t, std::string_view,
            std::uint32_t part_index, std::uint32_t part_count,
            std::optional<std::pair<std::uint64_t, std::uint64_t>> part_range,
            const std::function<core::Result<bool>()>& publication_gate, std::stop_token)
            -> core::Result<std::vector<std::pair<std::uint64_t, std::uint64_t>>> {
            const auto section_size = region.range.end.offset - region.range.start.offset + 1U;
            if (part_index == 0U && part_count == 0U && !part_range)
                return std::vector<std::pair<std::uint64_t, std::uint64_t>>{{0U, section_size}};
            if (part_index == 0U && part_count != 0U && !part_range)
                return std::vector<std::pair<std::uint64_t, std::uint64_t>>{};
            if (!part_range || !publication_gate)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Full-regeneration section part lacks its publication plan"));
            const auto current_plan = publication_gate();
            if (!current_plan)
                return std::unexpected(current_plan.error());
            if (!*current_plan)
                return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                         "Full-regeneration section plan changed during publication"));
            masm_section_part_publication_count.fetch_add(1U, std::memory_order_release);
            return std::vector<std::pair<std::uint64_t, std::uint64_t>>{};
        });
    session->set_generated_source_function_layout_preparer(
        [&](std::span<const core::FunctionSnapshot> page, core::Revision revision) {
            return prepare_test_function_source_layouts(*session_observer, page, revision);
        });
    const auto task_total = [](const auto& counts) {
        return counts.pending + counts.running + counts.retry_wait + counts.completed + counts.failed +
               counts.cancelled + counts.superseded + counts.paused;
    };
    const auto before_activation = session->runtime_task_counts();
    ASSERT_TRUE(before_activation) << (before_activation ? "" : before_activation.error().message);
    EXPECT_EQ(task_total(*before_activation), 0U)
        << "The scanner must not snapshot functions before backend composition has finished";

    const auto enabled = session->enable_decompilation_processing();
    ASSERT_TRUE(enabled) << (enabled ? "" : enabled.error().message);
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds{10};
    bool enumeration_complete{};
    while (!enumeration_complete && std::chrono::steady_clock::now() < deadline) {
        const auto progress = session->runtime_dependency_backfill_progress();
        ASSERT_TRUE(progress) << (progress ? "" : progress.error().message);
        enumeration_complete = progress->has_value() && progress->value().enumeration_complete;
        if (!enumeration_complete)
            std::this_thread::sleep_for(std::chrono::milliseconds{20});
    }
    ASSERT_TRUE(enumeration_complete) << "Function indexing must finish before the bulk task can start";
    const auto indexed_work = session->runtime_decompilation_work_summary();
    ASSERT_TRUE(indexed_work) << (indexed_work ? "" : indexed_work.error().message);
    const auto project_revision = session->query()->current_revision();
    ASSERT_EQ(indexed_work->indexed_revision, project_revision.value)
        << "The current function fingerprints must be ready before seeding an already-current artifact";
    std::uint64_t synthetic_task_id{1U};
    for (const auto& function : functions) {
        if (function.external)
            continue;
        const auto function_id = function.key.entity.value();
        const auto fingerprint =
            recode::runtime::decompilation_index::DecompilationSnapshotBuilder::input_fingerprint(function);
        recode::runtime::decompilation_index::FunctionArtifactEnvelope artifact;
        artifact.function_identity = function_id;
        artifact.input_fingerprint = fingerprint;
        artifact.project_revision = project_revision.value;
        artifact.task_id = synthetic_task_id++;
        artifact.artifact_json = R"({"source":"void preexisting_function(void) { return; }"})";
        artifact.cfg_json = R"({"schemaVersion":1,"blocks":[],"edges":[]})";
        artifact.dfg_json = R"({"schemaVersion":1,"operations":[],"values":[]})";
        recode::runtime::decompilation_index::FunctionDependencySnapshot dependencies{
            function_id, fingerprint, project_revision.value,
            recode::runtime::decompilation_index::DependencyCoverage::complete, {}};
        const auto published = session->dependency_index()->publish(std::move(artifact), std::move(dependencies));
        ASSERT_TRUE(published) << (published ? "" : published.error().message);
    }

    const auto before_explicit_start = session->runtime_task_counts();
    ASSERT_TRUE(before_explicit_start) << (before_explicit_start ? "" : before_explicit_start.error().message);
    EXPECT_EQ(task_total(*before_explicit_start), 0U)
        << "Project activation must not enqueue automatic function decompilation";

    const auto started = session->start_full_source_regeneration();
    ASSERT_TRUE(started) << (started ? "" : started.error().message);
    EXPECT_TRUE(started->new_run);
    const auto find_source_regeneration = [&] {
        return session->runtime_task_queue()->find_task(
            "decompilation", "source_refresh", R"({"scope":"all_source_artifacts"})", "all_source_artifacts");
    };
    const auto parent = find_source_regeneration();
    ASSERT_TRUE(parent) << (parent ? "" : parent.error().message);
    ASSERT_TRUE(parent->has_value());
    EXPECT_EQ(parent->value().task_id, started->task_id);
    EXPECT_EQ(parent->value().task_kind, "source_refresh");
    EXPECT_TRUE(parent->value().persistent);
    EXPECT_EQ(parent->value().parameters_json, R"({"scope":"all_source_artifacts"})");
    EXPECT_EQ(project_header_callback_count.load(std::memory_order_acquire), 1U);
    EXPECT_FALSE(source_file_published_before_headers.load(std::memory_order_acquire));
    const auto publication_deadline = std::chrono::steady_clock::now() + std::chrono::seconds{30};
    while ((source_file_publication_count.load(std::memory_order_acquire) == 0U ||
            !preexisting_function_source_published.load(std::memory_order_acquire)) &&
           std::chrono::steady_clock::now() < publication_deadline)
        std::this_thread::sleep_for(std::chrono::milliseconds{20});
    if (source_file_publication_count.load(std::memory_order_acquire) == 0U) {
        const auto source_tasks = session->runtime_task_page(0, 500U, std::nullopt, std::nullopt, std::nullopt,
                                                             "regenerate_source_file");
        const auto function_tasks = session->runtime_task_page(0, 500U, std::nullopt, std::nullopt, std::nullopt,
                                                               "decompile_function");
        if (source_tasks)
            for (const auto& source_task : *source_tasks)
                std::clog << "source task " << source_task.task_id << " " << source_task.status << " "
                          << source_task.last_error << '\n';
        if (function_tasks)
            for (const auto& function_task : *function_tasks)
                if (function_task.status != "completed")
                    std::clog << "function task " << function_task.task_id << " " << function_task.status << " "
                              << function_task.last_error << '\n';
        const auto current_parent = find_source_regeneration();
        if (current_parent && current_parent->has_value())
            std::clog << "source refresh parent " << current_parent->value().status << " "
                      << current_parent->value().result_key << " " << current_parent->value().last_error << '\n';
    }
    EXPECT_GT(source_file_publication_count.load(std::memory_order_acquire), 0U)
        << "The coordinator must regenerate source files after the artifact phase";
    EXPECT_TRUE(preexisting_function_source_published.load(std::memory_order_acquire))
        << "The source-layout pass must materialize files for an artifact that was already current before bulk work";
    EXPECT_FALSE(source_file_published_before_function_tasks_settled.load(std::memory_order_acquire))
        << "No physical source file may be regenerated while function tasks remain active";
    EXPECT_FALSE(source_file_published_before_initial_backfill.load(std::memory_order_acquire));

    const auto completion_deadline = std::chrono::steady_clock::now() + std::chrono::seconds{30};
    bool coordinator_completed{};
    while (!coordinator_completed && std::chrono::steady_clock::now() < completion_deadline) {
        const auto current_parent = find_source_regeneration();
        ASSERT_TRUE(current_parent) << (current_parent ? "" : current_parent.error().message);
        if (current_parent->has_value()) {
            const auto& record = current_parent->value();
            if (record.status == "failed")
                break;
            coordinator_completed = record.status == "completed" &&
                                    record.result_key == "all_internal_functions_and_sources_complete";
        }
        if (!coordinator_completed)
            std::this_thread::sleep_for(std::chrono::milliseconds{25});
    }
    if (!coordinator_completed) {
        const auto current_parent = find_source_regeneration();
        if (current_parent && current_parent->has_value())
            std::clog << "full source regeneration parent " << current_parent->value().status << " "
                      << current_parent->value().result_key << " " << current_parent->value().last_error << '\n';
        if (current_parent && current_parent->has_value()) {
            const auto children = session->runtime_task_queue()->child_counts(current_parent->value().task_id);
            if (children)
                std::clog << "full source regeneration children total=" << children->total()
                          << " active=" << children->active() << " failed=" << children->failed
                          << " completed=" << children->completed << '\n';
        }
        for (const auto queue_name : {"decompilation", "masm_generation", "masm_companion_generation"}) {
            const auto rows = session->runtime_task_page(0, 100U, std::nullopt, std::nullopt, std::nullopt,
                                                         std::nullopt, queue_name);
            if (rows)
                for (const auto& row : *rows)
                    std::clog << "task queue=" << queue_name << " id=" << row.task_id << " kind=" << row.task_kind
                              << " status=" << row.status << " parent=" << row.parent_task_id.value_or(0)
                              << " error=" << row.last_error << '\n';
        }
    }
    EXPECT_TRUE(coordinator_completed)
        << "The coordinator must complete only after all deduplicated source-file tasks settle";
    const auto shared_headers = session->runtime_task_queue()->find_task(
        "decompilation", "source_refresh", R"({"scope":"project_headers"})", "project_headers");
    ASSERT_TRUE(shared_headers) << (shared_headers ? "" : shared_headers.error().message);
    ASSERT_TRUE(shared_headers->has_value());
    EXPECT_EQ(shared_headers->value().parent_task_id, started->task_id);
    EXPECT_EQ(shared_headers->value().status, "completed");
    const auto unexpected_decompilation_tasks = session->runtime_task_page(
        0, 500U, std::nullopt, std::nullopt, std::nullopt, "decompile_function");
    ASSERT_TRUE(unexpected_decompilation_tasks)
        << (unexpected_decompilation_tasks ? "" : unexpected_decompilation_tasks.error().message);
    EXPECT_TRUE(unexpected_decompilation_tasks->empty())
        << "Source-only full regeneration must consume persisted artifacts without scheduling decompilation";
    EXPECT_GT(masm_section_part_publication_count.load(std::memory_order_acquire), 0U)
        << "A forced full regeneration must wait for PE section `.asm`/`.inc` part publication";
    EXPECT_TRUE(masm_started_before_all_cpp_sources.load(std::memory_order_acquire))
        << "A MASM companion should start while a later C++ file publication is still blocked; cpp="
        << cpp_source_publication_count.load(std::memory_order_acquire) << "/" << local_function_count
        << ", masm=" << masm_companion_publication_count.load(std::memory_order_acquire);
    EXPECT_TRUE(all_function_companions_deferred_dependency_refresh.load(std::memory_order_acquire))
        << "Full-pass MASM tasks should delegate missing-linkage refreshes to the all-functions coordinator";
    EXPECT_FALSE(unexpected_masm_source_identity.load(std::memory_order_acquire));
    EXPECT_EQ(masm_companion_publication_count.load(std::memory_order_acquire), local_function_count);
    const auto companion_tasks = session->runtime_task_queue()->list("masm_companion_generation", 0, 500U);
    ASSERT_TRUE(companion_tasks.has_value()) << (companion_tasks ? "" : companion_tasks.error().message);
    ASSERT_EQ(companion_tasks->size(), local_function_count);
    EXPECT_TRUE(std::ranges::all_of(*companion_tasks, [](const auto& task) {
        return task.task_kind == "regenerate_masm_companion" && task.status == "completed";
    }));

    const auto source_publications_before_masm_only = source_file_publication_count.load(std::memory_order_acquire);
    const auto cpp_publications_before_masm_only = cpp_source_publication_count.load(std::memory_order_acquire);
    const auto companion_publications_before_masm_only =
        masm_companion_publication_count.load(std::memory_order_acquire);
    const auto section_publications_before_masm_only =
        masm_section_part_publication_count.load(std::memory_order_acquire);
    const auto shared_header_publications_before_masm_only =
        project_header_callback_count.load(std::memory_order_acquire);
    const auto masm_only_started = session->start_full_source_regeneration(true);
    ASSERT_TRUE(masm_only_started) << (masm_only_started ? "" : masm_only_started.error().message);
    const auto find_masm_only_regeneration = [&] {
        return session->runtime_task_queue()->find_task(
            "decompilation", "source_refresh", R"({"scope":"all_masm_artifacts"})", "all_masm_artifacts");
    };
    const auto masm_only_parent = find_masm_only_regeneration();
    ASSERT_TRUE(masm_only_parent) << (masm_only_parent ? "" : masm_only_parent.error().message);
    ASSERT_TRUE(masm_only_parent->has_value());
    EXPECT_EQ(masm_only_parent->value().task_id, masm_only_started->task_id);
    const auto masm_only_deadline = std::chrono::steady_clock::now() + std::chrono::seconds{30};
    bool masm_only_completed{};
    while (!masm_only_completed && std::chrono::steady_clock::now() < masm_only_deadline) {
        const auto current = find_masm_only_regeneration();
        ASSERT_TRUE(current) << (current ? "" : current.error().message);
        if (current->has_value()) {
            const auto& record = current->value();
            if (record.status == "failed")
                break;
            masm_only_completed = record.status == "completed" &&
                                  record.result_key == "all_masm_artifacts_complete";
        }
        if (!masm_only_completed)
            std::this_thread::sleep_for(std::chrono::milliseconds{25});
    }
    ASSERT_TRUE(masm_only_completed) << "MASM-only regeneration must settle companions and PE-section parts";
    EXPECT_EQ(source_file_publication_count.load(std::memory_order_acquire), source_publications_before_masm_only)
        << "MASM-only regeneration must not republish any .h or .cpp source file";
    EXPECT_EQ(cpp_source_publication_count.load(std::memory_order_acquire), cpp_publications_before_masm_only);
    EXPECT_EQ(project_header_callback_count.load(std::memory_order_acquire),
              shared_header_publications_before_masm_only)
        << "MASM-only regeneration must skip shared C++ header publication";
    EXPECT_EQ(masm_companion_publication_count.load(std::memory_order_acquire),
              companion_publications_before_masm_only + local_function_count)
        << "MASM-only regeneration must force one current companion for each existing .cpp owner";
    EXPECT_GT(masm_section_part_publication_count.load(std::memory_order_acquire),
              section_publications_before_masm_only)
        << "MASM-only regeneration must rebuild the PE-section .asm/.inc parts";

    const auto source_publications_before_function_asm = source_file_publication_count.load(std::memory_order_acquire);
    const auto cpp_publications_before_function_asm = cpp_source_publication_count.load(std::memory_order_acquire);
    const auto companion_publications_before_function_asm =
        masm_companion_publication_count.load(std::memory_order_acquire);
    const auto section_publications_before_function_asm =
        masm_section_part_publication_count.load(std::memory_order_acquire);
    const auto function_asm_started = session->start_full_source_regeneration(false, true);
    ASSERT_TRUE(function_asm_started) << (function_asm_started ? "" : function_asm_started.error().message);
    const auto find_function_asm_regeneration = [&] {
        return session->runtime_task_queue()->find_task(
            "decompilation", "source_refresh", R"({"scope":"all_function_asm_artifacts"})",
            "all_function_asm_artifacts");
    };
    bool function_asm_completed{};
    std::string function_asm_failure;
    const auto function_asm_deadline = std::chrono::steady_clock::now() + std::chrono::seconds{30};
    while (!function_asm_completed && std::chrono::steady_clock::now() < function_asm_deadline) {
        const auto current = find_function_asm_regeneration();
        ASSERT_TRUE(current) << (current ? "" : current.error().message);
        if (current->has_value()) {
            const auto& record = current->value();
            if (record.status == "failed") {
                function_asm_failure = record.result_key + ": " + record.last_error;
                break;
            }
            function_asm_completed = record.status == "completed" &&
                                     record.result_key == "all_function_asm_artifacts_complete";
        }
        if (!function_asm_completed)
            std::this_thread::sleep_for(std::chrono::milliseconds{25});
    }
    ASSERT_TRUE(function_asm_completed)
        << "Function assembly regeneration must settle its function companions without section work; task="
        << function_asm_failure;
    EXPECT_EQ(source_file_publication_count.load(std::memory_order_acquire),
              source_publications_before_function_asm)
        << "Function assembly regeneration must not republish any .h or .cpp source file";
    EXPECT_EQ(cpp_source_publication_count.load(std::memory_order_acquire), cpp_publications_before_function_asm);
    EXPECT_EQ(masm_companion_publication_count.load(std::memory_order_acquire),
              companion_publications_before_function_asm + local_function_count)
        << "Function assembly regeneration must publish one companion per existing function implementation";
    EXPECT_EQ(masm_section_part_publication_count.load(std::memory_order_acquire),
              section_publications_before_function_asm)
        << "Function assembly regeneration must not schedule PE-section artifacts";
    const auto unexpected_function_asm_decompilation_tasks = session->runtime_task_page(
        0, 500U, std::nullopt, std::nullopt, std::nullopt, "decompile_function");
    ASSERT_TRUE(unexpected_function_asm_decompilation_tasks)
        << (unexpected_function_asm_decompilation_tasks ? "" : unexpected_function_asm_decompilation_tasks.error().message);
    EXPECT_TRUE(unexpected_function_asm_decompilation_tasks->empty())
        << "Function assembly regeneration must not queue native decompilation";

    const auto targeted_revision = session->query()->current_revision().value;
    const core::SourceFileIdentity targeted_function_identity{"test-function-implementation:targeted.cpp"};
    core::SourceMaterializedFile targeted_function_file;
    targeted_function_file.file_id = targeted_function_identity.id;
    targeted_function_file.source_identity = targeted_function_identity;
    targeted_function_file.relative_path = "functions/targeted/targeted.cpp";
    targeted_function_file.file_kind = core::GeneratedSourceFileKind::implementation;
    targeted_function_file.generation = 1U;
    targeted_function_file.project_revision = targeted_revision;
    targeted_function_file.content_digest = "sha256:targeted-function-source";
    targeted_function_file.dependency_coverage = core::SourceDependencyCoverage::complete;
    ASSERT_TRUE(session->dependency_index()->publish_source_file_snapshot(targeted_function_file));

    const auto mapped_regions = session->query()->memory_regions();
    const auto read_only_section = std::ranges::find_if(mapped_regions, [](const auto& region) {
        return region.name == ".rdata" && region.initialized && region.file_backed &&
               region.permissions.readable && !region.permissions.executable;
    });
    ASSERT_NE(read_only_section, mapped_regions.end());
    ASSERT_EQ(std::ranges::count_if(mapped_regions, [&](const auto& region) {
                  return region.name == read_only_section->name && region.file_backed && region.initialized &&
                         region.permissions.readable && !region.permissions.executable;
              }), 1);
    const auto section_size = read_only_section->range.end.offset - read_only_section->range.start.offset + 1U;
    const auto targeted_section_identity = core::SourceFileIdentity{
        "masm-data-section-part-v1:" + core::sha256_digest_hex(read_only_section->id.value()) + ":1"};
    core::SourceMaterializedFile targeted_section_file;
    targeted_section_file.file_id = targeted_section_identity.id;
    targeted_section_file.source_identity = targeted_section_identity;
    targeted_section_file.relative_path = "asm/rdata.asm";
    targeted_section_file.file_kind = core::GeneratedSourceFileKind::implementation;
    targeted_section_file.generation = 1U;
    targeted_section_file.project_revision = targeted_revision;
    targeted_section_file.content_digest = "sha256:targeted-section-source";
    targeted_section_file.dependency_coverage = core::SourceDependencyCoverage::complete;
    targeted_section_file.artifact_metadata = core::SourceFileArtifactMetadata{
        "masm_data_section_part", read_only_section->id.value(), read_only_section->name,
        read_only_section->range.start.space.name(), read_only_section->range.start.offset, 0U, section_size, 1U, 1U};
    ASSERT_TRUE(session->dependency_index()->publish_source_file_snapshot(targeted_section_file));

    const std::array<std::string, 2U> targeted_masm_paths{
        "functions/targeted/targeted.asm", "asm/rdata.asm"};
    const auto source_publications_before_targeted = source_file_publication_count.load(std::memory_order_acquire);
    const auto cpp_publications_before_targeted = cpp_source_publication_count.load(std::memory_order_acquire);
    const auto companions_before_targeted = masm_companion_publication_count.load(std::memory_order_acquire);
    const auto section_parts_before_targeted = masm_section_part_publication_count.load(std::memory_order_acquire);
    const auto targeted_masm = session->start_targeted_masm_regeneration(targeted_masm_paths);
    ASSERT_TRUE(targeted_masm) << (targeted_masm ? "" : targeted_masm.error().message);
    const auto targeted_deadline = std::chrono::steady_clock::now() + std::chrono::seconds{15};
    std::optional<recode::runtime::task_queue::TaskRecord> targeted_record;
    while (std::chrono::steady_clock::now() < targeted_deadline) {
        const auto current = session->runtime_task_queue()->read_task(targeted_masm->task_id);
        ASSERT_TRUE(current) << (current ? "" : current.error().message);
        targeted_record = *current;
        if (targeted_record->status == "completed" || targeted_record->status == "failed")
            break;
        std::this_thread::sleep_for(std::chrono::milliseconds{20});
    }
    ASSERT_TRUE(targeted_record.has_value());
    ASSERT_EQ(targeted_record->status, "completed") << targeted_record->last_error;
    EXPECT_EQ(masm_companion_publication_count.load(std::memory_order_acquire), companions_before_targeted + 1U)
        << "The selected function .asm companion should be the only function MASM task";
    EXPECT_EQ(masm_section_part_publication_count.load(std::memory_order_acquire), section_parts_before_targeted + 1U)
        << "The selected section .asm part should be the only PE section part published";
    EXPECT_EQ(source_file_publication_count.load(std::memory_order_acquire), source_publications_before_targeted)
        << "Targeted MASM refresh must not republish a .cpp file";
    EXPECT_EQ(cpp_source_publication_count.load(std::memory_order_acquire), cpp_publications_before_targeted);

    const auto companions_before_repeated_targeted = masm_companion_publication_count.load(std::memory_order_acquire);
    const auto section_parts_before_repeated_targeted = masm_section_part_publication_count.load(std::memory_order_acquire);
    const auto repeated_targeted_masm = session->start_targeted_masm_regeneration(targeted_masm_paths);
    ASSERT_TRUE(repeated_targeted_masm) << (repeated_targeted_masm ? "" : repeated_targeted_masm.error().message);
    const auto repeated_targeted_deadline = std::chrono::steady_clock::now() + std::chrono::seconds{15};
    std::optional<recode::runtime::task_queue::TaskRecord> repeated_targeted_record;
    while (std::chrono::steady_clock::now() < repeated_targeted_deadline) {
        const auto current = session->runtime_task_queue()->read_task(repeated_targeted_masm->task_id);
        ASSERT_TRUE(current) << (current ? "" : current.error().message);
        repeated_targeted_record = *current;
        if (repeated_targeted_record->status == "completed" || repeated_targeted_record->status == "failed")
            break;
        std::this_thread::sleep_for(std::chrono::milliseconds{20});
    }
    ASSERT_TRUE(repeated_targeted_record.has_value());
    ASSERT_EQ(repeated_targeted_record->status, "completed") << repeated_targeted_record->last_error;
    EXPECT_EQ(masm_companion_publication_count.load(std::memory_order_acquire),
              companions_before_repeated_targeted + 1U)
        << "A repeated explicit MASM refresh must run its companion instead of reusing a completed child task";
    EXPECT_EQ(masm_section_part_publication_count.load(std::memory_order_acquire),
              section_parts_before_repeated_targeted + 1U)
        << "A repeated explicit MASM refresh must republish its selected PE section part";

    session->close();
    session.reset();
    workers->shutdown();
    std::filesystem::remove_all(config.directory, filesystem_error);
    EXPECT_FALSE(filesystem_error) << filesystem_error.message();
}

TEST(ProjectRuntimeTest, GeneratedDefinitionAppendMergesCurrentLayoutAcrossIndependentWrites) {
    ProjectConfig config;
    config.id = core::ProjectId{"generated-definition-append-rebase-project"};
    config.directory = std::filesystem::temp_directory_path() /
                       ("recode-generated-definition-append-rebase-" +
                        std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    config.automatic_analysis_enabled = false;
    config.defer_task_dispatch_until_callbacks_registered = true;

    std::error_code filesystem_error;
    std::filesystem::remove_all(config.directory, filesystem_error);
    ASSERT_FALSE(filesystem_error) << filesystem_error.message();
    auto workers = std::make_shared<recode::runtime::workers::WorkerPool>(
        recode::runtime::workers::WorkerPoolConfig{2U, 32U});
    auto opened = ProjectSession::open(config, workers, std::make_shared<recode::runtime::event_bus::EventBus>());
    ASSERT_TRUE(opened) << (opened ? "" : opened.error().message);
    auto session = std::move(*opened);

    const std::string target_path{"globals/data/test/default.cpp"};
    const std::string owner_path{"globals/data/test/other.cpp"};
    const auto member_a = core::GeneratedSourceFileMember{
        core::GeneratedSourceEntityKind::global, "global.test.a", core::GeneratedSourceEntityRole::definition};
    const auto member_b = core::GeneratedSourceFileMember{
        core::GeneratedSourceEntityKind::global, "global.test.b", core::GeneratedSourceEntityRole::definition};
    const auto member_c = core::GeneratedSourceFileMember{
        core::GeneratedSourceEntityKind::global, "global.test.c", core::GeneratedSourceEntityRole::definition};
    const auto member_d = core::GeneratedSourceFileMember{
        core::GeneratedSourceEntityKind::global, "global.test.d", core::GeneratedSourceEntityRole::definition};
    const auto member_e = core::GeneratedSourceFileMember{
        core::GeneratedSourceEntityKind::global, "global.test.e", core::GeneratedSourceEntityRole::definition};

    core::GeneratedSourceFile initial_layout;
    initial_layout.id = core::generated_source_file_identity(target_path).id;
    initial_layout.relative_path = target_path;
    initial_layout.kind = core::GeneratedSourceFileKind::implementation;
    initial_layout.order_mode = core::GeneratedSourceOrderMode::manual;
    initial_layout.members.push_back(member_a);
    const auto initial_revision = session->query()->current_revision();
    const auto initial = session->mutate_generated_source_files({initial_layout}, {}, initial_revision, false);
    ASSERT_TRUE(initial) << (initial ? "" : initial.error().message);
    const auto stale_caller_revision = initial.value();

    auto current_layout = initial_layout;
    current_layout.generate_masm = false;
    current_layout.members.push_back(member_b);
    const auto current = session->mutate_generated_source_files({current_layout}, {}, stale_caller_revision, false);
    ASSERT_TRUE(current) << (current ? "" : current.error().message);

    core::GeneratedSourceFile other_layout;
    other_layout.id = core::generated_source_file_identity(owner_path).id;
    other_layout.relative_path = owner_path;
    other_layout.kind = core::GeneratedSourceFileKind::implementation;
    other_layout.members.push_back(member_c);
    const auto owner = session->mutate_generated_source_files({other_layout}, {}, current.value(), false);
    ASSERT_TRUE(owner) << (owner ? "" : owner.error().message);

    std::barrier append_start{2U};
    auto append_d = std::async(std::launch::async, [&] {
        append_start.arrive_and_wait();
        return session->append_generated_source_file_members(
            target_path, core::GeneratedSourceFileKind::implementation, {member_c, member_d});
    });
    auto append_e = std::async(std::launch::async, [&] {
        append_start.arrive_and_wait();
        return session->append_generated_source_file_members(
            target_path, core::GeneratedSourceFileKind::implementation, {member_e});
    });
    const auto appended_d = append_d.get();
    const auto appended_e = append_e.get();
    ASSERT_TRUE(appended_d) << (appended_d ? "" : appended_d.error().message);
    ASSERT_TRUE(appended_e) << (appended_e ? "" : appended_e.error().message);
    EXPECT_GT(std::max(appended_d->value, appended_e->value), stale_caller_revision.value);

    const auto target_record = session->query()->generated_source_file_by_path(target_path);
    ASSERT_TRUE(target_record) << (target_record ? "" : target_record.error().message);
    ASSERT_TRUE(target_record->has_value());
    EXPECT_FALSE(target_record->value().generate_masm.value_or(true));
    ASSERT_EQ(target_record->value().members.size(), 4U);
    EXPECT_EQ(target_record->value().members[0], member_a);
    EXPECT_EQ(target_record->value().members[1], member_b);
    EXPECT_NE(std::ranges::find(target_record->value().members, member_d), target_record->value().members.end());
    EXPECT_NE(std::ranges::find(target_record->value().members, member_e), target_record->value().members.end());

    const auto owner_record = session->query()->generated_source_file_by_path(owner_path);
    ASSERT_TRUE(owner_record) << (owner_record ? "" : owner_record.error().message);
    ASSERT_TRUE(owner_record->has_value());
    ASSERT_EQ(owner_record->value().members.size(), 1U);
    EXPECT_EQ(owner_record->value().members.front(), member_c);

    const auto duplicate_append = session->append_generated_source_file_members(
        target_path, core::GeneratedSourceFileKind::implementation, {member_d});
    ASSERT_TRUE(duplicate_append) << (duplicate_append ? "" : duplicate_append.error().message);
    EXPECT_EQ(duplicate_append.value(), std::max(appended_d.value(), appended_e.value()))
        << "Appending an already-owned member must not publish another revision";

    session->close();
    session.reset();
    workers->shutdown();
    std::filesystem::remove_all(config.directory, filesystem_error);
    EXPECT_FALSE(filesystem_error) << filesystem_error.message();
}

TEST(ProjectRuntimeTest, ExplicitFunctionAndFileRefreshDoNotRestartSeedsWhenPublicationAdvancesRevision) {
    const auto fixture = std::filesystem::path{RECODE_PROJECT_FIXTURE_DIR} / "services" / "analyzers" / "tests" /
                         "data" / "test_analyzers_integration_core.exe";
    const auto specification =
        std::filesystem::path{RECODE_PROJECT_FIXTURE_DIR} / "services" / "sleigh" / "specifications" / "x86-64.sla";
    ProjectConfig config;
    config.id = core::ProjectId{"source-only-revision-fence-project"};
    config.directory = std::filesystem::temp_directory_path() /
                       ("recode-source-only-revision-fence-" +
                        std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    config.primary_artifact = core::BinaryArtifact{
        core::ArtifactId{"primary"}, "test.exe", "PE", fixture.string(), 0U, "fixture", "x86-64", true};
    set_primary_test_artifact_identity(config);
    config.sleigh_specification = specification;
    config.automatic_analysis_enabled = false;
    config.defer_task_dispatch_until_callbacks_registered = true;

    std::error_code filesystem_error;
    std::filesystem::remove_all(config.directory, filesystem_error);
    ASSERT_FALSE(filesystem_error) << filesystem_error.message();
    auto workers = std::make_shared<recode::runtime::workers::WorkerPool>(
        recode::runtime::workers::WorkerPoolConfig{4U, 64U});
    auto opened = ProjectSession::open(config, workers, std::make_shared<recode::runtime::event_bus::EventBus>());
    ASSERT_TRUE(opened) << (opened ? "" : opened.error().message);
    auto session = std::move(*opened);

    const auto loaded = session->load_primary_binary();
    ASSERT_TRUE(loaded) << (loaded ? "" : loaded.error().message);
    // Exercise the same 500-function owner fan-out (1,000 C++ files and 500 MASM companions) with synthetic unique
    // owner IDs. The injected publishers isolate queue identity and exactly-once scheduling from renderer cost.
    constexpr std::size_t selected_function_count = 500U;
    std::vector<core::GeneratedSourceFile> layouts;
    layouts.reserve(selected_function_count * 2U);
    core::GeneratedSourceFile header;
    std::vector<core::SourceFileIdentity> seeds;
    seeds.reserve(selected_function_count * 2U);
    for (std::size_t index = 0; index < selected_function_count; ++index) {
        const auto function_identity = "source-only-revision-fence-function-" + std::to_string(index);
        const auto token = core::sha256_digest_hex(function_identity);
        core::GeneratedSourceFile function_header;
        function_header.id = "test-source-only-revision-fence:" + token + ".h";
        function_header.relative_path = "functions/test/source-only-revision-fence/" + token + ".h";
        function_header.kind = core::GeneratedSourceFileKind::header;
        function_header.members.push_back({core::GeneratedSourceEntityKind::function,
                                           function_identity,
                                           core::GeneratedSourceEntityRole::declaration});
        if (index == 0U)
            header = function_header;
        seeds.push_back({function_header.id});
        layouts.push_back(std::move(function_header));

        core::GeneratedSourceFile implementation;
        implementation.id = "test-source-only-revision-fence:" + token + ".cpp";
        implementation.relative_path = "functions/test/source-only-revision-fence/" + token + ".cpp";
        implementation.kind = core::GeneratedSourceFileKind::implementation;
        implementation.members.push_back({core::GeneratedSourceEntityKind::function,
                                          function_identity,
                                          core::GeneratedSourceEntityRole::definition});
        seeds.push_back({implementation.id});
        layouts.push_back(std::move(implementation));
    }
    const auto initial_revision = session->query()->current_revision();
    auto registered_revision = initial_revision;
    for (std::size_t offset = 0U; offset < layouts.size(); offset += 250U) {
        const auto batch_end = std::min(offset + 250U, layouts.size());
        std::vector<core::GeneratedSourceFile> batch;
        batch.reserve(batch_end - offset);
        for (auto index = offset; index < batch_end; ++index)
            batch.push_back(std::move(layouts[index]));
        const auto registered =
            session->mutate_generated_source_files(std::move(batch), {}, registered_revision, false);
        ASSERT_TRUE(registered) << (registered ? "" : registered.error().message);
        registered_revision = *registered;
    }

    std::atomic_uint32_t publication_count{};
    std::atomic_uint32_t masm_publication_count{};
    std::atomic_uint64_t revision_after_publication{};
    std::mutex publication_mutex;
    std::map<std::string, std::uint32_t, std::less<>> publication_counts;
    std::map<std::string, std::uint32_t, std::less<>> masm_publication_counts;
    auto* const session_observer = session.get();
    session->set_generated_source_file_task_publisher(
        [&](const core::SourceFileIdentity& identity, std::uint64_t, std::string_view, std::uint64_t, bool,
            std::stop_token) -> core::Result<void> {
            if (std::ranges::find(seeds, identity.id, &core::SourceFileIdentity::id) == seeds.end())
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Unexpected source-file seed in 500-function revision-fence test"));
            {
                std::scoped_lock lock{publication_mutex};
                ++publication_counts[identity.id];
            }
            const auto prior_publications = publication_count.fetch_add(1U, std::memory_order_acq_rel);
            if (prior_publications == 0U) {
                auto changed_header = header;
                changed_header.order_mode = core::GeneratedSourceOrderMode::manual;
                const auto current_revision = session_observer->query()->current_revision();
                const auto changed = session_observer->mutate_generated_source_files(
                    {std::move(changed_header)}, {}, current_revision, false);
                if (!changed)
                    return std::unexpected(changed.error());
                revision_after_publication.store(changed->value, std::memory_order_release);
            }
            return {};
        });
    session->set_generated_masm_companion_task_publisher(
        [&](const core::SourceFileIdentity& identity, std::uint64_t, std::string_view, bool, std::stop_token)
            -> core::Result<bool> {
            if (!identity.id.ends_with(".cpp"))
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Unexpected MASM companion identity in 500-function test"));
            {
                std::scoped_lock lock{publication_mutex};
                ++masm_publication_counts[identity.id];
            }
            masm_publication_count.fetch_add(1U, std::memory_order_acq_rel);
            return true;
        });

    session->set_generated_project_headers_publisher([] { return core::Result<void>{}; });
    const auto enabled = session->enable_decompilation_processing();
    ASSERT_TRUE(enabled) << (enabled ? "" : enabled.error().message);
    const auto indexing_deadline = std::chrono::steady_clock::now() + std::chrono::seconds{10};
    bool indexing_complete{};
    while (!indexing_complete && std::chrono::steady_clock::now() < indexing_deadline) {
        const auto progress = session->runtime_dependency_backfill_progress();
        ASSERT_TRUE(progress) << (progress ? "" : progress.error().message);
        indexing_complete = progress->has_value() && progress->value().enumeration_complete;
        if (!indexing_complete)
            std::this_thread::sleep_for(std::chrono::milliseconds{20});
    }
    ASSERT_TRUE(indexing_complete) << "The source-only test must start after bounded function indexing is ready";

    const auto enqueued = session->enqueue_mutation_refresh({}, {}, false, 0, {}, true, 0U, {}, seeds, true, true);
    ASSERT_TRUE(enqueued) << (enqueued ? "" : enqueued.error().message);
    const auto completion_deadline = std::chrono::steady_clock::now() + std::chrono::seconds{60};
    bool queue_idle{};
    while (!queue_idle && std::chrono::steady_clock::now() < completion_deadline) {
        const auto counts = session->runtime_task_counts();
        ASSERT_TRUE(counts) << (counts ? "" : counts.error().message);
        queue_idle = counts->pending == 0U && counts->running == 0U && counts->retry_wait == 0U &&
                     counts->paused == 0U;
        if (!queue_idle)
            std::this_thread::sleep_for(std::chrono::milliseconds{20});
    }

    EXPECT_TRUE(queue_idle) << "The bounded source-only coordinator must settle its file seed";
    EXPECT_EQ(revision_after_publication.load(std::memory_order_acquire), registered_revision.value + 1U)
        << "The first file publication deliberately advances the generated-source project revision";
    EXPECT_EQ(publication_count.load(std::memory_order_acquire), seeds.size())
        << "Each of the 1,000 .h/.cpp files for 500 functions must publish exactly once";
    EXPECT_EQ(masm_publication_count.load(std::memory_order_acquire), selected_function_count)
        << "Each of the 500 C++ implementation files must publish exactly one .asm companion";
    {
        const std::scoped_lock lock{publication_mutex};
        ASSERT_EQ(publication_counts.size(), seeds.size());
        EXPECT_TRUE(std::ranges::all_of(publication_counts, [](const auto& entry) { return entry.second == 1U; }))
            << "The .h/.cpp publication map contains a repeated seed";
        ASSERT_EQ(masm_publication_counts.size(), selected_function_count);
        EXPECT_TRUE(std::ranges::all_of(masm_publication_counts,
                                        [](const auto& entry) { return entry.second == 1U; }))
            << "The MASM publication map contains a repeated companion";
    }
    auto source_tasks = session->runtime_task_page(0U, 500U, std::nullopt, std::nullopt, std::nullopt,
                                                   "regenerate_source_file");
    ASSERT_TRUE(source_tasks.has_value());
    ASSERT_EQ(source_tasks->size(), 500U);
    const auto second_page = session->runtime_task_page(source_tasks->back().task_id, 500U, std::nullopt,
                                                        std::nullopt, std::nullopt, "regenerate_source_file");
    ASSERT_TRUE(second_page.has_value());
    ASSERT_EQ(second_page->size(), 500U);
    source_tasks->insert(source_tasks->end(), second_page->begin(), second_page->end());
    ASSERT_EQ(source_tasks->size(), seeds.size());
    std::set<std::int64_t> unique_source_task_ids;
    for (const auto& source_task : *source_tasks) {
        EXPECT_EQ(source_task.status, "completed");
        EXPECT_EQ(source_task.attempt_count, 1U) << source_task.function_identity;
        EXPECT_TRUE(unique_source_task_ids.insert(source_task.task_id).second)
            << "The 500-function .h/.cpp seed set must have one durable task per file identity";
    }
    const auto masm_tasks = session->runtime_task_page(0U, 500U, std::nullopt, std::nullopt, std::nullopt,
                                                       "regenerate_masm_companion", "masm_companion_generation");
    ASSERT_TRUE(masm_tasks.has_value());
    ASSERT_EQ(masm_tasks->size(), selected_function_count);
    EXPECT_TRUE(std::ranges::all_of(*masm_tasks, [](const auto& task) {
        return task.status == "completed" && task.attempt_count == 1U;
    })) << "Every function's .asm companion must complete in exactly one task run";
    const auto function_tasks = session->runtime_task_page(0U, 100U, std::nullopt, std::nullopt, std::nullopt,
                                                           "decompile_function");
    ASSERT_TRUE(function_tasks.has_value());
    EXPECT_TRUE(function_tasks->empty()) << "A source-only seed must not enqueue function decompilation";

    // Exercise the fallback used by explicit function refresh when its source owners are not supplied as file seeds.
    // One publication advances the revision; the direct function must not be invalidated and rendered again.
    const auto local_functions = session->query()->functions();
    const auto direct_function = std::ranges::find_if(local_functions, [](const auto& function) {
        return !function.external;
    });
    ASSERT_NE(direct_function, local_functions.end());
    const auto direct_function_id = direct_function->key.entity.value();
    const auto direct_token = core::sha256_digest_hex(direct_function_id);
    core::GeneratedSourceFile direct_header;
    direct_header.id = "test-direct-function-revision-fence:" + direct_token + ".h";
    direct_header.relative_path = "functions/test/direct-function-revision-fence/" + direct_token + ".h";
    direct_header.kind = core::GeneratedSourceFileKind::header;
    direct_header.members.push_back({core::GeneratedSourceEntityKind::function, direct_function_id,
                                     core::GeneratedSourceEntityRole::declaration});
    core::GeneratedSourceFile direct_implementation;
    direct_implementation.id = "test-direct-function-revision-fence:" + direct_token + ".cpp";
    direct_implementation.relative_path = "functions/test/direct-function-revision-fence/" + direct_token + ".cpp";
    direct_implementation.kind = core::GeneratedSourceFileKind::implementation;
    direct_implementation.members.push_back({core::GeneratedSourceEntityKind::function, direct_function_id,
                                             core::GeneratedSourceEntityRole::definition});
    const auto direct_header_id = direct_header.id;
    const auto direct_implementation_id = direct_implementation.id;
    const auto direct_header_for_revision = direct_header;
    const auto direct_layout_revision = session->query()->current_revision();
    const auto direct_layouts = session->mutate_generated_source_files(
        {std::move(direct_header), std::move(direct_implementation)}, {}, direct_layout_revision, false);
    ASSERT_TRUE(direct_layouts) << (direct_layouts ? "" : direct_layouts.error().message);

    const auto direct_fingerprint =
        recode::runtime::decompilation_index::DecompilationSnapshotBuilder::input_fingerprint(*direct_function);
    recode::runtime::decompilation_index::FunctionArtifactEnvelope direct_artifact;
    direct_artifact.function_identity = direct_function_id;
    direct_artifact.input_fingerprint = direct_fingerprint;
    direct_artifact.project_revision = direct_layouts->value;
    direct_artifact.task_id = 1U;
    direct_artifact.artifact_json = R"({"source":"void direct_function(void) { return; }"})";
    direct_artifact.cfg_json = R"({"schemaVersion":1,"blocks":[],"edges":[]})";
    direct_artifact.dfg_json = R"({"schemaVersion":1,"operations":[],"values":[]})";
    recode::runtime::decompilation_index::FunctionDependencySnapshot direct_dependencies{
        direct_function_id, direct_fingerprint, direct_layouts->value,
        recode::runtime::decompilation_index::DependencyCoverage::complete, {}};
    const auto direct_artifact_published =
        session->dependency_index()->publish(std::move(direct_artifact), std::move(direct_dependencies));
    ASSERT_TRUE(direct_artifact_published)
        << (direct_artifact_published ? "" : direct_artifact_published.error().message);

    std::mutex direct_publication_mutex;
    std::map<std::string, std::uint32_t, std::less<>> direct_publication_counts;
    std::atomic_uint32_t direct_publication_count{};
    std::atomic_uint32_t direct_masm_publication_count{};
    std::atomic_uint64_t direct_revision_after_publication{};
    bool direct_revision_advanced{};
    auto* const direct_session_observer = session.get();
    session->set_generated_source_file_task_publisher(
        [&](const core::SourceFileIdentity& identity, std::uint64_t, std::string_view, std::uint64_t, bool,
            std::stop_token) -> core::Result<void> {
            if (identity.id != direct_header_id && identity.id != direct_implementation_id)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::invalid_argument,
                    "Unexpected file identity in direct-function revision-fence test"));
            std::scoped_lock lock{direct_publication_mutex};
            ++direct_publication_counts[identity.id];
            if (!direct_revision_advanced) {
                auto changed_header = direct_header_for_revision;
                changed_header.order_mode = core::GeneratedSourceOrderMode::manual;
                const auto current_revision = direct_session_observer->query()->current_revision();
                const auto changed = direct_session_observer->mutate_generated_source_files(
                    {std::move(changed_header)}, {}, current_revision, false);
                if (!changed)
                    return std::unexpected(changed.error());
                direct_revision_after_publication.store(changed->value, std::memory_order_release);
                direct_revision_advanced = true;
            }
            direct_publication_count.fetch_add(1U, std::memory_order_release);
            return {};
        });
    session->set_generated_masm_companion_task_publisher(
        [&](const core::SourceFileIdentity& identity, std::uint64_t, std::string_view, bool, std::stop_token)
            -> core::Result<bool> {
            if (identity.id != direct_implementation_id)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::invalid_argument,
                    "Unexpected MASM identity in direct-function revision-fence test"));
            direct_masm_publication_count.fetch_add(1U, std::memory_order_release);
            return true;
        });
    const auto direct_refresh = session->enqueue_mutation_refresh(
        {}, {direct_function_id}, false, 0, {}, true, 0U, {}, {}, true, true);
    ASSERT_TRUE(direct_refresh) << (direct_refresh ? "" : direct_refresh.error().message);
    const auto direct_completion_deadline = std::chrono::steady_clock::now() + std::chrono::seconds{60};
    bool direct_queue_idle{};
    while (!direct_queue_idle && std::chrono::steady_clock::now() < direct_completion_deadline) {
        const auto counts = session->runtime_task_counts();
        ASSERT_TRUE(counts) << (counts ? "" : counts.error().message);
        direct_queue_idle = counts->pending == 0U && counts->running == 0U && counts->retry_wait == 0U &&
                            counts->paused == 0U;
        if (!direct_queue_idle)
            std::this_thread::sleep_for(std::chrono::milliseconds{20});
    }
    EXPECT_TRUE(direct_queue_idle) << "The direct-function refresh must settle its file and MASM tasks";
    EXPECT_EQ(direct_revision_after_publication.load(std::memory_order_acquire), direct_layouts->value + 1U);
    EXPECT_EQ(direct_publication_count.load(std::memory_order_acquire), 2U);
    EXPECT_EQ(direct_masm_publication_count.load(std::memory_order_acquire), 1U);
    {
        const std::scoped_lock lock{direct_publication_mutex};
        ASSERT_EQ(direct_publication_counts.size(), 2U);
        EXPECT_TRUE(std::ranges::all_of(direct_publication_counts,
                                        [](const auto& entry) { return entry.second == 1U; }));
    }
    const auto direct_header_tasks = session->runtime_task_page(
        0U, 10U, std::nullopt, std::nullopt, direct_header_id, "regenerate_source_file");
    ASSERT_TRUE(direct_header_tasks.has_value());
    ASSERT_EQ(direct_header_tasks->size(), 1U);
    EXPECT_EQ(direct_header_tasks->front().status, "completed");
    EXPECT_EQ(direct_header_tasks->front().attempt_count, 1U);
    const auto direct_implementation_tasks = session->runtime_task_page(
        0U, 10U, std::nullopt, std::nullopt, direct_implementation_id, "regenerate_source_file");
    ASSERT_TRUE(direct_implementation_tasks.has_value());
    ASSERT_EQ(direct_implementation_tasks->size(), 1U);
    EXPECT_EQ(direct_implementation_tasks->front().status, "completed");
    EXPECT_EQ(direct_implementation_tasks->front().attempt_count, 1U);
    const auto direct_masm_tasks = session->runtime_task_page(
        0U, 10U, std::nullopt, std::nullopt, direct_implementation_id, "regenerate_masm_companion",
        "masm_companion_generation");
    ASSERT_TRUE(direct_masm_tasks.has_value());
    ASSERT_EQ(direct_masm_tasks->size(), 1U);
    EXPECT_EQ(direct_masm_tasks->front().status, "completed");
    EXPECT_EQ(direct_masm_tasks->front().attempt_count, 1U);

    // The first publication advanced the project revision, so refresh the implementation once at that new
    // revision. Repeating the same source-file seed at the same revision must then coalesce with the completed
    // task instead of changing its execution-only cache generation and starting a duplicate run.
    const std::vector<core::SourceFileIdentity> referenced_implementation_seed{{direct_implementation_id}};
    const auto referenced_source_refresh = session->enqueue_mutation_refresh(
        {}, {}, false, 0, {}, false, 0U, {}, referenced_implementation_seed, true, true);
    ASSERT_TRUE(referenced_source_refresh)
        << (referenced_source_refresh ? "" : referenced_source_refresh.error().message);
    const auto referenced_completion_deadline = std::chrono::steady_clock::now() + std::chrono::seconds{60};
    bool referenced_queue_idle{};
    while (!referenced_queue_idle && std::chrono::steady_clock::now() < referenced_completion_deadline) {
        const auto counts = session->runtime_task_counts();
        ASSERT_TRUE(counts) << (counts ? "" : counts.error().message);
        referenced_queue_idle = counts->pending == 0U && counts->running == 0U && counts->retry_wait == 0U &&
                                counts->paused == 0U;
        if (!referenced_queue_idle)
            std::this_thread::sleep_for(std::chrono::milliseconds{20});
    }
    ASSERT_TRUE(referenced_queue_idle) << "The non-restarting referenced-source refresh must settle";
    EXPECT_EQ(direct_publication_count.load(std::memory_order_acquire), 3U)
        << "Only the implementation with the newly advanced revision should be regenerated";
    EXPECT_EQ(direct_masm_publication_count.load(std::memory_order_acquire), 2U)
        << "The implementation refresh should generate one companion for its new source revision";
    const auto referenced_implementation_tasks = session->runtime_task_page(
        0U, 10U, std::nullopt, std::nullopt, direct_implementation_id, "regenerate_source_file");
    ASSERT_TRUE(referenced_implementation_tasks.has_value());
    ASSERT_EQ(referenced_implementation_tasks->size(), 1U);
    EXPECT_EQ(referenced_implementation_tasks->front().attempt_count, 2U);
    const auto referenced_masm_tasks = session->runtime_task_page(
        0U, 10U, std::nullopt, std::nullopt, direct_implementation_id, "regenerate_masm_companion",
        "masm_companion_generation");
    ASSERT_TRUE(referenced_masm_tasks.has_value());
    ASSERT_EQ(referenced_masm_tasks->size(), 1U);
    EXPECT_EQ(referenced_masm_tasks->front().attempt_count, 2U);

    // An explicit refresh still restarts completed outputs, even though its run token is excluded from semantic
    // inputs. A later owner-recovery seed with no force token must coalesce with that completed work.
    const auto forced_source_refresh = session->enqueue_mutation_refresh(
        {}, {}, false, 0, {}, true, 0U, {}, referenced_implementation_seed, true, true);
    ASSERT_TRUE(forced_source_refresh)
        << (forced_source_refresh ? "" : forced_source_refresh.error().message);
    const auto forced_completion_deadline = std::chrono::steady_clock::now() + std::chrono::seconds{60};
    bool forced_queue_idle{};
    while (!forced_queue_idle && std::chrono::steady_clock::now() < forced_completion_deadline) {
        const auto counts = session->runtime_task_counts();
        ASSERT_TRUE(counts) << (counts ? "" : counts.error().message);
        forced_queue_idle = counts->pending == 0U && counts->running == 0U && counts->retry_wait == 0U &&
                            counts->paused == 0U;
        if (!forced_queue_idle)
            std::this_thread::sleep_for(std::chrono::milliseconds{20});
    }
    ASSERT_TRUE(forced_queue_idle) << "The explicit forced source refresh must settle";
    EXPECT_EQ(direct_publication_count.load(std::memory_order_acquire), 4U)
        << "An explicit forced refresh must regenerate the implementation once";
    EXPECT_EQ(direct_masm_publication_count.load(std::memory_order_acquire), 3U)
        << "An explicit forced refresh must regenerate the MASM companion once";
    const auto forced_implementation_tasks = session->runtime_task_page(
        0U, 10U, std::nullopt, std::nullopt, direct_implementation_id, "regenerate_source_file");
    ASSERT_TRUE(forced_implementation_tasks.has_value());
    ASSERT_EQ(forced_implementation_tasks->size(), 1U);
    EXPECT_EQ(forced_implementation_tasks->front().attempt_count, 3U);
    const auto forced_masm_tasks = session->runtime_task_page(
        0U, 10U, std::nullopt, std::nullopt, direct_implementation_id, "regenerate_masm_companion",
        "masm_companion_generation");
    ASSERT_TRUE(forced_masm_tasks.has_value());
    ASSERT_EQ(forced_masm_tasks->size(), 1U);
    EXPECT_EQ(forced_masm_tasks->front().attempt_count, 3U);

    const auto duplicate_source_refresh = session->enqueue_mutation_refresh(
        {}, {}, false, 0, {}, false, 0U, {}, referenced_implementation_seed, true, true);
    ASSERT_TRUE(duplicate_source_refresh)
        << (duplicate_source_refresh ? "" : duplicate_source_refresh.error().message);
    const auto duplicate_completion_deadline = std::chrono::steady_clock::now() + std::chrono::seconds{60};
    bool duplicate_queue_idle{};
    while (!duplicate_queue_idle && std::chrono::steady_clock::now() < duplicate_completion_deadline) {
        const auto counts = session->runtime_task_counts();
        ASSERT_TRUE(counts) << (counts ? "" : counts.error().message);
        duplicate_queue_idle = counts->pending == 0U && counts->running == 0U && counts->retry_wait == 0U &&
                               counts->paused == 0U;
        if (!duplicate_queue_idle)
            std::this_thread::sleep_for(std::chrono::milliseconds{20});
    }
    ASSERT_TRUE(duplicate_queue_idle) << "The owner-recovery source refresh must settle";
    EXPECT_EQ(direct_publication_count.load(std::memory_order_acquire), 4U)
        << "A no-token owner recovery must not publish the implementation again";
    EXPECT_EQ(direct_masm_publication_count.load(std::memory_order_acquire), 3U)
        << "A no-token owner recovery must not regenerate MASM again";
    const auto repeated_implementation_tasks = session->runtime_task_page(
        0U, 10U, std::nullopt, std::nullopt, direct_implementation_id, "regenerate_source_file");
    ASSERT_TRUE(repeated_implementation_tasks.has_value());
    ASSERT_EQ(repeated_implementation_tasks->size(), 1U);
    EXPECT_EQ(repeated_implementation_tasks->front().attempt_count, 3U);
    const auto repeated_masm_tasks = session->runtime_task_page(
        0U, 10U, std::nullopt, std::nullopt, direct_implementation_id, "regenerate_masm_companion",
        "masm_companion_generation");
    ASSERT_TRUE(repeated_masm_tasks.has_value());
    ASSERT_EQ(repeated_masm_tasks->size(), 1U);
    EXPECT_EQ(repeated_masm_tasks->front().attempt_count, 3U);

    const auto direct_function_tasks = session->runtime_task_page(
        0U, 10U, std::nullopt, std::nullopt, direct_function_id, "decompile_function");
    ASSERT_TRUE(direct_function_tasks.has_value());
    ASSERT_EQ(direct_function_tasks->size(), 1U)
        << "The direct-function fallback may refresh only the one explicitly selected function";
    EXPECT_EQ(direct_function_tasks->front().status, "completed");
    EXPECT_EQ(direct_function_tasks->front().attempt_count, 1U);

    session->close();
    session.reset();
    workers->shutdown();
    std::filesystem::remove_all(config.directory, filesystem_error);
    EXPECT_FALSE(filesystem_error) << filesystem_error.message();
}

TEST(ProjectRuntimeTest, DecompileAllRetriesOnlyFailedSourceFilesAfterArtifactsComplete) {
    const auto fixture = std::filesystem::path{RECODE_PROJECT_FIXTURE_DIR} / "services" / "analyzers" / "tests" /
                         "data" / "test_analyzers_integration_core.exe";
    const auto specification =
        std::filesystem::path{RECODE_PROJECT_FIXTURE_DIR} / "services" / "sleigh" / "specifications" / "x86-64.sla";
    ProjectConfig config;
    config.id = core::ProjectId{"decompile-all-child-failure-project"};
    config.directory = std::filesystem::temp_directory_path() /
                       ("recode-decompile-all-child-failure-" +
                        std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    config.primary_artifact = core::BinaryArtifact{
        core::ArtifactId{"primary"}, "test.exe", "PE", fixture.string(), 0U, "fixture", "x86-64", true};
    set_primary_test_artifact_identity(config);
    config.sleigh_specification = specification;
    config.automatic_analysis_enabled = false;
    config.defer_task_dispatch_until_callbacks_registered = true;

    std::error_code filesystem_error;
    std::filesystem::remove_all(config.directory, filesystem_error);
    ASSERT_FALSE(filesystem_error) << filesystem_error.message();
    auto workers = std::make_shared<recode::runtime::workers::WorkerPool>(
        recode::runtime::workers::WorkerPoolConfig{2U, 64U});
    auto opened = recode::runtime::project::ProjectSession::open(
        config, workers, std::make_shared<recode::runtime::event_bus::EventBus>());
    ASSERT_TRUE(opened) << (opened ? "" : opened.error().message);
    auto session = std::move(*opened);

    const auto loaded = session->load_primary_binary();
    ASSERT_TRUE(loaded) << (loaded ? "" : loaded.error().message);
    std::atomic_bool keep_source_failure{true};
    std::atomic_uint32_t failed_target_publications{};
    std::atomic_uint32_t successful_publications{};
    std::mutex failed_file_mutex;
    std::string failed_file_identity;
    session->set_generated_project_headers_publisher([] { return core::Result<void>{}; });
    session->set_generated_source_file_task_publisher(
        [&](const core::SourceFileIdentity& identity, std::uint64_t, std::string_view, std::uint64_t, bool,
            std::stop_token)
            -> core::Result<void> {
        bool fail_this_file{};
        {
            std::scoped_lock lock{failed_file_mutex};
            if (failed_file_identity.empty())
                failed_file_identity = identity.id;
            fail_this_file = identity.id == failed_file_identity;
        }
        if (fail_this_file && keep_source_failure.load(std::memory_order_acquire)) {
            failed_target_publications.fetch_add(1U, std::memory_order_release);
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Intentional source-file failure for coordinator retry coverage"));
        }
        successful_publications.fetch_add(1U, std::memory_order_release);
        return core::Result<void>{};
    });
    session->set_generated_source_function_layout_preparer(
        [&](std::span<const core::FunctionSnapshot> page, core::Revision revision) {
            return prepare_test_function_source_layouts(*session, page, revision);
        });

    const auto enabled = session->enable_decompilation_processing();
    ASSERT_TRUE(enabled) << (enabled ? "" : enabled.error().message);
    const auto indexing_deadline = std::chrono::steady_clock::now() + std::chrono::seconds{10};
    bool indexing_complete{};
    while (!indexing_complete && std::chrono::steady_clock::now() < indexing_deadline) {
        const auto progress = session->runtime_dependency_backfill_progress();
        ASSERT_TRUE(progress) << (progress ? "" : progress.error().message);
        indexing_complete = progress->has_value() && progress->value().enumeration_complete;
        if (!indexing_complete)
            std::this_thread::sleep_for(std::chrono::milliseconds{20});
    }
    ASSERT_TRUE(indexing_complete);

    const auto started = session->start_decompile_all_functions();
    ASSERT_TRUE(started) << (started ? "" : started.error().message);
    ASSERT_TRUE(started->new_run);
    auto runtime_queue = storage::SqliteConnection::open_readonly(
        config.directory / "runtime.sqlite");
    ASSERT_TRUE(runtime_queue) << (runtime_queue ? "" : runtime_queue.error().message);
    const std::array<std::string, 1> coordinator_identity{std::to_string(started->task_id)};
    const auto coordinator_priority = (*runtime_queue)->query_text_rows(
        "SELECT priority FROM runtime_tasks WHERE task_id=?;", coordinator_identity);
    ASSERT_TRUE(coordinator_priority) << (coordinator_priority ? "" : coordinator_priority.error().message);
    ASSERT_EQ(coordinator_priority->size(), 1U);
    ASSERT_EQ(coordinator_priority->front().size(), 1U);
    EXPECT_EQ(coordinator_priority->front().front(), "0")
        << "The explicit all-functions coordinator must run alongside the work it enables, not behind its waiters";
    const auto wait_for_parent = [&](std::string_view result_key) {
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds{60};
        while (std::chrono::steady_clock::now() < deadline) {
            const auto parent = session->runtime_decompile_all_task();
            if (!parent)
                return false;
            if (parent->has_value()) {
                const auto& record = parent->value();
                if (record.status == "failed")
                    return false;
                if (record.status == "completed" && record.result_key == result_key)
                    return true;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds{25});
        }
        return false;
    };

    ASSERT_TRUE(wait_for_parent("all_internal_functions_sources_partial"))
        << "The coordinator must report a partial result when a physical file cannot be regenerated";
    const auto function_task_page = session->runtime_task_page(0, 500U, std::nullopt, std::nullopt, std::nullopt,
                                                               "decompile_function");
    ASSERT_TRUE(function_task_page) << (function_task_page ? "" : function_task_page.error().message);
    ASSERT_FALSE(function_task_page->empty());
    std::string function_task_placeholders;
    std::vector<std::string> function_task_ids;
    function_task_ids.reserve(function_task_page->size());
    for (const auto& function_task : *function_task_page) {
        if (!function_task_placeholders.empty())
            function_task_placeholders.push_back(',');
        function_task_placeholders.push_back('?');
        function_task_ids.push_back(std::to_string(function_task.task_id));
    }
    const auto function_priorities = (*runtime_queue)->query_text_rows(
        "SELECT priority FROM runtime_tasks WHERE task_id IN (" + function_task_placeholders + ");",
        function_task_ids);
    ASSERT_TRUE(function_priorities) << (function_priorities ? "" : function_priorities.error().message);
    ASSERT_EQ(function_priorities->size(), function_task_page->size());
    for (const auto& row : *function_priorities) {
        ASSERT_EQ(row.size(), 1U);
        EXPECT_EQ(row.front(), "0")
            << "Bulk function pages must not be starved by source files waiting on those function artifacts";
    }
    for (const auto& function_task : *function_task_page)
        EXPECT_FALSE(function_task.parent_task_id.has_value())
            << "Project-wide discovery must enqueue globally shared function work without coordinator ownership";
    EXPECT_EQ(failed_target_publications.load(std::memory_order_acquire), 5U)
        << "The failed one-file task should exhaust its bounded retry policy";
    const auto incomplete = session->runtime_decompilation_work_summary();
    ASSERT_TRUE(incomplete) << (incomplete ? "" : incomplete.error().message);
    EXPECT_EQ(incomplete->pending_functions, 0U)
        << "A source publication failure must not make the successful native artifact stale";
    const auto indexed_functions = session->runtime_dependency_backfill_progress();
    ASSERT_TRUE(indexed_functions) << (indexed_functions ? "" : indexed_functions.error().message);
    ASSERT_TRUE(indexed_functions->has_value());
    EXPECT_EQ(incomplete->eligible_functions, indexed_functions->value().total_functions)
        << "The completed backfill registry and cached project coverage must share one function denominator";
    const auto first_pass_counts = session->runtime_task_counts();
    ASSERT_TRUE(first_pass_counts) << (first_pass_counts ? "" : first_pass_counts.error().message);
    EXPECT_GT(first_pass_counts->failed, 0U);
    const auto successful_before_retry = successful_publications.load(std::memory_order_acquire);

    keep_source_failure.store(false, std::memory_order_release);
    const auto retried = session->start_decompile_all_functions();
    ASSERT_TRUE(retried) << (retried ? "" : retried.error().message);
    EXPECT_TRUE(retried->new_run);
    ASSERT_TRUE(wait_for_parent("all_internal_functions_and_sources_complete"))
        << "A later run must retry only the previously failed physical source file";
    const auto complete = session->runtime_decompilation_work_summary();
    ASSERT_TRUE(complete) << (complete ? "" : complete.error().message);
    EXPECT_EQ(complete->pending_functions, 0U);
    EXPECT_EQ(successful_publications.load(std::memory_order_acquire), successful_before_retry + 1U)
        << "The retry must not regenerate files that already completed in the first run";

    runtime_queue->reset();
    session->close();
    session.reset();
    workers->shutdown();
    std::filesystem::remove_all(config.directory, filesystem_error);
    EXPECT_FALSE(filesystem_error) << filesystem_error.message();
}

/// Verifies committed deltas schedule matching native work, ignore unrelated events, and stop at quiescence.
/// The external observer counts durable analysis-run markers because the session deliberately keeps its scheduler
/// mailbox private; a condition variable makes both the positive and negative checks bounded without polling.
TEST(ProjectRuntimeTest, CommittedTriggerEventsScheduleNativeDeltaAnalysisOnly) {
    const auto fixture = std::filesystem::path{RECODE_PROJECT_FIXTURE_DIR} / "services" / "analyzers" / "tests" /
                         "data" / "test_analyzers_integration_core.exe";
    const auto specification =
        std::filesystem::path{RECODE_PROJECT_FIXTURE_DIR} / "services" / "sleigh" / "specifications" / "x86-64.sla";
    ProjectConfig config;
    config.id = core::ProjectId{"automatic-analysis-delta-project"};
    config.directory = std::filesystem::temp_directory_path() / "recode-automatic-analysis-delta";
    config.primary_artifact = core::BinaryArtifact{
        core::ArtifactId{"primary"}, "test.exe", "PE", fixture.string(), 0U, "fixture", "x86-64", true};
    set_primary_test_artifact_identity(config);
    config.sleigh_specification = specification;

    std::error_code filesystem_error;
    std::filesystem::remove_all(config.directory, filesystem_error);
    ASSERT_FALSE(filesystem_error) << filesystem_error.message();

    auto workers = std::make_shared<recode::runtime::workers::WorkerPool>(
        recode::runtime::workers::WorkerPoolConfig{2U, 64U});
    auto bus = std::make_shared<recode::runtime::event_bus::EventBus>();
    std::mutex observed_mutex;
    std::condition_variable observed_condition;
    std::size_t analysis_run_event_count{};
    std::size_t matching_trigger_event_count{};
    std::size_t observed_event_count{};
    const auto observer = bus->subscribe(config.id, [&](const core::events::EventEnvelope& event) {
        {
            std::scoped_lock lock(observed_mutex);
            ++observed_event_count;
            if (event.event_type == "AnalysisRunStateChanged")
                ++analysis_run_event_count;
            else if (event.event_type == "MemoryStateChanged" || event.event_type == "ListingStateChanged" ||
                     event.event_type == "FunctionStateChanged")
                ++matching_trigger_event_count;
        }
        observed_condition.notify_all();
    });
    auto opened = recode::runtime::project::ProjectSession::open(config, workers, bus);
    ASSERT_TRUE(opened) << (opened ? "" : opened.error().message);
    auto session = std::move(*opened);
    session->set_analysis_task_callbacks(
        [](std::string_view) -> recode::core::Result<recode::analyzer::AnalysisOptions> {
            return recode::analyzer::AnalysisOptions{};
        },
        [](const auto&, const auto&, std::int64_t, std::int64_t) {}, {});
    const auto enabled_analysis = session->enable_analysis_processing();
    ASSERT_TRUE(enabled_analysis) << (enabled_analysis ? "" : enabled_analysis.error().message);

    // A canonical type write has no registered analysis trigger and must not start background work by itself.
    core::DataTypeDescriptor marker;
    marker.id = "automatic-analysis-unrelated-type";
    marker.name = "Automatic<Analysis>UnrelatedType";
    marker.kind = core::DataTypeKind::structure;
    marker.size = 1U;
    marker.alignment = 1U;
    const auto unrelated_commit = session->upsert_data_type(marker);
    ASSERT_TRUE(unrelated_commit) << (unrelated_commit ? "" : unrelated_commit.error().message);
    const auto stored_marker = session->query()->data_type(marker.id);
    ASSERT_TRUE(stored_marker);
    EXPECT_EQ(stored_marker->name, "Automatic_Analysis_UnrelatedType");
    EXPECT_EQ(stored_marker->source_name, "Automatic<Analysis>UnrelatedType");
    {
        std::unique_lock lock(observed_mutex);
        EXPECT_FALSE(observed_condition.wait_for(lock, std::chrono::milliseconds{150},
                                                 [&] { return analysis_run_event_count != 0U; }));
    }
    const auto tasks_before_binary_load = session->runtime_task_page(
        0, 50U, std::nullopt, std::nullopt, std::nullopt, "analysis_delta", "analysis");
    ASSERT_TRUE(tasks_before_binary_load)
        << (tasks_before_binary_load ? "" : tasks_before_binary_load.error().message);
    EXPECT_TRUE(tasks_before_binary_load->empty())
        << "An unrelated canonical type event must not admit an automatic analysis task";

    // Loading commits memory/listing/function events, which must start and complete one native delta run.
    const auto loaded = session->load_primary_binary();
    ASSERT_TRUE(loaded) << (loaded ? "" : loaded.error().message);
    ASSERT_GT(loaded->decoded_instructions, 0U);
    {
        std::unique_lock lock(observed_mutex);
        ASSERT_TRUE(observed_condition.wait_for(lock, std::chrono::seconds{10},
                                                [&] { return analysis_run_event_count >= 2U; }));
        const auto quiet_deadline = std::chrono::steady_clock::now() + std::chrono::seconds{5};
        while (std::chrono::steady_clock::now() < quiet_deadline) {
            const auto previous_event_count = observed_event_count;
            if (!observed_condition.wait_for(lock, std::chrono::milliseconds{500},
                                             [&] { return observed_event_count != previous_event_count; }))
                break;
        }
        EXPECT_EQ(analysis_run_event_count % 2U, 0U)
            << "Every automatic run must persist both its start and completion event";
        EXPECT_LE(analysis_run_event_count, matching_trigger_event_count * 2U)
            << "Run-state events must not recursively retrigger analysis without new matching commits";
    }

    const auto automatic_tasks = session->runtime_task_page(
        0, 500U, std::nullopt, std::nullopt, std::nullopt, "analysis_delta", "analysis");
    ASSERT_TRUE(automatic_tasks) << (automatic_tasks ? "" : automatic_tasks.error().message);
    ASSERT_FALSE(automatic_tasks->empty())
        << "Committed trigger events must be represented by durable tasks in the shared analysis queue";
    for (const auto& task : *automatic_tasks) {
        EXPECT_EQ(task.queue_name, "analysis");
        EXPECT_EQ(task.task_kind, "analysis_delta");
        EXPECT_EQ(task.status, "completed") << task.last_error;
        EXPECT_EQ(task.attempt_count, 1U) << task.last_error;
    }

    bus->unsubscribe(observer);
    session->close();
    session.reset();
    workers->shutdown();
    std::filesystem::remove_all(config.directory, filesystem_error);
    EXPECT_FALSE(filesystem_error) << filesystem_error.message();
}

} // namespace
} // namespace recode::runtime::project::tests
