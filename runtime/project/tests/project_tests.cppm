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
import recode.runtime.program_analysis.source_provider;
import recode.runtime.program_analysis.graph_page_codec;
import recode.runtime.program_analysis.analysis_catalog;
import recode.runtime.program_analysis.psm_build_admission;
import recode.runtime.program_analysis.process_memory_sampler;
import recode.runtime.storage.sqlite_connection;
import recode.runtime.workers.task;
import recode.runtime.analysis.read_set_currentness;
import recode.runtime.workers.pool;
import recode.observability.telemetry;
import recode.service.class_recovery.snapshot_store;
import recode.service.global_dfg;
import analyzer;
import std;

namespace recode::runtime::project::tests {
namespace {
/// Leaves one GiB beyond the runtime reserve for transient fixture and PSM model growth.
inline constexpr std::uint64_t psm_build_test_additional_headroom_bytes{1024ULL * 1024ULL * 1024ULL};
inline constexpr std::uint64_t psm_build_test_minimum_available_physical_bytes{
    recode::runtime::program_analysis::runtime_psm_minimum_available_physical_reserve_bytes +
    psm_build_test_additional_headroom_bytes};

/// Creates a deterministic copy-on-test project path under the platform temp directory.
[[nodiscard]] std::filesystem::path test_directory() {
    // Keep concurrent CTest runs in separate worktrees from deleting each other's live SQLite projections.
    static const auto process_scoped_name = [] {
        const auto clock_token = std::chrono::steady_clock::now().time_since_epoch().count();
        const auto thread_token = std::hash<std::thread::id>{}(std::this_thread::get_id());
        return "recode-end-to-end-project-" + std::to_string(clock_token) + "-" + std::to_string(thread_token);
    }();
    const auto path = std::filesystem::temp_directory_path() / process_scoped_name;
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
[[nodiscard]] core::Result<core::Revision>
prepare_test_function_source_layouts(ProjectSession& session, std::span<const core::FunctionSnapshot> functions,
                                     core::Revision expected_revision) {
    std::vector<core::GeneratedSourceFile> files;
    files.reserve(functions.size() * 2U);
    for (const auto& function : functions) {
        const auto identity = function.key.entity.value();
        const auto token = core::sha256_digest_hex(identity);
        core::GeneratedSourceFile header;
        header.id = "test-function-header:" + token;
        header.relative_path = "functions/test/" + token + ".h";
        header.kind = core::GeneratedSourceFileKind::header;
        header.members.push_back(
            {core::GeneratedSourceEntityKind::function, identity, core::GeneratedSourceEntityRole::declaration});
        files.push_back(std::move(header));

        core::GeneratedSourceFile implementation;
        implementation.id = "test-function-implementation:" + token;
        implementation.relative_path = "functions/test/" + token + ".cpp";
        implementation.kind = core::GeneratedSourceFileKind::implementation;
        implementation.members.push_back(
            {core::GeneratedSourceEntityKind::function, identity, core::GeneratedSourceEntityRole::definition});
        files.push_back(std::move(implementation));
    }
    if (files.empty())
        return expected_revision;
    return session.mutate_generated_source_files(std::move(files), {}, expected_revision, false);
}

/// Adds source-navigation-only memberships without changing any function or instruction input rows.
[[nodiscard]] core::Result<core::Revision> prepare_test_metadata_only_source_layouts(
    recode::runtime::api::ProjectFacade& facade, std::span<const core::FunctionSnapshot> functions,
    core::Revision expected_revision) {
    std::vector<core::GeneratedSourceFile> files;
    files.reserve(functions.size());
    for (const auto& function : functions) {
        const auto identity = function.key.entity.value();
        const auto token = core::sha256_digest_hex(identity);
        core::GeneratedSourceFile header;
        header.id = "test-dfg-reuse-source-map:" + token;
        header.relative_path = "functions/reuse-metadata/" + token + ".h";
        header.kind = core::GeneratedSourceFileKind::header;
        header.members.push_back({core::GeneratedSourceEntityKind::function, identity,
                                  core::GeneratedSourceEntityRole::declaration});
        files.push_back(std::move(header));
    }
    if (files.empty())
        return expected_revision;
    return facade.mutate_generated_source_files(std::move(files), {}, expected_revision, false);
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

    const auto renamed = session->rename_namespace(original_namespace->id, "engine", "eng");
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
    const auto analyzed = facade->analyze();
    ASSERT_TRUE(analyzed) << (analyzed ? "" : analyzed.error().message);
    ASSERT_TRUE(wait_for_project_analysis_quiescence(*facade, runtime->workers(), std::chrono::seconds{10},
                                                     std::chrono::milliseconds{250}));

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

    const core::Address string_address{core::AddressSpaceId{"ram"}, 0x14000C290U};
    const std::array<core::Address, 2> repeated_string_addresses{string_address, string_address};
    const auto typed_string_roots = facade->query()->data_objects_starting_at(repeated_string_addresses);
    ASSERT_TRUE(typed_string_roots) << (typed_string_roots ? "" : typed_string_roots.error().message);
    EXPECT_TRUE(typed_string_roots->empty())
        << "The default lookup excludes untyped string roots for typed-only consumers";
    const auto string_roots = facade->query()->data_objects_starting_at(repeated_string_addresses, true);
    ASSERT_TRUE(string_roots) << (string_roots ? "" : string_roots.error().message);
    ASSERT_EQ(string_roots->size(), 1U) << "Repeated address inputs must deduplicate to one root";
    EXPECT_TRUE(std::ranges::any_of(*string_roots, [](const core::DataObject& data) {
        return data.provenance.starts_with("legacy-analysis:") && data.string_value &&
               data.value == "GTA-like native analysis integration fixture";
    })) << "Analyzer string objects must remain visible to Listing when they have no catalog type ID";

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
    EXPECT_TRUE(std::ranges::any_of(first_functions, [](const core::FunctionSnapshot& function) {
        return function.signature && function.signature->source == "analysis" &&
               !function.signature->parameters.empty();
    })) << "Committed non-PDB analyzer prototypes must be retained in FunctionSnapshot";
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
        return function.name == "engine_tick";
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

    const auto repeated = facade->analyze();
    ASSERT_TRUE(repeated) << (repeated ? "" : repeated.error().message);
    ASSERT_TRUE(wait_for_project_analysis_quiescence(*facade, runtime->workers(), std::chrono::seconds{10},
                                                     std::chrono::milliseconds{250}));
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

    const auto string_before_partial = facade->query()->data_objects_starting_at(repeated_string_addresses, true);
    ASSERT_TRUE(string_before_partial) << (string_before_partial ? "" : string_before_partial.error().message);
    ASSERT_EQ(string_before_partial->size(), 1U);
    EXPECT_EQ(string_before_partial->front().provenance, "legacy-analysis:13:ASCII Strings");
    recode::analyzer::AnalysisOptions selected_profile;
    selected_profile.ascii_minimum_length = 1024U;
    const auto partial = facade->analyze(selected_profile);
    ASSERT_TRUE(partial) << (partial ? "" : partial.error().message);
    ASSERT_TRUE(wait_for_project_analysis_quiescence(*facade, runtime->workers(), std::chrono::seconds{10},
                                                     std::chrono::milliseconds{250}));
    const auto string_after_partial = facade->query()->data_objects_starting_at(repeated_string_addresses, true);
    ASSERT_TRUE(string_after_partial) << (string_after_partial ? "" : string_after_partial.error().message);
    EXPECT_TRUE(string_after_partial->empty())
        << "A selected partial run must retire the missing output of the ASCII Strings producer";
    const auto partial_event_history = read_project_event_history(config);
    ASSERT_TRUE(partial_event_history) << (partial_event_history ? "" : partial_event_history.error().message);
    EXPECT_TRUE(std::ranges::any_of(*partial_event_history, [](const core::events::EventEnvelope& event) {
        return event.event_type == "DataObjectRemoved" &&
               event.aggregate_id.starts_with("data.analysis.string.0x14000C290.");
    })) << "Producer-scoped string reconciliation must append a durable removal tombstone";
    const auto user_root_after_partial = facade->query()->data_objects_starting_at(selected_root_address, true);
    ASSERT_TRUE(user_root_after_partial) << (user_root_after_partial ? "" : user_root_after_partial.error().message);
    ASSERT_EQ(user_root_after_partial->size(), 1U);
    EXPECT_EQ(user_root_after_partial->front().id.value(), "user-selected-over-analyzer-test");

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
    const auto initial_dfg_generation = facade->active_global_dfg_generation();
    ASSERT_TRUE(initial_dfg_generation)
        << (initial_dfg_generation ? "" : initial_dfg_generation.error().message);
    EXPECT_FALSE(initial_dfg_generation->has_value());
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
    for (const auto& initial : *initial_listing_instructions) {
        const auto at_address = promoted_by_address.find(initial.key.address.offset);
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
    ASSERT_EQ(repeated_functions.size(), first_functions.size());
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

    // Whole-program analysis must start from the persisted Low P-code rows exposed by the same pinned project query.
    const recode::runtime::program_analysis::GlobalDfgProjectSourceProvider source_provider{
        *facade->query(), [&](const core::Instruction& instruction, const core::ProcessorContext& context) {
            return facade->decode_instruction(
                core::contracts::DecodeRequest{instruction.key.address, instruction.bytes, context});
        }, core::ProcessorContext{{{"addrsize", 2U}, {"opsize", 1U}, {"rexprefix", 0U}, {"longMode", 1U}}}};
    core::contracts::ProjectModelFunctionCursorPageRequest function_page_request{std::nullopt, 8U};
    std::optional<core::FunctionSnapshot> source_function;
    std::uint64_t source_function_row_sequence{};
    std::optional<core::contracts::GlobalDfgFunctionInput> global_dfg_input;
    std::vector<recode::observability::telemetry::CapturedSpanRecord> source_spans;
    {
        recode::observability::telemetry::SpanCaptureScope spans;
        while (true) {
            auto page = source_provider.function_page(function_page_request);
            ASSERT_TRUE(page) << (page ? "" : page.error().message);
            ASSERT_FALSE(page->functions.empty());
            for (std::size_t index{}; index < page->functions.size(); ++index) {
                const auto& candidate = page->functions[index];
                const bool has_listing_instruction = std::ranges::any_of(
                    *promoted_listing_instructions, [&](const auto& instruction) {
                        return candidate.body.contains(instruction.key.address);
                    });
                if (!has_listing_instruction)
                    continue;
                source_function = candidate;
                source_function_row_sequence = page->row_sequences[index];
                break;
            }
            if (source_function || !page->has_more)
                break;
            ASSERT_TRUE(page->next_cursor);
            function_page_request.cursor = std::move(page->next_cursor);
        }
        ASSERT_TRUE(source_function) << "The project fixture should contain at least one function with Listing rows";
        auto input = source_provider.load_function_input(*source_function, source_function_row_sequence);
        ASSERT_TRUE(input) << (input ? "" : input.error().message);
        global_dfg_input = std::move(*input);
        source_spans = spans.spans();
    }
    ASSERT_TRUE(global_dfg_input);
    EXPECT_EQ(global_dfg_input->function.key, source_function->key);
    EXPECT_FALSE(global_dfg_input->instructions.empty());
    EXPECT_TRUE(std::ranges::all_of(global_dfg_input->instructions, [&](const auto& instruction) {
        return source_function->body.contains(instruction.key.address);
    }));
    for (const auto& listing_instruction : *promoted_listing_instructions) {
        if (!source_function->body.contains(listing_instruction.key.address))
            continue;
        EXPECT_TRUE(std::ranges::any_of(global_dfg_input->instructions, [&](const auto& source_instruction) {
            return source_instruction.key.address == listing_instruction.key.address &&
                   source_instruction.bytes == listing_instruction.bytes;
        })) << "The runtime Low P-code source must include chunk-backed Listing instruction "
            << core::format_address(listing_instruction.key.address);
    }
    EXPECT_TRUE(std::ranges::any_of(global_dfg_input->instructions, [](const auto& instruction) {
        return !instruction.pcode.operations.empty();
    })) << "The runtime Global DFG adapter must preserve decoded Low P-code rather than substitute High P-code";
    EXPECT_GT(global_dfg_input->body_revision, 0U);
    EXPECT_TRUE(std::ranges::any_of(source_spans, [](const auto& span) {
        return span.name == "program_analysis.source.function_page";
    }));
    EXPECT_TRUE(std::ranges::any_of(source_spans, [](const auto& span) {
        return span.name == "program_analysis.source.load_function_input";
    }));
    EXPECT_TRUE(std::ranges::any_of(source_spans, [](const auto& span) {
        return span.name == "projection.instructions_in_cursor_page";
    })) << "The bounded merge of direct and chunk-backed instruction sources must be observable";

    // Build through ProjectSession so this checks the durable ObjectStore body adapter, architecture-derived ABI, and
    // revision fence in addition to the canonical Low P-code graph builder.
    std::shared_ptr<const core::contracts::GlobalDfgLocalGraph> project_graph;
    std::vector<recode::observability::telemetry::CapturedSpanRecord> graph_build_spans;
    {
        recode::observability::telemetry::SpanCaptureScope spans;
        auto built = facade->build_global_dfg_function(*source_function, source_function_row_sequence);
        ASSERT_TRUE(built) << (built ? "" : built.error().message);
        project_graph = std::move(*built);
        graph_build_spans = spans.spans();
    }
    ASSERT_TRUE(project_graph);
    EXPECT_EQ(project_graph->function, source_function->key);
    EXPECT_FALSE(project_graph->operations.empty());
    EXPECT_TRUE(std::ranges::any_of(graph_build_spans, [](const auto& span) {
        return span.name == "program_analysis.runtime.build_local_graph";
    })) << "The native project input must pass through the runtime's revision-fenced graph path";
    EXPECT_TRUE(std::ranges::any_of(graph_build_spans, [](const auto& span) {
        return span.name == "global_dfg.service.build_function";
    })) << "The runtime must call the canonical Global DFG builder";
    EXPECT_TRUE(std::ranges::any_of(graph_build_spans, [](const auto& span) {
        return span.name == "program_analysis.dfg_body_store.write";
    })) << "The canonical input must be published to the durable ObjectStore body repository";
    const auto generation_after_local_build = facade->active_global_dfg_generation();
    ASSERT_TRUE(generation_after_local_build)
        << (generation_after_local_build ? "" : generation_after_local_build.error().message);
    EXPECT_FALSE(generation_after_local_build->has_value())
        << "A local function build must not publish a whole-program DFG generation";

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

/// Exercises the end-to-end orphan sweep after project open without a retired bundle to trigger catalog cleanup.
TEST(ProjectRuntimeTest, StartupGcRemovesUnreferencedPsmSnapshotThroughBoundedSweep) {
    const auto fixture = std::filesystem::path(RECODE_PROJECT_FIXTURE_DIR) / "services" / "analyzers" / "tests" /
                         "data" / "test_analyzers_integration_core.exe";
    const auto specification =
        std::filesystem::path(RECODE_PROJECT_FIXTURE_DIR) / "services" / "sleigh" / "specifications" / "x86-64.sla";
    ProjectConfig config;
    config.id = core::ProjectId{"psm-orphan-sweep-project"};
    config.directory = test_directory();
    config.automatic_analysis_enabled = false;
    config.primary_artifact = core::BinaryArtifact{
        core::ArtifactId{"primary"}, "test.exe", "PE", fixture.string(), 0, "fixture", "x86-64", true};
    set_primary_test_artifact_identity(config);
    config.sleigh_specification = specification;

    recode::core::contracts::SemanticSnapshotStoreLimits snapshot_limits;
    snapshot_limits.maximum_snapshot_bytes = 1024U * 1024U;
    snapshot_limits.maximum_store_bytes = 4U * 1024U * 1024U;
    recode::services::class_recovery::FileSemanticSnapshotStore snapshot_store{
        config.directory / "program-analysis" / "psm-snapshots", snapshot_limits};
    const auto orphan = snapshot_store.publish_snapshot("snapshot published before its catalog mapping");
    ASSERT_TRUE(orphan) << (orphan ? "" : orphan.error().message);

    auto runtime = std::make_shared<RuntimeCore>(RuntimeConfig{recode::runtime::workers::WorkerPoolConfig{2U, 64U}});
    auto opened = recode::runtime::api::ProjectFacade::open(runtime, config);
    ASSERT_TRUE(opened) << (opened ? "" : opened.error().message);
    auto facade = *opened;
    const auto loaded = facade->load();
    ASSERT_TRUE(loaded) << (loaded ? "" : loaded.error().message);

    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds{15};
    std::string gc_status;
    std::string gc_error;
    bool completed{};
    while (std::chrono::steady_clock::now() < deadline) {
        const auto tasks = facade->runtime_task_page(0, 16U, std::nullopt, std::nullopt, std::nullopt,
                                                     "reclaim_program_analysis");
        ASSERT_TRUE(tasks) << (tasks ? "" : tasks.error().message);
        const auto gc_task = std::ranges::find_if(*tasks, [](const auto& task) {
            return task.deduplication_key == "program_analysis_gc";
        });
        if (gc_task != tasks->end()) {
            gc_status = gc_task->status;
            gc_error = gc_task->last_error;
            if (gc_status == "completed") {
                completed = gc_task->result_key == "analysis_gc_pass_complete";
                break;
            }
            if (gc_status == "failed" || gc_status == "cancelled" || gc_status == "superseded")
                break;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds{25});
    }
    ASSERT_TRUE(completed) << "Snapshot orphan sweep status=" << gc_status << "; error=" << gc_error;
    const auto missing = snapshot_store.load_snapshot(*orphan);
    ASSERT_FALSE(missing);
    EXPECT_EQ(missing.error().code, core::DiagnosticCode::resource_unavailable);
    const auto page = snapshot_store.snapshot_generation_page({}, 1U);
    ASSERT_TRUE(page) << (page ? "" : page.error().message);
    EXPECT_TRUE(page->entries.empty());
    EXPECT_FALSE(page->has_more);
}

TEST(ProjectRuntimeTest, DurableProgramSemanticsTaskPublishesPagedDfgGeneration) {
    const auto fixture = std::filesystem::path(RECODE_PROJECT_FIXTURE_DIR) / "services" / "analyzers" / "tests" /
                         "data" / "test_analyzers_integration_core.exe";
    const auto specification =
        std::filesystem::path(RECODE_PROJECT_FIXTURE_DIR) / "services" / "sleigh" / "specifications" / "x86-64.sla";
    ProjectConfig config;
    config.id = core::ProjectId{"durable-program-semantics-project"};
    config.directory = test_directory();
    config.automatic_analysis_enabled = false;
    config.primary_artifact = core::BinaryArtifact{
        core::ArtifactId{"primary"}, "test.exe", "PE", fixture.string(), 0, "fixture", "x86-64", true};
    set_primary_test_artifact_identity(config);
    config.sleigh_specification = specification;

    auto runtime = std::make_shared<RuntimeCore>(RuntimeConfig{recode::runtime::workers::WorkerPoolConfig{2U, 64U}});
    auto opened = recode::runtime::api::ProjectFacade::open(runtime, config);
    ASSERT_TRUE(opened) << (opened ? "" : opened.error().message);
    auto facade = *opened;
    const auto loaded = facade->load();
    ASSERT_TRUE(loaded) << (loaded ? "" : loaded.error().message);
    ASSERT_GT(facade->query()->functions().size(), 0U);

    const auto started = facade->start_program_semantics_dfg_build();
    ASSERT_TRUE(started) << (started ? "" : started.error().message);
    EXPECT_TRUE(started->new_run);
    const auto task_id = started->task_id;
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::minutes{3};
    bool completed{};
    std::string terminal_status;
    std::string terminal_error;
    std::string terminal_payload;
    std::string terminal_parameters;
    while (std::chrono::steady_clock::now() < deadline) {
        const auto task = facade->runtime_program_semantics_task();
        ASSERT_TRUE(task) << (task ? "" : task.error().message);
        ASSERT_TRUE(task->has_value());
        if (task->value().task_id != task_id) {
            terminal_error = "The stable program-semantic task identity changed while it was running";
            break;
        }
        terminal_status = task->value().status;
        terminal_error = task->value().last_error;
        terminal_payload = task->value().payload_json;
        terminal_parameters = task->value().parameters_json;
        if (terminal_status == "completed") {
            completed = task->value().result_key == "dfg_generation_published";
            break;
        }
        if (terminal_status == "failed" || terminal_status == "cancelled" || terminal_status == "superseded")
            break;
        std::this_thread::sleep_for(std::chrono::milliseconds{25});
    }
    ASSERT_TRUE(completed) << "DFG task status=" << terminal_status << "; error=" << terminal_error
                           << "; payload=" << terminal_payload << "; parameters=" << terminal_parameters;

    const auto active = facade->active_global_dfg_generation();
    ASSERT_TRUE(active) << (active ? "" : active.error().message);
    ASSERT_TRUE(active->has_value());
    EXPECT_EQ(active->value().source_revision, facade->state().revision.value);
    EXPECT_GT(active->value().coverage.functions_seen, 0U);
    EXPECT_GT(active->value().coverage.graphs_built, 0U);
    EXPECT_EQ(active->value().coverage.functions_seen,
              active->value().coverage.graphs_built + active->value().coverage.external_functions +
                  active->value().coverage.unavailable_functions);
    const auto first_page = facade->global_dfg_generation_function_page(active->value().generation_id,
                                                                         std::nullopt, 16U);
    ASSERT_TRUE(first_page) << (first_page ? "" : first_page.error().message);
    ASSERT_FALSE(first_page->functions.empty());
    EXPECT_LE(first_page->functions.size(), 16U);
    const auto first_built_function = std::find_if(
        first_page->functions.begin(), first_page->functions.end(), [](const auto& function) {
            return function.availability == recode::runtime::program_analysis::DfgFunctionAvailability::built;
        });
    ASSERT_NE(first_built_function, first_page->functions.end());
    const auto first_operation_page = facade->global_dfg_generation_function_section_page(
        active->value().generation_id, first_built_function->function_key,
        recode::runtime::program_analysis::DfgGraphSection::operations, 0U, 2U);
    ASSERT_TRUE(first_operation_page) << (first_operation_page ? "" : first_operation_page.error().message);
    ASSERT_FALSE(first_operation_page->rows_json.empty());
    EXPECT_GT(first_operation_page->total_rows, 0U);
    EXPECT_NE(first_operation_page->rows_json.front().find("\"opcode\""), std::string::npos);
    if (first_operation_page->total_rows > 1U) {
        const auto second_operation_page = facade->global_dfg_generation_function_section_page(
            active->value().generation_id, first_built_function->function_key,
            recode::runtime::program_analysis::DfgGraphSection::operations, 1U, 1U);
        ASSERT_TRUE(second_operation_page) << (second_operation_page ? "" : second_operation_page.error().message);
        ASSERT_EQ(second_operation_page->rows_json.size(), 1U);
        EXPECT_EQ(second_operation_page->offset, 1U);
        EXPECT_EQ(second_operation_page->total_rows, first_operation_page->total_rows);
    }

    facade->close();
    runtime->shutdown();

    auto reopened_runtime =
        std::make_shared<RuntimeCore>(RuntimeConfig{recode::runtime::workers::WorkerPoolConfig{2U, 64U}});
    const auto reopened = recode::runtime::api::ProjectFacade::open(reopened_runtime, config);
    ASSERT_TRUE(reopened) << (reopened ? "" : reopened.error().message);
    const auto reopened_loaded = (*reopened)->load();
    ASSERT_TRUE(reopened_loaded) << (reopened_loaded ? "" : reopened_loaded.error().message);
    const auto reopened_active = (*reopened)->active_global_dfg_generation();
    ASSERT_TRUE(reopened_active) << (reopened_active ? "" : reopened_active.error().message);
    ASSERT_TRUE(reopened_active->has_value());
    EXPECT_EQ(reopened_active->value().generation_id, active->value().generation_id);
    EXPECT_EQ(reopened_active->value().source_revision, active->value().source_revision);
    const auto reopened_page = (*reopened)->global_dfg_generation_function_page(
        reopened_active->value().generation_id, std::nullopt, 16U);
    ASSERT_TRUE(reopened_page) << (reopened_page ? "" : reopened_page.error().message);
    EXPECT_EQ(reopened_page->functions.size(), first_page->functions.size());
    const auto persisted_task = (*reopened)->runtime_program_semantics_task();
    ASSERT_TRUE(persisted_task) << (persisted_task ? "" : persisted_task.error().message);
    ASSERT_TRUE(persisted_task->has_value());
    EXPECT_EQ(persisted_task->value().task_id, task_id);

    // Reopening can replay or publish additional source facts after the last DFG publication. Keep serving the
    // durable last-good generation, then wait for the coalesced task to publish the newest project revision.
    const auto reopen_deadline = std::chrono::steady_clock::now() + std::chrono::minutes{3};
    bool reopened_current_generation{};
    std::string reopen_task_status;
    std::string reopen_task_error;
    while (std::chrono::steady_clock::now() < reopen_deadline) {
        const auto latest_task = (*reopened)->runtime_program_semantics_task();
        ASSERT_TRUE(latest_task) << (latest_task ? "" : latest_task.error().message);
        ASSERT_TRUE(latest_task->has_value());
        reopen_task_status = latest_task->value().status;
        reopen_task_error = latest_task->value().last_error;
        const auto latest_generation = (*reopened)->active_global_dfg_generation();
        ASSERT_TRUE(latest_generation) << (latest_generation ? "" : latest_generation.error().message);
        ASSERT_TRUE(latest_generation->has_value());
        if (reopen_task_status == "completed" &&
            latest_generation->value().source_revision == (*reopened)->state().revision.value &&
            latest_task->value().requested_revision == (*reopened)->state().revision.value &&
            latest_task->value().result_key == "dfg_generation_published") {
            reopened_current_generation = true;
            break;
        }
        if (reopen_task_status == "failed" || reopen_task_status == "cancelled")
            break;
        std::this_thread::sleep_for(std::chrono::milliseconds{25});
    }
    ASSERT_TRUE(reopened_current_generation)
        << "Reopened DFG did not catch up: task_status=" << reopen_task_status << "; error=" << reopen_task_error
        << "; project_revision=" << (*reopened)->state().revision.value;
    const auto current_generation = (*reopened)->active_global_dfg_generation();
    ASSERT_TRUE(current_generation) << (current_generation ? "" : current_generation.error().message);
    ASSERT_TRUE(current_generation->has_value());
    const auto current_members =
        (*reopened)->global_dfg_generation_function_page(current_generation->value().generation_id, std::nullopt, 16U);
    ASSERT_TRUE(current_members) << (current_members ? "" : current_members.error().message);
    const auto current_built_function =
        std::find_if(current_members->functions.begin(), current_members->functions.end(), [](const auto& function) {
            return function.availability == recode::runtime::program_analysis::DfgFunctionAvailability::built;
        });
    ASSERT_NE(current_built_function, current_members->functions.end());
    const auto cold_operation_page = (*reopened)->global_dfg_generation_function_section_page(
        current_generation->value().generation_id, current_built_function->function_key,
        recode::runtime::program_analysis::DfgGraphSection::operations, 0U, 2U);
    ASSERT_TRUE(cold_operation_page) << (cold_operation_page ? "" : cold_operation_page.error().message);
    EXPECT_FALSE(cold_operation_page->rows_json.empty());
    EXPECT_GT(cold_operation_page->total_rows, 0U);
    EXPECT_NE(cold_operation_page->rows_json.front().find("\"opcode\""), std::string::npos);
    const auto reused = (*reopened)->start_program_semantics_dfg_build();
    ASSERT_TRUE(reused) << (reused ? "" : reused.error().message);
    EXPECT_FALSE(reused->new_run) << "A fresh session did not coalesce a current DFG build: current_revision="
                                  << (*reopened)->state().revision.value
                                  << "; requested_revision=" << persisted_task->value().requested_revision
                                  << "; result_key=" << persisted_task->value().result_key
                                  << "; published_revision=" << reopened_active->value().source_revision;

    {
        // Generated-source membership changes the project revision, but it is not an input to local Low P-code DFGs.
        const auto project_query = (*reopened)->query();
        recode::runtime::program_analysis::GlobalDfgProjectSourceProvider source_provider{*project_query};
        const auto find_body_revision = [&](const auto& provider) -> core::Result<std::uint64_t> {
            std::optional<core::contracts::ProjectModelFunctionCursor> cursor;
            do {
                const core::contracts::ProjectModelFunctionCursorPageRequest request{cursor, 128U};
                const auto page = provider.function_page(request);
                if (!page)
                    return std::unexpected(page.error());
                for (std::size_t index{}; index < page->functions.size(); ++index) {
                    const auto& function = page->functions[index];
                    const auto key = function.key.entity.value() + "@" + function.key.entry.space.name() + ":" +
                                     std::to_string(function.key.entry.offset);
                    if (key == current_built_function->function_key)
                        return provider.source_body_revision(function, page->row_sequences[index]);
                }
                if (!page->has_more)
                    break;
                if (!page->next_cursor || (cursor && *cursor == *page->next_cursor))
                    return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                             "Test source inventory cursor did not advance"));
                cursor = page->next_cursor;
            } while (true);
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Selected built function was absent from the source inventory"));
        };
        const auto body_revision_before_metadata_change = find_body_revision(source_provider);
        ASSERT_TRUE(body_revision_before_metadata_change)
            << (body_revision_before_metadata_change ? "" : body_revision_before_metadata_change.error().message);
        EXPECT_EQ(*body_revision_before_metadata_change, current_built_function->source_body_revision);
        const auto functions_before_metadata_change = project_query->functions();
        const auto metadata_function =
            std::ranges::find_if(functions_before_metadata_change, [&](const auto& function) {
                const auto key = function.key.entity.value() + "@" + function.key.entry.space.name() + ":" +
                                 std::to_string(function.key.entry.offset);
                return key == current_built_function->function_key;
            });
        ASSERT_NE(metadata_function, functions_before_metadata_change.end());
        const std::span<const core::FunctionSnapshot> one_metadata_function{std::addressof(*metadata_function), 1U};
        const auto metadata_revision =
            prepare_test_metadata_only_source_layouts(**reopened, one_metadata_function, (*reopened)->state().revision);
        ASSERT_TRUE(metadata_revision) << (metadata_revision ? "" : metadata_revision.error().message);
        EXPECT_GT(metadata_revision->value, current_generation->value().source_revision);

        const auto changed_project_query = (*reopened)->query();
        recode::runtime::program_analysis::GlobalDfgProjectSourceProvider changed_source_provider{
            *changed_project_query};
        const auto body_revision_after_metadata_change = find_body_revision(changed_source_provider);
        ASSERT_TRUE(body_revision_after_metadata_change)
            << (body_revision_after_metadata_change ? "" : body_revision_after_metadata_change.error().message);
        EXPECT_EQ(*body_revision_after_metadata_change, *body_revision_before_metadata_change)
            << "A source-navigation-only mutation must preserve the complete function plus instruction revision";

        std::string successor_generation_id;
        {
            std::optional<core::Result<recode::runtime::task_queue::EnqueueResult>> rebuild_result;
            try {
                rebuild_result.emplace((*reopened)->start_program_semantics_dfg_build());
            } catch (const std::exception& error) {
                FAIL() << "Starting the metadata-only DFG successor threw: " << error.what();
            }
            ASSERT_TRUE(rebuild_result.has_value());
            const auto& rebuild = *rebuild_result;
            ASSERT_TRUE(rebuild) << (rebuild ? "" : rebuild.error().message);
            const auto rebuild_deadline = std::chrono::steady_clock::now() + std::chrono::minutes{3};
            bool successor_published{};
            std::string successor_status;
            std::string successor_error;
            while (std::chrono::steady_clock::now() < rebuild_deadline) {
                const auto task = (*reopened)->runtime_program_semantics_task();
                ASSERT_TRUE(task) << (task ? "" : task.error().message);
                ASSERT_TRUE(task->has_value());
                successor_status = task->value().status;
                successor_error = task->value().last_error;
                const auto generation = (*reopened)->active_global_dfg_generation();
                ASSERT_TRUE(generation) << (generation ? "" : generation.error().message);
                ASSERT_TRUE(generation->has_value());
                if (task->value().task_id == rebuild->task_id && successor_status == "completed" &&
                    generation->value().source_revision == (*reopened)->state().revision.value) {
                    successor_published = true;
                    successor_generation_id = generation->value().generation_id;
                    break;
                }
                if (successor_status == "failed" || successor_status == "cancelled" || successor_status == "superseded")
                    break;
                std::this_thread::sleep_for(std::chrono::milliseconds{25});
            }
            ASSERT_TRUE(successor_published)
                << "Metadata-only DFG successor did not publish: status=" << successor_status
                << "; error=" << successor_error;
        }
        ASSERT_FALSE(successor_generation_id.empty());
        const auto page_reference_connection =
            recode::runtime::storage::SqliteConnection::open(config.directory / "projection.sqlite");
        ASSERT_TRUE(page_reference_connection)
            << (page_reference_connection ? "" : page_reference_connection.error().message);
        const auto read_page_references = [&](std::string_view generation_id) {
            return (*page_reference_connection)->query_text_rows(
                "SELECT section,page_index,object_id,byte_length FROM program_analysis_dfg_graph_page_v1 "
                "WHERE generation_id=? AND function_key=? ORDER BY section,page_index;",
                std::array<std::string, 2U>{std::string{generation_id}, current_built_function->function_key});
        };
        const auto source_page_references = read_page_references(current_generation->value().generation_id);
        ASSERT_TRUE(source_page_references)
            << (source_page_references ? "" : source_page_references.error().message);
        ASSERT_FALSE(source_page_references->empty());
        const auto successor_page_references = read_page_references(successor_generation_id);
        ASSERT_TRUE(successor_page_references)
            << (successor_page_references ? "" : successor_page_references.error().message);
        EXPECT_EQ(*successor_page_references, *source_page_references)
            << "A source-navigation-only revision must preserve the same immutable DFG page references";

        // Publish a third bundle so the durable cleanup task has history older than its keep-last window.
        core::DataTypeDescriptor gc_trigger_type;
        gc_trigger_type.id = "program-analysis-gc-trigger-type";
        gc_trigger_type.name = "ProgramAnalysisGcTriggerType";
        gc_trigger_type.kind = core::DataTypeKind::unsigned_integer;
        gc_trigger_type.size = 4U;
        gc_trigger_type.alignment = 4U;
        const auto gc_trigger_revision = (*reopened)->upsert_data_type(gc_trigger_type);
        ASSERT_TRUE(gc_trigger_revision) << (gc_trigger_revision ? "" : gc_trigger_revision.error().message);
        const auto gc_trigger_build = (*reopened)->start_program_semantics_dfg_build();
        ASSERT_TRUE(gc_trigger_build) << (gc_trigger_build ? "" : gc_trigger_build.error().message);
        const auto gc_trigger_deadline = std::chrono::steady_clock::now() + std::chrono::minutes{3};
        bool gc_trigger_generation_published{};
        std::string gc_trigger_status;
        std::string gc_trigger_error;
        while (std::chrono::steady_clock::now() < gc_trigger_deadline) {
            const auto task = (*reopened)->runtime_program_semantics_task();
            ASSERT_TRUE(task) << (task ? "" : task.error().message);
            ASSERT_TRUE(task->has_value());
            gc_trigger_status = task->value().status;
            gc_trigger_error = task->value().last_error;
            const auto generation = (*reopened)->active_global_dfg_generation();
            ASSERT_TRUE(generation) << (generation ? "" : generation.error().message);
            ASSERT_TRUE(generation->has_value());
            if (task->value().task_id == gc_trigger_build->task_id && gc_trigger_status == "completed" &&
                generation->value().source_revision == (*reopened)->state().revision.value) {
                gc_trigger_generation_published = true;
                break;
            }
            if (gc_trigger_status == "failed" || gc_trigger_status == "cancelled" ||
                gc_trigger_status == "superseded")
                break;
            std::this_thread::sleep_for(std::chrono::milliseconds{25});
        }
        ASSERT_TRUE(gc_trigger_generation_published)
            << "Third DFG generation did not publish: status=" << gc_trigger_status << "; error=" << gc_trigger_error;

        // The worker is a separate durable task; verify it durably reaches artifact reclamation without forcing a
        // whole-program generation's many page references to be deleted inside this integration-test deadline.
        const auto gc_deadline = std::chrono::steady_clock::now() + std::chrono::seconds{20};
        bool gc_reached_dfg_cleanup{};
        std::string gc_status;
        std::string gc_result;
        std::string gc_error;
        std::uint64_t gc_progress{};
        std::uint32_t gc_attempt{};
        while (std::chrono::steady_clock::now() < gc_deadline) {
            const auto tasks = (*reopened)->runtime_task_page(0, 32U, std::nullopt, std::nullopt, std::nullopt,
                                                              "reclaim_program_analysis");
            ASSERT_TRUE(tasks) << (tasks ? "" : tasks.error().message);
            const auto gc_task = std::ranges::find_if(*tasks, [](const auto& task) {
                return task.deduplication_key == "program_analysis_gc";
            });
            if (gc_task != tasks->end()) {
                gc_status = gc_task->status;
                gc_result = gc_task->result_key;
                gc_error = gc_task->last_error;
                gc_progress = gc_task->progress_completed;
                gc_attempt = gc_task->attempt_count;
                if (gc_status == "failed" || gc_status == "cancelled")
                    break;
            }
            const auto gc_progress_state = (*page_reference_connection)->query_text_rows(
                "SELECT COUNT(*) FROM program_analysis_bundle_retirement_v1 WHERE state IN "
                "('dfg_cleanup','dfg_artifacts_reclaimed','dfg_retained_shared','dfg_retained_psm_metadata');");
            ASSERT_TRUE(gc_progress_state) << (gc_progress_state ? "" : gc_progress_state.error().message);
            gc_reached_dfg_cleanup = !gc_progress_state->empty() && !gc_progress_state->front().empty() &&
                                     gc_progress_state->front().front() != "0";
            if (gc_reached_dfg_cleanup)
                break;
            std::this_thread::sleep_for(std::chrono::milliseconds{25});
        }
        const auto gc_retirement_state = (*page_reference_connection)->query_text_rows(
            "SELECT state,COUNT(*) FROM program_analysis_bundle_retirement_v1 GROUP BY state ORDER BY state;");
        ASSERT_TRUE(gc_retirement_state) << (gc_retirement_state ? "" : gc_retirement_state.error().message);
        std::string gc_states;
        for (const auto& row : *gc_retirement_state)
            gc_states += (gc_states.empty() ? "" : ",") + row[0] + ":" + row[1];
        ASSERT_TRUE(gc_reached_dfg_cleanup)
            << "Program-analysis GC task did not persist DFG cleanup progress: status=" << gc_status
            << "; result=" << gc_result << "; error=" << gc_error << "; progress=" << gc_progress
            << "; attempts=" << gc_attempt << "; retirement states=" << gc_states;
        EXPECT_TRUE(gc_status == "pending" || gc_status == "retry_wait" || gc_status == "running" ||
                    gc_status == "completed")
            << "The persistent collector must remain resumable while large generations are cleaned: " << gc_status;
        EXPECT_GT(gc_attempt, 0U);
        const auto gc_journal = (*page_reference_connection)->query_text_rows(
            "SELECT COUNT(*) FROM program_analysis_bundle_retirement_v1 WHERE state='catalog_detached';");
        ASSERT_TRUE(gc_journal) << (gc_journal ? "" : gc_journal.error().message);
        ASSERT_EQ(gc_journal->size(), 1U);
        ASSERT_EQ(gc_journal->front().size(), 1U);
        EXPECT_EQ(gc_journal->front().front(), "0")
            << "The durable task must advance every DFG-only retirement past the detached journal phase";
        const auto gc_dfg_cleanup = (*page_reference_connection)->query_text_rows(
            "SELECT COUNT(*) FROM program_analysis_bundle_retirement_v1 WHERE state='dfg_cleanup';");
        ASSERT_TRUE(gc_dfg_cleanup) << (gc_dfg_cleanup ? "" : gc_dfg_cleanup.error().message);
        ASSERT_EQ(gc_dfg_cleanup->size(), 1U);
        ASSERT_EQ(gc_dfg_cleanup->front().size(), 1U);
        EXPECT_GT(std::stoull(gc_dfg_cleanup->front().front()), 0U)
            << "The task must leave a durable continuation for the remaining graph pages";
    }

    (*reopened)->close();
    reopened_runtime->shutdown();
    std::error_code filesystem_error;
    std::filesystem::remove_all(config.directory, filesystem_error);
    EXPECT_FALSE(filesystem_error) << filesystem_error.message();
}

TEST(ProjectRuntimeTest, SourceChangeWhilePsmWaitsPublishesOneCoherentLatestBundle) {
    // This scenario releases the artificial process-slot hold and waits for a full PSM rebuild. Keep ordinary
    // project tests bounded on hosts where this fixture cannot retain the runtime reserve plus a 1 GiB growth margin.
    const auto initial_memory = recode::runtime::program_analysis::sample_current_process_memory();
    if (initial_memory && initial_memory->available_physical_bytes != 0U &&
        initial_memory->available_physical_bytes <= psm_build_test_minimum_available_physical_bytes) {
        GTEST_SKIP() << "Latest-bundle PSM integration requires more than "
                     << psm_build_test_minimum_available_physical_bytes << " bytes of available host memory; observed "
                     << initial_memory->available_physical_bytes;
    }

    const auto fixture = std::filesystem::path(RECODE_PROJECT_FIXTURE_DIR) / "services" / "analyzers" / "tests" /
                         "data" / "test_analyzers_integration_core.exe";
    const auto specification =
        std::filesystem::path(RECODE_PROJECT_FIXTURE_DIR) / "services" / "sleigh" / "specifications" / "x86-64.sla";
    ProjectConfig config;
    config.id = core::ProjectId{"psm-source-change-during-admission-project"};
    config.directory = test_directory();
    config.automatic_analysis_enabled = false;
    config.primary_artifact = core::BinaryArtifact{
        core::ArtifactId{"primary"}, "test.exe", "PE", fixture.string(), 0, "fixture", "x86-64", true};
    set_primary_test_artifact_identity(config);
    config.sleigh_specification = specification;

    auto runtime = std::make_shared<RuntimeCore>(RuntimeConfig{recode::runtime::workers::WorkerPoolConfig{2U, 64U}});
    auto opened = recode::runtime::api::ProjectFacade::open(runtime, config);
    ASSERT_TRUE(opened) << (opened ? "" : opened.error().message);
    auto facade = *opened;
    const auto loaded = facade->load();
    ASSERT_TRUE(loaded) << (loaded ? "" : loaded.error().message);

    // Hold the process slot so the durable task reaches a deterministic boundary after DFG publication but before
    // PSM input capture. A project revision change at this boundary must fence the stale attempt.
    auto held_admission = recode::runtime::program_analysis::ProcessPsmBuildAdmission::try_acquire();
    ASSERT_TRUE(held_admission.has_value());
    const auto initial_revision = facade->state().revision.value;
    const auto accepted = facade->start_program_semantic_model_build();
    ASSERT_TRUE(accepted) << (accepted ? "" : accepted.error().message);

    const auto admission_deadline = std::chrono::steady_clock::now() + std::chrono::minutes{3};
    bool psm_deferred{};
    std::string deferred_error;
    while (std::chrono::steady_clock::now() < admission_deadline) {
        const auto task = facade->runtime_program_semantics_task(true);
        ASSERT_TRUE(task) << (task ? "" : task.error().message);
        ASSERT_TRUE(task->has_value());
        deferred_error = task->value().last_error;
        if (task->value().task_id == accepted->task_id && task->value().status == "retry_wait" &&
            task->value().payload_json.find("build_psm") != std::string::npos) {
            psm_deferred = true;
            break;
        }
        if (task->value().status == "failed" || task->value().status == "cancelled" ||
            task->value().status == "superseded")
            break;
        std::this_thread::sleep_for(std::chrono::milliseconds{25});
    }
    ASSERT_TRUE(psm_deferred) << "The combined task did not reach the admission boundary: " << deferred_error;

    const auto old_dfg = facade->active_global_dfg_generation();
    ASSERT_TRUE(old_dfg) << (old_dfg ? "" : old_dfg.error().message);
    ASSERT_TRUE(old_dfg->has_value());
    EXPECT_EQ(old_dfg->value().source_revision, initial_revision);

    core::DataTypeDescriptor changed_type;
    changed_type.id = "psm-source-refresh-trigger-type";
    changed_type.name = "PsmSourceRefreshTriggerType";
    changed_type.kind = core::DataTypeKind::unsigned_integer;
    changed_type.size = 4U;
    changed_type.alignment = 4U;
    const auto changed_revision = facade->upsert_data_type(std::move(changed_type));
    ASSERT_TRUE(changed_revision) << (changed_revision ? "" : changed_revision.error().message);
    ASSERT_GT(changed_revision->value, initial_revision);

    // Releasing the slot lets the stale attempt observe the new project revision. The event coalescer must enqueue
    // the requested DFG+PSM product set for that revision, while the prior DFG-only bundle remains last-good.
    held_admission.reset();
    const auto publication_deadline = std::chrono::steady_clock::now() + std::chrono::minutes{5};
    bool latest_bundle_published{};
    std::string observed_status;
    std::string observed_error;
    std::string observed_revision;
    while (std::chrono::steady_clock::now() < publication_deadline) {
        const auto task = facade->runtime_program_semantics_task(true);
        ASSERT_TRUE(task) << (task ? "" : task.error().message);
        ASSERT_TRUE(task->has_value());
        observed_status = task->value().status;
        observed_error = task->value().last_error;
        observed_revision = std::to_string(task->value().requested_revision);

        if (task->value().requested_revision == changed_revision->value && observed_status == "completed" &&
            task->value().result_key == "psm_generation_published") {
            const auto dfg = facade->active_global_dfg_generation();
            ASSERT_TRUE(dfg) << (dfg ? "" : dfg.error().message);
            ASSERT_TRUE(dfg->has_value());
            const auto psm = facade->active_program_semantic_model_generation();
            ASSERT_TRUE(psm) << (psm ? "" : psm.error().message);
            ASSERT_TRUE(psm->has_value());
            const auto bundle = facade->active_program_analysis_bundle();
            ASSERT_TRUE(bundle) << (bundle ? "" : bundle.error().message);
            ASSERT_TRUE(bundle->has_value());

            EXPECT_EQ(dfg->value().source_revision, changed_revision->value);
            EXPECT_EQ(psm->value().generation.source_revision, changed_revision->value);
            EXPECT_TRUE(psm->value().fresh);
            EXPECT_EQ(psm->value().generation.dfg_generation_id, dfg->value().generation_id);
            EXPECT_EQ(bundle->value().source_revision, changed_revision->value);
            EXPECT_EQ(bundle->value().dfg_generation_id, dfg->value().generation_id);
            ASSERT_TRUE(bundle->value().psm_generation_id.has_value());
            EXPECT_EQ(*bundle->value().psm_generation_id, psm->value().generation.generation_id);
            EXPECT_NE(dfg->value().generation_id, old_dfg->value().generation_id);
            latest_bundle_published = true;
            break;
        }

        // A stale attempt may terminate while the coalescer admits the successor. Only fail immediately if the
        // latest requested revision itself has reached a terminal error state.
        if (task->value().requested_revision == changed_revision->value &&
            (observed_status == "failed" || observed_status == "cancelled" || observed_status == "superseded"))
            break;
        std::this_thread::sleep_for(std::chrono::milliseconds{25});
    }
    ASSERT_TRUE(latest_bundle_published)
        << "No coherent latest-revision DFG/PSM bundle was published: status=" << observed_status
        << "; requested_revision=" << observed_revision << "; error=" << observed_error;

    facade->close();
    runtime->shutdown();
    std::error_code filesystem_error;
    std::filesystem::remove_all(config.directory, filesystem_error);
    EXPECT_FALSE(filesystem_error) << filesystem_error.message();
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

    auto workers =
        std::make_shared<recode::runtime::workers::WorkerPool>(recode::runtime::workers::WorkerPoolConfig{2U, 64U});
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
    ASSERT_GT(local_function_count, 1U);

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

/// Verifies backfill waits for composition and explicit bulk work uses the persistent queue coordinator.
TEST(ProjectRuntimeTest, DeferredBackfillRequiresExplicitBulkDecompilationStart) {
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
    ASSERT_GT(local_function_count, 0U);
    std::atomic_uint32_t project_header_callback_count{};
    std::atomic_bool project_headers_published{};
    std::atomic_bool source_file_published_before_headers{};
    std::atomic_bool source_file_published_before_initial_backfill{};
    std::atomic_bool source_file_published_before_function_tasks_settled{};
    std::atomic_uint32_t source_file_publication_count{};
    auto* const session_observer = session.get();
    session->set_generated_project_headers_publisher([&] {
        project_header_callback_count.fetch_add(1U, std::memory_order_relaxed);
        project_headers_published.store(true, std::memory_order_release);
        return core::Result<void>{};
    });
    session->set_generated_source_file_task_publisher(
        [&](const auto&, std::uint64_t, std::string_view, std::uint64_t, std::stop_token) {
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
        source_file_publication_count.fetch_add(1U, std::memory_order_release);
        return core::Result<void>{};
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
    const auto before_explicit_start = session->runtime_task_counts();
    ASSERT_TRUE(before_explicit_start) << (before_explicit_start ? "" : before_explicit_start.error().message);
    EXPECT_EQ(task_total(*before_explicit_start), 0U)
        << "Project activation must not enqueue automatic function decompilation";

    const auto started = session->start_decompile_all_functions();
    ASSERT_TRUE(started) << (started ? "" : started.error().message);
    EXPECT_TRUE(started->new_run);
    const auto parent = session->runtime_decompile_all_task();
    ASSERT_TRUE(parent) << (parent ? "" : parent.error().message);
    ASSERT_TRUE(parent->has_value());
    EXPECT_EQ(parent->value().task_id, started->task_id);
    EXPECT_EQ(parent->value().task_kind, "source_refresh");
    EXPECT_TRUE(parent->value().persistent);
    EXPECT_EQ(project_header_callback_count.load(std::memory_order_acquire), 1U);
    EXPECT_FALSE(source_file_published_before_headers.load(std::memory_order_acquire));
    const auto publication_deadline = std::chrono::steady_clock::now() + std::chrono::seconds{120};
    while (source_file_publication_count.load(std::memory_order_acquire) == 0U &&
           std::chrono::steady_clock::now() < publication_deadline)
        std::this_thread::sleep_for(std::chrono::milliseconds{20});
    EXPECT_GT(source_file_publication_count.load(std::memory_order_acquire), 0U)
        << "The coordinator must regenerate source files after the artifact phase";
    EXPECT_FALSE(source_file_published_before_function_tasks_settled.load(std::memory_order_acquire))
        << "No physical source file may be regenerated while function tasks remain active";
    EXPECT_FALSE(source_file_published_before_initial_backfill.load(std::memory_order_acquire));

    const auto completion_deadline = std::chrono::steady_clock::now() + std::chrono::seconds{60};
    bool coordinator_completed{};
    while (!coordinator_completed && std::chrono::steady_clock::now() < completion_deadline) {
        const auto current_parent = session->runtime_decompile_all_task();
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
    EXPECT_TRUE(coordinator_completed)
        << "The coordinator must complete only after all deduplicated source-file tasks settle";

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
        [&](const core::SourceFileIdentity& identity, std::uint64_t, std::string_view, std::uint64_t,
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

    bus->unsubscribe(observer);
    session->close();
    session.reset();
    workers->shutdown();
    std::filesystem::remove_all(config.directory, filesystem_error);
    EXPECT_FALSE(filesystem_error) << filesystem_error.message();
}

} // namespace
} // namespace recode::runtime::project::tests
