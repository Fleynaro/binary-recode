// Module purpose: Verifies transactional artifact publication, reverse dependency lookup, and lossless nested access
// path persistence against a private runtime SQLite sidecar.
module;

#include <gtest/gtest.h>

export module recode.runtime.tests.decompilation_index;

import recode.core;
import recode.runtime.decompilation_index.snapshot;
import recode.runtime.decompilation_index.index;
import recode.runtime.task_queue.sqlite_store;
import recode.runtime.storage.sqlite_connection;
import recode.observability.telemetry;
import std;

namespace recode::runtime::tests {
namespace decompilation_index = recode::runtime::decompilation_index;
namespace queue = recode::runtime::task_queue;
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

/// Verifies native publication and queue completion are atomic, then checks RPC projections survive a sidecar reopen.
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
                                            "function:consumer", R"({"schemaVersion":1})", "input:5", 6U, 10,
                                            std::nullopt};
    const auto queued_successor = (*queue)->enqueue_page(std::span{&successor, 1U});
    ASSERT_TRUE(queued_successor) << (queued_successor ? "" : queued_successor.error().message);
    const auto invalidated = (*index)->get_artifact("function:consumer", "input:5");
    ASSERT_TRUE(invalidated) << (invalidated ? "" : invalidated.error().message);
    EXPECT_FALSE(invalidated->has_value());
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
    ASSERT_TRUE((*index)->advance_backfill("worker:denominator", 200U, "function:consumer", true, 1U));
    ASSERT_TRUE((*index)->reconcile_coverage(5U));

    const std::array<std::string, 1> late_function{{"function:late"}};
    ASSERT_TRUE((*index)->mark_functions_pending(late_function));
    const auto after_insert = (*index)->backfill_progress();
    ASSERT_TRUE(after_insert) << (after_insert ? "" : after_insert.error().message);
    ASSERT_TRUE(after_insert->has_value());
    EXPECT_EQ(after_insert->value().total_functions, 2U);
    ASSERT_TRUE((*index)->reconcile_coverage(5U));
    const auto expanded_coverage = (*index)->coverage();
    ASSERT_TRUE(expanded_coverage) << (expanded_coverage ? "" : expanded_coverage.error().message);
    EXPECT_EQ(expanded_coverage->total_functions, 2U);

    ASSERT_TRUE((*index)->mark_function_removed("function:late"));
    const auto after_remove = (*index)->backfill_progress();
    ASSERT_TRUE(after_remove) << (after_remove ? "" : after_remove.error().message);
    ASSERT_TRUE(after_remove->has_value());
    EXPECT_EQ(after_remove->value().total_functions, 1U);
    ASSERT_TRUE((*index)->reconcile_coverage(5U));
    const auto contracted_coverage = (*index)->coverage();
    ASSERT_TRUE(contracted_coverage) << (contracted_coverage ? "" : contracted_coverage.error().message);
    EXPECT_EQ(contracted_coverage->total_functions, 1U);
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

/// Reuses an unchanged bounded edge set when a large generated file changes rendered bytes.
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

} // namespace recode::runtime::tests
