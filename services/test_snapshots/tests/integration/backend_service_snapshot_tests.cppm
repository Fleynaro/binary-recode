// Module purpose: Exercises the production snapshot RPC from analyzed function metadata through High-Pcode schema
// derivation, Win TTD replay, paired schema/snapshot persistence, and complete reviewed-golden comparison. The fixture
// sets retain the original native function scenarios so arrays, globals, objects, callbacks, imports, and call effects
// all stay covered at the runtime boundary.
module;

#include <gtest/gtest.h>

export module recode.runtime.rpc.backend_service.snapshot_tests;

import recode.runtime.rpc.backend_service.integration_tests;
import recode.runtime.rpc.tests.pdb_symbol_resolver;
import recode.runtime.rpc.json;
import recode.runtime.rpc.snapshot_abi;
import recode.test_report_snapshots;
import analyzer_pdb_universal;
import recode.core;
import std;

namespace recode::runtime::rpc::tests {
namespace core = recode::core;
namespace snapshot_abi = recode::runtime::rpc::snapshot_abi;
namespace {

/// Functions shared by the analyzer-example and restored-scenario suites; preloading them fixes callee-graph
/// availability before the first capture so golden snapshots do not depend on test execution order.
constexpr std::array snapshot_capture_function_names{
    std::string_view{"engine::Entity::update"},
    std::string_view{"engine::Asset::size"},
    std::string_view{"callback_mask"},
    std::string_view{"abort_path_two"},
    std::string_view{"engine::ScriptAsset::size"},
    std::string_view{"mutual_alpha"},
    std::string_view{"snapshot_kernel_api"},
    std::string_view{"snapshot_kernel_filetime"},
    std::string_view{"snapshot_kernel_heap_publish"},
    std::string_view{"snapshot_kernel_heap_graph_publish"},
    std::string_view{"snapshot_kernel_api_tail"},
    std::string_view{"snapshot_global_write_caller"},
    std::string_view{"snapshot_global_write_helper"},
    std::string_view{"snapshot_static_qsort"},
    std::string_view{"qsort"},
    std::string_view{"snapshot_compare_ints"},
    std::string_view{"memset"},
    std::string_view{"snapshot_nested_control_flow"},
    std::string_view{"snapshot_nested_leaf"},
    std::string_view{"snapshot_pointer_retarget"},
    std::string_view{"update_entity"},
    std::string_view{"invoke_callback"},
    std::string_view{"update_entity_pointer"},
    std::string_view{"snapshot_eight_argument_caller"},
    std::string_view{"snapshot_damage"},
    std::string_view{"engine::Entity::~Entity"},
};

/// Resolves the checked-in TTD recording shared by snapshot RPC integration cases.
/// @return The repository fixture path independent of the CTest working directory.
[[nodiscard]] std::filesystem::path snapshot_ttd_fixture_trace_path() {
    return std::filesystem::path{RECODE_RUNTIME_RPC_SOURCE_ROOT} /
           "services/analyzers/tests/data/test_analyzers_integration.run";
}

/// Names one native report entry after translating its preferred virtual address to a module-relative address.
struct NativeReportTraceTarget {
    /// Demangled name shown in the generated report and resolvable through the fixture PDB.
    std::string name;
    /// Preferred-image-relative entry address shared by PE analysis and the checked-in TTD recording.
    std::uint64_t relative_entry{};
};

/// Reads report headers into stable function identities used to select the fifty trace-backed integration targets.
/// @param report_directory Directory containing one Markdown report per function and a summary file.
/// @param preferred_image_base Preferred image base used in report headers.
/// @return Report entries in ascending relative-address order, independent of filesystem enumeration order.
/// @throws std::runtime_error When a header is malformed or its function entry precedes the image base.
[[nodiscard]] std::vector<NativeReportTraceTarget>
native_report_trace_targets(const std::filesystem::path& report_directory, std::uint64_t preferred_image_base) {
    std::vector<NativeReportTraceTarget> targets;
    for (const auto& entry : std::filesystem::directory_iterator{report_directory}) {
        if (!entry.is_regular_file() || entry.path().extension() != ".md" || entry.path().filename() == "SUMMARY.md")
            continue;
        std::ifstream report_stream{entry.path(), std::ios::binary};
        std::string header;
        if (!report_stream || !std::getline(report_stream, header))
            throw std::runtime_error("Unable to read native function report header: " + entry.path().string());
        constexpr std::string_view function_prefix{"# Function `"};
        const auto name_start = header.find(function_prefix);
        const auto name_end = name_start == std::string::npos ? std::string::npos
                                                              : header.find('`', name_start + function_prefix.size());
        const auto address_marker = name_end == std::string::npos ? std::string::npos : header.find(" at `", name_end);
        const auto address_end = address_marker == std::string::npos ? std::string::npos
                                                                     : header.find('`', address_marker + 5U);
        if (name_start == std::string::npos || name_end == std::string::npos || address_marker == std::string::npos ||
            address_end == std::string::npos)
            throw std::runtime_error("Malformed native function report header: " + entry.path().string());
        const auto preferred_entry = std::stoull(
            header.substr(address_marker + 5U, address_end - address_marker - 5U), nullptr, 0);
        if (preferred_entry < preferred_image_base)
            throw std::runtime_error("Native function report entry precedes its preferred image base: " +
                                     entry.path().string());
        targets.push_back({header.substr(name_start + function_prefix.size(), name_end - name_start -
                                                                                 function_prefix.size()),
                           preferred_entry - preferred_image_base});
    }
    std::ranges::sort(targets, {}, &NativeReportTraceTarget::relative_entry);
    return targets;
}

/// Builds a filesystem-safe, fixture-stable golden stem from the selected function's recovered name.
/// @param function_name Demangled function name from the native report.
/// @return A readable function-oriented stem independent of its relocated entry address.
[[nodiscard]] std::string native_report_snapshot_golden_name(std::string_view function_name) {
    std::string result{"native_report_"};
    for (std::size_t index{}; index < function_name.size(); ++index) {
        const auto value = static_cast<unsigned char>(function_name[index]);
        if ((value >= 'a' && value <= 'z') || (value >= 'A' && value <= 'Z') ||
            (value >= '0' && value <= '9') || value == '_') {
            result.push_back(static_cast<char>(value));
        } else if (value == ':' && index + 1U < function_name.size() && function_name[index + 1U] == ':') {
            result.append("__");
            ++index;
        } else {
            result.push_back('_');
        }
    }
    return result;
}

/// Reads a complete UTF-8 JSON artifact so tests compare persisted bytes rather than reconstructed DTO fields.
/// @param path Snapshot or prepared-schema file emitted by the production RPC.
/// @return Every byte in the file, including its canonical final newline.
/// @throws std::runtime_error When the file cannot be opened or read completely.
[[nodiscard]] std::string read_snapshot_text(const std::filesystem::path& path) {
    std::ifstream input{path, std::ios::binary};
    if (!input)
        throw std::runtime_error("Unable to open generated schema snapshot: " + path.string());
    std::string contents{std::istreambuf_iterator<char>{input}, std::istreambuf_iterator<char>{}};
    if (input.bad())
        throw std::runtime_error("Unable to read generated schema snapshot: " + path.string());
    return contents;
}

/// Compares a persisted snapshot and its linked recording schema as complete UTF-8 documents, normalizing raw values
/// for schema bindings explicitly declared as address_or_bytes because those may contain ASLR-dependent addresses.
/// @param snapshot_path File emitted by the production snapshot RPC.
/// @param golden_name Stable stem shared by the reviewed snapshot and schema baselines.
/// @return No value; GoogleTest records path, parse, linkage, and complete-text failures.
void compare_snapshot_artifacts(const std::filesystem::path& snapshot_path, std::string_view golden_name) {
    const auto snapshot_text = read_snapshot_text(snapshot_path);
    JsonValue snapshot;
    ASSERT_NO_THROW(snapshot = JsonValue::parse(snapshot_text)) << snapshot_path.string();
    ASSERT_NE(snapshot.find("schemaPath"), nullptr) << snapshot_text;
    const std::filesystem::path schema_reference{snapshot.at("schemaPath").string()};
    ASSERT_FALSE(schema_reference.empty());
    ASSERT_FALSE(schema_reference.is_absolute()) << schema_reference.string();
    ASSERT_FALSE(schema_reference.has_root_name()) << schema_reference.string();
    ASSERT_EQ(schema_reference.parent_path(), std::filesystem::path{"schemas"}) << schema_reference.string();
    ASSERT_TRUE(std::ranges::none_of(schema_reference, [](const auto& component) {
        return component == "..";
    })) << schema_reference.string();
    const auto schema_path = snapshot_path.parent_path() / schema_reference;
    ASSERT_TRUE(std::filesystem::is_regular_file(schema_path)) << schema_path.string();
    const auto schema_text = read_snapshot_text(schema_path);
    JsonValue schema;
    ASSERT_NO_THROW(schema = JsonValue::parse(schema_text)) << schema_path.string();
    ASSERT_EQ(schema.at("format").string(), "recode.snapshot_recording_schema") << schema_text;

    // Production stores immutable recording schemas by content hash. Test goldens instead use their existing stable
    // scenario stem so fixture address/layout changes update one readable schema file instead of accumulating hash
    // variants in the repository.
    const auto stable_schema_reference =
        std::filesystem::path{"schemas"} / (std::string{golden_name} + ".schema.json");
    auto comparable_snapshot_text = snapshot_text;
    const auto generated_schema_link = "\"schemaPath\": \"" + schema_reference.generic_string() + "\"";
    const auto stable_schema_link = "\"schemaPath\": \"" + stable_schema_reference.generic_string() + "\"";
    const auto schema_link_position = comparable_snapshot_text.find(generated_schema_link);
    ASSERT_NE(schema_link_position, std::string::npos) << snapshot_text;
    comparable_snapshot_text.replace(schema_link_position, generated_schema_link.size(), stable_schema_link);

    std::vector<std::string> address_or_bytes_ids;
    for (const auto& schema_entry : schema.at("schemas").array()) {
        for (const auto section : {std::string_view{"bindings"}, std::string_view{"cells"}}) {
            const auto* records = schema_entry.find(section);
            if (records == nullptr || !records->is_array())
                continue;
            for (const auto& record : records->array()) {
                const auto* encoding = record.find("encoding");
                const auto* id = record.find("id");
                if (encoding != nullptr && encoding->is_string() && encoding->string() == "address_or_bytes" &&
                    id != nullptr && id->is_string())
                    address_or_bytes_ids.push_back(id->string());
            }
        }
    }
    std::ranges::sort(address_or_bytes_ids);
    address_or_bytes_ids.erase(std::unique(address_or_bytes_ids.begin(), address_or_bytes_ids.end()),
                               address_or_bytes_ids.end());
    for (const auto& id : address_or_bytes_ids) {
        const auto marker = "\"id\": \"" + id + "\"";
        std::size_t search_from{};
        while ((search_from = comparable_snapshot_text.find(marker, search_from)) != std::string::npos) {
            const auto next_record = comparable_snapshot_text.find("\"id\": \"", search_from + marker.size());
            const auto record_end = next_record == std::string::npos ? comparable_snapshot_text.size() : next_record;
            const auto value_start = comparable_snapshot_text.find("\"value\": {", search_from + marker.size());
            if (value_start == std::string::npos || value_start >= record_end) {
                search_from = record_end;
                continue;
            }
            const auto bytes_kind = comparable_snapshot_text.find("\"kind\": \"bytes\"", value_start);
            if (bytes_kind == std::string::npos || bytes_kind >= record_end) {
                search_from = record_end;
                continue;
            }
            const auto hex_marker = comparable_snapshot_text.find("\"hex\": \"", bytes_kind);
            if (hex_marker == std::string::npos || hex_marker >= record_end) {
                search_from = record_end;
                continue;
            }
            const auto hex_start = hex_marker + std::string_view{"\"hex\": \""}.size();
            const auto hex_end = comparable_snapshot_text.find('"', hex_start);
            if (hex_end == std::string::npos || hex_end > record_end) {
                search_from = record_end;
                continue;
            }
            // Keep pointer width and byte-value shape while avoiding test dependence on a process image base.
            const auto byte_count = hex_end - hex_start;
            comparable_snapshot_text.replace(hex_start, byte_count, std::string(byte_count, '0'));
            search_from = hex_start + byte_count;
        }
    }

    const auto generated_root = std::filesystem::path{RECODE_RUNTIME_RPC_SNAPSHOT_TEST_OUTPUT_DIR};
    const auto golden_root = std::filesystem::path{RECODE_RUNTIME_RPC_SNAPSHOT_GOLDEN_DIR};
    const auto snapshot_comparison = recode::tests::report_snapshots::verify_or_rewrite(
        generated_root / (std::string{golden_name} + ".json"),
        golden_root / (std::string{golden_name} + ".json"), comparable_snapshot_text);
    EXPECT_TRUE(snapshot_comparison.success) << snapshot_comparison.message;
    if (snapshot_comparison.snapshot_written)
        std::cout << snapshot_comparison.message << '\n';
    const auto schema_comparison = recode::tests::report_snapshots::verify_or_rewrite(
        generated_root / (std::string{golden_name} + ".schema.json"),
        golden_root / (std::string{golden_name} + ".schema.json"), schema_text);
    EXPECT_TRUE(schema_comparison.success) << schema_comparison.message;
    if (schema_comparison.snapshot_written)
        std::cout << schema_comparison.message << '\n';
    // Keep the checked-in snapshot's stable scenario-named relative link resolvable beside its readable schema golden.
    const auto linked_schema_comparison = recode::tests::report_snapshots::verify_or_rewrite(
        generated_root / stable_schema_reference, golden_root / stable_schema_reference, schema_text);
    EXPECT_TRUE(linked_schema_comparison.success) << linked_schema_comparison.message;
    if (linked_schema_comparison.snapshot_written)
        std::cout << linked_schema_comparison.message << '\n';
}

/// Exposes a single full-text RPC snapshot capture flow to the focused integration cases.
class SchemaSnapshotIntegrationTest : public BackendServiceIntegrationTest {
protected:
    /// Captures the first trace invocation and compares both persisted artifacts as complete JSON text.
    /// @param function_name Exact function spelling in the checked-in fixture PDB and its TTD recording.
    /// @param golden_name Stable reviewed filename stem stored beneath the test module's snapshots directory.
    /// @return No value; GoogleTest records RPC, file, JSON, and golden comparison failures directly.
    void capture_and_compare(std::string_view function_name, std::string_view golden_name,
                             bool exercise_schema_choices = false) {
#if !defined(RECODE_HAS_TTD_REPLAY)
        GTEST_SKIP() << "Microsoft TTD Replay API is unavailable";
#else
        // Callee schemas include pointee effects only when the corresponding graph is in the project, so prepare
        // every fixture target first and keep those effects identical across isolated and full-suite test runs.
        ASSERT_TRUE(ensure_snapshot_functions_analyzed(snapshot_capture_function_names)) << analysis_error_;

        const auto trace_source = snapshot_ttd_fixture_trace_path();
        ASSERT_TRUE(std::filesystem::is_regular_file(trace_source)) << trace_source.string();
        const auto trace_directory = project_root_ / "recode" / "traces";
        std::error_code filesystem_error;
        std::filesystem::create_directories(trace_directory, filesystem_error);
        ASSERT_FALSE(filesystem_error) << filesystem_error.message();
        const auto project_trace = trace_directory / "test_analyzers_integration.run";
        std::filesystem::copy_file(trace_source, project_trace,
                                   std::filesystem::copy_options::overwrite_existing, filesystem_error);
        ASSERT_FALSE(filesystem_error) << filesystem_error.message();

        const auto function_id = function_id_for_pdb_name(function_name);
        const JsonValue::Object request{
            {"tracePath", JsonValue{project_trace.string()}},
            {"functionId", JsonValue{function_id}},
            {"limit", JsonValue{std::int64_t{1}}},
        };
        const auto result = trace_test_snapshot_create_when_ready(service(), JsonValue{request});
        ASSERT_EQ(result.at("targets").array().size(), 1U) << result.stringify();
        const auto& target = result.at("targets").array().front();
        ASSERT_EQ(target.at("status").string(), "created") << target.stringify();
        ASSERT_EQ(target.at("snapshotsCreated").integer(), 1) << target.stringify();
        ASSERT_EQ(target.at("snapshotFiles").array().size(), 1U) << target.stringify();

        auto emitted_path = std::filesystem::path{target.at("snapshotFiles").array().front().string()};
        if (!emitted_path.is_absolute())
            emitted_path = test_directory_for_function(function_id) / "snapshots" / emitted_path;
        compare_snapshot_artifacts(emitted_path, golden_name);

        if (exercise_schema_choices) {
            const auto initial_snapshot = JsonValue::parse(read_snapshot_text(emitted_path));
            const std::filesystem::path schema_reference{initial_snapshot.at("schemaPath").string()};
            const auto schema_directory = emitted_path.parent_path() / "schemas";
            const auto count_schemas = [&] {
                return static_cast<std::size_t>(std::ranges::count_if(
                    std::filesystem::directory_iterator{schema_directory}, std::filesystem::directory_iterator{},
                    [](const auto& entry) { return entry.is_regular_file() && entry.path().extension() == ".json"; }));
            };
            ASSERT_EQ(count_schemas(), 1U) << schema_directory.string();

            const auto capture_again = [&](std::optional<std::string_view> schema_file) {
                JsonValue::Object repeated_request{{"tracePath", JsonValue{project_trace.string()}},
                                                   {"functionId", JsonValue{function_id}},
                                                   {"limit", JsonValue{std::int64_t{1}}}};
                if (schema_file)
                    repeated_request.emplace("schemaFile", JsonValue{std::string{*schema_file}});
                const auto repeated_result = trace_test_snapshot_create_when_ready(
                    service(), JsonValue{std::move(repeated_request)});
                const auto& repeated_target = repeated_result.at("targets").array().front();
                if (repeated_target.at("status").string() != "created" ||
                    repeated_target.at("snapshotFiles").array().size() != 1U)
                    throw std::runtime_error("Repeated or custom-schema snapshot recording did not create one file.");
                auto repeated_path = std::filesystem::path{
                    repeated_target.at("snapshotFiles").array().front().string()};
                if (!repeated_path.is_absolute())
                    repeated_path = test_directory_for_function(function_id) / "snapshots" / repeated_path;
                return repeated_path;
            };

            std::filesystem::path repeated_path;
            ASSERT_NO_THROW(repeated_path = capture_again(std::nullopt));
            const auto repeated_snapshot = JsonValue::parse(read_snapshot_text(repeated_path));
            EXPECT_EQ(repeated_snapshot.at("schemaPath").string(), schema_reference.generic_string());
            EXPECT_EQ(count_schemas(), 1U)
                << "Identical automatic High-Pcode preparation must reuse its existing schema file.";

            std::filesystem::path custom_path;
            ASSERT_NO_THROW(custom_path = capture_again(schema_reference.filename().string()));
            const auto custom_snapshot = JsonValue::parse(read_snapshot_text(custom_path));
            EXPECT_EQ(custom_snapshot.at("schemaPath").string(), schema_reference.generic_string());
            EXPECT_EQ(count_schemas(), 1U)
                << "Using an existing custom schema must not create a duplicate recording-schema artifact.";
        }
#endif
    }
};

/// Exercises automatic schema reuse and a schema-file replay through the same production TTD snapshot RPC.
TEST_F(SchemaSnapshotIntegrationTest, SnapshotCreationReusesAutomaticSchemaAndAcceptsCustomSchema) {
    capture_and_compare("snapshot_nested_leaf", "example_nested_leaf", true);
}

/// Names one native fixture path and the complete JSON goldens reviewed for its snapshot and prepared schema.
struct SnapshotExampleCase {
    /// Exact PDB name imported into the analyzer project before recording.
    std::string_view function_name;
    /// Stable golden stem shared by the snapshot and `.schema.json` artifact.
    std::string_view golden_name;
};

/// Applies the original native analyzer snapshot examples to the new high-Pcode RPC recording flow.
class SnapshotExampleIntegrationTest : public SchemaSnapshotIntegrationTest,
                                      public ::testing::WithParamInterface<SnapshotExampleCase> {};

/// Verifies every original analyzer example now emits and matches a complete snapshot/schema artifact pair.
TEST_P(SnapshotExampleIntegrationTest, SnapshotCreationExample) {
    capture_and_compare(GetParam().function_name, GetParam().golden_name);
}

/// Keeps separate generated test names for each restored function so failures identify the affected fixture scenario.
INSTANTIATE_TEST_SUITE_P(
    AdditionalAnalyzerSnapshotExamples, SnapshotExampleIntegrationTest,
    ::testing::Values(
        SnapshotExampleCase{"engine::Entity::update", "example_entity_update"},
        SnapshotExampleCase{"engine::Asset::size", "example_asset_size"},
        SnapshotExampleCase{"callback_mask", "example_callback_mask"},
        SnapshotExampleCase{"abort_path_two", "example_abort_path_two"},
        SnapshotExampleCase{"engine::ScriptAsset::size", "example_script_asset_size"},
        SnapshotExampleCase{"mutual_alpha", "example_mutual_alpha"},
        SnapshotExampleCase{"snapshot_kernel_api", "example_kernel_api"},
        SnapshotExampleCase{"snapshot_kernel_filetime", "kernel_filetime"},
        SnapshotExampleCase{"snapshot_kernel_heap_publish", "example_kernel_heap_publish"},
        SnapshotExampleCase{"snapshot_kernel_heap_graph_publish", "example_kernel_heap_graph_publish"},
        SnapshotExampleCase{"snapshot_kernel_api_tail", "example_kernel_api_tail"},
        SnapshotExampleCase{"snapshot_global_write_caller", "global_callee_effect"},
        SnapshotExampleCase{"snapshot_global_write_helper", "example_global_write_helper"},
        SnapshotExampleCase{"snapshot_static_qsort", "qsort_static"},
        SnapshotExampleCase{"qsort", "example_qsort_function"},
        SnapshotExampleCase{"snapshot_nested_control_flow", "example_nested_control_flow"},
        SnapshotExampleCase{"snapshot_nested_leaf", "example_nested_leaf"},
        SnapshotExampleCase{"snapshot_pointer_retarget", "example_pointer_retarget"},
        SnapshotExampleCase{"update_entity", "example_update_entity"}),
    [](const ::testing::TestParamInfo<SnapshotExampleCase>& info) {
        return std::string{info.param.golden_name};
    });

/// Names a historical focused recorder scenario and its target-specific full-text artifacts.
struct SnapshotRestoredCase {
    /// Suffix that preserves the original scenario identity in GoogleTest output.
    std::string_view test_name;
    /// Exact PDB function name that the High-Pcode RPC should record.
    std::string_view function_name;
    /// Reviewed snapshot/schema golden stem for this focused scenario.
    std::string_view golden_name;
};

/// Runs original focused scenarios that exercise callback, tail-transfer, prototype-width, and object lifetime edges.
class SnapshotRestoredIntegrationTest : public SchemaSnapshotIntegrationTest,
                                       public ::testing::WithParamInterface<SnapshotRestoredCase> {};

/// Verifies each restored focused path persists its complete record and the exact schema that explains its inputs.
TEST_P(SnapshotRestoredIntegrationTest, SnapshotCreationRestoredCase) {
    capture_and_compare(GetParam().function_name, GetParam().golden_name);
}

/// Gives every retained historical scenario its own stable test name and reviewed artifact pair.
INSTANTIATE_TEST_SUITE_P(
    RestoredSnapshotScenarios, SnapshotRestoredIntegrationTest,
    ::testing::Values(
        SnapshotRestoredCase{"SnapshotCreationResolvesIndirectCallbackDestinationPerInvocation", "invoke_callback",
                             "callback_indirect"},
        SnapshotRestoredCase{"SnapshotCreationSupportsDirectTailJmpAfterAnEarlyReturn", "update_entity_pointer",
                             "tail_jmp_early_return"},
        SnapshotRestoredCase{"SnapshotCreationCapturesComputedDirectTailJmpArguments", "update_entity_pointer",
                             "tail_jmp_computed_arguments"},
        SnapshotRestoredCase{"SnapshotCreationAndGeneratedRunnerSupportEightPositionalArguments",
                             "snapshot_eight_argument_caller", "eight_positional_arguments"},
        SnapshotRestoredCase{"SnapshotCreationAndGeneratedRunnerRejectWrongObjectMutationBranch",
                             "snapshot_damage", "damage_mutation_branch"},
        SnapshotRestoredCase{"SnapshotCreationCapturesEntityDestructorVtableWrite", "engine::Entity::~Entity",
                             "entity_destructor"},
        SnapshotRestoredCase{"SnapshotCreationPairsMutualRecursionReturnWithItsDynamicFrame", "mutual_alpha",
                             "example_mutual_alpha"},
        SnapshotRestoredCase{"SnapshotCreationCapturesObjectAndCalleeResultWithRegisterSavePair",
                             "engine::ScriptAsset::size", "example_script_asset_size"},
        SnapshotRestoredCase{"SnapshotCreationCapturesGlobalOnlyFunctionState", "abort_path_two",
                             "example_abort_path_two"},
        SnapshotRestoredCase{"SnapshotCreationCapturesKernelFiletimeOutputPointer", "snapshot_kernel_filetime",
                             "kernel_filetime"}),
    [](const ::testing::TestParamInfo<SnapshotRestoredCase>& info) {
        std::string name{info.param.test_name};
        constexpr std::string_view prefix{"SnapshotCreation"};
        if (name.starts_with(prefix))
            name.erase(0U, prefix.size());
        return name;
    });

/// Runs a scoped project cleanup action so process-local type mutations do not affect later integration scenarios.
class SnapshotMutationRestore final {
public:
    /// Retains the cleanup operation that restores the fixture project after a temporary RPC edit.
    /// @param action Callable that closes the project and discards its process-local metadata overrides.
    explicit SnapshotMutationRestore(std::function<void()> action) : action_{std::move(action)} {}

    /// Restores the suite's project state even when an assertion exits the test body early.
    ~SnapshotMutationRestore() noexcept {
        if (!action_)
            return;
        try {
            action_();
        } catch (const std::exception& error) {
            ADD_FAILURE() << "Unable to restore snapshot fixture state: " << error.what();
        } catch (...) {
            ADD_FAILURE() << "Unable to restore snapshot fixture state after an unknown error";
        }
    }

    /// Prohibits copying so the project cleanup executes exactly once.
    SnapshotMutationRestore(const SnapshotMutationRestore&) = delete;

    /// Prohibits copying so the project cleanup executes exactly once.
    SnapshotMutationRestore& operator=(const SnapshotMutationRestore&) = delete;

private:
    /// Cleanup callback whose lifetime matches the test scope.
    std::function<void()> action_;
};

/// Confirms the fixture PDB resolves procedure, global-data, and static-data names to distinct symbol categories.
TEST(PdbSymbolResolver, ResolvesFixtureFunctionsAndGlobalsByPdbName) {
    const PdbSymbolResolver fixture_symbols{std::filesystem::path{RECODE_RUNTIME_RPC_SNAPSHOT_FIXTURE_PATH}};
    const std::array<std::string_view, 21> function_names{
        "demangle_fixture::Calculator::add", "engine::Entity::~Entity", "engine::Asset::size",
        "engine::ScriptAsset::size", "engine::Entity::update", "callback_mask", "abort_path_two",
        "mutual_alpha", "update_entity", "snapshot_kernel_api", "qsort", "snapshot_compare_ints",
        "snapshot_static_qsort", "snapshot_nested_leaf", "snapshot_nested_control_flow", "snapshot_pointer_retarget",
        "snapshot_kernel_filetime", "snapshot_kernel_api_tail", "snapshot_kernel_heap_graph_publish",
        "snapshot_global_write_helper", "snapshot_global_write_caller"};
    for (const auto function_name : function_names)
        EXPECT_GT(fixture_symbols.function_rva(function_name), 0U) << function_name;
    EXPECT_GT(fixture_symbols.function_rva("mutual_beta"), 0U);
    EXPECT_GT(fixture_symbols.global_rva("engine_selector"), 0U);
    EXPECT_GT(fixture_symbols.global_rva("engine_state"), 0U);
    EXPECT_GT(fixture_symbols.global_rva("snapshot_output_only_global"), 0U);
    EXPECT_GT(fixture_symbols.global_rva("snapshot_heap_graph_published"), 0U);
    EXPECT_GT(fixture_symbols.data_rva("engine_static_cache"), 0U);
    EXPECT_THROW(static_cast<void>(fixture_symbols.function_rva("engine_state")), std::runtime_error);
    EXPECT_THROW(static_cast<void>(fixture_symbols.global_rva("update_entity")), std::runtime_error);
    EXPECT_THROW(static_cast<void>(fixture_symbols.global_rva("engine_static_cache")), std::runtime_error);

    auto fixture_pdb_path = std::filesystem::path{RECODE_RUNTIME_RPC_SNAPSHOT_FIXTURE_PATH};
    fixture_pdb_path.replace_extension(".pdb");
    const auto parsed = recode::pdb::universal::PdbReader::parse(fixture_pdb_path);
    ASSERT_TRUE(parsed) << parsed.error().message;
    const auto filetime = std::ranges::find_if(parsed->symbols, [](const auto& symbol) {
        return symbol.name == "snapshot_kernel_filetime" && symbol.function;
    });
    ASSERT_NE(filetime, parsed->symbols.end());
    const auto filetime_abi = parsed->procedure_abi_signature(filetime->type_index);
    ASSERT_TRUE(filetime_abi);
    ASSERT_EQ(filetime_abi->parameter_types.size(), 1U);
    EXPECT_EQ(filetime_abi->parameter_types.front(), "SnapshotFileTime *");
    EXPECT_NE(std::ranges::find_if(parsed->types, [](const auto& type) {
                  return type.name == "SnapshotFileTime" && type.kind == "struct" && type.size == 8U;
              }),
              parsed->types.end());
}

/// Preserves the RPC-visible PDB-recovered member ABI and its pointer type identity.
TEST_F(BackendServiceIntegrationTest, SnapshotTargetMetadataUsesPdbRecoveredMemberAbi) {
    const std::array<std::string_view, 1> pdb_targets{"demangle_fixture::Calculator::add"};
    ASSERT_TRUE(ensure_snapshot_functions_analyzed(pdb_targets)) << analysis_error_;
    const auto function_id = function_id_for_pdb_name("demangle_fixture::Calculator::add");
    const auto function = service().handle("function/get", object({{"functionId", function_id}}));
    const auto* name = function.find("name");
    ASSERT_NE(name, nullptr) << function.stringify();
    ASSERT_EQ(name->string(), "add") << function.stringify();
    const auto* prototype = function.find("prototype");
    ASSERT_NE(prototype, nullptr)
        << "function/get omitted the recovered ABI prototype for the PDB-backed fixture: " << function.stringify();
    const auto* prototype_parameters = prototype->find("parameters");
    ASSERT_NE(prototype_parameters, nullptr) << prototype->stringify();
    ASSERT_TRUE(prototype_parameters->is_array()) << prototype->stringify();
    const auto& parameters = prototype_parameters->array();
    ASSERT_EQ(parameters.size(), 3U);
    ASSERT_NE(parameters[0].find("displayType"), nullptr) << parameters[0].stringify();
    ASSERT_NE(parameters[0].find("typeId"), nullptr) << parameters[0].stringify();
    ASSERT_NE(parameters[0].find("ordinal"), nullptr) << parameters[0].stringify();
    EXPECT_EQ(parameters[0].at("displayType").string(), "::demangle_fixture::Calculator_*");
    EXPECT_TRUE(parameters[0].at("typeId").string().starts_with("type.pdb.signature.pointer."))
        << parameters[0].stringify();
    EXPECT_EQ(parameters[0].at("ordinal").integer(), 0);
    EXPECT_EQ(parameters[0].find("storage"), nullptr);
    EXPECT_EQ(parameters[1].at("displayType").string(), "int4");
    EXPECT_EQ(parameters[2].at("displayType").string(), "int4");
    EXPECT_EQ(parameters[1].find("storage"), nullptr);
    EXPECT_EQ(parameters[2].find("storage"), nullptr);

    const auto pointer_type = service().handle("type/get", object({{"typeId", parameters[0].at("typeId")}}));
    EXPECT_EQ(pointer_type.at("kind").string(), "pointer") << pointer_type.stringify();
    EXPECT_EQ(pointer_type.at("size").integer(), 8) << pointer_type.stringify();
}

/// Verifies the fifty historically selected native-report functions can each produce a linked snapshot/schema pair.
TEST_F(BackendServiceIntegrationTest, SnapshotCreationNativeReportCatalogContainsFiftyTraceExecutedFunctions) {
#if !defined(RECODE_HAS_TTD_REPLAY)
    GTEST_SKIP() << "Microsoft TTD Replay API is unavailable";
#else
    // The source-map regression may leave broad analyzer publications in this shared project; the snapshot catalog
    // uses a focused PDB import and needs a fresh projection so unrelated candidate instructions cannot shadow it.
    const auto closed_project = service().handle("project/close", object({}));
    ASSERT_EQ(closed_project.at("state").string(), "closed") << closed_project.stringify();
    reopen_after_close();

    const auto report_directory = std::filesystem::path{RECODE_RUNTIME_RPC_SOURCE_ROOT} /
                                  "tests/integration/reports/native-function-report-generation";
    const auto report_targets = native_report_trace_targets(report_directory, preferred_image_base());
    ASSERT_EQ(report_targets.size(), 396U) << report_directory.string();

    // Keep the trace subset stable by recovered names so adding exception support can move RVAs without changing
    // which fifty functions the snapshot catalog exercises.
    constexpr std::array<std::string_view, 50> selected_report_names{
        "filler_engine_a", "filler_engine_b", "filler_engine_c", "filler_engine_d",
        "demangle_fixture::Calculator::add", "demangle_fixture::Calculator::scale", "overload_fixture::combine",
        "callback_add", "callback_rotate", "callback_mask", "overloaded_sum", "overloaded_sum_float",
        "mutual_alpha", "mutual_beta", "sparse_mode", "update_entity", "snapshot::damage", "abort_path_one",
        "abort_path_two", "abort_path_three", "snapshot::kernel_api", "snapshot::kernel_filetime",
        "snapshot::kernel_heap_publish", "snapshot::kernel_heap_graph_publish", "snapshot::kernel_api_tail",
        "snapshot::global_write_helper", "snapshot::global_write_caller", "snapshot::compare_ints",
        "snapshot::static_qsort", "snapshot::nested_leaf", "snapshot::nested_control_flow",
        "snapshot::pointer_retarget", "snapshot::eight_argument_callee", "snapshot::eight_argument_caller",
        "engine::Asset::Asset", "engine::Entity::Entity", "engine::Asset::_Asset", "engine::Entity::_Entity",
        "engine::ScriptAsset::checksum", "engine::Ped::damage", "engine::Vehicle::refuel",
        "engine::Player::select_weapon", "engine::Asset::size", "engine::ScriptAsset::size",
        "engine::TextureAsset::size", "engine::Entity::update", "engine::Ped::update", "engine::Player::update",
        "guard::check_icall_nop", "__security_check_cookie"};
    std::string selected_rvas;
    for (const auto& name : selected_report_names) {
        const auto target = std::ranges::find(report_targets, name, &NativeReportTraceTarget::name);
        ASSERT_NE(target, report_targets.end()) << "Missing native report function " << name;
        if (!selected_rvas.empty())
            selected_rvas.push_back(';');
        selected_rvas += std::format("0x{:X}", target->relative_entry);
    }
    // snapshot::static_qsort calls the statically linked qsort body. Analyze that dependency by its PDB name so
    // the trace recorder can bind the call site to its durable function instead of recording an opaque passthrough.
    const auto qsort_dependency = std::ranges::find(report_targets, std::string{"qsort"},
                                                    &NativeReportTraceTarget::name);
    ASSERT_NE(qsort_dependency, report_targets.end());
    selected_rvas += std::format(";0x{:X}", qsort_dependency->relative_entry);
    try {
        auto pdb_path = fixture_path_;
        pdb_path.replace_extension(".pdb");
        analysis_result_ = start_analysis_when_idle(
            object({{"analyzerIds", JsonValue{JsonValue::Array{JsonValue{"pdb-universal"}}}},
                    {"settings", object({{"pdb-universal", object({{"pdbPath", pdb_path.string()},
                                                                      {"functionRvas", selected_rvas}})}})}}));
    } catch (const std::exception& error) {
        FAIL() << "Unable to analyze selected native report RVAs: " << error.what();
        return;
    }

    const auto trace_source = snapshot_ttd_fixture_trace_path();
    ASSERT_TRUE(std::filesystem::is_regular_file(trace_source)) << trace_source.string();
    const auto trace_directory = project_root_ / "recode" / "traces";
    std::error_code filesystem_error;
    std::filesystem::create_directories(trace_directory, filesystem_error);
    ASSERT_FALSE(filesystem_error) << filesystem_error.message();
    const auto project_trace = trace_directory / trace_source.filename();
    std::filesystem::copy_file(trace_source, project_trace, std::filesystem::copy_options::overwrite_existing,
                               filesystem_error);
    ASSERT_FALSE(filesystem_error) << filesystem_error.message();

    JsonValue::Array function_ids;
    std::vector<std::pair<std::string, NativeReportTraceTarget>> targets_by_id;
    for (const auto name : selected_report_names) {
        const auto target = std::ranges::find(report_targets, name, &NativeReportTraceTarget::name);
        ASSERT_NE(target, report_targets.end());
        const auto function_id = function_id_at_entry(
            std::format("0x{:X}", preferred_image_base() + target->relative_entry));
        std::filesystem::create_directories(test_directory_for_function(function_id), filesystem_error);
        ASSERT_FALSE(filesystem_error) << filesystem_error.message();
        function_ids.emplace_back(function_id);
        targets_by_id.emplace_back(function_id, *target);
    }

    // The batch endpoint does not poll pending decompilation tasks, so prepare each selected target before capture.
    for (const auto& function_id : function_ids) {
        try {
            static_cast<void>(decompiler_get_when_ready(service(), function_id.string()));
        } catch (const std::exception& error) {
            FAIL() << "Unable to prepare snapshot report function " << function_id.string() << ": " << error.what();
            return;
        }
    }
    // Batch one trace invocation for every selected report row through the production High-Pcode snapshot RPC.
    // The RPC leaves targets pending when a directly called function still needs its queued durable graph; retry only
    // those targets so already captured functions do not replay the same TTD trace again.
    const auto capture_batch = [&](const std::vector<std::string>& ids) {
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::minutes{5};
        while (std::chrono::steady_clock::now() < deadline) {
            JsonValue::Array selected_ids;
            selected_ids.reserve(ids.size());
            for (const auto& id : ids)
                selected_ids.emplace_back(id);
            try {
                return service().handle(
                    "traceTestSnapshot/create",
                    object({{"tracePath", project_trace.string()}, {"functionIds", JsonValue{std::move(selected_ids)}},
                            {"limit", std::int64_t{1}}}));
            } catch (const std::exception& error) {
                const auto queued_id = queued_source_function_id(error.what());
                if (!queued_id)
                    throw;
                wait_for_decompilation_task(service(), *queued_id, deadline);
                std::this_thread::sleep_for(std::chrono::milliseconds{25});
            }
        }
        throw std::runtime_error("Snapshot report batch remained queued for source generation: " +
                                 (ids.empty() ? std::string{"empty batch"} : ids.front()));
    };
    std::map<std::string, JsonValue, std::less<>> target_results;
    const auto pending_targets = [&](const JsonValue& batch_result) {
        std::set<std::string, std::less<>> retry_targets;
        std::set<std::string, std::less<>> queued_functions;
        constexpr std::string_view target_queued{
            "The function snapshot is queued for asynchronous decompilation"};
        constexpr std::string_view callee_queued{
            "Snapshot callee graph is queued for asynchronous decompilation: "};
        for (const auto& target : batch_result.at("targets").array()) {
            const auto& target_id = target.at("functionId").string();
            if (target.at("status").string() != "failed")
                continue;
            for (const auto& diagnostic : target.at("diagnostics").array()) {
                const auto& message = diagnostic.at("message").string();
                if (message.find(target_queued) != std::string::npos) {
                    retry_targets.insert(target_id);
                    queued_functions.insert(target_id);
                    break;
                }
                if (const auto queued_id = queued_function_id(message, callee_queued)) {
                    retry_targets.insert(target_id);
                    queued_functions.insert(*queued_id);
                    break;
                }
            }
        }
        return std::pair{std::move(retry_targets), std::move(queued_functions)};
    };

    JsonValue result;
    try {
        std::vector<std::string> ids;
        ids.reserve(function_ids.size());
        for (const auto& id : function_ids)
            ids.push_back(id.string());
        result = capture_batch(ids);
    } catch (const std::exception& error) {
        FAIL() << "Unable to start the snapshot report batch: " << error.what();
        return;
    }
    const auto remember_targets = [&](const JsonValue& batch_result) {
        for (const auto& target : batch_result.at("targets").array())
            target_results.insert_or_assign(target.at("functionId").string(), target);
    };
    remember_targets(result);
    auto [targets_to_retry, queued_functions] = pending_targets(result);
    const auto retry_deadline = std::chrono::steady_clock::now() + std::chrono::minutes{5};
    while (!targets_to_retry.empty() && std::chrono::steady_clock::now() < retry_deadline) {
        for (const auto& queued_function : queued_functions)
            wait_for_decompilation_task(service(), queued_function, retry_deadline);
        std::vector<std::string> retry_ids{targets_to_retry.begin(), targets_to_retry.end()};
        result = capture_batch(retry_ids);
        remember_targets(result);
        std::tie(targets_to_retry, queued_functions) = pending_targets(result);
    }
    ASSERT_TRUE(targets_to_retry.empty()) << "Snapshot report targets remained queued after their dependency tasks: ";
    JsonValue::Array complete_targets;
    complete_targets.reserve(target_results.size());
    for (auto& [function_id, target] : target_results) {
        static_cast<void>(function_id);
        complete_targets.push_back(std::move(target));
    }
    result = object({{"targets", JsonValue{std::move(complete_targets)}}});
    ASSERT_EQ(result.at("targets").array().size(), selected_report_names.size()) << result.stringify();
    std::size_t validated_snapshots{};
    std::set<std::string, std::less<>> golden_names;
    for (const auto& [function_id, target_identity] : targets_by_id) {
        const auto target_result = std::ranges::find_if(result.at("targets").array(), [&](const JsonValue& value) {
            return value.at("functionId").string() == function_id;
        });
        ASSERT_NE(target_result, result.at("targets").array().end()) << function_id;
        ASSERT_EQ(target_result->at("status").string(), "created")
            << target_identity.name << ": " << target_result->at("diagnostics").stringify();
        ASSERT_EQ(target_result->at("snapshotsCreated").integer(), 1) << target_result->stringify();
        ASSERT_EQ(target_result->at("snapshotFiles").array().size(), 1U) << target_result->stringify();

        auto snapshot_path = std::filesystem::path{target_result->at("snapshotFiles").array().front().string()};
        if (!snapshot_path.is_absolute())
            snapshot_path = test_directory_for_function(function_id) / "snapshots" / snapshot_path;
        const auto snapshot_text = read_snapshot_text(snapshot_path);
        const auto snapshot = JsonValue::parse(snapshot_text);
        ASSERT_EQ(snapshot.at("format").string(), "recode.schema_function_snapshot") << snapshot_text;
        ASSERT_NE(snapshot.find("schemaPath"), nullptr) << snapshot_text;
        const std::filesystem::path schema_reference{snapshot.at("schemaPath").string()};
        ASSERT_FALSE(schema_reference.is_absolute()) << schema_reference.string();
        ASSERT_TRUE(std::ranges::none_of(schema_reference, [](const auto& component) {
            return component == "..";
        })) << schema_reference.string();
        const auto schema_path = snapshot_path.parent_path() / schema_reference;
        ASSERT_TRUE(std::filesystem::is_regular_file(schema_path)) << schema_path.string();
        const auto schema = JsonValue::parse(read_snapshot_text(schema_path));
        ASSERT_EQ(schema.at("format").string(), "recode.snapshot_recording_schema");
        ASSERT_EQ(schema.at("target").at("key").string(), snapshot.at("targetKey").string());
        const auto golden_name = native_report_snapshot_golden_name(target_identity.name);
        ASSERT_TRUE(golden_names.insert(golden_name).second)
            << "Native report function names must map to unique stable schema goldens: " << target_identity.name;
        // Each catalog row is independently frozen as complete snapshot and schema text so success status alone
        // cannot hide a malformed memory route, missing call boundary, or changed result value.
        compare_snapshot_artifacts(snapshot_path, golden_name);
        ++validated_snapshots;
    }
    EXPECT_EQ(validated_snapshots, 50U);
#endif
}

/// Keeps the mapped-unique local-type RPC regression covered and closes its project to discard the scoped override.
TEST_F(BackendServiceIntegrationTest, SnapshotLocalTypeAssignmentAcceptsInt8ForPointerLocal) {
    const std::array<std::string_view, 1> target_functions{"snapshot_pointer_retarget"};
    ASSERT_TRUE(ensure_snapshot_functions_analyzed(target_functions)) << analysis_error_;
    const auto function_id = function_id_for_pdb_name("snapshot_pointer_retarget");
    const auto function = service().handle("function/get", object({{"functionId", function_id}}));
    const auto function_entry = std::stoull(function.at("entry").string(), nullptr, 0);
    const auto source_name = std::format("FUN_{:X}", function_entry);
    const auto function_directory = test_directory_for_function(function_id).parent_path().parent_path();
    const auto source_path = (function_directory / (source_name + ".cpp")).string();
    const auto initial_source = decompiler_get_when_ready(service(), function_id);
    const auto initial_map = service().handle(
        "source/map", object({{"documentPath", source_path}, {"functionId", function_id}}));
    const auto local_type = std::ranges::find_if(initial_map.at("entries").array(), [](const auto& entry) {
        return entry.at("entityType").string() == "local" &&
               entry.find("editTarget") != nullptr && entry.at("editTarget").string() == "type";
    });
    ASSERT_NE(local_type, initial_map.at("entries").array().end()) << initial_map.stringify();
    const auto local_name = local_type->at("name").string();
    ASSERT_NE(initial_source.at("source").string().find(local_name), std::string::npos)
        << initial_source.at("source").string();
    const auto local_id = local_type->at("entityId").string();
    ASSERT_NE(local_id.find(".mapped.unique."), std::string::npos) << local_id;
    SnapshotMutationRestore close_project{[] {
        const auto closed = BackendServiceIntegrationTest::service().handle("project/close", object({}));
        if (closed.at("state").string() != "closed")
            throw std::runtime_error("The isolated local-type fixture project did not close cleanly");
    }};

    JsonValue retyped;
    try {
        retyped = service().handle("source/setSymbolType",
                                   object({{"symbolId", local_id}, {"typeId", "type.int8"},
                                           {"ownerTypeId", function_id}, {"targetKind", "local"}}));
    } catch (const std::exception& error) {
        FAIL() << "Assigning int8 to snapshot_pointer_retarget::" << local_name << " through RPC failed: "
               << error.what();
    }
    EXPECT_EQ(retyped.at("entityId").string(), local_id) << retyped.stringify();
    const auto typed_source = decompiler_get_when_ready(service(), function_id);
    const auto typed_high_pcode =
        high_pcode_get_when_ready(service(), object({{"functionId", function_id}}));
    EXPECT_NE(typed_source.at("source").string().find("int8 " + local_name + ";"), std::string::npos)
        << typed_source.at("source").string();
    EXPECT_EQ(typed_source.at("source").string().find("int4* " + local_name + ";"), std::string::npos)
        << typed_source.at("source").string();
    EXPECT_NE(typed_source.at("source").string().find("*(int4 *)" + local_name), std::string::npos)
        << typed_source.at("source").string() << typed_high_pcode.stringify();
    EXPECT_EQ(typed_source.at("source").string().find("*" + local_name), std::string::npos)
        << typed_source.at("source").string() << typed_high_pcode.stringify();
}

/// Verifies the RPC-side ABI fallback resolves positional registers and stops inferring volatile inputs at CALL.
TEST(SnapshotAbi, MapsRegistersAndStackAndBoundsMissingPrototypeInference) {
    EXPECT_EQ(snapshot_abi::normalize_windows_x64_calling_convention(64U, "__cdecl", false), "windows-x64");
    EXPECT_EQ(snapshot_abi::normalize_windows_x64_calling_convention(32U, "__cdecl", false), "__cdecl");

    const auto rcx = snapshot_abi::locate_windows_x64_argument(
        0U, false, 8U, snapshot_abi::WindowsX64ArgumentBoundary::pre_call);
    ASSERT_TRUE(rcx);
    EXPECT_EQ(rcx->kind, snapshot_abi::WindowsX64ArgumentLocationKind::integer_register);
    EXPECT_EQ(rcx->register_space_offset, 8U);

    const auto xmm1 = snapshot_abi::locate_windows_x64_argument(
        1U, true, 4U, snapshot_abi::WindowsX64ArgumentBoundary::pre_call);
    ASSERT_TRUE(xmm1);
    EXPECT_EQ(xmm1->kind, snapshot_abi::WindowsX64ArgumentLocationKind::floating_point_register);
    EXPECT_EQ(xmm1->register_space_offset, 0x1210U);
    EXPECT_EQ(xmm1->value_size, 4U);

    const auto fifth_argument = snapshot_abi::locate_windows_x64_argument(
        4U, false, 8U, snapshot_abi::WindowsX64ArgumentBoundary::pre_call);
    ASSERT_TRUE(fifth_argument);
    EXPECT_EQ(fifth_argument->kind, snapshot_abi::WindowsX64ArgumentLocationKind::stack_slot);
    EXPECT_EQ(fifth_argument->stack_pointer_displacement, 0x20U);
    EXPECT_FALSE(snapshot_abi::locate_windows_x64_argument(
        0U, false, 0U, snapshot_abi::WindowsX64ArgumentBoundary::pre_call));

    core::Instruction instruction_value;
    instruction_value.key.address = core::Address{core::AddressSpaceId{"ram"}, 0x3000U};
    instruction_value.pcode.instruction = instruction_value.key.address;
    instruction_value.pcode.operations = {
        core::PcodeOp{core::PcodeOpcode::copy, core::StorageLocation{"unique", 0x20U, 8U},
                      {core::StorageLocation{"register", 8U, 8U}}},
        core::PcodeOp{core::PcodeOpcode::copy, core::StorageLocation{"unique", 0x28U, 4U},
                      {core::StorageLocation{"register", 0x1210U, 4U}}},
        core::PcodeOp{core::PcodeOpcode::call, std::nullopt,
                      {core::StorageLocation{"const", 0x4000U, 8U}}},
        core::PcodeOp{core::PcodeOpcode::copy, core::StorageLocation{"unique", 0x30U, 8U},
                      {core::StorageLocation{"register", 128U, 8U}}},
    };
    const auto inferred = snapshot_abi::infer_windows_x64_entry_register_parameters({instruction_value});
    ASSERT_TRUE(inferred[0]);
    EXPECT_FALSE(inferred[0]->floating_point);
    EXPECT_EQ(inferred[0]->value_size, 8U);
    ASSERT_TRUE(inferred[1]);
    EXPECT_TRUE(inferred[1]->floating_point);
    EXPECT_EQ(inferred[1]->value_size, 4U);
    EXPECT_FALSE(inferred[2]) << "R8 is read only after CALL, so it is not evidence of a callee entry parameter";
}

} // namespace
} // namespace recode::runtime::rpc::tests
