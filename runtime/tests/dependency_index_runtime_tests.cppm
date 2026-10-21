// Module purpose: Verifies transactional artifact publication, reverse dependency lookup, and lossless nested access
// path persistence against a private runtime SQLite sidecar.
module;

#include <gtest/gtest.h>

export module recode.runtime.tests.dependency_index;

import recode.core;
import recode.runtime.task_queue.decompilation_snapshot;
import recode.runtime.task_queue.dependency_index;
import recode.runtime.task_queue.sqlite_store;
import recode.runtime.storage.sqlite_connection;
import std;

namespace recode::runtime::tests {
namespace task_queue = recode::runtime::task_queue;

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
[[nodiscard]] task_queue::DependencyAccessSite nested_field_access_site() {
    return task_queue::DependencyAccessSite{
        "space:ram/address:401000/op:7", "local:p",
        {{task_queue::AccessPathSegmentKind::pointer_dereference, {}, {}, "type:outer"},
         {task_queue::AccessPathSegmentKind::field, "field:outer.field1", {}, "type:inner-pointer"},
         {task_queue::AccessPathSegmentKind::pointer_dereference, {}, {}, "type:inner"},
         {task_queue::AccessPathSegmentKind::field, "field:inner.field2", {}, "type:array"},
         {task_queue::AccessPathSegmentKind::array_index, {}, "23", "type:leaf"}},
        "type:leaf", 7U};
}

/// Builds the artifact and dependency snapshot pair required for one atomic function generation publication.
/// @param task_id Monotonic queue task identity used to fence older running results.
/// @param second_field Stable nested field identity used to verify exact reverse lookup.
/// @return Matching artifact and complete dependency snapshot for one function.
[[nodiscard]] std::pair<task_queue::FunctionArtifactEnvelope, task_queue::FunctionDependencySnapshot>
make_nested_generation(std::uint64_t task_id, std::string second_field = "field:inner.field2",
                       std::string input_fingerprint = "input:5", std::uint64_t project_revision = 5U) {
    const auto site = nested_field_access_site();
    task_queue::FunctionArtifactEnvelope artifact{"function:consumer", input_fingerprint, project_revision,
                                                   R"({"source":"int consumer(void) { return 1; }"})",
                                                   R"({"nodes":[]})", R"({"ops":[],"values":[]})",
                                                   R"({"returnType":"int","inferred":true})", task_id};
    task_queue::FunctionDependencySnapshot dependencies{
        "function:consumer",
        std::move(input_fingerprint),
        project_revision,
        task_queue::DependencyCoverage::complete,
        {{{task_queue::DependencyEntityKind::global_symbol, "symbol:root", "read"}, "memory_read", site},
         {{task_queue::DependencyEntityKind::memory_region, "ram:0x140017ab4", "read"}, "memory_reference",
          std::nullopt},
         {{task_queue::DependencyEntityKind::structure_field, "field:outer.field1", "read"}, "field_read", site},
         {{task_queue::DependencyEntityKind::structure_field, std::move(second_field), "read"}, "field_read", site},
         {{task_queue::DependencyEntityKind::data_type, "type:leaf", "type_use"}, "value_type", site},
         {{task_queue::DependencyEntityKind::function, "function:callee", "call"}, "direct_call", std::nullopt}}};
    return {std::move(artifact), std::move(dependencies)};
}

/// Verifies native publication and queue completion are atomic, then checks RPC projections survive a sidecar reopen.
TEST(RuntimeDependencyIndex, AtomicPublicationCompletesTheClaimedQueueRow) {
    ScopedDependencyIndexDirectory directory{"atomic-publication"};
    auto queue = task_queue::SqliteTaskQueue::open(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(queue) << (queue ? "" : queue.error().message);
    ASSERT_TRUE((*queue)->configure_queue("decompilation", 1U));
    const task_queue::TaskRequest request{"decompilation", "decompile_function", "function:consumer",
                                          "function:consumer", R"({"schemaVersion":1})", "input:5", 5U, 10,
                                          std::nullopt};
    const auto enqueued = (*queue)->enqueue_page(std::span{&request, 1U});
    ASSERT_TRUE(enqueued) << (enqueued ? "" : enqueued.error().message);
    const auto claimed = (*queue)->claim_next("decompilation", "lease:atomic", std::chrono::minutes{1});
    ASSERT_TRUE(claimed) << (claimed ? "" : claimed.error().message);
    ASSERT_TRUE(claimed->has_value());

    auto index = task_queue::SqliteDependencyIndex::open(directory.path() / "runtime.sqlite", "project:atomic");
    ASSERT_TRUE(index) << (index ? "" : index.error().message);
    auto [artifact, dependencies] = make_nested_generation(enqueued->front().task_id);
    const auto publication = (*index)->publish_and_complete(std::move(artifact), std::move(dependencies),
                                                            claimed->value().lease_owner);
    ASSERT_TRUE(publication) << (publication ? "" : publication.error().message);
    EXPECT_EQ(*publication, task_queue::ArtifactPublicationStatus::published);
    const auto counts = (*queue)->counts("decompilation");
    ASSERT_TRUE(counts) << (counts ? "" : counts.error().message);
    EXPECT_EQ(counts->completed, 1U);
    EXPECT_EQ(counts->running, 0U);
    const auto stored = (*index)->get_artifact("function:consumer", "input:5");
    ASSERT_TRUE(stored) << (stored ? "" : stored.error().message);
    EXPECT_TRUE(stored->has_value());
    const std::string presentation_json = R"({"schemaVersion":1,"operations":[],"values":[]})";
    const auto cached_presentation =
        (*index)->cache_presentation_artifact("function:consumer", "input:5", presentation_json);
    ASSERT_TRUE(cached_presentation) << (cached_presentation ? "" : cached_presentation.error().message);
    auto reopened_index =
        task_queue::SqliteDependencyIndex::open(directory.path() / "runtime.sqlite", "project:atomic");
    ASSERT_TRUE(reopened_index) << (reopened_index ? "" : reopened_index.error().message);
    const auto restored = (*reopened_index)->get_artifact("function:consumer", "input:5");
    ASSERT_TRUE(restored) << (restored ? "" : restored.error().message);
    ASSERT_TRUE(restored->has_value());
    EXPECT_NE(restored->value().artifact_json.find("\"rpcArtifact\""), std::string::npos);

    const task_queue::TaskRequest successor{"decompilation", "decompile_function", "function:consumer",
                                            "function:consumer", R"({"schemaVersion":1})", "input:5", 6U, 10,
                                            std::nullopt};
    const auto queued_successor = (*queue)->enqueue_page(std::span{&successor, 1U});
    ASSERT_TRUE(queued_successor) << (queued_successor ? "" : queued_successor.error().message);
    const auto invalidated = (*index)->get_artifact("function:consumer", "input:5");
    ASSERT_TRUE(invalidated) << (invalidated ? "" : invalidated.error().message);
    EXPECT_FALSE(invalidated->has_value());
}

/// Verifies a running result cannot publish after a duplicate request created its pending successor.
TEST(RuntimeDependencyIndex, RunningSuccessorFencesAndSupersedesTheOlderPublication) {
    ScopedDependencyIndexDirectory directory{"successor-fence"};
    auto queue = task_queue::SqliteTaskQueue::open(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(queue) << (queue ? "" : queue.error().message);
    ASSERT_TRUE((*queue)->configure_queue("decompilation", 1U));
    task_queue::TaskRequest original{"decompilation", "decompile_function", "function:consumer",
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
    ASSERT_GT(second->front().task_id, first->front().task_id);

    auto index = task_queue::SqliteDependencyIndex::open(directory.path() / "runtime.sqlite", "project:successor");
    ASSERT_TRUE(index) << (index ? "" : index.error().message);
    auto [stale_artifact, stale_dependencies] = make_nested_generation(first->front().task_id, "field:old");
    const auto stale = (*index)->publish_and_complete(std::move(stale_artifact), std::move(stale_dependencies),
                                                     old_claim->value().lease_owner);
    ASSERT_TRUE(stale) << (stale ? "" : stale.error().message);
    EXPECT_EQ(*stale, task_queue::ArtifactPublicationStatus::superseded);
    const auto after_stale = (*queue)->counts("decompilation");
    ASSERT_TRUE(after_stale) << (after_stale ? "" : after_stale.error().message);
    EXPECT_EQ(after_stale->superseded, 1U);
    EXPECT_EQ(after_stale->pending, 1U);
    EXPECT_EQ(after_stale->running, 0U);
    const auto old_artifact = (*index)->get_artifact("function:consumer", "input:5");
    ASSERT_TRUE(old_artifact) << (old_artifact ? "" : old_artifact.error().message);
    EXPECT_FALSE(old_artifact->has_value());

    const auto current_claim = (*queue)->claim_next("decompilation", "lease:new", std::chrono::minutes{1});
    ASSERT_TRUE(current_claim) << (current_claim ? "" : current_claim.error().message);
    ASSERT_TRUE(current_claim->has_value());
    auto [current_artifact, current_dependencies] =
        make_nested_generation(second->front().task_id, "field:new", "input:6", 6U);
    const auto current = (*index)->publish_and_complete(std::move(current_artifact), std::move(current_dependencies),
                                                        current_claim->value().lease_owner);
    ASSERT_TRUE(current) << (current ? "" : current.error().message);
    EXPECT_EQ(*current, task_queue::ArtifactPublicationStatus::published);
}

/// Verifies backfill cursors survive reopen, leases exclude concurrent scans, and only unresolved identities remain uncovered.
TEST(RuntimeDependencyIndex, BackfillLeaseResumesPagesAndReconcilesCoverage) {
    ScopedDependencyIndexDirectory directory{"backfill-resume"};
    auto index = task_queue::SqliteDependencyIndex::open(directory.path() / "runtime.sqlite", "project:backfill");
    ASSERT_TRUE(index) << (index ? "" : index.error().message);

    const auto claimed = (*index)->claim_backfill("worker:first", 5U, 1U);
    ASSERT_TRUE(claimed) << (claimed ? "" : claimed.error().message);
    ASSERT_TRUE(*claimed);
    const std::array<std::pair<std::string, std::string>, 1> first_page{
        std::pair<std::string, std::string>{"function:consumer", "input:5"}};
    const auto first_staged = (*index)->stage_backfill_functions("worker:first", first_page);
    ASSERT_TRUE(first_staged) << (first_staged ? "" : first_staged.error().message);
    EXPECT_EQ(*first_staged, (std::vector<std::string>{"function:consumer"}));
    ASSERT_TRUE((*index)->advance_backfill("worker:first", 200U, "function:consumer", false));

    auto reopened = task_queue::SqliteDependencyIndex::open(directory.path() / "runtime.sqlite", "project:backfill");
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

    const std::array<std::pair<std::string, std::string>, 1> second_page{
        std::pair<std::string, std::string>{"function:missing", "input:1"}};
    const auto second_staged = (*reopened)->stage_backfill_functions("worker:second", second_page);
    ASSERT_TRUE(second_staged) << (second_staged ? "" : second_staged.error().message);
    EXPECT_EQ(*second_staged, (std::vector<std::string>{"function:missing"}));
    auto [artifact, dependencies] = make_nested_generation(41U);
    ASSERT_TRUE((*reopened)->publish(std::move(artifact), std::move(dependencies)));
    const auto finished = (*reopened)->advance_backfill("worker:second", 100U, "function:missing", true);
    ASSERT_TRUE(finished) << (finished ? "" : finished.error().message);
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

/// Verifies exact deep-field lookup, unresolved address-backed global lookup, and the full nested path round-trip.
TEST(RuntimeDependencyIndex, NestedFieldsAndArrayIndexesRoundTripThroughTheSidecar) {
    ScopedDependencyIndexDirectory directory{"nested"};
    auto queue = task_queue::SqliteTaskQueue::open(directory.path() / "runtime.sqlite");
    ASSERT_TRUE(queue) << (queue ? "" : queue.error().message);
    auto index = task_queue::SqliteDependencyIndex::open(directory.path() / "runtime.sqlite", "project:nested");
    ASSERT_TRUE(index) << (index ? "" : index.error().message);
    auto [artifact, dependencies] = make_nested_generation(12U);
    ASSERT_TRUE((*index)->publish(std::move(artifact), std::move(dependencies)))
        << "A valid nested dependency snapshot must commit together with its artifact";
    ASSERT_TRUE((*index)->set_coverage(5U, 1U, 1U));

    const auto outer = (*index)->query_dependents(
        {task_queue::DependencyEntityKind::structure_field, "field:outer.field1", "read"}, {}, 20U);
    ASSERT_TRUE(outer) << (outer ? "" : outer.error().message);
    ASSERT_EQ(outer->function_identities, (std::vector<std::string>{"function:consumer"}));
    EXPECT_EQ(outer->coverage, task_queue::DependencyCoverage::complete);

    const auto leaf = (*index)->query_dependents(
        {task_queue::DependencyEntityKind::structure_field, "field:inner.field2", "read"}, {}, 20U);
    ASSERT_TRUE(leaf) << (leaf ? "" : leaf.error().message);
    EXPECT_EQ(leaf->function_identities, (std::vector<std::string>{"function:consumer"}));
    const auto address_backed_global = (*index)->query_dependents(
        {task_queue::DependencyEntityKind::global_symbol, "global.ram.0x140017AB4", "read"}, {}, 20U);
    ASSERT_TRUE(address_backed_global) << (address_backed_global ? "" : address_backed_global.error().message);
    EXPECT_EQ(address_backed_global->function_identities, (std::vector<std::string>{"function:consumer"}));
    const auto unrelated = (*index)->query_dependents(
        {task_queue::DependencyEntityKind::structure_field, "field:unrelated", "read"}, {}, 20U);
    ASSERT_TRUE(unrelated) << (unrelated ? "" : unrelated.error().message);
    EXPECT_TRUE(unrelated->function_identities.empty());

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
    auto index = task_queue::SqliteDependencyIndex::open(directory.path() / "runtime.sqlite", "project:fencing");
    ASSERT_TRUE(index) << (index ? "" : index.error().message);
    auto [newer_artifact, newer_dependencies] = make_nested_generation(22U, "field:new");
    ASSERT_TRUE((*index)->publish(std::move(newer_artifact), std::move(newer_dependencies)));
    auto [older_artifact, older_dependencies] = make_nested_generation(19U, "field:old");
    const auto stale_publish = (*index)->publish(std::move(older_artifact), std::move(older_dependencies));
    ASSERT_FALSE(stale_publish);
    EXPECT_EQ(stale_publish.error().code, recode::core::DiagnosticCode::conflict);

    const auto current = (*index)->query_dependents(
        {task_queue::DependencyEntityKind::structure_field, "field:new", "read"}, {}, 10U);
    ASSERT_TRUE(current) << (current ? "" : current.error().message);
    EXPECT_EQ(current->function_identities, (std::vector<std::string>{"function:consumer"}));
    const auto stale = (*index)->query_dependents(
        {task_queue::DependencyEntityKind::structure_field, "field:old", "read"}, {}, 10U);
    ASSERT_TRUE(stale) << (stale ? "" : stale.error().message);
    EXPECT_TRUE(stale->function_identities.empty());
}

/// Verifies a malformed replacement is rejected before deleting the prior complete artifact and dependency generation.
TEST(RuntimeDependencyIndex, InvalidReplacementLeavesPriorGenerationAvailable) {
    ScopedDependencyIndexDirectory directory{"rollback"};
    auto index = task_queue::SqliteDependencyIndex::open(directory.path() / "runtime.sqlite", "project:rollback");
    ASSERT_TRUE(index) << (index ? "" : index.error().message);
    auto [original_artifact, original_dependencies] = make_nested_generation(31U, "field:stable");
    ASSERT_TRUE((*index)->publish(std::move(original_artifact), std::move(original_dependencies)));

    auto [invalid_artifact, invalid_dependencies] = make_nested_generation(32U, "field:replacement");
    // Find the field edge explicitly because earlier dependency rows include entries without an access site.
    const auto invalid_dependency = std::ranges::find_if(
        invalid_dependencies.dependencies, [](const auto& dependency) {
            return dependency.key.entity_kind == task_queue::DependencyEntityKind::structure_field;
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
        {task_queue::DependencyEntityKind::structure_field, "field:stable", "read"}, {}, 10U);
    ASSERT_TRUE(previous) << (previous ? "" : previous.error().message);
    EXPECT_EQ(previous->function_identities, (std::vector<std::string>{"function:consumer"}));
}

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
    const std::array<task_queue::DependencyVariableType, 1> variables{
        task_queue::DependencyVariableType{"function:nested.parameter.0", "p", "type.node-pointer"}};
    const auto extracted = task_queue::DecompilationDependencyExtractor::extract_source_field_paths(
        "function:nested", "unsigned int read_value(Node *p) { /* p->missing */ "
                           "const char *text = \"p->also_missing\"; return p->field1->field2[23]; }",
        types, variables);
    ASSERT_TRUE(extracted) << (extracted ? "" : extracted.error().message);
    ASSERT_EQ(extracted->access_sites.size(), 1U);
    const auto& site = extracted->access_sites.front();
    EXPECT_EQ(site.root_identity, "function:nested.parameter.0");
    ASSERT_EQ(site.path.size(), 5U);
    EXPECT_EQ(site.path[0].kind, task_queue::AccessPathSegmentKind::pointer_dereference);
    EXPECT_EQ(site.path[1].field_identity, "field.outer.field1");
    EXPECT_EQ(site.path[2].kind, task_queue::AccessPathSegmentKind::pointer_dereference);
    EXPECT_EQ(site.path[3].field_identity, "field.inner.field2");
    EXPECT_EQ(site.path[4].kind, task_queue::AccessPathSegmentKind::array_index);
    EXPECT_EQ(site.path[4].array_index, "23");
    ASSERT_EQ(extracted->dependencies.size(), 3U);
    EXPECT_EQ(extracted->dependencies[0].key.entity_id, "field.outer.field1");
    EXPECT_EQ(extracted->dependencies[1].key.entity_id, "field.inner.field2");
    EXPECT_EQ(extracted->dependencies[2].key.entity_kind, task_queue::DependencyEntityKind::data_type);
    EXPECT_EQ(extracted->dependencies[2].key.entity_id, "type.leaf");
    EXPECT_EQ(extracted->coverage, task_queue::DependencyCoverage::complete);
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
        task_queue::DependencyVariableType{"function:entity.parameter.this", "this", "type.entity-pointer"},
        task_queue::DependencyVariableType{"function:entity.recovered.this", "this", "type.entity-pointer"},
    };
    const auto resolved = task_queue::DecompilationDependencyExtractor::extract_source_field_paths(
        "function:entity", "Entity *Entity(Entity *this, char *name) { this->name = name; return this; }", types,
        equivalent_bindings);

    ASSERT_TRUE(resolved) << (resolved ? "" : resolved.error().message);
    ASSERT_EQ(resolved->access_sites.size(), 1U);
    EXPECT_EQ(resolved->access_sites.front().root_identity, "function:entity.parameter.this");
    EXPECT_EQ(resolved->dependencies.front().key.entity_kind, task_queue::DependencyEntityKind::structure_field);
    EXPECT_EQ(resolved->dependencies.front().key.entity_id, "field.entity.name");
    EXPECT_EQ(resolved->coverage, task_queue::DependencyCoverage::complete);

    auto conflicting_bindings = equivalent_bindings;
    conflicting_bindings[1].type_identity = "type.other";
    const auto unresolved = task_queue::DecompilationDependencyExtractor::extract_source_field_paths(
        "function:entity", "Entity *Entity(Entity *this) { return this->name; }", types, conflicting_bindings);
    ASSERT_TRUE(unresolved) << (unresolved ? "" : unresolved.error().message);
    EXPECT_TRUE(unresolved->dependencies.empty());
    EXPECT_EQ(unresolved->coverage, task_queue::DependencyCoverage::partial);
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
        task_queue::DependencyVariableType{"function:entity.parameter.this", "this", "type.entity-pointer"},
        task_queue::DependencyVariableType{"function:entity.parameter.id", "param_1", "type.int4"},
        task_queue::DependencyVariableType{"function:entity.parameter.name", "param_2", "type.char-pointer"},
    };
    const auto source = R"(Entity *Entity(Entity *this, int param_1, char *param_2) {
    this->id = param_1;
    *(PdbFunctionType_4196* **)this = engine::Entity::`vftable';
    this->name = param_2;
    return this;
})";

    const auto extracted = task_queue::DecompilationDependencyExtractor::extract_source_field_paths(
        "function:entity", source, types, variables);

    ASSERT_TRUE(extracted) << (extracted ? "" : extracted.error().message);
    ASSERT_EQ(extracted->access_sites.size(), 2U);
    ASSERT_EQ(extracted->dependencies.size(), 4U);
    EXPECT_EQ(extracted->dependencies[0].key.entity_id, "field.entity.id");
    EXPECT_EQ(extracted->dependencies[1].key.entity_id, "type.int4");
    EXPECT_EQ(extracted->dependencies[2].key.entity_id, "field.entity.name");
    EXPECT_EQ(extracted->dependencies[3].key.entity_id, "type.char-pointer");
    EXPECT_EQ(extracted->coverage, task_queue::DependencyCoverage::complete);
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
    const std::array<task_queue::DependencyVariableType, 1> variables{
        task_queue::DependencyVariableType{"function:deep.parameter.0", "p", "type.pointer"}};
    const auto source = "unsigned int access(Node *p) { return " + expression + "; }";

    const auto extracted = task_queue::DecompilationDependencyExtractor::extract_source_field_paths(
        "function:deep", source, types, variables);

    ASSERT_TRUE(extracted) << (extracted ? "" : extracted.error().message);
    ASSERT_EQ(extracted->access_sites.size(), 1U);
    EXPECT_EQ(extracted->access_sites.front().path.size(), field_count + 1U);
    EXPECT_EQ(extracted->access_sites.front().path.front().kind,
              task_queue::AccessPathSegmentKind::pointer_dereference);
    EXPECT_EQ(extracted->access_sites.front().path[1].field_identity, "field.identity.0");
    EXPECT_EQ(extracted->access_sites.front().path[field_count].field_identity,
              "field.identity." + std::to_string(field_count - 1U));
    EXPECT_EQ(extracted->coverage, task_queue::DependencyCoverage::complete);
}

/// Measures indexed lookup and bounded task fan-out with 200,000 synthetic functions and a 1% impact set.
TEST(RuntimeDependencyIndex, TwoHundredThousandFunctionLookupUsesBoundedPages) {
    ScopedDependencyIndexDirectory directory{"scale-200k"};
    const auto database_path = directory.path() / "runtime.sqlite";
    auto queue = task_queue::SqliteTaskQueue::open(database_path);
    ASSERT_TRUE(queue) << (queue ? "" : queue.error().message);
    ASSERT_TRUE((*queue)->configure_queue("decompilation", 4U));
    auto index = task_queue::SqliteDependencyIndex::open(database_path, "project:scale-200k");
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
            {task_queue::DependencyEntityKind::global_symbol, "symbol:shared", "read"}, cursor, page_size);
        large_reverse_query_elapsed += std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::steady_clock::now() - reverse_query_started);
        ASSERT_TRUE(page) << (page ? "" : page.error().message);
        ASSERT_TRUE(page->function_identities.size() <= page_size);
        ++reverse_query_count;
        returned_functions += page->function_identities.size();
        largest_materialized_page = std::max(largest_materialized_page, page->function_identities.size());

        std::vector<task_queue::TaskRequest> requests;
        requests.reserve(page->function_identities.size());
        for (const auto& identity : page->function_identities) {
            requests.push_back(task_queue::TaskRequest{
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
        {task_queue::DependencyEntityKind::global_symbol, "symbol:absent", "read"}, {}, page_size);
    const auto zero_hit_elapsed = std::chrono::duration_cast<std::chrono::microseconds>(
        std::chrono::steady_clock::now() - zero_hit_started);
    ASSERT_TRUE(zero_hit) << (zero_hit ? "" : zero_hit.error().message);
    EXPECT_TRUE(zero_hit->function_identities.empty());
    EXPECT_FALSE(zero_hit->next_cursor.has_value());

    const auto small_hit_started = std::chrono::steady_clock::now();
    const auto small_hit = (*index)->query_dependents(
        {task_queue::DependencyEntityKind::global_symbol, "symbol:000001", "read"}, {}, page_size);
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
    task_queue::FunctionArtifactEnvelope sample_artifact{
        "function:artifact-benchmark", "input:artifact-benchmark", 1U,
        std::string{sample_source_json}, std::string{sample_cfg_json}, std::string{sample_dfg_json},
        std::string{sample_prototype_json}, 1U};
    task_queue::FunctionDependencySnapshot sample_dependencies{
        "function:artifact-benchmark", "input:artifact-benchmark", 1U,
        task_queue::DependencyCoverage::complete, {}};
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

/// Verifies an unresolved pointer member chain stays visibly partial instead of looking like a verified empty index.
TEST(RuntimeDependencyExtractor, UnknownMemberRootKeepsCoveragePartial) {
    const std::vector<core::DataTypeDescriptor> types;
    const std::array<task_queue::DependencyVariableType, 0> variables{};
    const auto extracted = task_queue::DecompilationDependencyExtractor::extract_source_field_paths(
        "function:unknown", "unsigned int access(void) { return unavailable->field; }", types, variables);

    ASSERT_TRUE(extracted) << (extracted ? "" : extracted.error().message);
    EXPECT_TRUE(extracted->access_sites.empty());
    EXPECT_TRUE(extracted->dependencies.empty());
    EXPECT_EQ(extracted->coverage, task_queue::DependencyCoverage::partial);
}

} // namespace recode::runtime::tests
