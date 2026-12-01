// Module purpose: Covers project readiness, lifecycle, event history, and closed-project snapshots.
// Most cases exercise the shared real-PE fixture; lifecycle coverage owns a local service so its initial-state checks
// stay independent of registration order and analysis performed by other modules.
module;

#include <gtest/gtest.h>
#ifdef _WIN32
#include <windows.h>
#endif

export module recode.runtime.rpc.backend_service.project_integration_tests;

import recode.runtime.rpc.backend_service.integration_tests;
import recode.runtime.rpc.backend_service;
import recode.runtime.rpc.debugger_sessions;
import recode.runtime.rpc.json;
import recode.runtime.rpc.server;
import recode.runtime.rpc.transport;
import recode.runtime.rpc.high_pcode_simplifier;
import recode.runtime.rpc.service.backend_source_rpc;
import recode.runtime.rpc.service.runtime_patch;
import recode.runtime.rpc.service.source.function_artifact_builder;
import recode.runtime.rpc.service.source.generated_source_repository;
import recode.runtime.rpc.service.source.type_rendering;
import recode.runtime.rpc.service.source.tree;
import recode.services.source_materialization.source_text_rewriter;
import recode.runtime.storage.cache_budget;
import recode.runtime.storage.sqlite_connection;
import recode.runtime.rpc.tests.pdb_symbol_resolver;
import recode.core;
import recode.core.debugger;
import recode.core.pcode_opcode;
import recode.observability.telemetry;
import recode.patch;
import recode.patch.snapshot_test_runtime;
import recode.test_report_snapshots;
import std;

namespace recode::runtime::rpc::tests {
namespace telemetry = recode::observability::telemetry;
namespace source = recode::runtime::rpc::service::source;
namespace storage = recode::runtime::storage;

TEST(RuntimeRpcSourceCallResolution, ExtractsOnlyExactExternalCallTargets) {
    const core::Address callsite{core::AddressSpaceId{"ram"}, 0x14000147BU};
    const core::Address imported_target{core::AddressSpaceId{"ghidra-external"}, 0x5000000000000002ULL};
    const core::Address imported_reference_key{core::AddressSpaceId{"ghidra-key"}, imported_target.offset};
    const core::Address in_image_target{core::AddressSpaceId{"ram"}, 0x1400014B0U};

    core::Reference imported_call;
    imported_call.source = callsite;
    imported_call.target = imported_reference_key;
    imported_call.kind = core::ReferenceKind::computed_call;
    imported_call.location_kind = core::ReferenceLocationKind::external;
    imported_call.external = true;

    auto duplicate_imported_call = imported_call;
    duplicate_imported_call.id = core::EntityId{"reference.duplicate"};

    core::Reference in_image_call;
    in_image_call.source = callsite;
    in_image_call.target = in_image_target;
    in_image_call.kind = core::ReferenceKind::unconditional_call;

    core::Reference external_data;
    external_data.source = callsite;
    external_data.target = core::Address{core::AddressSpaceId{"ghidra-external"}, 0x5000000000000042ULL};
    external_data.kind = core::ReferenceKind::data;
    external_data.location_kind = core::ReferenceLocationKind::external;
    external_data.external = true;

    auto migrated_import_link = imported_call;
    migrated_import_link.target = core::Address{core::AddressSpaceId{"ghidra-key"}, 0x5000000000000043ULL};
    migrated_import_link.kind = core::ReferenceKind::data;

    core::ReferencePage page;
    page.references = {imported_call, duplicate_imported_call, in_image_call, external_data, migrated_import_link};
    const std::array pages{page};

    EXPECT_EQ(recode::runtime::rpc::service::detail::external_call_targets_from_callsite_pages(pages),
              (std::vector<core::Address>{imported_target}));
    EXPECT_EQ(recode::runtime::rpc::service::detail::external_call_targets_from_callsite_pages(pages, true),
              (std::vector<core::Address>{imported_target,
                                          {core::AddressSpaceId{"ghidra-external"}, 0x5000000000000043ULL}}));
}
namespace {
TEST(RuntimeRpcSourceGlobals, FollowsHighSymbolIdentityFromRegistersToRam) {
    core::DecompilationVarnodeProvenance global;
    global.space = "ram";
    global.offset = 0x401000;
    global.high_variable_name = "counter";
    global.stable_symbol_identity = "mapped-ram-counter";
    auto copy = global;
    copy.space = "register";
    copy.offset = 0;
    auto local = copy;
    local.stable_symbol_identity = "local-counter";
    const std::array values{global, copy, local};
    const source::function_artifact_builder_detail::GlobalVarnodeOrigins origins{values};
    EXPECT_EQ(origins.ram_origin(copy), &values.front());
    EXPECT_EQ(origins.ram_origin(local), nullptr);

    auto conflicting_global = global;
    conflicting_global.offset += 8;
    const std::array conflicting_values{global, conflicting_global, copy};
    const source::function_artifact_builder_detail::GlobalVarnodeOrigins conflicting_origins{conflicting_values};
    EXPECT_EQ(conflicting_origins.ram_origin(copy), nullptr);
}

TEST(RuntimeRpcSourceCallResolution, FindsMigratedPointerCellsOnlyFromIndirectCallReads) {
    const core::Address callsite{core::AddressSpaceId{"ram"}, 0x401000};
    const core::Address direct_callsite{callsite.space, 0x401010};
    const core::Address slot{callsite.space, 0x402000};
    core::Reference read;
    read.source = callsite;
    read.target = slot;
    read.kind = core::ReferenceKind::read;
    auto legacy_read = read;
    legacy_read.kind = core::ReferenceKind::data;
    legacy_read.access = core::ReferenceAccess::read;
    auto direct_read = read;
    direct_read.source = direct_callsite;
    direct_read.target = core::Address{slot.space, slot.offset + 8};
    auto write = read;
    write.target = core::Address{slot.space, slot.offset + 16};
    write.kind = core::ReferenceKind::write;
    auto other_space = read;
    other_space.target = core::Address{core::AddressSpaceId{"ghidra-key"}, slot.offset};
    core::ReferencePage page;
    page.references = {read, legacy_read, direct_read, write, other_space};
    const std::array pages{page};
    EXPECT_EQ(recode::runtime::rpc::service::detail::indirect_call_pointer_cells(pages, {callsite}),
              (std::vector<core::Address>{slot}));
}

/// Opens a temporary project with the integration PE but without fixture opt-in to prove filenames never enable test data.
/// The generic source-file list protects ordinary onboarding from test headers and function members.
TEST_F(BackendServiceIntegrationTest, OrdinaryProjectInitializationDoesNotSeedFixtureTypesOrFunctions) {
    const auto project_root =
        std::filesystem::temp_directory_path() /
        ("recode-runtime-rpc-ordinary-project-" +
         std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    ScopedRpcProjectDirectory project_directory{project_root};
    BackendService ordinary_service{DebuggerSessionHosting::managed_workers, runtime_rpc_test_sqlite_configuration()};
    const auto created = ordinary_service.handle(
        "project/create", object({{"project", object({{"id", "rpc-ordinary-project"},
                                                      {"name", "Ordinary user project"},
                                                      {"rootPath", project_root.string()},
                                                      {"binaryPath", fixture_path_.string()},
                                                      {"architecture", "x86-64"},
                                                      {"compiler", "windows-msvc"},
                                                      {"analysisComplete", false}})}}));
    ASSERT_EQ(created.at("state").string(), "open");

    const auto builtins_file = ordinary_service.handle(
        "source/file/get", object({{"relativePath", "types/builtins.h"}}));
    EXPECT_EQ(builtins_file.at("fileId").string(), "generated-source:types/builtins.h");
    EXPECT_EQ(builtins_file.at("kind").string(), "header");

    const auto generated = ordinary_service.handle("source/tree", object({}));
    for (const auto& file : generated.at("files").array()) {
        const auto& relative_path = file.at("relativePath").string();
        EXPECT_NE(relative_path, "types/player.h") << generated.stringify();
        EXPECT_NE(relative_path, "types/test_analyzers_integration.h") << generated.stringify();
        EXPECT_FALSE(source_file_has_member(file, "function", "definition")) << generated.stringify();
    }
}

/// Reopens a project and verifies the same generic built-ins file record remains queryable.
TEST_F(BackendServiceIntegrationTest, BuiltinSourceFileUsesGenericRecordAfterReopen) {
    const auto project_root = std::filesystem::temp_directory_path() /
                              ("recode-runtime-rpc-builtin-path-" +
                               std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    ScopedRpcProjectDirectory project_directory{project_root};
    const auto project = object({{"id", "rpc-builtin-path-project"},
                                 {"name", "Built-in path migration"},
                                 {"rootPath", project_root.string()},
                                 {"binaryPath", fixture_path_.string()},
                                 {"architecture", "x86-64"},
                                 {"compiler", "windows-msvc"},
                                 {"analysisComplete", false}});

    BackendService initial_service{DebuggerSessionHosting::managed_workers, runtime_rpc_test_sqlite_configuration()};
    ASSERT_EQ(initial_service.handle("project/create", object({{"project", project}})).at("state").string(), "open");
    const auto initial_file = initial_service.handle(
        "source/file/get", object({{"relativePath", "types/builtins.h"}}));
    EXPECT_EQ(initial_file.at("kind").string(), "header");
    ASSERT_EQ(initial_service.handle("project/close", object({})).at("state").string(), "closed");

    BackendService reopened_service{DebuggerSessionHosting::managed_workers, runtime_rpc_test_sqlite_configuration()};
    ASSERT_EQ(reopened_service.handle("project/create", object({{"project", project}})).at("state").string(), "open");
    const auto reopened_file = reopened_service.handle(
        "source/file/get", object({{"fileId", initial_file.at("fileId")}}));
    EXPECT_EQ(reopened_file.at("relativePath").string(), "types/builtins.h");
    EXPECT_EQ(reopened_file.at("kind").string(), "header");
}

/// Reopens an analyzed project and verifies its durable ready state does not trigger a project-wide history replay.
/// PE load notifications may still schedule bounded automatic deltas; explicit analysis/start owns full profiles.
TEST_F(BackendServiceIntegrationTest, ReopeningReadyProjectDoesNotReplayFullAnalysisHistory) {
    const auto project_root =
        std::filesystem::temp_directory_path() /
        ("recode-runtime-rpc-ready-reopen-" +
         std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    ScopedRpcProjectDirectory project_directory{project_root};
    const JsonValue initial_descriptor = object({{"id", "rpc-ready-reopen-project"},
                                                 {"name", "Ready project reopen integration"},
                                                 {"rootPath", project_root.string()},
                                                 {"binaryPath", fixture_path_for_general_tests_.string()},
                                                 {"architecture", "x86-64"},
                                                 {"compiler", "windows-msvc"},
                                                 {"analysisComplete", false}});
    BackendService initial_service{DebuggerSessionHosting::managed_workers,
                                   runtime_rpc_test_sqlite_configuration()};
    const auto created = initial_service.handle("project/create", object({{"project", initial_descriptor}}));
    ASSERT_EQ(created.at("state").string(), "open");
    const auto analyzed = initial_service.handle(
        "analysis/start", object({{"analyzerIds", JsonValue{strings({"ascii-strings"})}}}));
    ASSERT_EQ(analyzed.at("status").string(), "completed") << analyzed.stringify();
    ASSERT_EQ(initial_service.handle("project/status", object({})).at("project").at("analysisComplete").boolean(),
              true);
    ASSERT_EQ(initial_service.handle("project/close", object({})).at("state").string(), "closed");

    std::ifstream descriptor_input(project_root / ".recode" / "project.json", std::ios::binary);
    ASSERT_TRUE(descriptor_input.good());
    const std::string descriptor_text{std::istreambuf_iterator<char>{descriptor_input},
                                      std::istreambuf_iterator<char>{}};
    JsonValue persisted_descriptor;
    ASSERT_NO_THROW(persisted_descriptor = JsonValue::parse(descriptor_text));
    ASSERT_TRUE(persisted_descriptor.at("analysisComplete").boolean());

    BackendService reopened_service{DebuggerSessionHosting::managed_workers,
                                    runtime_rpc_test_sqlite_configuration()};
    telemetry::SpanCaptureScope full_history_reads{"event_store.read"};
    const auto reopened = reopened_service.handle("project/create", object({{"project", persisted_descriptor}}));
    ASSERT_EQ(reopened.at("state").string(), "open") << reopened.stringify();
    EXPECT_TRUE(reopened_service.handle("project/status", object({})).at("project").at("analysisComplete").boolean());
    EXPECT_TRUE(full_history_reads.spans().empty())
        << "Reopening an analyzed project must use the recovered SQLite projection and bounded load deltas";
    EXPECT_EQ(reopened_service.handle("project/close", object({})).at("state").string(), "closed");
}

/// Supplies an unknown fixture profile to a temporary project and verifies validation rejects it before opening state.
/// The invalid-parameter assertion prevents typoed profile values from silently selecting fixture behavior.
TEST_F(BackendServiceIntegrationTest, ProjectCreateRejectsUnknownFixtureProfile) {
    const auto project_root =
        std::filesystem::temp_directory_path() /
        ("recode-runtime-rpc-invalid-fixture-profile-" +
         std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    ScopedRpcProjectDirectory project_directory{project_root};
    BackendService invalid_service{DebuggerSessionHosting::managed_workers, runtime_rpc_test_sqlite_configuration()};
    expect_rpc_error(
        [&] {
            return invalid_service.handle(
                "project/create", object({{"project", object({{"id", "rpc-invalid-fixture-profile"},
                                                              {"name", "Invalid fixture profile"},
                                                              {"rootPath", project_root.string()},
                                                              {"binaryPath", fixture_path_.string()},
                                                              {"architecture", "x86-64"},
                                                              {"compiler", "windows-msvc"},
                                                              {"fixtureProfile", "unknown-fixture"}})}}));
        },
        -32602, "fixtureProfile");
}

/// Reopens a completed ordinary project with the analyzer fixture after native load has scheduled automatic analysis.
/// Built-in checks must use one pinned snapshot so an analysis commit cannot turn an existing primitive into a false miss.
TEST_F(BackendServiceIntegrationTest, EnablingAnalyzerFixtureOnReadyProjectKeepsBuiltinSeedIdempotent) {
    const auto project_root =
        std::filesystem::temp_directory_path() /
        ("recode-runtime-rpc-ready-fixture-reopen-" +
         std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    ScopedRpcProjectDirectory project_directory{project_root};
    BackendService service{DebuggerSessionHosting::managed_workers, runtime_rpc_test_sqlite_configuration()};
    auto descriptor = object({{"id", "rpc-ready-fixture-reopen"},
                              {"name", "Ready project fixture opt-in"},
                              {"rootPath", project_root.string()},
                              {"binaryPath", fixture_path_for_general_tests_.string()},
                              {"architecture", "x86-64"},
                              {"compiler", "windows-msvc"},
                              {"analysisComplete", true}});

    ASSERT_EQ(service.handle("project/create", object({{"project", descriptor}})).at("state").string(), "open");
    descriptor.object().emplace("fixtureProfile", "test-analyzers-integration");
    const auto reopened = service.handle("project/create", object({{"project", descriptor}}));
    ASSERT_EQ(reopened.at("state").string(), "open") << reopened.stringify();

    const auto integration_file = service.handle(
        "source/file/get", object({{"relativePath", "types/test_analyzers_integration.h"}}));
    const auto builtins_file = service.handle("source/file/get", object({{"relativePath", "types/builtins.h"}}));
    EXPECT_EQ(integration_file.at("kind").string(), "header");
    EXPECT_EQ(builtins_file.at("kind").string(), "header");
}

/// Uses the real archive to catch losses between imported function metadata and native call/flow recovery.
TEST_F(BackendServiceIntegrationTest, MigratedControlTransfersPreserveCallbacksAndSharedReturns) {
    const auto project_root = std::filesystem::temp_directory_path() /
                              ("recode-runtime-rpc-migrated-control-transfers-" +
                               std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    ScopedRpcProjectDirectory project_directory{project_root};
    BackendService migration_service;
    const auto imported = migration_service.handle(
        "project/migrate", object({{"formatId", "ghidra.gzf"},
                                   {"sourcePath", RECODE_RUNTIME_RPC_GZF_FIXTURE_PATH},
                                   {"destinationPath", project_root.string()},
                                   {"projectName", "Migrated control transfers"}}));
    ASSERT_EQ(imported.at("manifest").at("formatId").string(), "ghidra.gzf");
    const auto workspace = migration_service.handle("workspace/load", object({}));
    const auto& functions = workspace.at("functions").array();

    // Match by address because the archive contains overloaded names and generated namespaces.
    const auto function_at = [&](std::string_view entry) {
        return std::ranges::find_if(functions, [&](const auto& function) {
            return function.at("entry").string() == entry;
        });
    };

    // A real callback must be present in High P-code with the forwarded arguments. A direct call to the
    // dispatcher or a value read from an unassigned extraout temporary does not preserve the callback.
    struct CallbackCase {
        /// Entry in the fixture's Ghidra oracle reports.
        std::string_view entry;
        /// Exact saved dispatcher sites in the fixture. An empty second site marks a single call.
        std::array<std::string_view, 2U> sites;
        /// Minimum number of inputs, including the computed target, on the recovered callback.
        std::size_t inputs;
    };
    constexpr std::array callbacks{
        CallbackCase{"0x1400028C4", {"0x140002915", {}}, 6U},
        CallbackCase{"0x140003218", {"0x140003260", {}}, 2U},
        CallbackCase{"0x140003300", {"0x140003510", "0x14000351C"}, 2U},
        CallbackCase{"0x140003C30", {"0x140003C7C", {}}, 3U},
        CallbackCase{"0x140003CB0", {"0x140003D54", {}}, 10U},
        CallbackCase{"0x140003DA4", {"0x140003DEC", {}}, 3U},
        CallbackCase{"0x1400052B0", {"0x1400052CC", {}}, 2U},
    };
    for (const auto& [entry, sites, inputs] : callbacks) {
        SCOPED_TRACE(entry);
        const auto function = function_at(entry);
        ASSERT_NE(function, functions.end());
        const auto id = function->at("id").string();
        const auto result = decompiler_get_when_ready(migration_service, id);
        const auto& source_text = result.at("source").string();
        EXPECT_EQ(source_text.find("dispatch_icall("), std::string::npos) << source_text;
        EXPECT_EQ(source_text.find("dispatch_icall_("), std::string::npos) << source_text;
        EXPECT_EQ(source_text.find("extraout_RAX"), std::string::npos) << source_text;
        const auto pcode = migration_service.handle("highPcode/get", object({{"functionId", id}}));
        for (const auto site : sites) {
            if (site.empty())
                continue;
            EXPECT_TRUE(std::ranges::any_of(pcode.at("operations").array(), [&](const auto& operation) {
                const auto& opcode = operation.at("opcode").string();
                return operation.at("address").string() == site && (opcode == "CALLIND" || opcode == "callind") &&
                       operation.at("inputs").array().size() >= inputs;
            })) << site << "\n" << source_text;
        }
    }

    // The resolver and TLS fallback occupy separate tail arms. Require a dynamic call at the actual
    // non-null arm so the presence of the unrelated TLS call cannot hide a dropped callback.
    {
        SCOPED_TRACE("0x140008A1C");
        const auto function = function_at("0x140008A1C");
        ASSERT_NE(function, functions.end());
        const auto id = function->at("id").string();
        const auto result = decompiler_get_when_ready(migration_service, id);
        const auto& source_text = result.at("source").string();
        EXPECT_EQ(source_text.find("halt_missing"), std::string::npos) << source_text;
        EXPECT_NE(source_text.find("TlsGetValue"), std::string::npos) << source_text;
        EXPECT_NE(source_text.find("try_get_function"), std::string::npos) << source_text;
        EXPECT_EQ(source_text.find("dispatch_icall_nop("), std::string::npos) << source_text;
        const auto pcode = migration_service.handle("highPcode/get", object({{"functionId", id}}));
        EXPECT_TRUE(std::ranges::any_of(pcode.at("operations").array(), [](const auto& operation) {
            const auto& opcode = operation.at("opcode").string();
            const auto* static_target = operation.find("callTargetAddress");
            return operation.at("address").string() == "0x140008A4F" &&
                   (opcode == "CALLIND" || opcode == "callind") &&
                   (static_target == nullptr || static_target->is_null()) &&
                   !operation.at("inputs").array().empty();
        })) << source_text;
    }

    /// Identifies the valid implementations for a missing direct tail edge in the real fixture.
    struct DirectTailCase {
        /// Entry of the single-instruction wrapper in the imported archive.
        std::string_view entry;
        /// Exact destination of the wrapper's saved JMP.
        std::uint64_t target;
        /// Import call visible in C source when the implementation is successfully expanded.
        std::string_view expanded_call;
    };
    constexpr std::array direct_tails{
        DirectTailCase{"0x140005BC0", 0x140005B80ULL, "HeapSize"},
        DirectTailCase{"0x1400090AC", 0x1400090B4ULL, "HeapFree"},
        DirectTailCase{"0x1400090B4", 0x1400090D0ULL, "HeapFree"},
    };
    for (const auto& [entry, target, expanded_call] : direct_tails) {
        SCOPED_TRACE(entry);
        const auto function = function_at(entry);
        ASSERT_NE(function, functions.end());
        const auto id = function->at("id").string();
        const auto result = decompiler_get_when_ready(migration_service, id);
        const auto& source_text = result.at("source").string();
        EXPECT_EQ(source_text.find("halt_missing"), std::string::npos) << source_text;
        const auto pcode = migration_service.handle("highPcode/get", object({{"functionId", id}}));
        const auto target_address = std::to_string(target);
        // The wrapper's own declaration is not evidence of forwarding. Verify a real call to the
        // exact callee, and require an input besides its target so the forwarded pointer survives.
        const bool exact_tail_call = std::ranges::any_of(pcode.at("operations").array(), [&](const auto& operation) {
            const auto& opcode = operation.at("opcode").string();
            const auto* destination = operation.find("callTargetAddress");
            const auto* space = operation.find("callTargetSpace");
            return operation.at("address").string() == entry && (opcode == "CALL" || opcode == "call") &&
                   destination && destination->is_string() && destination->string() == target_address &&
                   space && space->is_string() && space->string() == "ram" &&
                   operation.at("inputs").array().size() >= 2U;
        });
        EXPECT_TRUE(exact_tail_call || source_text.find(expanded_call) != std::string::npos) << source_text;
    }

    // The PE has a complete indirect jump at each dispatcher entry, even where the archive's
    // listing saved a single-byte placeholder. The generated function must retain the transfer.
    for (const auto entry : {"0x14000B3E0", "0x14000B400", "0x14000B420"}) {
        SCOPED_TRACE(entry);
        const auto function = function_at(entry);
        ASSERT_NE(function, functions.end());
        const auto id = function->at("id").string();
        const auto admitted = migration_service.handle(
            "taskQueue/enqueueFunctions",
            object({{"functionIds", JsonValue::Array{JsonValue{id}}}, {"forceNativeDecompilation", true}}));
        ASSERT_EQ(admitted.at("acceptedCount").integer(), 1) << admitted.stringify();
        const auto result = decompiler_get_when_ready(migration_service, id);
        const auto& source_text = result.at("source").string();
        EXPECT_EQ(source_text.find("Compile-only fallback"), std::string::npos) << source_text;
        EXPECT_TRUE(source_text.find("(*") != std::string::npos ||
                    source_text.find("unverified_call_target") != std::string::npos) << source_text;
        const auto pcode = migration_service.handle("highPcode/get", object({{"functionId", id}}));
        EXPECT_TRUE(std::ranges::any_of(pcode.at("operations").array(), [&](const auto& operation) {
            const auto& opcode = operation.at("opcode").string();
            return operation.at("address").string() == entry &&
                   (opcode == "CALLIND" || opcode == "callind" || opcode == "BRANCHIND" || opcode == "branchind") &&
                   !operation.at("inputs").array().empty();
        })) << source_text;
    }
}

/// Verifies a migrated vtable pointer keeps its visual width after generic data decoration.
TEST_F(BackendServiceIntegrationTest, GzfListingPointerTypeSurvivesDataDecoration) {
    const auto project_root = std::filesystem::temp_directory_path() /
                              ("recode-runtime-rpc-gzf-listing-pointer-" +
                               std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    ScopedRpcProjectDirectory project_directory{project_root};
    BackendService migration_service;
    const auto imported = migration_service.handle(
        "project/migrate", object({{"formatId", "ghidra.gzf"},
                                   {"sourcePath", RECODE_RUNTIME_RPC_GZF_FIXTURE_PATH},
                                   {"destinationPath", project_root.string()},
                                   {"projectName", "GZF Listing pointer integration"}}));
    ASSERT_EQ(imported.at("manifest").at("formatId").string(), "ghidra.gzf");

    const auto workspace = migration_service.handle("workspace/load", object({{"functionLimit", std::int64_t{0}}}));
    const auto image = workspace.at("image").at("imageId").string();
    const auto preferred_base = std::stoull(workspace.at("image").at("preferredImageBase").string(), nullptr, 0);
    const auto pointer_address = std::format("0x{:X}", preferred_base + 0xC350U);
    const auto position = migration_service.handle(
        "listing/resolvePosition", object({{"imageId", image}, {"address", pointer_address}}));
    const auto page = migration_service.handle(
        "listing/range", object({{"imageId", image}, {"startPosition", position.at("position").integer()},
                                 {"count", std::int64_t{8}}}));
    const auto& entries = page.at("entries").array();
    const auto pointer = std::ranges::find_if(entries, [&](const auto& entry) {
        return entry.at("address").string() == pointer_address;
    });
    ASSERT_NE(pointer, entries.end()) << page.stringify();
    ASSERT_NE(pointer->find("dataReferenceTarget"), nullptr) << page.stringify();
    EXPECT_EQ(pointer->at("dataReferenceTarget").at("kind").string(), "function");
    EXPECT_EQ(pointer->at("dataReferenceTarget").at("name").string(), "engine::Ped::kind");
    EXPECT_EQ(pointer->at("value").string(), "engine::Ped::kind");
    EXPECT_EQ(pointer->at("dataTypeName").string(), "void_t *") << page.stringify();
    EXPECT_EQ(pointer->at("dataTypeKind").string(), "pointer");
    EXPECT_EQ(pointer->find("dataTypeId"), nullptr);
    EXPECT_EQ(pointer->at("byteLength").integer(), 8);
    EXPECT_EQ(pointer->at("bytes").string(), "a0 20 00 40 01 00 00 00");

    const auto player_vtable_position = migration_service.handle(
        "listing/resolvePosition", object({{"imageId", image}, {"address", "0x14000C360"}}));
    const auto player_vtable_page = migration_service.handle(
        "listing/range", object({{"imageId", image},
                                 {"startPosition", player_vtable_position.at("position").integer()},
                                 {"count", std::int64_t{1}}}));
    ASSERT_EQ(player_vtable_page.at("entries").array().size(), 1U) << player_vtable_page.stringify();
    const auto& player_vtable_pointer = player_vtable_page.at("entries").array().front();
    ASSERT_NE(player_vtable_pointer.find("dataReferenceTarget"), nullptr) << player_vtable_page.stringify();
    EXPECT_EQ(player_vtable_pointer.at("symbolName").string(), "__7Player_engine_6B");
    EXPECT_EQ(player_vtable_pointer.at("bytes").string(), "90 21 00 40 01 00 00 00");
    EXPECT_EQ(player_vtable_pointer.at("value").string(), "engine::Player::update");
    EXPECT_EQ(player_vtable_pointer.at("dataReferenceTarget").at("name").string(), "engine::Player::update");

    const auto console_pointer_position = migration_service.handle(
        "listing/resolvePosition", object({{"imageId", image}, {"address", "0x14000C260"}}));
    const auto console_pointer_page = migration_service.handle(
        "listing/range", object({{"imageId", image},
                                 {"startPosition", console_pointer_position.at("position").integer()},
                                 {"count", std::int64_t{1}}}));
    ASSERT_EQ(console_pointer_page.at("entries").array().size(), 1U) << console_pointer_page.stringify();
    const auto& console_pointer = console_pointer_page.at("entries").array().front();
    ASSERT_NE(console_pointer.find("dataReferenceTarget"), nullptr) << console_pointer_page.stringify();
    EXPECT_EQ(console_pointer.at("symbolName").string(), "__dcrt_console_output_terminator");
    EXPECT_EQ(console_pointer.at("bytes").string(), "70 B2 00 40 01 00 00 00");
    EXPECT_EQ(console_pointer.at("value").string(), "__dcrt_terminate_console_output");
    EXPECT_EQ(console_pointer.at("dataReferenceTarget").at("name").string(),
              "__dcrt_terminate_console_output");

    for (std::uint64_t offset = 1U; offset < 8U; ++offset) {
        const auto covered_address = std::format("0x{:X}", preferred_base + 0xC350U + offset);
        const auto covered = std::ranges::find_if(entries, [&](const auto& entry) {
            return entry.at("address").string() == covered_address;
        });
        ASSERT_NE(covered, entries.end()) << page.stringify();
        EXPECT_EQ(covered->at("coveredByDataType").boolean(), true) << covered_address;
    }

    // Explicit GZF runtime-function records must win over the pointer targets inferred from their RVA fields.
    const auto pdata_address = std::format("0x{:X}", preferred_base + 0x19000U);
    const auto pdata_position = migration_service.handle(
        "listing/resolvePosition", object({{"imageId", image}, {"address", pdata_address}}));
    const auto pdata_page = migration_service.handle(
        "listing/range", object({{"imageId", image}, {"startPosition", pdata_position.at("position").integer()},
                                 {"count", std::int64_t{26}}}));
    const auto& pdata_entries = pdata_page.at("entries").array();
    const auto first_runtime_function = std::ranges::find_if(pdata_entries, [&](const auto& entry) {
        return entry.at("address").string() == pdata_address;
    });
    ASSERT_NE(first_runtime_function, pdata_entries.end()) << pdata_page.stringify();
    EXPECT_EQ(first_runtime_function->at("kind").string(), "data") << pdata_page.stringify();
    EXPECT_EQ(first_runtime_function->at("dataTypeKind").string(), "struct") << pdata_page.stringify();
    EXPECT_EQ(first_runtime_function->at("dataTypeName").string(), "::PE::IMAGE::RUNTIME_FUNCTION_ENTRY")
        << pdata_page.stringify();
    EXPECT_EQ(first_runtime_function->at("value").string(), "_IMAGE_RUNTIME_FUNCTION_ENTRY")
        << pdata_page.stringify();
    EXPECT_EQ(first_runtime_function->find("coveredByDataType"), nullptr) << pdata_page.stringify();
    EXPECT_EQ(first_runtime_function->find("dataReferenceTarget"), nullptr) << pdata_page.stringify();
    ASSERT_EQ(first_runtime_function->at("children").array().size(), 3U) << pdata_page.stringify();
    const auto& first_runtime_fields = first_runtime_function->at("children").array();
    const auto first_begin_address = std::ranges::find_if(first_runtime_fields, [](const auto& field) {
        return field.at("name").string() == "BeginAddress";
    });
    ASSERT_NE(first_begin_address, first_runtime_fields.end()) << pdata_page.stringify();
    ASSERT_NE(first_begin_address->find("dataReferenceTarget"), nullptr) << pdata_page.stringify();
    EXPECT_EQ(first_begin_address->at("dataReferenceTarget").at("kind").string(), "function")
        << pdata_page.stringify();
    EXPECT_EQ(first_begin_address->at("dataReferenceTarget").at("name").string(), "recursive_score")
        << pdata_page.stringify();

    const auto second_runtime_function_address = std::format("0x{:X}", preferred_base + 0x1900CU);
    const auto second_runtime_function = std::ranges::find_if(pdata_entries, [&](const auto& entry) {
        return entry.at("address").string() == second_runtime_function_address;
    });
    ASSERT_NE(second_runtime_function, pdata_entries.end()) << pdata_page.stringify();
    EXPECT_EQ(second_runtime_function->at("kind").string(), "data") << pdata_page.stringify();
    EXPECT_EQ(second_runtime_function->at("dataTypeName").string(), "::PE::IMAGE::RUNTIME_FUNCTION_ENTRY")
        << pdata_page.stringify();
    EXPECT_EQ(second_runtime_function->find("coveredByDataType"), nullptr) << pdata_page.stringify();
    EXPECT_EQ(second_runtime_function->find("dataReferenceTarget"), nullptr) << pdata_page.stringify();
    const auto& second_runtime_fields = second_runtime_function->at("children").array();
    const auto second_begin_address = std::ranges::find_if(second_runtime_fields, [](const auto& field) {
        return field.at("name").string() == "BeginAddress";
    });
    ASSERT_NE(second_begin_address, second_runtime_fields.end()) << pdata_page.stringify();
    ASSERT_NE(second_begin_address->find("dataReferenceTarget"), nullptr) << pdata_page.stringify();
    EXPECT_EQ(second_begin_address->at("dataReferenceTarget").at("kind").string(), "function")
        << pdata_page.stringify();
    EXPECT_EQ(second_begin_address->at("dataReferenceTarget").at("name").string(), "mutual_alpha")
        << pdata_page.stringify();

    const auto third_runtime_function_address = std::format("0x{:X}", preferred_base + 0x19018U);
    const auto third_runtime_function = std::ranges::find_if(pdata_entries, [&](const auto& entry) {
        return entry.at("address").string() == third_runtime_function_address;
    });
    ASSERT_NE(third_runtime_function, pdata_entries.end()) << pdata_page.stringify();
    EXPECT_EQ(third_runtime_function->find("dataReferenceTarget"), nullptr) << pdata_page.stringify();
    const auto& third_runtime_fields = third_runtime_function->at("children").array();
    const auto third_begin_address = std::ranges::find_if(third_runtime_fields, [](const auto& field) {
        return field.at("name").string() == "BeginAddress";
    });
    ASSERT_NE(third_begin_address, third_runtime_fields.end()) << pdata_page.stringify();
    ASSERT_NE(third_begin_address->find("dataReferenceTarget"), nullptr) << pdata_page.stringify();
    EXPECT_EQ(third_begin_address->at("dataReferenceTarget").at("kind").string(), "function")
        << pdata_page.stringify();
    EXPECT_EQ(third_begin_address->at("dataReferenceTarget").at("address").string(),
              std::format("0x{:X}", preferred_base + 0x11B0U))
        << pdata_page.stringify();

    // An array of nested records with unrelated names and an ordinary integer field must resolve the same
    // exact source reference at its most specific field, without relying on PE-specific names or types.
    const std::string nested_record_id{"type.rpc.listing.nested_reference.record"};
    const std::string nested_record_field_id{"field.rpc.listing.nested_reference.payload"};
    const auto nested_record_field = object({{"id", nested_record_field_id},
                                             {"name", "payload"},
                                             {"typeId", "type.uint4"},
                                             {"offset", std::int64_t{0}},
                                             {"length", std::int64_t{4}}});
    const auto nested_record_type = object({{"id", nested_record_id},
                                            {"name", "ArbitraryRecord"},
                                            {"kind", "struct"},
                                            {"size", std::int64_t{4}},
                                            {"alignment", std::int64_t{4}},
                                            {"fields", JsonValue{JsonValue::Array{nested_record_field}}}});
    static_cast<void>(migration_service.handle(
        "type/create", object({{"type", nested_record_type}})));
    const std::string nested_record_array_id{"type.rpc.listing.nested_reference.record_array"};
    static_cast<void>(migration_service.handle(
        "type/create", object({{"type", object({{"id", nested_record_array_id},
                                                 {"name", "ArbitraryRecordArray"},
                                                 {"kind", "array"},
                                                 {"elementTypeId", nested_record_id},
                                                 {"elementCount", std::int64_t{3}},
                                                 {"size", std::int64_t{12}},
                                                 {"alignment", std::int64_t{4}}})}})));
    const std::string nested_container_id{"type.rpc.listing.nested_reference.container"};
    const auto nested_container_field = object({{"id", "field.rpc.listing.nested_reference.records"},
                                                {"name", "records"},
                                                {"typeId", nested_record_array_id},
                                                {"offset", std::int64_t{0}},
                                                {"length", std::int64_t{12}}});
    const auto nested_container_type = object({{"id", nested_container_id},
                                                {"name", "ArbitraryContainer"},
                                                {"kind", "struct"},
                                                {"size", std::int64_t{12}},
                                                {"alignment", std::int64_t{4}},
                                                {"fields", JsonValue{JsonValue::Array{nested_container_field}}}});
    static_cast<void>(migration_service.handle(
        "type/create", object({{"type", nested_container_type}})));
    const auto second_runtime_position = migration_service.handle(
        "listing/resolvePosition", object({{"imageId", image}, {"address", second_runtime_function_address}}));
    static_cast<void>(migration_service.handle(
        "listing/data/setType", object({{"imageId", image},
                                         {"address", second_runtime_function_address},
                                         {"typeId", nested_container_id}})));
    const auto nested_array_page = migration_service.handle(
        "listing/range", object({{"imageId", image},
                                 {"startPosition", second_runtime_position.at("position").integer()},
                                 {"count", std::int64_t{1}}}));
    ASSERT_EQ(nested_array_page.at("entries").array().size(), 1U) << nested_array_page.stringify();
    const auto& nested_array_root = nested_array_page.at("entries").array().front();
    EXPECT_EQ(nested_array_root.at("dataTypeKind").string(), "struct") << nested_array_page.stringify();
    EXPECT_EQ(nested_array_root.find("dataReferenceTarget"), nullptr) << nested_array_page.stringify();
    ASSERT_EQ(nested_array_root.at("children").array().size(), 1U) << nested_array_page.stringify();
    const auto& records_array = nested_array_root.at("children").array().front();
    EXPECT_EQ(records_array.at("name").string(), "records") << nested_array_page.stringify();
    EXPECT_EQ(records_array.find("dataReferenceTarget"), nullptr) << nested_array_page.stringify();
    ASSERT_EQ(records_array.at("children").array().size(), 3U) << nested_array_page.stringify();
    const auto& first_record_element = records_array.at("children").array().front();
    EXPECT_EQ(first_record_element.find("dataReferenceTarget"), nullptr) << nested_array_page.stringify();
    ASSERT_EQ(first_record_element.at("children").array().size(), 1U) << nested_array_page.stringify();
    const auto& nested_payload = first_record_element.at("children").array().front();
    EXPECT_EQ(nested_payload.at("name").string(), "payload") << nested_array_page.stringify();
    ASSERT_NE(nested_payload.find("dataReferenceTarget"), nullptr) << nested_array_page.stringify();
    EXPECT_EQ(nested_payload.at("dataReferenceTarget").at("name").string(), "mutual_alpha")
        << nested_array_page.stringify();

    // An explicit global array type must replace the migrated one-slot DataObject type in the Listing too.
    static_cast<void>(migration_service.handle(
        "type/create", object({{"id", "type.rpc.vtable_array.pointer"}, {"name", "vtable_array_pointer"},
                               {"kind", "pointer"}, {"targetTypeId", "type.void"},
                               {"size", std::int64_t{8}}, {"alignment", std::int64_t{8}}})));
    static_cast<void>(migration_service.handle(
        "type/create", object({{"id", "type.rpc.vtable_array.two_pointers"},
                               {"name", "vtable_array_two_pointers"}, {"kind", "array"},
                               {"elementTypeId", "type.rpc.vtable_array.pointer"},
                               {"elementCount", std::int64_t{2}}, {"size", std::int64_t{16}},
                               {"alignment", std::int64_t{8}}})));
    static_cast<void>(migration_service.handle(
        "source/setSymbolType", object({{"symbolId", "Symbols:1390"},
                                        {"typeId", "type.rpc.vtable_array.two_pointers"},
                                        {"targetKind", "global"}})));
    const auto assigned_array_position = migration_service.handle(
        "listing/resolvePosition", object({{"imageId", image}, {"address", "0x14000C348"}}));
    const auto assigned_array_page = migration_service.handle(
        "listing/range", object({{"imageId", image},
                                 {"startPosition", assigned_array_position.at("position").integer()},
                                 {"count", std::int64_t{10}}}));
    const auto& assigned_array_entries = assigned_array_page.at("entries").array();
    const auto assigned_array = std::ranges::find_if(assigned_array_entries, [](const auto& entry) {
        return entry.at("address").string() == "0x14000C348";
    });
    ASSERT_NE(assigned_array, assigned_array_entries.end()) << assigned_array_page.stringify();
    EXPECT_EQ(assigned_array->at("dataTypeKind").string(), "array") << assigned_array_page.stringify();
    EXPECT_NE(assigned_array->at("dataTypeName").string().find("[2]"), std::string::npos)
        << assigned_array_page.stringify();
    EXPECT_EQ(assigned_array->at("byteLength").integer(), 16) << assigned_array_page.stringify();
    EXPECT_EQ(assigned_array->at("dataTypeElementCount").integer(), 2) << assigned_array_page.stringify();
    EXPECT_EQ(assigned_array->at("expandable").boolean(), true) << assigned_array_page.stringify();
    EXPECT_EQ(assigned_array->at("bytes").string(), "60 21 00 40 01 00 00 00 A0 20 00 40 01 00 00 00")
        << assigned_array_page.stringify();
    ASSERT_EQ(assigned_array->at("children").array().size(), 2U) << assigned_array_page.stringify();
    EXPECT_EQ(assigned_array->at("children").array()[0].at("name").string(), "[0]");
    EXPECT_EQ(assigned_array->at("children").array()[1].at("name").string(), "[1]");
    EXPECT_EQ(assigned_array->find("dataReferenceTarget"), nullptr) << assigned_array_page.stringify();
    const auto assigned_second_slot = std::ranges::find_if(assigned_array_entries, [](const auto& entry) {
        return entry.at("address").string() == "0x14000C350";
    });
    ASSERT_NE(assigned_second_slot, assigned_array_entries.end()) << assigned_array_page.stringify();
    EXPECT_EQ(assigned_second_slot->at("coveredByDataType").boolean(), true) << assigned_array_page.stringify();
}

/// Verifies GZF migration is the sole source of canonical entities and instruction chunks, without invoking PE load.
TEST_F(BackendServiceIntegrationTest, ProjectMigrationUsesCanonicalEntityAndListingProjections) {
    const auto project_root = std::filesystem::temp_directory_path() /
                              ("recode-runtime-rpc-gzf-canonical-projection-" +
                               std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    ScopedRpcProjectDirectory project_directory{project_root};
    BackendService migration_service;
    std::vector<recode::runtime::rpc::JsonValue> progress;
    migration_service.set_migration_progress_publisher(
        [&](recode::runtime::rpc::JsonValue snapshot) { progress.push_back(std::move(snapshot)); });

    telemetry::SpanCaptureScope migration_pe_load_spans{"pe_loader.load"};
    telemetry::SpanCaptureScope migration_primary_load_spans{"project.load"};
    const auto imported = migration_service.handle(
        "project/migrate", object({{"formatId", "ghidra.gzf"},
                                   {"sourcePath", RECODE_RUNTIME_RPC_GZF_FIXTURE_PATH},
                                   {"destinationPath", project_root.string()},
                                   {"projectName", "GZF canonical projection integration"}}));
    EXPECT_TRUE(migration_pe_load_spans.spans().empty())
        << "Migration must not invoke the PE loader even when the archive carries original file bytes";
    EXPECT_TRUE(migration_primary_load_spans.spans().empty())
        << "Migration must not run the primary PE load-and-seed path";
    ASSERT_EQ(imported.at("manifest").at("formatId").string(), "ghidra.gzf");
    const auto& counts = imported.at("manifest").at("entityCounts");
    EXPECT_EQ(counts.at("function").integer(), 414)
        << "The six external import symbols without Function Data must become canonical import snapshots";
    EXPECT_EQ(counts.at("data_type").integer(), 4'842);
    EXPECT_EQ(counts.at("instruction").integer(), 11'178);
    EXPECT_GT(imported.at("storage").at("snapshotBytes").integer(), 0)
        << "The compatibility byte count records streamed entity bytes, not a staged snapshot file";
    EXPECT_EQ(imported.at("storage").at("snapshotStoredBytes").integer(), 0)
        << "The direct stream leaves no normalized snapshot object behind";
    ASSERT_FALSE(progress.empty());
    EXPECT_EQ(progress.back().at("phase").string(), "complete");
    EXPECT_EQ(progress.back().at("percent").integer(), 100);

    const auto projection_path = project_root / ".recode" / "runtime" / "projection.sqlite";
    ASSERT_TRUE(std::filesystem::is_regular_file(projection_path));
    auto database = storage::SqliteConnection::open_readonly(projection_path);
    ASSERT_TRUE(database.has_value()) << (database ? "" : database.error().message);
    const std::array<std::string, 1U> project_id{imported.at("project").at("id").string()};
    const auto migrated_typed_data = (*database)->query_text_rows(
        "SELECT printf('0x%X',d.start_address),t.name,CAST(t.size AS TEXT) FROM data_objects d "
        "JOIN data_types t ON t.entity_id=d.type WHERE d.provenance='ghidra_gzf' AND d.selection=1 "
        "AND d.type_state=3 AND t.kind='structure' AND t.size>1 ORDER BY d.start_key LIMIT 1;");
    ASSERT_TRUE(migrated_typed_data.has_value())
        << (migrated_typed_data ? "" : migrated_typed_data.error().message);
    ASSERT_FALSE(migrated_typed_data->empty())
        << "Ghidra Data manager structure roots must be projected as typed DataObjects";
    ASSERT_EQ(migrated_typed_data->front().size(), 3U);
    const auto migrated_workspace = migration_service.handle("workspace/load", object({{"functionLimit", std::int64_t{0}}}));
    const auto migrated_image_id = migrated_workspace.at("image").at("imageId").string();
    const auto typed_data_position = migration_service.handle(
        "listing/resolvePosition", object({{"imageId", migrated_image_id},
                                           {"address", migrated_typed_data->front()[0]}}));
    const auto typed_data_listing = migration_service.handle(
        "listing/range", object({{"imageId", migrated_image_id},
                                 {"startPosition", typed_data_position.at("position").integer()},
                                 {"count", std::int64_t{1}}}));
    ASSERT_EQ(typed_data_listing.at("entries").array().size(), 1U) << typed_data_listing.stringify();
    const auto& migrated_typed_entry = typed_data_listing.at("entries").array().front();
    EXPECT_EQ(migrated_typed_entry.at("dataTypeKind").string(), "struct") << typed_data_listing.stringify();
    EXPECT_EQ(migrated_typed_entry.at("byteLength").integer(), std::stoll(migrated_typed_data->front()[2]))
        << typed_data_listing.stringify();
    EXPECT_TRUE(migrated_typed_entry.at("expandable").boolean()) << typed_data_listing.stringify();
    const auto migration_tables = (*database)->scalar_u64(
        "SELECT COUNT(*) FROM sqlite_master WHERE type='table' AND name IN "
        "('migration_entities','migration_imports','migration_type_search_documents','migration_type_search_fts');");
    ASSERT_TRUE(migration_tables.has_value()) << (migration_tables ? "" : migration_tables.error().message);
    EXPECT_EQ(*migration_tables, 0U);

    const auto functions = (*database)->scalar_u64("SELECT COUNT(*) FROM functions;");
    ASSERT_TRUE(functions.has_value()) << (functions ? "" : functions.error().message);
    EXPECT_GE(*functions, static_cast<std::uint64_t>(counts.at("function").integer()));
    const auto types = (*database)->scalar_u64("SELECT COUNT(*) FROM data_types;");
    ASSERT_TRUE(types.has_value()) << (types ? "" : types.error().message);
    // The signed and unsigned int aliases reuse canonical ReCode identities. Nominal Windows `long`/`ulong` and
    // semantically distinct `wchar_t` retain their imported identities instead of collapsing by storage width.
    constexpr std::uint64_t collapsed_builtin_alias_count = 2U;
    const auto source_data_type_count = static_cast<std::uint64_t>(counts.at("data_type").integer());
    ASSERT_GE(source_data_type_count, collapsed_builtin_alias_count);
    EXPECT_EQ(*types, source_data_type_count - collapsed_builtin_alias_count)
        << "Ghidra integer aliases must reuse canonical built-ins while wchar_t remains distinct";
    const auto source_namespace_alias = (*database)->query_text_rows(
        "SELECT source_path FROM project_namespaces WHERE source_path=?;",
        std::array<std::string, 1U>{"_GS_HANDLER_DATA::_unnamed_type_u"});
    ASSERT_TRUE(source_namespace_alias.has_value())
        << (source_namespace_alias ? "" : source_namespace_alias.error().message);
    ASSERT_EQ(source_namespace_alias->size(), 1U);
    ASSERT_EQ(source_namespace_alias->front().size(), 1U);
    EXPECT_EQ(source_namespace_alias->front().front(), "_GS_HANDLER_DATA::_unnamed_type_u");
    const auto colliding_nested_type = (*database)->query_text_rows(
        "SELECT name FROM data_types WHERE entity_id=?;",
        std::array<std::string, 1U>{"ghidra.type.72057594037928499"});
    ASSERT_TRUE(colliding_nested_type.has_value())
        << (colliding_nested_type ? "" : colliding_nested_type.error().message);
    ASSERT_EQ(colliding_nested_type->size(), 1U);
    ASSERT_EQ(colliding_nested_type->front().size(), 1U);
    EXPECT_EQ(colliding_nested_type->front().front(), "_unnamed_type_u_")
        << "The type name must be suffixed in the canonical model when it conflicts with a sanitized child namespace";
    const auto symbols = (*database)->scalar_u64("SELECT COUNT(*) FROM symbols;");
    ASSERT_TRUE(symbols.has_value()) << (symbols ? "" : symbols.error().message);
    EXPECT_GE(*symbols, static_cast<std::uint64_t>(counts.at("symbol").integer()));
    const auto exported_pe_symbols =
        (*database)->scalar_u64("SELECT COUNT(*) FROM symbols WHERE entity_id LIKE 'export-%';");
    ASSERT_TRUE(exported_pe_symbols.has_value()) << (exported_pe_symbols ? "" : exported_pe_symbols.error().message);
    EXPECT_EQ(*exported_pe_symbols, 0U)
        << "Migration globals must keep their one GZF Symbols identity without PE export identities";
    const auto imported_memory_regions = (*database)->scalar_u64("SELECT COUNT(*) FROM memory_regions;");
    ASSERT_TRUE(imported_memory_regions.has_value())
        << (imported_memory_regions ? "" : imported_memory_regions.error().message);
    EXPECT_GT(*imported_memory_regions, 0U)
        << "Initialized GZF memory blocks must be normalized into the generic project memory model";
    const auto pe_memory_regions = (*database)->scalar_u64(
        "SELECT COUNT(*) FROM memory_regions WHERE provenance='pe_loader';");
    ASSERT_TRUE(pe_memory_regions.has_value()) << (pe_memory_regions ? "" : pe_memory_regions.error().message);
    EXPECT_EQ(*pe_memory_regions, 0U) << "Migration must not publish PE-loader regions";
    const auto byte_backed_memory_regions = (*database)->scalar_u64(
        "SELECT COUNT(*) FROM memory_regions WHERE content_object_id<>'' AND content_object_namespace='project-memory';");
    ASSERT_TRUE(byte_backed_memory_regions.has_value())
        << (byte_backed_memory_regions ? "" : byte_backed_memory_regions.error().message);
    EXPECT_GT(*byte_backed_memory_regions, 0U)
        << "Imported memory bytes must be available through the generic project-memory object references";
    const auto pe_input_events = (*database)->scalar_u64(
        "SELECT COUNT(*) FROM event_history WHERE project_id=? AND event_type='ProjectInputsChanged';", project_id);
    ASSERT_TRUE(pe_input_events.has_value()) << (pe_input_events ? "" : pe_input_events.error().message);
    EXPECT_EQ(*pe_input_events, 0U) << "Migration must not publish PE loader input events";
    const auto repeated_global_names = (*database)->query_text_rows(
        "SELECT namespace,name,COUNT(DISTINCT space||':'||CAST(address AS TEXT)) FROM symbols "
        "WHERE kind='data' AND address IS NOT NULL GROUP BY namespace,name "
        "HAVING COUNT(DISTINCT space||':'||CAST(address AS TEXT))>1 LIMIT 1;");
    ASSERT_TRUE(repeated_global_names.has_value())
        << (repeated_global_names ? "" : repeated_global_names.error().message);
    EXPECT_TRUE(repeated_global_names->empty())
        << "Distinct migrated global addresses must not retain the same name within one namespace";
    const auto suffixed_global = (*database)->query_text_rows(
        "SELECT name,source_name_base,CAST(source_name_suffix AS TEXT),space,printf('0x%X',address),"
        "namespace,entity_id "
        "FROM symbols WHERE kind='data' AND address IS NOT NULL AND source_name_suffix>0 "
        "ORDER BY source_name_base,source_name_suffix LIMIT 1;");
    ASSERT_TRUE(suffixed_global.has_value()) << (suffixed_global ? "" : suffixed_global.error().message);
    ASSERT_FALSE(suffixed_global->empty())
        << "The GZF fixture must exercise collision suffix assignment for address-backed globals";
    ASSERT_EQ(suffixed_global->front().size(), 7U);
    const auto suffix_number = static_cast<std::uint32_t>(std::stoul(suffixed_global->front()[2]));
    EXPECT_EQ(suffixed_global->front()[0], core::source_symbol_collision_identifier(
                                                suffixed_global->front()[1], suffix_number));
    const auto expected_search_name = suffixed_global->front()[5].empty()
                                          ? suffixed_global->front()[0]
                                          : suffixed_global->front()[5] + "::" + suffixed_global->front()[0];
    const auto suffixed_global_search = migration_service.handle(
        "search/global", object({{"query", suffixed_global->front()[0]}, {"filter", "globals"},
                                 {"requestId", "migration-suffixed-global-search"}}));
    EXPECT_TRUE(std::ranges::any_of(suffixed_global_search.at("results").array(), [&](const auto& result) {
        return result.at("id").string() == suffixed_global->front()[6] &&
               result.at("name").string() == expected_search_name;
    })) << "Expected Global Search to show " << expected_search_name << " for " << suffixed_global->front()[6]
        << ": " << suffixed_global_search.stringify();
    const auto listing_instruction_count = (*database)->scalar_u64(
        "SELECT COALESCE(SUM(entry_count),0) FROM listing_chunk_scopes WHERE project_id=?;", project_id);
    ASSERT_TRUE(listing_instruction_count.has_value())
        << (listing_instruction_count ? "" : listing_instruction_count.error().message);
    EXPECT_EQ(*listing_instruction_count, static_cast<std::uint64_t>(counts.at("instruction").integer()))
        << "The migrated Listing must contain exactly the imported instruction stream";
    const auto active_listing_candidates = (*database)->scalar_u64(
        "SELECT COUNT(DISTINCT candidate_id) FROM listing_active_publications WHERE project_id=?;", project_id);
    ASSERT_TRUE(active_listing_candidates.has_value())
        << (active_listing_candidates ? "" : active_listing_candidates.error().message);
    EXPECT_EQ(*active_listing_candidates, 1U)
        << "A migrated project must publish one instruction candidate identity";

    const auto migration_events = (*database)->scalar_u64(
        "SELECT COUNT(*) FROM event_history WHERE project_id=? AND event_type='ProjectMigrationImported';", project_id);
    ASSERT_TRUE(migration_events.has_value()) << (migration_events ? "" : migration_events.error().message);
    EXPECT_EQ(*migration_events, 0U);
    const auto chunk_events = (*database)->scalar_u64(
        "SELECT COUNT(*) FROM event_history WHERE project_id=? AND event_type='ListingChunkPublished';", project_id);
    ASSERT_TRUE(chunk_events.has_value()) << (chunk_events ? "" : chunk_events.error().message);
    EXPECT_GT(*chunk_events, 0U);

    // Retained caches may already occupy the interactive share when the user requests a Listing page. Reserve
    // accounting-only pressure so this bounded read must use its transient fallback and still return the saved rows.
    auto shared_cache_budget = storage::shared_runtime_cache_budget();
    std::vector<storage::CacheBudgetLease> cache_pressure_leases;
    constexpr std::uint64_t listing_range_pressure_target{225ULL * 1024ULL * 1024ULL};
    constexpr std::array cache_pressure_categories{
        storage::CacheCategory::generated_artifacts,
        storage::CacheCategory::decoded_instructions,
        storage::CacheCategory::generated_global_symbols,
        storage::CacheCategory::source_file_bytes,
        storage::CacheCategory::function_summaries,
        storage::CacheCategory::reference_pages,
        storage::CacheCategory::graph_artifacts};
    for (const auto category : cache_pressure_categories) {
        const auto before = shared_cache_budget->snapshot();
        if (before.total.resident_bytes >= listing_range_pressure_target)
            break;
        const auto category_index = static_cast<std::size_t>(category);
        const auto category_limit = shared_cache_budget->limits().category_limits[category_index].resident_bytes;
        const auto category_current = before.by_category[category_index].resident_bytes;
        const auto category_headroom = category_limit > category_current ? category_limit - category_current : 0U;
        const auto requested = (std::min)(listing_range_pressure_target - before.total.resident_bytes,
                                          category_headroom);
        if (requested == 0U)
            continue;
        auto pressure = shared_cache_budget->try_reserve(
            category, storage::CacheFootprint{requested, 0U, 0U}, storage::CacheAccessPattern::bounded_transient);
        if (pressure)
            cache_pressure_leases.push_back(std::move(*pressure));
    }
    ASSERT_GE(shared_cache_budget->snapshot().total.resident_bytes, listing_range_pressure_target)
        << "The fixture must place the normal interactive listing admission above its retained-cache share";
    const auto workspace = migration_service.handle("workspace/load", object({}));
    const auto external_functions = (*database)->scalar_u64(
        "SELECT COUNT(*) FROM functions f JOIN function_current_by_name n ON n.entity_id=f.entity_id "
        "WHERE n.external=1;");
    ASSERT_TRUE(external_functions.has_value()) << (external_functions ? "" : external_functions.error().message);
    ASSERT_GT(*external_functions, 0U) << "The GZF fixture must exercise imported external function addresses";
    const auto listing_start = migration_service.handle(
        "listing/range", object({{"imageId", workspace.at("image").at("imageId")},
                                  {"startPosition", std::int64_t{0}}, {"count", std::int64_t{32}}}));
    ASSERT_TRUE(listing_start.at("entries").is_array()) << listing_start.stringify();
    EXPECT_FALSE(std::ranges::any_of(listing_start.at("entries").array(), [](const auto& entry) {
        const auto& address = entry.at("address").string();
        return address.starts_with("EXTERNAL:") || address.starts_with("ghidra-external:") ||
               address.starts_with("ghidra-key:");
    })) << "Unmapped external import declarations must not appear in the Listing: "
        << listing_start.stringify();
    const auto position = migration_service.handle(
        "listing/resolvePosition", object({{"imageId", workspace.at("image").at("imageId")},
                                            {"address", "0x140001000"}}));
    const auto listing_page = migration_service.handle(
        "listing/range", object({{"imageId", workspace.at("image").at("imageId")},
                                  {"startPosition", std::max<std::int64_t>(0, position.at("position").integer() - 4)},
                                  {"count", std::int64_t{16}}}));
    cache_pressure_leases.clear();
    std::set<std::string> instruction_addresses;
    std::size_t instruction_row_count{};
    for (const auto& entry : listing_page.at("entries").array()) {
        if (entry.at("kind").string() != "instruction")
            continue;
        ++instruction_row_count;
        EXPECT_TRUE(instruction_addresses.insert(entry.at("address").string()).second)
            << "A migrated instruction must have one visible Listing row: " << entry.stringify();
    }
    EXPECT_GT(instruction_row_count, 0U) << listing_page.stringify();
    EXPECT_EQ(instruction_addresses.size(), instruction_row_count)
        << "The bounded Listing page must not expose the same saved instruction twice";

    const auto page_size = (*database)->scalar_u64("PRAGMA page_size;");
    ASSERT_TRUE(page_size.has_value()) << (page_size ? "" : page_size.error().message);
    EXPECT_EQ(*page_size, 16U * 1024U);
    const auto journal_mode = (*database)->query_text_rows("PRAGMA journal_mode;");
    ASSERT_TRUE(journal_mode.has_value()) << (journal_mode ? "" : journal_mode.error().message);
    ASSERT_EQ(journal_mode->size(), 1U);
    ASSERT_EQ(journal_mode->front().size(), 1U);
    EXPECT_EQ(journal_mode->front().front(), "wal");
    const auto integrity = (*database)->query_text_rows("PRAGMA integrity_check;");
    ASSERT_TRUE(integrity.has_value()) << (integrity ? "" : integrity.error().message);
    ASSERT_EQ(integrity->size(), 1U);
    ASSERT_EQ(integrity->front().size(), 1U);
    EXPECT_EQ(integrity->front().front(), "ok");

    const auto bookmark_count = static_cast<std::size_t>(counts.at("bookmark").integer());
    ASSERT_GT(bookmark_count, 0U);
    const auto bookmarks_before_close =
        migration_service.handle("listing/bookmarks", object({{"limit", std::int64_t{512}}}));
    ASSERT_TRUE(bookmarks_before_close.at("items").is_array());
    EXPECT_EQ(bookmarks_before_close.at("items").array().size(),
              (std::min)(bookmark_count, std::size_t{512U}));
    EXPECT_EQ(bookmarks_before_close.at("hasMore").boolean(), bookmark_count > 512U);
    if (bookmarks_before_close.at("hasMore").boolean()) {
        const auto next_page = migration_service.handle(
            "listing/bookmarks", object({{"limit", std::int64_t{512}}, {"cursor", bookmarks_before_close.at("nextCursor")}}));
        ASSERT_TRUE(next_page.at("items").is_array());
        EXPECT_LE(next_page.at("items").array().size(), 512U);
        ASSERT_FALSE(next_page.at("items").array().empty());
        EXPECT_NE(next_page.at("items").array().front().at("id").string(),
                  bookmarks_before_close.at("items").array().back().at("id").string());
    }
    const auto bookmark_events = (*database)->scalar_u64(
        "SELECT COUNT(*) FROM event_history WHERE project_id=? AND event_type='BookmarkStateChanged';", project_id);
    ASSERT_TRUE(bookmark_events.has_value()) << (bookmark_events ? "" : bookmark_events.error().message);
    EXPECT_EQ(*bookmark_events, static_cast<std::uint64_t>(bookmark_count));
    const auto bookmark_rows = (*database)->scalar_u64(
        "SELECT COUNT(*) FROM listing_bookmarks WHERE project_id=?;", project_id);
    ASSERT_TRUE(bookmark_rows.has_value()) << (bookmark_rows ? "" : bookmark_rows.error().message);
    EXPECT_EQ(*bookmark_rows, static_cast<std::uint64_t>(bookmark_count));
    const auto bookmark_search_rows = (*database)->scalar_u64(
        "SELECT COUNT(*) FROM listing_bookmark_search_fts WHERE project_id=?;", project_id);
    ASSERT_TRUE(bookmark_search_rows.has_value())
        << (bookmark_search_rows ? "" : bookmark_search_rows.error().message);
    EXPECT_EQ(*bookmark_search_rows, static_cast<std::uint64_t>(bookmark_count));
    // The external read-only connection uses DELETE journal mode and must release its file lock before CRUD RPCs.
    *database = std::shared_ptr<storage::SqliteConnection>{};

    const auto listing_entry = std::ranges::find_if(listing_page.at("entries").array(), [](const auto& entry) {
        return entry.at("kind").string() == "instruction";
    });
    ASSERT_NE(listing_entry, listing_page.at("entries").array().end());
    const auto created_bookmark = migration_service.handle(
        "listing/bookmark/create", object({{"entryId", listing_entry->at("id")},
                                            {"address", listing_entry->at("address")},
                                            {"color", "green"},
                                            {"comment", "Bookmark lifecycle retained"}}));
    const auto updated_bookmark = migration_service.handle(
        "listing/bookmark/update", object({{"bookmarkId", created_bookmark.at("id")},
                                            {"color", "purple"},
                                            {"comment", "Bookmark lifecycle updated"}}));
    EXPECT_EQ(updated_bookmark.at("comment").string(), "Bookmark lifecycle updated");
    const auto removed_bookmark = migration_service.handle(
        "listing/bookmark/create", object({{"entryId", listing_entry->at("id")},
                                            {"address", listing_entry->at("address")},
                                            {"color", "red"},
                                            {"comment", "Bookmark lifecycle removed"}}));
    EXPECT_EQ(migration_service.handle("listing/bookmark/delete",
                                       object({{"bookmarkId", removed_bookmark.at("id")}}))
                  .at("bookmarkId")
                  .string(),
              removed_bookmark.at("id").string());

    // Imported and user-created state is rebuilt from bookmark events after a real project reopen.
    const auto closed = migration_service.handle("project/close", object({}));
    ASSERT_EQ(closed.at("state").string(), "closed");
    const auto& project = imported.at("project");
    telemetry::SpanCaptureScope reopened_pe_load_spans{"pe_loader.load"};
    telemetry::SpanCaptureScope reopened_primary_load_spans{"project.load"};
    const auto reopened = migration_service.handle(
        "project/create", object({{"project", object({{"id", project.at("id")},
                                                      {"name", project.at("name")},
                                                      {"rootPath", project.at("rootPath")},
                                                      {"binaryPath", project.at("binaryPath").string()},
                                                      {"architecture", project.at("architecture")},
                                                      {"compiler", project.at("compiler")},
                                                      {"analysisComplete", true},
                                                      {"migrationFormat", "ghidra.gzf"},
                                                      {"migrationSourcePath", RECODE_RUNTIME_RPC_GZF_FIXTURE_PATH}})}}));
    EXPECT_TRUE(reopened_pe_load_spans.spans().empty())
        << "Reopening a migrated project must not invoke the PE loader";
    EXPECT_TRUE(reopened_primary_load_spans.spans().empty())
        << "Reopening a migrated project must not enter the primary PE load path";
    ASSERT_EQ(reopened.at("state").string(), "open");
    const auto bookmarks_after_reopen =
        migration_service.handle("listing/bookmarks", object({{"limit", std::int64_t{512}}}));
    ASSERT_TRUE(bookmarks_after_reopen.at("items").is_array());
    EXPECT_EQ(bookmarks_after_reopen.at("items").array().size(),
              (std::min)(bookmark_count + 1U, std::size_t{512U}));
    EXPECT_EQ(bookmarks_after_reopen.at("hasMore").boolean(), bookmark_count + 1U > 512U);
    const auto retained_bookmark = migration_service.handle(
        "listing/bookmark/get", object({{"bookmarkId", created_bookmark.at("id")}}));
    EXPECT_EQ(retained_bookmark.at("comment").string(), "Bookmark lifecycle updated");
    EXPECT_EQ(retained_bookmark.at("entryId").string(), listing_entry->at("id").string());
    expect_rpc_error([&] {
        return migration_service.handle("listing/bookmark/get", object({{"bookmarkId", removed_bookmark.at("id")}}));
    }, -32602, "Unknown bookmark");
    const auto updated_after_reopen = migration_service.handle(
        "listing/bookmark/update", object({{"bookmarkId", created_bookmark.at("id")},
                                            {"color", "yellow"},
                                            {"comment", "Bookmark lifecycle updated after reopen"}}));
    EXPECT_EQ(updated_after_reopen.at("comment").string(), "Bookmark lifecycle updated after reopen");
    const auto bookmark_search = migration_service.handle(
        "search/global", object({{"query", ""}, {"filter", "bookmarks"},
                                  {"requestId", "migration-reopen-bookmarks"}, {"limit", std::int64_t{1}}}));
    EXPECT_EQ(bookmark_search.at("categoryCounts").at("bookmarks").integer(),
              static_cast<std::int64_t>(bookmark_count + 1U));
    const auto lifecycle_search = migration_service.handle(
        "search/global", object({{"query", "Bookmark lifecycle updated after reopen"}, {"filter", "bookmarks"},
                                  {"requestId", "migration-user-bookmark-search"}, {"limit", std::int64_t{5}}}));
    ASSERT_EQ(lifecycle_search.at("categoryCounts").at("bookmarks").integer(), 1);
    ASSERT_EQ(lifecycle_search.at("results").array().size(), 1U);
    EXPECT_EQ(lifecycle_search.at("results").array().front().at("id").string(), created_bookmark.at("id").string());
}

/// Keeps the migrated vtable-store MOV mapped to its assignment in the generated function body.
TEST_F(BackendServiceIntegrationTest, ProjectMigrationMapsVtableStoreToBodyAssignment) {
    const auto project_root = std::filesystem::temp_directory_path() /
                              ("recode-runtime-rpc-gzf-vtable-source-map-" +
                               std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    ScopedRpcProjectDirectory project_directory{project_root};
    BackendService migration_service{DebuggerSessionHosting::managed_workers,
                                     runtime_rpc_test_sqlite_configuration()};
    const auto imported = migration_service.handle(
        "project/migrate", object({{"formatId", "ghidra.gzf"},
                                   {"sourcePath", RECODE_RUNTIME_RPC_GZF_FIXTURE_PATH},
                                   {"destinationPath", project_root.string()},
                                   {"projectName", "GZF vtable source-map integration"}}));
    ASSERT_EQ(imported.at("manifest").at("formatId").string(), "ghidra.gzf");

    constexpr std::string_view function_id{"FUN_140001FD0"};
    const auto refresh_requested_at_unix_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                                                  std::chrono::system_clock::now().time_since_epoch())
                                                  .count();
    const auto refresh_request = migration_service.handle(
        "source/refreshEntity", object({{"entityId", std::string{function_id}}}));
    EXPECT_EQ(refresh_request.at("entityId").string(), function_id);
    ASSERT_EQ(refresh_request.at("invalidatedFiles").array().size(), 2U) << refresh_request.stringify();
    const auto source_relative_path = refresh_request.at("invalidatedFiles").array().front().string();
    const auto header_relative_path = refresh_request.at("invalidatedFiles").array().back().string();
    const auto source_file = wait_for_generated_source_file_layout(migration_service, source_relative_path);
    const auto header_file = wait_for_generated_source_file_layout(migration_service, header_relative_path);
    static_cast<void>(wait_for_source_file_regeneration(
        migration_service, source_file.at("fileId").string(), refresh_requested_at_unix_ms,
        std::chrono::seconds{180}));
    static_cast<void>(wait_for_source_file_regeneration(
        migration_service, header_file.at("fileId").string(), refresh_requested_at_unix_ms,
        std::chrono::seconds{180}));
    std::ifstream input(source_file.at("absolutePath").string(), std::ios::binary);
    ASSERT_TRUE(input) << source_file.at("absolutePath").string();
    const std::string source{std::istreambuf_iterator<char>{input}, std::istreambuf_iterator<char>{}};
    const auto assignment = source.find("= &__7Asset_engine_6B;");
    ASSERT_NE(assignment, std::string::npos) << source;
    const auto expected_line = static_cast<std::int64_t>(std::ranges::count(
        std::string_view{source}.substr(0U, assignment), '\n'));

    const auto source_map = source_map_when_ready(
        migration_service, object({{"documentPath", source_file.at("absolutePath")}}), function_id);
    const auto& mappings = source_map.at("instructionMappings").array();
    const auto mov_mapping = std::ranges::find_if(mappings, [](const auto& mapping) {
        return std::ranges::any_of(mapping.at("addresses").array(), [](const auto& address) {
            return address.string() == "0x140001FD7";
        });
    });
    ASSERT_NE(mov_mapping, mappings.end()) << source_map.stringify();
    EXPECT_EQ(mov_mapping->at("range").at("startLine").integer(), expected_line)
        << "MOV must map to its body assignment, not the function declaration.\nsource=" << source
        << "\nmap=" << mov_mapping->stringify();
    const auto mapped_assignment = source_text_for_range(source, mov_mapping->at("range"));
    EXPECT_NE(mapped_assignment.find("this_"), std::string::npos) << mapped_assignment;
    EXPECT_NE(source.find("__7Asset_engine_6B"), std::string::npos) << source;
    EXPECT_EQ(source.find("0x14000c378"), std::string::npos) << source;
}

/// Carries field dependencies from an automatic receiver into materialized C++.
TEST_F(BackendServiceIntegrationTest, ProjectMigrationResolvesScopedEnumThroughImplicitReceiver) {
    const auto project_root = std::filesystem::temp_directory_path() /
                              ("recode-runtime-rpc-gzf-receiver-enum-" +
                               std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    ScopedRpcProjectDirectory project_directory{project_root};
    BackendService migration_service{DebuggerSessionHosting::managed_workers,
                                     runtime_rpc_test_sqlite_configuration()};
    static_cast<void>(migration_service.handle(
        "project/migrate", object({{"formatId", "ghidra.gzf"},
                                   {"sourcePath", RECODE_RUNTIME_RPC_GZF_FIXTURE_PATH},
                                   {"destinationPath", project_root.string()}})));

    constexpr std::string_view function_id{"FUN_1400058E0"};
    const auto refresh_requested_at_unix_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                                                  std::chrono::system_clock::now().time_since_epoch())
                                                  .count();
    const auto refresh = migration_service.handle("source/refreshEntity",
                                                  object({{"entityId", std::string{function_id}}}));
    const auto& paths = refresh.at("invalidatedFiles").array();
    const auto implementation_path = std::ranges::find_if(paths, [](const auto& path) {
        return path.string().ends_with(".cpp");
    });
    ASSERT_NE(implementation_path, paths.end()) << refresh.stringify();
    const auto implementation = wait_for_generated_source_file_layout(migration_service,
                                                                       implementation_path->string());
    static_cast<void>(wait_for_source_file_regeneration(
        migration_service, implementation.at("fileId").string(), refresh_requested_at_unix_ms,
        std::chrono::seconds{180}));
    std::ifstream input{implementation.at("absolutePath").string(), std::ios::binary};
    ASSERT_TRUE(input.is_open()) << implementation.stringify();
    const std::string source{std::istreambuf_iterator<char>{input}, std::istreambuf_iterator<char>{}};
    EXPECT_NE(source.find("locale_status::updated_via_ptd"), std::string::npos) << source;
    EXPECT_NE(source.find("#include \"types/ghidra/crt/cached_ptd_host/cached_ptd_host.h\""), std::string::npos)
        << source;
}

/// Verifies namespace F2 rename accepts a migrated type header that has no generic generated-source file layout row.
TEST_F(BackendServiceIntegrationTest, NamespaceRenameSupportsMigratedTypeHeadersWithoutGenericFileLayout) {
    const auto project_root = std::filesystem::temp_directory_path() /
                              ("recode-runtime-rpc-gzf-namespace-rename-" +
                               std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    ScopedRpcProjectDirectory project_directory{project_root};
    BackendService migration_service{DebuggerSessionHosting::managed_workers,
                                     runtime_rpc_test_sqlite_configuration()};
    const auto imported = migration_service.handle(
        "project/migrate", object({{"formatId", "ghidra.gzf"},
                                   {"sourcePath", RECODE_RUNTIME_RPC_GZF_FIXTURE_PATH},
                                   {"destinationPath", project_root.string()},
                                   {"projectName", "GZF namespace rename integration"}}));

    constexpr std::string_view relative_path =
        "types/ghidra/acrt/EnumSystemLocalesEx/__l2/__l2.h";
    constexpr std::string_view namespace_path = "acrt::EnumSystemLocalesEx::__l2";
    constexpr std::string_view renamed_namespace_path = "acrt::EnumSystemLocalesEx::NamespaceRenamed";
    const auto document_path = (project_root / "recode" / relative_path).string();
    const auto selected_file = wait_for_generated_source_file_layout(migration_service, relative_path);
    const auto source_map = migration_service.handle("source/map", object({{"documentPath", document_path}}));
    const auto namespace_entry = std::ranges::find_if(source_map.at("entries").array(), [=](const auto& entry) {
        const auto* path = entry.find("namespacePath");
        return entry.at("entityType").string() == "namespace" && path != nullptr &&
               path->string() == namespace_path;
    });
    ASSERT_NE(namespace_entry, source_map.at("entries").array().end()) << source_map.stringify();

    // Imported headers use the same generated-file record and membership projection as every other source file.
    {
        const auto projection = storage::SqliteConnection::open_readonly(
            project_root / ".recode" / "runtime" / "projection.sqlite");
        ASSERT_TRUE(projection.has_value()) << (projection ? "" : projection.error().message);
        const std::array<std::string, 2U> parameters{imported.at("project").at("id").string(),
                                                   std::string{relative_path}};
        const auto generic_file_count = (*projection)->scalar_u64(
            "SELECT COUNT(*) FROM generated_source_files WHERE project_id=? AND relative_path=?;", parameters);
        ASSERT_TRUE(generic_file_count.has_value()) << (generic_file_count ? "" : generic_file_count.error().message);
        EXPECT_EQ(*generic_file_count, 1U);
        const std::array<std::string, 3U> member_parameters{imported.at("project").at("id").string(),
                                                            imported.at("project").at("id").string(),
                                                            std::string{relative_path}};
        const auto generic_type_member_count = (*projection)->scalar_u64(
            "SELECT COUNT(*) FROM current_generated_source_members WHERE project_id=? AND file_id=("
            "SELECT file_id FROM generated_source_files WHERE project_id=? AND relative_path=?) "
            "AND entity_kind='type' AND role='declaration';",
            member_parameters);
        ASSERT_TRUE(generic_type_member_count.has_value())
            << (generic_type_member_count ? "" : generic_type_member_count.error().message);
        EXPECT_GT(*generic_type_member_count, 0U);
    }

    const auto rename_requested_at_unix_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                                                 std::chrono::system_clock::now().time_since_epoch())
                                                 .count();
    const auto renamed = migration_service.handle(
        "source/renameNamespace", object({{"namespaceId", namespace_entry->at("namespaceId").string()},
                                           {"newName", "NamespaceRenamed"},
                                           {"documentPath", document_path}}));
    EXPECT_EQ(renamed.at("entityId").string(), namespace_entry->at("namespaceId").string());
    static_cast<void>(wait_for_source_file_regeneration(
        migration_service, selected_file.at("fileId").string(), rename_requested_at_unix_ms,
        std::chrono::seconds{180}));

    const auto refreshed_map = migration_service.handle("source/map", object({{"documentPath", document_path}}));
    EXPECT_TRUE(std::ranges::any_of(refreshed_map.at("entries").array(), [=](const auto& entry) {
        const auto* path = entry.find("namespacePath");
        return entry.at("entityType").string() == "namespace" && path != nullptr &&
               path->string() == renamed_namespace_path;
    })) << refreshed_map.stringify();
    EXPECT_FALSE(std::ranges::any_of(refreshed_map.at("entries").array(), [=](const auto& entry) {
        const auto* path = entry.find("namespacePath");
        return entry.at("entityType").string() == "namespace" && path != nullptr &&
               path->string() == namespace_path;
    })) << refreshed_map.stringify();
}

/// Imports the real Ghidra archive and proves its source families remain durable, compact, and searchable after commit.
/// Exact counts and generic generated-source queries guard type visibility; the imported string verifies that its selected
/// address-backed DataObject retains a decoded listing row without bulk-decompiling the full function catalog.
TEST_F(BackendServiceIntegrationTest, ProjectMigrationImportsTheGhidraGzfArchive) {
    const auto project_root =
        std::filesystem::temp_directory_path() /
        ("recode-runtime-rpc-gzf-import-" +
         std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    ScopedRpcProjectDirectory project_directory{project_root};
    BackendService migration_service{};
    telemetry::DiagnosticCaptureScope migration_logs;
    telemetry::SpanCaptureScope migration_spans{"rpc.project.migrate"};

    const auto catalog = migration_service.handle("project/migrationFormats", object({}));
    ASSERT_EQ(catalog.at("formats").array().size(), 1U) << catalog.stringify();
    EXPECT_EQ(catalog.at("formats").array().front().at("id").string(), "ghidra.gzf");
    EXPECT_EQ(catalog.at("formats").array().front().at("displayName").string(), "Ghidra (GZF)");

    // A rejected archive must still update the destination dialog before any entity family can be inspected.
    std::vector<recode::runtime::rpc::JsonValue> initial_progress;
    migration_service.set_migration_progress_publisher(
        [&](recode::runtime::rpc::JsonValue progress) { initial_progress.push_back(std::move(progress)); });
    const auto rejected_source = project_root / "missing-source.gzf";
    expect_rpc_error(
        [&] {
            return migration_service.handle(
                "project/migrate", object({{"formatId", "ghidra.gzf"},
                                            {"sourcePath", rejected_source.string()},
                                            {"destinationPath", project_root.string()}}));
        },
        -32602, "source");
    ASSERT_EQ(initial_progress.size(), 2U);
    EXPECT_EQ(initial_progress.front().at("phase").string(), "validation");
    EXPECT_EQ(initial_progress.front().at("message").string(),
              "Validating migration source and destination");
    EXPECT_TRUE(initial_progress.front().at("entities").array().empty());
    EXPECT_EQ(initial_progress.back().at("phase").string(), "failed");
    EXPECT_NE(initial_progress.back().at("message").string().find("source"), std::string::npos);
    initial_progress.clear();

    // A prior attempt can leave a project marker in the chosen folder; the terminal snapshot must explain that refusal.
    const auto occupied_destination = project_root / "occupied-destination";
    std::filesystem::create_directories(occupied_destination / ".recode");
    expect_rpc_error(
        [&] {
            return migration_service.handle(
                "project/migrate", object({{"formatId", "ghidra.gzf"},
                                            {"sourcePath", RECODE_RUNTIME_RPC_GZF_FIXTURE_PATH},
                                            {"destinationPath", occupied_destination.string()}}));
        },
        -32602, "destination already contains");
    ASSERT_EQ(initial_progress.size(), 2U);
    EXPECT_EQ(initial_progress.front().at("phase").string(), "validation");
    EXPECT_EQ(initial_progress.back().at("phase").string(), "failed");
    EXPECT_NE(initial_progress.back().at("message").string().find("Choose an empty folder"), std::string::npos);
    EXPECT_TRUE(initial_progress.back().at("entities").array().empty());
    initial_progress.clear();
    std::filesystem::remove_all(occupied_destination);

    // Keep import-stage exceptions distinguishable from malformed response assertions below.
    const auto imported = [&] {
        try {
            return migration_service.handle(
                "project/migrate", object({{"formatId", "ghidra.gzf"},
                                           {"sourcePath", RECODE_RUNTIME_RPC_GZF_FIXTURE_PATH},
                                           {"destinationPath", project_root.string()},
                                           {"projectName", "GZF migration integration"}}));
        } catch (const std::exception& error) {
            // Preserve the final migration stage in the failure text so archive regressions are diagnosable from one
            // focused test run without attaching a debugger to a multi-minute real-archive import.
            auto diagnostic = std::string{"GZF project import: "} + error.what();
            const auto& logs = migration_logs.logs();
            const auto first_log = logs.size() > 12U ? logs.size() - 12U : 0U;
            for (auto index = first_log; index < logs.size(); ++index) {
                diagnostic += "\n" + logs[index].component + ": " + logs[index].message;
                const auto stage = std::ranges::find(
                    logs[index].fields, "recode.migration.stage", &telemetry::Field::key);
                if (stage != logs[index].fields.end())
                    if (const auto* value = std::get_if<std::string>(&stage->value); value != nullptr)
                        diagnostic += " [stage=" + *value + "]";
            }
            if (!initial_progress.empty())
                diagnostic += "\nLast migration phase: " + initial_progress.back().at("phase").string() +
                              " (" + initial_progress.back().at("message").string() + ")";
            const auto& spans = migration_spans.spans();
            const auto first_span = spans.size() > 12U ? spans.size() - 12U : 0U;
            for (auto index = first_span; index < spans.size(); ++index)
                diagnostic += "\nSpan: " + spans[index].name + " [" + spans[index].outcome + "]";
            throw std::runtime_error(std::move(diagnostic));
        }
    }();
    ASSERT_EQ(imported.at("project").at("name").string(), "GZF migration integration");
    const auto migrated_binary_path = std::filesystem::path{imported.at("project").at("binaryPath").string()};
    ASSERT_EQ(migrated_binary_path.filename().string(), imported.at("manifest").at("sourceName").string());
    ASSERT_FALSE(initial_progress.empty());
    // Only the terminal notification may mark the whole operation complete; extraction is followed by projection.
    for (std::size_t index{}; index + 1U < initial_progress.size(); ++index)
        EXPECT_NE(initial_progress[index].at("phase").string(), "complete")
            << "nonterminal notification " << index << " ended the migration dialog early";
    const auto& final_progress = initial_progress.back();
    EXPECT_EQ(final_progress.at("phase").string(), "complete");
    EXPECT_EQ(final_progress.at("message").string(), "Project migration completed");
    EXPECT_EQ(final_progress.at("percent").integer(), 100);
    EXPECT_EQ(final_progress.at("completedWork").integer(), final_progress.at("totalWork").integer());
    const auto successful_migration_span = std::ranges::find_if(
        migration_spans.spans(), [](const auto& span) {
            return span.name == "rpc.project.migrate" && span.outcome == "ok";
        });
    ASSERT_NE(successful_migration_span, migration_spans.spans().end())
        << "Captured spans=" << migration_spans.spans().size()
        << ", truncated spans=" << migration_spans.truncated_span_count();
    const auto has_positive_migration_attribute = [&](std::string_view key) {
        const auto field = std::ranges::find(successful_migration_span->attributes, key, &telemetry::Field::key);
        const auto* value = field == successful_migration_span->attributes.end()
                                ? nullptr
                                : std::get_if<std::int64_t>(&field->value);
        return value != nullptr && *value > 0;
    };
    EXPECT_TRUE(has_positive_migration_attribute("recode.migration.entity_count"));
    EXPECT_TRUE(has_positive_migration_attribute("recode.migration.snapshot_bytes"));
    EXPECT_TRUE(has_positive_migration_attribute("recode.project.migration.events_log_bytes"));
    EXPECT_TRUE(has_positive_migration_attribute("recode.project.migration.projection_bytes"));
    EXPECT_TRUE(has_positive_migration_attribute("recode.project.migration.project_bytes"));
    const auto project_headers_task_id = imported.at("projectHeadersTaskId").integer();
    ASSERT_GT(project_headers_task_id, 0);
    const auto queued_header_tasks = migration_service.handle(
        "taskQueue/list", object({{"taskKind", "source_refresh"}, {"status", "all"},
                                   {"query", "Generate project headers"}, {"limit", std::int64_t{20}}}));
    const auto queued_headers = std::ranges::find_if(queued_header_tasks.at("tasks").array(), [&](const auto& task) {
        return task.at("taskId").integer() == project_headers_task_id;
    });
    ASSERT_NE(queued_headers, queued_header_tasks.at("tasks").array().end()) << queued_header_tasks.stringify();
    EXPECT_EQ(queued_headers->at("kind").string(), "source_refresh");
    EXPECT_EQ(queued_headers->at("taskName").string(), "Generate project headers");

    // The migration response/progress is complete as soon as the durable coordinator is admitted. Header bytes are
    // verified only after that existing source-refresh task has independently finished its one-file child tasks.
    const auto header_task_deadline = std::chrono::steady_clock::now() + std::chrono::minutes{10};
    JsonValue latest_header_task = *queued_headers;
    while (std::chrono::steady_clock::now() < header_task_deadline) {
        const auto page = migration_service.handle(
            "taskQueue/list", object({{"taskKind", "source_refresh"}, {"status", "all"},
                                       {"query", "Generate project headers"}, {"limit", std::int64_t{20}}}));
        const auto task = std::ranges::find_if(page.at("tasks").array(), [&](const auto& candidate) {
            return candidate.at("taskId").integer() == project_headers_task_id;
        });
        if (task != page.at("tasks").array().end()) {
            latest_header_task = *task;
            const auto status = task->at("status").string();
            if (status == "completed")
                break;
            if (status == "failed" || status == "cancelled" || status == "superseded")
                FAIL() << "Queued project-header generation ended as " << status << ": " << task->stringify();
        }
        std::this_thread::sleep_for(std::chrono::milliseconds{25});
    }
    ASSERT_EQ(latest_header_task.at("status").string(), "completed") << latest_header_task.stringify();
    EXPECT_EQ(latest_header_task.at("resultKey").string(), "project_headers_complete");
    EXPECT_GT(latest_header_task.at("progressTotal").integer(), 0);
    EXPECT_EQ(latest_header_task.at("progressCompleted").integer(),
              latest_header_task.at("progressTotal").integer());
    EXPECT_EQ(imported.at("manifest").at("formatId").string(), "ghidra.gzf");
    EXPECT_EQ(imported.at("manifest").at("sourceName").string(), "test_analyzers_integration.exe");
    const auto& counts = imported.at("manifest").at("entityCounts");
    EXPECT_EQ(counts.at("program").integer(), 1);
    EXPECT_EQ(counts.at("function").integer(), 414)
        << "Six external import symbols without Function Data must become canonical import snapshots";
    EXPECT_EQ(counts.at("symbol").integer(), 4828);
    EXPECT_EQ(counts.at("data_type").integer(), 4842);
    EXPECT_GT(counts.at("generated_source_file").integer(), 0);
    EXPECT_LT(counts.at("generated_source_file").integer(), counts.at("data_type").integer());
    EXPECT_EQ(counts.at("defined_data").integer(), 3179);
    EXPECT_EQ(counts.at("string").integer(), 800);
    EXPECT_EQ(counts.at("instruction").integer(), 11178);
    EXPECT_GT(counts.at("reference").integer(), 0);
    EXPECT_EQ(counts.at("comment").integer(), 940);
    EXPECT_GT(counts.at("comment_history").integer(), 0);
    EXPECT_EQ(counts.at("bookmark").integer(), 19);
    EXPECT_EQ(counts.at("memory_block").integer(), 10);
    EXPECT_EQ(counts.at("memory_sub_block").integer(), 11);
    EXPECT_EQ(counts.at("memory_file_bytes").integer(), 1);
    EXPECT_GT(counts.at("memory_bytes").integer(), 0);

    const auto expect_no_function_decompilation_tasks = [&] {
        const auto tasks = migration_service.handle(
            "taskQueue/list", object({{"taskKind", "decompile_function"}, {"limit", std::int64_t{10}}}));
        EXPECT_TRUE(tasks.at("tasks").array().empty())
            << "Migration and indexing must not automatically decompile functions: " << tasks.stringify();
    };
    expect_no_function_decompilation_tasks();

    // Migration creates the editor-facing source tree and Patch SDK immediately; shared header bytes are handled by
    // the task above and are inspected only after its durable coordinator completes.
    const auto generated_root = project_root / "recode";
    ASSERT_TRUE(std::filesystem::is_directory(generated_root));
    for (const auto directory : {"types", "functions", "globals", "sdk"})
        EXPECT_TRUE(std::filesystem::is_directory(generated_root / directory)) << directory;
    const auto canonical_builtins_path = generated_root / "types" / "builtins.h";
    ASSERT_TRUE(std::filesystem::is_regular_file(canonical_builtins_path));
    std::ifstream canonical_builtins_header{canonical_builtins_path, std::ios::binary};
    ASSERT_TRUE(canonical_builtins_header.is_open());
    std::string canonical_builtins_text{std::istreambuf_iterator<char>{canonical_builtins_header},
                                        std::istreambuf_iterator<char>{}};
    canonical_builtins_header.close();
    const auto canonical_int4 = migration_service.handle("type/get", object({{"typeId", "type.int4"}}));
    const auto canonical_uint4 = migration_service.handle("type/get", object({{"typeId", "type.uint4"}}));
    const auto canonical_int4_name = canonical_int4.at("name").string();
    const auto canonical_uint4_name = canonical_uint4.at("name").string();
    EXPECT_NE(canonical_builtins_text.find("using " + canonical_int4_name + " ="), std::string::npos)
        << "The generated built-ins header must use the current persisted ReCode integer alias "
        << canonical_int4_name;
    EXPECT_NE(canonical_builtins_text.find("using float4 = float;"), std::string::npos)
        << "The generated built-ins header must own the canonical Ghidra floating-point alias";
    const std::array canonical_integer_builtins{
        std::pair<std::string_view, std::string_view>{"type.int1", "int1"},
        std::pair<std::string_view, std::string_view>{"type.int2", "int2"},
        std::pair<std::string_view, std::string_view>{"type.int4", "int4"},
        std::pair<std::string_view, std::string_view>{"type.int8", "int8"},
        std::pair<std::string_view, std::string_view>{"type.uint1", "uint1"},
        std::pair<std::string_view, std::string_view>{"type.uint2", "uint2"},
        std::pair<std::string_view, std::string_view>{"type.uint4", "uint4"},
        std::pair<std::string_view, std::string_view>{"type.uint8", "uint8"},
    };
    for (const auto& [type_id, expected_name] : canonical_integer_builtins) {
        const auto builtin = migration_service.handle("type/get", object({{"typeId", std::string{type_id}}}));
        ASSERT_TRUE(builtin.is_object()) << "Missing canonical ReCode built-in " << type_id;
        EXPECT_EQ(builtin.at("name").string(), expected_name)
            << "Repeated GZF state events must not rename canonical built-in " << type_id;
        EXPECT_NE(canonical_builtins_text.find("using " + std::string{expected_name} + " ="), std::string::npos)
            << "The generated built-ins header must preserve alias " << expected_name;
    }
    std::string imported_type_header_text;
    for (const auto& entry : std::filesystem::recursive_directory_iterator(generated_root / "types" / "ghidra")) {
        if (!entry.is_regular_file() || entry.path().extension() != ".h")
            continue;
        std::ifstream imported_type_header{entry.path(), std::ios::binary};
        ASSERT_TRUE(imported_type_header.is_open()) << entry.path().string();
        imported_type_header_text.append(std::istreambuf_iterator<char>{imported_type_header},
                                         std::istreambuf_iterator<char>{});
        imported_type_header_text.push_back('\n');
    }
    for (const auto name : {"int1", "int2", "int4", "int8", "uint1", "uint2", "uint4", "uint8",
                            "float4", "float8"})
        EXPECT_EQ(imported_type_header_text.find(std::string{"using "} + name + "_1 ="), std::string::npos)
            << "An imported Ghidra header must reuse the ReCode scalar alias without a duplicate: " << name;
    EXPECT_FALSE(std::filesystem::exists(generated_root / "globals" / "default.h"))
        << "Globals are included from their declaration-owner files; no root umbrella is generated";
    std::string generated_global_definitions_text;
    for (const auto& entry : std::filesystem::recursive_directory_iterator(generated_root / "globals")) {
        if (!entry.is_regular_file() || entry.path().extension() != ".cpp")
            continue;
        std::ifstream generated_global_definitions_file{entry.path(), std::ios::binary};
        ASSERT_TRUE(generated_global_definitions_file.is_open()) << entry.path().string();
        generated_global_definitions_text.append(std::istreambuf_iterator<char>{generated_global_definitions_file},
                                                 std::istreambuf_iterator<char>{});
        generated_global_definitions_text.push_back('\n');
    }
    EXPECT_NE(generated_global_definitions_text.find("// <recode-global id=\""), std::string::npos)
        << generated_global_definitions_text;
    EXPECT_EQ(generated_global_definitions_text.find("__imp_"), std::string::npos)
        << "PE import-address cells must not acquire generated global definitions";
    std::string generated_global_text;
    std::size_t generated_global_shard_count{};
    std::size_t nested_global_shard_count{};
    std::set<std::string> global_sections;
    for (const auto& entry : std::filesystem::recursive_directory_iterator(generated_root / "globals")) {
        if (!entry.is_regular_file() || entry.path().extension() != ".h")
            continue;
        std::ifstream generated_global_header{entry.path(), std::ios::binary};
        ASSERT_TRUE(generated_global_header.is_open()) << entry.path().string();
        generated_global_text.append(std::istreambuf_iterator<char>{generated_global_header},
                                     std::istreambuf_iterator<char>{});
        generated_global_text.push_back('\n');
        ++generated_global_shard_count;
        const auto relative = std::filesystem::relative(entry.path(), generated_root / "globals");
        if (std::distance(relative.begin(), relative.end()) >= 3) {
            ++nested_global_shard_count;
            global_sections.emplace(relative.begin()->string());
        }
        generated_global_header.close();
    }
    EXPECT_GT(generated_global_shard_count, 0U);
    EXPECT_EQ(generated_global_text.find("__imp_"), std::string::npos)
        << "PE import-address cells must not remain in generated global declarations";
    EXPECT_GT(nested_global_shard_count, 0U)
        << "The migrated globals must be materialized below PE-section and namespace folders";
    EXPECT_FALSE(global_sections.empty()) << "Nested global declarations must retain their PE section folder";
    EXPECT_NE(generated_global_text.find("extern "), std::string::npos)
        << "Generated global headers declare storage that is defined in companion source files";
    EXPECT_NE(generated_global_text.find(canonical_uint4_name + " engine_state"), std::string::npos)
        << "A Ghidra LABEL attached to a saved Data row must materialize as a typed project global";
    EXPECT_EQ(generated_global_text.find("extern uint1 _guard_dispatch_icall;"), std::string::npos)
        << "A data-symbol classification at a function entry must not emit an overlapping global declaration";
    EXPECT_EQ(generated_global_text.find("extern uint8 check_icall;"), std::string::npos)
        << "A label at a function entry must not be materialized as a global beside the function definition";
    auto global_projection = storage::SqliteConnection::open_readonly(
        project_root / ".recode" / "runtime" / "projection.sqlite");
    ASSERT_TRUE(global_projection.has_value())
        << (global_projection ? "" : global_projection.error().message);
    const auto suffixed_globals = (*global_projection)->query_text_rows(
        "SELECT entity_id,name FROM global_symbol_names WHERE source_name_suffix>0 "
        "ORDER BY source_name_base,source_name_suffix LIMIT 128;");
    ASSERT_TRUE(suffixed_globals.has_value()) << (suffixed_globals ? "" : suffixed_globals.error().message);
    ASSERT_FALSE(suffixed_globals->empty())
        << "The archive fixture must exercise repeated global names";
    std::map<std::string, std::string, std::less<>> suffixed_names_by_id;
    for (const auto& row : *suffixed_globals) {
        ASSERT_EQ(row.size(), 2U);
        suffixed_names_by_id.emplace(row[0], row[1]);
    }
    std::size_t materialized_suffixed_global_count{};
    std::istringstream suffixed_global_lines{generated_global_text};
    constexpr std::string_view global_marker_prefix{"// <recode-global id=\""};
    constexpr std::string_view global_marker_suffix{"\">"};
    for (std::string line; std::getline(suffixed_global_lines, line);) {
        const auto marker = line.find(global_marker_prefix);
        if (marker == std::string::npos)
            continue;
        const auto id_start = marker + global_marker_prefix.size();
        const auto id_end = line.find(global_marker_suffix, id_start);
        if (id_end == std::string::npos)
            continue;
        const auto selected = suffixed_names_by_id.find(line.substr(id_start, id_end - id_start));
        if (selected == suffixed_names_by_id.end())
            continue;
        ++materialized_suffixed_global_count;
        EXPECT_NE(generated_global_text.find(selected->second), std::string::npos)
            << "A materialized canonical global must use its Global Search name: " << selected->second;
    }
    EXPECT_GT(materialized_suffixed_global_count, 0U)
        << "At least one collision-suffixed canonical global should be materialized";
    std::size_t engine_state_declaration_count{};
    std::string engine_state_declaration;
    std::istringstream global_header_lines{generated_global_text};
    for (std::string line; std::getline(global_header_lines, line);) {
        if (line.find("extern ") == std::string::npos ||
            line.find(canonical_uint4_name + " engine_state") == std::string::npos)
            continue;
        ++engine_state_declaration_count;
        engine_state_declaration = std::move(line);
    }
    EXPECT_EQ(engine_state_declaration_count, 1U)
        << "One imported Ghidra global identity must produce one generated declaration";
    EXPECT_NE(engine_state_declaration.find(canonical_uint4_name + " engine_state"), std::string::npos)
        << "The generated declaration must use ReCode's canonical built-in type " << canonical_uint4_name << ": "
        << engine_state_declaration;
    std::size_t disable_flags_declaration_count{};
    std::string disable_flags_declaration;
    std::istringstream disable_flags_header_lines{generated_global_text};
    for (std::string line; std::getline(disable_flags_header_lines, line);) {
        if (line.find("extern ") == std::string::npos || line.find("disableFlags") == std::string::npos)
            continue;
        ++disable_flags_declaration_count;
        disable_flags_declaration = std::move(line);
    }
    EXPECT_EQ(disable_flags_declaration_count, 1U)
        << "The demangled primary and decorated alias at one GZF address must produce one global declaration";
    EXPECT_NE(disable_flags_declaration.find("disableFlags"), std::string::npos)
        << "The primary Ghidra symbol must supply the generated C++ name";
    EXPECT_EQ(generated_global_text.find("_disableFlags_UnDecorator_0KA"), std::string::npos)
        << "A decorated alias must not be emitted as a second variable";
    EXPECT_NE(generated_global_text.find("engine_banner"), std::string::npos)
        << "String-backed storage must remain declared when generated code refers to it";
    const auto global_header_manifest_path = project_root / ".recode" / "runtime" / "generated-global-header.json";
    std::ifstream generated_global_manifest_file{global_header_manifest_path, std::ios::binary};
    ASSERT_TRUE(generated_global_manifest_file.is_open());
    const auto generated_global_manifest = JsonValue::parse(
        std::string{std::istreambuf_iterator<char>{generated_global_manifest_file}, std::istreambuf_iterator<char>{}});
    generated_global_manifest_file.close();
    EXPECT_EQ(generated_global_manifest.at("schemaVersion").integer(), 15);
    const auto c_exit_declaration_position = generated_global_text.find("exit_complete");
    ASSERT_NE(c_exit_declaration_position, std::string::npos) << generated_global_text;
    const auto c_exit_declaration_line_start = generated_global_text.rfind('\n', c_exit_declaration_position);
    const auto c_exit_declaration_line_end = generated_global_text.find('\n', c_exit_declaration_position);
    const auto c_exit_declaration_line = generated_global_text.substr(
        c_exit_declaration_line_start == std::string::npos ? 0U : c_exit_declaration_line_start + 1U,
        (c_exit_declaration_line_end == std::string::npos ? generated_global_text.size()
                                                          : c_exit_declaration_line_end) -
            (c_exit_declaration_line_start == std::string::npos ? 0U : c_exit_declaration_line_start + 1U));
    EXPECT_EQ(generated_global_text.find("namespace c {"), std::string::npos)
        << "A one-off `c_` global must not manufacture a namespace";
    EXPECT_NE(c_exit_declaration_line.find("bool"), std::string::npos) << c_exit_declaration_line;
    EXPECT_EQ(generated_global_text.find("ghidra.type.18446744073709551615"), std::string::npos)
        << "Ghidra's NULL_DATATYPE_ID must render as ReCode's canonical void type";
    EXPECT_TRUE(std::filesystem::is_regular_file(generated_root / "sdk" / "patch" / "VERSION"));
    EXPECT_TRUE(std::filesystem::is_regular_file(generated_root / "build" / "CMakeLists.txt"));
    EXPECT_TRUE(std::filesystem::is_regular_file(
        generated_root / "types" / "ghidra" / "engine" / "engine.h"));
    const auto initial_source_generation = migration_service.handle("source/tree/status", object({}));
    EXPECT_LE(initial_source_generation.at("totalFunctions").integer(), counts.at("function").integer())
        << "Deferred source progress must never exceed imported function records";
    EXPECT_TRUE(initial_source_generation.at("errors").array().empty())
        << initial_source_generation.stringify();
    std::size_t materialized_type_headers{};
    for (const auto& entry : std::filesystem::recursive_directory_iterator(generated_root / "types"))
        if (entry.is_regular_file() && entry.path().extension() == ".h") {
            ++materialized_type_headers;
            EXPECT_LT(entry.path().wstring().size(), 260U)
                << "Generated type-header paths must fit the default Windows path limit: " << entry.path().string();
        }
    EXPECT_GT(materialized_type_headers, 0U);
    EXPECT_LT(materialized_type_headers, 4'842U)
        << "Ghidra category groups must keep generated headers below the individual type count";

    const auto workspace_metadata =
        migration_service.handle("workspace/load", object({{"functionLimit", std::int64_t{0}}}));
    EXPECT_EQ(workspace_metadata.at("image").at("preferredImageBase").string(), "0x140000000")
        << "GZF-imported PE virtual addresses must retain the executable's ImageBase for RVA consumers";
    const auto workspace_tree = migration_service.handle("workspace/initialize", object({}));
    EXPECT_EQ(workspace_tree.at("rootRelativePath").string(), "recode");
    EXPECT_FALSE(workspace_tree.at("generationPending").boolean());
    EXPECT_LE(workspace_tree.at("generation").at("totalFunctions").integer(), counts.at("function").integer())
        << "Deferred source progress must remain bounded while dependency-index coverage catches up";
    EXPECT_TRUE(workspace_tree.at("files").array().empty())
        << "A project with more than 4,096 imported type descriptors must keep workspace initialization bounded";
    EXPECT_TRUE(std::filesystem::is_regular_file(
        generated_root / "types" / "ghidra" / "engine" / "engine.h"));

    const auto metadata_directory = project_root / ".recode" / "runtime";
    const auto log_path = metadata_directory / "events.log";
    const auto projection_path = metadata_directory / "projection.sqlite";
    ASSERT_TRUE(std::filesystem::is_regular_file(log_path));
    ASSERT_TRUE(std::filesystem::is_regular_file(projection_path));
    EXPECT_GE(std::filesystem::file_size(log_path),
              static_cast<std::uintmax_t>(imported.at("storage").at("eventsLogBytes").integer()))
        << "Project activation may append events after migration captures its storage metrics";
    EXPECT_GT(imported.at("storage").at("eventsLogBytes").integer(), 0);
    EXPECT_GT(imported.at("storage").at("snapshotBytes").integer(), 0);
    EXPECT_EQ(imported.at("storage").at("snapshotStoredBytes").integer(), 0)
        << "The normalized migration snapshot is temporary and must not be retained as a project object";
    EXPECT_GT(imported.at("storage").at("projectionBytes").integer(), 0);
    EXPECT_GT(imported.at("storage").at("objectStoreBytes").integer(), 0);
    EXPECT_GT(imported.at("storage").at("projectBytes").integer(), 0);

    const auto database = storage::SqliteConnection::open_readonly(projection_path);
    ASSERT_TRUE(database.has_value()) << (database ? "" : database.error().message);
    const std::array<std::string, 1U> project_id{imported.at("project").at("id").string()};
    const auto migration_tables = (*database)->scalar_u64(
        "SELECT COUNT(*) FROM sqlite_master WHERE type='table' AND name IN "
        "('migration_entities','migration_imports');");
    ASSERT_TRUE(migration_tables.has_value()) << (migration_tables ? "" : migration_tables.error().message);
    EXPECT_EQ(*migration_tables, 0U);
    const auto committed_functions = (*database)->scalar_u64("SELECT COUNT(*) FROM functions;");
    ASSERT_TRUE(committed_functions.has_value()) << (committed_functions ? "" : committed_functions.error().message);
    EXPECT_GE(*committed_functions, static_cast<std::uint64_t>(counts.at("function").integer()));
    const auto committed_types = (*database)->scalar_u64("SELECT COUNT(*) FROM data_types;");
    ASSERT_TRUE(committed_types.has_value()) << (committed_types ? "" : committed_types.error().message);
    const auto committed_imported_types =
        (*database)->scalar_u64("SELECT COUNT(*) FROM data_types WHERE entity_id LIKE 'ghidra.type.%' OR entity_id='type.void';");
    ASSERT_TRUE(committed_imported_types.has_value())
        << (committed_imported_types ? "" : committed_imported_types.error().message);
    const auto committed_builtin_types =
        (*database)->scalar_u64("SELECT COUNT(*) FROM data_types WHERE entity_id LIKE 'type.%';");
    ASSERT_TRUE(committed_builtin_types.has_value())
        << (committed_builtin_types ? "" : committed_builtin_types.error().message);
    const auto source_data_type_count = static_cast<std::uint64_t>(counts.at("data_type").integer());
    ASSERT_LE(*committed_imported_types, source_data_type_count);
    const auto canonicalized_builtin_alias_count = source_data_type_count - *committed_imported_types;
    EXPECT_GT(canonicalized_builtin_alias_count, 0U)
        << "Ghidra scalar aliases must reuse the canonical ReCode built-in identities";
    EXPECT_LT(canonicalized_builtin_alias_count, 32U)
        << "Only the bounded built-in scalar aliases should collapse; user-defined types retain their identities";
    ASSERT_GT(*committed_builtin_types, 0U);
    const auto canonical_type_count = *committed_types;
    const auto committed_instructions = (*database)->scalar_u64(
        "SELECT COALESCE(SUM(entry_count),0) FROM listing_chunk_scopes WHERE project_id=?;", project_id);
    ASSERT_TRUE(committed_instructions.has_value())
        << (committed_instructions ? "" : committed_instructions.error().message);
    EXPECT_GE(*committed_instructions, static_cast<std::uint64_t>(counts.at("instruction").integer()));
    const auto named_functions = (*database)->scalar_u64("SELECT COUNT(*) FROM functions WHERE name<>'';");
    ASSERT_TRUE(named_functions.has_value()) << (named_functions ? "" : named_functions.error().message);
    EXPECT_EQ(*named_functions, *committed_functions);
    const auto committed_string_objects =
        (*database)->scalar_u64("SELECT COUNT(*) FROM data_objects WHERE string_value=1;");
    ASSERT_TRUE(committed_string_objects.has_value())
        << (committed_string_objects ? "" : committed_string_objects.error().message);
    EXPECT_GT(*committed_string_objects, 0U);
    const auto workspace = migration_service.handle("workspace/load", object({}));
    ASSERT_EQ(workspace.at("functions").array().size(), *committed_functions) << workspace.stringify();
    // Simulate completed function-generation caches occupying the normal interactive share. Section metadata is a
    // bounded, one-shot read and must still use the reserved transient capacity without retaining another scope.
    auto shared_cache_budget = storage::shared_runtime_cache_budget();
    std::vector<storage::CacheBudgetLease> cache_pressure_leases;
    constexpr std::uint64_t listing_info_pressure_target{225ULL * 1024ULL * 1024ULL};
    constexpr std::array cache_pressure_categories{
        storage::CacheCategory::generated_artifacts,
        storage::CacheCategory::decoded_instructions,
        storage::CacheCategory::generated_global_symbols,
        storage::CacheCategory::source_file_bytes,
        storage::CacheCategory::function_summaries,
        storage::CacheCategory::reference_pages,
        storage::CacheCategory::graph_artifacts};
    for (const auto category : cache_pressure_categories) {
        const auto before = shared_cache_budget->snapshot();
        if (before.total.resident_bytes >= listing_info_pressure_target)
            break;
        const auto category_index = static_cast<std::size_t>(category);
        const auto category_limit = shared_cache_budget->limits().category_limits[category_index].resident_bytes;
        const auto category_current = before.by_category[category_index].resident_bytes;
        const auto category_headroom = category_limit > category_current ? category_limit - category_current : 0U;
        const auto requested = (std::min)(listing_info_pressure_target - before.total.resident_bytes,
                                          category_headroom);
        if (requested == 0U)
            continue;
        auto pressure = shared_cache_budget->try_reserve(
            category, storage::CacheFootprint{requested, 0U, 0U}, storage::CacheAccessPattern::bounded_transient);
        if (pressure)
            cache_pressure_leases.push_back(std::move(*pressure));
    }
    EXPECT_GE(shared_cache_budget->snapshot().total.resident_bytes, listing_info_pressure_target)
        << "The fixture must reach the cache pressure that distinguishes retained interactive admission from a "
           "bounded transient Listing read";
    const auto migrated_listing_info = migration_service.handle(
        "listing/info", object({{"imageId", workspace.at("image").at("imageId")}}));
    cache_pressure_leases.clear();
    EXPECT_GT(migrated_listing_info.at("entryCount").integer(), 11'178)
        << "Imported instruction chunks must be visible without adding a PE memory map";
    const auto migrated_function_position = migration_service.handle(
        "listing/resolvePosition", object({{"imageId", workspace.at("image").at("imageId")},
                                           {"address", "0x140001000"}}));
    // Resolve selects the entry instruction for source navigation; the UI loads a centered window that also includes
    // the function header immediately above that instruction.
    const auto listing_window_start =
        std::max<std::int64_t>(0, migrated_function_position.at("position").integer() - 4);
    const auto migrated_function_listing = migration_service.handle(
        "listing/range", object({{"imageId", workspace.at("image").at("imageId")},
                                  {"startPosition", listing_window_start}, {"count", std::int64_t{12}}}));
    bool found_migrated_instruction{};
    bool found_migrated_function_header{};
    for (const auto& entry : migrated_function_listing.at("entries").array()) {
        if (entry.at("kind").string() == "instruction" && entry.at("address").string() == "0x140001000")
            found_migrated_instruction = true;
        if (entry.at("kind").string() == "function-header" && entry.at("function").at("name").string() ==
                                                                  "filler_engine_a")
            found_migrated_function_header = true;
    }
    EXPECT_TRUE(found_migrated_instruction) << migrated_function_listing.stringify();
    EXPECT_TRUE(found_migrated_function_header) << migrated_function_listing.stringify();

    // Imported Listing types must use the complete source declarator and nested function-pointer signatures rather
    // than exposing raw Ghidra manager IDs or stopping at a pointer's base type.
    const auto c_exit_search = migration_service.handle(
        "search/global", object({{"query", "exit_complete"}, {"filter", "globals"},
                                 {"requestId", "migration-c-exit-global-navigation"}}));
    const auto c_exit_global = std::ranges::find_if(
        c_exit_search.at("results").array(), [](const auto& result) {
            return result.at("name").string() == "c_exit_complete";
        });
    ASSERT_NE(c_exit_global, c_exit_search.at("results").array().end()) << c_exit_search.stringify();
    const auto c_exit_memory_rows = (*global_projection)->query_text_rows(
        "SELECT entity_id,space,CAST(start_address AS TEXT),CAST(end_address AS TEXT),initialized,"
        "content_object_id,content_object_namespace,CAST(content_object_byte_length AS TEXT) "
        "FROM memory_regions WHERE start_address<=0x140017AF8 AND end_address>=0x140017AF8;");
    ASSERT_TRUE(c_exit_memory_rows.has_value())
        << (c_exit_memory_rows ? "" : c_exit_memory_rows.error().message);
    ASSERT_EQ(c_exit_memory_rows->size(), 1U) << testing::PrintToString(*c_exit_memory_rows);
    ASSERT_EQ(c_exit_memory_rows->front().size(), 8U);
    EXPECT_EQ(c_exit_memory_rows->front()[4], "1") << testing::PrintToString(c_exit_memory_rows->front());
    EXPECT_EQ(c_exit_memory_rows->front()[6], "project-memory")
        << testing::PrintToString(c_exit_memory_rows->front());
    const auto ctrlc_memory_rows = (*global_projection)->query_text_rows(
        "SELECT entity_id,space,CAST(start_address AS TEXT),CAST(end_address AS TEXT),initialized,"
        "content_object_id,content_object_namespace,CAST(content_object_byte_length AS TEXT) "
        "FROM memory_regions WHERE start_address<=0x140017B00 AND end_address>=0x140017B00;");
    ASSERT_TRUE(ctrlc_memory_rows.has_value())
        << (ctrlc_memory_rows ? "" : ctrlc_memory_rows.error().message);
    ASSERT_EQ(ctrlc_memory_rows->size(), 1U) << testing::PrintToString(*ctrlc_memory_rows);
    ASSERT_EQ(ctrlc_memory_rows->front().size(), 8U);
    EXPECT_EQ(ctrlc_memory_rows->front()[4], "1") << testing::PrintToString(ctrlc_memory_rows->front());
    EXPECT_EQ(ctrlc_memory_rows->front()[6], "project-memory")
        << testing::PrintToString(ctrlc_memory_rows->front());
    const auto c_exit_position = migration_service.handle(
        "listing/resolvePosition", object({{"imageId", workspace.at("image").at("imageId")},
                                            {"address", "0x140017AF8"}}));
    const auto c_exit_listing = migration_service.handle(
        "listing/range", object({{"imageId", workspace.at("image").at("imageId")},
                                  {"startPosition", c_exit_position.at("position").integer()},
                                  {"count", std::int64_t{1}}}));
    const auto c_exit_entry = std::ranges::find_if(c_exit_listing.at("entries").array(), [](const auto& entry) {
        return entry.at("address").string() == "0x140017AF8";
    });
    ASSERT_NE(c_exit_entry, c_exit_listing.at("entries").array().end()) << c_exit_listing.stringify();
    ASSERT_NE(c_exit_entry->find("dataTypeName"), nullptr) << c_exit_entry->stringify();
    const auto c_exit_type_detail = migration_service.handle(
        "type/get", object({{"typeId", c_exit_entry->at("dataTypeId").string()}}));
    EXPECT_EQ(c_exit_type_detail.at("name").string(), "bool") << c_exit_type_detail.stringify();
    EXPECT_EQ(c_exit_entry->at("dataTypeName").string(), "bool") << c_exit_entry->stringify();
    ASSERT_NE(c_exit_entry->find("symbolName"), nullptr) << c_exit_entry->stringify();
    EXPECT_EQ(c_exit_entry->at("symbolName").string(), "c_exit_complete") << c_exit_entry->stringify();
    ASSERT_NE(c_exit_entry->find("globalId"), nullptr) << c_exit_entry->stringify();
    EXPECT_EQ(c_exit_entry->at("globalId").string(), c_exit_global->at("id").string())
        << c_exit_entry->stringify();
    EXPECT_EQ(c_exit_entry->at("value").string(), "false") << c_exit_entry->stringify();

    const auto ctrlc_position = migration_service.handle(
        "listing/resolvePosition", object({{"imageId", workspace.at("image").at("imageId")},
                                            {"address", "0x140017B00"}}));
    const auto ctrlc_listing = migration_service.handle(
        "listing/range", object({{"imageId", workspace.at("image").at("imageId")},
                                  {"startPosition", ctrlc_position.at("position").integer()},
                                  {"count", std::int64_t{1}}}));
    const auto ctrlc_entry = std::ranges::find_if(ctrlc_listing.at("entries").array(), [](const auto& entry) {
        return entry.at("address").string() == "0x140017B00";
    });
    ASSERT_NE(ctrlc_entry, ctrlc_listing.at("entries").array().end()) << ctrlc_listing.stringify();
    ASSERT_NE(ctrlc_entry->find("dataTypeName"), nullptr) << ctrlc_entry->stringify();
    const auto& ctrlc_type_name = ctrlc_entry->at("dataTypeName").string();
    EXPECT_EQ(ctrlc_type_name.find("ghidra.type."), std::string::npos) << ctrlc_entry->stringify();
    const auto* ctrlc_fields = ctrlc_entry->find("children");
    ASSERT_NE(ctrlc_fields, nullptr) << ctrlc_entry->stringify();
    ASSERT_TRUE(ctrlc_fields->is_array()) << ctrlc_entry->stringify();
    ASSERT_FALSE(ctrlc_fields->array().empty()) << ctrlc_entry->stringify();
    const auto& function_pointer_type_name = ctrlc_fields->array().front().at("typeName").string();
    EXPECT_EQ(function_pointer_type_name.find("ghidra.type."), std::string::npos)
        << "The nested field must display its type instead of its stable identity";
    EXPECT_NE(function_pointer_type_name.find('*'), std::string::npos)
        << "Function-pointer field type must include its pointer declarator: " << ctrlc_entry->stringify();
    EXPECT_NE(function_pointer_type_name.find("(__cdecl"), std::string::npos)
        << "Function-pointer field type must include its calling convention: " << ctrlc_entry->stringify();
    EXPECT_NE(function_pointer_type_name.find("(" + canonical_int4_name + ")"), std::string::npos)
        << "Function-pointer field type must include its complete parameter signature: " << ctrlc_entry->stringify();
    const auto& nested_function_pointer = ctrlc_fields->array().front();
    ASSERT_NE(nested_function_pointer.find("children"), nullptr) << ctrlc_entry->stringify();
    ASSERT_EQ(nested_function_pointer.at("children").array().size(), 1U) << ctrlc_entry->stringify();
    const auto& nested_function_pointer_element = nested_function_pointer.at("children").array().front();
    EXPECT_EQ(nested_function_pointer_element.at("bytes").string(), "00 00 00 00 00 00 00 00")
        << "This archive's function-pointer slot is null-initialized, so it has no destination to navigate to: "
        << ctrlc_entry->stringify();
    EXPECT_EQ(nested_function_pointer_element.find("dataReferenceTarget"), nullptr) << ctrlc_entry->stringify();
    const auto ctrlc_declaration_position = generated_global_text.find("ctrlc_action");
    ASSERT_NE(ctrlc_declaration_position, std::string::npos) << generated_global_text;
    const auto ctrlc_declaration_line_start = generated_global_text.rfind('\n', ctrlc_declaration_position);
    const auto ctrlc_declaration_line_end = generated_global_text.find('\n', ctrlc_declaration_position);
    auto ctrlc_declaration_line = generated_global_text.substr(
        ctrlc_declaration_line_start == std::string::npos ? 0U : ctrlc_declaration_line_start + 1U,
        (ctrlc_declaration_line_end == std::string::npos ? generated_global_text.size()
                                                         : ctrlc_declaration_line_end) -
            (ctrlc_declaration_line_start == std::string::npos ? 0U : ctrlc_declaration_line_start + 1U));
    const auto ctrlc_name_in_declaration = ctrlc_declaration_line.find("ctrlc_action");
    ASSERT_NE(ctrlc_name_in_declaration, std::string::npos) << ctrlc_declaration_line;
    ASSERT_TRUE(ctrlc_declaration_line.starts_with("extern ")) << ctrlc_declaration_line;
    auto ctrlc_type_spelling = ctrlc_declaration_line.substr(0U, ctrlc_name_in_declaration);
    while (!ctrlc_type_spelling.empty() &&
           (ctrlc_type_spelling.back() == ' ' || ctrlc_type_spelling.back() == '\t'))
        ctrlc_type_spelling.pop_back();
    ctrlc_type_spelling.erase(0U, std::string_view{"extern "}.size());
    EXPECT_EQ(ctrlc_type_name, ctrlc_type_spelling)
        << "Listing must show the same full type spelling as the generated global declaration";

    for (const auto& function : workspace.at("functions").array()) {
        EXPECT_FALSE(function.at("name").string().empty()) << function.stringify();
        EXPECT_FALSE(function.at("entry").string().empty()) << function.stringify();
    }
    // Migrated type descriptors must enter the same typed RPC surface as analyzer-created types, including the C
    // spelling used by generated source instead of leaking Ghidra's raw manager identity into declarations.
    JsonValue imported_types{JsonValue::Array{}};
    std::size_t imported_type_page_count{};
    for (std::size_t offset{};;) {
        const auto page = migration_service.handle(
            "types/get", object({{"offset", static_cast<std::int64_t>(offset)}, {"limit", std::int64_t{64}}}));
        ASSERT_LE(page.array().size(), 64U);
        for (const auto& type : page.array())
            imported_types.array().push_back(type);
        ++imported_type_page_count;
        if (page.array().size() < 64U)
            break;
        offset += page.array().size();
    }
    EXPECT_EQ(imported_types.array().size(), canonical_type_count);
    if (canonical_type_count > 64U)
        EXPECT_GT(imported_type_page_count, 1U)
            << "The migration fixture exercises stable bounded paging across its complete imported type catalog";
    // The archived Ghidra reports use the pre-normalization spelling when a datatype collides with a child
    // namespace or another entity. Keep semantic report comparisons independent of the persisted `_`, `_2` names;
    // tests above and below still assert the emitted names against the current SQLite entity records.
    std::unordered_set<std::string> collision_type_bases;
    for (const auto& type : imported_types.array()) {
        const auto& name = type.at("name").string();
        const auto separator = name.rfind('_');
        if (separator == std::string::npos || separator == 0U)
            continue;
        const auto suffix = std::string_view{name}.substr(separator + 1U);
        if (suffix.empty() || std::ranges::all_of(suffix, [](unsigned char value) {
                return std::isdigit(value) != 0;
            }))
            collision_type_bases.insert(name.substr(0U, separator));
    }
    EXPECT_TRUE(std::ranges::any_of(imported_types.array(), [](const auto& type) {
        return type.at("id").string() == "ghidra.type.127";
    })) << "Listing referenced a Ghidra type ID absent from the migrated datatype catalog";
    EXPECT_TRUE(std::ranges::any_of(imported_types.array(), [](const auto& type) {
        return type.at("id").string() == "ghidra.type.72057594037928062";
    })) << "Listing referenced a Ghidra function-pointer type ID absent from the migrated datatype catalog";
    EXPECT_FALSE(std::ranges::any_of(imported_types.array(), [](const auto& type) {
        return type.at("id").string() == "ghidra.type.18446744073709551615";
    })) << "The reserved unsigned -1 sentinel must not enter the migrated datatype catalog";
    const auto imported_void_summary = std::ranges::find_if(imported_types.array(), [](const auto& type) {
        return type.at("id").string() == "type.void" && type.at("name").string() == "void_t";
    });
    ASSERT_NE(imported_void_summary, imported_types.array().end())
        << "The canonical void type must be present in the same imported type catalog exposed to clients";
    const auto imported_void = migration_service.handle("type/get", object({{"typeId", "type.void"}}));
    EXPECT_EQ(imported_void.at("name").string(), "void_t");
    EXPECT_EQ(imported_void.at("kind").string(), "primitive");
    std::vector<JsonValue> imported_source_file_summaries;
    std::optional<std::string> after_imported_source_file_path;
    std::size_t imported_source_file_page_count{};
    do {
        auto search_params = object({{"pathPrefix", "types/ghidra/"}, {"kind", "header"},
                                     {"limit", std::int64_t{100}}});
        if (after_imported_source_file_path)
            search_params.object().emplace("afterPath", *after_imported_source_file_path);
        const auto imported_source_files = migration_service.handle("source/file/search", search_params);
        for (const auto& file : imported_source_files.at("files").array())
            imported_source_file_summaries.push_back(file);
        ++imported_source_file_page_count;
        ASSERT_LT(imported_source_file_page_count, 1000U)
            << "The imported header catalog must remain traversable with bounded file pages";
        if (!imported_source_files.at("hasMore").boolean())
            break;
        after_imported_source_file_path = imported_source_files.at("nextAfterPath").string();
        ASSERT_FALSE(after_imported_source_file_path->empty());
    } while (true);
    EXPECT_LT(imported_source_file_summaries.size(), imported_types.array().size());
    std::size_t generated_type_header_count{};
    std::size_t type_name_derived_header_count{};
    const auto generated_types_root = project_root / "recode" / "types" / "ghidra";
    for (const auto& entry : std::filesystem::recursive_directory_iterator(generated_types_root)) {
        if (!entry.is_regular_file() || entry.path().extension() != ".h")
            continue;
        ++generated_type_header_count;
        if (entry.path().filename().string().starts_with("ghidra_type_"))
            ++type_name_derived_header_count;
    }
    EXPECT_LT(generated_type_header_count, imported_types.array().size());
    EXPECT_LT(generated_type_header_count * 5U, imported_types.array().size())
        << "A Ghidra category import must group related types instead of approaching one file per type";
    EXPECT_EQ(type_name_derived_header_count, 0U);
    const auto winnt_header_path =
        generated_root / "types" / "ghidra" / "winnt" / "winnt.h";
    ASSERT_TRUE(std::filesystem::is_regular_file(winnt_header_path));
    std::ifstream winnt_header{winnt_header_path};
    ASSERT_TRUE(winnt_header.is_open());
    const std::string winnt_header_text{std::istreambuf_iterator<char>{winnt_header},
                                        std::istreambuf_iterator<char>{}};
    winnt_header.close();
    EXPECT_NE(winnt_header_text.find("LPCSTR"), std::string::npos);
    EXPECT_NE(winnt_header_text.find("WCHAR"), std::string::npos);
    const auto imported_ghidra_header = std::ranges::find_if(
        imported_source_file_summaries, [](const auto& file) {
            return file.at("relativePath").string() == "types/ghidra/engine/engine.h";
        });
    ASSERT_NE(imported_ghidra_header, imported_source_file_summaries.end());
    const auto imported_ghidra_layout = migration_service.handle(
        "source/file/get", object({{"fileId", imported_ghidra_header->at("fileId")}}));
    EXPECT_TRUE(imported_ghidra_layout.at("readonly").boolean());
    const auto imported_ghidra_type_members = std::ranges::count_if(
        imported_ghidra_layout.at("members").array(), [](const auto& member) {
            return member.at("entityKind").string() == "type";
        });
    ASSERT_GT(imported_ghidra_type_members, 1U)
        << "All types from a Ghidra category should share the same generic source file";
    EXPECT_TRUE(std::ranges::any_of(imported_ghidra_layout.at("members").array(), [](const auto& member) {
        return member.at("entityKind").string() == "type" &&
               member.at("entityId").string() == "ghidra.type.72057594037927958";
    }));
    const auto migrated_ped = std::ranges::find_if(imported_types.array(), [](const auto& type) {
        return type.at("name").string() == "Ped_" && type.at("namespaceName").string() == "engine";
    });
    ASSERT_NE(migrated_ped, imported_types.array().end()) << imported_types.stringify();
    const auto migrated_ped_detail =
        migration_service.handle("type/get", object({{"typeId", migrated_ped->at("id")}}));
    const auto migrated_health = std::ranges::find_if(
        migrated_ped_detail.at("fields").array(), [](const auto& field) {
            return field.at("name").string() == "health";
        });
    ASSERT_NE(migrated_health, migrated_ped_detail.at("fields").array().end())
        << migrated_ped_detail.stringify();
    const auto migrated_engine_header_path = imported_ghidra_layout.at("absolutePath").string();
    std::ifstream migrated_engine_header{migrated_engine_header_path, std::ios::binary};
    ASSERT_TRUE(migrated_engine_header.is_open()) << migrated_engine_header_path;
    const std::string migrated_engine_header_text{std::istreambuf_iterator<char>{migrated_engine_header},
                                                  std::istreambuf_iterator<char>{}};
    migrated_engine_header.close();
    const auto migrated_ped_marker =
        "// <recode-type id=\"" + migrated_ped->at("id").string() + "\">";
    const auto migrated_ped_marker_position = migrated_engine_header_text.find(migrated_ped_marker);
    ASSERT_NE(migrated_ped_marker_position, std::string::npos) << migrated_ped_marker;
    const auto migrated_health_field_position = migrated_engine_header_text.find(
        canonical_int4_name + " health;", migrated_ped_marker_position);
    ASSERT_NE(migrated_health_field_position, std::string::npos) << migrated_ped_marker;
    const auto migrated_health_line_start = migrated_engine_header_text.rfind('\n', migrated_health_field_position);
    const auto migrated_health_text_start = migrated_health_line_start == std::string::npos
                                                ? 0U
                                                : migrated_health_line_start + 1U;
    const auto migrated_health_line = static_cast<std::int64_t>(std::count(
        migrated_engine_header_text.begin(),
        migrated_engine_header_text.begin() + static_cast<std::ptrdiff_t>(migrated_health_field_position), '\n'));
    auto native_migrated_engine_header_path = migrated_engine_header_path;
#ifdef _WIN32
    std::ranges::replace(native_migrated_engine_header_path, '/', '\\');
#endif
    const auto migrated_engine_source_map =
        migration_service.handle("source/map", object({{"documentPath", native_migrated_engine_header_path}}));
    const auto migrated_health_type_entry = std::ranges::find_if(
        migrated_engine_source_map.at("entries").array(), [&](const auto& entry) {
            const auto* field_id = entry.find("fieldId");
            return field_id != nullptr && field_id->string() == migrated_health->at("id").string() &&
                   entry.at("editTarget").string() == "type";
        });
    ASSERT_NE(migrated_health_type_entry, migrated_engine_source_map.at("entries").array().end())
        << migrated_engine_source_map.stringify();
    const auto migrated_health_type_position = migrated_engine_header_text.find("int4",
                                                                               migrated_health_field_position);
    ASSERT_NE(migrated_health_type_position, std::string::npos);
    EXPECT_EQ(migrated_health_type_entry->at("range").at("startLine").integer(), migrated_health_line)
        << migrated_engine_source_map.stringify();
    EXPECT_EQ(migrated_health_type_entry->at("range").at("startCharacter").integer(),
              static_cast<std::int64_t>(migrated_health_type_position - migrated_health_text_start))
        << migrated_engine_source_map.stringify();
    const auto migrated_health_type_symbol = migration_service.handle(
        "source/resolveSymbol",
        object({{"documentPath", native_migrated_engine_header_path},
                {"line", migrated_health_line},
                {"character", static_cast<std::int64_t>(migrated_health_type_position -
                                                         migrated_health_text_start)}}));
    ASSERT_FALSE(migrated_health_type_symbol.is_null())
        << "No editable Ped.health type resolved for native editor path " << native_migrated_engine_header_path;
    EXPECT_EQ(migrated_health_type_symbol.at("entityType").string(), "field");
    EXPECT_EQ(migrated_health_type_symbol.at("entityId").string(), migrated_health->at("id").string());
    EXPECT_EQ(migrated_health_type_symbol.at("editTarget").string(), "type");
    const auto migrated_health_name_position = migrated_engine_header_text.find("health", migrated_health_type_position);
    ASSERT_NE(migrated_health_name_position, std::string::npos);
    const auto migrated_health_name_symbol = migration_service.handle(
        "source/resolveSymbol",
        object({{"documentPath", native_migrated_engine_header_path},
                {"line", migrated_health_line},
                {"character", static_cast<std::int64_t>(migrated_health_name_position -
                                                         migrated_health_text_start)}}));
    ASSERT_FALSE(migrated_health_name_symbol.is_null())
        << "No editable Ped.health name resolved for native editor path " << native_migrated_engine_header_path;
    EXPECT_EQ(migrated_health_name_symbol.at("entityId").string(), migrated_health->at("id").string());
    EXPECT_EQ(migrated_health_name_symbol.at("editTarget").string(), "name");
    const auto imported_void_header = migration_service.handle(
        "source/file/get", object({{"relativePath", "types/builtins.h"}}));
    EXPECT_NE(imported_void_header.at("relativePath").string(),
              imported_ghidra_header->at("relativePath").string());
    EXPECT_EQ(imported_void_header.at("relativePath").string(), "types/builtins.h");
    EXPECT_TRUE(std::ranges::any_of(imported_void_header.at("members").array(), [](const auto& member) {
        return member.at("entityKind").string() == "type" && member.at("entityId").string() == "type.void";
    }));

    // Ghidra's FROM REFS records are expected to be queryable as native incoming references, with the original
    // instruction sources and normalized target address intact after the compact snapshot has been projected.
    const auto imported_xrefs = migration_service.handle(
        "listing/xrefs", object({{"imageId", workspace.at("image").at("imageId")},
                                 {"address", "0x140017ab4"}, {"offset", std::int64_t{0}},
                                 {"limit", std::int64_t{64}}}));
    ASSERT_GT(imported_xrefs.at("totalCount").integer(), 0);
    const auto references_engine_state_from = [&](std::string_view source) {
        return std::ranges::any_of(imported_xrefs.at("references").array(), [&](const auto& reference) {
            return reference.at("sourceAddress").string() == source &&
                   reference.at("targetAddress").string() == "0x140017AB4";
        });
    };
    EXPECT_TRUE(references_engine_state_from("0x140001000")) << imported_xrefs.stringify();
    EXPECT_TRUE(references_engine_state_from("0x140001009")) << imported_xrefs.stringify();
    // Tag new RPC calls with their stage so a native exception identifies whether search, first-use decompilation,
    // or durable reopen broke the migration workflow instead of surfacing only as an anonymous test-body exception.
    const auto checked_migration_rpc = [&](std::string_view stage, std::string_view method,
                                           const JsonValue& params) -> JsonValue {
        try {
            if (method == "decompiler/get")
                return decompiler_get_when_ready(migration_service, params.at("functionId").string());
            return migration_service.handle(method, params);
        } catch (const std::exception& error) {
            throw std::runtime_error(std::string{stage} + ": " + error.what());
        }
    };
    // Named Ghidra data labels must remain discoverable as address-backed globals even when their saved symbol row
    // carries no datatype layout of its own.
    const auto searched_global = checked_migration_rpc(
        "named global search", "search/global",
        object({{"query", "engine_state"}, {"filter", "globals"}, {"categoryFilter", "all"},
                {"limit", std::int64_t{5}}, {"requestId", "migration-engine-state-search"}}));
    EXPECT_GT(searched_global.at("totalCount").integer(), 0);
    EXPECT_TRUE(std::ranges::any_of(searched_global.at("results").array(), [](const auto& result) {
        return result.at("name").string() == "engine_state" &&
               result.at("navigation").at("address").string() == "0x140017AB4";
    })) << searched_global.stringify();

    // Migrated types use the ordinary TypeStateChanged event and native type-search index.
    const auto searched_type = checked_migration_rpc(
        "named imported type search", "search/global",
        object({{"query", "Entity"}, {"filter", "types"}, {"categoryFilter", "all"},
                {"limit", std::int64_t{5}}, {"requestId", "migration-entity-type-search"}}));
    EXPECT_GT(searched_type.at("totalCount").integer(), 0) << searched_type.stringify();
    EXPECT_TRUE(std::ranges::any_of(searched_type.at("results").array(), [](const auto& result) {
        const auto& name = result.at("name").string();
        return (name == "Entity_" || name.ends_with("::Entity_")) &&
               result.at("category").string() == "struct" &&
               result.at("navigation").at("generatedFileRelativePath").string() ==
                   "types/ghidra/engine/engine.h";
    })) << searched_type.stringify();

    const auto empty_migrated_type_search = checked_migration_rpc(
        "empty migrated type search", "search/global",
        object({{"query", ""}, {"filter", "types"}, {"categoryFilter", "all"},
                {"limit", std::int64_t{5}}, {"requestId", "migration-empty-type-search"}}));
    ASSERT_GT(empty_migrated_type_search.at("totalCount").integer(), 0)
        << empty_migrated_type_search.stringify();
    ASSERT_FALSE(empty_migrated_type_search.at("results").array().empty())
        << empty_migrated_type_search.stringify();

    // Keep field category counts and result contracts consistent with native type search.
    const auto searched_fields = checked_migration_rpc(
        "empty migrated field search", "search/global",
        object({{"query", ""}, {"filter", "fields"}, {"categoryFilter", "all"},
                {"limit", std::int64_t{5}}, {"requestId", "migration-field-search"}}));
    ASSERT_GT(searched_fields.at("categoryCounts").at("fields").integer(), 0)
        << searched_fields.stringify();
    ASSERT_FALSE(searched_fields.at("results").array().empty()) << searched_fields.stringify();
    EXPECT_EQ(searched_fields.at("results").array().front().at("category").string(), "field");
    EXPECT_FALSE(searched_fields.at("results").array().front().at("parentName").string().empty());

    // Ghidra bookmarks and strings use the same listing-marker and typed-data models as ordinary project state.
    const auto searched_bookmark = checked_migration_rpc(
        "imported bookmark search", "search/global",
        object({{"query", "IMAGE_DIRECTORY_ENTRY_EXPORT"}, {"filter", "bookmarks"},
                {"categoryFilter", "all"}, {"limit", std::int64_t{5}},
                {"requestId", "migration-export-bookmark-search"}}));
    ASSERT_GT(searched_bookmark.at("totalCount").integer(), 0) << searched_bookmark.stringify();
    const auto imported_bookmarks = checked_migration_rpc(
        "ordinary listing bookmarks", "listing/bookmarks", object({{"limit", std::int64_t{512}}}));
    ASSERT_EQ(imported_bookmarks.at("items").array().size(), 19U) << imported_bookmarks.stringify();
    const auto found_bookmark = std::ranges::find_if(
        searched_bookmark.at("results").array(), [](const auto& result) {
            return result.at("name").string() == "IMAGE_DIRECTORY_ENTRY_EXPORT";
        });
    ASSERT_NE(found_bookmark, searched_bookmark.at("results").array().end()) << searched_bookmark.stringify();
    EXPECT_EQ(found_bookmark->at("kind").string(), "bookmarks");
    EXPECT_EQ(found_bookmark->at("navigation").at("address").string(), "0x140015470");
    EXPECT_TRUE(std::ranges::any_of(imported_bookmarks.at("items").array(), [&](const auto& bookmark) {
        return bookmark.at("id").string() == found_bookmark->at("id").string() &&
               bookmark.at("address").string() == "0x140015470";
    }));

    const auto searched_string = checked_migration_rpc(
        "imported string search", "search/global",
        object({{"query", "GTA-like native analysis integration fixture"}, {"filter", "strings"},
                {"categoryFilter", "all"}, {"limit", std::int64_t{5}},
                {"requestId", "migration-fixture-string-search"}}));
    ASSERT_EQ(searched_string.at("totalCount").integer(), 1) << searched_string.stringify();
    ASSERT_EQ(searched_string.at("results").array().size(), 1U) << searched_string.stringify();
    EXPECT_EQ(searched_string.at("results").array().front().at("name").string(),
              "GTA-like native analysis integration fixture");
    EXPECT_EQ(searched_string.at("results").array().front().at("navigation").at("address").string(),
              "0x14000C290");

    // A migrated string remains a semantic listing row with its decoded value and covered continuation bytes.
    const auto string_position = checked_migration_rpc(
        "imported string listing position", "listing/resolvePosition",
        object({{"imageId", workspace.at("image").at("imageId")}, {"address", "0x14000C290"}}));
    ASSERT_NE(string_position.find("position"), nullptr) << string_position.stringify();
    const auto string_listing = checked_migration_rpc(
        "imported string listing page", "listing/range",
        object({{"imageId", workspace.at("image").at("imageId")},
                {"startPosition", string_position.at("position")}, {"count", std::int64_t{4}}}));
    ASSERT_FALSE(string_listing.at("entries").array().empty()) << string_listing.stringify();
    const auto& string_root = string_listing.at("entries").array().front();
    EXPECT_EQ(string_root.at("kind").string(), "data") << string_listing.stringify();
    EXPECT_EQ(string_root.at("address").string(), "0x14000C290") << string_listing.stringify();
    EXPECT_EQ(string_root.at("dataTypeKind").string(), "string") << string_listing.stringify();
    EXPECT_EQ(string_root.find("symbolName"), nullptr) << string_listing.stringify();
    EXPECT_EQ(string_root.find("globalId"), nullptr) << string_listing.stringify();
    EXPECT_NE(string_root.at("bytes").string().find("47 54 41 2D"), std::string::npos)
        << "String rows must retain several backing bytes in their preview: " << string_listing.stringify();
    EXPECT_NE(string_root.at("value").string().find("GTA-like native analysis integration fixture"),
              std::string::npos)
        << string_listing.stringify();
    ASSERT_GT(string_listing.at("entries").array().size(), 1U) << string_listing.stringify();
    EXPECT_TRUE(string_listing.at("entries").array()[1].at("coveredByDataType").boolean())
        << string_listing.stringify();

    // Preserve the literal for a dynamic TerminatedCString whose type descriptor has no fixed storage size.
    const auto friday_search = checked_migration_rpc(
        "Friday string search", "search/global",
        object({{"query", "Friday"}, {"filter", "strings"}, {"requestId", "migration-friday-string"}}));
    const auto ascii_friday_result = std::ranges::find_if(
        friday_search.at("results").array(), [](const auto& result) {
            return result.at("navigation").at("address").string() == "0x14000C8A4";
        });
    ASSERT_NE(ascii_friday_result, friday_search.at("results").array().end()) << friday_search.stringify();
    const auto friday_address = ascii_friday_result->at("navigation").at("address").string();
    const auto friday_position = checked_migration_rpc(
        "Friday listing position", "listing/resolvePosition",
        object({{"imageId", workspace.at("image").at("imageId")}, {"address", friday_address}}));
    ASSERT_NE(friday_position.find("position"), nullptr) << friday_position.stringify();
    const auto friday_listing = checked_migration_rpc(
        "Friday listing page", "listing/range",
        object({{"imageId", workspace.at("image").at("imageId")},
                {"startPosition", friday_position.at("position")}, {"count", std::int64_t{2}}}));
    ASSERT_FALSE(friday_listing.at("entries").array().empty()) << friday_listing.stringify();
    const auto& friday_root = friday_listing.at("entries").array().front();
    EXPECT_EQ(friday_root.at("dataTypeName").string(), "::TerminatedCString") << friday_listing.stringify();
    EXPECT_EQ(friday_root.at("dataTypeKind").string(), "string") << friday_listing.stringify();
    EXPECT_EQ(friday_root.at("value").string(), "Friday") << friday_listing.stringify();
    EXPECT_EQ(friday_root.at("bytes").string(), "46 72 69 64 61 79 00") << friday_listing.stringify();
    EXPECT_EQ(friday_root.at("byteLength").integer(), 7) << friday_listing.stringify();
    EXPECT_EQ(friday_root.find("symbolName"), nullptr) << friday_listing.stringify();
    EXPECT_EQ(friday_root.find("globalId"), nullptr) << friday_listing.stringify();

    // A UTF-16LE Friday string decodes as a complete value and its preview ends before the next two byte rows.
    const auto unicode_friday_result = std::ranges::find_if(
        friday_search.at("results").array(), [](const auto& result) {
            return result.at("navigation").at("address").string() == "0x14000CA40";
        });
    ASSERT_NE(unicode_friday_result, friday_search.at("results").array().end()) << friday_search.stringify();
    const auto unicode_friday_position = checked_migration_rpc(
        "Unicode Friday listing position", "listing/resolvePosition",
        object({{"imageId", workspace.at("image").at("imageId")}, {"address", "0x14000CA40"}}));
    ASSERT_NE(unicode_friday_position.find("position"), nullptr) << unicode_friday_position.stringify();
    const auto unicode_friday_listing = checked_migration_rpc(
        "Unicode Friday listing page", "listing/range",
        object({{"imageId", workspace.at("image").at("imageId")},
                {"startPosition", unicode_friday_position.at("position")}, {"count", std::int64_t{3}}}));
    ASSERT_EQ(unicode_friday_listing.at("entries").array().size(), 3U) << unicode_friday_listing.stringify();
    const auto& unicode_friday_root = unicode_friday_listing.at("entries").array().front();
    EXPECT_EQ(unicode_friday_root.at("dataTypeName").string(), "::unicode") << unicode_friday_listing.stringify();
    EXPECT_EQ(unicode_friday_root.at("value").string(), "Friday") << unicode_friday_listing.stringify();
    EXPECT_EQ(unicode_friday_root.at("bytes").string(), "46 00 72 00 69 00 64 00 61 00 79 00 00 00")
        << unicode_friday_listing.stringify();
    EXPECT_EQ(unicode_friday_root.at("byteLength").integer(), 14) << unicode_friday_listing.stringify();
    const auto after_unicode_friday_position = checked_migration_rpc(
        "Unicode Friday following-byte position", "listing/resolvePosition",
        object({{"imageId", workspace.at("image").at("imageId")}, {"address", "0x14000CA4E"}}));
    ASSERT_NE(after_unicode_friday_position.find("position"), nullptr) << after_unicode_friday_position.stringify();
    const auto after_unicode_friday_listing = checked_migration_rpc(
        "Unicode Friday following-byte rows", "listing/range",
        object({{"imageId", workspace.at("image").at("imageId")},
                {"startPosition", after_unicode_friday_position.at("position")}, {"count", std::int64_t{2}}}));
    ASSERT_EQ(after_unicode_friday_listing.at("entries").array().size(), 2U)
        << after_unicode_friday_listing.stringify();
    EXPECT_EQ(after_unicode_friday_listing.at("entries").array()[0].at("address").string(), "0x14000CA4E")
        << after_unicode_friday_listing.stringify();
    EXPECT_EQ(after_unicode_friday_listing.at("entries").array()[1].at("address").string(), "0x14000CA4F")
        << after_unicode_friday_listing.stringify();

    // The one-byte row between `Jul` and `Aug` must stay hidden inside the eight-byte UTF-16 data object.
    const auto july_position = checked_migration_rpc(
        "Unicode July listing position", "listing/resolvePosition",
        object({{"imageId", workspace.at("image").at("imageId")}, {"address", "0x14000CA98"}}));
    ASSERT_NE(july_position.find("position"), nullptr) << july_position.stringify();
    const auto july_listing = checked_migration_rpc(
        "Unicode July listing page", "listing/range",
        object({{"imageId", workspace.at("image").at("imageId")},
                {"startPosition", july_position.at("position")}, {"count", std::int64_t{1}}}));
    ASSERT_EQ(july_listing.at("entries").array().size(), 1U) << july_listing.stringify();
    EXPECT_EQ(july_listing.at("entries").array().front().at("byteLength").integer(), 8)
        << july_listing.stringify();
    EXPECT_EQ(july_listing.at("entries").array().front().at("bytes").string(), "4A 00 75 00 6C 00 00 00")
        << july_listing.stringify();
    const auto july_terminator_last_byte_position = checked_migration_rpc(
        "Unicode July terminator coverage position", "listing/resolvePosition",
        object({{"imageId", workspace.at("image").at("imageId")}, {"address", "0x14000CA9F"}}));
    ASSERT_NE(july_terminator_last_byte_position.find("position"), nullptr)
        << july_terminator_last_byte_position.stringify();
    const auto july_terminator_last_byte = checked_migration_rpc(
        "Unicode July terminator coverage row", "listing/range",
        object({{"imageId", workspace.at("image").at("imageId")},
                {"startPosition", july_terminator_last_byte_position.at("position")},
                {"count", std::int64_t{1}}}));
    ASSERT_EQ(july_terminator_last_byte.at("entries").array().size(), 1U)
        << july_terminator_last_byte.stringify();
    ASSERT_NE(july_terminator_last_byte.at("entries").array().front().find("coveredByDataType"), nullptr)
        << july_terminator_last_byte.stringify();
    EXPECT_TRUE(july_terminator_last_byte.at("entries").array().front().at("coveredByDataType").boolean())
        << july_terminator_last_byte.stringify();

    // PE import-name strings from the second screenshot must render as text instead of a raw `??` value.
    const auto local_alloc_search = checked_migration_rpc(
        "LocalAlloc string search", "search/global",
        object({{"query", "LocalAlloc"}, {"filter", "strings"}, {"requestId", "migration-local-alloc-string"}}));
    ASSERT_FALSE(local_alloc_search.at("results").array().empty()) << local_alloc_search.stringify();
    const auto local_alloc_address =
        local_alloc_search.at("results").array().front().at("navigation").at("address").string();
    EXPECT_EQ(local_alloc_address, "0x140015F76") << local_alloc_search.stringify();
    const auto local_alloc_position = checked_migration_rpc(
        "LocalAlloc listing position", "listing/resolvePosition",
        object({{"imageId", workspace.at("image").at("imageId")}, {"address", local_alloc_address}}));
    ASSERT_NE(local_alloc_position.find("position"), nullptr) << local_alloc_position.stringify();
    const auto local_alloc_listing = checked_migration_rpc(
        "LocalAlloc listing page", "listing/range",
        object({{"imageId", workspace.at("image").at("imageId")},
                {"startPosition", local_alloc_position.at("position")}, {"count", std::int64_t{2}}}));
    ASSERT_FALSE(local_alloc_listing.at("entries").array().empty()) << local_alloc_listing.stringify();
    const auto& local_alloc_root = local_alloc_listing.at("entries").array().front();
    EXPECT_EQ(local_alloc_root.at("dataTypeName").string(), "::TerminatedCString") << local_alloc_listing.stringify();
    EXPECT_EQ(local_alloc_root.at("value").string(), "LocalAlloc") << local_alloc_listing.stringify();
    EXPECT_EQ(local_alloc_root.at("bytes").string(), "4C 6F 63 61 6C 41 6C 6C 6F 63 00")
        << local_alloc_listing.stringify();
    EXPECT_EQ(local_alloc_root.at("byteLength").integer(), 11) << local_alloc_listing.stringify();

    // The Functions filter must report only snapshots and partition every snapshot into one category.
    const auto searchable_functions = checked_migration_rpc(
        "empty function search", "search/global",
        object({{"query", ""}, {"filter", "functions"}, {"categoryFilter", "all"},
                {"limit", std::int64_t{5}}, {"requestId", "migration-function-search"}}));
    ASSERT_EQ(searchable_functions.at("totalCount").integer(), counts.at("function").integer())
        << searchable_functions.stringify();
    const auto& function_categories = searchable_functions.at("categoryCounts");
    EXPECT_GT(function_categories.at("internal").integer(), 0) << searchable_functions.stringify();
    EXPECT_EQ(function_categories.at("internal").integer() + function_categories.at("import").integer() +
                  function_categories.at("export").integer(),
              counts.at("function").integer())
        << "Function category counts must partition FunctionSnapshots exactly once";
    ASSERT_FALSE(searchable_functions.at("results").array().empty()) << searchable_functions.stringify();
    for (const auto& result : searchable_functions.at("results").array()) {
        EXPECT_EQ(result.at("kind").string(), "functions") << result.stringify();
        EXPECT_EQ(result.at("entityKind").string(), "functions") << result.stringify();
    }
    // PE import-name symbols without a materialized external FunctionSnapshot must not appear as functions.
    const auto import_name_symbol_search = checked_migration_rpc(
        "non-function import symbol exclusion", "search/global",
        object({{"query", "nNumberOfBytesToWrite"}, {"filter", "functions"}, {"categoryFilter", "all"},
                {"limit", std::int64_t{10}}, {"requestId", "migration-non-function-import-exclusion"}}));
    EXPECT_EQ(import_name_symbol_search.at("totalCount").integer(), 0)
        << import_name_symbol_search.stringify();
    EXPECT_TRUE(import_name_symbol_search.at("results").array().empty())
        << import_name_symbol_search.stringify();
    const auto decompilable_function_search = checked_migration_rpc(
        "decompilable function search", "search/global",
        object({{"query", "filler_engine_a"}, {"filter", "functions"}, {"categoryFilter", "all"},
                {"limit", std::int64_t{5}}, {"requestId", "migration-decompilable-function-search"}}));
    const auto workspace_function = std::ranges::find_if(
        workspace.at("functions").array(), [](const auto& function) {
            return function.at("name").string() == "filler_engine_a";
        });
    ASSERT_NE(workspace_function, workspace.at("functions").array().end()) << workspace.stringify();
    const auto first_function_result = std::ranges::find_if(
        decompilable_function_search.at("results").array(), [&](const auto& result) {
            return result.at("name").string() == "filler_engine_a" &&
                   result.at("id").string() == workspace_function->at("id").string();
        });
    ASSERT_NE(first_function_result, decompilable_function_search.at("results").array().end())
        << decompilable_function_search.stringify();
    const auto snapshot_category = (*database)->query_text_rows(
        "SELECT n.external,CASE WHEN EXISTS (SELECT 1 FROM symbols s WHERE s.space=f.space AND "
        "s.address=f.entry_address AND s.entity_id LIKE 'export-%' AND s.kind='function') OR EXISTS (SELECT 1 FROM "
        "references_projection r JOIN reference_address_spaces a ON a.space_id=r.target_space_id WHERE "
        "r.entry_point=1 AND r.kind=? AND r.target_address=CAST(f.entry_address AS TEXT) AND a.name=f.space AND "
        "EXISTS (SELECT 1 FROM symbols ord WHERE ord.space=f.space AND ord.address=f.entry_address AND "
        "ord.kind IN ('label','function') AND substr(ord.name,1,8)='Ordinal_')) "
        "THEN 'export' "
        "ELSE 'internal' END FROM functions f JOIN function_current_by_name n ON n.entity_id=f.entity_id "
        "WHERE n.project_id=? AND f.entity_id=?;",
        std::array<std::string, 3U>{
            std::to_string(std::to_underlying(recode::core::ReferenceKind::external_reference)), project_id.front(),
            workspace_function->at("id").string()});
    ASSERT_TRUE(snapshot_category.has_value())
        << (snapshot_category ? "" : snapshot_category.error().message);
    ASSERT_EQ(snapshot_category->size(), 1U);
    ASSERT_EQ(snapshot_category->front().size(), 2U);
    const auto expected_function_category = snapshot_category->front()[0] == "1"
                                                ? "import"
                                                : snapshot_category->front()[1];
    EXPECT_EQ(first_function_result->at("category").string(), expected_function_category)
        << first_function_result->stringify();
    const auto fixture_entry_export_search = checked_migration_rpc(
        "fixture entry export search", "search/global",
        object({{"query", "fixture_entry"}, {"filter", "functions"}, {"categoryFilter", "export"},
                {"limit", std::int64_t{5}}, {"requestId", "migration-fixture-entry-export-search"}}));
    ASSERT_EQ(fixture_entry_export_search.at("totalCount").integer(), 1)
        << fixture_entry_export_search.stringify();
    ASSERT_EQ(fixture_entry_export_search.at("results").array().size(), 1U)
        << fixture_entry_export_search.stringify();
    EXPECT_EQ(fixture_entry_export_search.at("results").array().front().at("name").string(), "fixture_entry")
        << fixture_entry_export_search.stringify();
    EXPECT_EQ(fixture_entry_export_search.at("results").array().front().at("category").string(), "export")
        << fixture_entry_export_search.stringify();
    const auto matching_function = checked_migration_rpc("function name search",
        "search/global", object({{"query", first_function_result->at("name").string()}, {"filter", "functions"},
                                 {"categoryFilter", "all"}, {"limit", std::int64_t{5}},
                                 {"requestId", "migration-function-search-by-id"}}));
    ASSERT_GT(matching_function.at("totalCount").integer(), 0);
    EXPECT_TRUE(std::ranges::any_of(matching_function.at("results").array(), [&](const auto& result) {
        return result.at("id").string() == first_function_result->at("id").string() &&
               result.at("name").string() == first_function_result->at("name").string();
    }));

    // Imported functions have one canonical search identity: the concrete FunctionSnapshot at the IAT slot.
    const auto write_file_search = checked_migration_rpc(
        "WriteFile import search", "search/global",
        object({{"query", "WriteFile"}, {"filter", "functions"}, {"categoryFilter", "all"},
                {"limit", std::int64_t{10}}, {"requestId", "migration-write-file-import-search"}}));
    ASSERT_EQ(write_file_search.at("totalCount").integer(), 1) << write_file_search.stringify();
    ASSERT_EQ(write_file_search.at("results").array().size(), 1U) << write_file_search.stringify();
    const auto& write_file_result = write_file_search.at("results").array().front();
    EXPECT_EQ(write_file_result.at("category").string(), "import") << write_file_result.stringify();
    const auto write_file_id = write_file_result.at("id").string();
    const auto write_file_address = write_file_result.at("navigation").at("address").string();
    EXPECT_EQ(write_file_address, "0x14000C1A0") << write_file_result.stringify();
    const auto enter_critical_section_search = checked_migration_rpc(
        "EnterCriticalSection import search", "search/global",
        object({{"query", "EnterCriticalSection"}, {"filter", "functions"}, {"categoryFilter", "all"},
                {"limit", std::int64_t{10}}, {"requestId", "migration-enter-critical-section-import-search"}}));
    ASSERT_EQ(enter_critical_section_search.at("totalCount").integer(), 1)
        << enter_critical_section_search.stringify();
    ASSERT_EQ(enter_critical_section_search.at("results").array().size(), 1U)
        << enter_critical_section_search.stringify();
    const auto& enter_critical_section_result = enter_critical_section_search.at("results").array().front();
    EXPECT_EQ(enter_critical_section_result.at("category").string(), "import");
    EXPECT_EQ(enter_critical_section_result.at("navigation").at("address").string(), "0x14000C0C0");
    const auto kernel32_header_path = project_root / "recode" / "libs" / "kernel32.h";
    std::ifstream kernel32_header_file{kernel32_header_path, std::ios::binary};
    ASSERT_TRUE(kernel32_header_file.is_open()) << kernel32_header_path.string();
    const std::string kernel32_header_content{std::istreambuf_iterator<char>{kernel32_header_file},
                                              std::istreambuf_iterator<char>{}};
    EXPECT_NE(kernel32_header_content.find("EnterCriticalSection(...)"), std::string::npos)
        << kernel32_header_content;
    const auto write_file_snapshot = (*database)->query_text_rows(
        "SELECT f.space,CAST(f.entry_address AS TEXT),n.external FROM functions f "
        "JOIN function_current_by_name n ON n.entity_id=f.entity_id "
        "WHERE n.project_id=? AND n.entity_id=?;",
        std::array<std::string, 2U>{project_id.front(), write_file_id});
    ASSERT_TRUE(write_file_snapshot.has_value())
        << (write_file_snapshot ? "" : write_file_snapshot.error().message);
    ASSERT_EQ(write_file_snapshot->size(), 1U) << write_file_result.stringify();
    ASSERT_EQ(write_file_snapshot->front().size(), 3U);
    EXPECT_EQ(write_file_snapshot->front()[0], "ram") << write_file_result.stringify();
    EXPECT_EQ(write_file_snapshot->front()[1], "5368758688")
        << "FunctionSnapshot entry_address must be the IAT slot (0x14000c1a0), never a synthetic address";
    EXPECT_EQ(write_file_snapshot->front()[2], "1") << write_file_result.stringify();
    const auto write_file_position = checked_migration_rpc(
        "WriteFile IAT listing position", "listing/resolvePosition",
        object({{"imageId", workspace.at("image").at("imageId")}, {"address", write_file_address}}));
    const auto write_file_listing = checked_migration_rpc(
        "WriteFile IAT listing rows", "listing/range",
        object({{"imageId", workspace.at("image").at("imageId")},
                {"startPosition", std::max<std::int64_t>(0, write_file_position.at("position").integer() - 1)},
                {"count", std::int64_t{10}}}));
    const auto write_file_header = std::ranges::find_if(
        write_file_listing.at("entries").array(), [&](const auto& entry) {
            return entry.at("kind").string() == "function-header" &&
                   entry.at("address").string() == write_file_address &&
                   entry.at("function").at("functionId").string() == write_file_id;
        });
    ASSERT_NE(write_file_header, write_file_listing.at("entries").array().end())
        << write_file_listing.stringify();
    EXPECT_TRUE(write_file_header->at("function").at("isImport").boolean()) << write_file_header->stringify();
    const auto write_file_iat_row = std::ranges::find_if(
        write_file_listing.at("entries").array(), [&](const auto& entry) {
            return entry.at("kind").string() == "data" && entry.at("address").string() == write_file_address &&
                   entry.at("symbolName").string() == "__imp_WriteFile";
        });
    ASSERT_NE(write_file_iat_row, write_file_listing.at("entries").array().end())
        << write_file_listing.stringify();
    EXPECT_EQ(write_file_iat_row->at("byteLength").integer(), 8) << write_file_iat_row->stringify();
    for (const std::string_view covered_address : {"0x14000C1A1", "0x14000C1A2", "0x14000C1A3", "0x14000C1A4",
                                                   "0x14000C1A5", "0x14000C1A6", "0x14000C1A7"}) {
        const auto covered_byte = std::ranges::find_if(
            write_file_listing.at("entries").array(), [covered_address](const auto& entry) {
                return entry.at("address").string() == covered_address;
            });
        ASSERT_NE(covered_byte, write_file_listing.at("entries").array().end()) << write_file_listing.stringify();
        EXPECT_TRUE(covered_byte->at("coveredByDataType").boolean()) << covered_byte->stringify();
    }
    EXPECT_LT(write_file_header->at("position").integer(), write_file_iat_row->at("position").integer())
        << write_file_listing.stringify();

    // Header source maps must map imported inline declarations directly from their stored prototype. This enables
    // the normal function CodeLens actions without asking the decompiler to generate a nonexistent import body.
    const auto write_file_source_map = checked_migration_rpc(
        "WriteFile import declaration source map", "source/map",
        object({{"documentPath", (project_root / "recode" / "libs" / "kernel32.h").string()},
                {"functionIds", JsonValue::Array{write_file_id}}, {"includeGlobalEntries", false}}));
    const auto write_file_prototype_map = std::ranges::find_if(
        write_file_source_map.at("entries").array(), [&](const auto& entry) {
            return entry.at("entityType").string() == "function" && entry.at("entityId").string() == write_file_id &&
                   entry.at("editTarget").string() == "prototype";
        });
    ASSERT_NE(write_file_prototype_map, write_file_source_map.at("entries").array().end())
        << write_file_source_map.stringify();
    EXPECT_GT(write_file_prototype_map->at("range").at("endCharacter").integer(),
              write_file_prototype_map->at("range").at("startCharacter").integer())
        << write_file_source_map.stringify();

    // The imported function must enter the native decompiler through canonical function and listing-chunk state.
    // A focused nested capture avoids the archive and type-catalog queries exhausting the telemetry test buffer.
    auto migration_queue_status = checked_migration_rpc("initial queue status", "taskQueue/status", object({}));
    ASSERT_TRUE(migration_queue_status.at("backfill").at("registryInitialized").is_boolean());
    ASSERT_TRUE(migration_queue_status.at("backfill").at("enumerationComplete").is_boolean());
    ASSERT_TRUE(migration_queue_status.at("backfill").at("totalFunctions").is_integer());
    const auto queue_deadline = std::chrono::steady_clock::now() + std::chrono::seconds{60};
    while (!migration_queue_status.at("backfill").at("enumerationComplete").boolean() &&
           std::chrono::steady_clock::now() < queue_deadline) {
        // Wait for the inventory pass before checking that admission obeyed its configured count cap.
        std::this_thread::sleep_for(std::chrono::milliseconds{100});
        migration_queue_status = checked_migration_rpc("initial queue status", "taskQueue/status", object({}));
    }
    if (!migration_queue_status.at("backfill").at("enumerationComplete").boolean()) {
        const auto pending_tasks = checked_migration_rpc(
            "initial queue history", "taskQueue/list", object({{"limit", std::int64_t{8}}}));
        std::string diagnostics = "Migration task queue made no progress after header publication. Queue: " +
                                 migration_queue_status.stringify() + "; tasks: " + pending_tasks.stringify();
        const auto& logs = migration_logs.logs();
        std::size_t captured_diagnostics{};
        for (const auto& log : logs) {
            if (captured_diagnostics >= 24U)
                break;
            if (log.component == "dependency_backfill" || log.component == "task_queue" ||
                log.component == "source") {
                diagnostics += "\n" + log.component + ": " + log.message;
                ++captured_diagnostics;
            }
        }
        const auto& spans = migration_spans.spans();
        std::size_t captured_backfill_spans{};
        for (const auto& span : spans) {
            if (captured_backfill_spans >= 24U)
                break;
            if (span.name.find("dependency_backfill") != std::string::npos ||
                span.name == "source.project_headers.publish") {
                diagnostics += "\nSpan: " + span.name + " [" + span.outcome + "] duration_ms=" +
                               std::to_string(span.duration_ms) + " attributes=" +
                               std::to_string(span.attributes.size());
                for (const auto& attribute : span.attributes) {
                    diagnostics += " " + attribute.key + "=";
                    std::visit(
                        [&](const auto& value) {
                            using Value = std::decay_t<decltype(value)>;
                            if constexpr (std::is_same_v<Value, std::string>)
                                diagnostics += value;
                            else
                                diagnostics += std::to_string(value);
                        },
                        attribute.value);
                }
                ++captured_backfill_spans;
            }
        }
        FAIL() << diagnostics;
    }
    expect_no_function_decompilation_tasks();

    // The native filter signature can carry a pointer spelling without a canonical wrapper identity. The
    // declared pointee has a project-owned header even though the header's own type closure starts empty.
    constexpr std::string_view filter_id{"FUN_14000B840"};
    static_cast<void>(decompiler_get_when_ready(migration_service, filter_id));
    static_cast<void>(migration_service.handle("source/refreshEntity", object({{"entityId", std::string{filter_id}}})));
    const auto filter_source_tree = wait_for_function_source_files(migration_service, filter_id);
    const auto filter_header_entry = std::ranges::find_if(
        filter_source_tree.at("files").array(), [&](const auto& file) {
            return file.at("kind").string() == "header" &&
                   source_file_has_member(file, "function", filter_id, "declaration");
        });
    ASSERT_NE(filter_header_entry, filter_source_tree.at("files").array().end())
        << filter_source_tree.stringify();
    std::ifstream filter_header{filter_header_entry->at("absolutePath").string(), std::ios::binary};
    ASSERT_TRUE(filter_header.is_open());
    const std::string filter_header_text{std::istreambuf_iterator<char>{filter_header},
                                         std::istreambuf_iterator<char>{}};
    EXPECT_NE(filter_header_text.find("#include \"types/ghidra/EXCEPTION/EXCEPTION.h\""), std::string::npos)
        << filter_header_text;
    EXPECT_NE(filter_header_text.find("filt0(EXCEPTION::POINTERS_ *"), std::string::npos) << filter_header_text;

    // This caller exercises direct imported calls whose decompiler spelling omits the DLL namespace. The generated
    // source must qualify them to the verified project-owned stubs while preserving their ordinary call syntax.
    const auto write_file_caller = std::ranges::find_if(
        workspace.at("functions").array(), [](const auto& function) {
            return function.at("entry").string() == "0x14000A1BC";
        });
    ASSERT_NE(write_file_caller, workspace.at("functions").array().end()) << workspace.stringify();
    const auto write_file_caller_id = write_file_caller->at("id").string();
    const auto write_file_caller_source = decompiler_get_when_ready(migration_service, write_file_caller_id);
    ASSERT_TRUE(write_file_caller_source.at("source").is_string()) << write_file_caller_source.stringify();
    const auto write_file_caller_pcode = checked_migration_rpc(
        "WriteFile caller High-Pcode", "highPcode/get", object({{"functionId", write_file_caller_id}}));
    const auto has_write_file_iat_call = std::ranges::any_of(
        write_file_caller_pcode.at("operations").array(), [](const auto& operation) {
            const auto* target_space = operation.find("callTargetSpace");
            const auto* target_address = operation.find("callTargetAddress");
            return (operation.at("opcode").string() == "CALL" || operation.at("opcode").string() == "CALLIND" ||
                    operation.at("opcode").string() == "call" || operation.at("opcode").string() == "callind") &&
                   target_space != nullptr && target_space->is_string() && target_space->string() == "ram" &&
                   target_address != nullptr && target_address->is_string() &&
                   target_address->string() == "5368758688";
        });
    std::string call_target_diagnostics;
    for (const auto& operation : write_file_caller_pcode.at("operations").array()) {
        const auto opcode = operation.at("opcode").string();
        if (opcode != "CALL" && opcode != "CALLIND" && opcode != "call" && opcode != "callind")
            continue;
        call_target_diagnostics += operation.stringify();
        for (const auto& input : operation.at("inputs").array()) {
            const auto value = std::ranges::find_if(write_file_caller_pcode.at("values").array(), [&](const auto& row) {
                return row.at("id").string() == input.string();
            });
            if (value != write_file_caller_pcode.at("values").array().end())
                call_target_diagnostics += "\ninput=" + value->stringify();
        }
        call_target_diagnostics.push_back('\n');
    }
    ASSERT_TRUE(has_write_file_iat_call) << call_target_diagnostics;
    std::string imported_call_resolution_diagnostics;
    for (const auto& log : migration_logs.logs()) {
        if (log.message != "Resolved imported calls in generated function source")
            continue;
        imported_call_resolution_diagnostics += log.component + ":" + log.message;
        for (const auto& field : log.fields) {
            imported_call_resolution_diagnostics += " " + field.key + "=";
            if (const auto* value = std::get_if<std::string>(&field.value); value != nullptr)
                imported_call_resolution_diagnostics += *value;
            else if (const auto* value = std::get_if<std::int64_t>(&field.value); value != nullptr)
                imported_call_resolution_diagnostics += std::to_string(*value);
        }
        imported_call_resolution_diagnostics.push_back('\n');
    }
    const auto& write_file_source_text = write_file_caller_source.at("source").string();
    const auto write_file_token = write_file_source_text.find("WriteFile");
    const auto write_file_excerpt = write_file_token == std::string::npos
                                        ? std::string{"<no WriteFile token in generated source>"}
                                        : write_file_source_text.substr(
                                              write_file_token > 100U ? write_file_token - 100U : 0U, 240U);
    EXPECT_NE(write_file_source_text.find("KERNEL32_DLL::WriteFile("), std::string::npos)
        << imported_call_resolution_diagnostics << write_file_excerpt;
    EXPECT_NE(write_file_caller_source.at("source").string().find("KERNEL32_DLL::GetLastError("), std::string::npos)
        << write_file_caller_source.stringify();
    EXPECT_EQ(write_file_caller_source.at("source").string().find("__imp_WriteFile"), std::string::npos)
        << write_file_caller_source.stringify();
    const auto write_file_dependents = checked_migration_rpc(
        "WriteFile function dependents", "function/dependents",
        object({{"entityKind", "function"}, {"entityId", write_file_id}, {"limit", std::int64_t{500}}}));
    EXPECT_TRUE(std::ranges::any_of(write_file_dependents.at("functions").array(), [&](const auto& dependent) {
        return dependent.string() == write_file_caller_id;
    })) << write_file_dependents.stringify();

    // Keep migration's no-automatic-decompilation invariant above this explicit source request. The imported receiver's
    // generated source name is collision-safe (`Ped_`), while its canonical parameter retains a stable Ghidra pointer
    // identity. Header F2 must resolve that token through the canonical signature instead of reparsing the alias into
    // an unindexed transient type ID.
    constexpr std::string_view receiver_function_id{"FUN_140002080"};
    const auto receiver_function = migration_service.handle(
        "function/get", object({{"functionId", std::string{receiver_function_id}}}));
    ASSERT_TRUE(receiver_function.is_object()) << receiver_function.stringify();
    ASSERT_FALSE(receiver_function.at("parameters").array().empty()) << receiver_function.stringify();
    const auto& receiver_parameter = receiver_function.at("parameters").array().front();
    const auto receiver_parameter_id = receiver_parameter.at("id").string();
    const auto receiver_type_id = receiver_parameter.at("typeId").string();
    const auto receiver_header_path =
        generated_root / receiver_function.at("sourceFiles").at("declarationPath").string();
    static_cast<void>(migration_service.handle(
        "source/refreshEntity", object({{"entityId", std::string{receiver_function_id}}})));
    static_cast<void>(wait_for_function_source_files(migration_service, receiver_function_id));
    ASSERT_TRUE(std::filesystem::is_regular_file(receiver_header_path)) << receiver_header_path.string();
    const auto receiver_header_map = migration_service.handle(
        "source/map", object({{"documentPath", receiver_header_path.string()},
                              {"functionId", std::string{receiver_function_id}}}));
    const auto receiver_type_entry = std::ranges::find_if(
        receiver_header_map.at("entries").array(), [&](const auto& entry) {
            const auto* field_id = entry.find("fieldId");
            const auto* edit_target = entry.find("editTarget");
            return entry.at("entityType").string() == "type" && field_id != nullptr &&
                   field_id->string() == receiver_parameter_id && edit_target != nullptr &&
                   edit_target->string() == "type";
        });
    ASSERT_NE(receiver_type_entry, receiver_header_map.at("entries").array().end())
        << receiver_header_map.stringify();
    EXPECT_EQ(receiver_type_entry->at("typeId").string(), receiver_type_id)
        << receiver_type_entry->stringify();
    std::ifstream receiver_header_file{receiver_header_path, std::ios::binary};
    ASSERT_TRUE(receiver_header_file.is_open()) << receiver_header_path.string();
    const std::string receiver_header_text{std::istreambuf_iterator<char>{receiver_header_file},
                                           std::istreambuf_iterator<char>{}};
    std::vector<std::string_view> receiver_header_lines;
    for (std::size_t line_start{}; line_start <= receiver_header_text.size();) {
        const auto line_end = receiver_header_text.find('\n', line_start);
        receiver_header_lines.emplace_back(receiver_header_text.data() + line_start,
                                           (line_end == std::string::npos ? receiver_header_text.size() : line_end) -
                                               line_start);
        if (line_end == std::string::npos)
            break;
        line_start = line_end + 1U;
    }
    const auto& receiver_range = receiver_type_entry->at("range");
    const auto receiver_line = static_cast<std::size_t>(receiver_range.at("startLine").integer());
    ASSERT_LT(receiver_line, receiver_header_lines.size()) << receiver_header_text;
    const auto receiver_start = static_cast<std::size_t>(receiver_range.at("startCharacter").integer());
    const auto receiver_end = static_cast<std::size_t>(receiver_range.at("endCharacter").integer());
    ASSERT_LE(receiver_end, receiver_header_lines[receiver_line].size()) << receiver_header_lines[receiver_line];
    EXPECT_EQ(receiver_header_lines[receiver_line].substr(receiver_start, receiver_end - receiver_start),
              "engine::Ped_");
    const auto resolve_receiver_type_at = [&](std::size_t character) {
        return migration_service.handle(
            "source/resolveSymbol",
            object({{"documentPath", receiver_header_path.string()},
                    {"functionId", std::string{receiver_function_id}},
                    {"line", receiver_range.at("startLine")},
                    {"character", static_cast<std::int64_t>(character)}}));
    };
    for (const auto character : {receiver_start + 1U,
                                 receiver_start + std::string_view{"engine::"}.size() + 1U}) {
        const auto resolved_receiver_type = resolve_receiver_type_at(character);
        ASSERT_FALSE(resolved_receiver_type.is_null()) << receiver_type_entry->stringify();
        EXPECT_EQ(resolved_receiver_type.at("editTarget").string(), "type") << resolved_receiver_type.stringify();
        EXPECT_EQ(resolved_receiver_type.at("fieldId").string(), receiver_parameter_id)
            << resolved_receiver_type.stringify();
    }

    telemetry::SpanCaptureScope function_decompilation_spans;
    const auto decompiled_function = decompiler_get_when_ready(
        migration_service, first_function_result->at("id").string());
    ASSERT_TRUE(decompiled_function.at("source").is_string()) << decompiled_function.stringify();
    EXPECT_FALSE(decompiled_function.at("source").string().empty()) << decompiled_function.stringify();
    EXPECT_NE(decompiled_function.at("source").string().find(first_function_result->at("name").string()),
              std::string::npos);
    const auto target_function_search = checked_migration_rpc(
        "named function search", "search/global",
        object({{"query", "filler_engine_a"}, {"filter", "functions"}, {"categoryFilter", "all"},
                {"limit", std::int64_t{5}}, {"requestId", "migration-filler-function-search"}}));
    const auto target_function = std::ranges::find_if(
        target_function_search.at("results").array(), [&](const auto& item) {
            return item.at("name").string() == "filler_engine_a" &&
                   item.at("id").string() == workspace_function->at("id").string();
        });
    ASSERT_NE(target_function, target_function_search.at("results").array().end())
        << target_function_search.stringify();
    const auto target_decompilation = decompiler_get_when_ready(
        migration_service, target_function->at("id").string());
    const auto& target_source = target_decompilation.at("source").string();
    EXPECT_NE(target_source.find("filler_engine_a(void)"), std::string::npos)
        << target_decompilation.stringify();
    EXPECT_NE(target_source.find("engine_state = engine_state + 0x11"), std::string::npos)
        << target_decompilation.stringify();
    EXPECT_EQ(target_source.find("type.void"), std::string::npos) << target_source;
    EXPECT_EQ(target_source.find("DAT_140017ab4"), std::string::npos) << target_source;

    // The native report records update_entity_pointer's external JMP as a tail call to update_entity; the imported
    // direct target must let the decompiler model that continuation instead of synthesizing an out-of-bounds halt.
    // Resolves a stable imported function ID through the same literal search path used by Global Search.
    const auto find_migrated_function = [&](std::string_view name, std::string_view request_id) {
        const auto page = checked_migration_rpc(
            "named migration function search", "search/global",
            object({{"query", std::string{name}}, {"filter", "functions"}, {"categoryFilter", "all"},
                    {"limit", std::int64_t{30}}, {"requestId", std::string{request_id}}}));
        const auto model_function = std::ranges::find_if(
            workspace.at("functions").array(), [&](const auto& function) {
                return function.at("name").string() == name;
            });
        if (model_function == workspace.at("functions").array().end())
            throw std::runtime_error("Named project function was not found: " + std::string{name} + " " +
                                     workspace.stringify());
        const auto found = std::ranges::find_if(page.at("results").array(), [&](const auto& item) {
            return item.at("name").string() == name &&
                   item.at("id").string() == model_function->at("id").string();
        });
        if (found == page.at("results").array().end())
            throw std::runtime_error("Named migrated function was not found: " + std::string{name} + " " +
                                     page.stringify());
        return found->at("id").string();
    };
    // Address-scoped report lookup keeps overloaded names and repeated local names tied to their exact baseline file.
    const auto find_migrated_function_at = [&](std::string_view name, std::string_view address,
                                               std::string_view request_id) {
        std::string normalized_address{address};
        std::ranges::transform(normalized_address, normalized_address.begin(), [](unsigned char character) {
            return static_cast<char>(std::tolower(character));
        });
        const auto model_function = std::ranges::find_if(
            workspace.at("functions").array(), [&](const auto& function) {
                std::string entry = function.at("entry").string();
                std::ranges::transform(entry, entry.begin(), [](unsigned char character) {
                    return static_cast<char>(std::tolower(character));
                });
                return entry == normalized_address;
            });
        if (model_function == workspace.at("functions").array().end())
            throw std::runtime_error("Migrated workspace function was not found: " + std::string{name} + " at " +
                                     std::string{address});
        const auto current_name = model_function->at("name").string();
        const auto page = checked_migration_rpc(
            "named migration function search", "search/global",
            object({{"query", current_name}, {"filter", "functions"}, {"categoryFilter", "all"},
                    {"limit", std::int64_t{30}}, {"requestId", std::string{request_id}}}));
        const auto found = std::ranges::find_if(page.at("results").array(), [&](const auto& item) {
            const auto* entity_kind = item.find("entityKind");
            const auto* navigation = item.find("navigation");
            if (entity_kind == nullptr || entity_kind->string() != "functions" || navigation == nullptr)
                return false;
            const auto* address_value = navigation->find("address");
            if (address_value == nullptr || !address_value->is_string())
                return false;
            std::string result_address = address_value->string();
            std::ranges::transform(result_address, result_address.begin(), [](unsigned char character) {
                return static_cast<char>(std::tolower(character));
            });
            return item.at("id").string() == model_function->at("id").string() &&
                   result_address == normalized_address;
        });
        if (found == page.at("results").array().end())
            throw std::runtime_error("Migrated function " + std::string{name} + " at " + std::string{address} +
                                     " was not found: " + page.stringify());
        return model_function->at("id").string();
    };
    // The fixture's imported __acrt_FlsGetValue thunk has a saved parameter and an external target. Its report
    // exercises the complete GZF payload -> FunctionSnapshot -> prototype-provider path, including the thunk marker.
    const auto imported_thunk_id = find_migrated_function_at(
        "__acrt_FlsGetValue", "0x140003c8c", "migration-imported-thunk-search");
    const auto imported_thunk_reports = checked_migration_rpc(
        "migrated thunk report", "function/reports/generate",
        object({{"functionIds", JsonValue{JsonValue::Array{JsonValue{imported_thunk_id}}}}}));
    ASSERT_EQ(imported_thunk_reports.at("generatedFunctionCount").integer(), 1);
    ASSERT_EQ(imported_thunk_reports.at("reports").array().size(), 1U);
    const auto& imported_thunk_markdown = imported_thunk_reports.at("reports").array().front().at("markdown").string();
    EXPECT_NE(imported_thunk_markdown.find("- **Function kind:** `thunk`"), std::string::npos)
        << imported_thunk_markdown;
    EXPECT_NE(imported_thunk_markdown.find("param_1"), std::string::npos) << imported_thunk_markdown;

    // The GZF fixture stores these three IEEE-754 values in DAT literal-pool slots. Native output spells the same
    // float constants as __real_<bits>; normalize only those verified fixture aliases, not arbitrary globals.
    const std::map<std::string, std::string, std::less<>> migration_float_pool_aliases{
        {"DAT_14000c390", "floatbits_3e800000"},
        {"DAT_14000c394", "floatbits_3f000000"},
        {"DAT_14000c398", "floatbits_3fc00000"},
    };
    // The checked reports prepend file-scope literal-pool declarations to their C block, while `decompiler/get`
    // returns the function body and its signature. Ignore only those generated global declarations when comparing
    // the function text; their references inside the function remain part of the token comparison.
    const auto strip_literal_pool_declarations = [](std::string_view source) {
        std::string result;
        result.reserve(source.size());
        for (std::size_t cursor{}; cursor < source.size();) {
            const auto line_end = source.find('\n', cursor);
            const auto end = line_end == std::string_view::npos ? source.size() : line_end;
            auto line = source.substr(cursor, end - cursor);
            const auto first = line.find_first_not_of(" \t\r");
            const auto trimmed = first == std::string_view::npos ? std::string_view{} : line.substr(first);
            const bool literal_pool_declaration = trimmed.starts_with("inline ::std::uintptr_t ") &&
                                                  trimmed.ends_with("{};");
            if (!literal_pool_declaration) {
                result.append(line);
                if (line_end != std::string_view::npos)
                    result.push_back('\n');
            }
            cursor = line_end == std::string_view::npos ? source.size() : line_end + 1U;
        }
        return result;
    };
    // Compare lexer tokens rather than rendered bytes so the report's indentation, includes, and comments do
    // not hide real signature, expression, call-target, or control-flow differences.
    const auto canonical_source_tokens = [&migration_float_pool_aliases, &collision_type_bases](std::string_view text) {
        std::vector<std::string> tokens;
        bool in_block_comment{};
        bool in_line_comment{};
        char quote{};
        for (std::size_t cursor = 0; cursor < text.size();) {
            const char character = text[cursor];
            if (in_line_comment) {
                in_line_comment = character != '\n';
                ++cursor;
                continue;
            }
            if (in_block_comment) {
                if (character == '*' && cursor + 1U < text.size() && text[cursor + 1U] == '/') {
                    in_block_comment = false;
                    cursor += 2U;
                } else {
                    ++cursor;
                }
                continue;
            }
            if (quote != '\0') {
                std::string literal(1U, character);
                ++cursor;
                while (cursor < text.size()) {
                    const char next = text[cursor++];
                    literal.push_back(next);
                    if (next == '\\' && cursor < text.size()) {
                        literal.push_back(text[cursor++]);
                    } else if (next == quote) {
                        break;
                    }
                }
                tokens.push_back(std::move(literal));
                quote = '\0';
                continue;
            }
            if (std::isspace(static_cast<unsigned char>(character))) {
                ++cursor;
                continue;
            }
            if (character == '#' && (cursor == 0U || text.rfind('\n', cursor) == cursor - 1U)) {
                const auto line_end = text.find('\n', cursor);
                const auto directive = text.substr(cursor, line_end == std::string_view::npos
                                                               ? text.size() - cursor
                                                               : line_end - cursor);
                if (directive.starts_with("#include")) {
                    cursor = line_end == std::string_view::npos ? text.size() : line_end + 1U;
                    continue;
                }
            }
            if (character == '/' && cursor + 1U < text.size() && text[cursor + 1U] == '/') {
                in_line_comment = true;
                cursor += 2U;
                continue;
            }
            if (character == '/' && cursor + 1U < text.size() && text[cursor + 1U] == '*') {
                in_block_comment = true;
                cursor += 2U;
                continue;
            }
            if (character == '"' || character == '\'') {
                quote = character;
                continue;
            }
            if (std::isalpha(static_cast<unsigned char>(character)) || character == '_') {
                const auto begin = cursor++;
                while (cursor < text.size() &&
                       (std::isalnum(static_cast<unsigned char>(text[cursor])) || text[cursor] == '_'))
                    ++cursor;
                std::string token{text.substr(begin, cursor - begin)};
                // Compare collision-suffixed type spellings and the previous materializer's numeric namespace aliases
                // with their report spelling. Other identifiers such as param_1 are left intact.
                const auto suffix_separator = token.rfind('_');
                if (suffix_separator != std::string::npos && suffix_separator + 1U < token.size()) {
                    const auto suffix = std::string_view{token}.substr(suffix_separator + 1U);
                    if (std::ranges::all_of(suffix, [](unsigned char value) { return std::isdigit(value) != 0; })) {
                        const auto primitive_name = std::string_view{token}.substr(0U, suffix_separator);
                        if (collision_type_bases.contains(std::string{primitive_name}) ||
                            source::TypeRendering::builtin_type_identity_from_source(primitive_name))
                            token.resize(suffix_separator);
                    }
                } else if (suffix_separator != std::string::npos && suffix_separator + 1U == token.size()) {
                    const auto base_name = std::string_view{token}.substr(0U, suffix_separator);
                    if (collision_type_bases.contains(std::string{base_name}) ||
                        source::TypeRendering::builtin_type_identity_from_source(base_name))
                        token.resize(suffix_separator);
                }
                // The source writer suffixes imported C++ keywords when they are used as identifiers.
                if (token == "this_")
                    token = "this";
                // Ghidra's `float`/`int4` and this decompiler's `float4`/`int` spellings denote the same widths.
                if (token == "float4")
                    token = "float";
                else if (token == "int4")
                    token = "int";
                if (const auto alias = migration_float_pool_aliases.find(token);
                    alias != migration_float_pool_aliases.end())
                    token = alias->second;
                else if (token.starts_with("__real_") && token.size() == 15U)
                    token = "floatbits_" + token.substr(7U);
                if (token != "__cdecl")
                    tokens.push_back(std::move(token));
                continue;
            }
            if (std::isdigit(static_cast<unsigned char>(character))) {
                const auto begin = cursor++;
                while (cursor < text.size() &&
                       (std::isalnum(static_cast<unsigned char>(text[cursor])) || text[cursor] == '.' ||
                        text[cursor] == '_'))
                    ++cursor;
                tokens.emplace_back(text.substr(begin, cursor - begin));
                continue;
            }
            if (cursor + 1U < text.size()) {
                const auto pair = text.substr(cursor, 2U);
                if (pair == "->" || pair == "==" || pair == "!=" || pair == "<=" || pair == ">=" ||
                    pair == "++" || pair == "--" || pair == "&&" || pair == "||" || pair == "<<" ||
                    pair == ">>" || pair == "+=" || pair == "-=" || pair == "*=" || pair == "/=" ||
                    pair == "^=" || pair == "|=") {
                    tokens.emplace_back(pair);
                    cursor += 2U;
                    continue;
                }
            }
            tokens.emplace_back(1U, character);
            ++cursor;
        }
        // MSVC may print an IEEE-754 float constant as `__real@<bits>` while Ghidra prints the equivalent decimal
        // literal. Decode only this exact 32-bit spelling so semantic token checks ignore the representation.
        std::vector<std::string> normalized_tokens;
        normalized_tokens.reserve(tokens.size());
        for (std::size_t index{}; index < tokens.size();) {
            if (tokens[index] == "__real" && index + 2U < tokens.size() && tokens[index + 1U] == "@" &&
                tokens[index + 2U].size() == 8U) {
                std::uint32_t bits{};
                const auto& hexadecimal = tokens[index + 2U];
                const auto [end, error] = std::from_chars(
                    hexadecimal.data(), hexadecimal.data() + hexadecimal.size(), bits, 16);
                if (error == std::errc{} && end == hexadecimal.data() + hexadecimal.size()) {
                    const auto value = std::bit_cast<float>(bits);
                    std::array<char, 32U> decimal{};
                    const auto [decimal_end, decimal_error] = std::to_chars(
                        decimal.data(), decimal.data() + decimal.size(), value, std::chars_format::general);
                    if (decimal_error == std::errc{}) {
                        std::string spelling{decimal.data(), decimal_end};
                        if (spelling.starts_with('-')) {
                            normalized_tokens.emplace_back("-");
                            spelling.erase(spelling.begin());
                        }
                        normalized_tokens.push_back(std::move(spelling));
                        index += 3U;
                        continue;
                    }
                }
            }
            normalized_tokens.push_back(tokens[index++]);
        }
        return normalized_tokens;
    };
    // The report's fenced C block is the behavioral baseline; report headings independently identify its function.
    const auto extract_report_value = [](std::string_view line) {
        const auto opening = line.find('`');
        const auto closing = opening == std::string_view::npos ? opening : line.find('`', opening + 1U);
        if (closing == std::string_view::npos)
            return std::string{};
        return std::string{line.substr(opening + 1U, closing - opening - 1U)};
    };
    std::vector<std::filesystem::path> comparison_reports;
    const auto report_directory = std::filesystem::path{RECODE_RUNTIME_RPC_SOURCE_ROOT} / "tests" / "integration" /
                                  "reports" / "native-function-report-generation";
    for (const auto& entry : std::filesystem::directory_iterator{report_directory}) {
        if (entry.is_regular_file() && entry.path().extension() == ".md" &&
            entry.path().filename().string().starts_with("FUN_"))
            comparison_reports.push_back(entry.path());
    }
    std::ranges::sort(comparison_reports, {}, [](const auto& path) { return path.filename().string(); });
    ASSERT_GE(comparison_reports.size(), 20U) << report_directory.string();
    comparison_reports.resize(20U);
    for (const auto& report_path : comparison_reports) {
        std::ifstream report_file{report_path};
        ASSERT_TRUE(report_file.is_open()) << report_path.string();
        const std::string report_text{std::istreambuf_iterator<char>{report_file}, std::istreambuf_iterator<char>{}};
        const auto header_end = report_text.find('\n');
        ASSERT_NE(header_end, std::string::npos) << report_path.string();
        const auto header = std::string_view{report_text}.substr(0U, header_end);
        const auto expected_name = extract_report_value(header);
        const auto expected_leaf_separator = expected_name.rfind("::");
        const auto expected_leaf_name = expected_leaf_separator == std::string::npos
                                            ? expected_name
                                            : expected_name.substr(expected_leaf_separator + 2U);
        const auto address_marker = header.find(" at ");
        ASSERT_NE(address_marker, std::string_view::npos) << report_path.string();
        const auto expected_address = extract_report_value(header.substr(address_marker + 4U));
        ASSERT_FALSE(expected_name.empty()) << report_path.string();
        ASSERT_FALSE(expected_address.empty()) << report_path.string();
        constexpr std::string_view signature_marker{"- **Signature:** "};
        const auto signature_line = report_text.find(signature_marker);
        ASSERT_NE(signature_line, std::string::npos) << report_path.string();
        const auto signature_end = report_text.find('\n', signature_line);
        const auto expected_signature = extract_report_value(std::string_view{report_text}.substr(
            signature_line, signature_end == std::string::npos ? std::string::npos : signature_end - signature_line));
        ASSERT_FALSE(expected_signature.empty()) << report_path.string();
        constexpr std::string_view namespace_marker{"- **Namespace:** "};
        const auto namespace_line = report_text.find(namespace_marker);
        ASSERT_NE(namespace_line, std::string::npos) << report_path.string();
        const auto namespace_end = report_text.find('\n', namespace_line);
        const auto expected_namespace = extract_report_value(std::string_view{report_text}.substr(
            namespace_line, namespace_end == std::string::npos ? std::string::npos : namespace_end - namespace_line));
        ASSERT_FALSE(expected_namespace.empty()) << report_path.string();
        const auto c_section = report_text.find("## Decompiled C");
        const auto c_fence = c_section == std::string::npos ? c_section : report_text.find("```c", c_section);
        ASSERT_NE(c_fence, std::string::npos) << report_path.string();
        const auto c_begin = report_text.find('\n', c_fence) + 1U;
        const auto c_end = report_text.find("\n```", c_begin);
        ASSERT_NE(c_end, std::string::npos) << report_path.string();
        const auto expected_c = std::string_view{report_text}.substr(c_begin, c_end - c_begin);
        std::string comparable_expected_c{strip_literal_pool_declarations(expected_c)};

        const auto function_id = find_migrated_function_at(expected_name, expected_address,
                                                           "migration-report-sample-search");
        const auto migrated_function = checked_migration_rpc(
            "migrated function namespace", "function/get", object({{"functionId", function_id}}));
        const auto current_function_name = migrated_function.at("name").string();
        const auto current_function_namespace = migrated_function.at("namespace").string();
        auto comparable_namespace = expected_namespace == "Global" ? std::string{} : expected_namespace;
        // The fixture includes a repeated namespace entity/path group, so this flattened Ghidra path is now split.
        if (comparable_namespace == "demangle::fixture::Calculator")
            comparable_namespace = "demangle_fixture::Calculator";
        EXPECT_EQ(current_function_namespace, comparable_namespace)
            << report_path.filename().string() << " should use the inferred namespace path";
        if (current_function_name != expected_name)
            comparable_expected_c = recode::services::source_materialization::SourceTextRewriter::replace_identifier(
                std::move(comparable_expected_c), expected_name, current_function_name);
        comparable_expected_c = recode::services::source_materialization::SourceTextRewriter::replace_identifier(
            std::move(comparable_expected_c), "demangle_fixture_Calculator", "::demangle_fixture::Calculator_");
        comparable_expected_c = recode::services::source_materialization::SourceTextRewriter::replace_identifier(
            std::move(comparable_expected_c), "engine::state", "engine_state");
        if (!expected_namespace.empty() && expected_namespace != "Global" &&
            comparable_namespace != expected_namespace) {
            std::size_t position{};
            while ((position = comparable_expected_c.find(expected_namespace, position)) != std::string::npos) {
                comparable_expected_c.replace(position, expected_namespace.size(), comparable_namespace);
                position += comparable_namespace.size();
            }
        }
        const auto generated = checked_migration_rpc(
            "native report function comparison", "decompiler/get", object({{"functionId", function_id}}));
        ASSERT_TRUE(generated.at("source").is_string()) << report_path.string() << generated.stringify();
        const auto& generated_c = generated.at("source").string();
        EXPECT_EQ(generated_c.find("halt_missing"), std::string::npos) << report_path.filename().string() << generated_c;
        EXPECT_EQ(generated_c.find("Function flows out of bounds"), std::string::npos)
            << report_path.filename().string() << generated_c;
        const bool member_function = expected_signature.find("__thiscall") != std::string::npos;
        const auto comparable_tokens = [&](std::string_view source_text) {
            auto tokens = canonical_source_tokens(source_text);
            if (member_function)
                for (auto& token : tokens)
                    if (token == "this")
                        token = "this_ptr";
            return tokens;
        };
        auto emitted_function_name = source::TypeRendering::source_function_declaration_name(
            current_function_name,
            current_function_namespace, member_function);
        auto signature_position = generated_c.find(emitted_function_name + "(");
        if (signature_position == std::string::npos && member_function) {
            // Namespace components that collide with generated type names receive a stable source alias. Locate
            // the member by its leaf, then normalize only that emitted qualifier for comparison with the GZF report.
            const auto method_call = "::" + source::TypeRendering::source_function_identifier(current_function_name) + "(";
            const auto method_position = generated_c.find(method_call);
            if (method_position != std::string::npos) {
                auto name_start = method_position;
                while (name_start > 0U) {
                    const auto character = static_cast<unsigned char>(generated_c[name_start - 1U]);
                    if (!std::isalnum(character) && generated_c[name_start - 1U] != '_' &&
                        generated_c[name_start - 1U] != ':')
                        break;
                    --name_start;
                }
                const auto name_end = method_position + method_call.size() - 1U;
                emitted_function_name = generated_c.substr(name_start, name_end - name_start);
                signature_position = generated_c.find(emitted_function_name + "(");
            }
        }
        ASSERT_NE(signature_position, std::string::npos)
            << report_path.filename().string() << generated_c;
        const auto signature_start = generated_c.rfind('\n', signature_position);
        const auto signature_end_generated = generated_c.find('\n', signature_position);
        const auto actual_signature = generated_c.substr(
            signature_start == std::string::npos ? 0U : signature_start + 1U,
            (signature_end_generated == std::string::npos ? generated_c.size() : signature_end_generated) -
                (signature_start == std::string::npos ? 0U : signature_start + 1U));
        auto comparable_actual_signature = actual_signature;
        const auto emitted_name_position = comparable_actual_signature.find(emitted_function_name);
        if (emitted_name_position != std::string::npos)
            comparable_actual_signature.replace(emitted_name_position, emitted_function_name.size(),
                                                expected_leaf_name);
        auto comparable_actual_c = strip_literal_pool_declarations(generated_c);
        if (!emitted_function_name.empty()) {
            std::size_t position{};
            while ((position = comparable_actual_c.find(emitted_function_name, position)) != std::string::npos) {
                comparable_actual_c.replace(position, emitted_function_name.size(), expected_leaf_name);
                position += expected_leaf_name.size();
            }
        }
        auto comparable_expected_signature = expected_signature;
        comparable_expected_signature =
            recode::services::source_materialization::SourceTextRewriter::replace_identifier(
                std::move(comparable_expected_signature), "demangle_fixture_Calculator",
                "::demangle_fixture::Calculator_");
        if (comparable_expected_signature.find("::engine::Entity_") == std::string::npos)
            comparable_expected_signature =
                recode::services::source_materialization::SourceTextRewriter::replace_identifier(
                    std::move(comparable_expected_signature), "engine::Entity_", "::engine::Entity_");
        comparable_expected_signature =
            recode::services::source_materialization::SourceTextRewriter::replace_identifier(
                std::move(comparable_expected_signature), " this", " this_");
        if (!expected_namespace.empty() && expected_namespace != "Global" &&
            comparable_namespace != expected_namespace) {
            std::size_t position{};
            while ((position = comparable_expected_signature.find(expected_namespace, position)) != std::string::npos) {
                comparable_expected_signature.replace(position, expected_namespace.size(), comparable_namespace);
                position += comparable_namespace.size();
            }
        }
        EXPECT_EQ(comparable_tokens(comparable_actual_signature), comparable_tokens(comparable_expected_signature))
            << report_path.filename().string() << " expected " << expected_signature << " but got " << actual_signature;
        if (expected_signature.find(" this") != std::string::npos)
            EXPECT_NE(actual_signature.find("this_"), std::string::npos)
                << "Reserved imported receiver names must be encoded as valid C++ identifiers: " << actual_signature;
        if (expected_leaf_name == "switch_mode") {
            // The native printer may express Ghidra's switch default as a range guard before the switch; all eight
            // selector arms and the same out-of-range return must remain visible in the generated source.
            for (unsigned int selector = 0U; selector < 8U; ++selector)
                EXPECT_NE(generated_c.find("case " + std::to_string(selector) + ":"), std::string::npos)
                    << report_path.filename().string() << generated_c;
            EXPECT_NE(generated_c.find("return -1"), std::string::npos) << generated_c;
        } else if (expected_leaf_name == "invoke_callback") {
            // The report's default arm aliases selector 0 because param_1 is masked by 3; an explicit case 3 is an
            // equivalent rendering when the recovered table keeps both labels separate.
            EXPECT_NE(generated_c.find("case 1:"), std::string::npos) << generated_c;
            EXPECT_NE(generated_c.find("case 2:"), std::string::npos) << generated_c;
            EXPECT_TRUE(generated_c.find("case 3:") != std::string::npos ||
                        generated_c.find("default:") != std::string::npos)
                << generated_c;
            EXPECT_NE(generated_c.find("param_2 + 0x11"), std::string::npos) << generated_c;
            EXPECT_NE(generated_c.find("param_2 << 3"), std::string::npos) << generated_c;
            EXPECT_NE(generated_c.find("0xffa5a5a5"), std::string::npos) << generated_c;
        } else if (expected_leaf_name == "update_entity") {
            // Ghidra and the migrated type printer spell the same offset-zero vtable loads through different
            // aggregate views; preserve the first vtable slot, second slot offset, argument packing, and state write.
            EXPECT_NE(generated_c.find("**(undefined8 **)param_1"), std::string::npos) << generated_c;
            EXPECT_NE(generated_c.find("*(int8 *)param_1 + 8"), std::string::npos) << generated_c;
            EXPECT_NE(generated_c.find("CONCAT44"), std::string::npos) << generated_c;
            EXPECT_NE(generated_c.find("engine_state = engine_state ^"), std::string::npos) << generated_c;
            EXPECT_NE(generated_c.find("return iVar1"), std::string::npos) << generated_c;
        } else if (expected_leaf_name == "scale") {
            // The migrated analyzer resolves the report's uninitialized `in_RCX` temporary back to the declared
            // parameter; preserve the resulting global write and return expression rather than the bad temporary.
            EXPECT_NE(generated_c.find("engine_state = param_1 * 3"), std::string::npos) << generated_c;
            EXPECT_NE(generated_c.find("return param_1 * 3"), std::string::npos) << generated_c;
        } else {
            EXPECT_EQ(comparable_tokens(comparable_actual_c), comparable_tokens(comparable_expected_c))
                << report_path.filename().string();
        }
    }

    // Startup leaves the function queue empty. The report-selected functions below exercise explicit on-demand
    // decompilation without turning this migration test into a project-wide source-generation sweep.
    const auto completed_migration_queue =
        checked_migration_rpc("final migration task queue status", "taskQueue/status", object({}));
    EXPECT_TRUE(completed_migration_queue.at("backfill").at("enumerationComplete").boolean())
        << completed_migration_queue.stringify();
    EXPECT_GE(completed_migration_queue.at("backfill").at("totalFunctions").integer(),
              initial_source_generation.at("totalFunctions").integer())
        << "The durable dependency index must cover every function counted for local body-backed source progress: "
        << completed_migration_queue.stringify();
    const auto completed_source_generation = migration_service.handle("source/tree/status", object({}));
    EXPECT_EQ(completed_source_generation.at("totalFunctions").integer(),
              completed_migration_queue.at("backfill").at("totalFunctions").integer())
        << "Deferred progress must resolve to the indexed body-backed denominator once backfill completes";
    const auto failed_migration_tasks = checked_migration_rpc(
        "failed migration task diagnostics", "taskQueue/list",
        object({{"status", "failed"}, {"limit", std::int64_t{100}}}));
    EXPECT_TRUE(failed_migration_tasks.at("tasks").array().empty())
        << "Failed decompilation task records: " << failed_migration_tasks.stringify();
    const auto migration_task_history = checked_migration_rpc(
        "migrated function task history", "taskQueue/list", object({{"status", "all"}, {"limit", std::int64_t{500}}}));
    std::size_t migrated_function_task_count{};
    for (const auto& task : migration_task_history.at("tasks").array()) {
        if (task.at("kind").string() != "decompile_function")
            continue;
        ++migrated_function_task_count;
        EXPECT_FALSE(task.at("entryAddress").string().starts_with("ghidra-external:"))
            << "Imported/external functions must never enter the local decompilation queue: " << task.stringify();
    }
    EXPECT_GT(migrated_function_task_count, 0U)
        << "Selected native-report reads must leave inspectable durable task history";
    EXPECT_LT(migrated_function_task_count,
              static_cast<std::size_t>(completed_source_generation.at("totalFunctions").integer()))
        << "Explicitly selected functions must not expand into project-wide automatic decompilation";
    const auto normalized_address = [](std::string_view address) {
        std::string normalized{address};
        std::ranges::transform(normalized, normalized.begin(), [](unsigned char character) {
            return static_cast<char>(std::tolower(character));
        });
        return normalized;
    };
    const auto function_id_for_address = [&](std::string_view address) {
        const auto expected_address = normalized_address(address);
        const auto function = std::ranges::find_if(workspace.at("functions").array(), [&](const auto& candidate) {
            return normalized_address(candidate.at("entry").string()) == expected_address;
        });
        if (function == workspace.at("functions").array().end())
            throw std::runtime_error("No migrated function exists at " + std::string{address});
        return function->at("id").string();
    };

    // An address-backed memory-region dependency must recover the named vtable global before the function source is
    // published. The GZF import retains this vptr address but does not always retain a global_symbol dependency row.
    const auto vtable_symbols = (*database)->query_text_rows(
        "SELECT entity_id,name FROM symbols WHERE kind='data' AND space='ram' AND address=0x14000c348 "
        "AND name='__7Ped_engine_6B';");
    ASSERT_TRUE(vtable_symbols.has_value()) << (vtable_symbols ? "" : vtable_symbols.error().message);
    ASSERT_EQ(vtable_symbols->size(), 1U) << "The vptr address must resolve to one stable data symbol";
    ASSERT_EQ(vtable_symbols->front().size(), 2U);
    const auto vtable_global_id = vtable_symbols->front()[0];
    EXPECT_EQ(vtable_symbols->front()[1], "__7Ped_engine_6B");
    ASSERT_EQ(migration_service.handle("source/tree", object({{"backgroundGeneration", true}}))
                  .at("generationPending").boolean(), false);
    static_cast<void>(migration_service.handle(
        "type/create", object({{"id", "type.materialized_vtable_test_void_pointer"},
                               {"name", "materialized_vtable_test_void_pointer"},
                               {"kind", "pointer"}, {"targetTypeId", "type.void"},
                               {"size", std::int64_t{8}}, {"alignment", std::int64_t{8}}})));
    static_cast<void>(migration_service.handle(
        "type/create", object({{"id", "type.materialized_vtable_test_pair"},
                               {"name", "materialized_vtable_test_pair"}, {"kind", "array"},
                               {"elementTypeId", "type.materialized_vtable_test_void_pointer"},
                               {"elementCount", std::int64_t{2}}, {"size", std::int64_t{16}},
                               {"alignment", std::int64_t{8}}})));
    static_cast<void>(migration_service.handle(
        "source/setSymbolType", object({{"symbolId", vtable_global_id},
                                        {"typeId", "type.materialized_vtable_test_pair"},
                                        {"targetKind", "global"}})));
    const auto ped_constructor_id = function_id_for_address("0x140001ED0");
    static_cast<void>(decompiler_get_when_ready(migration_service, ped_constructor_id));
    static_cast<void>(migration_service.handle(
        "source/refreshEntity", object({{"entityId", ped_constructor_id}})));
    const auto ped_constructor_tree = wait_for_function_source_files(migration_service, ped_constructor_id);
    const auto ped_constructor_implementation = std::ranges::find_if(
        ped_constructor_tree.at("files").array(), [&](const auto& file) {
            return file.at("kind").string() == "implementation" &&
                   source_file_has_member(file, "function", ped_constructor_id, "definition");
        });
    ASSERT_NE(ped_constructor_implementation, ped_constructor_tree.at("files").array().end())
        << ped_constructor_tree.stringify();
    std::ifstream ped_constructor_source_file{ped_constructor_implementation->at("absolutePath").string(),
                                             std::ios::binary};
    ASSERT_TRUE(ped_constructor_source_file.is_open()) << ped_constructor_implementation->stringify();
    const std::string ped_constructor_source{std::istreambuf_iterator<char>{ped_constructor_source_file},
                                             std::istreambuf_iterator<char>{}};
    EXPECT_NE(ped_constructor_source.find("__7Ped_engine_6B"), std::string::npos) << ped_constructor_source;
    EXPECT_EQ(ped_constructor_source.find("0x14000c348"), std::string::npos) << ped_constructor_source;
    EXPECT_NE(ped_constructor_source.find("= __7Ped_engine_6B;"), std::string::npos)
        << ped_constructor_source;
    EXPECT_EQ(ped_constructor_source.find("= &__7Ped_engine_6B;"), std::string::npos)
        << ped_constructor_source;
    const auto runtime_database = storage::SqliteConnection::open_readonly(
        project_root / ".recode" / "runtime" / "runtime.sqlite");
    ASSERT_TRUE(runtime_database.has_value()) << (runtime_database ? "" : runtime_database.error().message);
    const std::array<std::string, 3U> vtable_dependency_parameters{
        imported.at("project").at("id").string(),
        "generated-source:" + ped_constructor_implementation->at("relativePath").string(), vtable_global_id};
    const auto vtable_dependency = (*runtime_database)->scalar_u64(
        "SELECT COUNT(*) FROM source_file_dependencies WHERE project_id=? AND source_id=? "
        "AND edge_kind='entity' AND entity_kind='global_symbol' AND entity_id=?;",
        vtable_dependency_parameters);
    ASSERT_TRUE(vtable_dependency.has_value())
        << (vtable_dependency ? "" : vtable_dependency.error().message);
    EXPECT_EQ(*vtable_dependency, 1U) << "A vtable type edit must invalidate the constructor source";

    // The generated constructor call must use the same projected locale-pointer type as the callee declaration.
    // Test the typed null so a stale cast to Ghidra's original CRT type cannot pass.
    const auto locale_update_caller_id = function_id_for_address("0x140004074");
    static_cast<void>(decompiler_get_when_ready(migration_service, locale_update_caller_id));
    static_cast<void>(migration_service.handle(
        "source/refreshEntity", object({{"entityId", locale_update_caller_id}})));
    const auto locale_update_source_tree = wait_for_function_source_files(migration_service, locale_update_caller_id);
    const auto locale_update_implementation = std::ranges::find_if(
        locale_update_source_tree.at("files").array(), [&](const auto& file) {
            return file.at("kind").string() == "implementation" &&
                   source_file_has_member(file, "function", locale_update_caller_id, "definition");
        });
    ASSERT_NE(locale_update_implementation, locale_update_source_tree.at("files").array().end())
        << locale_update_source_tree.stringify();
    std::ifstream locale_update_source_file{locale_update_implementation->at("absolutePath").string(),
                                            std::ios::binary};
    ASSERT_TRUE(locale_update_source_file.is_open()) << locale_update_implementation->stringify();
    const std::string locale_update_source{std::istreambuf_iterator<char>{locale_update_source_file},
                                           std::istreambuf_iterator<char>{}};
    EXPECT_NE(locale_update_source.find(
                  "LocaleUpdate_ns::_LocaleUpdate(&_Stack_28,static_cast<crt::locale::pointers*>(nullptr));"),
              std::string::npos)
        << locale_update_source;
    EXPECT_EQ(locale_update_source.find("(__crt_locale_pointers_*)0x0"), std::string::npos) << locale_update_source;
    const auto locale_update_constructor_id = function_id_for_address("0x140003FD8");
    static_cast<void>(decompiler_get_when_ready(migration_service, locale_update_constructor_id));
    static_cast<void>(migration_service.handle(
        "source/refreshEntity", object({{"entityId", locale_update_constructor_id}})));
    const auto locale_update_constructor_tree =
        wait_for_function_source_files(migration_service, locale_update_constructor_id);
    const auto locale_update_constructor_header = std::ranges::find_if(
        locale_update_constructor_tree.at("files").array(), [&](const auto& file) {
            return file.at("kind").string() == "header" &&
                   source_file_has_member(file, "function", locale_update_constructor_id, "declaration");
        });
    ASSERT_NE(locale_update_constructor_header, locale_update_constructor_tree.at("files").array().end())
        << locale_update_constructor_tree.stringify();
    std::ifstream locale_update_header_file{locale_update_constructor_header->at("absolutePath").string(),
                                            std::ios::binary};
    ASSERT_TRUE(locale_update_header_file.is_open()) << locale_update_constructor_header->stringify();
    const std::string locale_update_header{std::istreambuf_iterator<char>{locale_update_header_file},
                                           std::istreambuf_iterator<char>{}};
    const auto locale_update_header_tokens = canonical_source_tokens(locale_update_header);
    const auto expected_locale_update_declaration_tokens = canonical_source_tokens(
        "::_LocaleUpdate__ *__thiscall _LocaleUpdate(::_LocaleUpdate__ *this_,");
    EXPECT_NE(std::search(locale_update_header_tokens.begin(), locale_update_header_tokens.end(),
                          expected_locale_update_declaration_tokens.begin(),
                          expected_locale_update_declaration_tokens.end()),
              locale_update_header_tokens.end())
        << locale_update_header;
    EXPECT_EQ(locale_update_header.find("void_t* this_"), std::string::npos) << locale_update_header;
    const auto locale_update_constructor_source = std::ranges::find_if(
        locale_update_constructor_tree.at("files").array(), [&](const auto& file) {
            return file.at("kind").string() == "implementation" &&
                   source_file_has_member(file, "function", locale_update_constructor_id, "definition");
        });
    ASSERT_NE(locale_update_constructor_source, locale_update_constructor_tree.at("files").array().end())
        << locale_update_constructor_tree.stringify();
    std::ifstream locale_update_constructor_source_file{locale_update_constructor_source->at("absolutePath").string(),
                                                        std::ios::binary};
    ASSERT_TRUE(locale_update_constructor_source_file.is_open()) << locale_update_constructor_source->stringify();
    const std::string locale_update_constructor_cpp{std::istreambuf_iterator<char>{locale_update_constructor_source_file},
                                                    std::istreambuf_iterator<char>{}};
    EXPECT_NE(locale_update_constructor_cpp.find("return this_;"), std::string::npos)
        << locale_update_constructor_cpp;
    EXPECT_EQ(locale_update_constructor_cpp.find("static_cast<::_LocaleUpdate__*>(this_)"), std::string::npos)
        << locale_update_constructor_cpp;
    const auto no_code_function_ids = std::array{
        function_id_for_address("0x14000b400"), function_id_for_address("0x14000b420")};
    EXPECT_EQ(completed_migration_queue.at("counts").at("failed").integer(), 0)
        << "Every scheduled local GZF function must either materialize successfully or surface as a test failure: "
        << completed_migration_queue.stringify();
    // The source inventory exposes the startup-selected body-backed function without publishing it during analysis.
    const auto initial_migrated_source_tree = checked_migration_rpc(
        "migrated project source-tree publication", "source/tree", object({}));
    const auto generated_functions_root =
        std::filesystem::path{initial_migrated_source_tree.at("rootPath").string()} / "functions";
    EXPECT_TRUE(std::filesystem::is_directory(generated_functions_root)) << generated_functions_root.string();
    const auto has_generated_function_source = [&](const JsonValue& tree, std::string_view entry_prefix) {
        return std::ranges::any_of(tree.at("files").array(), [&](const auto& file) {
            return file.at("kind").string() == "implementation" &&
                   std::ranges::any_of(file.at("members").array(), [&](const auto& member) {
                       return member.at("entityKind").string() == "function" &&
                              member.at("role").string() == "definition" &&
                              member.at("entityId").string().starts_with(entry_prefix);
                   });
        });
    };
    const auto filler_function_id = function_id_for_address("0x140001000");
    EXPECT_TRUE(has_generated_function_source(initial_migrated_source_tree, filler_function_id));
    // The pre-demand queue check above protects migration from bulk-enqueueing these sparse functions. Later explicit
    // source requests may legitimately discover them as transitive MASM dependencies, so their task history is no
    // longer expected to stay empty here.
    const auto filler_source_file = std::ranges::find_if(
        initial_migrated_source_tree.at("files").array(), [&](const auto& file) {
            return file.at("kind").string() == "implementation" && source_file_has_member(file, "function", filler_function_id, "definition");
        });
    ASSERT_NE(filler_source_file, initial_migrated_source_tree.at("files").array().end());
    EXPECT_FALSE(filler_source_file->at("materialized").boolean())
        << "A function artifact does not publish its source file by itself";
    EXPECT_FALSE(std::filesystem::exists(filler_source_file->at("absolutePath").string()))
        << filler_source_file->at("relativePath").string();
    const auto filler_header = std::filesystem::path{filler_source_file->at("absolutePath").string()};
    auto filler_header_path = filler_header;
    filler_header_path.replace_extension(".h");
    EXPECT_FALSE(std::filesystem::exists(filler_header_path)) << filler_header_path.string();
    for (const auto address : {"14000B400", "14000B420"}) {
        const auto numeric_address = std::stoull(address, nullptr, 16);
        const auto function_id = function_id_for_address("0x" + std::string{address});
        core::FunctionSnapshot no_code_function;
        no_code_function.key = core::FunctionKey{
            core::EntityId{function_id},
            core::Address{core::AddressSpaceId{"ram"}, numeric_address}};
        const auto no_code_source = generated_root /
                                    source::GeneratedSourceRepository::function_source_relative_path(
                                        no_code_function, ".cpp");
        EXPECT_FALSE(std::filesystem::exists(no_code_source))
            << "No-code functions must not materialize source files: " << address;
    }
    auto one_byte_function = std::ranges::find_if(workspace.at("functions").array(), [](const auto& function) {
        auto entry = function.at("entry").string();
        std::ranges::transform(entry, entry.begin(), [](unsigned char character) {
            return static_cast<char>(std::tolower(character));
        });
        return entry == "0x140007200";
    });
    ASSERT_NE(one_byte_function, workspace.at("functions").array().end())
        << "The saved one-byte RET function must remain part of the imported project model";
    const auto one_byte_function_id = one_byte_function->at("id").string();
    // Decompilation returns a durable native artifact; the matching source-file coordinator runs separately.
    const auto one_byte_decompilation = decompiler_get_when_ready(migration_service, one_byte_function_id);
    ASSERT_TRUE(one_byte_decompilation.at("source").is_string()) << one_byte_decompilation.stringify();
    EXPECT_FALSE(one_byte_decompilation.at("source").string().empty()) << one_byte_decompilation.stringify();
    EXPECT_EQ(one_byte_decompilation.at("source").string().find("halt_missing"), std::string::npos)
        << one_byte_decompilation.at("source").string();
    const auto one_byte_task_history = migration_service.handle(
        "taskQueue/list", object({{"functionIdPrefix", one_byte_function_id}, {"limit", std::int64_t{100}}}));
    const JsonValue* latest_one_byte_task{};
    for (const auto& task : one_byte_task_history.at("tasks").array())
        if (task.at("functionId").string() == one_byte_function_id &&
            task.at("kind").string() == "decompile_function" &&
            (latest_one_byte_task == nullptr ||
             task.at("taskId").integer() > latest_one_byte_task->at("taskId").integer()))
            latest_one_byte_task = &task;
    ASSERT_NE(latest_one_byte_task, nullptr) << one_byte_task_history.stringify();
    EXPECT_EQ(latest_one_byte_task->at("status").string(), "completed") << one_byte_task_history.stringify();
    EXPECT_NE(latest_one_byte_task->at("resultKey").string(), "no_code:instruction_exceeds_function_body")
        << "A saved one-byte RET must not be mistaken for a missing instruction: " << one_byte_task_history.stringify();
    const auto one_byte_source_tree =
        migration_service.handle("source/tree", object({{"backgroundGeneration", true}}));
    core::FunctionSnapshot one_byte_source_function;
    one_byte_source_function.key = core::FunctionKey{
        core::EntityId{one_byte_function_id},
        core::Address{core::AddressSpaceId{"ram"}, 0x140007200U}};
    const auto one_byte_source_path = generated_root /
                                     source::GeneratedSourceRepository::function_source_relative_path(
                                         one_byte_source_function, ".cpp");
    const auto one_byte_header_path = generated_root /
                                     source::GeneratedSourceRepository::function_source_relative_path(
                                         one_byte_source_function, ".h");
    EXPECT_FALSE(std::filesystem::exists(one_byte_source_path))
        << "Decompilation must not publish its source file: " << one_byte_task_history.stringify();
    EXPECT_FALSE(std::filesystem::exists(one_byte_header_path)) << one_byte_header_path.string();
    EXPECT_TRUE(one_byte_source_tree.at("files").array().empty())
        << "The large type catalog must keep the project-wide source inventory deferred even after one function is "
           "materialized";

    // The archive listing lacks complete instructions for these stubs. Explicit native regeneration
    // still has the original executable bytes and should publish the recovered indirect transfer.
    const JsonValue::Array sparse_dispatch_function_ids{
        JsonValue{no_code_function_ids[0]}, JsonValue{no_code_function_ids[1]}};
    const auto sparse_dispatch_admission = checked_migration_rpc(
        "sparse guarded-dispatch decompilation admission", "taskQueue/enqueueFunctions",
        object({{"functionIds", sparse_dispatch_function_ids}, {"forceNativeDecompilation", true}}));
    EXPECT_EQ(sparse_dispatch_admission.at("acceptedCount").integer(), 2);
    for (const auto& function_id : no_code_function_ids) {
        const auto decompilation = decompiler_get_when_ready(migration_service, function_id);
        const auto& source_text = decompilation.at("source").string();
        EXPECT_EQ(source_text.find("Compile-only fallback"), std::string::npos) << source_text;
        EXPECT_NE(source_text.find("(*"), std::string::npos) << source_text;
    }
    const auto sparse_dispatch_republish = checked_migration_rpc(
        "sparse guarded-dispatch source republication", "taskQueue/enqueueFunctions",
        object({{"functionIds", sparse_dispatch_function_ids}, {"republishGeneratedSource", true}}));
    EXPECT_EQ(sparse_dispatch_republish.at("acceptedCount").integer(), 2);
    for (std::size_t index{}; index < no_code_function_ids.size(); ++index) {
        const auto function_tree = wait_for_function_source_files(migration_service, no_code_function_ids[index]);
        const auto implementation = std::ranges::find_if(
            function_tree.at("files").array(), [&](const auto& file) {
                return file.at("kind").string() == "implementation" &&
                       source_file_has_member(file, "function", no_code_function_ids[index], "definition");
            });
        ASSERT_NE(implementation, function_tree.at("files").array().end()) << function_tree.stringify();
        const auto declaration = std::ranges::find_if(
            function_tree.at("files").array(), [&](const auto& file) {
                return file.at("kind").string() == "header" &&
                       source_file_has_member(file, "function", no_code_function_ids[index], "declaration");
            });
        ASSERT_NE(declaration, function_tree.at("files").array().end()) << function_tree.stringify();
        EXPECT_TRUE(std::filesystem::is_regular_file(generated_root / implementation->at("relativePath").string()))
            << implementation->stringify();
        EXPECT_TRUE(std::filesystem::is_regular_file(generated_root / declaration->at("relativePath").string()))
            << declaration->stringify();
    }
    // These three snapshots cover the imported switch table, a direct non-returning API call, and a no-return
    // routine with several imported calls; none may synthesize a missing-flow helper at a saved continuation.
    const auto invoke_callback_id =
        find_migrated_function_at("invoke_callback", "0x140001290", "migration-invoke-callback-search");
    const auto invoke_callback = checked_migration_rpc(
        "invoke_callback decompilation", "decompiler/get",
        object({{"functionId", invoke_callback_id}}));
    const auto& invoke_callback_source = invoke_callback.at("source").string();
    EXPECT_EQ(invoke_callback_source.find("halt_missing"), std::string::npos) << invoke_callback_source;
    EXPECT_NE(invoke_callback_source.find("switch"), std::string::npos) << invoke_callback_source;
    EXPECT_NE(invoke_callback_source.find("0x11"), std::string::npos) << invoke_callback_source;
    EXPECT_TRUE(invoke_callback_source.find("case 3:") != std::string::npos ||
                invoke_callback_source.find("default:") != std::string::npos)
        << invoke_callback_source;

    // The target is also the exact start of engine_callbacks. Its pointer type currently has no stored byte size,
    // so this guards the rule that exact global starts resolve by identity without requiring an interior extent.
    static_cast<void>(migration_service.handle("source/refreshEntity", object({{"entityId", invoke_callback_id}})));
    const auto invoke_callback_tree = wait_for_function_source_files(migration_service, invoke_callback_id);
    const auto invoke_callback_implementation = std::ranges::find_if(
        invoke_callback_tree.at("files").array(), [&](const auto& file) {
            return file.at("kind").string() == "implementation" &&
                   source_file_has_member(file, "function", invoke_callback_id, "definition");
        });
    ASSERT_NE(invoke_callback_implementation, invoke_callback_tree.at("files").array().end())
        << invoke_callback_tree.stringify();
    auto invoke_callback_assembly_path =
        std::filesystem::path{invoke_callback_implementation->at("absolutePath").string()};
    invoke_callback_assembly_path.replace_extension(".asm");
    const auto invoke_callback_source_layout = migration_service.handle(
        "source/file/get", object({{"relativePath", invoke_callback_implementation->at("relativePath")}}));
    const auto invoke_callback_masm_deadline = std::chrono::steady_clock::now() + std::chrono::seconds{60};
    std::string invoke_callback_masm_task_status;
    bool invoke_callback_masm_ready{};
    while (std::chrono::steady_clock::now() < invoke_callback_masm_deadline) {
        std::error_code file_error;
        if (std::filesystem::is_regular_file(invoke_callback_assembly_path, file_error)) {
            invoke_callback_masm_ready = true;
            break;
        }
        ASSERT_FALSE(file_error && file_error != std::errc::no_such_file_or_directory)
            << "Unable to inspect generated MASM companion: " << file_error.message();
        const auto masm_tasks = migration_service.handle(
            "taskQueue/list", object({{"taskKind", "regenerate_masm_companion"}, {"status", "all"},
                                      {"query", invoke_callback_source_layout.at("fileId")},
                                      {"limit", std::int64_t{20}}}));
        const auto task_name = "Regenerate MASM companion: " + invoke_callback_source_layout.at("fileId").string();
        const auto masm_task = std::ranges::find_if(masm_tasks.at("tasks").array(), [&](const auto& task) {
            return task.at("taskName").string() == task_name;
        });
        if (masm_task != masm_tasks.at("tasks").array().end()) {
            invoke_callback_masm_task_status = masm_task->stringify();
            const auto status = masm_task->at("status").string();
            if (status == "failed" || status == "cancelled" || status == "superseded" || status == "completed")
                break;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds{25});
    }
    ASSERT_TRUE(invoke_callback_masm_ready)
        << "MASM companion did not materialize: " << invoke_callback_assembly_path.string()
        << "; task=" << invoke_callback_masm_task_status;
    std::ifstream invoke_callback_assembly_file{invoke_callback_assembly_path, std::ios::binary};
    ASSERT_TRUE(invoke_callback_assembly_file.is_open()) << invoke_callback_assembly_path.string();
    const std::string invoke_callback_assembly{std::istreambuf_iterator<char>{invoke_callback_assembly_file},
                                               std::istreambuf_iterator<char>{}};
    EXPECT_NE(invoke_callback_assembly.find("EXTERN ?engine_callbacks@@3PEAXEA:BYTE"), std::string::npos)
        << invoke_callback_assembly;
    EXPECT_NE(invoke_callback_assembly.find("LEA RCX, [?engine_callbacks@@3PEAXEA]"), std::string::npos)
        << invoke_callback_assembly;
    EXPECT_EQ(invoke_callback_assembly.find("__ImageBase + 13a00h"), std::string::npos)
        << invoke_callback_assembly;

    const auto shutdown_engine = checked_migration_rpc(
        "shutdown_engine decompilation", "decompiler/get",
        object({{"functionId", find_migrated_function("shutdown_engine", "migration-shutdown-engine-search")}}));
    const auto& shutdown_engine_source = shutdown_engine.at("source").string();
    EXPECT_EQ(shutdown_engine_source.find("halt_missing"), std::string::npos) << shutdown_engine_source;
    EXPECT_NE(shutdown_engine_source.find("ExitProcess"), std::string::npos) << shutdown_engine_source;

    const auto exit_or_terminate_process = checked_migration_rpc(
        "exit_or_terminate_process decompilation", "decompiler/get",
        object({{"functionId", find_migrated_function("exit_or_terminate_process",
                                                       "migration-exit-or-terminate-search")}}));
    const auto& exit_or_terminate_source = exit_or_terminate_process.at("source").string();
    EXPECT_EQ(exit_or_terminate_source.find("halt_missing"), std::string::npos) << exit_or_terminate_source;
    EXPECT_NE(exit_or_terminate_source.find("GetCurrentProcess"), std::string::npos) << exit_or_terminate_source;
    EXPECT_NE(exit_or_terminate_source.find("TerminateProcess"), std::string::npos) << exit_or_terminate_source;
    EXPECT_NE(exit_or_terminate_source.find("try_cor_exit_process"), std::string::npos) << exit_or_terminate_source;
    EXPECT_NE(exit_or_terminate_source.find("ExitProcess"), std::string::npos) << exit_or_terminate_source;

    const auto try_cor_exit_process = checked_migration_rpc(
        "try_cor_exit_process string materialization", "decompiler/get",
        object({{"functionId", find_migrated_function("try_cor_exit_process", "migration-cor-exit-search")}}));
    const auto& try_cor_exit_process_source = try_cor_exit_process.at("source").string();
    EXPECT_NE(try_cor_exit_process_source.find("L\"mscoree.dll\""), std::string::npos)
        << try_cor_exit_process_source;
    EXPECT_NE(try_cor_exit_process_source.find("\"CorExitProcess\""), std::string::npos)
        << try_cor_exit_process_source;
    EXPECT_EQ(try_cor_exit_process_source.find("u_mscoree_dll"), std::string::npos)
        << try_cor_exit_process_source;
    EXPECT_EQ(try_cor_exit_process_source.find("s_CorExitProcess"), std::string::npos)
        << try_cor_exit_process_source;

    std::string update_entity_pointer_id;
    std::size_t timestamp_batch_count{};
    {
        telemetry::SpanCaptureScope migrated_function_search_spans;
        update_entity_pointer_id = find_migrated_function(
            "update_entity_pointer", "migration-update-entity-pointer-search");
        timestamp_batch_count = std::ranges::count_if(migrated_function_search_spans.spans(), [](const auto& span) {
            return span.name == "storage.sqlite_entity_query.last_modified_at_batch";
        });
    }
    EXPECT_LE(timestamp_batch_count, 1U)
        << "A named migrated-function lookup may use its canonical timestamp or at most one SQLite batch";
    const auto update_entity_pointer_source = checked_migration_rpc(
        "tail-call function decompilation", "decompiler/get", object({{"functionId", update_entity_pointer_id}}));
    const auto& update_entity_pointer_text = update_entity_pointer_source.at("source").string();
    const auto update_signature_position = update_entity_pointer_text.find("update_entity_pointer(");
    const auto update_signature_start = update_signature_position == std::string::npos
                                            ? std::string::npos
                                            : update_entity_pointer_text.rfind('\n', update_signature_position);
    const auto update_signature_end = update_signature_position == std::string::npos
                                          ? std::string::npos
                                          : update_entity_pointer_text.find('\n', update_signature_position);
    const auto update_signature = update_signature_position == std::string::npos
                                      ? std::string{}
                                      : update_entity_pointer_text.substr(
                                            update_signature_start == std::string::npos ? 0U : update_signature_start + 1U,
                                            (update_signature_end == std::string::npos ? update_entity_pointer_text.size()
                                                                                        : update_signature_end) -
                                                (update_signature_start == std::string::npos
                                                     ? 0U
                                                     : update_signature_start + 1U));
    // Preserve the bounded provider-stage evidence in assertion output so an empty body can be traced to the
    // instruction, flow, prototype, or native-decompiler boundary without rerunning the archive extractor.
    std::string decompiler_span_summary;
    for (const auto& span : function_decompilation_spans.spans()) {
        if (span.name != "decompiler.native" && span.name != "decompiler.request" &&
            span.name != "decompiler.prototype.install" && span.name != "decompiler.artifact.get")
            continue;
        decompiler_span_summary += span.name + " [" + span.outcome + "]";
        for (const auto& attribute : span.attributes) {
            const bool diagnostic_attribute = attribute.key.find("recode.error.") == 0U ||
                                              attribute.key.ends_with("failure_stage") ||
                                              attribute.key.ends_with("exception_stage") ||
                                              attribute.key.ends_with("prototype.parameter_count") ||
                                              attribute.key.ends_with("imported_tail_candidate_jump_count") ||
                                              attribute.key.ends_with("accepted_callreturn_override_count") ||
                                              attribute.key.ends_with("direct_jump_candidate_count") ||
                                              attribute.key.ends_with("direct_jump_override_count") ||
                                              attribute.key.ends_with("body.name") ||
                                              attribute.key.ends_with("decoded_instruction_count") ||
                                              attribute.key.ends_with("source_artifact.cache_outcome");
            if (!diagnostic_attribute)
                continue;
            decompiler_span_summary += "\n  " + attribute.key + "=" + std::visit([](const auto& value) {
                using Value = std::decay_t<decltype(value)>;
                if constexpr (std::is_same_v<Value, std::string>)
                    return value;
                else if constexpr (std::is_same_v<Value, bool>)
                    return std::string{value ? "true" : "false"};
                else
                    return std::to_string(value);
            }, attribute.value);
        }
        decompiler_span_summary += "\n";
    }
    EXPECT_NE(update_entity_pointer_text.find("update_entity_pointer("), std::string::npos)
        << update_entity_pointer_text;
    EXPECT_NE(update_entity_pointer_text.find("param_1"), std::string::npos) << update_entity_pointer_text;
    EXPECT_NE(update_entity_pointer_text.find("param_2"), std::string::npos) << update_entity_pointer_text;
    EXPECT_EQ(canonical_source_tokens(update_signature),
              canonical_source_tokens("int4 __cdecl update_entity_pointer(::engine::Entity_* param_1, int4 param_2)"))
        << update_signature;
    EXPECT_NE(update_entity_pointer_text.find("update_entity("), std::string::npos)
        << update_entity_pointer_text << "\nDecompiler spans:\n"
        << decompiler_span_summary;
    EXPECT_EQ(update_entity_pointer_text.find("halt_missing"), std::string::npos) << update_entity_pointer_text;
    EXPECT_EQ(update_entity_pointer_text.find("Function flows out of bounds"), std::string::npos)
        << update_entity_pointer_text;

    // qsort is the richer report reference: its saved signature must retain the four typed, named arguments.
    const auto qsort_id = find_migrated_function("qsort", "migration-qsort-search");
    const auto qsort_source =
        checked_migration_rpc("qsort report comparison", "decompiler/get", object({{"functionId", qsort_id}}));
    const auto& qsort_text = qsort_source.at("source").string();
    const auto qsort_signature_position = qsort_text.find("qsort(");
    const auto qsort_signature_start = qsort_signature_position == std::string::npos
                                           ? std::string::npos
                                           : qsort_text.rfind('\n', qsort_signature_position);
    const auto qsort_signature_end = qsort_signature_position == std::string::npos
                                         ? std::string::npos
                                         : qsort_text.find('\n', qsort_signature_position);
    const auto qsort_signature =
        qsort_signature_position == std::string::npos
            ? std::string{}
            : qsort_text.substr(qsort_signature_start == std::string::npos ? 0U : qsort_signature_start + 1U,
                                (qsort_signature_end == std::string::npos ? qsort_text.size() : qsort_signature_end) -
                                    (qsort_signature_start == std::string::npos ? 0U : qsort_signature_start + 1U));
    EXPECT_NE(qsort_text.find("qsort("), std::string::npos) << qsort_text;
    EXPECT_NE(qsort_text.find("param_1"), std::string::npos) << qsort_text;
    EXPECT_NE(qsort_text.find("param_2"), std::string::npos) << qsort_text;
    EXPECT_NE(qsort_text.find("param_3"), std::string::npos) << qsort_text;
    EXPECT_NE(qsort_text.find("param_4"), std::string::npos) << qsort_text;
    EXPECT_EQ(qsort_text.find("qsort(void)"), std::string::npos) << qsort_text;
    // Match qsort's four typed parameters from FUN_140002200.md and verify the projected FunctionDefinition alias.
    // Checking both its use here and emitted definition prevents a wrongly typed callback from passing by name alone.
    EXPECT_EQ(canonical_source_tokens(qsort_signature),
              canonical_source_tokens("void_t __cdecl qsort(void_t* param_1, uint8 param_2, uint8 param_3, "
                                      "::func::__cdecl_int_void_ptr_void_ptr* param_4)"))
        << qsort_signature;
    constexpr std::string_view qsort_callback_alias{"using __cdecl_int_void_ptr_void_ptr ="};
    const auto qsort_callback_definition =
        canonical_source_tokens("using __cdecl_int_void_ptr_void_ptr = int4 __cdecl (void_t *, void_t *);");
    bool qsort_callback_type_matches{};
    for (const auto& file : std::filesystem::directory_iterator(generated_root / "types" / "ghidra" / "func")) {
        if (!file.is_regular_file() || file.path().extension() != ".h")
            continue;
        std::ifstream header{file.path(), std::ios::binary};
        const std::string text{std::istreambuf_iterator<char>{header}, std::istreambuf_iterator<char>{}};
        const auto alias_start = text.find(qsort_callback_alias);
        const auto alias_end = alias_start == std::string::npos ? std::string::npos : text.find(';', alias_start);
        if (alias_end == std::string::npos)
            continue;
        if (canonical_source_tokens(std::string_view{text}.substr(alias_start, alias_end - alias_start + 1U)) ==
            qsort_callback_definition) {
            qsort_callback_type_matches = true;
            break;
        }
    }
    EXPECT_TRUE(qsort_callback_type_matches) << qsort_signature;

    const auto canonical_events = (*database)->query_text_rows(
        "SELECT event_type,COUNT(*) FROM event_history WHERE project_id=? AND event_type IN "
        "('FunctionStateChanged','SymbolStateChanged','TypeStateChanged','GeneratedSourceFileStateChanged',"
        "'DataObjectStateChanged','ListingChunkPublished') GROUP BY event_type ORDER BY event_type;",
        project_id);
    ASSERT_TRUE(canonical_events.has_value()) << (canonical_events ? "" : canonical_events.error().message);
    const auto canonical_count = [&](std::string_view event_type) -> std::uint64_t {
        const auto row = std::ranges::find_if(*canonical_events, [&](const auto& item) {
            return item.size() == 2U && item.front() == event_type;
        });
        return row == canonical_events->end() ? 0U : std::stoull(row->back());
    };
    // The test subsequently opens and materializes functions through the durable queue. Event-history rows represent
    // state transitions, so a function or symbol can have more than one event after import; the manifest above is
    // the entity cardinality while these lower bounds ensure the canonical event stream covers every imported row.
    EXPECT_GE(canonical_count("FunctionStateChanged"), static_cast<std::uint64_t>(counts.at("function").integer()));
    EXPECT_GE(canonical_count("SymbolStateChanged"), static_cast<std::uint64_t>(counts.at("symbol").integer()));
    EXPECT_GE(canonical_count("TypeStateChanged"), canonical_type_count);
    EXPECT_GT(canonical_count("GeneratedSourceFileStateChanged"), 0U);
    EXPECT_GT(canonical_count("DataObjectStateChanged"), 0U);
    EXPECT_GT(canonical_count("ListingChunkPublished"), 0U);
    EXPECT_EQ((*database)->scalar_u64(
                  "SELECT COUNT(*) FROM event_history WHERE project_id=? AND event_type='ProjectMigrationImported';",
                  project_id)
                  .value_or(0U),
              0U);
    EXPECT_EQ(migration_service.handle("project/status", object({})).at("analysisStatus").string(), "ready");
    // The successful fixture import must expose planned family totals and the durable projection's terminal result
    // through the same structured telemetry path used by Grafana, rather than only returning counts to the UI.
    const auto planned_function_family = std::ranges::find_if(migration_logs.logs(), [](const auto& log) {
        if (log.message != "GZF migration entity family planned")
            return false;
        const auto kind = std::ranges::find(log.fields, "recode.migration.entity_kind", &telemetry::Field::key);
        const auto total = std::ranges::find(log.fields, "recode.migration.family_total", &telemetry::Field::key);
        return kind != log.fields.end() && total != log.fields.end() &&
               std::get_if<std::string>(&kind->value) != nullptr &&
               *std::get_if<std::string>(&kind->value) == "function" &&
               std::get_if<std::int64_t>(&total->value) != nullptr &&
               *std::get_if<std::int64_t>(&total->value) == 408;
    });
    EXPECT_NE(planned_function_family, migration_logs.logs().end());
    EXPECT_TRUE(std::ranges::any_of(migration_logs.logs(), [](const auto& log) {
        return log.message == "GZF migration source scan completed" &&
               std::ranges::any_of(log.fields, [](const auto& field) {
                   return field.key == "recode.migration.phase" &&
                          std::get_if<std::string>(&field.value) != nullptr &&
                          *std::get_if<std::string>(&field.value) == "generated_source_file_count";
               });
    }));
    EXPECT_TRUE(std::ranges::any_of(migration_logs.logs(), [](const auto& log) {
        if (log.message != "GZF source-table indexing completed")
            return false;
        const auto completed = std::ranges::find(
            log.fields, "recode.migration.source_rows_completed", &telemetry::Field::key);
        const auto total = std::ranges::find(
            log.fields, "recode.migration.source_rows_total", &telemetry::Field::key);
        return completed != log.fields.end() && total != log.fields.end() &&
               std::get_if<std::int64_t>(&completed->value) != nullptr &&
               std::get_if<std::int64_t>(&total->value) != nullptr &&
               *std::get_if<std::int64_t>(&completed->value) > 0 &&
               *std::get_if<std::int64_t>(&completed->value) == *std::get_if<std::int64_t>(&total->value);
    }));
    // A high-volume source table must retain its exact scan denominator and final count for Grafana progress review.
    EXPECT_TRUE(std::ranges::any_of(migration_logs.logs(), [](const auto& log) {
        if (log.message != "GZF migration source scan completed")
            return false;
        const auto phase = std::ranges::find(log.fields, "recode.migration.phase", &telemetry::Field::key);
        const auto table = std::ranges::find(log.fields, "recode.migration.source_table", &telemetry::Field::key);
        const auto completed = std::ranges::find(
            log.fields, "recode.migration.source_rows_completed", &telemetry::Field::key);
        const auto total = std::ranges::find(log.fields, "recode.migration.source_rows_total", &telemetry::Field::key);
        return phase != log.fields.end() && table != log.fields.end() &&
               completed != log.fields.end() && total != log.fields.end() &&
               std::get_if<std::string>(&phase->value) != nullptr &&
               *std::get_if<std::string>(&phase->value) == "entity_table" &&
               std::get_if<std::string>(&table->value) != nullptr &&
               *std::get_if<std::string>(&table->value) == "Instructions" &&
               std::get_if<std::int64_t>(&completed->value) != nullptr &&
               std::get_if<std::int64_t>(&total->value) != nullptr &&
               *std::get_if<std::int64_t>(&completed->value) > 0 &&
               *std::get_if<std::int64_t>(&completed->value) == *std::get_if<std::int64_t>(&total->value);
    }));

    // A rejected format must produce a correlated terminal diagnostic while leaving the imported project intact.
    expect_rpc_error(
        [&] { return migration_service.handle("project/migrate", object({{"formatId", "unknown"}})); },
        -32602, "format");
    EXPECT_TRUE(std::ranges::any_of(migration_logs.logs(), [](const auto& log) {
        return log.severity == telemetry::Severity::error && log.component == "migration" &&
               log.message == "Project migration failed";
    }));
    EXPECT_TRUE(std::ranges::any_of(migration_spans.spans(), [](const auto& span) {
        return span.name == "rpc.project.migrate" && span.outcome == "error";
    }));

    // The separately opened project window must restore PE/Sleigh context from durable migration entities.
    std::ifstream descriptor_input(project_root / ".recode" / "project.json", std::ios::binary);
    ASSERT_TRUE(descriptor_input.good());
    const std::string descriptor_text{std::istreambuf_iterator<char>{descriptor_input},
                                      std::istreambuf_iterator<char>{}};
    JsonValue project_descriptor;
    ASSERT_NO_THROW(project_descriptor = JsonValue::parse(descriptor_text));
    ASSERT_TRUE(migration_service.handle("project/close", object({})).at("state").string() == "closed");
    BackendService reopened_service;
    const auto reopened_project = reopened_service.handle("project/create", object({{"project", project_descriptor}}));
    ASSERT_EQ(reopened_project.at("state").string(), "open");
    // Tag native failures from the reopened instance without treating an RPC error object as a source payload.
    const auto reopened_decompilation = [&] {
        try {
            return decompiler_get_when_ready(reopened_service, first_function_result->at("id").string());
        } catch (const std::exception& error) {
            throw std::runtime_error(std::string{"reopened function decompilation: "} + error.what());
        }
    }();
    const auto* reopened_source = reopened_decompilation.find("source");
    ASSERT_NE(reopened_source, nullptr) << reopened_decompilation.stringify();
    ASSERT_TRUE(reopened_source->is_string()) << reopened_decompilation.stringify();
    EXPECT_NE(reopened_source->string().find(first_function_result->at("name").string()),
              std::string::npos);

    const auto engine_state_search = reopened_service.handle(
        "search/global", object({{"query", "engine_state"}, {"filter", "globals"},
                                 {"requestId", "migration-global-mutation"}}));
    const auto engine_state_global = std::ranges::find_if(
        engine_state_search.at("results").array(), [](const auto& result) {
            return result.at("name").string() == "engine_state";
        });
    ASSERT_NE(engine_state_global, engine_state_search.at("results").array().end())
        << engine_state_search.stringify();
    const auto global_id = engine_state_global->at("id").string();
    EXPECT_TRUE(global_id.starts_with("Symbols:")) << global_id;
    const auto global_location = reopened_service.handle("global/get", object({{"globalId", global_id}}));
    const auto global_file_layout = reopened_service.handle(
        "source/file/get", object({{"relativePath", global_location.at("relativePath")}}));
    const auto renamed_global = reopened_service.handle(
        "source/renameSymbol", object({{"symbolId", global_id}, {"newName", "migration_engine_state"}}));
    EXPECT_EQ(renamed_global.at("entityId").string(), global_id);
    const auto global_type_mutation_requested_unix_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                                                            std::chrono::system_clock::now().time_since_epoch())
                                                            .count();
    const auto typed_global = reopened_service.handle(
        "source/setSymbolType", object({{"symbolId", global_id}, {"typeId", c_exit_entry->at("dataTypeId")},
                                         {"targetKind", "global"}}));
    EXPECT_EQ(typed_global.at("entityId").string(), global_id);
    static_cast<void>(wait_for_source_file_regeneration(
        reopened_service, global_file_layout.at("fileId").string(), global_type_mutation_requested_unix_ms));
    const auto renamed_search = reopened_service.handle(
        "search/global", object({{"query", "migration_engine_state"}, {"filter", "globals"},
                                 {"requestId", "migration-global-mutation-result"}}));
    EXPECT_TRUE(std::ranges::any_of(renamed_search.at("results").array(), [&](const auto& result) {
        return result.at("id").string() == global_id && result.at("name").string() == "migration_engine_state";
    })) << renamed_search.stringify();
    std::string mutated_global_headers;
    for (const auto& entry : std::filesystem::recursive_directory_iterator(project_root / "recode" / "globals")) {
        if (!entry.is_regular_file() || entry.path().extension() != ".h")
            continue;
        const auto filename = entry.path().filename().string();
        if (filename != "default.h" && !filename.starts_with("default_"))
            continue;
        std::ifstream header{entry.path(), std::ios::binary};
        ASSERT_TRUE(header.is_open()) << entry.path().string();
        mutated_global_headers.append(std::istreambuf_iterator<char>{header},
                                      std::istreambuf_iterator<char>{});
    }
    EXPECT_NE(mutated_global_headers.find("extern bool migration_engine_state;"), std::string::npos)
        << mutated_global_headers;

    const auto reopened_close = reopened_service.handle("project/close", object({}));
    EXPECT_EQ(reopened_close.at("state").string(), "closed");

    // A targeted global rename advanced only its shard's source-index row. Reopening must reuse that current
    // per-file publication even though the aggregate project-header marker still carries the earlier watermark.
    BackendService source_index_reopened_service;
    telemetry::SpanCaptureScope source_header_publication{"source.project_headers.publish"};
    const auto source_index_reopened = source_index_reopened_service.handle(
        "project/create", object({{"project", project_descriptor}}));
    ASSERT_EQ(source_index_reopened.at("state").string(), "open") << source_index_reopened.stringify();
    std::this_thread::sleep_for(std::chrono::milliseconds{500});
    const auto source_index_close = source_index_reopened_service.handle("project/close", object({}));
    ASSERT_EQ(source_index_close.at("state").string(), "closed");
    const auto reused_header_publication =
        std::ranges::find(source_header_publication.spans(), "source.project_headers.publish",
                          &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(reused_header_publication, source_header_publication.spans().end());
    const auto reused_from_index = std::ranges::find_if(
        reused_header_publication->attributes, [](const auto& attribute) {
            return attribute.key == "recode.source.headers.reused_from_source_index";
        });
    ASSERT_NE(reused_from_index, reused_header_publication->attributes.end());
    const auto* reused_value = std::get_if<bool>(&reused_from_index->value);
    ASSERT_NE(reused_value, nullptr);
    EXPECT_TRUE(*reused_value) << "A targeted, committed header edit must not trigger a full startup rewrite";
}

/// Verifies the empty-service readiness snapshot and rejects lifecycle operations that require an open project.
/// A fresh backend instance isolates validation failures from the shared PE fixture used by the other cases.
TEST_F(BackendServiceIntegrationTest, ReadinessAndInvalidLifecycleRequests) {
    BackendService empty_service{DebuggerSessionHosting::managed_workers, runtime_rpc_test_sqlite_configuration()};
    const auto ready = empty_service.handle("workspace/load", object({}));
    EXPECT_EQ(ready.at("image").at("imageId").string(), "no-image");
    EXPECT_TRUE(ready.at("functions").array().empty());
    EXPECT_EQ(empty_service.handle("project/status", object({})).at("state").string(), "closed");
    EXPECT_TRUE(empty_service.handle("types/get", object({})).array().empty());

    expect_rpc_error(
        [&] {
            return empty_service.handle("analysis/start",
                                        object({{"analyzerIds", JsonValue{strings({"ascii-strings"})}}}));
        },
        -32001, "No project");
    expect_rpc_error([&] { return empty_service.handle("missing/method", object({})); }, -32601, "Unknown method");
    expect_rpc_error([&] { return empty_service.handle("project/create", object({})); }, -32602, "project");
    expect_rpc_error([&] { return empty_service.handle("workspace/initialize", object({{"project", "invalid"}})); },
                     -32602, "project must be an object");
}

/// Verifies complete-history facets, backend search, snapshot cursors, and selected-event inspection.
/// The one-row page forces a continuation so pagination stays ordered and pinned to its first high-water mark.
TEST_F(BackendServiceIntegrationTest, ProjectEventHistorySearchesAndPagesTheFullSnapshot) {
    const auto first = service().handle("events/list", object({{"pageSize", std::int64_t{1}}}));
    ASSERT_EQ(first.at("items").array().size(), 1U);
    ASSERT_FALSE(first.at("nextSequence").is_null());
    const auto& selected = first.at("items").array().front();
    EXPECT_FALSE(selected.at("title").string().empty());
    EXPECT_FALSE(selected.at("eventId").string().empty());

    const auto detail =
        service().handle("events/get", object({{"eventId", selected.at("eventId").string()},
                                               {"snapshotSequence", first.at("snapshotSequence").string()}}));
    ASSERT_FALSE(detail.is_null());
    EXPECT_EQ(detail.at("eventId").string(), selected.at("eventId").string());
    EXPECT_EQ(detail.at("eventType").string(), selected.at("kind").string());
    EXPECT_EQ(detail.at("summary").at("title").string(), selected.at("title").string());
    EXPECT_EQ(detail.at("payloadEncoding").string(), "recode-fields-v1");
    EXPECT_EQ(detail.at("payloadTransferEncoding").string(), "utf8");
    EXPECT_EQ(detail.at("detailsAvailability").string(), "available");
    EXPECT_TRUE(detail.at("payloadComplete").boolean());
    // The inspector transfer must preserve every canonical payload byte selected by the history summary.
    EXPECT_EQ(detail.at("rawPayload").string().size(), std::stoull(detail.at("payloadBytes").string()));

    const auto older =
        service().handle("events/list", object({{"snapshotSequence", first.at("snapshotSequence").string()},
                                                {"beforeSequence", first.at("nextSequence").string()},
                                                {"pageSize", std::int64_t{1}}}));
    ASSERT_EQ(older.at("items").array().size(), 1U);
    EXPECT_NE(older.at("items").array().front().at("eventId").string(), selected.at("eventId").string());
    EXPECT_LT(std::stoull(older.at("items").array().front().at("sequence").string()),
              std::stoull(selected.at("sequence").string()));
    EXPECT_EQ(older.at("snapshotSequence").string(), first.at("snapshotSequence").string());

    const auto searched = service().handle("events/list", object({{"kind", selected.at("kind").string()},
                                                                  {"query", selected.at("kind").string()},
                                                                  {"pageSize", std::int64_t{5}}}));
    ASSERT_FALSE(searched.at("items").array().empty());
    EXPECT_EQ(searched.at("items").array().front().at("kind").string(), selected.at("kind").string());

    // Searching a suffix must find imported symbol names even when the query is not a prefix of the stored token.
    const auto substring_search = service().handle(
        "events/list", object({{"kind", "SymbolStateChanged"}, {"query", "count"}, {"pageSize", std::int64_t{100}}}));
    EXPECT_NE(std::ranges::find_if(substring_search.at("items").array(),
                                   [](const JsonValue& item) {
                                       return item.at("summary").string().find("GetTickCount") != std::string::npos;
                                   }),
              substring_search.at("items").array().end());

    const auto facets = service().handle("events/facets", object({}));
    EXPECT_NE(std::ranges::find_if(facets.at("kinds").array(),
                                   [&](const auto& kind) { return kind.string() == selected.at("kind").string(); }),
              facets.at("kinds").array().end());
    expect_rpc_error([&] { return service().handle("events/list", object({{"query", "***"}})); }, -32602,
                     "search must contain");
}

/// Verifies the generic task-queue RPC exposes bounded durable status and history without handler payloads.
/// The shared project supplies stable lane state, while parameter failures protect SQLite history paging bounds.
TEST_F(BackendServiceIntegrationTest, TaskQueueRpcExposesBoundedStatusAndHistory) {
    const auto status = service().handle("taskQueue/status", object({}));
    EXPECT_EQ(status.at("queue").string(), "decompilation");
    EXPECT_TRUE(status.at("enabled").boolean());
    EXPECT_TRUE(status.at("counts").is_object());
    EXPECT_TRUE(status.at("counts").find("pending") != nullptr);
    EXPECT_TRUE(status.at("counts").find("running") != nullptr);

    const auto task_page = service().handle("taskQueue/list", object({{"limit", std::int64_t{2}}}));
    EXPECT_EQ(task_page.at("queue").string(), "decompilation");
    ASSERT_TRUE(task_page.at("tasks").is_array());
    EXPECT_LE(task_page.at("tasks").array().size(), 2U);
    for (const auto& task : task_page.at("tasks").array()) {
        EXPECT_TRUE(task.find("taskId") != nullptr);
        EXPECT_TRUE(task.find("taskName") != nullptr);
        EXPECT_TRUE(task.find("functionId") != nullptr);
        EXPECT_TRUE(task.find("status") != nullptr);
        EXPECT_EQ(task.find("payload"), nullptr) << task.stringify();
        EXPECT_EQ(task.find("artifact"), nullptr) << task.stringify();
    }
    const auto searched_task_page = service().handle(
        "taskQueue/list", object({{"query", "historical task text with no fixture match"},
                                   {"limit", std::int64_t{2}}}));
    EXPECT_TRUE(searched_task_page.at("tasks").array().empty());
    const auto function_tasks = service().handle(
        "taskQueue/list", object({{"taskKind", "decompile_function"},
                                  {"query", "historical task text with no fixture match"},
                                  {"limit", std::int64_t{2}}}));
    ASSERT_TRUE(function_tasks.at("tasks").is_array());
    EXPECT_TRUE(function_tasks.at("tasks").array().empty());

    const auto function_candidates = service().handle(
        "search/global", object({{"query", ""}, {"filter", "functions"}, {"limit", std::int64_t{30}},
                                  {"requestId", "task-queue-function-name-candidates"}}));
    ASSERT_FALSE(function_candidates.at("results").array().empty()) << function_candidates.stringify();
    const auto source_refresh_tasks_before = service().handle(
        "taskQueue/list", object({{"taskKind", "source_refresh"}, {"status", "all"},
                                  {"limit", std::int64_t{100}}}));
    const auto file_regeneration_tasks_before = service().handle(
        "taskQueue/list", object({{"taskKind", "regenerate_source_file"}, {"status", "all"},
                                  {"limit", std::int64_t{100}}}));
    std::string named_function_id;
    std::string named_function_name;
    for (const auto& candidate : function_candidates.at("results").array()) {
        const auto enqueued = service().handle(
            "taskQueue/enqueueFunctions",
            object({{"functionIds", JsonValue::Array{candidate.at("id")}},
                    {"requestId", candidate.at("id").string() + ":task-queue-name-search"}}));
        if (enqueued.at("acceptedCount").integer() == 0)
            continue;
        named_function_id = candidate.at("id").string();
        named_function_name = candidate.at("name").string();
        break;
    }
    ASSERT_FALSE(named_function_id.empty()) << "No internal function from the bounded search page was queueable";
    const auto searched_by_task_name = service().handle(
        "taskQueue/list", object({{"query", named_function_name}, {"limit", std::int64_t{100}}}));
    EXPECT_TRUE(std::ranges::any_of(searched_by_task_name.at("tasks").array(), [&](const auto& task) {
        return task.at("functionId").string() == named_function_id &&
               task.at("kind").string() == "decompile_function" &&
               task.at("taskName").string().find(named_function_name) != std::string::npos;
    })) << searched_by_task_name.stringify();
    const auto source_refresh_tasks_after = service().handle(
        "taskQueue/list", object({{"taskKind", "source_refresh"}, {"status", "all"},
                                  {"limit", std::int64_t{100}}}));
    const auto file_regeneration_tasks_after = service().handle(
        "taskQueue/list", object({{"taskKind", "regenerate_source_file"}, {"status", "all"},
                                  {"limit", std::int64_t{100}}}));
    EXPECT_EQ(source_refresh_tasks_after.at("tasks").array().size(),
              source_refresh_tasks_before.at("tasks").array().size())
        << "An explicit function decompilation request must not create a coordinator: "
        << source_refresh_tasks_after.stringify();
    EXPECT_EQ(file_regeneration_tasks_after.at("tasks").array().size(),
              file_regeneration_tasks_before.at("tasks").array().size())
        << "An explicit function decompilation request must not schedule source-file regeneration: "
        << file_regeneration_tasks_after.stringify();

    expect_rpc_error([&] {
        return service().handle("taskQueue/list", object({{"taskKind", std::string(129U, 'x')}}));
    }, -32602, "kind");
    expect_rpc_error([&] {
        return service().handle("taskQueue/list", object({{"query", std::string(257U, 'x')}}));
    }, -32602, "search filters");

    expect_rpc_error([&] { return service().handle("taskQueue/list", object({{"limit", std::int64_t{501}}})); },
                     -32602, "limit");

    expect_rpc_error([&] { return service().handle("taskQueue/enqueueFunctions", object({})); }, -32602,
                     "functionIds");
    expect_rpc_error(
        [&] {
            return service().handle("taskQueue/enqueueFunctions",
                                    object({{"functionIds", JsonValue::Array{JsonValue{"function-1"}}},
                                            {"forceNativeDecompilation", "true"}}));
        },
        -32602, "forceNativeDecompilation");
    expect_rpc_error(
        [&] {
            return service().handle("taskQueue/enqueueFunctions",
                                    object({{"functionIds", JsonValue::Array{JsonValue{"function-1"}}},
                                            {"republishGeneratedSource", "true"}}));
        },
        -32602, "republishGeneratedSource");
    expect_rpc_error(
        [&] {
            return service().handle("taskQueue/enqueueFunctions",
                                    object({{"functionIds", JsonValue::Array{JsonValue{"function-1"}}},
                                            {"forceNativeDecompilation", true},
                                            {"republishGeneratedSource", true}}));
        },
        -32602, "cannot be combined");
    expect_rpc_error(
        [&] {
            return service().handle("taskQueue/enqueueFunctions",
                                    object({{"functionIds", JsonValue::Array{JsonValue{std::int64_t{17}}}}}));
        },
        -32602, "functionIds");
    JsonValue::Array oversized_function_batch;
    oversized_function_batch.resize(501U, JsonValue{"function-1"});
    expect_rpc_error(
        [&] {
            return service().handle("taskQueue/enqueueFunctions",
                                    object({{"functionIds", std::move(oversized_function_batch)}}));
        },
        -32602, "functionIds");
}

/// Verifies the separate decompilation-index RPC reports dependency coverage without coupling it to queue status.
/// An unanalysed project may return an empty page, but the endpoint still communicates whether that page is complete.
TEST_F(BackendServiceIntegrationTest, DecompilationIndexRpcExposesBoundedDependentPages) {
    const auto dependents = service().handle(
        "function/dependents", object({{"entityKind", "globalSymbol"},
                                       {"entityId", "global:task-queue-rpc-nonexistent"},
                                       {"limit", std::int64_t{2}}}));
    EXPECT_EQ(dependents.at("entityKind").string(), "globalSymbol");
    EXPECT_TRUE(dependents.at("functions").is_array());
    EXPECT_LE(dependents.at("functions").array().size(), 2U);
    EXPECT_TRUE(dependents.find("coverage") != nullptr);
    EXPECT_TRUE(dependents.find("complete") != nullptr);

    expect_rpc_error([&] {
        return service().handle("function/dependents", object({{"entityKind", "unsupported"},
                                                                 {"entityId", "global:invalid"}}));
    }, -32602, "entityKind");
}

/// Resolves current namespace, function, global, and data-type names through the dependency RPC contract.
/// Duplicate unqualified type names must remain ambiguous, while namespace-qualified names return stable IDs.
TEST_F(BackendServiceIntegrationTest, EntityDependencyRpcResolvesCurrentNamesToStableIds) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;

    const auto function_id = function_id_for_export("filler_engine_a");
    const auto function_page = service().handle(
        "function/dependents", object({{"entityKind", "function"}, {"entityName", "filler_engine_a"}}));
    EXPECT_EQ(function_page.at("entityId").string(), function_id) << function_page.stringify();

    const auto global_dependency_id = global_dependency_id_for_export("engine_state");
    const auto global_page = service().handle(
        "function/dependents", object({{"entityKind", "globalSymbol"}, {"entityName", "engine_state"}}));
    EXPECT_EQ(global_page.at("entityId").string(), global_dependency_id) << global_page.stringify();

    const auto suffix = std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    const std::string type_name{"EntityDependencyNameFixture"};
    const auto namespace_path = "entity_lookup_" + suffix + "::physics";
    const auto other_namespace_path = "entity_lookup_other_" + suffix + "::physics";
    const auto type_id = "type.rpc.entity-dependency-name." + suffix;
    const auto other_type_id = type_id + ".other";
    const auto create_type = [&](std::string id, std::string name, std::string name_space,
                                 std::string relative_path) {
        const auto type = object({{"id", std::move(id)},
                                  {"name", std::move(name)},
                                  {"namespaceName", std::move(name_space)},
                                  {"kind", "struct"},
                                  {"size", std::int64_t{1}},
                                  {"alignment", std::int64_t{1}},
                                  {"fields", JsonValue::Array{}}});
        const auto created = service().handle("type/create", object({{"type", type}}));
        static_cast<void>(service().handle(
            "source/entity/location/set",
            object({{"entityKind", "type"}, {"entityId", created.at("entityId")}, {"role", "declaration"},
                    {"relativePath", std::move(relative_path)}})));
        return created;
    };
    static_cast<void>(create_type(type_id, type_name, namespace_path,
                                  "types/entity-dependency-name-" + suffix + ".h"));
    static_cast<void>(create_type(other_type_id, type_name, other_namespace_path,
                                  "types/entity-dependency-name-other-" + suffix + ".h"));

    const auto type_detail = service().handle("type/get", object({{"typeId", type_id}}));
    ASSERT_EQ(type_detail.at("namespaceName").string(), namespace_path) << type_detail.stringify();
    const auto namespace_id = type_detail.at("namespaceId").string();

    const auto namespace_page = service().handle(
        "function/dependents", object({{"entityKind", "namespaceId"}, {"entityName", namespace_path}}));
    EXPECT_EQ(namespace_page.at("entityId").string(), namespace_id) << namespace_page.stringify();
    const auto namespace_source_page = service().handle(
        "source/dependents", object({{"entityKind", "namespaceId"}, {"entityName", namespace_path}}));
    EXPECT_EQ(namespace_source_page.at("entityId").string(), namespace_id) << namespace_source_page.stringify();

    const auto qualified_type_name = namespace_path + "::" + type_name;
    const auto type_page = service().handle(
        "function/dependents", object({{"entityKind", "dataType"}, {"entityName", qualified_type_name}}));
    EXPECT_EQ(type_page.at("entityId").string(), type_id) << type_page.stringify();
    const auto type_source_page = service().handle(
        "source/dependents", object({{"entityKind", "dataType"}, {"entityName", qualified_type_name}}));
    EXPECT_EQ(type_source_page.at("entityId").string(), type_id) << type_source_page.stringify();

    expect_rpc_error(
        [&] {
            return service().handle("function/dependents",
                                    object({{"entityKind", "dataType"}, {"entityName", type_name}}));
        },
        -32602, "No unique current data type");
}

/// Reproduces native type-expression creation followed by declaration relocation using the public `typeId` field.
TEST_F(BackendServiceIntegrationTest, TypeCreateHonorsTypeIdForSubsequentSourceLocationMutation) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;

    const auto suffix = std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    const auto type_id = "type.expr.pointer.type_void." + suffix;
    const auto relative_path = "types/type-expression-pointer-" + suffix + ".h";
    const auto created = service().handle(
        "type/create", object({{"typeId", type_id}, {"name", "TypeExpressionPointer"}, {"path", "types"},
                               {"category", "derived"}, {"kind", "pointer"}, {"size", std::int64_t{8}},
                               {"alignment", std::int64_t{8}}, {"targetTypeId", "type.void"}}));
    ASSERT_EQ(created.at("entityId").string(), type_id) << created.stringify();

    const auto moved = service().handle(
        "source/entity/location/set",
        object({{"entityKind", "type"}, {"entityId", type_id}, {"role", "declaration"},
                {"relativePath", relative_path}}));
    EXPECT_EQ(moved.at("revision").integer() > 0, true) << moved.stringify();

    const auto detail = service().handle("type/get", object({{"typeId", type_id}}));
    EXPECT_EQ(detail.at("sourceFile").at("relativePath").string(), relative_path) << detail.stringify();
}

/// Verifies generated functions remain deferred until analysis and explicit generation requests stay asynchronous.
/// Workspace initialization and direct source-tree reads must keep the function directory empty before analysis, while
/// project close must cancel the observation wait without delaying on native work. A private service and project keep
/// the required initial state stable when independently compiled test modules register in a different order.
TEST_F(BackendServiceIntegrationTest, ProjectLifecycleAndWorkspaceInitialization) {
    const auto isolated_root = std::filesystem::temp_directory_path() /
                               ("recode-runtime-rpc-project-lifecycle-" +
                                std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    ScopedRpcProjectDirectory isolated_project{isolated_root};
    BackendService isolated_service{DebuggerSessionHosting::managed_workers, runtime_rpc_test_sqlite_configuration()};
    const auto created = isolated_service.handle(
        "project/create", object({{"project", object({{"id", "rpc-project-lifecycle"},
                                                      {"name", "RPC lifecycle integration project"},
                                                      {"rootPath", isolated_root.string()},
                                                      {"binaryPath", fixture_path_for_general_tests_.string()},
                                                      {"architecture", "x86-64"},
                                                      {"compiler", "windows-msvc"},
                                                      {"fixtureProfile", "test-analyzers-integration"},
                                                      {"analysisComplete", false}})}}));
    ASSERT_EQ(created.at("state").string(), "open");

    const auto status = isolated_service.handle("project/status", object({}));
    ASSERT_EQ(status.at("state").string(), "open");
    ASSERT_EQ(status.at("analysisStatus").string(), "not-analyzed");
    EXPECT_EQ(status.at("project").at("id").string(), "rpc-project-lifecycle");
    EXPECT_TRUE(std::filesystem::path(status.at("project").at("rootPath").string()).is_absolute());
    EXPECT_TRUE(std::filesystem::path(status.at("project").at("binaryPath").string()).is_absolute());

    const auto initialization_started = std::chrono::steady_clock::now();
    const auto initialized = isolated_service.handle("workspace/initialize", object({}));
    EXPECT_LT(std::chrono::steady_clock::now() - initialization_started, std::chrono::seconds{2})
        << "Workspace initialization must return without starting pre-analysis function generation";
    EXPECT_EQ(initialized.at("rootRelativePath").string(), "recode");
    EXPECT_FALSE(initialized.at("generationPending").boolean());
    EXPECT_EQ(initialized.at("generation").at("state").string(), "idle");
    EXPECT_GT(initialized.at("files").array().size(), 0U);
    const auto generated_functions_root = isolated_root / "recode" / "functions";
    ASSERT_TRUE(std::filesystem::is_directory(generated_functions_root));
    EXPECT_TRUE(std::filesystem::is_empty(generated_functions_root))
        << "Project open must not create source files below recode/functions";
    EXPECT_TRUE(std::ranges::none_of(initialized.at("files").array(), [](const auto& file) {
        return source_file_has_member(file, "function", "declaration") ||
               source_file_has_member(file, "function", "definition");
    }));

    // A direct synchronous source-tree query shares the same analysis gate and cannot bypass deferred generation.
    const auto explicitly_queried_tree = isolated_service.handle("source/tree", object({}));
    EXPECT_TRUE(std::filesystem::is_empty(generated_functions_root));
    EXPECT_TRUE(std::ranges::none_of(explicitly_queried_tree.at("files").array(), [](const auto& file) {
        return source_file_has_member(file, "function", "declaration") ||
               source_file_has_member(file, "function", "definition");
    }));

    EXPECT_TRUE(std::filesystem::is_regular_file(isolated_root / ".recode" / "project.json"));
    const auto generated_file =
        std::filesystem::path(initialized.at("files").array().front().at("absolutePath").string());
    ASSERT_TRUE(std::filesystem::is_regular_file(generated_file));
    const auto writable_bits = std::filesystem::perms::owner_write | std::filesystem::perms::group_write |
                               std::filesystem::perms::others_write;
    EXPECT_EQ(std::filesystem::status(generated_file).permissions() & writable_bits, std::filesystem::perms::none);
    const auto generic_headers = isolated_service.handle(
        "source/file/search", object({{"kind", "header"}, {"limit", std::int64_t{100}}}));
    EXPECT_GE(generic_headers.at("files").array().size(), 2U);

    const auto analysis = isolated_service.handle(
        "analysis/start", object({{"analyzerIds", JsonValue{strings({"ascii-strings"})}}}));
    ASSERT_EQ(analysis.at("status").string(), "completed");
    ASSERT_EQ(isolated_service.handle("project/status", object({})).at("analysisStatus").string(), "ready");
    auto generation = isolated_service.handle("source/tree/status", object({}));
    // Analysis no longer launches project-wide decompilation implicitly; users opt in after analysis when needed.
    EXPECT_EQ(generation.at("state").string(), "idle") << generation.stringify();
    EXPECT_EQ(generation.at("totalFunctions").integer(), 0);
    recode::runtime::rpc::JsonValue task_queue_status;
    const auto index_deadline = std::chrono::steady_clock::now() + std::chrono::seconds{10};
    do {
        task_queue_status = isolated_service.handle("taskQueue/status", object({}));
        if (task_queue_status.at("decompilationWork").at("ready").boolean())
            break;
        std::this_thread::sleep_for(std::chrono::milliseconds{20});
    } while (std::chrono::steady_clock::now() < index_deadline);
    ASSERT_TRUE(task_queue_status.at("decompilationWork").at("ready").boolean()) << task_queue_status.stringify();
    EXPECT_EQ(task_queue_status.at("decompilationWork").at("eligibleFunctions").integer(),
              task_queue_status.at("backfill").at("totalFunctions").integer())
        << "Source generation must wait for reconciled coverage totals to match the fully enumerated registry";
    const auto expect_no_project_decompilation = [&] {
        const auto status = isolated_service.handle("taskQueue/status", object({}));
        EXPECT_FALSE(status.at("projectDecompilationTask").is_object()) << status.stringify();
        const auto function_tasks = isolated_service.handle(
            "taskQueue/list", object({{"taskKind", "decompile_function"}, {"limit", std::int64_t{10}}}));
        EXPECT_TRUE(function_tasks.at("tasks").array().empty()) << function_tasks.stringify();
    };
    expect_no_project_decompilation();

    const auto source_tree_started = std::chrono::steady_clock::now();
    static_cast<void>(isolated_service.handle("source/tree", object({{"backgroundGeneration", true}})));
    EXPECT_LT(std::chrono::steady_clock::now() - source_tree_started, std::chrono::seconds{2})
        << "A source-tree read must not start project-wide function work";
    expect_no_project_decompilation();

    const auto generation_started = std::chrono::steady_clock::now();
    const auto requested_task = isolated_service.handle("taskQueue/startDecompileAll", object({}));
    EXPECT_LT(std::chrono::steady_clock::now() - generation_started, std::chrono::seconds{2})
        << "Explicit project-wide task admission must not block the initiating RPC";
    EXPECT_GT(requested_task.at("taskId").integer(), 0);
    task_queue_status = isolated_service.handle("taskQueue/status", object({}));
    ASSERT_TRUE(task_queue_status.at("projectDecompilationTask").is_object()) << task_queue_status.stringify();
    EXPECT_EQ(task_queue_status.at("projectDecompilationTask").at("taskId").integer(),
              requested_task.at("taskId").integer());
    EXPECT_TRUE(task_queue_status.at("projectDecompilationTask").at("status").string() == "pending" ||
                task_queue_status.at("projectDecompilationTask").at("status").string() == "running" ||
                task_queue_status.at("projectDecompilationTask").at("status").string() == "retry_wait")
        << task_queue_status.stringify();

    const auto snapshot = isolated_service.handle("workspace/load", object({}));
    EXPECT_EQ(snapshot.at("backendVersion").string(), "recode-cpp23/1.0");
    EXPECT_FALSE(snapshot.at("backendBuildTimestamp").string().empty());
    EXPECT_EQ(snapshot.at("project").at("state").string(), "open");
    EXPECT_FALSE(snapshot.at("image").at("imageId").string().empty());
    const auto function_count = snapshot.at("functionCount").integer();
    ASSERT_GT(function_count, 0);
    EXPECT_TRUE(snapshot.at("functionsComplete").boolean());
    EXPECT_EQ(snapshot.at("functions").array().size(), static_cast<std::size_t>(function_count));
    const auto first_function_page =
        isolated_service.handle("workspace/load", object({{"functionLimit", std::int64_t{1}}}));
    ASSERT_EQ(first_function_page.at("functions").array().size(), 1U);
    EXPECT_EQ(first_function_page.at("functionCount").integer(), function_count);
    EXPECT_EQ(first_function_page.at("functionOffset").integer(), 0);
    EXPECT_FALSE(first_function_page.at("functionsComplete").boolean());
    const auto last_function_page = isolated_service.handle(
        "workspace/load", object({{"functionOffset", function_count - 1}, {"functionLimit", std::int64_t{1}}}));
    ASSERT_EQ(last_function_page.at("functions").array().size(), 1U);
    EXPECT_FALSE(last_function_page.at("functionsComplete").boolean());
    const auto image_only_workspace =
        isolated_service.handle("workspace/load", object({{"functionLimit", std::int64_t{0}}}));
    EXPECT_TRUE(image_only_workspace.at("functions").array().empty());
    EXPECT_EQ(image_only_workspace.at("functionCount").integer(), function_count);
    EXPECT_TRUE(image_only_workspace.at("initialFunction").is_object());
    expect_rpc_error(
        [&] {
            return isolated_service.handle("workspace/load", object({{"functionLimit", std::int64_t{4097}}}));
        },
        -32602, "functionLimit");
    const auto close_started = std::chrono::steady_clock::now();
    const auto closed = isolated_service.handle("project/close", object({}));
    EXPECT_EQ(closed.at("state").string(), "closed");
    EXPECT_LT(std::chrono::steady_clock::now() - close_started, std::chrono::seconds{5})
        << "Project close must cancel a source worker waiting for durable artifact publication";
}

/// Verifies active-project close semantics and that the process-local snapshot returns to the closed state.
TEST_F(BackendServiceIntegrationTest, ProjectCloseReturnsClosedSnapshot) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto closed = service().handle("project/close", object({}));
    EXPECT_EQ(closed.at("state").string(), "closed");
    EXPECT_EQ(closed.at("analysisStatus").string(), "not-analyzed");
    EXPECT_EQ(service().handle("workspace/load", object({})).at("image").at("imageId").string(), "no-image");
    const auto empty_bookmarks = service().handle("listing/bookmarks", object({{"limit", std::int64_t{512}}}));
    EXPECT_TRUE(empty_bookmarks.at("items").array().empty());
    EXPECT_FALSE(empty_bookmarks.at("hasMore").boolean());
    EXPECT_TRUE(service().handle("listing/breakpoints", object({})).array().empty());
    EXPECT_TRUE(service().handle("source/tree", object({})).at("files").array().empty());
    // Close releases process-local project state while its generated artifacts stay durable for reopen.
    EXPECT_TRUE(std::filesystem::exists(project_root_ / "recode"));
}
} // namespace
} // namespace recode::runtime::rpc::tests
