// Module purpose: Verifies transactional artifact publication, reverse dependency lookup, and lossless nested access
// path persistence against a private runtime SQLite sidecar.
module;

#include <gtest/gtest.h>

export module recode.runtime.tests.decompilation_index;

import recode.core;
import recode.runtime.decompilation_index.snapshot;
import recode.runtime.decompilation_index.index;
import recode.runtime.source_materialization.file_publisher;
import recode.runtime.source_materialization.providers;
import recode.runtime.task_queue.sqlite_store;
import recode.runtime.storage.sqlite_connection;
import recode.observability.telemetry;
import std;

namespace recode::runtime::tests {
namespace decompilation_index = recode::runtime::decompilation_index;
namespace queue = recode::runtime::task_queue;
namespace source_materialization = recode::runtime::source_materialization;
namespace telemetry = recode::observability::telemetry;

/// Owns a unique temporary directory and removes its sidecar after index handles are closed.
class ScopedDependencyIndexDirectory final {
public:
    /// Creates an isolated test directory with a monotonic suffix to avoid concurrent test collisions.
    /// @param label Short test label used to make leftover paths diagnosable.
    explicit ScopedDependencyIndexDirectory(std::string_view label) {
        static std::atomic_uint64_t sequence{};
        path_ = std::filesystem::temp_directory_path() /
                ("recode-dependency-index-" + std::string(label) + "-" +
                 std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + "-" +
                 std::to_string(sequence.fetch_add(1U)));
        std::filesystem::create_directories(path_);
    }

    /// Removes the temporary directory after all SQLite handles have been destroyed.
    ~ScopedDependencyIndexDirectory() {
        std::error_code ignored;
        std::filesystem::remove_all(path_, ignored);
    }

    /// Returns the isolated directory used by the test.
    /// @return Owned temporary directory path.
    [[nodiscard]] const std::filesystem::path& path() const noexcept {
        return path_;
    }

private:
    /// Temporary path owned by this test helper.
    std::filesystem::path path_;
};

template <typename T> [[nodiscard]] core::Result<T> unused_source_runtime_access() {
    return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                             "Unexpected source-materialization runtime access call"));
}

class GlobalArtifactRuntimeAccess final : public core::contracts::ISourceMaterializationRuntimeAccess {
public:
    [[nodiscard]] core::Result<std::uint64_t> latest_source_file_project_revision() const override {
        return unused_source_runtime_access<std::uint64_t>();
    }
    [[nodiscard]] core::Result<std::uint64_t> latest_source_file_generation() const override {
        return unused_source_runtime_access<std::uint64_t>();
    }
    [[nodiscard]] core::Result<std::optional<core::SourceMaterializationSourceMapSnapshot>>
    source_file_source_map(const core::SourceFileIdentity&) const override {
        return unused_source_runtime_access<std::optional<core::SourceMaterializationSourceMapSnapshot>>();
    }
    [[nodiscard]] core::Result<std::optional<core::SourceMaterializationSourceMapPage>>
    source_file_source_map_page(const core::SourceFileIdentity&,
                                std::span<const core::SourceMaterializationSourceMapEntity>,
                                std::optional<std::uint64_t>, std::size_t) const override {
        return unused_source_runtime_access<std::optional<core::SourceMaterializationSourceMapPage>>();
    }
    [[nodiscard]] core::Result<std::optional<core::SourceMaterializationSourceMapSnapshot>>
    source_file_source_map_candidates(const core::SourceFileIdentity&, std::uint32_t,
                                      std::uint32_t) const override {
        return unused_source_runtime_access<std::optional<core::SourceMaterializationSourceMapSnapshot>>();
    }
    [[nodiscard]] core::Result<core::SourceMaterializationTypeRefreshContext>
    source_data_type_refresh_context(std::string_view) const override {
        return unused_source_runtime_access<core::SourceMaterializationTypeRefreshContext>();
    }
    [[nodiscard]] core::Result<std::vector<core::SourceMaterializationFunctionLinkage>>
    source_file_function_linkages(const core::SourceFileIdentity&) const override {
        return unused_source_runtime_access<std::vector<core::SourceMaterializationFunctionLinkage>>();
    }
    [[nodiscard]] core::Result<std::vector<core::SourceMaterializationFunctionLinkage>>
    source_function_linkages(std::span<const std::string>) const override {
        return unused_source_runtime_access<std::vector<core::SourceMaterializationFunctionLinkage>>();
    }
    [[nodiscard]] core::Result<std::vector<core::SourceMaterializationGlobalLinkage>>
    source_global_linkages(std::span<const std::string>) const override {
        return unused_source_runtime_access<std::vector<core::SourceMaterializationGlobalLinkage>>();
    }
    [[nodiscard]] core::Result<core::SourceMaterializationDependentFunctionPage>
    source_dependent_functions(const core::SourceEntityDependency& dependency, std::string_view after_identity,
                               std::uint32_t limit) const override {
        ++dependency_page_reads;
        EXPECT_EQ(dependency.entity_kind, core::SourceDependencyEntityKind::global_symbol);
        const auto selected_owner_ids = owner_function_ids_by_global.find(dependency.entity_id);
        const auto& selected_function_ids = selected_owner_ids == owner_function_ids_by_global.end()
                                                ? owner_function_ids
                                                : selected_owner_ids->second;
        std::size_t offset{};
        if (!after_identity.empty()) {
            const auto previous = std::ranges::find(selected_function_ids, after_identity);
            if (previous == selected_function_ids.end())
                return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                         "Test owner cursor was not found"));
            offset = static_cast<std::size_t>(std::distance(selected_function_ids.begin(), previous)) + 1U;
        }
        const auto count = std::min<std::size_t>(limit, selected_function_ids.size() - offset);
        std::vector<std::string> selected(selected_function_ids.begin() + static_cast<std::ptrdiff_t>(offset),
                                          selected_function_ids.begin() + static_cast<std::ptrdiff_t>(offset + count));
        const auto has_more = offset + count < selected_function_ids.size();
        return core::SourceMaterializationDependentFunctionPage{
            std::move(selected), has_more ? std::optional<std::string>{selected_function_ids[offset + count - 1U]}
                                          : std::nullopt,
            7U, core::SourceDependencyCoverage::complete};
    }
    [[nodiscard]] core::Result<std::optional<std::string>>
    source_durable_artifact_json(std::string_view function_identity) const override {
        ++durable_artifact_reads;
        durable_artifact_function_ids.emplace_back(function_identity);
        const auto is_known_owner = std::ranges::find(owner_function_ids, function_identity) != owner_function_ids.end() ||
                                    std::ranges::any_of(owner_function_ids_by_global, [function_identity](const auto& entry) {
                                        return std::ranges::find(entry.second, function_identity) != entry.second.end();
                                    });
        EXPECT_TRUE(is_known_owner);
        if (const auto found = artifact_json_by_function.find(std::string{function_identity});
            found != artifact_json_by_function.end())
            return std::optional<std::string>{found->second};
        return std::optional<std::string>{artifact_json};
    }
    [[nodiscard]] core::Result<core::Bytes> read_project_memory(core::Address, std::size_t) const override {
        return unused_source_runtime_access<core::Bytes>();
    }
    [[nodiscard]] core::Result<core::DecodedInstruction>
    decode_instruction(const core::contracts::DecodeRequest&) const override {
        return unused_source_runtime_access<core::DecodedInstruction>();
    }

    std::vector<std::string> owner_function_ids{"function.owner"};
    std::unordered_map<std::string, std::vector<std::string>> owner_function_ids_by_global;
    std::unordered_map<std::string, std::string> artifact_json_by_function;
    std::string artifact_json;
    mutable std::size_t dependency_page_reads{};
    mutable std::size_t durable_artifact_reads{};
    mutable std::vector<std::string> durable_artifact_function_ids;
};

TEST(SourceMaterializationRuntimeProvider, IdentifiesStackAndRegisterReferencesAsNonMemoryTargets) {
    core::Reference reference;
    reference.kind = core::ReferenceKind::stack;
    EXPECT_TRUE(source_materialization::is_stack_or_register_masm_reference(reference));

    reference.kind = core::ReferenceKind::read;
    reference.location_kind = core::ReferenceLocationKind::stack;
    EXPECT_TRUE(source_materialization::is_stack_or_register_masm_reference(reference));

    reference.location_kind = core::ReferenceLocationKind::register_location;
    EXPECT_TRUE(source_materialization::is_stack_or_register_masm_reference(reference));

    reference.location_kind = core::ReferenceLocationKind::memory;
    EXPECT_FALSE(source_materialization::is_stack_or_register_masm_reference(reference));
}

TEST(SourceMaterializationRuntimeProvider, RecoversTypedGlobalsFromDurableArtifacts) {
    auto runtime = std::make_shared<GlobalArtifactRuntimeAccess>();
    runtime->artifact_json =
        R"({"rpcArtifact":{"globals":[{"id":"global.ram.0x1234","name":"g_state","typeId":"type.u32","space":"ram","address":"4660","size":4,"namespaceName":"game::state"}]}})";
    source_materialization::ProjectSourceMaterializationQueryProvider provider{
        std::shared_ptr<const core::contracts::IProjectQuery>{}, runtime};
    const std::array<std::string, 1U> requested{"global.ram.0x1234"};

    const auto recovered = provider.recover_global_symbols_from_durable_artifacts(requested);

    ASSERT_TRUE(recovered);
    ASSERT_EQ(recovered->size(), 1U);
    const auto& symbol = recovered->at("global.ram.0x1234");
    EXPECT_EQ(symbol.name, "g_state");
    EXPECT_EQ(symbol.type_id, "type.u32");
    EXPECT_EQ(symbol.address, 4660U);
    EXPECT_EQ(symbol.size, 4U);
    EXPECT_EQ(symbol.namespace_name, "game::state");
    EXPECT_EQ(runtime->dependency_page_reads, 1U);
    EXPECT_EQ(runtime->durable_artifact_reads, 1U);
}

TEST(SourceMaterializationRuntimeProvider, RecoversNativeGlobalWidthWithoutRpcPresentation) {
    auto runtime = std::make_shared<GlobalArtifactRuntimeAccess>();
    runtime->artifact_json = R"({"rpcBuildInput":{"varnodes":[
        {"space":"const","offset":"4660","size":8,"name":"DAT_1234"},
        {"space":"ram","offset":"4660","size":4,"name":"DAT_1234"},
        {"space":"ram","offset":"4661","size":16,"name":"DAT_1234"}
    ]}})";
    source_materialization::ProjectSourceMaterializationQueryProvider provider{
        std::shared_ptr<const core::contracts::IProjectQuery>{}, runtime};
    const std::array<std::string, 1U> requested{"global.ram.0x1234"};
    const auto recovered = provider.recover_global_symbols_from_durable_artifacts(requested);
    ASSERT_TRUE(recovered);
    ASSERT_EQ(recovered->size(), 1U);
    EXPECT_EQ(recovered->at(requested.front()).size, 4U);
    EXPECT_TRUE(recovered->at(requested.front()).type_id.empty());
}

TEST(SourceMaterializationRuntimeProvider, StopsDurableGlobalRecoveryAtItsArtifactReadBudget) {
    auto runtime = std::make_shared<GlobalArtifactRuntimeAccess>();
    runtime->owner_function_ids.clear();
    for (std::size_t index{}; index < 160U; ++index)
        runtime->owner_function_ids.push_back(std::format("function.{:03}", index));
    runtime->artifact_json = R"({"rpcArtifact":{"globals":[]}})";
    source_materialization::ProjectSourceMaterializationQueryProvider provider{
        std::shared_ptr<const core::contracts::IProjectQuery>{}, runtime};
    const std::array<std::string, 1U> requested{"global.ram.0x1234"};

    const auto recovered = provider.recover_global_symbols_from_durable_artifacts(requested);

    ASSERT_TRUE(recovered);
    EXPECT_TRUE(recovered->empty());
    EXPECT_EQ(runtime->dependency_page_reads, 8U);
    EXPECT_EQ(runtime->durable_artifact_reads, 128U);
}

TEST(SourceMaterializationRuntimeProvider, SharesArtifactBudgetAcrossGlobalOwnersFairly) {
    auto runtime = std::make_shared<GlobalArtifactRuntimeAccess>();
    runtime->owner_function_ids.clear();
    for (std::size_t index{}; index < 200U; ++index)
        runtime->owner_function_ids_by_global["global.ram.0x1000"].push_back(
            std::format("function.high_fanout.{:03}", index));
    runtime->owner_function_ids_by_global["global.ram.0x2000"].push_back("function.target_owner");
    runtime->artifact_json = R"({"rpcArtifact":{"globals":[]}})";
    runtime->artifact_json_by_function["function.target_owner"] =
        R"({"rpcArtifact":{"globals":[{"id":"global.ram.0x2000","name":"target","typeId":"type.u32","space":"ram","address":"8192","size":4}]}})";
    source_materialization::ProjectSourceMaterializationQueryProvider provider{
        std::shared_ptr<const core::contracts::IProjectQuery>{}, runtime};
    const std::array<std::string, 2U> requested{"global.ram.0x1000", "global.ram.0x2000"};

    const auto recovered = provider.recover_global_symbols_from_durable_artifacts(requested);

    ASSERT_TRUE(recovered);
    ASSERT_EQ(recovered->size(), 1U);
    EXPECT_EQ(recovered->at("global.ram.0x2000").type_id, "type.u32");
    EXPECT_GE(runtime->dependency_page_reads, 2U);
    EXPECT_EQ(runtime->durable_artifact_reads, 128U);
    ASSERT_GE(runtime->durable_artifact_function_ids.size(), 2U);
    EXPECT_EQ(runtime->durable_artifact_function_ids[1], "function.target_owner");
}

TEST(SourceMaterializationRuntimeProvider, RejectsMalformedDurableArtifactJson) {
    auto runtime = std::make_shared<GlobalArtifactRuntimeAccess>();
    runtime->artifact_json = "{not-json";
    source_materialization::ProjectSourceMaterializationQueryProvider provider{
        std::shared_ptr<const core::contracts::IProjectQuery>{}, runtime};
    const std::array<std::string, 1U> requested{"global.ram.0x1234"};

    const auto recovered = provider.recover_global_symbols_from_durable_artifacts(requested);

    EXPECT_FALSE(recovered);
    EXPECT_EQ(runtime->durable_artifact_reads, 1U);
}

TEST(RuntimeSourceMaterializationProvider, PublishesBytesAndSourceMapInOneFencedGeneration) {
    ScopedDependencyIndexDirectory directory{"indexed-source-publication"};
    auto opened = decompilation_index::SqliteDependencyIndex::open(
        directory.path() / "runtime.sqlite", "project:indexed-source-publication");
    ASSERT_TRUE(opened) << (opened ? "" : opened.error().message);
    source_materialization::ProjectSourceMaterializationFileIndexProvider provider{*opened};

    core::SourceMaterializedFile file;
    file.file_id = "generated:test-header";
    file.source_identity = {file.file_id};
    file.relative_path = "functions/test.h";
    file.file_kind = core::GeneratedSourceFileKind::header;
    file.generation = 1U;
    file.project_revision = 1U;
    file.content = "struct Test { int value; };\n";
    file.content_digest = "sha256:" + core::sha256_digest_hex(file.content);
    file.source_map.push_back(core::SourceMapEntry{
        .file_id = file.file_id,
        .relative_path = file.relative_path,
        .entity_id = "function:test",
        .entity_kind = core::SourceMaterializationEntityKind::function,
        .role = core::SourceMaterializationRangeRole::declaration,
        .name = "Test",
        .start_line = 0U,
        .start_column = 7U,
        .end_line = 0U,
        .end_column = 11U,
        .file_generation = file.generation,
    });
    const auto output_root = directory.path() / "generated";

    const auto first = provider.publish_materialized_file(file, output_root);
    ASSERT_TRUE(first) << (first ? "" : first.error().message);
    EXPECT_EQ(first->generation, 1U);
    EXPECT_TRUE(first->bytes_changed);
    EXPECT_FALSE(first->superseded);
    EXPECT_TRUE(std::filesystem::is_regular_file(output_root / file.relative_path));

    file.content = "struct Test { int updated; };\n";
    file.content_digest = "sha256:" + core::sha256_digest_hex(file.content);
    file.project_revision = 2U;
    const auto second = provider.publish_materialized_file(file, output_root);
    ASSERT_TRUE(second) << (second ? "" : second.error().message);
    EXPECT_EQ(second->generation, 2U)
        << "The runtime must fence a repeated request generation without copying and rewriting every map entry";
    ASSERT_TRUE(second->previous_relative_path.has_value());
    EXPECT_EQ(*second->previous_relative_path, file.relative_path);

    const auto snapshot = (*opened)->source_file_source_map(file.source_identity);
    ASSERT_TRUE(snapshot) << (snapshot ? "" : snapshot.error().message);
    ASSERT_TRUE(snapshot->has_value());
    EXPECT_EQ(snapshot->value().file_generation, 2U);
    ASSERT_EQ(snapshot->value().entries.size(), 1U);
    EXPECT_EQ(snapshot->value().entries.front().file_generation, 2U);

    auto stale = file;
    stale.project_revision = 1U;
    stale.content = "struct Test { int stale; };\n";
    stale.content_digest = "sha256:" + core::sha256_digest_hex(stale.content);
    const auto rejected = provider.publish_materialized_file(stale, output_root);
    ASSERT_TRUE(rejected) << (rejected ? "" : rejected.error().message);
    EXPECT_TRUE(rejected->superseded);
    EXPECT_FALSE(rejected->bytes_changed);
}

/// Owns a private generated-file fixture and restores read-only files before removing it on Windows.
class ScopedGeneratedFileDirectory final {
public:
    explicit ScopedGeneratedFileDirectory(std::string_view label)
        : path_(std::filesystem::temp_directory_path() /
                ("recode-generated-file-" + std::string{label} + "-" +
                 std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()))) {
        std::filesystem::create_directories(path_);
    }

    ~ScopedGeneratedFileDirectory() {
        std::error_code error;
        if (std::filesystem::exists(path_, error))
            for (const auto& entry : std::filesystem::recursive_directory_iterator(path_, error)) {
                if (error)
                    break;
                if (entry.is_regular_file(error))
                    static_cast<void>(source_materialization::GeneratedSourceFilePublisher::set_writable(
                        entry.path()));
            }
        std::filesystem::remove_all(path_, error);
    }

    [[nodiscard]] const std::filesystem::path& path() const noexcept { return path_; }

private:
    std::filesystem::path path_;
};

/// Builds the shared site for an expression whose ordered path traverses pointers, nested fields, and an array item.
/// @return Stable access site equivalent to a nested expression such as p->field1->field2[23].
[[nodiscard]] decompilation_index::DependencyAccessSite nested_field_access_site() {
    return decompilation_index::DependencyAccessSite{
        "space:ram/address:401000/op:7", "local:p",
        {{decompilation_index::AccessPathSegmentKind::pointer_dereference, {}, {}, "type:outer"},
         {decompilation_index::AccessPathSegmentKind::field, "field:outer.field1", {}, "type:inner-pointer"},
         {decompilation_index::AccessPathSegmentKind::pointer_dereference, {}, {}, "type:inner"},
         {decompilation_index::AccessPathSegmentKind::field, "field:inner.field2", {}, "type:array"},
         {decompilation_index::AccessPathSegmentKind::array_index, {}, "23", "type:leaf"}},
        "type:leaf", 7U};
}

/// Builds the artifact and dependency snapshot pair required for one atomic function generation publication.
/// @param task_id Monotonic queue task identity used to fence older running results.
/// @param second_field Stable nested field identity used to verify exact reverse lookup.
/// @return Matching artifact and complete dependency snapshot for one function.
[[nodiscard]] std::pair<decompilation_index::FunctionArtifactEnvelope, decompilation_index::FunctionDependencySnapshot>
make_nested_generation(std::uint64_t task_id, std::string second_field = "field:inner.field2",
                       std::string input_fingerprint = "input:5", std::uint64_t project_revision = 5U) {
    const auto site = nested_field_access_site();
    decompilation_index::FunctionArtifactEnvelope artifact{"function:consumer", input_fingerprint, project_revision,
                                                   R"({"source":"int consumer(void) { return 1; }"})",
                                                   R"({"nodes":[]})", R"({"ops":[],"values":[]})",
                                                   R"({"returnType":"int","inferred":true})", task_id};
    decompilation_index::FunctionDependencySnapshot dependencies{
        "function:consumer",
        std::move(input_fingerprint),
        project_revision,
        decompilation_index::DependencyCoverage::complete,
        {{{decompilation_index::DependencyEntityKind::global_symbol, "symbol:root", "read"}, "memory_read", site},
         {{decompilation_index::DependencyEntityKind::memory_region, "ram:0x140017ab4", "read"}, "memory_reference",
          std::nullopt},
         {{decompilation_index::DependencyEntityKind::structure_field, "field:outer.field1", "read"}, "field_read", site},
         {{decompilation_index::DependencyEntityKind::structure_field, std::move(second_field), "read"}, "field_read", site},
         {{decompilation_index::DependencyEntityKind::data_type, "type:leaf", "type_use"}, "value_type", site},
         {{decompilation_index::DependencyEntityKind::function, "function:callee", "call"}, "direct_call", std::nullopt},
         {{decompilation_index::DependencyEntityKind::function, "function:callee", "source_callee_target"},
          "direct_source_callee", std::nullopt},
         {{decompilation_index::DependencyEntityKind::call_target, "function:consumer", "source_callee_snapshot"},
          "source_callee_snapshot_complete", std::nullopt}}};
    return {std::move(artifact), std::move(dependencies)};
}

/// Verifies atomic artifact publication, sidecar recovery, and invalidation after the function input fingerprint changes.
TEST(RuntimeDependencyIndex, AtomicPublicationCompletesTheClaimedQueueRow) {
    ScopedDependencyIndexDirectory directory{"atomic-publication"};
    auto queue = queue::SqliteTaskQueue::open(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(queue) << (queue ? "" : queue.error().message);
    ASSERT_TRUE((*queue)->configure_queue("decompilation", 1U));
    const queue::TaskRequest request{"decompilation", "decompile_function", "function:consumer",
                                          "function:consumer", R"({"schemaVersion":1})", "input:5", 5U, 10,
                                          std::nullopt};
    const auto enqueued = (*queue)->enqueue_page(std::span{&request, 1U});
    ASSERT_TRUE(enqueued) << (enqueued ? "" : enqueued.error().message);
    const auto claimed = (*queue)->claim_next("decompilation", "lease:atomic", std::chrono::minutes{1});
    ASSERT_TRUE(claimed) << (claimed ? "" : claimed.error().message);
    ASSERT_TRUE(claimed->has_value());

    auto index = decompilation_index::SqliteDependencyIndex::open(directory.path() / "runtime.sqlite", "project:atomic");
    ASSERT_TRUE(index) << (index ? "" : index.error().message);
    auto [artifact, dependencies] = make_nested_generation(enqueued->front().task_id);
    artifact.run_id = static_cast<std::uint64_t>(claimed->value().active_run_id);
    artifact.artifact_json = "{\"schemaVersion\":1,\"source\":\"" + std::string(24U * 1024U, 'A') +
                             "\",\"rpcBuildInput\":{\"varnodes\":[]}}";
    artifact.cfg_json = "{\"payload\":\"" + std::string(12U * 1024U, 'B') + "\"}";
    artifact.dfg_json = "{\"payload\":\"" + std::string(8U * 1024U, 'C') + "\"}";
    const auto expected_artifact_json = artifact.artifact_json;
    const auto expected_cfg_json = artifact.cfg_json;
    const auto expected_dfg_json = artifact.dfg_json;
    const auto publication = (*index)->publish_and_complete(std::move(artifact), std::move(dependencies),
                                                            claimed->value().lease_owner);
    ASSERT_TRUE(publication) << (publication ? "" : publication.error().message);
    EXPECT_EQ(*publication, decompilation_index::ArtifactPublicationStatus::published);
    const auto counts = (*queue)->counts("decompilation");
    ASSERT_TRUE(counts) << (counts ? "" : counts.error().message);
    EXPECT_EQ(counts->completed, 1U);
    EXPECT_EQ(counts->running, 0U);
    const auto stored = (*index)->get_artifact("function:consumer", "input:5");
    ASSERT_TRUE(stored) << (stored ? "" : stored.error().message);
    EXPECT_TRUE(stored->has_value());
    EXPECT_EQ(stored->value().artifact_json, expected_artifact_json);
    EXPECT_EQ(stored->value().cfg_json, expected_cfg_json);
    EXPECT_EQ(stored->value().dfg_json, expected_dfg_json);
    auto raw_sidecar = recode::runtime::storage::SqliteConnection::open(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(raw_sidecar) << (raw_sidecar ? "" : raw_sidecar.error().message);
    const auto encoded_fields = (*raw_sidecar)->query_text_rows(
        "SELECT substr(artifact_json,2,5),substr(cfg_json,2,5),substr(dfg_json,2,5) "
        "FROM function_artifacts WHERE function_identity='function:consumer';");
    ASSERT_TRUE(encoded_fields) << (encoded_fields ? "" : encoded_fields.error().message);
    ASSERT_EQ(encoded_fields->size(), 1U);
    ASSERT_EQ(encoded_fields->front().size(), 3U);
    EXPECT_EQ(encoded_fields->front()[0], "RCDZ1");
    EXPECT_EQ(encoded_fields->front()[1], "RCDZ1");
    EXPECT_EQ(encoded_fields->front()[2], "RCDZ1");
    const std::string presentation_json = R"({"schemaVersion":1,"operations":[],"values":[]})";
    const auto cached_presentation =
        (*index)->cache_presentation_artifact("function:consumer", "input:5", presentation_json);
    ASSERT_TRUE(cached_presentation) << (cached_presentation ? "" : cached_presentation.error().message);
    auto reopened_index =
        decompilation_index::SqliteDependencyIndex::open(directory.path() / "runtime.sqlite", "project:atomic");
    ASSERT_TRUE(reopened_index) << (reopened_index ? "" : reopened_index.error().message);
    const auto restored = (*reopened_index)->get_artifact("function:consumer", "input:5");
    ASSERT_TRUE(restored) << (restored ? "" : restored.error().message);
    ASSERT_TRUE(restored->has_value());
    EXPECT_NE(restored->value().artifact_json.find("\"rpcArtifact\""), std::string::npos);

    const queue::TaskRequest successor{"decompilation", "decompile_function", "function:consumer",
                                       "function:consumer", R"({"schemaVersion":1})", "input:6", 6U, 10,
                                       std::nullopt};
    const auto queued_successor = (*queue)->enqueue_page(std::span{&successor, 1U});
    ASSERT_TRUE(queued_successor) << (queued_successor ? "" : queued_successor.error().message);
    ASSERT_EQ(queued_successor->size(), 1U);
    EXPECT_TRUE(queued_successor->front().new_run);
    const auto invalidated = (*index)->get_artifact("function:consumer", "input:5");
    ASSERT_TRUE(invalidated) << (invalidated ? "" : invalidated.error().message);
    EXPECT_FALSE(invalidated->has_value());
}

TEST(RuntimeDependencyIndex, FunctionSourceMapPagesUseIndexedRowsAndFenceArtifactGenerations) {
    ScopedDependencyIndexDirectory directory{"function-source-map-pages"};
    const auto queue = queue::SqliteTaskQueue::open(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(queue) << (queue ? "" : queue.error().message);
    auto index = decompilation_index::SqliteDependencyIndex::open(
        directory.path() / "runtime.sqlite", "project:function-source-map-pages");
    ASSERT_TRUE(index) << (index ? "" : index.error().message);

    auto [artifact, dependencies] = make_nested_generation(1U);
    const auto published = (*index)->publish(std::move(artifact), std::move(dependencies));
    ASSERT_TRUE(published) << (published ? "" : published.error().message);
    const std::string first_presentation =
        R"json({"instructionMappings":[{"map":"instruction-0"},{"map":"instruction-1"}],"instructionCoverageMappings":[{"map":"coverage-0"}],"highPcodeSourceNodes":[{"map":"pcode-0"}]})json";
    const auto cached = (*index)->cache_presentation_artifact("function:consumer", "input:5", first_presentation);
    ASSERT_TRUE(cached) << (cached ? "" : cached.error().message);

    const auto first = (*index)->source_function_map_page(
        "function:consumer", core::SourceMaterializationFunctionMapKind::instruction, std::nullopt, 1U);
    ASSERT_TRUE(first) << (first ? "" : first.error().message);
    ASSERT_TRUE(first->has_value());
    ASSERT_EQ(first->value().entries_json.size(), 1U);
    EXPECT_EQ(first->value().input_fingerprint, "input:5");
    EXPECT_EQ(first->value().total_entries, 2U);
    ASSERT_TRUE(first->value().next_cursor.has_value());
    EXPECT_EQ(first->value().next_cursor.value(), 0U);
    EXPECT_NE(first->value().entries_json.front().find("instruction-0"), std::string::npos);

    const auto second = (*index)->source_function_map_page(
        "function:consumer", core::SourceMaterializationFunctionMapKind::instruction,
        first->value().next_cursor, 1U);
    ASSERT_TRUE(second) << (second ? "" : second.error().message);
    ASSERT_TRUE(second->has_value());
    ASSERT_EQ(second->value().entries_json.size(), 1U);
    EXPECT_FALSE(second->value().next_cursor.has_value());
    EXPECT_NE(second->value().entries_json.front().find("instruction-1"), std::string::npos);

    const auto coverage = (*index)->source_function_map_page(
        "function:consumer", core::SourceMaterializationFunctionMapKind::instruction_coverage, std::nullopt, 1U);
    ASSERT_TRUE(coverage) << (coverage ? "" : coverage.error().message);
    ASSERT_TRUE(coverage->has_value());
    ASSERT_EQ(coverage->value().entries_json.size(), 1U);
    EXPECT_NE(coverage->value().entries_json.front().find("coverage-0"), std::string::npos);
    const auto high_pcode = (*index)->source_function_map_page(
        "function:consumer", core::SourceMaterializationFunctionMapKind::high_pcode, std::nullopt, 1U);
    ASSERT_TRUE(high_pcode) << (high_pcode ? "" : high_pcode.error().message);
    ASSERT_TRUE(high_pcode->has_value());
    ASSERT_EQ(high_pcode->value().entries_json.size(), 1U);
    EXPECT_NE(high_pcode->value().entries_json.front().find("pcode-0"), std::string::npos);

    auto raw_connection = recode::runtime::storage::SqliteConnection::open(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(raw_connection) << (raw_connection ? "" : raw_connection.error().message);
    const auto plan = (*raw_connection)->query_text_rows(
        "EXPLAIN QUERY PLAN SELECT entry_ordinal,payload_json FROM function_artifact_source_map_entries "
        "WHERE function_identity='function:consumer' AND map_kind=0 AND entry_ordinal>-1 "
        "ORDER BY entry_ordinal ASC LIMIT 257;");
    ASSERT_TRUE(plan) << (plan ? "" : plan.error().message);
    ASSERT_FALSE(plan->empty());
    EXPECT_NE(plan->front().back().find("SEARCH function_artifact_source_map_entries"), std::string::npos);
    EXPECT_EQ(plan->front().back().find("SCAN function_artifact_source_map_entries"), std::string::npos);

    auto [next_artifact, next_dependencies] = make_nested_generation(2U, "field:next", "input:6", 6U);
    const auto next_published = (*index)->publish(std::move(next_artifact), std::move(next_dependencies));
    ASSERT_TRUE(next_published) << (next_published ? "" : next_published.error().message);
    const std::string next_presentation = R"json({"instructionMappings":[{"map":"instruction-new"}]})json";
    const auto next_cached = (*index)->cache_presentation_artifact(
        "function:consumer", "input:6", next_presentation);
    ASSERT_TRUE(next_cached) << (next_cached ? "" : next_cached.error().message);
    const auto next_page = (*index)->source_function_map_page(
        "function:consumer", core::SourceMaterializationFunctionMapKind::instruction, std::nullopt, 1U);
    ASSERT_TRUE(next_page) << (next_page ? "" : next_page.error().message);
    ASSERT_TRUE(next_page->has_value());
    EXPECT_EQ(next_page->value().input_fingerprint, "input:6");
    ASSERT_EQ(next_page->value().entries_json.size(), 1U);
    EXPECT_NE(next_page->value().entries_json.front().find("instruction-new"), std::string::npos);
}

/// Keeps a completed ABI visible to a caller while forcing a new run on the same revision, without allowing
/// ordinary source reads, mismatched fingerprints, changed revisions, or source overlays to reuse that result.
TEST(RuntimeDependencyIndex, ForcedRefreshReusesOnlyExactPriorAbi) {
    for (const auto& [force, overlay, revision, expect_abi] : {
             std::tuple{true, false, 5U, true}, {false, false, 5U, false}, {true, true, 5U, false},
             {true, false, 6U, false}}) {
        ScopedDependencyIndexDirectory directory{"forced-abi"};
        const auto queue = queue::SqliteTaskQueue::open(directory.path() / "runtime.sqlite");
        ASSERT_TRUE(queue);
        ASSERT_TRUE((*queue)->configure_queue("decompilation", 1U));
        const auto index = decompilation_index::SqliteDependencyIndex::open(directory.path() / "runtime.sqlite",
                                                                          "project:forced-abi");
        ASSERT_TRUE(index);
        queue::TaskRequest request{"decompilation", "decompile_function", "function:consumer",
                                      "function:consumer", R"({"schemaVersion":1})", "input:5", 5U, 10,
                                      std::nullopt};
        const auto queued = (*queue)->enqueue_page(std::span{&request, 1U});
        ASSERT_TRUE(queued && queued->size() == 1U);
        const auto claimed = (*queue)->claim_next("decompilation", "lease:old", std::chrono::minutes{1});
        ASSERT_TRUE(claimed && *claimed);
        auto [artifact, dependencies] = make_nested_generation(queued->front().task_id);
        artifact.run_id = static_cast<std::uint64_t>(claimed->value().active_run_id);
        const auto old_run = artifact.run_id;
        const auto publication = (*index)->publish_and_complete(std::move(artifact), std::move(dependencies),
                                                                claimed->value().lease_owner);
        ASSERT_TRUE(publication && *publication == decompilation_index::ArtifactPublicationStatus::published);

        request.requested_revision = revision;
        request.input_fingerprint = "successor";
        request.payload_json = !force ? R"({"schemaVersion":1})"
            : overlay ? R"({"schemaVersion":1,"forceNativeDecompilation":true,"sourceOverlayRevision":1})"
                      : R"({"schemaVersion":1,"forceNativeDecompilation":true})";
        const auto successor = (*queue)->enqueue_page(std::span{&request, 1U});
        ASSERT_TRUE(successor && successor->size() == 1U && successor->front().new_run);
        const auto ordinary = (*index)->get_artifact("function:consumer", "input:5");
        ASSERT_TRUE(ordinary);
        EXPECT_FALSE(ordinary->has_value());
        const auto abi = (*index)->get_artifact("function:consumer", "input:5", revision);
        ASSERT_TRUE(abi) << (abi ? "" : abi.error().message);
        EXPECT_EQ(abi->has_value(), expect_abi);
        if (*abi)
            EXPECT_EQ(abi->value().run_id, old_run);
        const auto wrong_input = (*index)->get_artifact("function:consumer", "different-fingerprint", 5U);
        ASSERT_TRUE(wrong_input);
        EXPECT_FALSE(wrong_input->has_value());
    }
}

/// Verifies function-task completion is atomic with the native artifact and dependency snapshot only.
TEST(RuntimeDependencyIndex, FunctionArtifactAndTaskCompleteWithoutSourcePublication) {
    ScopedDependencyIndexDirectory directory{"artifact-only-completion"};
    auto queue = queue::SqliteTaskQueue::open(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(queue) << (queue ? "" : queue.error().message);
    ASSERT_TRUE((*queue)->configure_queue("decompilation", 1U));
    const queue::TaskRequest request{
        "decompilation", "decompile_function", "function:consumer", "function:consumer",
        R"({"schemaVersion":1,"forceNativeDecompilation":false})", "input:5", 5U, 10,
        std::nullopt};
    const auto enqueued = (*queue)->enqueue_page(std::span{&request, 1U});
    ASSERT_TRUE(enqueued) << (enqueued ? "" : enqueued.error().message);
    const auto claimed = (*queue)->claim_next("decompilation", "lease:source-output", std::chrono::minutes{1});
    ASSERT_TRUE(claimed) << (claimed ? "" : claimed.error().message);
    ASSERT_TRUE(claimed->has_value());

    auto index = decompilation_index::SqliteDependencyIndex::open(directory.path() / "runtime.sqlite", "project:source-output");
    ASSERT_TRUE(index) << (index ? "" : index.error().message);
    ASSERT_TRUE((*index)->set_coverage(5U, 1U, 0U));
    auto [artifact, dependencies] = make_nested_generation(enqueued->front().task_id);
    artifact.run_id = static_cast<std::uint64_t>(claimed->value().active_run_id);
    dependencies.coverage = decompilation_index::DependencyCoverage::partial;
    const auto publication = (*index)->publish_and_complete(
        std::move(artifact), std::move(dependencies), claimed->value().lease_owner);
    ASSERT_TRUE(publication) << (publication ? "" : publication.error().message);
    ASSERT_EQ(*publication, decompilation_index::ArtifactPublicationStatus::published);
    const auto completed_task = (*queue)->read_task(enqueued->front().task_id);
    ASSERT_TRUE(completed_task) << (completed_task ? "" : completed_task.error().message);
    EXPECT_EQ(completed_task->status, "completed");
    EXPECT_TRUE(completed_task->result_key.starts_with("artifact:function:consumer:"));
    const auto coverage = (*index)->coverage();
    ASSERT_TRUE(coverage) << (coverage ? "" : coverage.error().message);
    EXPECT_EQ(coverage->incomplete_functions, 1U);
    EXPECT_EQ(coverage->artifact_ready_functions, 1U);
    const auto work_after_artifact = (*index)->decompilation_work_summary();
    ASSERT_TRUE(work_after_artifact) << (work_after_artifact ? "" : work_after_artifact.error().message);
    EXPECT_EQ(work_after_artifact->pending_functions, 0U);
    const auto pending_artifacts = (*index)->decompilation_function_page("", 10U, false);
    ASSERT_TRUE(pending_artifacts) << (pending_artifacts ? "" : pending_artifacts.error().message);
    EXPECT_TRUE(pending_artifacts->functions.empty());
}

/// Verifies the explicit all-functions page includes already-current artifacts and keeps its keyset bindings aligned.
TEST(RuntimeDependencyIndex, DecompilationFunctionPageIncludesAlreadyCurrentArtifacts) {
    ScopedDependencyIndexDirectory directory{"current-function-page"};
    auto index = decompilation_index::SqliteDependencyIndex::open(
        directory.path() / "runtime.sqlite", "project:current-function-page");
    ASSERT_TRUE(index) << (index ? "" : index.error().message);
    ASSERT_TRUE((*index)->set_coverage(5U, 2U, 0U));

    auto [first_artifact, first_dependencies] = make_nested_generation(1U, "field:first", "input:first", 5U);
    first_artifact.function_identity = "function:alpha";
    first_dependencies.function_identity = first_artifact.function_identity;
    auto [second_artifact, second_dependencies] = make_nested_generation(2U, "field:second", "input:second", 5U);
    second_artifact.function_identity = "function:beta";
    second_dependencies.function_identity = second_artifact.function_identity;
    ASSERT_TRUE((*index)->publish(std::move(first_artifact), std::move(first_dependencies)));
    ASSERT_TRUE((*index)->publish(std::move(second_artifact), std::move(second_dependencies)));

    const auto first_page = (*index)->decompilation_function_page("", 1U, true);
    ASSERT_TRUE(first_page) << (first_page ? "" : first_page.error().message);
    ASSERT_EQ(first_page->functions.size(), 1U);
    EXPECT_EQ(first_page->functions.front().function_identity, "function:alpha");
    ASSERT_TRUE(first_page->next_cursor.has_value());
    EXPECT_EQ(*first_page->next_cursor, "function:alpha");

    const auto second_page = (*index)->decompilation_function_page(*first_page->next_cursor, 1U, true);
    ASSERT_TRUE(second_page) << (second_page ? "" : second_page.error().message);
    ASSERT_EQ(second_page->functions.size(), 1U);
    EXPECT_EQ(second_page->functions.front().function_identity, "function:beta");
    ASSERT_TRUE(second_page->next_cursor.has_value());
    const auto exhausted_page = (*index)->decompilation_function_page(*second_page->next_cursor, 1U, true);
    ASSERT_TRUE(exhausted_page) << (exhausted_page ? "" : exhausted_page.error().message);
    EXPECT_TRUE(exhausted_page->functions.empty());
}

/// Verifies a no-code result atomically completes its task and does not re-enter resumable dependency backfill.
TEST(RuntimeDependencyIndex, NoCodeDispositionIsDurableAndDoesNotRequeueTheSameInputs) {
    ScopedDependencyIndexDirectory directory{"no-code-terminal"};
    auto queue = queue::SqliteTaskQueue::open(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(queue) << (queue ? "" : queue.error().message);
    ASSERT_TRUE((*queue)->configure_queue("decompilation", 1U));
    const queue::TaskRequest request{"decompilation", "decompile_function", "function:no-code",
                                     "function:no-code", R"({"schemaVersion":1})", "input:5", 5U, 10,
                                     std::nullopt};
    const auto enqueued = (*queue)->enqueue_page(std::span{&request, 1U});
    ASSERT_TRUE(enqueued) << (enqueued ? "" : enqueued.error().message);
    const auto claimed = (*queue)->claim_next("decompilation", "lease:no-code", std::chrono::minutes{1});
    ASSERT_TRUE(claimed) << (claimed ? "" : claimed.error().message);
    ASSERT_TRUE(claimed->has_value());

    auto index = decompilation_index::SqliteDependencyIndex::open(
        directory.path() / "runtime.sqlite", "project:no-code");
    ASSERT_TRUE(index) << (index ? "" : index.error().message);
    const auto completed = (*index)->complete_no_code_task(
        static_cast<std::uint64_t>(enqueued->front().task_id),
        static_cast<std::uint64_t>(claimed->value().active_run_id), "function:no-code", "input:5", "input:5",
        5U, claimed->value().lease_owner, "no_code:instruction_exceeds_function_body");
    ASSERT_TRUE(completed) << (completed ? "" : completed.error().message);
    EXPECT_EQ(*completed, decompilation_index::ArtifactPublicationStatus::published);
    const auto stored_task = (*queue)->read_task(enqueued->front().task_id);
    ASSERT_TRUE(stored_task) << (stored_task ? "" : stored_task.error().message);
    EXPECT_EQ(stored_task->status, "completed");
    EXPECT_EQ(stored_task->result_key, "no_code:instruction_exceeds_function_body");
    const auto no_code = (*index)->has_no_code_result("function:no-code", "input:5");
    ASSERT_TRUE(no_code) << (no_code ? "" : no_code.error().message);
    EXPECT_TRUE(*no_code);

    const auto lease = (*index)->claim_backfill("lease:backfill", 5U, 1U);
    ASSERT_TRUE(lease) << (lease ? "" : lease.error().message);
    ASSERT_TRUE(*lease);
    const std::array<std::pair<std::string, std::string>, 1> staged{{{"function:no-code", "input:5"}}};
    const auto unresolved = (*index)->stage_backfill_functions("lease:backfill", staged);
    ASSERT_TRUE(unresolved) << (unresolved ? "" : unresolved.error().message);
    EXPECT_TRUE(unresolved->empty());
    ASSERT_TRUE((*index)->advance_backfill("lease:backfill", std::nullopt, {}, true));
    ASSERT_TRUE((*index)->reconcile_coverage(5U));
    const auto coverage = (*index)->coverage();
    ASSERT_TRUE(coverage) << (coverage ? "" : coverage.error().message);
    EXPECT_TRUE(coverage->complete);
    EXPECT_EQ(coverage->total_functions, 1U);
    EXPECT_EQ(coverage->complete_functions, 1U);

    auto reopened = decompilation_index::SqliteDependencyIndex::open(
        directory.path() / "runtime.sqlite", "project:no-code");
    ASSERT_TRUE(reopened) << (reopened ? "" : reopened.error().message);
    const auto restored = (*reopened)->has_no_code_result("function:no-code", "input:5");
    ASSERT_TRUE(restored) << (restored ? "" : restored.error().message);
    EXPECT_TRUE(*restored);
}

/// Verifies identity-scoped refresh tasks can record no-code status using the worker's current input fingerprint.
TEST(RuntimeDependencyIndex, NoCodeDispositionAcceptsAnUnfingerprintedRefreshTask) {
    ScopedDependencyIndexDirectory directory{"no-code-unfingerprinted-refresh"};
    auto queue = queue::SqliteTaskQueue::open(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(queue) << (queue ? "" : queue.error().message);
    ASSERT_TRUE((*queue)->configure_queue("decompilation", 1U));
    const queue::TaskRequest request{"decompilation", "decompile_function", "function:no-code-refresh",
                                     "function:no-code-refresh", R"({"schemaVersion":1})", "", 7U, 0,
                                     std::nullopt};
    const auto enqueued = (*queue)->enqueue_page(std::span{&request, 1U});
    ASSERT_TRUE(enqueued) << (enqueued ? "" : enqueued.error().message);
    const auto claimed = (*queue)->claim_next("decompilation", "lease:no-code-refresh", std::chrono::minutes{1});
    ASSERT_TRUE(claimed) << (claimed ? "" : claimed.error().message);
    ASSERT_TRUE(claimed->has_value());
    auto index = decompilation_index::SqliteDependencyIndex::open(
        directory.path() / "runtime.sqlite", "project:no-code-refresh");
    ASSERT_TRUE(index) << (index ? "" : index.error().message);

    const auto completed = (*index)->complete_no_code_task(
        static_cast<std::uint64_t>(enqueued->front().task_id),
        static_cast<std::uint64_t>(claimed->value().active_run_id), "function:no-code-refresh", "", "current:7",
        7U, claimed->value().lease_owner, "no_code:instruction_exceeds_function_body");
    ASSERT_TRUE(completed) << (completed ? "" : completed.error().message);
    EXPECT_EQ(*completed, decompilation_index::ArtifactPublicationStatus::published);
    const auto stored_task = (*queue)->read_task(enqueued->front().task_id);
    ASSERT_TRUE(stored_task) << (stored_task ? "" : stored_task.error().message);
    EXPECT_EQ(stored_task->status, "completed");
    const auto disposition = (*index)->has_no_code_result("function:no-code-refresh", "current:7");
    ASSERT_TRUE(disposition) << (disposition ? "" : disposition.error().message);
    EXPECT_TRUE(*disposition);
}

/// Verifies a no-code task for stale inputs is completed as superseded without storing a result for new inputs.
TEST(RuntimeDependencyIndex, NoCodeDispositionSupersedesAStaleFingerprint) {
    ScopedDependencyIndexDirectory directory{"no-code-stale-refresh"};
    auto queue = queue::SqliteTaskQueue::open(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(queue) << (queue ? "" : queue.error().message);
    ASSERT_TRUE((*queue)->configure_queue("decompilation", 1U));
    const queue::TaskRequest request{"decompilation", "decompile_function", "function:no-code-stale",
                                     "function:no-code-stale", R"({"schemaVersion":1})", "old:4", 4U, 0,
                                     std::nullopt};
    const auto enqueued = (*queue)->enqueue_page(std::span{&request, 1U});
    ASSERT_TRUE(enqueued) << (enqueued ? "" : enqueued.error().message);
    const auto claimed = (*queue)->claim_next("decompilation", "lease:no-code-stale", std::chrono::minutes{1});
    ASSERT_TRUE(claimed) << (claimed ? "" : claimed.error().message);
    ASSERT_TRUE(claimed->has_value());
    auto index = decompilation_index::SqliteDependencyIndex::open(
        directory.path() / "runtime.sqlite", "project:no-code-stale");
    ASSERT_TRUE(index) << (index ? "" : index.error().message);

    const auto completed = (*index)->complete_no_code_task(
        static_cast<std::uint64_t>(enqueued->front().task_id),
        static_cast<std::uint64_t>(claimed->value().active_run_id), "function:no-code-stale", "old:4", "current:5",
        5U, claimed->value().lease_owner, "no_code:instruction_exceeds_function_body");
    ASSERT_TRUE(completed) << (completed ? "" : completed.error().message);
    EXPECT_EQ(*completed, decompilation_index::ArtifactPublicationStatus::superseded);
    const auto stored_task = (*queue)->read_task(enqueued->front().task_id);
    ASSERT_TRUE(stored_task) << (stored_task ? "" : stored_task.error().message);
    EXPECT_EQ(stored_task->status, "superseded");
    const auto disposition = (*index)->has_no_code_result("function:no-code-stale", "current:5");
    ASSERT_TRUE(disposition) << (disposition ? "" : disposition.error().message);
    EXPECT_FALSE(*disposition);
}

/// Verifies a newer generation queued during native work fences the older artifact publication.
TEST(RuntimeDependencyIndex, SourceOutputAuthorizationSupersedesOlderGeneration) {
    ScopedDependencyIndexDirectory directory{"source-output-successor"};
    auto queue = queue::SqliteTaskQueue::open(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(queue) << (queue ? "" : queue.error().message);
    ASSERT_TRUE((*queue)->configure_queue("decompilation", 1U));
    queue::TaskRequest original{
        "decompilation", "decompile_function", "function:consumer", "function:consumer",
        R"({"schemaVersion":1,"forceNativeDecompilation":false})", "input:5", 5U,
        10, std::nullopt};
    const auto first = (*queue)->enqueue_page(std::span{&original, 1U});
    ASSERT_TRUE(first) << (first ? "" : first.error().message);
    const auto old_claim = (*queue)->claim_next("decompilation", "lease:source-old", std::chrono::minutes{1});
    ASSERT_TRUE(old_claim) << (old_claim ? "" : old_claim.error().message);
    ASSERT_TRUE(old_claim->has_value());

    auto index = decompilation_index::SqliteDependencyIndex::open(
        directory.path() / "runtime.sqlite", "project:source-output-successor");
    ASSERT_TRUE(index) << (index ? "" : index.error().message);
    auto [artifact, dependencies] = make_nested_generation(first->front().task_id);
    artifact.run_id = static_cast<std::uint64_t>(old_claim->value().active_run_id);
    auto successor = original;
    successor.input_fingerprint = "input:6";
    successor.requested_revision = 6U;
    const auto second = (*queue)->enqueue_page(std::span{&successor, 1U});
    ASSERT_TRUE(second) << (second ? "" : second.error().message);
    ASSERT_EQ(second->size(), 1U);

    const auto publication = (*index)->publish_and_complete(
        std::move(artifact), std::move(dependencies), old_claim->value().lease_owner);
    ASSERT_TRUE(publication) << (publication ? "" : publication.error().message);
    EXPECT_EQ(*publication, decompilation_index::ArtifactPublicationStatus::superseded);
    const auto stale_task = (*queue)->read_task(first->front().task_id);
    ASSERT_TRUE(stale_task) << (stale_task ? "" : stale_task.error().message);
    EXPECT_EQ(stale_task->task_id, second->front().task_id)
        << "A newer input generation reuses the permanent task row";
    EXPECT_EQ(stale_task->status, "pending");
    const auto current_task = (*queue)->read_task(second->front().task_id);
    ASSERT_TRUE(current_task) << (current_task ? "" : current_task.error().message);
    EXPECT_EQ(current_task->status, "pending");
    EXPECT_EQ(first->front().task_id, second->front().task_id);
    EXPECT_TRUE(second->front().new_run);
    const auto run_history = (*queue)->runs(first->front().task_id);
    ASSERT_TRUE(run_history) << (run_history ? "" : run_history.error().message);
    ASSERT_EQ(run_history->size(), 2U);
    EXPECT_GT(run_history->front().run_id, run_history->back().run_id);
    EXPECT_EQ(run_history->front().status, "pending");
    EXPECT_EQ(run_history->back().run_id, old_claim->value().active_run_id);
    EXPECT_EQ(run_history->back().status, "superseded");
}

/// Verifies a running result cannot publish after a duplicate request created its pending successor.
TEST(RuntimeDependencyIndex, RunningSuccessorFencesAndSupersedesTheOlderPublication) {
    ScopedDependencyIndexDirectory directory{"successor-fence"};
    auto queue = queue::SqliteTaskQueue::open(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(queue) << (queue ? "" : queue.error().message);
    ASSERT_TRUE((*queue)->configure_queue("decompilation", 1U));
    queue::TaskRequest original{"decompilation", "decompile_function", "function:consumer",
                                     "function:consumer", R"({"schemaVersion":1})", "input:5", 5U, 10,
                                     std::nullopt};
    const auto first = (*queue)->enqueue_page(std::span{&original, 1U});
    ASSERT_TRUE(first) << (first ? "" : first.error().message);
    const auto old_claim = (*queue)->claim_next("decompilation", "lease:old", std::chrono::minutes{1});
    ASSERT_TRUE(old_claim) << (old_claim ? "" : old_claim.error().message);
    ASSERT_TRUE(old_claim->has_value());

    auto successor = original;
    successor.input_fingerprint = "input:6";
    successor.requested_revision = 6U;
    const auto second = (*queue)->enqueue_page(std::span{&successor, 1U});
    ASSERT_TRUE(second) << (second ? "" : second.error().message);
    ASSERT_EQ(second->size(), 1U);
    EXPECT_EQ(second->front().task_id, first->front().task_id)
        << "A changed execution input advances the run beneath one stable task";
    EXPECT_TRUE(second->front().coalesced);
    EXPECT_TRUE(second->front().new_run);

    auto index = decompilation_index::SqliteDependencyIndex::open(directory.path() / "runtime.sqlite", "project:successor");
    ASSERT_TRUE(index) << (index ? "" : index.error().message);
    auto [stale_artifact, stale_dependencies] = make_nested_generation(first->front().task_id, "field:old");
    stale_artifact.run_id = static_cast<std::uint64_t>(old_claim->value().active_run_id);
    const auto stale = (*index)->publish_and_complete(std::move(stale_artifact), std::move(stale_dependencies),
                                                     old_claim->value().lease_owner);
    ASSERT_TRUE(stale) << (stale ? "" : stale.error().message);
    EXPECT_EQ(*stale, decompilation_index::ArtifactPublicationStatus::superseded);
    const auto after_stale = (*queue)->counts("decompilation");
    ASSERT_TRUE(after_stale) << (after_stale ? "" : after_stale.error().message);
    EXPECT_EQ(after_stale->superseded, 0U)
        << "The stable task remains pending while its newer execution waits for the old lease to unwind";
    EXPECT_EQ(after_stale->pending, 1U);
    EXPECT_EQ(after_stale->running, 0U);
    const auto runs_after_stale = (*queue)->runs(first->front().task_id);
    ASSERT_TRUE(runs_after_stale) << (runs_after_stale ? "" : runs_after_stale.error().message);
    ASSERT_EQ(runs_after_stale->size(), 2U);
    EXPECT_EQ(runs_after_stale->front().status, "pending");
    EXPECT_EQ(runs_after_stale->back().status, "superseded");
    const auto old_artifact = (*index)->get_artifact("function:consumer", "input:5");
    ASSERT_TRUE(old_artifact) << (old_artifact ? "" : old_artifact.error().message);
    EXPECT_FALSE(old_artifact->has_value());

    const auto current_claim = (*queue)->claim_next("decompilation", "lease:new", std::chrono::minutes{1});
    ASSERT_TRUE(current_claim) << (current_claim ? "" : current_claim.error().message);
    ASSERT_TRUE(current_claim->has_value());
    auto [current_artifact, current_dependencies] =
        make_nested_generation(second->front().task_id, "field:new", "input:6", 6U);
    current_artifact.run_id = static_cast<std::uint64_t>(current_claim->value().active_run_id);
    const auto current = (*index)->publish_and_complete(std::move(current_artifact), std::move(current_dependencies),
                                                        current_claim->value().lease_owner);
    ASSERT_TRUE(current) << (current ? "" : current.error().message);
    EXPECT_EQ(*current, decompilation_index::ArtifactPublicationStatus::published);
    const auto completed_runs = (*queue)->runs(first->front().task_id);
    ASSERT_TRUE(completed_runs) << (completed_runs ? "" : completed_runs.error().message);
    ASSERT_EQ(completed_runs->size(), 2U);
    EXPECT_EQ(completed_runs->front().status, "completed");
}

/// Verifies backfill cursors survive reopen, leases exclude concurrent scans, and only unresolved identities remain uncovered.
TEST(RuntimeDependencyIndex, BackfillLeaseResumesPagesAndReconcilesCoverage) {
    ScopedDependencyIndexDirectory directory{"backfill-resume"};
    auto index = decompilation_index::SqliteDependencyIndex::open(directory.path() / "runtime.sqlite", "project:backfill");
    ASSERT_TRUE(index) << (index ? "" : index.error().message);

    const auto claimed = (*index)->claim_backfill("worker:first", 5U, 1U);
    ASSERT_TRUE(claimed) << (claimed ? "" : claimed.error().message);
    ASSERT_TRUE(*claimed);
    const std::array<std::pair<std::string, std::string>, 1> first_page{
        std::pair<std::string, std::string>{"function:consumer", "input:5"}};
    const auto first_staged = (*index)->stage_backfill_functions("worker:first", first_page);
    ASSERT_TRUE(first_staged) << (first_staged ? "" : first_staged.error().message);
    EXPECT_EQ(*first_staged, (std::vector<std::string>{"function:consumer"}));
    ASSERT_TRUE((*index)->advance_backfill("worker:first", 200U, "function:consumer", false, 1U));

    auto reopened = decompilation_index::SqliteDependencyIndex::open(directory.path() / "runtime.sqlite", "project:backfill");
    ASSERT_TRUE(reopened) << (reopened ? "" : reopened.error().message);
    const auto concurrent_claim = (*reopened)->claim_backfill("worker:second", 5U, 1U);
    ASSERT_TRUE(concurrent_claim) << (concurrent_claim ? "" : concurrent_claim.error().message);
    EXPECT_FALSE(*concurrent_claim) << "A live lease prevents two processes from advancing one cursor";
    ASSERT_TRUE((*reopened)->release_backfill("worker:first"));
    const auto resumed_claim = (*reopened)->claim_backfill("worker:second", 5U, 1U);
    ASSERT_TRUE(resumed_claim) << (resumed_claim ? "" : resumed_claim.error().message);
    ASSERT_TRUE(*resumed_claim);
    const auto resumed_progress = (*reopened)->backfill_progress();
    ASSERT_TRUE(resumed_progress) << (resumed_progress ? "" : resumed_progress.error().message);
    ASSERT_TRUE(resumed_progress->has_value());
    EXPECT_EQ(resumed_progress->value().cursor_last_modified_at, 200U);
    EXPECT_EQ(resumed_progress->value().cursor_function_identity, "function:consumer");
    EXPECT_EQ(resumed_progress->value().automatic_admission_count, 1U);

    const std::array<std::pair<std::string, std::string>, 1> second_page{
        std::pair<std::string, std::string>{"function:missing", "input:1"}};
    const auto second_staged = (*reopened)->stage_backfill_functions("worker:second", second_page);
    ASSERT_TRUE(second_staged) << (second_staged ? "" : second_staged.error().message);
    EXPECT_EQ(*second_staged, (std::vector<std::string>{"function:missing"}));
    auto [artifact, dependencies] = make_nested_generation(41U);
    ASSERT_TRUE((*reopened)->publish(std::move(artifact), std::move(dependencies)));
    const auto finished = (*reopened)->advance_backfill("worker:second", 100U, "function:missing", true, 2U);
    ASSERT_TRUE(finished) << (finished ? "" : finished.error().message);
    const auto finished_progress = (*reopened)->backfill_progress();
    ASSERT_TRUE(finished_progress) << (finished_progress ? "" : finished_progress.error().message);
    ASSERT_TRUE(finished_progress->has_value());
    EXPECT_EQ(finished_progress->value().automatic_admission_count, 3U);
    const auto reconciled = (*reopened)->reconcile_coverage(5U);
    ASSERT_TRUE(reconciled) << (reconciled ? "" : reconciled.error().message);

    const auto partial = (*reopened)->coverage();
    ASSERT_TRUE(partial) << (partial ? "" : partial.error().message);
    EXPECT_FALSE(partial->complete);
    EXPECT_EQ(partial->total_functions, 2U);
    EXPECT_EQ(partial->complete_functions, 1U);
    const auto uncovered = (*reopened)->uncovered_function_page({}, 10U);
    ASSERT_TRUE(uncovered) << (uncovered ? "" : uncovered.error().message);
    EXPECT_EQ(uncovered->function_identities, (std::vector<std::string>{"function:missing"}));

    ASSERT_TRUE((*reopened)->mark_function_removed("function:missing"));
    ASSERT_TRUE((*reopened)->reconcile_coverage(5U));
    const auto complete = (*reopened)->coverage();
    ASSERT_TRUE(complete) << (complete ? "" : complete.error().message);
    EXPECT_TRUE(complete->complete);
    EXPECT_EQ(complete->total_functions, 1U);

    const auto changed_revision_claim = (*reopened)->claim_backfill("worker:second", 6U, 1U);
    ASSERT_TRUE(changed_revision_claim) << (changed_revision_claim ? "" : changed_revision_claim.error().message);
    ASSERT_TRUE(*changed_revision_claim);
    const auto reset_progress = (*reopened)->backfill_progress();
    ASSERT_TRUE(reset_progress) << (reset_progress ? "" : reset_progress.error().message);
    ASSERT_TRUE(reset_progress->has_value());
    EXPECT_EQ(reset_progress->value().project_revision, 6U);
    EXPECT_EQ(reset_progress->value().automatic_admission_count, 3U)
        << "A projection revision restarts the scan but does not replenish the project's automatic generation cap";
    EXPECT_TRUE(reset_progress->value().registry_initialized);
    EXPECT_FALSE(reset_progress->value().cursor_last_modified_at.has_value());
    const auto unchanged_scan = (*reopened)->stage_backfill_functions("worker:second", first_page);
    ASSERT_TRUE(unchanged_scan) << (unchanged_scan ? "" : unchanged_scan.error().message);
    EXPECT_TRUE(unchanged_scan->empty()) << "Unchanged complete functions survive ordinary revision rescans";
    const std::array<std::pair<std::string, std::string>, 1> changed_function{
        std::pair<std::string, std::string>{"function:consumer", "input:6"}};
    const auto changed_scan = (*reopened)->stage_backfill_functions("worker:second", changed_function);
    ASSERT_TRUE(changed_scan) << (changed_scan ? "" : changed_scan.error().message);
    EXPECT_EQ(*changed_scan, (std::vector<std::string>{"function:consumer"}));
    const auto changed_coverage = (*reopened)->reconcile_coverage(6U);
    ASSERT_TRUE(changed_coverage);
    const auto unknown = (*reopened)->coverage();
    ASSERT_TRUE(unknown);
    EXPECT_FALSE(unknown->complete);
}

/// Keeps the completed registry total aligned when later artifact or invalidation work inserts/removes a function row.
TEST(RuntimeDependencyIndex, BackfillDenominatorTracksFunctionRowsAfterEnumeration) {
    ScopedDependencyIndexDirectory directory{"backfill-denominator"};
    auto index = decompilation_index::SqliteDependencyIndex::open(directory.path() / "runtime.sqlite",
                                                                 "project:backfill-denominator");
    ASSERT_TRUE(index) << (index ? "" : index.error().message);

    const auto claimed = (*index)->claim_backfill("worker:denominator", 5U, 1U);
    ASSERT_TRUE(claimed) << (claimed ? "" : claimed.error().message);
    ASSERT_TRUE(*claimed);
    const std::array<std::pair<std::string, std::string>, 1> initial_page{{{"function:consumer", "input:5"}}};
    const auto staged = (*index)->stage_backfill_functions("worker:denominator", initial_page);
    ASSERT_TRUE(staged) << (staged ? "" : staged.error().message);
    auto [initial_artifact, initial_dependencies] = make_nested_generation(1U);
    ASSERT_TRUE((*index)->publish(std::move(initial_artifact), std::move(initial_dependencies)));
    ASSERT_TRUE((*index)->advance_backfill("worker:denominator", 200U, "function:consumer", true, 1U));
    ASSERT_TRUE((*index)->reconcile_coverage(5U));

    const std::array<std::string, 1> late_function{{"function:late"}};
    ASSERT_TRUE((*index)->mark_functions_pending(late_function));
    const auto after_insert = (*index)->backfill_progress();
    ASSERT_TRUE(after_insert) << (after_insert ? "" : after_insert.error().message);
    ASSERT_TRUE(after_insert->has_value());
    EXPECT_EQ(after_insert->value().total_functions, 2U);
    const auto expanded_coverage = (*index)->coverage();
    ASSERT_TRUE(expanded_coverage) << (expanded_coverage ? "" : expanded_coverage.error().message);
    EXPECT_EQ(expanded_coverage->total_functions, 2U);
    EXPECT_EQ(expanded_coverage->complete_functions, 1U);
    EXPECT_EQ(expanded_coverage->artifact_ready_functions, 1U);

    auto [late_artifact, late_dependencies] = make_nested_generation(2U, "field:late", "input:late", 5U);
    late_artifact.function_identity = "function:late";
    late_dependencies.function_identity = "function:late";
    ASSERT_TRUE((*index)->publish(std::move(late_artifact), std::move(late_dependencies)));
    const auto published_coverage = (*index)->coverage();
    ASSERT_TRUE(published_coverage) << (published_coverage ? "" : published_coverage.error().message);
    EXPECT_EQ(published_coverage->total_functions, 2U);
    EXPECT_EQ(published_coverage->complete_functions, 2U);
    EXPECT_EQ(published_coverage->artifact_ready_functions, 2U);

    ASSERT_TRUE((*index)->mark_function_removed("function:late"));
    const auto after_remove = (*index)->backfill_progress();
    ASSERT_TRUE(after_remove) << (after_remove ? "" : after_remove.error().message);
    ASSERT_TRUE(after_remove->has_value());
    EXPECT_EQ(after_remove->value().total_functions, 1U);
    const auto contracted_coverage = (*index)->coverage();
    ASSERT_TRUE(contracted_coverage) << (contracted_coverage ? "" : contracted_coverage.error().message);
    EXPECT_EQ(contracted_coverage->total_functions, 1U);
    EXPECT_EQ(contracted_coverage->complete_functions, 1U);
    EXPECT_EQ(contracted_coverage->artifact_ready_functions, 1U);

    ASSERT_TRUE((*index)->mark_function_removed("function:consumer"));
    const auto empty_progress = (*index)->backfill_progress();
    ASSERT_TRUE(empty_progress) << (empty_progress ? "" : empty_progress.error().message);
    ASSERT_TRUE(empty_progress->has_value());
    EXPECT_EQ(empty_progress->value().total_functions, 0U);
    const auto empty_coverage = (*index)->coverage();
    ASSERT_TRUE(empty_coverage) << (empty_coverage ? "" : empty_coverage.error().message);
    EXPECT_EQ(empty_coverage->total_functions, 0U);
    EXPECT_EQ(empty_coverage->complete_functions, 0U);
    EXPECT_EQ(empty_coverage->artifact_ready_functions, 0U);
}

TEST(RuntimeDependencyIndex, NonFunctionRevisionKeepsCompleteBackfillCurrent) {
    ScopedDependencyIndexDirectory directory{"backfill-non-function-revision"};
    auto index = decompilation_index::SqliteDependencyIndex::open(directory.path() / "runtime.sqlite",
                                                                 "project:backfill-non-function");
    ASSERT_TRUE(index) << (index ? "" : index.error().message);

    const auto claimed = (*index)->claim_backfill("worker:initial", 5U, 1U);
    ASSERT_TRUE(claimed) << (claimed ? "" : claimed.error().message);
    ASSERT_TRUE(*claimed);
    const std::array<std::pair<std::string, std::string>, 1> page{
        std::pair<std::string, std::string>{"function:consumer", "input:5"}};
    const auto staged = (*index)->stage_backfill_functions("worker:initial", page);
    ASSERT_TRUE(staged) << (staged ? "" : staged.error().message);
    ASSERT_EQ(staged->size(), 1U);
    ASSERT_TRUE((*index)->advance_backfill("worker:initial", 200U, "function:consumer", true, 1U));
    ASSERT_TRUE((*index)->reconcile_coverage(5U));

    const auto before = (*index)->backfill_progress();
    ASSERT_TRUE(before) << (before ? "" : before.error().message);
    ASSERT_TRUE(before->has_value());
    ASSERT_TRUE(before->value().enumeration_complete);
    const auto advanced = (*index)->advance_non_function_revision(5U, 6U);
    ASSERT_TRUE(advanced) << (advanced ? "" : advanced.error().message);
    EXPECT_TRUE(*advanced);

    const auto after = (*index)->backfill_progress();
    ASSERT_TRUE(after) << (after ? "" : after.error().message);
    ASSERT_TRUE(after->has_value());
    EXPECT_EQ(after->value().project_revision, 6U);
    EXPECT_TRUE(after->value().enumeration_complete);
    EXPECT_EQ(after->value().cursor_last_modified_at, before->value().cursor_last_modified_at);
    EXPECT_EQ(after->value().cursor_function_identity, before->value().cursor_function_identity);
    const auto coverage = (*index)->coverage();
    ASSERT_TRUE(coverage) << (coverage ? "" : coverage.error().message);
    EXPECT_EQ(coverage->indexed_revision, 6U);

    const auto no_rescan = (*index)->claim_backfill("worker:after-metadata", 6U, 1U);
    ASSERT_TRUE(no_rescan) << (no_rescan ? "" : no_rescan.error().message);
    EXPECT_FALSE(*no_rescan) << "A non-function revision must not restart the complete function scan";
}

/// Verifies old development sidecars are rejected instead of silently upgraded.
TEST(RuntimeDependencyIndex, RejectsOlderSchemaWithoutDevelopmentProjectCompatibility) {
    ScopedDependencyIndexDirectory directory{"backfill-schema-upgrade"};
    const auto database_path = directory.path() / "runtime.sqlite";
    {
        auto index = decompilation_index::SqliteDependencyIndex::open(database_path, "project:schema-upgrade");
        ASSERT_TRUE(index) << (index ? "" : index.error().message);
        const auto claimed = (*index)->claim_backfill("worker:first", 7U, 1U);
        ASSERT_TRUE(claimed) << (claimed ? "" : claimed.error().message);
        ASSERT_TRUE(*claimed);
        ASSERT_TRUE((*index)->release_backfill("worker:first"));
    }

    {
        auto connection = recode::runtime::storage::SqliteConnection::open(database_path);
        ASSERT_TRUE(connection) << (connection ? "" : connection.error().message);
        ASSERT_TRUE((*connection)->execute(
            "UPDATE runtime_schema_versions SET version='5' WHERE component='dependency_index';"));
    }

    const auto reopened = decompilation_index::SqliteDependencyIndex::open(database_path, "project:schema-upgrade");
    ASSERT_FALSE(reopened);
    EXPECT_NE(reopened.error().message.find("must be recreated"), std::string::npos);
}

/// Verifies extractor v1-to-v2 migration resumes from bounded cached-artifact pages without invalidating completed work.
TEST(RuntimeDependencyIndex, CachedGlobalDependencyMigrationResumesWithoutRequeueingFunctions) {
    ScopedDependencyIndexDirectory directory{"cached-global-migration"};
    auto index = decompilation_index::SqliteDependencyIndex::open(
        directory.path() / "runtime.sqlite", "project:cached-global-migration");
    ASSERT_TRUE(index) << (index ? "" : index.error().message);

    const auto claimed = (*index)->claim_backfill("worker:migration", 5U, 1U);
    ASSERT_TRUE(claimed) << (claimed ? "" : claimed.error().message);
    ASSERT_TRUE(*claimed);
    const std::array<std::pair<std::string, std::string>, 2> functions{{
        {"function:a", "input:a"}, {"function:b", "input:b"}}};
    const auto staged = (*index)->stage_backfill_functions("worker:migration", functions);
    ASSERT_TRUE(staged) << (staged ? "" : staged.error().message);
    ASSERT_EQ(staged->size(), 2U);

    const auto artifact_json =
        R"json({"rpcBuildInput":{"varnodes":[{"createIndex":10,"space":"ram","offset":"4660","name":"first"},{"createIndex":11,"space":"ram","offset":"4660","name":"first"},{"createIndex":12,"space":"register","offset":"4660","name":"reg"},{"createIndex":13,"space":"ram","offset":"4661","name":""}]}})json";
    for (std::size_t i = 0; i < functions.size(); ++i) {
        auto [artifact, dependencies] = make_nested_generation(100U + i, "field:inner.field2", functions[i].second, 5U);
        artifact.function_identity = functions[i].first;
        artifact.artifact_json = artifact_json;
        artifact.global_dependency_inputs_json =
            R"json([{"createIndex":10,"space":"ram","offset":"4660","name":"first"},{"createIndex":11,"space":"ram","offset":"4660","name":"first"}])json";
        dependencies.function_identity = functions[i].first;
        const auto published = (*index)->publish(std::move(artifact), std::move(dependencies));
        ASSERT_TRUE(published) << (published ? "" : published.error().message);
    }
    auto legacy_artifact_connection =
        recode::runtime::storage::SqliteConnection::open(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(legacy_artifact_connection)
        << (legacy_artifact_connection ? "" : legacy_artifact_connection.error().message);
    ASSERT_TRUE((*legacy_artifact_connection)->execute_cached(
        "UPDATE function_artifacts SET global_dependency_inputs_json='' WHERE function_identity=?;",
        std::array<std::string, 1>{"function:b"}));
    ASSERT_TRUE((*index)->advance_backfill("worker:migration", 200U, "function:b", true));
    const auto old_global = (*index)->query_dependents(
        {decompilation_index::DependencyEntityKind::global_symbol, "global.ram.0x1234", ""}, {}, 10U);
    ASSERT_TRUE(old_global) << (old_global ? "" : old_global.error().message);
    EXPECT_TRUE(old_global->function_identities.empty());

    const auto first_page = (*index)->migrate_cached_global_dependencies_page(1U);
    ASSERT_TRUE(first_page) << (first_page ? "" : first_page.error().message);
    EXPECT_EQ(first_page->artifact_count, 1U);
    EXPECT_EQ(first_page->dependency_count, 1U);
    EXPECT_FALSE(first_page->complete);
    const auto second_page = (*index)->migrate_cached_global_dependencies_page(1U);
    ASSERT_TRUE(second_page) << (second_page ? "" : second_page.error().message);
    EXPECT_EQ(second_page->artifact_count, 1U);
    EXPECT_EQ(second_page->dependency_count, 1U);
    EXPECT_TRUE(second_page->complete);

    const auto migrated_global = (*index)->query_dependents(
        {decompilation_index::DependencyEntityKind::global_symbol, "global.ram.0x1234", ""}, {}, 10U);
    ASSERT_TRUE(migrated_global) << (migrated_global ? "" : migrated_global.error().message);
    EXPECT_EQ(migrated_global->function_identities, (std::vector<std::string>{"function:a", "function:b"}));
    const auto sites = (*index)->access_sites("function:a");
    ASSERT_TRUE(sites) << (sites ? "" : sites.error().message);
    EXPECT_TRUE(std::ranges::any_of(*sites, [](const auto& site) {
        return site.site_identity == "function:a:high-symbol-global:10" &&
               site.root_identity == "global.ram.0x1234" && site.source_ordinal == 10U;
    }));

    const auto progress = (*index)->backfill_progress();
    ASSERT_TRUE(progress) << (progress ? "" : progress.error().message);
    ASSERT_TRUE(progress->has_value());
    EXPECT_EQ(progress->value().extractor_version, 2U);
    EXPECT_TRUE(progress->value().enumeration_complete);
    const auto no_rebuild = (*index)->claim_backfill("worker:migration", 5U, 2U);
    ASSERT_TRUE(no_rebuild) << (no_rebuild ? "" : no_rebuild.error().message);
    EXPECT_FALSE(*no_rebuild) << "The cached migration must preserve completed function coverage";
}

/// Verifies exact deep-field lookup, unresolved address-backed global lookup, and the full nested path round-trip.
TEST(RuntimeDependencyIndex, NestedFieldsAndArrayIndexesRoundTripThroughTheSidecar) {
    ScopedDependencyIndexDirectory directory{"nested"};
    auto queue = queue::SqliteTaskQueue::open(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(queue) << (queue ? "" : queue.error().message);
    auto index = decompilation_index::SqliteDependencyIndex::open(directory.path() / "runtime.sqlite", "project:nested");
    ASSERT_TRUE(index) << (index ? "" : index.error().message);
    auto [artifact, dependencies] = make_nested_generation(12U);
    ASSERT_TRUE((*index)->publish(std::move(artifact), std::move(dependencies)))
        << "A valid nested dependency snapshot must commit together with its artifact";
    ASSERT_TRUE((*index)->set_coverage(5U, 1U, 1U));

    const auto outer = (*index)->query_dependents(
        {decompilation_index::DependencyEntityKind::structure_field, "field:outer.field1", "read"}, {}, 20U);
    ASSERT_TRUE(outer) << (outer ? "" : outer.error().message);
    ASSERT_EQ(outer->function_identities, (std::vector<std::string>{"function:consumer"}));
    EXPECT_EQ(outer->coverage, decompilation_index::DependencyCoverage::complete);

    const auto leaf = (*index)->query_dependents(
        {decompilation_index::DependencyEntityKind::structure_field, "field:inner.field2", "read"}, {}, 20U);
    ASSERT_TRUE(leaf) << (leaf ? "" : leaf.error().message);
    EXPECT_EQ(leaf->function_identities, (std::vector<std::string>{"function:consumer"}));
    const auto address_backed_global = (*index)->query_dependents(
        {decompilation_index::DependencyEntityKind::global_symbol, "global.ram.0x140017AB4", "read"}, {}, 20U);
    ASSERT_TRUE(address_backed_global) << (address_backed_global ? "" : address_backed_global.error().message);
    EXPECT_EQ(address_backed_global->function_identities, (std::vector<std::string>{"function:consumer"}));
    const auto unrelated = (*index)->query_dependents(
        {decompilation_index::DependencyEntityKind::structure_field, "field:unrelated", "read"}, {}, 20U);
    ASSERT_TRUE(unrelated) << (unrelated ? "" : unrelated.error().message);
    EXPECT_TRUE(unrelated->function_identities.empty());

    const auto callees = (*index)->query_direct_function_callees("function:consumer");
    ASSERT_TRUE(callees) << (callees ? "" : callees.error().message);
    EXPECT_EQ(*callees, (std::vector<std::string>{"function:callee"}));
    const auto source_callees = (*index)->query_direct_source_callee_snapshot("function:consumer");
    ASSERT_TRUE(source_callees) << (source_callees ? "" : source_callees.error().message);
    ASSERT_TRUE(source_callees->has_value());
    EXPECT_TRUE(source_callees->value().complete);
    EXPECT_EQ(source_callees->value().function_identities, (std::vector<std::string>{"function:callee"}));
    EXPECT_TRUE(source_callees->value().cache_hit);
    const std::array stale_source_callee_identity{std::string{"function:consumer"}};
    ASSERT_TRUE((*index)->mark_functions_pending(stale_source_callee_identity));
    const auto invalidated_source_callees = (*index)->query_direct_source_callee_snapshot("function:consumer");
    ASSERT_TRUE(invalidated_source_callees) << (invalidated_source_callees ? "" : invalidated_source_callees.error().message);
    ASSERT_TRUE(invalidated_source_callees->has_value());
    EXPECT_FALSE(invalidated_source_callees->value().cache_hit);

    const auto persisted = (*index)->access_sites("function:consumer");
    ASSERT_TRUE(persisted) << (persisted ? "" : persisted.error().message);
    ASSERT_EQ(persisted->size(), 1U);
    EXPECT_EQ(persisted->front(), nested_field_access_site());
    const auto hit = (*index)->get_artifact("function:consumer", "input:5");
    ASSERT_TRUE(hit) << (hit ? "" : hit.error().message);
    ASSERT_TRUE(hit->has_value());
    EXPECT_EQ(hit->value().task_id, 12U);
    EXPECT_EQ(hit->value().inferred_prototype_json, R"({"returnType":"int","inferred":true})");
}

/// Verifies an older running generation cannot replace artifacts or dependency rows published by its successor.
TEST(RuntimeDependencyIndex, OlderTaskGenerationCannotReplaceNewerArtifactAndEdges) {
    ScopedDependencyIndexDirectory directory{"fencing"};
    auto index = decompilation_index::SqliteDependencyIndex::open(directory.path() / "runtime.sqlite", "project:fencing");
    ASSERT_TRUE(index) << (index ? "" : index.error().message);
    auto [newer_artifact, newer_dependencies] = make_nested_generation(22U, "field:new");
    newer_artifact.run_id = 22U;
    ASSERT_TRUE((*index)->publish(std::move(newer_artifact), std::move(newer_dependencies)));
    auto [older_artifact, older_dependencies] = make_nested_generation(19U, "field:old");
    older_artifact.run_id = 19U;
    const auto stale_publish = (*index)->publish(std::move(older_artifact), std::move(older_dependencies));
    ASSERT_FALSE(stale_publish);
    EXPECT_EQ(stale_publish.error().code, recode::core::DiagnosticCode::conflict);

    const auto current = (*index)->query_dependents(
        {decompilation_index::DependencyEntityKind::structure_field, "field:new", "read"}, {}, 10U);
    ASSERT_TRUE(current) << (current ? "" : current.error().message);
    EXPECT_EQ(current->function_identities, (std::vector<std::string>{"function:consumer"}));
    const auto stale = (*index)->query_dependents(
        {decompilation_index::DependencyEntityKind::structure_field, "field:old", "read"}, {}, 10U);
    ASSERT_TRUE(stale) << (stale ? "" : stale.error().message);
    EXPECT_TRUE(stale->function_identities.empty());
}

/// Verifies a malformed replacement is rejected before deleting the prior complete artifact and dependency generation.
TEST(RuntimeDependencyIndex, InvalidReplacementLeavesPriorGenerationAvailable) {
    ScopedDependencyIndexDirectory directory{"rollback"};
    auto index = decompilation_index::SqliteDependencyIndex::open(directory.path() / "runtime.sqlite", "project:rollback");
    ASSERT_TRUE(index) << (index ? "" : index.error().message);
    auto [original_artifact, original_dependencies] = make_nested_generation(31U, "field:stable");
    ASSERT_TRUE((*index)->publish(std::move(original_artifact), std::move(original_dependencies)));

    auto [invalid_artifact, invalid_dependencies] = make_nested_generation(32U, "field:replacement");
    // Find the field edge explicitly because earlier dependency rows include entries without an access site.
    const auto invalid_dependency = std::ranges::find_if(
        invalid_dependencies.dependencies, [](const auto& dependency) {
            return dependency.key.entity_kind == decompilation_index::DependencyEntityKind::structure_field;
        });
    ASSERT_NE(invalid_dependency, invalid_dependencies.dependencies.end());
    ASSERT_TRUE(invalid_dependency->access_site.has_value());
    ASSERT_GT(invalid_dependency->access_site->path.size(), 1U);
    auto& invalid_segment = invalid_dependency->access_site->path[1];
    invalid_segment.field_identity.clear();
    const auto rejected = (*index)->publish(std::move(invalid_artifact), std::move(invalid_dependencies));
    ASSERT_FALSE(rejected);
    EXPECT_EQ(rejected.error().code, recode::core::DiagnosticCode::invalid_argument);
    const auto previous = (*index)->query_dependents(
        {decompilation_index::DependencyEntityKind::structure_field, "field:stable", "read"}, {}, 10U);
    ASSERT_TRUE(previous) << (previous ? "" : previous.error().message);
    EXPECT_EQ(previous->function_identities, (std::vector<std::string>{"function:consumer"}));
}

/// Verifies namespace dependencies use the indexed reverse lookups for functions and materialized source files.
TEST(RuntimeDependencyIndex, NamespacePathFindsDependentFunctionsAndPhysicalSourceFiles) {
    ScopedDependencyIndexDirectory directory{"namespace-dependencies"};
    auto opened = decompilation_index::SqliteDependencyIndex::open(directory.path() / "runtime.sqlite",
                                                                    "project:namespace-dependencies");
    ASSERT_TRUE(opened) << (opened ? "" : opened.error().message);

    decompilation_index::FunctionArtifactEnvelope artifact{
        "function:engine::uses_type", "input:1", 1U,
        R"({"schemaVersion":1,"source":"void engine_use(void) {}"})", R"({"nodes":[]})",
        R"({"ops":[],"values":[]})", R"({"returnType":"void","inferred":true})", 1U};
    decompilation_index::FunctionDependencySnapshot function_dependencies{
        "function:engine::uses_type", "input:1", 1U, decompilation_index::DependencyCoverage::complete,
        {{{decompilation_index::DependencyEntityKind::namespace_id, "engine", {}}, "function_namespace", std::nullopt},
         {{decompilation_index::DependencyEntityKind::namespace_id, "engine::types", {}},
          "function_parameter_type_namespace", std::nullopt}}};
    ASSERT_TRUE((*opened)->publish(std::move(artifact), std::move(function_dependencies)));

    const auto function_page = (*opened)->query_dependents(
        {decompilation_index::DependencyEntityKind::namespace_id, "engine", {}}, {}, 10U);
    ASSERT_TRUE(function_page) << (function_page ? "" : function_page.error().message);
    EXPECT_EQ(function_page->function_identities, (std::vector<std::string>{"function:engine::uses_type"}));

    core::SourceMaterializedFile source_file;
    source_file.file_id = "layout:engine-types";
    source_file.source_identity = {"layout:engine-types"};
    source_file.relative_path = "engine/types.h";
    source_file.file_kind = core::GeneratedSourceFileKind::header;
    source_file.generation = 1U;
    source_file.project_revision = 1U;
    source_file.content_digest = "sha256:namespace";
    source_file.dependency_coverage = core::SourceDependencyCoverage::complete;
    source_file.dependencies = {
        {core::SourceDependencyEntityKind::namespace_id, "engine", {}},
        {core::SourceDependencyEntityKind::namespace_id, "engine::types", {}},
    };
    ASSERT_TRUE((*opened)->publish_source_file_snapshot(source_file));
    const auto source_page = (*opened)->query_dependent_source_files(
        decompilation_index::SourceFileDependencyKind::entity,
        {decompilation_index::DependencyEntityKind::namespace_id, "engine", {}}, {}, {}, 10U);
    ASSERT_TRUE(source_page) << (source_page ? "" : source_page.error().message);
    EXPECT_EQ(source_page->source_files,
              (std::vector<core::SourceFileIdentity>{source_file.source_identity}));
}









/// Measures indexed lookup and bounded task fan-out with 200,000 synthetic functions and a 1% impact set.
TEST(RuntimeDependencyIndex, SourceMapLineOwnersUseOneBoundedIndexedRead) {
    ScopedDependencyIndexDirectory directory{"source-map-line-owners"};
    auto opened = decompilation_index::SqliteDependencyIndex::open(directory.path() / "runtime.sqlite",
                                                                    "project:source-map-line-owners");
    ASSERT_TRUE(opened) << (opened ? "" : opened.error().message);

    core::SourceMaterializedFile file;
    file.file_id = "generated-source:functions/owners.cpp";
    file.source_identity = {file.file_id};
    file.relative_path = "functions/owners.cpp";
    file.file_kind = core::GeneratedSourceFileKind::implementation;
    file.generation = 2U;
    file.project_revision = 8U;
    file.content_digest = "sha256:source-map-line-owners";
    const auto append = [&](std::string id, core::SourceMaterializationRangeRole role, std::uint32_t first,
                            std::uint32_t end) {
        core::SourceMapEntry entry;
        entry.file_id = file.file_id;
        entry.relative_path = file.relative_path;
        entry.entity_id = std::move(id);
        entry.entity_kind = core::SourceMaterializationEntityKind::function;
        entry.role = role;
        entry.start_line = first;
        entry.end_line = end;
        entry.file_generation = file.generation;
        file.source_map.push_back(std::move(entry));
    };
    append("function:alpha", core::SourceMaterializationRangeRole::declaration, 2U, 3U);
    append("function:alpha", core::SourceMaterializationRangeRole::definition, 10U, 20U);
    append("function:beta", core::SourceMaterializationRangeRole::definition, 20U, 30U);
    ASSERT_TRUE((*opened)->publish_source_file_snapshot(file));

    auto query_connection = storage::SqliteConnection::open_readonly(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(query_connection) << (query_connection ? "" : query_connection.error().message);
    const auto query_plan = (*query_connection)->query_text_rows(
        "EXPLAIN QUERY PLAN WITH requested_lines(line) AS (VALUES (?),(?)),matching_entries(entry_ordinal,payload) AS ("
        "SELECT DISTINCT o.entry_ordinal,substr(CAST(m.payload AS BLOB),o.payload_offset+1,o.payload_length) "
        "FROM requested_lines AS r CROSS JOIN source_file_map_entry_offsets AS o "
        "INDEXED BY source_file_map_line_owner_by_start CROSS JOIN source_file_maps AS m "
        "WHERE m.project_id=o.project_id AND m.source_id=o.source_id AND m.generation=o.generation "
        "AND o.project_id=? AND o.source_id=? AND o.generation=? AND o.entity_kind=0 AND o.range_role=1 "
        "AND o.start_line=(SELECT p.start_line FROM source_file_map_entry_offsets AS p "
        "INDEXED BY source_file_map_line_owner_by_start WHERE p.project_id=o.project_id "
        "AND p.source_id=o.source_id AND p.generation=o.generation AND p.entity_kind=0 AND p.range_role=1 "
        "AND p.start_line<=r.line ORDER BY p.start_line DESC,p.entry_ordinal DESC LIMIT 1) AND o.end_line>r.line) "
        "SELECT payload FROM matching_entries ORDER BY entry_ordinal LIMIT ?;",
        std::array<std::string, 6>{"11", "21", "project:source-map-line-owners", file.source_identity.id, "2", "17"});
    ASSERT_TRUE(query_plan) << (query_plan ? "" : query_plan.error().message);
    std::string plan_text;
    for (const auto& row : *query_plan)
        if (row.size() == 4U)
            plan_text += row[3] + "\n";
    EXPECT_NE(plan_text.find("SEARCH o USING INDEX source_file_map_line_owner_by_start"), std::string::npos)
        << plan_text;
    EXPECT_NE(plan_text.find("SEARCH p USING COVERING INDEX source_file_map_line_owner_by_start"),
              std::string::npos)
        << plan_text;
    EXPECT_EQ(plan_text.find("SCAN o "), std::string::npos) << plan_text;

    const std::array selected_lines{11U, 21U, 25U};
    const auto selected = (*opened)->source_file_source_map_entries_for_lines(file.source_identity,
                                                                               selected_lines, 16U);
    ASSERT_TRUE(selected) << (selected ? "" : selected.error().message);
    ASSERT_TRUE(selected->has_value());
    ASSERT_EQ(selected->value().entries.size(), 2U);
    EXPECT_EQ(selected->value().entries[0].entity_id, "function:alpha");
    EXPECT_EQ(selected->value().entries[0].role, core::SourceMaterializationRangeRole::definition);
    EXPECT_EQ(selected->value().entries[1].entity_id, "function:beta");
    EXPECT_EQ(selected->value().file_generation, 2U);

    const std::array end_boundary{30U};
    const auto after_end = (*opened)->source_file_source_map_entries_for_lines(file.source_identity, end_boundary, 16U);
    ASSERT_TRUE(after_end) << (after_end ? "" : after_end.error().message);
    ASSERT_TRUE(after_end->has_value());
    EXPECT_TRUE(after_end->value().entries.empty());

    const std::array unsorted_lines{21U, 11U};
    const auto rejected = (*opened)->source_file_source_map_entries_for_lines(file.source_identity, unsorted_lines, 16U);
    EXPECT_FALSE(rejected);
    EXPECT_EQ(rejected.error().code, core::DiagnosticCode::invalid_argument);
}

TEST(RuntimeDependencyIndex, SourceFunctionLinkagesArePublishedAndQueriedByBoundedIdentityBatch) {
    ScopedDependencyIndexDirectory directory{"source-function-linkages"};
    auto opened = decompilation_index::SqliteDependencyIndex::open(directory.path() / "runtime.sqlite",
                                                                    "project:source-function-linkages");
    ASSERT_TRUE(opened) << (opened ? "" : opened.error().message);

    core::SourceMaterializedFile source_file;
    source_file.file_id = "layout:engine-api";
    source_file.source_identity = {"layout:engine-api"};
    source_file.relative_path = "engine/api.cpp";
    source_file.file_kind = core::GeneratedSourceFileKind::implementation;
    source_file.generation = 1U;
    source_file.project_revision = 3U;
    source_file.content_digest = "sha256:generation-1";
    source_file.function_linkages = {
        {"function:engine::first", "engine::first", "?first@engine@@YAHH@Z", false, {}},
        {"function:engine::c_api", "engine::c_api", "c_api", true, {}},
    };
    source_file.global_linkages = {
        {"global:engine::state", "engine::state", "?state@engine@@3HA", {}},
    };
    core::SourceMapEntry source_map_entry;
    source_map_entry.file_id = source_file.file_id;
    source_map_entry.relative_path = source_file.relative_path;
    source_map_entry.entity_id = "type:engine::State";
    source_map_entry.entity_kind = core::SourceMaterializationEntityKind::data_type;
    source_map_entry.role = core::SourceMaterializationRangeRole::declaration;
    source_map_entry.owner_id = "type:engine::State";
    source_map_entry.referenced_type_id = "type:uint4";
    source_map_entry.edit_target = "name";
    source_map_entry.comment_value = std::string(5'000U, 'm');
    source_map_entry.name = "State";
    source_map_entry.namespace_path = "engine";
    source_map_entry.namespace_id = core::NamespaceId{"namespace:engine"};
    source_map_entry.numeric_value = -9;
    source_map_entry.start_line = 4U;
    source_map_entry.start_column = 2U;
    source_map_entry.end_line = 4U;
    source_map_entry.end_column = 7U;
    source_map_entry.address_space = "ram";
    source_map_entry.address_offset = 0x140001000U;
    source_file.source_map.push_back(std::move(source_map_entry));
    // Publication preparation may advance the committed generation beyond the render request. Every indexed
    // metadata family, including link identities, must still join against the exact committed file state.
    ASSERT_TRUE((*opened)->publish_source_file_snapshot(source_file, 7U));

    const auto persisted_map = (*opened)->source_file_source_map(source_file.source_identity);
    ASSERT_TRUE(persisted_map) << (persisted_map ? "" : persisted_map.error().message);
    ASSERT_TRUE(persisted_map->has_value());
    ASSERT_EQ(persisted_map->value().entries.size(), 1U);
    EXPECT_EQ(persisted_map->value().relative_path, source_file.relative_path);
    EXPECT_EQ(persisted_map->value().file_generation, 7U);
    EXPECT_EQ(persisted_map->value().project_revision, 3U);
    EXPECT_EQ(persisted_map->value().content_digest, "sha256:generation-1");
    EXPECT_EQ(persisted_map->value().entries.front().file_id, source_file.file_id);
    EXPECT_EQ(persisted_map->value().entries.front().relative_path, source_file.relative_path);
    EXPECT_EQ(persisted_map->value().entries.front().entity_id, "type:engine::State");
    EXPECT_EQ(persisted_map->value().entries.front().comment_value, std::string(5'000U, 'm'));
    EXPECT_EQ(persisted_map->value().entries.front().namespace_id.value(), "namespace:engine");
    EXPECT_EQ(persisted_map->value().entries.front().numeric_value, -9);
    EXPECT_EQ(persisted_map->value().entries.front().address_offset, 0x140001000U);
    const auto cursor_candidates = (*opened)->source_file_source_map_candidates(source_file.source_identity, 4U, 3U);
    ASSERT_TRUE(cursor_candidates) << (cursor_candidates ? "" : cursor_candidates.error().message);
    ASSERT_TRUE(cursor_candidates->has_value());
    ASSERT_EQ(cursor_candidates->value().entries.size(), 1U);
    EXPECT_EQ(cursor_candidates->value().entries.front().entity_id, "type:engine::State");
    const auto cursor_end = (*opened)->source_file_source_map_candidates(source_file.source_identity, 4U, 7U);
    ASSERT_TRUE(cursor_end) << (cursor_end ? "" : cursor_end.error().message);
    ASSERT_TRUE(cursor_end->has_value());
    EXPECT_TRUE(cursor_end->value().entries.empty());

    telemetry::SpanCaptureScope source_file_linkage_lookup{"dependency_index.source_file.function_linkages_lookup"};
    const auto by_file = (*opened)->source_file_function_linkages(source_file.source_identity);
    ASSERT_TRUE(by_file) << (by_file ? "" : by_file.error().message);
    ASSERT_EQ(by_file->size(), 2U);
    ASSERT_EQ(source_file_linkage_lookup.spans().size(), 1U);
    const auto read_connection_attribute = std::ranges::find_if(
        source_file_linkage_lookup.spans().front().attributes, [](const auto& field) {
            return field.key == "recode.dependency_index.source_file.read_connection";
        });
    ASSERT_NE(read_connection_attribute, source_file_linkage_lookup.spans().front().attributes.end());
    const auto* read_connection = std::get_if<bool>(&read_connection_attribute->value);
    ASSERT_NE(read_connection, nullptr);
    EXPECT_TRUE(*read_connection) << "File-backed linker lookups should bypass the writer's coarse index mutex";
    const auto mutex_wait_attribute = std::ranges::find_if(
        source_file_linkage_lookup.spans().front().attributes, [](const auto& field) {
            return field.key == "recode.dependency_index.mutex_wait_us";
        });
    ASSERT_NE(mutex_wait_attribute, source_file_linkage_lookup.spans().front().attributes.end());
    const auto* mutex_wait_us = std::get_if<std::int64_t>(&mutex_wait_attribute->value);
    ASSERT_NE(mutex_wait_us, nullptr);
    EXPECT_EQ(*mutex_wait_us, 0);
    EXPECT_EQ((*by_file)[0].function_id, "function:engine::c_api");
    EXPECT_EQ((*by_file)[0].link_name, "c_api");
    EXPECT_TRUE((*by_file)[0].c_linkage);
    EXPECT_EQ((*by_file)[1].link_name, "?first@engine@@YAHH@Z");
    EXPECT_FALSE((*by_file)[1].c_linkage);

    const std::array requested{std::string{"function:engine::c_api"},
                               std::string{"function:engine::first"},
                               std::string{"function:missing"}};
    const auto batch = (*opened)->source_function_linkages(requested);
    ASSERT_TRUE(batch) << (batch ? "" : batch.error().message);
    ASSERT_EQ(batch->size(), 2U);
    EXPECT_EQ((*batch)[0].function_id, requested[0]);
    EXPECT_EQ((*batch)[1].function_id, requested[1]);

    const std::array unsorted{std::string{"function:z"}, std::string{"function:a"}};
    const auto rejected = (*opened)->source_function_linkages(unsorted);
    ASSERT_FALSE(rejected);
    EXPECT_EQ(rejected.error().code, core::DiagnosticCode::invalid_argument);

    source_file.generation = 2U;
    source_file.project_revision = 4U;
    source_file.content_digest = "sha256:generation-2";
    source_file.source_map.front().file_generation = 2U;
    source_file.source_map.front().start_line = 8U;
    source_file.source_map.front().end_line = 8U;
    ASSERT_TRUE((*opened)->publish_source_file_snapshot(source_file, 9U));
    const auto current_map = (*opened)->source_file_source_map(source_file.source_identity);
    ASSERT_TRUE(current_map) << (current_map ? "" : current_map.error().message);
    ASSERT_TRUE(current_map->has_value());
    EXPECT_EQ(current_map->value().file_generation, 9U);
    EXPECT_EQ(current_map->value().project_revision, 4U);
    EXPECT_EQ(current_map->value().content_digest, "sha256:generation-2");
    EXPECT_EQ(current_map->value().entries.front().start_line, 8U);
    const auto current_cursor = (*opened)->source_file_source_map_candidates(source_file.source_identity, 8U, 3U);
    ASSERT_TRUE(current_cursor) << (current_cursor ? "" : current_cursor.error().message);
    ASSERT_TRUE(current_cursor->has_value());
    ASSERT_EQ(current_cursor->value().entries.size(), 1U);
    EXPECT_EQ(current_cursor->value().file_generation, 9U);
    EXPECT_EQ(current_cursor->value().entries.front().start_line, 8U);
    const auto current = (*opened)->source_file_function_linkages(source_file.source_identity);
    ASSERT_TRUE(current) << (current ? "" : current.error().message);
    ASSERT_EQ(current->size(), 2U);
    EXPECT_EQ((*current)[1].link_name, "?first@engine@@YAHH@Z");

    const auto global_by_file = (*opened)->source_file_global_linkages(source_file.source_identity);
    ASSERT_TRUE(global_by_file) << (global_by_file ? "" : global_by_file.error().message);
    ASSERT_EQ(global_by_file->size(), 1U);
    EXPECT_EQ((*global_by_file)[0].qualified_name, "engine::state");
    EXPECT_EQ((*global_by_file)[0].link_name, "?state@engine@@3HA");
    const std::array global_ids{std::string{"global:engine::state"}, std::string{"global:missing"}};
    const auto global_batch = (*opened)->source_global_linkages(global_ids);
    ASSERT_TRUE(global_batch) << (global_batch ? "" : global_batch.error().message);
    ASSERT_EQ(global_batch->size(), 1U);
    EXPECT_EQ((*global_batch)[0].global_id, global_ids[0]);

    auto query_connection = storage::SqliteConnection::open_readonly(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(query_connection) << (query_connection ? "" : query_connection.error().message);
    const std::array<std::string, 4> function_plan_parameters{
        requested[0], requested[1], requested[2], "project:source-function-linkages"};
    const auto function_plan = (*query_connection)->query_text_rows(
        "EXPLAIN QUERY PLAN WITH requested(function_id) AS (VALUES (?),(?),(?)) "
        "SELECT l.function_id,l.qualified_name,l.link_name,l.c_linkage,l.diagnostic "
        "FROM requested AS r JOIN source_file_function_linkages AS l ON l.function_id=r.function_id "
        "JOIN source_file_state AS s ON s.project_id=l.project_id AND s.source_id=l.source_id "
        "AND s.generation=l.generation WHERE l.project_id=? AND s.publication_state='current' "
        "ORDER BY l.function_id,l.source_id LIMIT 501;",
        function_plan_parameters);
    ASSERT_TRUE(function_plan) << (function_plan ? "" : function_plan.error().message);
    std::string function_plan_text;
    for (const auto& row : *function_plan)
        for (const auto& cell : row)
            function_plan_text.append(cell).push_back(' ');
    EXPECT_NE(function_plan_text.find("source_file_function_linkages_by_function"), std::string::npos);
    EXPECT_EQ(function_plan_text.find("SCAN source_file_function_linkages"), std::string::npos);

    const std::array<std::string, 5> source_map_plan_parameters{
        "project:source-function-linkages", source_file.source_identity.id, "2", "8", "8"};
    const auto source_map_plan = (*query_connection)->query_text_rows(
        "EXPLAIN QUERY PLAN SELECT entry_ordinal FROM source_file_map_entry_offsets "
        "INDEXED BY source_file_map_cursor_by_start WHERE project_id=? AND source_id=? AND generation=? "
        "AND start_line<=? AND end_line>=?;",
        source_map_plan_parameters);
    ASSERT_TRUE(source_map_plan) << (source_map_plan ? "" : source_map_plan.error().message);
    std::string source_map_plan_text;
    for (const auto& row : *source_map_plan)
        for (const auto& cell : row)
            source_map_plan_text.append(cell).push_back(' ');
    EXPECT_NE(source_map_plan_text.find("source_file_map_cursor_by_start"), std::string::npos);
    EXPECT_EQ(source_map_plan_text.find("SCAN source_file_map_entry_offsets"), std::string::npos);

    const std::array<std::string, 3> global_plan_parameters{
        global_ids[0], global_ids[1], "project:source-function-linkages"};
    const auto global_plan = (*query_connection)->query_text_rows(
        "EXPLAIN QUERY PLAN WITH requested(global_id) AS (VALUES (?),(?)) "
        "SELECT l.global_id,l.qualified_name,l.link_name,l.diagnostic "
        "FROM requested AS r JOIN source_file_global_linkages AS l ON l.global_id=r.global_id "
        "JOIN source_file_state AS s ON s.project_id=l.project_id AND s.source_id=l.source_id "
        "AND s.generation=l.generation WHERE l.project_id=? AND s.publication_state='current' "
        "ORDER BY l.global_id,l.source_id LIMIT 501;",
        global_plan_parameters);
    ASSERT_TRUE(global_plan) << (global_plan ? "" : global_plan.error().message);
    std::string global_plan_text;
    for (const auto& row : *global_plan)
        for (const auto& cell : row)
            global_plan_text.append(cell).push_back(' ');
    EXPECT_NE(global_plan_text.find("source_file_global_linkages_by_global"), std::string::npos);
    EXPECT_EQ(global_plan_text.find("SCAN source_file_global_linkages"), std::string::npos);

    core::SourceMaterializedFile duplicate_global_file = source_file;
    duplicate_global_file.file_id = "layout:engine-api-duplicate";
    duplicate_global_file.source_identity = {"layout:engine-api-duplicate"};
    duplicate_global_file.relative_path = "engine/api-duplicate.cpp";
    duplicate_global_file.content_digest = "sha256:duplicate-global";
    duplicate_global_file.source_map.clear();
    ASSERT_TRUE((*opened)->publish_source_file_snapshot(duplicate_global_file));
    const std::array duplicate_global_id{std::string{"global:engine::state"}};
    const auto duplicate_global = (*opened)->source_global_linkages(duplicate_global_id);
    ASSERT_FALSE(duplicate_global);
    EXPECT_EQ(duplicate_global.error().code, core::DiagnosticCode::conflict);
}

TEST(RuntimeDependencyIndex, SourceMapEntriesAreReadThroughBoundedOrdinalPages) {
    ScopedDependencyIndexDirectory directory{"source-map-pages"};
    auto opened = decompilation_index::SqliteDependencyIndex::open(directory.path() / "runtime.sqlite",
                                                                    "project:source-map-pages");
    ASSERT_TRUE(opened) << (opened ? "" : opened.error().message);

    core::SourceMaterializedFile file;
    file.file_id = "generated-source:paged";
    file.source_identity = {file.file_id};
    file.relative_path = "functions/paged.cpp";
    file.file_kind = core::GeneratedSourceFileKind::implementation;
    file.generation = 1U;
    file.project_revision = 7U;
    file.content_digest = "sha256:paged";
    constexpr std::size_t entry_count{300U};
    file.source_map.reserve(entry_count);
    for (std::size_t index{}; index < entry_count; ++index) {
        core::SourceMapEntry entry;
        entry.file_id = file.file_id;
        entry.relative_path = file.relative_path;
        entry.entity_id = "function:paged:" + std::to_string(index);
        entry.entity_kind = core::SourceMaterializationEntityKind::function;
        entry.owner_id = index % 2U == 0U ? "function:owner-a" : "function:owner-b";
        entry.role = core::SourceMaterializationRangeRole::declaration;
        entry.name = "paged_" + std::to_string(index);
        entry.start_line = static_cast<std::uint32_t>(index);
        entry.end_line = static_cast<std::uint32_t>(index);
        entry.end_column = static_cast<std::uint32_t>(entry.name.size());
        file.source_map.push_back(std::move(entry));
    }
    ASSERT_TRUE((*opened)->publish_source_file_snapshot(file));

    auto query_connection = storage::SqliteConnection::open_readonly(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(query_connection) << (query_connection ? "" : query_connection.error().message);
    const std::array<std::string, 5> plan_parameters{
        "project:source-map-pages", file.source_identity.id, "1", "-1", "129"};
    const auto plan = (*query_connection)->query_text_rows(
        "EXPLAIN QUERY PLAN SELECT o.entry_ordinal FROM source_file_map_entry_offsets AS o "
        "JOIN source_file_maps AS m ON m.project_id=o.project_id AND m.source_id=o.source_id "
        "AND m.generation=o.generation WHERE o.project_id=? AND o.source_id=? AND o.generation=? "
        "AND o.entry_ordinal>? ORDER BY o.entry_ordinal ASC LIMIT ?;",
        plan_parameters);
    ASSERT_TRUE(plan) << (plan ? "" : plan.error().message);
    std::string plan_text;
    for (const auto& row : *plan)
        for (const auto& cell : row)
            plan_text.append(cell).push_back(' ');
    EXPECT_NE(plan_text.find("SEARCH o USING"), std::string::npos);
    EXPECT_EQ(plan_text.find("SCAN o"), std::string::npos);
    EXPECT_EQ(plan_text.find("USE TEMP B-TREE"), std::string::npos);

    const std::array<std::string, 9> filtered_plan_parameters{
        "project:source-map-pages", file.source_identity.id, "1", "-1", "0", "function:paged:127",
        "0", "function:paged:129", "2"};
    const auto filtered_plan = (*query_connection)->query_text_rows(
        "EXPLAIN QUERY PLAN SELECT o.entry_ordinal FROM source_file_map_entry_offsets AS o "
        "INDEXED BY source_file_map_entry_by_identity WHERE o.project_id=? AND o.source_id=? AND o.generation=? "
        "AND o.entry_ordinal>? AND ((o.entity_kind=? AND o.entity_id=?) OR "
        "(o.entity_kind=? AND o.entity_id=?)) ORDER BY o.entry_ordinal ASC LIMIT ?;",
        filtered_plan_parameters);
    ASSERT_TRUE(filtered_plan) << (filtered_plan ? "" : filtered_plan.error().message);
    std::string filtered_plan_text;
    for (const auto& row : *filtered_plan)
        for (const auto& cell : row)
            filtered_plan_text.append(cell).push_back(' ');
    EXPECT_NE(filtered_plan_text.find("source_file_map_entry_by_identity"), std::string::npos);
    EXPECT_EQ(filtered_plan_text.find("SCAN o"), std::string::npos);

    const std::array<std::string, 7> owner_plan_parameters{
        "project:source-map-pages", file.source_identity.id, "1", "-1", "function:owner-a", "0", "65"};
    const auto owner_plan = (*query_connection)->query_text_rows(
        "EXPLAIN QUERY PLAN SELECT o.entry_ordinal FROM source_file_map_entry_offsets AS o "
        "INDEXED BY source_file_map_entry_by_owner WHERE o.project_id=? AND o.source_id=? AND o.generation=? "
        "AND o.owner_id=? AND o.entity_kind=? AND o.entry_ordinal>? ORDER BY o.entry_ordinal ASC LIMIT ?;",
        owner_plan_parameters);
    ASSERT_TRUE(owner_plan) << (owner_plan ? "" : owner_plan.error().message);
    std::string owner_plan_text;
    for (const auto& row : *owner_plan)
        for (const auto& cell : row)
            owner_plan_text.append(cell).push_back(' ');
    EXPECT_NE(owner_plan_text.find("source_file_map_entry_by_owner"), std::string::npos);
    EXPECT_EQ(owner_plan_text.find("SCAN o"), std::string::npos);

    const std::array owner_filter{core::SourceMaterializationSourceMapEntity{
        .entity_kind = core::SourceMaterializationEntityKind::function,
        .entity_id = {},
        .owner_id = "function:owner-a",
    }};
    const auto owner_page = (*opened)->source_file_source_map_page(file.source_identity, owner_filter, std::nullopt, 64U);
    ASSERT_TRUE(owner_page) << (owner_page ? "" : owner_page.error().message);
    ASSERT_TRUE(owner_page->has_value());
    EXPECT_EQ(owner_page->value().total_entries, entry_count);
    ASSERT_EQ(owner_page->value().entries.size(), 64U);
    EXPECT_TRUE(std::ranges::all_of(owner_page->value().entries, [](const auto& entry) {
        return entry.owner_id == "function:owner-a";
    }));

    telemetry::SpanCaptureScope page_capture{"dependency_index.source_map.page"};
    const auto first = (*opened)->source_file_source_map_page(file.source_identity, {}, std::nullopt, 128U);
    ASSERT_TRUE(first) << (first ? "" : first.error().message);
    ASSERT_TRUE(first->has_value());
    ASSERT_EQ(first->value().entries.size(), 128U);
    ASSERT_TRUE(first->value().next_cursor.has_value());
    EXPECT_EQ(*first->value().next_cursor, 127U);
    EXPECT_EQ(first->value().relative_path, file.relative_path);
    EXPECT_EQ(first->value().file_generation, file.generation);
    EXPECT_EQ(first->value().content_digest, file.content_digest);
    EXPECT_EQ(first->value().entries.front().entity_id, "function:paged:0");
    EXPECT_EQ(first->value().entries.back().entity_id, "function:paged:127");
    ASSERT_EQ(page_capture.spans().size(), 1U);
    const auto returned_count = std::ranges::find_if(page_capture.spans().front().attributes, [](const auto& field) {
        return field.key == "recode.source.map.page.returned_entries";
    });
    ASSERT_NE(returned_count, page_capture.spans().front().attributes.end());
    const auto* returned_count_value = std::get_if<std::int64_t>(&returned_count->value);
    ASSERT_NE(returned_count_value, nullptr);
    EXPECT_EQ(*returned_count_value, 128);

    const auto second = (*opened)->source_file_source_map_page(file.source_identity, {}, first->value().next_cursor, 128U);
    ASSERT_TRUE(second) << (second ? "" : second.error().message);
    ASSERT_TRUE(second->has_value());
    ASSERT_EQ(second->value().entries.size(), 128U);
    ASSERT_TRUE(second->value().next_cursor.has_value());
    EXPECT_EQ(*second->value().next_cursor, 255U);
    EXPECT_EQ(second->value().entries.front().entity_id, "function:paged:128");
    EXPECT_EQ(second->value().entries.back().entity_id, "function:paged:255");

    const auto last = (*opened)->source_file_source_map_page(file.source_identity, {}, second->value().next_cursor, 128U);
    ASSERT_TRUE(last) << (last ? "" : last.error().message);
    ASSERT_TRUE(last->has_value());
    ASSERT_EQ(last->value().entries.size(), 44U);
    EXPECT_FALSE(last->value().next_cursor.has_value());
    EXPECT_EQ(last->value().entries.front().entity_id, "function:paged:256");
    EXPECT_EQ(last->value().entries.back().entity_id, "function:paged:299");

    const std::array selected_entities{
        core::SourceMaterializationSourceMapEntity{core::SourceMaterializationEntityKind::function,
                                                   "function:paged:127"},
        core::SourceMaterializationSourceMapEntity{core::SourceMaterializationEntityKind::function,
                                                   "function:paged:129"}};
    const auto selected_first = (*opened)->source_file_source_map_page(
        file.source_identity, selected_entities, std::nullopt, 1U);
    ASSERT_TRUE(selected_first) << (selected_first ? "" : selected_first.error().message);
    ASSERT_TRUE(selected_first->has_value());
    ASSERT_EQ(selected_first->value().entries.size(), 1U);
    EXPECT_EQ(selected_first->value().entries.front().entity_id, "function:paged:127");
    ASSERT_TRUE(selected_first->value().next_cursor.has_value());
    EXPECT_EQ(*selected_first->value().next_cursor, 127U);
    const auto selected_last = (*opened)->source_file_source_map_page(
        file.source_identity, selected_entities, selected_first->value().next_cursor, 1U);
    ASSERT_TRUE(selected_last) << (selected_last ? "" : selected_last.error().message);
    ASSERT_TRUE(selected_last->has_value());
    ASSERT_EQ(selected_last->value().entries.size(), 1U);
    EXPECT_EQ(selected_last->value().entries.front().entity_id, "function:paged:129");
    EXPECT_FALSE(selected_last->value().next_cursor.has_value());

    const auto oversized_page = (*opened)->source_file_source_map_page(file.source_identity, {}, std::nullopt, 257U);
    ASSERT_FALSE(oversized_page);
    EXPECT_EQ(oversized_page.error().code, core::DiagnosticCode::invalid_argument);
}

TEST(RuntimeDependencyIndex, SourceMapCursorLookupUsesBoundedIndexedCandidatesAtScale) {
    ScopedDependencyIndexDirectory directory{"source-map-cursor-200k"};
    const auto database_path = directory.path() / "runtime.sqlite";
    auto queue = queue::SqliteTaskQueue::open(database_path);
    ASSERT_TRUE(queue) << (queue ? "" : queue.error().message);
    ASSERT_TRUE((*queue)->configure_queue("decompilation", 4U));
    auto index = decompilation_index::SqliteDependencyIndex::open(database_path, "project:source-map-cursor-200k");
    ASSERT_TRUE(index) << (index ? "" : index.error().message);

    core::SourceMaterializedFile file;
    file.file_id = "generated-source:cursor-scale";
    file.source_identity = {file.file_id};
    file.relative_path = "functions/cursor-scale.cpp";
    file.file_kind = core::GeneratedSourceFileKind::implementation;
    file.generation = 1U;
    file.project_revision = 1U;
    file.content_digest = "sha256:cursor-scale";
    core::SourceMapEntry entry;
    entry.file_id = file.file_id;
    entry.relative_path = file.relative_path;
    entry.entity_id = "function:cursor-scale";
    entry.entity_kind = core::SourceMaterializationEntityKind::function;
    entry.role = core::SourceMaterializationRangeRole::declaration;
    entry.name = "cursor_scale";
    entry.edit_target = "name";
    entry.start_line = 199'999U;
    entry.start_column = 0U;
    entry.end_line = 199'999U;
    entry.end_column = 12U;
    file.source_map.push_back(std::move(entry));
    ASSERT_TRUE((*index)->publish_source_file_snapshot(file));

    auto writer = recode::runtime::storage::SqliteConnection::open(database_path);
    ASSERT_TRUE(writer) << (writer ? "" : writer.error().message);
    const std::array<std::string, 3> offset_parameters{
        "project:source-map-cursor-200k", file.source_identity.id, "1"};
    const auto offset_rows = (*writer)->query_text_rows(
        "SELECT payload_offset,payload_length FROM source_file_map_entry_offsets "
        "WHERE project_id=? AND source_id=? AND generation=? AND entry_ordinal=0;",
        offset_parameters);
    ASSERT_TRUE(offset_rows) << (offset_rows ? "" : offset_rows.error().message);
    ASSERT_EQ(offset_rows->size(), 1U);
    ASSERT_EQ(offset_rows->front().size(), 2U);

    constexpr std::uint32_t indexed_entries{200'000U};
    const auto seed_started = std::chrono::steady_clock::now();
    const auto seeded = (*writer)->execute(
        "WITH RECURSIVE map_entry(value) AS (SELECT 0 UNION ALL "
        "SELECT value+1 FROM map_entry WHERE value<199998) "
        "INSERT INTO source_file_map_entry_offsets(project_id,source_id,generation,entry_ordinal,payload_offset,"
        "payload_length,entity_kind,entity_id,owner_id,start_line,start_column,end_line,end_column,has_edit_target) "
        "SELECT ?,?,1,value+1,?,?,0,'function:cursor-scale','',value,0,value,1,0 FROM map_entry;",
        std::array<std::string, 4>{"project:source-map-cursor-200k", file.source_identity.id,
                                   offset_rows->front()[0], offset_rows->front()[1]});
    ASSERT_TRUE(seeded) << (seeded ? "" : seeded.error().message);
    const auto seed_elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - seed_started);
    EXPECT_EQ(indexed_entries, 200'000U);

    const auto query_started = std::chrono::steady_clock::now();
    const auto candidates = (*index)->source_file_source_map_candidates(file.source_identity, 199'999U, 6U);
    const auto query_elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - query_started);
    ASSERT_TRUE(candidates) << (candidates ? "" : candidates.error().message);
    ASSERT_TRUE(candidates->has_value());
    ASSERT_EQ(candidates->value().entries.size(), 1U);
    EXPECT_EQ(candidates->value().entries.front().entity_id, "function:cursor-scale");
    EXPECT_LT(query_elapsed, std::chrono::seconds{1})
        << "A cursor lookup over one 200,000-entry map should remain below the 1-second average target";
    RecordProperty("source_map_cursor_index_entries", static_cast<std::int64_t>(indexed_entries));
    RecordProperty("source_map_cursor_index_seed_ms", seed_elapsed.count());
    RecordProperty("source_map_cursor_lookup_ms", query_elapsed.count());
    RecordProperty("source_map_cursor_returned_candidates",
                   static_cast<std::int64_t>(candidates->value().entries.size()));
}

TEST(RuntimeDependencyIndex, TwoHundredThousandFunctionLookupUsesBoundedPages) {
    ScopedDependencyIndexDirectory directory{"scale-200k"};
    const auto database_path = directory.path() / "runtime.sqlite";
    auto queue = queue::SqliteTaskQueue::open(database_path);
    ASSERT_TRUE(queue) << (queue ? "" : queue.error().message);
    ASSERT_TRUE((*queue)->configure_queue("decompilation", 4U));
    auto index = decompilation_index::SqliteDependencyIndex::open(database_path, "project:scale-200k");
    ASSERT_TRUE(index) << (index ? "" : index.error().message);
    auto seed_connection = recode::runtime::storage::SqliteConnection::open(database_path);
    ASSERT_TRUE(seed_connection) << (seed_connection ? "" : seed_connection.error().message);

    constexpr std::uint64_t function_count = 200'000U;
    constexpr std::uint64_t matching_stride = 100U;
    constexpr std::uint64_t expected_matches = function_count / matching_stride;
    const auto seed_started = std::chrono::steady_clock::now();
    const auto seeded = (*seed_connection)->execute(
        "WITH RECURSIVE function_number(value) AS ("
        "SELECT 1 UNION ALL SELECT value+1 FROM function_number WHERE value<200000) "
        "INSERT INTO function_dependencies(project_id,function_identity,input_fingerprint,entity_kind,entity_id,"
        "facet,relation,site_identity) "
        "SELECT 'project:scale-200k','function:'||printf('%06d',value),'input:'||value,'global_symbol',"
        "CASE WHEN value%100=0 THEN 'symbol:shared' ELSE 'symbol:'||printf('%06d',value) END,"
        "'read','memory_read','' FROM function_number;"
        "INSERT INTO dependency_project_coverage(singleton,indexed_revision,total_functions,complete_functions,status,"
        "updated_at_ms) VALUES(1,1,200000,200000,'complete',0);");
    ASSERT_TRUE(seeded) << (seeded ? "" : seeded.error().message);
    const auto seed_elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - seed_started);

    constexpr std::uint32_t page_size = 100U;
    std::string cursor;
    std::uint64_t returned_functions{};
    std::uint64_t enqueued_functions{};
    std::uint64_t reverse_query_count{};
    std::size_t largest_materialized_page{};
    std::chrono::microseconds large_reverse_query_elapsed{};
    std::chrono::microseconds queue_insert_elapsed{};
    const auto fanout_started = std::chrono::steady_clock::now();
    for (;;) {
        const auto reverse_query_started = std::chrono::steady_clock::now();
        const auto page = (*index)->query_dependents(
            {decompilation_index::DependencyEntityKind::global_symbol, "symbol:shared", "read"}, cursor, page_size);
        large_reverse_query_elapsed += std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::steady_clock::now() - reverse_query_started);
        ASSERT_TRUE(page) << (page ? "" : page.error().message);
        ASSERT_TRUE(page->function_identities.size() <= page_size);
        ++reverse_query_count;
        returned_functions += page->function_identities.size();
        largest_materialized_page = std::max(largest_materialized_page, page->function_identities.size());

        std::vector<queue::TaskRequest> requests;
        requests.reserve(page->function_identities.size());
        for (const auto& identity : page->function_identities) {
            requests.push_back(queue::TaskRequest{
                "decompilation", "decompile_function", identity, identity, R"({"schemaVersion":1})",
                "input:scale-200k", 1U, 20, std::nullopt});
        }
        const auto queue_insert_started = std::chrono::steady_clock::now();
        const auto inserted = (*queue)->enqueue_page(requests);
        queue_insert_elapsed += std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::steady_clock::now() - queue_insert_started);
        ASSERT_TRUE(inserted) << (inserted ? "" : inserted.error().message);
        enqueued_functions += inserted->size();
        if (!page->next_cursor)
            break;
        cursor = *page->next_cursor;
    }
    const auto fanout_elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - fanout_started);

    EXPECT_EQ(returned_functions, expected_matches);
    EXPECT_EQ(enqueued_functions, expected_matches);
    EXPECT_EQ(reverse_query_count, expected_matches / page_size);
    EXPECT_EQ(largest_materialized_page, page_size);
    const auto counts = (*queue)->counts("decompilation");
    ASSERT_TRUE(counts) << (counts ? "" : counts.error().message);
    EXPECT_EQ(counts->pending, expected_matches);

    const auto zero_hit_started = std::chrono::steady_clock::now();
    const auto zero_hit = (*index)->query_dependents(
        {decompilation_index::DependencyEntityKind::global_symbol, "symbol:absent", "read"}, {}, page_size);
    const auto zero_hit_elapsed = std::chrono::duration_cast<std::chrono::microseconds>(
        std::chrono::steady_clock::now() - zero_hit_started);
    ASSERT_TRUE(zero_hit) << (zero_hit ? "" : zero_hit.error().message);
    EXPECT_TRUE(zero_hit->function_identities.empty());
    EXPECT_FALSE(zero_hit->next_cursor.has_value());

    const auto small_hit_started = std::chrono::steady_clock::now();
    const auto small_hit = (*index)->query_dependents(
        {decompilation_index::DependencyEntityKind::global_symbol, "symbol:000001", "read"}, {}, page_size);
    const auto small_hit_elapsed = std::chrono::duration_cast<std::chrono::microseconds>(
        std::chrono::steady_clock::now() - small_hit_started);
    ASSERT_TRUE(small_hit) << (small_hit ? "" : small_hit.error().message);
    ASSERT_EQ(small_hit->function_identities.size(), 1U);
    EXPECT_EQ(small_hit->function_identities.front(), "function:000001");
    EXPECT_FALSE(small_hit->next_cursor.has_value());

    constexpr std::string_view sample_source_json{
        R"({"source":"int sample(void) { return 42; }","schemaVersion":1})"};
    constexpr std::string_view sample_cfg_json{R"({"blocks":[{"id":"entry","successors":[]}]})"};
    constexpr std::string_view sample_dfg_json{R"({"ops":[{"id":1,"opcode":"COPY"}],"values":[]})"};
    constexpr std::string_view sample_prototype_json{R"({"returnType":"int","parameters":[],"inferred":true})"};
    decompilation_index::FunctionArtifactEnvelope sample_artifact{
        "function:artifact-benchmark", "input:artifact-benchmark", 1U,
        std::string{sample_source_json}, std::string{sample_cfg_json}, std::string{sample_dfg_json},
        std::string{sample_prototype_json}, 1U};
    decompilation_index::FunctionDependencySnapshot sample_dependencies{
        "function:artifact-benchmark", "input:artifact-benchmark", 1U,
        decompilation_index::DependencyCoverage::complete, {}};
    const auto sample_published = (*index)->publish(std::move(sample_artifact), std::move(sample_dependencies));
    ASSERT_TRUE(sample_published) << (sample_published ? "" : sample_published.error().message);
    const auto restored_sample = (*index)->get_artifact("function:artifact-benchmark", "input:artifact-benchmark");
    ASSERT_TRUE(restored_sample) << (restored_sample ? "" : restored_sample.error().message);
    ASSERT_TRUE(restored_sample->has_value());
    const auto restored_sample_json_bytes = restored_sample->value().artifact_json.size() +
                                            restored_sample->value().cfg_json.size() +
                                            restored_sample->value().dfg_json.size() +
                                            restored_sample->value().inferred_prototype_json.size();

    std::error_code size_error;
    const auto main_database_bytes = std::filesystem::file_size(database_path, size_error);
    ASSERT_FALSE(size_error) << "Unable to measure the synthetic runtime sidecar: " << size_error.message();
    std::error_code wal_size_error;
    const auto write_ahead_log_bytes = std::filesystem::file_size(
        std::filesystem::path{database_path.string() + "-wal"}, wal_size_error);
    if (wal_size_error == std::errc::no_such_file_or_directory)
        wal_size_error.clear();
    ASSERT_FALSE(wal_size_error) << "Unable to measure the synthetic WAL: " << wal_size_error.message();
    const auto sidecar_bytes = main_database_bytes + write_ahead_log_bytes;
    const auto bytes_per_function = static_cast<double>(sidecar_bytes) / static_cast<double>(function_count);

    std::error_code directory_error;
    const auto report_directory = std::filesystem::path{RECODE_RUNTIME_TEST_OUTPUT_DIR};
    std::filesystem::create_directories(report_directory, directory_error);
    ASSERT_FALSE(directory_error) << directory_error.message();
    std::ofstream report{report_directory / "dependency-index-scale-200k.json", std::ios::binary | std::ios::trunc};
    ASSERT_TRUE(report) << "Unable to write the generated scale measurement";
    report << "{\n"
           << "  \"synthetic_functions\": " << function_count << ",\n"
           << "  \"dependency_rows\": " << function_count << ",\n"
           << "  \"matched_functions\": " << returned_functions << ",\n"
           << "  \"reverse_query_pages\": " << reverse_query_count << ",\n"
           << "  \"maximum_materialized_page\": " << largest_materialized_page << ",\n"
           << "  \"queue_rows_inserted\": " << enqueued_functions << ",\n"
           << "  \"database_and_wal_bytes\": " << sidecar_bytes << ",\n"
           << "  \"database_and_wal_bytes_per_function\": " << bytes_per_function << ",\n"
           << "  \"sample_artifact_json_bytes_raw\": " << restored_sample_json_bytes << ",\n"
           << "  \"artifact_json_codec\": \"uncompressed\",\n"
           << "  \"artifact_json_compressed_bytes\": null,\n"
           << "  \"zero_hit_lookup_us\": " << zero_hit_elapsed.count() << ",\n"
           << "  \"one_hit_lookup_us\": " << small_hit_elapsed.count() << ",\n"
           << "  \"large_reverse_query_us\": " << large_reverse_query_elapsed.count() << ",\n"
           << "  \"queue_insert_us\": " << queue_insert_elapsed.count() << ",\n"
           << "  \"seed_elapsed_ms\": " << seed_elapsed.count() << ",\n"
           << "  \"lookup_and_fanout_elapsed_ms\": " << fanout_elapsed.count() << "\n"
           << "}\n";
    report.flush();
    ASSERT_TRUE(report) << "Unable to finish writing the generated scale measurement";
}

/// Verifies per-file semantic/include edges, generation replacement, bounded SQL batches, and coverage counters.
TEST(RuntimeDependencyIndex, SourceRefreshWorklistDeduplicatesPhysicalFilesAndPagesByRun) {
    ScopedDependencyIndexDirectory directory{"source-refresh-worklist"};
    auto opened = decompilation_index::SqliteDependencyIndex::open(directory.path() / "runtime.sqlite",
                                                                    "project:source-refresh-worklist");
    ASSERT_TRUE(opened) << (opened ? "" : opened.error().message);
    const std::array first_page{
        core::SourceFileIdentity{"shared"},
        core::SourceFileIdentity{"shared"},
    };
    ASSERT_TRUE((*opened)->stage_source_refresh_files(17U, 3U, first_page));
    ASSERT_TRUE((*opened)->stage_source_refresh_files(17U, 3U, first_page));
    const std::array second_page{
        core::SourceFileIdentity{"globals"},
    };
    ASSERT_TRUE((*opened)->stage_source_refresh_files(17U, 3U, second_page));

    auto page = (*opened)->query_source_refresh_files(17U, 3U, {}, 1U);
    ASSERT_TRUE(page) << (page ? "" : page.error().message);
    ASSERT_EQ(page->source_files.size(), 1U);
    ASSERT_TRUE(page->next_cursor.has_value());
    const auto first = page->source_files.front();
    page = (*opened)->query_source_refresh_files(17U, 3U, *page->next_cursor, 2U);
    ASSERT_TRUE(page) << (page ? "" : page.error().message);
    ASSERT_EQ(page->source_files.size(), 1U);
    EXPECT_FALSE(page->next_cursor.has_value());

    std::set<core::SourceFileIdentity> distinct{first};
    distinct.insert(page->source_files.begin(), page->source_files.end());
    EXPECT_EQ(distinct.size(), 2U);
    EXPECT_TRUE(distinct.contains({"shared"}));
    EXPECT_TRUE(distinct.contains({"globals"}));

    std::vector<core::SourceFileIdentity> maximum_staging_page;
    maximum_staging_page.reserve(1'000U);
    for (std::size_t index{}; index < 1'000U; ++index)
        maximum_staging_page.emplace_back("file-" + std::to_string(index));
    ASSERT_TRUE((*opened)->stage_source_refresh_files(18U, 5U, maximum_staging_page));
    const auto maximum_staged_page = (*opened)->query_source_refresh_files(18U, 5U, {}, 1'000U);
    ASSERT_TRUE(maximum_staged_page) << (maximum_staged_page ? "" : maximum_staged_page.error().message);
    EXPECT_EQ(maximum_staged_page->source_files.size(), 1'000U);
    EXPECT_FALSE(maximum_staged_page->next_cursor.has_value());
    maximum_staging_page.emplace_back("file-over-limit");
    EXPECT_FALSE((*opened)->stage_source_refresh_files(18U, 6U, maximum_staging_page));

    const auto expanded_page = (*opened)->query_source_refresh_files(17U, 3U, {}, 1'000U);
    ASSERT_TRUE(expanded_page) << (expanded_page ? "" : expanded_page.error().message);
    EXPECT_EQ(expanded_page->source_files.size(), 2U);
    EXPECT_FALSE(expanded_page->next_cursor.has_value());
    const auto oversized_page = (*opened)->query_source_refresh_files(17U, 3U, {}, 1'001U);
    EXPECT_FALSE(oversized_page);

    ASSERT_TRUE((*opened)->clear_source_refresh_files(17U, 3U));
    page = (*opened)->query_source_refresh_files(17U, 3U, {}, 1U);
    ASSERT_TRUE(page) << (page ? "" : page.error().message);
    EXPECT_TRUE(page->source_files.empty());
    auto other_run = (*opened)->query_source_refresh_files(17U, 4U, {}, 1U);
    ASSERT_TRUE(other_run) << (other_run ? "" : other_run.error().message);
    EXPECT_TRUE(other_run->source_files.empty());
}

TEST(RuntimeDependencyIndex, RejectsUnversionedSourceFileSummaryWithoutDevelopmentProjectCompatibility) {
    ScopedDependencyIndexDirectory directory{"source-file-summary-bootstrap"};
    const auto database_path = directory.path() / "runtime.sqlite";
    {
        auto opened = decompilation_index::SqliteDependencyIndex::open(database_path,
                                                                        "project:source-file-summary-bootstrap");
        ASSERT_TRUE(opened) << (opened ? "" : opened.error().message);

        core::SourceMaterializedFile incomplete;
        incomplete.file_id = "layout:incomplete";
        incomplete.source_identity = {"layout:incomplete"};
        incomplete.relative_path = "incomplete.h";
        incomplete.file_kind = core::GeneratedSourceFileKind::header;
        incomplete.generation = 1U;
        incomplete.project_revision = 1U;
        incomplete.content_digest = "sha256:incomplete";
        incomplete.dependency_coverage = core::SourceDependencyCoverage::unknown;
        ASSERT_TRUE((*opened)->publish_source_file_snapshot(incomplete));
        ASSERT_TRUE((*opened)->prepare_source_file_publication(
            {"pending"}, "pending.h", 1U, 2U));
    }

    // Remove the active summary marker to model a development project created with another schema.
    {
        auto connection = storage::SqliteConnection::open(database_path);
        ASSERT_TRUE(connection) << (connection ? "" : connection.error().message);
        ASSERT_TRUE((*connection)->execute_cached(
            "UPDATE source_file_index_summary SET pending_files=0,incomplete_files=0 WHERE project_id=?;",
            std::array<std::string, 1>{"project:source-file-summary-bootstrap"}));
        ASSERT_TRUE((*connection)->execute(
            "DELETE FROM runtime_schema_versions WHERE component='source_file_index_summary';"));
    }

    const auto reopened = decompilation_index::SqliteDependencyIndex::open(
        database_path, "project:source-file-summary-bootstrap");
    ASSERT_FALSE(reopened);
    EXPECT_NE(reopened.error().message.find("recreate this development project"), std::string::npos);
}

TEST(RuntimeDependencyIndex, SourceFileIndexUnifiesEntityAndIncludeEdgesByPhysicalFile) {
    ScopedDependencyIndexDirectory directory{"source-file-index"};
    auto opened = decompilation_index::SqliteDependencyIndex::open(directory.path() / "runtime.sqlite",
                                                                    "project:source-file-index");
    ASSERT_TRUE(opened) << (opened ? "" : opened.error().message);

    core::SourceMaterializedFile header;
    header.file_id = "layout:x";
    header.source_identity = {"layout:x"};
    header.relative_path = "x.h";
    header.file_kind = core::GeneratedSourceFileKind::header;
    header.generation = 1U;
    header.project_revision = 8U;
    header.content_digest = "sha256:x1";
    header.dependency_coverage = core::SourceDependencyCoverage::complete;
    header.dependencies = {
        {core::SourceDependencyEntityKind::data_type, "type:used", {}},
        {core::SourceDependencyEntityKind::global_symbol, "global:used", {}},
        {core::SourceDependencyEntityKind::memory_region, "ram:0x1000", {}}};
    header.included_source_files = {{"layout:types"}};
    ASSERT_TRUE((*opened)->publish_source_file_snapshot(header));

    auto source_index_summary = (*opened)->source_file_index_summary();
    ASSERT_TRUE(source_index_summary) << (source_index_summary ? "" : source_index_summary.error().message);
    EXPECT_EQ(source_index_summary->pending_files, 0U);
    EXPECT_EQ(source_index_summary->incomplete_files, 0U);
    auto path_owners = (*opened)->source_file_identities_by_path("x.h");
    ASSERT_TRUE(path_owners) << (path_owners ? "" : path_owners.error().message);
    ASSERT_EQ(path_owners->size(), 1U);
    EXPECT_NE(std::ranges::find(*path_owners, header.source_identity), path_owners->end());

    const auto entity_page = (*opened)->query_dependent_source_files(
        decompilation_index::SourceFileDependencyKind::entity,
        {decompilation_index::DependencyEntityKind::data_type, "type:used", {}}, {}, {}, 10U);
    ASSERT_TRUE(entity_page) << (entity_page ? "" : entity_page.error().message);
    ASSERT_EQ(entity_page->source_files.size(), 1U);
    EXPECT_EQ(entity_page->source_files.front(), header.source_identity);
    EXPECT_EQ(entity_page->pending_source_files, 0U);
    EXPECT_EQ(entity_page->incomplete_source_files, 0U);

    const auto address_backed_global_page = (*opened)->query_dependent_source_files(
        decompilation_index::SourceFileDependencyKind::entity,
        {decompilation_index::DependencyEntityKind::global_symbol, "global.ram.0x1000", {}}, {}, {}, 10U);
    ASSERT_TRUE(address_backed_global_page)
        << (address_backed_global_page ? "" : address_backed_global_page.error().message);
    ASSERT_EQ(address_backed_global_page->source_files.size(), 1U);
    EXPECT_EQ(address_backed_global_page->source_files.front(), header.source_identity);
    EXPECT_EQ(address_backed_global_page->pending_source_files, 0U);

    auto query_connection = storage::SqliteConnection::open_readonly(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(query_connection);
    const std::array<std::string, 3> path_plan_parameters{"project:source-file-index", "x.h", "257"};
    const auto path_plan = (*query_connection)->query_text_rows(
        "EXPLAIN QUERY PLAN SELECT source_id FROM source_file_state WHERE project_id=? "
        "AND relative_path=? ORDER BY source_id LIMIT ?;",
        path_plan_parameters);
    ASSERT_TRUE(path_plan) << (path_plan ? "" : path_plan.error().message);
    std::string path_plan_text;
    for (const auto& row : *path_plan)
        for (const auto& cell : row)
            path_plan_text.append(cell).push_back(' ');
    EXPECT_NE(path_plan_text.find("source_file_state_path_lookup"), std::string::npos);
    EXPECT_EQ(path_plan_text.find("SCAN source_file_state"), std::string::npos);

    const std::array<std::string, 4> entity_plan_parameters{
        "project:source-file-index", "data_type", "type:used", "11"};
    const auto entity_plan = (*query_connection)->query_text_rows(
        "EXPLAIN QUERY PLAN SELECT d.source_id FROM source_file_dependencies AS d "
        "INDEXED BY source_file_dependencies_entity_reverse_page WHERE d.project_id=? AND d.edge_kind='entity' "
        "AND d.entity_kind=? AND d.entity_id=? GROUP BY d.source_id "
        "ORDER BY d.source_id LIMIT ?;",
        entity_plan_parameters);
    ASSERT_TRUE(entity_plan) << (entity_plan ? "" : entity_plan.error().message);
    std::string entity_plan_text;
    for (const auto& row : *entity_plan)
        for (const auto& cell : row)
            entity_plan_text.append(cell).push_back(' ');
    EXPECT_NE(entity_plan_text.find("source_file_dependencies_entity_reverse_page"), std::string::npos);
    EXPECT_EQ(entity_plan_text.find("USE TEMP B-TREE"), std::string::npos);

    const std::array<std::string, 9> global_alias_plan_parameters{
        "project:source-file-index", "global_symbol", "symbol:used", "11", "project:source-file-index",
        "memory_region", "ram:0x1000", "11", "11"};
    const auto global_alias_plan = (*query_connection)->query_text_rows(
        "EXPLAIN QUERY PLAN SELECT source_id FROM ("
        "SELECT * FROM (SELECT d.source_id FROM source_file_dependencies AS d "
        "INDEXED BY source_file_dependencies_entity_reverse_page WHERE d.project_id=? AND d.edge_kind='entity' "
        "AND d.entity_kind=? AND d.entity_id=? GROUP BY d.source_id "
        "ORDER BY d.source_id LIMIT ?) UNION ALL "
        "SELECT * FROM (SELECT d.source_id FROM source_file_dependencies AS d "
        "INDEXED BY source_file_dependencies_entity_reverse_page WHERE d.project_id=? AND d.edge_kind='entity' "
        "AND d.entity_kind=? AND d.entity_id=? GROUP BY d.source_id "
        "ORDER BY d.source_id LIMIT ?)) GROUP BY source_id "
        "ORDER BY source_id LIMIT ?;",
        global_alias_plan_parameters);
    ASSERT_TRUE(global_alias_plan) << (global_alias_plan ? "" : global_alias_plan.error().message);
    const auto indexed_alias_terms = std::ranges::count_if(*global_alias_plan, [](const auto& row) {
        return !row.empty() && row.back().find("SEARCH d USING COVERING INDEX ") != std::string::npos &&
               row.back().find("entity_kind=? AND entity_id=?") != std::string::npos;
    });
    EXPECT_EQ(indexed_alias_terms, 2U);
    EXPECT_FALSE(std::ranges::any_of(*global_alias_plan, [](const auto& row) {
        return !row.empty() && row.back().find("SCAN d") != std::string::npos;
    }));

    const auto include_page = (*opened)->query_dependent_source_files(
        decompilation_index::SourceFileDependencyKind::included_file, {},
        {"layout:types"}, {}, 10U);
    ASSERT_TRUE(include_page) << (include_page ? "" : include_page.error().message);
    ASSERT_EQ(include_page->source_files.size(), 1U);
    EXPECT_EQ(include_page->source_files.front(), header.source_identity);

    header.generation = 2U;
    header.project_revision = 9U;
    header.content_digest = "sha256:x2";
    header.dependencies = {{core::SourceDependencyEntityKind::data_type, "type:other", {}}};
    for (std::size_t index{}; index < 299U; ++index)
        header.dependencies.push_back(
            {core::SourceDependencyEntityKind::data_type, "type:batch-" + std::to_string(index), {}});
    header.included_source_files = {{"binding:new-types"}};
    telemetry::SpanCaptureScope source_snapshot_commit{"dependency_index.source_file.snapshot_commit"};
    ASSERT_TRUE((*opened)->publish_source_file_snapshot(header));
    ASSERT_EQ(source_snapshot_commit.spans().size(), 1U);
    std::string captured_attribute_keys;
    for (const auto& attribute : source_snapshot_commit.spans().front().attributes)
        captured_attribute_keys += (captured_attribute_keys.empty() ? "" : ", ") + attribute.key;
    const auto batch_count = std::ranges::find_if(
        source_snapshot_commit.spans().front().attributes, [](const auto& field) {
            return field.key == "recode.dependency_index.source_file.semantic_insert_batches";
        });
    ASSERT_NE(batch_count, source_snapshot_commit.spans().front().attributes.end()) << captured_attribute_keys;
    const auto* batch_count_value = std::get_if<std::int64_t>(&batch_count->value);
    ASSERT_NE(batch_count_value, nullptr);
    EXPECT_EQ(*batch_count_value, 2)
        << "300 semantic edges should fit in two 166-row inserts under SQLite's 999-variable cap";

    const auto removed_entity_page = (*opened)->query_dependent_source_files(
        decompilation_index::SourceFileDependencyKind::entity,
        {decompilation_index::DependencyEntityKind::data_type, "type:used", {}}, {}, {}, 10U);
    ASSERT_TRUE(removed_entity_page) << (removed_entity_page ? "" : removed_entity_page.error().message);
    EXPECT_TRUE(removed_entity_page->source_files.empty());
    const auto new_include_page = (*opened)->query_dependent_source_files(
        decompilation_index::SourceFileDependencyKind::included_file, {},
        {"binding:new-types"}, {}, 10U);
    ASSERT_TRUE(new_include_page) << (new_include_page ? "" : new_include_page.error().message);
    ASSERT_EQ(new_include_page->source_files.size(), 1U);

    core::SourceMaterializedFile consumer;
    consumer.file_id = "layout:consumer";
    consumer.source_identity = {"layout:consumer"};
    consumer.relative_path = "consumer.h";
    consumer.file_kind = core::GeneratedSourceFileKind::header;
    consumer.generation = 1U;
    consumer.project_revision = 9U;
    consumer.content_digest = "sha256:consumer";
    consumer.dependency_coverage = core::SourceDependencyCoverage::complete;
    consumer.included_source_files = {header.source_identity};
    ASSERT_TRUE((*opened)->publish_source_file_snapshot(consumer));
    std::ranges::sort(*path_owners);
    const auto path_include_page = (*opened)->query_dependent_source_files(
        std::span<const core::SourceFileIdentity>{*path_owners}, {}, 10U);
    ASSERT_TRUE(path_include_page) << (path_include_page ? "" : path_include_page.error().message);
    EXPECT_EQ(path_include_page->source_files,
              (std::vector<core::SourceFileIdentity>{consumer.source_identity}));

    const auto preparation = (*opened)->prepare_source_file_publication(
        header.source_identity, "x-moved.h", 3U, 10U);
    ASSERT_TRUE(preparation) << (preparation ? "" : preparation.error().message);
    EXPECT_EQ(preparation->generation, 3U);
    ASSERT_TRUE(preparation->previous_relative_path.has_value());
    EXPECT_EQ(*preparation->previous_relative_path, "x.h");
    const auto pending_recovery_page = (*opened)->query_pending_source_files({}, 10U);
    ASSERT_TRUE(pending_recovery_page) << (pending_recovery_page ? "" : pending_recovery_page.error().message);
    EXPECT_EQ(pending_recovery_page->source_files,
              (std::vector<core::SourceFileIdentity>{header.source_identity}));
    source_index_summary = (*opened)->source_file_index_summary();
    ASSERT_TRUE(source_index_summary) << (source_index_summary ? "" : source_index_summary.error().message);
    EXPECT_EQ(source_index_summary->pending_files, 1U);
    EXPECT_EQ(source_index_summary->incomplete_files, 0U);
    const auto prior_generation = (*opened)->source_file_record(header.source_identity);
    ASSERT_TRUE(prior_generation) << (prior_generation ? "" : prior_generation.error().message);
    ASSERT_TRUE(prior_generation->has_value());
    EXPECT_EQ(prior_generation->value().relative_path, "x.h")
        << "The previous path remains authoritative until the new file generation commits";
    const auto pending_page = (*opened)->query_dependent_source_files(
        decompilation_index::SourceFileDependencyKind::entity,
        {decompilation_index::DependencyEntityKind::data_type, "type:other", {}}, {}, {}, 10U);
    ASSERT_TRUE(pending_page) << (pending_page ? "" : pending_page.error().message);
    EXPECT_EQ(pending_page->pending_source_files, 1U);
    EXPECT_EQ(pending_page->incomplete_source_files, 0U);
    const auto pending_include_page = (*opened)->query_dependent_source_files(
        decompilation_index::SourceFileDependencyKind::included_file, {}, header.source_identity, {}, 10U);
    ASSERT_TRUE(pending_include_page) << (pending_include_page ? "" : pending_include_page.error().message);
    ASSERT_EQ(pending_include_page->source_files, (std::vector<core::SourceFileIdentity>{consumer.source_identity}));

    header.relative_path = "x-moved.h";
    header.generation = 3U;
    header.project_revision = 10U;
    header.content_digest = "sha256:x2";
    ASSERT_TRUE((*opened)->publish_source_file_snapshot(header));
    const auto cleared_recovery_page = (*opened)->query_pending_source_files({}, 10U);
    ASSERT_TRUE(cleared_recovery_page) << (cleared_recovery_page ? "" : cleared_recovery_page.error().message);
    EXPECT_TRUE(cleared_recovery_page->source_files.empty());
    source_index_summary = (*opened)->source_file_index_summary();
    ASSERT_TRUE(source_index_summary) << (source_index_summary ? "" : source_index_summary.error().message);
    EXPECT_EQ(source_index_summary->pending_files, 0U);
    EXPECT_EQ(source_index_summary->incomplete_files, 0U);
    const auto moved_generation = (*opened)->source_file_record(header.source_identity);
    ASSERT_TRUE(moved_generation) << (moved_generation ? "" : moved_generation.error().message);
    ASSERT_TRUE(moved_generation->has_value());
    EXPECT_EQ(moved_generation->value().relative_path, "x-moved.h");
    const auto latest_source_revision = (*opened)->latest_source_file_project_revision();
    ASSERT_TRUE(latest_source_revision) << (latest_source_revision ? "" : latest_source_revision.error().message);
    EXPECT_EQ(*latest_source_revision, 10U);
    const auto latest_source_generation = (*opened)->latest_source_file_generation();
    ASSERT_TRUE(latest_source_generation)
        << (latest_source_generation ? "" : latest_source_generation.error().message);
    EXPECT_EQ(*latest_source_generation, 3U);
    const auto revision_plan = (*query_connection)->query_text_rows(
        "EXPLAIN QUERY PLAN SELECT project_revision FROM source_file_state WHERE project_id=? "
        "ORDER BY project_revision DESC LIMIT 1;",
        std::array<std::string, 1>{"project:source-file-index"});
    ASSERT_TRUE(revision_plan) << (revision_plan ? "" : revision_plan.error().message);
    std::string revision_plan_text;
    for (const auto& row : *revision_plan)
        for (const auto& cell : row)
            revision_plan_text.append(cell).push_back(' ');
    EXPECT_NE(revision_plan_text.find("source_file_state_project_revision"), std::string::npos);
    EXPECT_EQ(revision_plan_text.find("SCAN source_file_state"), std::string::npos);
    const auto generation_plan = (*query_connection)->query_text_rows(
        "EXPLAIN QUERY PLAN SELECT generation FROM source_file_state WHERE project_id=? "
        "ORDER BY generation DESC LIMIT 1;",
        std::array<std::string, 1>{"project:source-file-index"});
    ASSERT_TRUE(generation_plan) << (generation_plan ? "" : generation_plan.error().message);
    std::string generation_plan_text;
    for (const auto& row : *generation_plan)
        for (const auto& cell : row)
            generation_plan_text.append(cell).push_back(' ');
    EXPECT_NE(generation_plan_text.find("source_file_state_generation"), std::string::npos);
    EXPECT_EQ(generation_plan_text.find("SCAN source_file_state"), std::string::npos);
    const auto moved_include_page = (*opened)->query_dependent_source_files(
        decompilation_index::SourceFileDependencyKind::included_file, {}, header.source_identity, {}, 10U);
    ASSERT_TRUE(moved_include_page) << (moved_include_page ? "" : moved_include_page.error().message);
    ASSERT_EQ(moved_include_page->source_files, (std::vector<core::SourceFileIdentity>{consumer.source_identity}));

    ASSERT_TRUE((*opened)->remove_source_file(header.source_identity));
    const auto removed_include_page = (*opened)->query_dependent_source_files(
        decompilation_index::SourceFileDependencyKind::included_file, {},
        {"binding:new-types"}, {}, 10U);
    ASSERT_TRUE(removed_include_page) << (removed_include_page ? "" : removed_include_page.error().message);
    EXPECT_TRUE(removed_include_page->source_files.empty());
    EXPECT_EQ(removed_include_page->pending_source_files, 0U);
    EXPECT_EQ(removed_include_page->incomplete_source_files, 0U);
    const auto inbound_include_after_owner_removal = (*opened)->query_dependent_source_files(
        decompilation_index::SourceFileDependencyKind::included_file, {}, header.source_identity, {}, 10U);
    ASSERT_TRUE(inbound_include_after_owner_removal)
        << (inbound_include_after_owner_removal ? "" : inbound_include_after_owner_removal.error().message);
    ASSERT_EQ(inbound_include_after_owner_removal->source_files,
              (std::vector<core::SourceFileIdentity>{consumer.source_identity}));
}

TEST(RuntimeDependencyIndex, FirstSourcePublicationSkipsPendingIndexRowUntilSnapshotCommit) {
    ScopedDependencyIndexDirectory directory{"source-file-first-publication"};
    auto opened = decompilation_index::SqliteDependencyIndex::open(
        directory.path() / "runtime.sqlite", "project:source-file-first-publication");
    ASSERT_TRUE(opened) << (opened ? "" : opened.error().message);

    const core::SourceFileIdentity identity{"layout:first-file"};
    const auto preparation = (*opened)->prepare_source_file_publication(identity, "first.cpp", 7U, 42U);
    ASSERT_TRUE(preparation) << (preparation ? "" : preparation.error().message);
    EXPECT_EQ(preparation->generation, 7U);
    EXPECT_FALSE(preparation->previous_relative_path.has_value());

    const auto absent_record = (*opened)->source_file_record(identity);
    ASSERT_TRUE(absent_record) << (absent_record ? "" : absent_record.error().message);
    EXPECT_FALSE(absent_record->has_value());
    const auto pending_page = (*opened)->query_pending_source_files({}, 10U);
    ASSERT_TRUE(pending_page) << (pending_page ? "" : pending_page.error().message);
    EXPECT_TRUE(pending_page->source_files.empty());
    auto summary = (*opened)->source_file_index_summary();
    ASSERT_TRUE(summary) << (summary ? "" : summary.error().message);
    EXPECT_EQ(summary->pending_files, 0U);

    core::SourceMaterializedFile file;
    file.file_id = identity.id;
    file.source_identity = identity;
    file.relative_path = "first.cpp";
    file.file_kind = core::GeneratedSourceFileKind::implementation;
    file.generation = preparation->generation;
    file.project_revision = 42U;
    file.content_digest = "sha256:first";
    file.dependency_coverage = core::SourceDependencyCoverage::complete;
    ASSERT_TRUE((*opened)->publish_source_file_snapshot(file));

    const auto published_record = (*opened)->source_file_record(identity);
    ASSERT_TRUE(published_record) << (published_record ? "" : published_record.error().message);
    ASSERT_TRUE(published_record->has_value());
    EXPECT_EQ(published_record->value().relative_path, "first.cpp");
    EXPECT_EQ(published_record->value().generation, 7U);
    summary = (*opened)->source_file_index_summary();
    ASSERT_TRUE(summary) << (summary ? "" : summary.error().message);
    EXPECT_EQ(summary->pending_files, 0U);
    EXPECT_EQ(summary->incomplete_files, 0U);
}

/// Reuses an unchanged bounded edge set when a large generated file changes rendered bytes.
TEST(RuntimeDependencyIndex, MasmSectionPartsUseUnifiedSourceFileEntityEdgesAndMetadata) {
    ScopedDependencyIndexDirectory directory{"masm-section-source-index"};
    auto opened = decompilation_index::SqliteDependencyIndex::open(
        directory.path() / "runtime.sqlite", "project:masm-section-source-index");
    ASSERT_TRUE(opened) << (opened ? "" : opened.error().message);

    core::SourceMaterializedFile part;
    part.file_id = "masm-data-section-part-v1:fixture:1";
    part.source_identity = {part.file_id};
    part.relative_path = "asm/rdata.asm";
    part.file_kind = core::GeneratedSourceFileKind::implementation;
    part.generation = 1U;
    part.project_revision = 17U;
    part.content_digest = "sha256:masm-part";
    part.dependency_coverage = core::SourceDependencyCoverage::complete;
    part.dependencies = {
        {core::SourceDependencyEntityKind::memory_region, "region:rdata", {}},
        {core::SourceDependencyEntityKind::global_symbol, "global:config", {}},
        {core::SourceDependencyEntityKind::data_type, "type:config", {}},
        {core::SourceDependencyEntityKind::function, "function:read_config", {}},
    };
    part.artifact_metadata = core::SourceFileArtifactMetadata{
        "masm_data_section_part", "region:rdata", "rdata", "ram", 0x4000U, 0U, 0x1800U, 1U, 2U};
    ASSERT_TRUE((*opened)->publish_source_file_snapshot(part));

    const auto global_page = (*opened)->query_dependent_source_files(
        decompilation_index::SourceFileDependencyKind::entity,
        {decompilation_index::DependencyEntityKind::global_symbol, "global:config", {}}, {}, {}, 10U);
    ASSERT_TRUE(global_page) << (global_page ? "" : global_page.error().message);
    EXPECT_EQ(global_page->source_files, (std::vector<core::SourceFileIdentity>{part.source_identity}));
    const auto type_page = (*opened)->query_dependent_source_files(
        decompilation_index::SourceFileDependencyKind::entity,
        {decompilation_index::DependencyEntityKind::data_type, "type:config", {}}, {}, {}, 10U);
    ASSERT_TRUE(type_page) << (type_page ? "" : type_page.error().message);
    EXPECT_EQ(type_page->source_files, (std::vector<core::SourceFileIdentity>{part.source_identity}));
    const auto function_page = (*opened)->query_dependent_source_files(
        decompilation_index::SourceFileDependencyKind::entity,
        {decompilation_index::DependencyEntityKind::function, "function:read_config", {}}, {}, {}, 10U);
    ASSERT_TRUE(function_page) << (function_page ? "" : function_page.error().message);
    EXPECT_EQ(function_page->source_files, (std::vector<core::SourceFileIdentity>{part.source_identity}));

    const std::array<core::SourceFileIdentity, 1U> requested{part.source_identity};
    const auto records = (*opened)->source_file_records_if_present(requested);
    ASSERT_TRUE(records) << (records ? "" : records.error().message);
    ASSERT_EQ(records->size(), 1U);
    ASSERT_TRUE(records->front().artifact_metadata.has_value());
    EXPECT_EQ(records->front().relative_path, "asm/rdata.asm");
    EXPECT_EQ(records->front().artifact_metadata->owner_id, "region:rdata");
    EXPECT_EQ(records->front().artifact_metadata->range_begin_offset, 0U);
    EXPECT_EQ(records->front().artifact_metadata->range_end_offset, 0x1800U);
    EXPECT_EQ(records->front().artifact_metadata->part_index, 1U);
    EXPECT_EQ(records->front().artifact_metadata->part_count, 2U);

    const auto first_part_owners = (*opened)->source_file_identities_by_path("asm/rdata.asm");
    ASSERT_TRUE(first_part_owners) << (first_part_owners ? "" : first_part_owners.error().message);
    EXPECT_EQ(*first_part_owners, (std::vector<core::SourceFileIdentity>{part.source_identity}));

    auto later_part = part;
    later_part.file_id = "masm-data-section-part-v1:fixture:2";
    later_part.source_identity = {later_part.file_id};
    later_part.relative_path = "asm/rdata_part_2.inc";
    later_part.generation = 1U;
    later_part.artifact_metadata = core::SourceFileArtifactMetadata{
        "masm_data_section_part", "region:rdata", "rdata", "ram", 0x4000U, 0x1800U, 0x2000U, 2U, 2U};
    ASSERT_TRUE((*opened)->publish_source_file_snapshot(later_part));
    const std::array<std::string, 2U> selected_paths{"asm/rdata.asm", "asm/rdata_part_2.inc"};
    const auto selected_records = (*opened)->source_file_records_by_paths(selected_paths);
    ASSERT_TRUE(selected_records) << (selected_records ? "" : selected_records.error().message);
    ASSERT_EQ(selected_records->size(), 2U);
    EXPECT_EQ((*selected_records)[0].relative_path, "asm/rdata.asm");
    EXPECT_EQ((*selected_records)[1].relative_path, "asm/rdata_part_2.inc");
    EXPECT_EQ((*selected_records)[1].identity, later_part.source_identity);
    auto query_connection = storage::SqliteConnection::open(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(query_connection) << (query_connection ? "" : query_connection.error().message);
    const std::array<std::string, 4U> path_plan_parameters{
        "asm/rdata.asm", "asm/rdata_part_2.inc", "project:masm-section-source-index", "501"};
    const auto path_plan = (*query_connection)->query_text_rows(
        "EXPLAIN QUERY PLAN WITH requested(relative_path) AS (VALUES (?),(?)) "
        "SELECT s.source_id,s.relative_path FROM source_file_state AS s JOIN requested AS r "
        "ON r.relative_path=s.relative_path WHERE s.project_id=? ORDER BY s.relative_path,s.source_id LIMIT ?;",
        path_plan_parameters);
    ASSERT_TRUE(path_plan) << (path_plan ? "" : path_plan.error().message);
    std::string path_plan_text;
    for (const auto& row : *path_plan)
        for (const auto& cell : row)
            path_plan_text.append(cell).push_back(' ');
    EXPECT_NE(path_plan_text.find("source_file_state_path_lookup"), std::string::npos);
    EXPECT_EQ(path_plan_text.find("SCAN source_file_state"), std::string::npos);
    const auto stale_parts = (*opened)->source_file_records_for_artifact_owner_after_part("region:rdata", 1U);
    ASSERT_TRUE(stale_parts) << (stale_parts ? "" : stale_parts.error().message);
    ASSERT_EQ(stale_parts->size(), 1U);
    EXPECT_EQ(stale_parts->front().identity, later_part.source_identity);
    ASSERT_TRUE((*opened)->remove_source_files(
        std::span<const core::SourceFileIdentity>{&stale_parts->front().identity, 1U}));
    const auto remaining_stale_parts = (*opened)->source_file_records_for_artifact_owner_after_part("region:rdata", 1U);
    ASSERT_TRUE(remaining_stale_parts)
        << (remaining_stale_parts ? "" : remaining_stale_parts.error().message);
    EXPECT_TRUE(remaining_stale_parts->empty());

    const std::array<std::string, 3> artifact_owner_plan_parameters{"project:masm-section-source-index",
                                                                    "region:rdata", "1"};
    const auto artifact_owner_plan = (*query_connection)->query_text_rows(
        "EXPLAIN QUERY PLAN SELECT source_id FROM source_file_state "
        "INDEXED BY source_file_state_artifact_owner_parts WHERE project_id=? AND artifact_owner_id<>'' "
        "AND artifact_owner_id=? AND artifact_part_index>? ORDER BY artifact_part_index,source_id LIMIT 16385;",
        artifact_owner_plan_parameters);
    ASSERT_TRUE(artifact_owner_plan) << (artifact_owner_plan ? "" : artifact_owner_plan.error().message);
    std::string artifact_owner_plan_text;
    for (const auto& row : *artifact_owner_plan)
        for (const auto& cell : row)
            artifact_owner_plan_text.append(cell).push_back(' ');
    EXPECT_NE(artifact_owner_plan_text.find("source_file_state_artifact_owner_parts"), std::string::npos);
    EXPECT_EQ(artifact_owner_plan_text.find("SCAN source_file_state"), std::string::npos);
}

TEST(RuntimeDependencyIndex, ReusesUnchangedLargeSourceFileDependencyEdges) {
    ScopedDependencyIndexDirectory directory{"source-file-edge-reuse"};
    auto opened = decompilation_index::SqliteDependencyIndex::open(directory.path() / "runtime.sqlite",
                                                                    "project:source-file-edge-reuse");
    ASSERT_TRUE(opened) << (opened ? "" : opened.error().message);
    auto query_connection = storage::SqliteConnection::open(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(query_connection) << (query_connection ? "" : query_connection.error().message);
    const std::array<std::string, 2> edge_query_parameters{
        "project:source-file-edge-reuse", "layout:large-header"};
    const auto edge_query_plan = (*query_connection)->query_text_rows(
        "EXPLAIN QUERY PLAN SELECT edge_kind,entity_kind,entity_id,facet,target_source_id "
        "FROM source_file_dependencies INDEXED BY source_file_dependencies_forward "
        "WHERE project_id=? AND source_id=? AND edge_kind<>'included_file' "
        "ORDER BY edge_kind,entity_kind,entity_id,facet,target_source_id;",
        edge_query_parameters);
    ASSERT_TRUE(edge_query_plan) << (edge_query_plan ? "" : edge_query_plan.error().message);
    std::string edge_query_plan_text;
    for (const auto& row : *edge_query_plan)
        for (const auto& cell : row)
            edge_query_plan_text.append(cell).push_back(' ');
    EXPECT_NE(edge_query_plan_text.find("source_file_dependencies_forward"), std::string::npos);
    EXPECT_EQ(edge_query_plan_text.find("USE TEMP B-TREE"), std::string::npos);

    core::SourceMaterializedFile header;
    header.file_id = "layout:large-header";
    header.source_identity = {"layout:large-header"};
    header.relative_path = "large.h";
    header.file_kind = core::GeneratedSourceFileKind::header;
    header.generation = 1U;
    header.project_revision = 1U;
    header.content_digest = "sha256:large-header-v1";
    header.dependency_coverage = core::SourceDependencyCoverage::complete;
    header.included_source_files = {{"binding:stable"}};
    header.dependencies.reserve(1024U);
    for (std::size_t index{}; index < 1024U; ++index)
        header.dependencies.push_back({core::SourceDependencyEntityKind::data_type,
                                       "type:large-" + std::to_string(index), {}});
    ASSERT_TRUE((*opened)->publish_source_file_snapshot(header));

    header.generation = 2U;
    header.project_revision = 2U;
    header.content_digest = "sha256:large-header-v2";
    telemetry::SpanCaptureScope reused_snapshot{"dependency_index.source_file.snapshot_commit"};
    ASSERT_TRUE((*opened)->publish_source_file_snapshot(header));
    ASSERT_EQ(reused_snapshot.spans().size(), 1U);
    const auto& reused_attributes = reused_snapshot.spans().front().attributes;
    const auto reused_field = std::ranges::find_if(reused_attributes, [](const auto& field) {
        return field.key == "recode.dependency_index.source_file.edges_reused";
    });
    ASSERT_NE(reused_field, reused_attributes.end());
    const auto* reused_value = std::get_if<bool>(&reused_field->value);
    ASSERT_NE(reused_value, nullptr);
    EXPECT_TRUE(*reused_value);
    const auto reused_insert_batches = std::ranges::find_if(reused_attributes, [](const auto& field) {
        return field.key == "recode.dependency_index.source_file.semantic_insert_batches";
    });
    ASSERT_NE(reused_insert_batches, reused_attributes.end());
    const auto* reused_batch_count = std::get_if<std::int64_t>(&reused_insert_batches->value);
    ASSERT_NE(reused_batch_count, nullptr);
    EXPECT_EQ(*reused_batch_count, 0);

    const auto retained_edge = (*opened)->query_dependent_source_files(
        decompilation_index::SourceFileDependencyKind::entity,
        {decompilation_index::DependencyEntityKind::data_type, "type:large-0", {}}, {}, {}, 10U);
    ASSERT_TRUE(retained_edge) << (retained_edge ? "" : retained_edge.error().message);
    EXPECT_EQ(retained_edge->source_files,
              (std::vector<core::SourceFileIdentity>{header.source_identity}));
    const auto retained_include = (*opened)->query_dependent_source_files(
        decompilation_index::SourceFileDependencyKind::included_file, {},
        {"binding:stable"}, {}, 10U);
    ASSERT_TRUE(retained_include) << (retained_include ? "" : retained_include.error().message);
    EXPECT_EQ(retained_include->source_files,
              (std::vector<core::SourceFileIdentity>{header.source_identity}));
    const auto updated_record = (*opened)->source_file_record(header.source_identity);
    ASSERT_TRUE(updated_record) << (updated_record ? "" : updated_record.error().message);
    ASSERT_TRUE(updated_record->has_value());
    EXPECT_EQ(updated_record->value().content_digest, "sha256:large-header-v2");

    header.generation = 3U;
    header.project_revision = 3U;
    header.content_digest = "sha256:large-header-v3";
    header.dependencies.front().entity_id = "type:replacement";
    telemetry::SpanCaptureScope changed_snapshot{"dependency_index.source_file.snapshot_commit"};
    ASSERT_TRUE((*opened)->publish_source_file_snapshot(header));
    ASSERT_EQ(changed_snapshot.spans().size(), 1U);
    const auto& changed_attributes = changed_snapshot.spans().front().attributes;
    const auto changed_reuse_field = std::ranges::find_if(changed_attributes, [](const auto& field) {
        return field.key == "recode.dependency_index.source_file.edges_reused";
    });
    ASSERT_NE(changed_reuse_field, changed_attributes.end());
    const auto* changed_reused_value = std::get_if<bool>(&changed_reuse_field->value);
    ASSERT_NE(changed_reused_value, nullptr);
    EXPECT_FALSE(*changed_reused_value);
    const auto replaced_old_edge = (*opened)->query_dependent_source_files(
        decompilation_index::SourceFileDependencyKind::entity,
        {decompilation_index::DependencyEntityKind::data_type, "type:large-0", {}}, {}, {}, 10U);
    ASSERT_TRUE(replaced_old_edge) << (replaced_old_edge ? "" : replaced_old_edge.error().message);
    EXPECT_TRUE(replaced_old_edge->source_files.empty());
    const auto replaced_new_edge = (*opened)->query_dependent_source_files(
        decompilation_index::SourceFileDependencyKind::entity,
        {decompilation_index::DependencyEntityKind::data_type, "type:replacement", {}}, {}, {}, 10U);
    ASSERT_TRUE(replaced_new_edge) << (replaced_new_edge ? "" : replaced_new_edge.error().message);
    EXPECT_EQ(replaced_new_edge->source_files,
              (std::vector<core::SourceFileIdentity>{header.source_identity}));
}

TEST(RuntimeDependencyIndex, ReusesUnchangedSmallSourceFileDependencyEdges) {
    ScopedDependencyIndexDirectory directory{"source-file-small-edge-reuse"};
    auto opened = decompilation_index::SqliteDependencyIndex::open(
        directory.path() / "runtime.sqlite", "project:source-file-small-edge-reuse");
    ASSERT_TRUE(opened) << (opened ? "" : opened.error().message);
    auto query_connection = storage::SqliteConnection::open_readonly(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(query_connection) << (query_connection ? "" : query_connection.error().message);
    const std::array<std::string, 3> edge_query_parameters{
        "project:source-file-small-edge-reuse", "layout:small-file", "257"};
    const auto edge_query_plan = (*query_connection)->query_text_rows(
        "EXPLAIN QUERY PLAN SELECT edge_kind,entity_kind,entity_id,facet,target_source_id "
        "FROM source_file_dependencies INDEXED BY source_file_dependencies_forward "
        "WHERE project_id=? AND source_id=? "
        "ORDER BY edge_kind,entity_kind,entity_id,facet,target_source_id LIMIT ?;",
        edge_query_parameters);
    ASSERT_TRUE(edge_query_plan) << (edge_query_plan ? "" : edge_query_plan.error().message);
    std::string edge_query_plan_text;
    for (const auto& row : *edge_query_plan)
        for (const auto& cell : row)
            edge_query_plan_text.append(cell).push_back(' ');
    EXPECT_NE(edge_query_plan_text.find("source_file_dependencies_forward"), std::string::npos);
    EXPECT_EQ(edge_query_plan_text.find("USE TEMP B-TREE"), std::string::npos);

    core::SourceMaterializedFile file;
    file.file_id = "layout:small-file";
    file.source_identity = {"layout:small-file"};
    file.relative_path = "small.cpp";
    file.file_kind = core::GeneratedSourceFileKind::implementation;
    file.generation = 1U;
    file.project_revision = 1U;
    file.content_digest = "sha256:small-v1";
    file.dependency_coverage = core::SourceDependencyCoverage::complete;
    for (std::size_t index{}; index < 12U; ++index)
        file.dependencies.push_back({core::SourceDependencyEntityKind::function,
                                     "function:small-" + std::to_string(index), {}});
    file.included_source_files = {{"binding:small-a"}, {"binding:small-b"}};
    ASSERT_TRUE((*opened)->publish_source_file_snapshot(file));

    file.generation = 2U;
    file.project_revision = 2U;
    file.content_digest = "sha256:small-v2";
    telemetry::SpanCaptureScope reused_snapshot{"dependency_index.source_file.snapshot_commit"};
    ASSERT_TRUE((*opened)->publish_source_file_snapshot(file));
    ASSERT_EQ(reused_snapshot.spans().size(), 1U);
    const auto reused_field = std::ranges::find_if(reused_snapshot.spans().front().attributes,
                                                   [](const auto& field) {
                                                       return field.key ==
                                                              "recode.dependency_index.source_file.edges_reused";
                                                   });
    ASSERT_NE(reused_field, reused_snapshot.spans().front().attributes.end());
    const auto* reused_value = std::get_if<bool>(&reused_field->value);
    ASSERT_NE(reused_value, nullptr);
    EXPECT_TRUE(*reused_value);
    const auto reused_insert_batches = std::ranges::find_if(
        reused_snapshot.spans().front().attributes, [](const auto& field) {
            return field.key == "recode.dependency_index.source_file.semantic_insert_batches";
        });
    ASSERT_NE(reused_insert_batches, reused_snapshot.spans().front().attributes.end());
    const auto* reused_batch_count = std::get_if<std::int64_t>(&reused_insert_batches->value);
    ASSERT_NE(reused_batch_count, nullptr);
    EXPECT_EQ(*reused_batch_count, 0);

    file.generation = 3U;
    file.project_revision = 3U;
    file.content_digest = "sha256:small-v3";
    file.dependencies.front().entity_id = "function:replacement";
    telemetry::SpanCaptureScope changed_snapshot{"dependency_index.source_file.snapshot_commit"};
    ASSERT_TRUE((*opened)->publish_source_file_snapshot(file));
    ASSERT_EQ(changed_snapshot.spans().size(), 1U);
    const auto changed_field = std::ranges::find_if(changed_snapshot.spans().front().attributes,
                                                    [](const auto& field) {
                                                        return field.key ==
                                                               "recode.dependency_index.source_file.edges_reused";
                                                    });
    ASSERT_NE(changed_field, changed_snapshot.spans().front().attributes.end());
    const auto* changed_value = std::get_if<bool>(&changed_field->value);
    ASSERT_NE(changed_value, nullptr);
    EXPECT_FALSE(*changed_value);

    const auto old_edge = (*opened)->query_dependent_source_files(
        decompilation_index::SourceFileDependencyKind::entity,
        {decompilation_index::DependencyEntityKind::function, "function:small-0", {}}, {}, {}, 10U);
    ASSERT_TRUE(old_edge) << (old_edge ? "" : old_edge.error().message);
    EXPECT_TRUE(old_edge->source_files.empty());
    const auto replacement_edge = (*opened)->query_dependent_source_files(
        decompilation_index::SourceFileDependencyKind::entity,
        {decompilation_index::DependencyEntityKind::function, "function:replacement", {}}, {}, {}, 10U);
    ASSERT_TRUE(replacement_edge) << (replacement_edge ? "" : replacement_edge.error().message);
    EXPECT_EQ(replacement_edge->source_files,
              (std::vector<core::SourceFileIdentity>{file.source_identity}));
}

/// Measures a selective source-file reverse lookup over 40,000 distinct types and 1,000 dependents.
TEST(RuntimeDependencyIndex, SourceFileReverseLookupPagesFortyThousandTypesWithoutProjectScan) {
    ScopedDependencyIndexDirectory directory{"source-file-index-scale"};
    auto opened = decompilation_index::SqliteDependencyIndex::open(directory.path() / "runtime.sqlite",
                                                                    "project:source-file-index-scale");
    ASSERT_TRUE(opened) << (opened ? "" : opened.error().message);
    auto writer = storage::SqliteConnection::open(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(writer) << (writer ? "" : writer.error().message);
    ASSERT_TRUE((*writer)->execute(
        "WITH RECURSIVE files(i) AS (VALUES(0) UNION ALL SELECT i+1 FROM files WHERE i<999), "
        "slots(j) AS (VALUES(0) UNION ALL SELECT j+1 FROM slots WHERE j<39) "
        "INSERT INTO source_file_dependencies(project_id,source_id,edge_kind,entity_kind,entity_id,facet,target_source_id) "
        "SELECT 'project:source-file-index-scale',printf('layout:%04d',i),'entity','data_type',"
        "printf('type:%04d:%02d',i,j),'','' FROM files CROSS JOIN slots "
        "UNION ALL SELECT 'project:source-file-index-scale',printf('layout:%04d',i),'entity',"
        "'data_type','type:hot','','' FROM files;"));

    const auto lookup_started = std::chrono::steady_clock::now();
    const auto first_page = (*opened)->query_dependent_source_files(
        decompilation_index::SourceFileDependencyKind::entity,
        {decompilation_index::DependencyEntityKind::data_type, "type:hot", {}}, {}, {}, 500U);
    ASSERT_TRUE(first_page) << (first_page ? "" : first_page.error().message);
    ASSERT_EQ(first_page->source_files.size(), 500U);
    ASSERT_TRUE(first_page->next_cursor.has_value());
    const auto second_page = (*opened)->query_dependent_source_files(
        decompilation_index::SourceFileDependencyKind::entity,
        {decompilation_index::DependencyEntityKind::data_type, "type:hot", {}}, {},
        *first_page->next_cursor, 500U);
    ASSERT_TRUE(second_page) << (second_page ? "" : second_page.error().message);
    EXPECT_EQ(second_page->source_files.size(), 500U);
    EXPECT_FALSE(second_page->next_cursor.has_value());
    const auto lookup_elapsed = std::chrono::steady_clock::now() - lookup_started;
    EXPECT_LT(lookup_elapsed, std::chrono::seconds{1})
        << "Two indexed pages for 1,000 dependent files exceeded the one-second service target";
}

TEST(RuntimeGeneratedSourceFilePublisher, PublishesReadOnlyAndSkipsIdenticalBytes) {
    ScopedGeneratedFileDirectory directory{"publish"};
    const auto path = directory.path() / "recode" / "functions" / "sample.cpp";

    const auto first = source_materialization::GeneratedSourceFilePublisher::publish(
        path, "int sample() { return 7; }\n");
    ASSERT_TRUE(first) << (first ? "" : first.error().message);
    EXPECT_TRUE(*first);
    EXPECT_TRUE(std::filesystem::is_regular_file(path));

    constexpr auto writable = std::filesystem::perms::owner_write | std::filesystem::perms::group_write |
                              std::filesystem::perms::others_write;
    EXPECT_EQ(std::filesystem::status(path).permissions() & writable, std::filesystem::perms::none);

    const auto unchanged = source_materialization::GeneratedSourceFilePublisher::publish(
        path, "int sample() { return 7; }\n");
    ASSERT_TRUE(unchanged) << (unchanged ? "" : unchanged.error().message);
    EXPECT_FALSE(*unchanged);

    const auto replacement = source_materialization::GeneratedSourceFilePublisher::publish(
        path, "int sample() { return 8; }\n");
    ASSERT_TRUE(replacement) << (replacement ? "" : replacement.error().message);
    EXPECT_TRUE(*replacement);
    std::ifstream input(path, std::ios::binary);
    const std::string contents{std::istreambuf_iterator<char>{input}, std::istreambuf_iterator<char>{}};
    EXPECT_EQ(contents, "int sample() { return 8; }\n");
    EXPECT_FALSE(std::filesystem::exists(path.string() + ".tmp"));
}

TEST(RuntimeGeneratedSourceFileReader, ReadsOnlyRegularFilesWithinTheExplicitBudget) {
    ScopedDependencyIndexDirectory directory{"source-file-reader"};
    const auto path = directory.path() / "generated" / "source.cpp";
    ASSERT_TRUE(source_materialization::GeneratedSourceFilePublisher::publish(path, "int selected();\n"));

    const auto inspected = source_materialization::GeneratedSourceFileReader::inspect_bounded(path, 64U);
    ASSERT_TRUE(inspected);
    ASSERT_TRUE(inspected->has_value());
    EXPECT_EQ(**inspected, std::filesystem::file_size(path));

    const auto read = source_materialization::GeneratedSourceFileReader::read_bounded(path, 64U);
    ASSERT_TRUE(read);
    ASSERT_TRUE(read->has_value());
    EXPECT_EQ(**read, "int selected();\n");

    std::string streamed;
    const auto scanned = source_materialization::GeneratedSourceFileReader::scan_bounded(
        path, 64U, [&](std::istream& input) {
            streamed.assign(std::istreambuf_iterator<char>{input}, std::istreambuf_iterator<char>{});
        });
    ASSERT_TRUE(scanned);
    ASSERT_TRUE(*scanned);
    EXPECT_EQ(streamed, "int selected();\n");

    const auto over_budget_scan = source_materialization::GeneratedSourceFileReader::scan_bounded(
        path, 4U, [](std::istream&) {});
    ASSERT_FALSE(over_budget_scan);
    EXPECT_EQ(over_budget_scan.error().code, core::DiagnosticCode::resource_unavailable);

    const auto over_budget = source_materialization::GeneratedSourceFileReader::read_bounded(path, 4U);
    ASSERT_FALSE(over_budget);
    EXPECT_EQ(over_budget.error().code, core::DiagnosticCode::resource_unavailable);

    const auto over_budget_inspection = source_materialization::GeneratedSourceFileReader::inspect_bounded(path, 4U);
    ASSERT_FALSE(over_budget_inspection);
    EXPECT_EQ(over_budget_inspection.error().code, core::DiagnosticCode::resource_unavailable);

    const auto directory_inspection =
        source_materialization::GeneratedSourceFileReader::inspect_bounded(directory.path(), 64U);
    ASSERT_FALSE(directory_inspection);
    EXPECT_EQ(directory_inspection.error().code, core::DiagnosticCode::io_failure);

    const auto directory_read =
        source_materialization::GeneratedSourceFileReader::read_bounded(directory.path(), 64U);
    ASSERT_FALSE(directory_read);
    EXPECT_EQ(directory_read.error().code, core::DiagnosticCode::io_failure);

    std::error_code symlink_error;
    const auto symlink_path = path.parent_path() / "source-link.cpp";
    std::filesystem::create_symlink(path, symlink_path, symlink_error);
    if (!symlink_error) {
        const auto inspected_symlink =
            source_materialization::GeneratedSourceFileReader::inspect_bounded(symlink_path, 64U);
        ASSERT_FALSE(inspected_symlink);
        EXPECT_EQ(inspected_symlink.error().code, core::DiagnosticCode::io_failure);

        const auto symlink = source_materialization::GeneratedSourceFileReader::read_bounded(symlink_path, 64U);
        ASSERT_FALSE(symlink);
        EXPECT_EQ(symlink.error().code, core::DiagnosticCode::io_failure);
    }

    const auto missing = source_materialization::GeneratedSourceFileReader::read_bounded(
        directory.path() / "missing.cpp", 64U);
    ASSERT_TRUE(missing);
    EXPECT_FALSE(missing->has_value());

    const auto missing_inspection = source_materialization::GeneratedSourceFileReader::inspect_bounded(
        directory.path() / "missing.cpp", 64U);
    ASSERT_TRUE(missing_inspection);
    EXPECT_FALSE(missing_inspection->has_value());

    const auto missing_scan = source_materialization::GeneratedSourceFileReader::scan_bounded(
        directory.path() / "missing.cpp", 64U, [](std::istream&) {});
    ASSERT_TRUE(missing_scan);
    EXPECT_FALSE(*missing_scan);
}

TEST(RuntimeGeneratedSourceFilePublisher, AbortedStreamPreservesCurrentGeneration) {
    ScopedGeneratedFileDirectory directory{"abort"};
    const auto path = directory.path() / "recode" / "asm" / "sample.asm";
    const auto first = source_materialization::GeneratedSourceFilePublisher::publish(path, "old generation\n");
    ASSERT_TRUE(first) << (first ? "" : first.error().message);

    const auto aborted = source_materialization::GeneratedSourceFilePublisher::publish_stream(
        path, [](std::ostream& output) {
            output << "partial next generation";
            throw std::runtime_error{"injected renderer failure"};
        });
    EXPECT_FALSE(aborted);

    std::ifstream input(path, std::ios::binary);
    const std::string contents{std::istreambuf_iterator<char>{input}, std::istreambuf_iterator<char>{}};
    EXPECT_EQ(contents, "old generation\n");
    EXPECT_FALSE(std::filesystem::exists(path.string() + ".tmp"));
}

TEST(RuntimeProjectGeneratedArtifactProvider, PublishesStreamsOnlyBelowManagedRecodeRoot) {
    ScopedGeneratedFileDirectory directory{"project-artifact-provider"};
    source_materialization::ProjectGeneratedArtifactProvider provider{directory.path()};

    const auto published = provider.publish_stream("asm/data/.rdata.asm", [](std::ostream& output) {
        output << "PUBLIC _image_data\n_image_data LABEL BYTE\n";
    });
    ASSERT_TRUE(published) << (published ? "" : published.error().message);
    EXPECT_TRUE(*published);
    const auto target = directory.path() / "recode" / "asm" / "data" / ".rdata.asm";
    ASSERT_TRUE(std::filesystem::is_regular_file(target));
    std::ifstream input(target, std::ios::binary);
    const std::string contents{std::istreambuf_iterator<char>{input}, std::istreambuf_iterator<char>{}};
    EXPECT_EQ(contents, "PUBLIC _image_data\n_image_data LABEL BYTE\n");
    input.close();

    const auto removed = provider.remove("asm/data/.rdata.asm");
    ASSERT_TRUE(removed) << (removed ? "" : removed.error().message);
    EXPECT_TRUE(*removed);
    const auto removed_again = provider.remove("asm/data/.rdata.asm");
    ASSERT_TRUE(removed_again) << (removed_again ? "" : removed_again.error().message);
    EXPECT_FALSE(*removed_again);

    const auto traversal = provider.publish("../outside.asm", "must not escape\n");
    ASSERT_FALSE(traversal);
    EXPECT_EQ(traversal.error().code, core::DiagnosticCode::invalid_argument);
    EXPECT_FALSE(std::filesystem::exists(directory.path().parent_path() / "outside.asm"));
}

TEST(RuntimeProjectGeneratedArtifactProvider, InspectsOnlyContainedRegularGeneratedArtifacts) {
    ScopedGeneratedFileDirectory directory{"project-artifact-inspect"};
    source_materialization::ProjectGeneratedArtifactProvider provider{directory.path()};

    const auto missing = provider.regular_file_exists("functions/example.h");
    ASSERT_TRUE(missing) << (missing ? "" : missing.error().message);
    EXPECT_FALSE(*missing);

    ASSERT_TRUE(provider.publish("functions/example.h", "struct Example {};\n"));
    const auto present = provider.regular_file_exists("functions/example.h");
    ASSERT_TRUE(present) << (present ? "" : present.error().message);
    EXPECT_TRUE(*present);

    const auto inspected = provider.inspect_bounded("functions/example.h", 1024U);
    ASSERT_TRUE(inspected) << (inspected ? "" : inspected.error().message);
    ASSERT_TRUE(inspected->has_value());
    EXPECT_EQ(inspected->value(), std::string_view{"struct Example {};\n"}.size());
    const auto contents = provider.read_bounded("functions/example.h", 1024U);
    ASSERT_TRUE(contents) << (contents ? "" : contents.error().message);
    ASSERT_TRUE(contents->has_value());
    EXPECT_EQ(contents->value(), "struct Example {};\n");

    const auto traversal = provider.regular_file_exists("../outside.h");
    ASSERT_FALSE(traversal);
    EXPECT_EQ(traversal.error().code, core::DiagnosticCode::invalid_argument);
    const auto traversal_read = provider.read_bounded("../outside.h", 1024U);
    ASSERT_FALSE(traversal_read);
    EXPECT_EQ(traversal_read.error().code, core::DiagnosticCode::invalid_argument);
}

TEST(RuntimeProjectGeneratedArtifactProvider, RemovesStaleFilesThroughProjectRelativeDirectory) {
    ScopedGeneratedFileDirectory directory{"artifact-provider-reconcile"};
    source_materialization::ProjectGeneratedArtifactProvider provider{directory.path()};
    ASSERT_TRUE(provider.publish("functions/keep.cpp", "int keep();\n"));
    ASSERT_TRUE(provider.publish("functions/stale.cpp", "int stale();\n"));
    ASSERT_TRUE(provider.publish("functions/build/user.cpp", "int user();\n"));

    constexpr std::array<std::string_view, 1U> extensions{".cpp"};
    constexpr std::array<std::string_view, 1U> excluded_directories{"build"};
    const std::set<std::string> active_paths{"functions/keep.cpp"};
    const auto removed = provider.remove_stale_files("functions", extensions, active_paths, true,
                                                     excluded_directories);
    ASSERT_TRUE(removed) << (removed ? "" : removed.error().message);
    ASSERT_EQ(removed->size(), 1U);
    EXPECT_EQ(removed->front(), "functions/stale.cpp");
    EXPECT_TRUE(std::filesystem::is_regular_file(directory.path() / "recode/functions/keep.cpp"));
    EXPECT_FALSE(std::filesystem::exists(directory.path() / "recode/functions/stale.cpp"));
    EXPECT_TRUE(std::filesystem::is_regular_file(directory.path() / "recode/functions/build/user.cpp"));

    const auto traversal = provider.remove_stale_files("../", extensions, active_paths, true,
                                                       excluded_directories);
    ASSERT_FALSE(traversal);
    EXPECT_EQ(traversal.error().code, core::DiagnosticCode::invalid_argument);

    ASSERT_TRUE(provider.ensure_directory("types/nested"));
    EXPECT_TRUE(std::filesystem::is_directory(directory.path() / "recode/types/nested"));
    const auto invalid_directory = provider.ensure_directory("../outside");
    ASSERT_FALSE(invalid_directory);
    EXPECT_EQ(invalid_directory.error().code, core::DiagnosticCode::invalid_argument);
}

TEST(RuntimeProjectGeneratedArtifactProvider, AppliesCallerOwnershipFilterDuringStaleCleanup) {
    ScopedGeneratedFileDirectory directory{"artifact-provider-filter"};
    source_materialization::ProjectGeneratedArtifactProvider provider{directory.path()};
    ASSERT_TRUE(provider.publish("globals/default.cpp", "int generated_default;\n"));
    ASSERT_TRUE(provider.publish("globals/custom.cpp", "int user_owned;\n"));

    constexpr std::array<std::string_view, 1U> extensions{".cpp"};
    const auto removed = provider.remove_stale_files(
        "globals", extensions, {}, true, {}, [](std::string_view relative_path) {
            return relative_path == "globals/default.cpp";
        });
    ASSERT_TRUE(removed) << (removed ? "" : removed.error().message);
    ASSERT_EQ(removed->size(), 1U);
    EXPECT_EQ(removed->front(), "globals/default.cpp");
    EXPECT_FALSE(std::filesystem::exists(directory.path() / "recode/globals/default.cpp"));
    EXPECT_TRUE(std::filesystem::is_regular_file(directory.path() / "recode/globals/custom.cpp"));
}

TEST(RuntimeProjectGeneratedArtifactProvider, RejectsSymlinkedArtifactDirectoriesAndLeaves) {
    ScopedGeneratedFileDirectory directory{"project-artifact-symlink"};
    source_materialization::ProjectGeneratedArtifactProvider provider{directory.path()};
    const auto managed_root = directory.path() / "recode";
    const auto outside_root = directory.path() / "outside";
    std::filesystem::create_directories(managed_root);
    std::filesystem::create_directories(outside_root);

    std::error_code symlink_error;
    std::filesystem::create_directory_symlink(outside_root, managed_root / "escaped", symlink_error);
    if (!symlink_error) {
        const auto escaped = provider.publish("escaped/outside.asm", "must not escape\n");
        ASSERT_FALSE(escaped);
        EXPECT_FALSE(std::filesystem::exists(outside_root / "outside.asm"));
        constexpr std::array<std::string_view, 1U> extensions{".asm"};
        const auto stale_cleanup = provider.remove_stale_files("escaped", extensions, {}, true);
        ASSERT_FALSE(stale_cleanup);
        EXPECT_EQ(stale_cleanup.error().code, core::DiagnosticCode::invalid_argument);
    }

    const auto ordinary_directory = managed_root / "asm";
    std::filesystem::create_directories(ordinary_directory);
    const auto outside_file = outside_root / "linked.asm";
    ASSERT_TRUE(source_materialization::GeneratedSourceFilePublisher::publish(outside_file, "user-owned\n"));
    symlink_error.clear();
    std::filesystem::create_symlink(outside_file, ordinary_directory / "linked.asm", symlink_error);
    if (!symlink_error) {
        const auto inspected_leaf = provider.regular_file_exists("asm/linked.asm");
        EXPECT_FALSE(inspected_leaf);
        const auto linked_leaf = provider.publish("asm/linked.asm", "must not overwrite user file\n");
        ASSERT_FALSE(linked_leaf);
        std::ifstream input(outside_file, std::ios::binary);
        const std::string contents{std::istreambuf_iterator<char>{input}, std::istreambuf_iterator<char>{}};
        EXPECT_EQ(contents, "user-owned\n");
    }
}

TEST(RuntimeGeneratedSourceFilePublisher, RemovesOnlyInactiveFilesWithinGeneratedRoot) {
    ScopedGeneratedFileDirectory directory{"reconcile"};
    const auto root = directory.path() / "recode";
    const auto active = root / "functions" / "keep.cpp";
    const auto stale = root / "functions" / "stale.cpp";
    const auto user_file = root / "functions" / "build" / "user.cpp";
    ASSERT_TRUE(source_materialization::GeneratedSourceFilePublisher::publish(active, "int keep();\n"));
    ASSERT_TRUE(source_materialization::GeneratedSourceFilePublisher::publish(stale, "int stale();\n"));
    ASSERT_TRUE(source_materialization::GeneratedSourceFilePublisher::publish(user_file, "int user();\n"));

    constexpr std::array<std::string_view, 1U> extensions{".cpp"};
    constexpr std::array<std::string_view, 1U> excluded_directories{"build"};
    const std::set<std::string> active_paths{"functions/keep.cpp"};
    const auto removed = source_materialization::GeneratedSourceFilePublisher::remove_stale_files(
        root, root / "functions", extensions, active_paths, true, excluded_directories);
    ASSERT_TRUE(removed) << (removed ? "" : removed.error().message);
    ASSERT_EQ(removed->size(), 1U);
    EXPECT_EQ(removed->front(), "functions/stale.cpp");
    EXPECT_TRUE(std::filesystem::is_regular_file(active));
    EXPECT_FALSE(std::filesystem::exists(stale));
    EXPECT_TRUE(std::filesystem::is_regular_file(user_file));

    const auto outside = source_materialization::GeneratedSourceFilePublisher::remove_stale_files(
        root, directory.path(), extensions, active_paths, true, excluded_directories);
    ASSERT_FALSE(outside);
    EXPECT_EQ(outside.error().code, core::DiagnosticCode::invalid_argument);
}

} // namespace recode::runtime::tests
