// Module purpose: This module verifies that committed listing flow facts create replayable, queryable references and
// that a later instruction replacement removes only the old flow edges owned by that listing source.
module;

#include <gtest/gtest.h>

export module recode.runtime.project.software_model_reference_tests;

import recode.core;
import recode.core.events.code;
import recode.core.events.function;
import recode.core.events.generated_source;
import recode.core.events.reference;
import recode.runtime.event_store.log;
import recode.observability.telemetry;
import recode.runtime.projections.software_model;
import recode.runtime.storage.reference_projection;
import recode.runtime.storage.projection;
import recode.runtime.storage.sqlite_connection;
import std;

namespace recode::runtime::project::tests {
namespace {

namespace core = recode::core;
namespace event_store = recode::runtime::event_store;
namespace projections = recode::runtime::projections;
namespace storage = recode::runtime::storage;

/// Creates a clean temporary directory for one SQLite-backed reference projection fixture.
/// @param suffix Stable short suffix separating independent reference scenarios.
/// @return Temporary directory path prepared for a projection database and its WAL files.
[[nodiscard]] std::filesystem::path reference_test_directory(std::string_view suffix) {
    const auto path = std::filesystem::temp_directory_path() / ("recode-project-reference-" + std::string{suffix});
    std::error_code error;
    std::filesystem::remove_all(path, error);
    std::filesystem::create_directories(path, error);
    return path;
}

/// Persists one event before reducing it so the model revision and its SQLite reference rows advance together.
/// @param store Open SQLite projection store that owns durable reference materialization.
/// @param projection In-memory entity projection advanced to the same committed event sequence.
/// @param event Durable event envelope being committed and reduced.
/// @return The first persistence or reducer error, or success after both state holders accept the event.
[[nodiscard]] core::Result<void> persist_and_apply(storage::SqliteProjectionStore& store,
                                                   projections::SoftwareModelProjection& projection,
                                                   const core::events::EventEnvelope& event) {
    if (const auto persisted = store.persist(event); !persisted)
        return std::unexpected(persisted.error());
    return projection.apply(event);
}

/// Builds a direct flow instruction for a reducer and replay test.
/// @param address Source address owning the instruction and its outgoing edges.
/// @param kind Decoded transfer kind used to derive the primary flow reference.
/// @param target Optional concrete branch or call destination; indirect transfers intentionally have none.
/// @param has_fallthrough Whether the decoded instruction also has an implicit sequential successor.
/// @param length Encoded instruction size retained as part of the durable listing fact.
/// @return Complete minimal listing value accepted by the durable listing event codec.
[[nodiscard]] core::Instruction make_listing(core::Address address, core::FlowKind kind,
                                              std::optional<core::Address> target, bool has_fallthrough,
                                              std::size_t length) {
    core::Instruction instruction;
    instruction.key = core::InstructionKey{
        core::EntityId{"reference-test-instruction-" + std::to_string(address.offset)}, address};
    instruction.length = length;
    instruction.mnemonic = kind == core::FlowKind::call ? "call" : "branch";
    instruction.assembly = instruction.mnemonic;
    instruction.flow.kind = kind;
    instruction.flow.target = std::move(target);
    instruction.flow.has_fallthrough = has_fallthrough;
    instruction.flow.terminal = !has_fallthrough;
    return instruction;
}

/// Converts a listing draft into the smallest committed-envelope shape the projection reducer consumes.
/// @param draft Serialized listing mutation whose payload must be replayed by the projection.
/// @param sequence Monotonic project event sequence assigned to this fixture row.
/// @return Envelope preserving the draft's event type, ownership, source, and payload.
[[nodiscard]] core::events::EventEnvelope commit_envelope(core::events::EventDraft draft, std::uint64_t sequence) {
    core::events::EventEnvelope event;
    event.event_id = core::EventId{"reference-test-event-" + std::to_string(sequence)};
    event.global_sequence = sequence;
    event.project = std::move(draft.project);
    event.aggregate_kind = std::move(draft.aggregate_kind);
    event.aggregate_id = std::move(draft.aggregate_id);
    event.event_type = std::move(draft.event_type);
    event.schema_version = draft.schema_version;
    event.created_at = sequence;
    event.correlation = std::move(draft.correlation);
    event.causation = std::move(draft.causation);
    event.source_service = std::move(draft.source_service);
    event.idempotency_key = std::move(draft.idempotency_key);
    event.payload_length = draft.payload.size();
    event.payload = std::move(draft.payload);
    return event;
}

/// Builds one stable analyzer-owned reference using the event schema's scoped row identity and provenance.
/// @param scope Resource identity whose producer set owns the row.
/// @param producer Stable analyzer namespace that owns the row.
/// @param source Source instruction address used by references_from queries.
/// @param target Concrete address or scalar value represented by the relation.
/// @param kind Semantic reference category returned to project-model consumers.
/// @param access Read/write direction retained for data references.
/// @param operand_index Optional zero-based source operand position.
/// @return Complete reference row ready for the analyzer reference-set event factory.
[[nodiscard]] core::Reference make_analyzer_reference(std::string_view scope, std::string_view producer,
                                                       core::Address source, core::Address target,
                                                       core::ReferenceKind kind, core::ReferenceAccess access,
                                                       std::optional<std::uint32_t> operand_index) {
    core::Reference reference;
    reference.source = std::move(source);
    reference.target = std::move(target);
    reference.kind = kind;
    reference.access = access;
    reference.operand_index = operand_index;
    reference.source_reference = reference.source == *reference.target;
    reference.provenance = core::events::analyzer_reference_provenance(scope, producer);
    reference.id = core::events::analyzer_reference_row_id(scope, producer, reference);
    return reference;
}

/// Verifies only direct branch/call facts are materialized by listing replay, with no inferred sequential fallthrough.
TEST(SoftwareModelReferenceProjection, ListingFlowReferencesUpdateAndReplayDeterministically) {
    const auto project = core::ProjectId{"listing-flow-reference-project"};
    const auto ram = core::AddressSpaceId{"ram"};
    const auto branch_source = core::Address{ram, 0x1000U};
    const auto call_source = core::Address{ram, 0x2000U};
    const auto first_listing = make_listing(branch_source, core::FlowKind::conditional_branch,
                                            core::Address{ram, 0x1010U}, true, 2U);
    const auto call_listing = make_listing(call_source, core::FlowKind::call, core::Address{ram, 0x3000U}, true, 5U);
    const auto replacement_listing = make_listing(branch_source, core::FlowKind::branch,
                                                  core::Address{ram, 0x1020U}, false, 2U);
    std::vector<core::events::EventEnvelope> history;
    history.push_back(commit_envelope(core::events::listing_state_changed(
                                          project, first_listing, core::CorrelationId{"reference-test-first"}),
                                      1U));
    history.push_back(commit_envelope(core::events::listing_state_changed(
                                          project, call_listing, core::CorrelationId{"reference-test-call"}),
                                      2U));
    history.push_back(commit_envelope(core::events::listing_state_changed(
                                          project, replacement_listing, core::CorrelationId{"reference-test-update"}),
                                      3U));

    const auto directory = reference_test_directory("listing-flow");
    auto projection_store = std::make_shared<storage::SqliteProjectionStore>(directory / "projection.sqlite");
    ASSERT_TRUE(projection_store->open(project));
    projections::SoftwareModelProjection projection{project, projection_store};
    ASSERT_TRUE(persist_and_apply(*projection_store, projection, history[0]));
    auto branch_references = projection.references_from(branch_source);
    ASSERT_EQ(branch_references.size(), 1U);
    EXPECT_EQ(branch_references[0].kind, core::ReferenceKind::conditional_jump);
    EXPECT_EQ(branch_references[0].target, (core::Address{ram, 0x1010U}));
    EXPECT_TRUE(branch_references[0].primary);
    // The reverse lookup and bounded pages expose the same non-redundant committed rows as the outgoing query.
    const auto branch_target = core::Address{ram, 0x1010U};
    EXPECT_EQ(projection.reference_count_from(branch_source), 1U);
    EXPECT_EQ(projection.reference_count_to(branch_target), 1U);
    const auto incoming_branch_references = projection.references_to(branch_target);
    ASSERT_EQ(incoming_branch_references.size(), 1U);
    EXPECT_EQ(incoming_branch_references.front().source, branch_source);
    const auto outgoing_page = projection.references_from_page(branch_source, 0U, 1U);
    ASSERT_EQ(outgoing_page.total_count, 1U);
    ASSERT_EQ(outgoing_page.references.size(), 1U);
    EXPECT_EQ(outgoing_page.references.front().kind, core::ReferenceKind::conditional_jump);
    const auto incoming_page = projection.references_to_page(branch_target, 0U, 1U);
    ASSERT_EQ(incoming_page.total_count, 1U);
    ASSERT_EQ(incoming_page.references.size(), 1U);
    EXPECT_EQ(incoming_page.references.front().id, branch_references.front().id);
    const core::contracts::ProjectModelPartition branch_partition{
        core::contracts::ProjectModelPartitionKind::references_from, branch_source, {}};
    const auto initial_reference_fingerprint = projection.project_model_partition_fingerprint(branch_partition);
    ASSERT_TRUE(initial_reference_fingerprint);

    ASSERT_TRUE(persist_and_apply(*projection_store, projection, history[1]));
    const auto call_references = projection.references_from(call_source);
    ASSERT_EQ(call_references.size(), 1U);
    EXPECT_EQ(call_references[0].kind, core::ReferenceKind::unconditional_call);
    EXPECT_EQ(call_references[0].target, (core::Address{ram, 0x3000U}));

    ASSERT_TRUE(persist_and_apply(*projection_store, projection, history[2]));
    branch_references = projection.references_from(branch_source);
    ASSERT_EQ(branch_references.size(), 1U);
    EXPECT_EQ(branch_references.front().kind, core::ReferenceKind::unconditional_jump);
    EXPECT_EQ(branch_references.front().target, (core::Address{ram, 0x1020U}));
    EXPECT_EQ(projection.reference_count_to(branch_target), 0U);
    EXPECT_EQ(projection.references_to(core::Address{ram, 0x1020U}).front().source, branch_source);
    const auto updated_reference_fingerprint = projection.project_model_partition_fingerprint(branch_partition);
    ASSERT_TRUE(updated_reference_fingerprint);
    EXPECT_NE(*initial_reference_fingerprint, *updated_reference_fingerprint);
    const auto retained_call_references = projection.references_from(call_source);
    ASSERT_EQ(retained_call_references.size(), call_references.size());
    EXPECT_EQ(retained_call_references[0].id, call_references[0].id);

    ASSERT_TRUE(persist_and_apply(*projection_store, projection, history[2]));
    EXPECT_EQ(projection.references_from(branch_source).size(), 1U);
    ASSERT_TRUE(projection.rebuild(history));
    const auto replayed_branch_references = projection.references_from(branch_source);
    ASSERT_EQ(replayed_branch_references.size(), 1U);
    EXPECT_EQ(replayed_branch_references.front().id, branch_references.front().id);
    EXPECT_EQ(replayed_branch_references.front().kind, branch_references.front().kind);
    EXPECT_EQ(replayed_branch_references.front().target, branch_references.front().target);
    EXPECT_EQ(projection.references_to(branch_references.front().target.value()).front().id,
              replayed_branch_references.front().id);
    const auto replayed_reference_fingerprint = projection.project_model_partition_fingerprint(branch_partition);
    ASSERT_TRUE(replayed_reference_fingerprint);
    EXPECT_EQ(*updated_reference_fingerprint, *replayed_reference_fingerprint);
    EXPECT_EQ(projection.references_from(call_source).size(), 1U);
}

/// Verifies generated-source path batches use one SQLite snapshot rather than one snapshot per requested path.
TEST(SoftwareModelReferenceProjection, GeneratedSourcePathSummariesUseOneSnapshotForTheBatch) {
    const auto project = core::ProjectId{"generated-source-path-batch-project"};
    const auto directory = reference_test_directory("generated-source-path-batch");
    auto opened_log = event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(opened_log);
    auto projection_store = std::make_shared<storage::SqliteProjectionStore>(
        directory / "projection.sqlite", storage::SqliteConnectionOptions{}, nullptr, *opened_log);
    ASSERT_TRUE(projection_store->open(project));
    projections::SoftwareModelProjection projection{project, projection_store};

    std::vector<std::string> paths;
    std::vector<core::events::EventDraft> drafts;
    constexpr std::size_t file_count{12U};
    paths.reserve(file_count);
    drafts.reserve(file_count);
    for (std::size_t index{}; index < file_count; ++index) {
        const auto file_id = "generated-source:module-" + std::to_string(index) + ".cpp";
        const auto path = "modules/module-" + std::to_string(index) + ".cpp";
        core::GeneratedSourceFile file;
        file.id = file_id;
        file.relative_path = path;
        file.kind = core::GeneratedSourceFileKind::implementation;
        file.group_by_namespace = index == 3U;
        drafts.push_back(core::events::generated_source_file_state_changed(
            project, file, core::CorrelationId{"generated-source-path-batch-" + std::to_string(index)}));
        paths.push_back(path);
    }
    const auto appended = (*opened_log)->append(project, drafts);
    ASSERT_TRUE(appended) << (appended ? "" : appended.error().message);
    ASSERT_TRUE(projection_store->persist_batch(appended->batch.events));
    ASSERT_TRUE(projection.apply_batch(appended->batch.events));
    std::ranges::sort(paths);

    std::vector<core::contracts::GeneratedSourceFileSummary> summaries;
    std::vector<recode::observability::telemetry::CapturedSpanRecord> captured;
    {
        recode::observability::telemetry::SpanCaptureScope spans{"storage.sqlite_projection.query_snapshot"};
        auto queried = projection.generated_source_file_summaries_by_path(paths);
        ASSERT_TRUE(queried) << queried.error().message;
        summaries = std::move(*queried);
        captured = spans.spans();
        EXPECT_EQ(spans.truncated_span_count(), 0U);
    }

    ASSERT_EQ(summaries.size(), file_count);
    EXPECT_EQ(captured.size(), 1U);
    EXPECT_EQ(summaries[0].relative_path, paths[0]);
    EXPECT_EQ(summaries.back().relative_path, paths.back());
    const auto grouped_summary = std::ranges::find(summaries, "generated-source:module-3.cpp",
                                                   &core::contracts::GeneratedSourceFileSummary::id);
    ASSERT_NE(grouped_summary, summaries.end());
    EXPECT_TRUE(grouped_summary->group_by_namespace);
}

/// Verifies XREF views prefer the active decoded flow over an analyzer-imported duplicate route.
TEST(SoftwareModelReferenceProjection, ListingXrefsCollapseAnalyzerRowsSupersededByActiveInstructionFlow) {
    constexpr std::string_view producer{"legacy.ghidra-reference-import"};
    const auto project = core::ProjectId{"listing-xref-canonical-project"};
    const auto ram = core::AddressSpaceId{"ram"};
    const auto source = core::Address{ram, 0x1000U};
    const auto target = core::Address{ram, 0x2000U};
    const auto same_kind_source = core::Address{ram, 0x3000U};
    const auto same_kind_target = core::Address{ram, 0x4000U};
    const auto listing_event = commit_envelope(
        core::events::listing_state_changed(project, make_listing(source, core::FlowKind::branch, target, false, 5U),
                                            core::CorrelationId{"listing-xref-canonical-flow"}),
        1U);
    const auto same_kind_listing_event = commit_envelope(
        core::events::listing_state_changed(
            project, make_listing(same_kind_source, core::FlowKind::conditional_branch, same_kind_target, false, 2U),
            core::CorrelationId{"listing-xref-same-kind-flow"}),
        2U);
    // Imported analysis can either misclassify a route or duplicate the selected decode exactly.
    const std::vector<core::Reference> imported_references{
        make_analyzer_reference("xref-resource", producer, source, target, core::ReferenceKind::unconditional_call,
                                core::ReferenceAccess::unspecified, std::nullopt),
        make_analyzer_reference("xref-resource", producer, same_kind_source, same_kind_target,
                                core::ReferenceKind::conditional_jump, core::ReferenceAccess::unspecified,
                                std::nullopt)};
    const auto reference_draft = core::events::analyzer_reference_set_state_changed(
        project, "xref-resource", std::string{producer}, "ghidra-reference-import.v1", "xref-readset",
        imported_references, core::CorrelationId{"listing-xref-canonical-import"});
    ASSERT_TRUE(reference_draft) << (reference_draft ? "" : reference_draft.error().message);
    const auto reference_event = commit_envelope(std::move(*reference_draft), 3U);

    const auto directory = reference_test_directory("listing-xref-canonical");
    auto projection_store = std::make_shared<storage::SqliteProjectionStore>(directory / "projection.sqlite");
    ASSERT_TRUE(projection_store->open(project));
    projections::SoftwareModelProjection projection{project, projection_store};
    ASSERT_TRUE(persist_and_apply(*projection_store, projection, listing_event));
    ASSERT_TRUE(persist_and_apply(*projection_store, projection, same_kind_listing_event));
    ASSERT_TRUE(persist_and_apply(*projection_store, projection, reference_event));

    const auto query = projection_store->reference_query();
    ASSERT_NE(query, nullptr);
    const auto stored_routes = query->page_from(source, 0U, 8U);
    ASSERT_TRUE(stored_routes);
    EXPECT_EQ(stored_routes->total_count, 2U);
    const auto incoming = query->page_to(target, 0U, 8U);
    ASSERT_TRUE(incoming);
    ASSERT_EQ(incoming->total_count, 1U);
    ASSERT_EQ(incoming->references.size(), 1U);
    EXPECT_TRUE(incoming->references.front().id.value().starts_with("listing-flow-reference.v1:"));
    EXPECT_EQ(incoming->references.front().kind, core::ReferenceKind::unconditional_jump);
    const auto same_kind_incoming = query->page_to(same_kind_target, 0U, 8U);
    ASSERT_TRUE(same_kind_incoming);
    ASSERT_EQ(same_kind_incoming->total_count, 1U);
    ASSERT_EQ(same_kind_incoming->references.size(), 1U);
    EXPECT_EQ(same_kind_incoming->references.front().kind, core::ReferenceKind::conditional_jump);

    const std::array targets{target, same_kind_target};
    const auto previews = query->pages_to(targets, 0U, 8U);
    ASSERT_TRUE(previews);
    ASSERT_EQ(previews->size(), 2U);
    ASSERT_TRUE(previews->front().total_count_is_exact);
    ASSERT_EQ(previews->front().total_count, 1U);
    ASSERT_EQ(previews->front().references.size(), 1U);
    EXPECT_EQ(previews->front().references.front().kind, core::ReferenceKind::unconditional_jump);
    ASSERT_EQ(previews->back().total_count, 1U);
    ASSERT_EQ(previews->back().references.size(), 1U);
    EXPECT_EQ(previews->back().references.front().kind, core::ReferenceKind::conditional_jump);

    const std::array sources{source, same_kind_source};
    const auto flow_pages = query->flow_pages_from(sources, 0U, 8U);
    ASSERT_TRUE(flow_pages);
    ASSERT_EQ(flow_pages->size(), 2U);
    ASSERT_EQ(flow_pages->front().total_count, 1U);
    ASSERT_EQ(flow_pages->front().references.size(), 1U);
    EXPECT_EQ(flow_pages->front().references.front().kind, core::ReferenceKind::unconditional_jump);
    ASSERT_EQ(flow_pages->back().total_count, 1U);
    ASSERT_EQ(flow_pages->back().references.size(), 1U);
    EXPECT_EQ(flow_pages->back().references.front().kind, core::ReferenceKind::conditional_jump);
    const auto incoming_count = query->count_to(target);
    ASSERT_TRUE(incoming_count);
    EXPECT_EQ(*incoming_count, 1U);
}

/// Verifies a retained live-query facade opens current SQLite state without keeping a reader transaction across commits.
TEST(SoftwareModelReferenceProjection, LiveQueryFacadeReadsCurrentRowsAcrossProjectionCommits) {
    const auto project = core::ProjectId{"live-reference-reader-project"};
    const auto ram = core::AddressSpaceId{"ram"};
    const auto first_source = core::Address{ram, 0x7000U};
    const auto second_source = core::Address{ram, 0x7100U};
    const auto directory = reference_test_directory("live-reader");
    auto projection_store = std::make_shared<storage::SqliteProjectionStore>(directory / "projection.sqlite");
    ASSERT_TRUE(projection_store->open(project));
    projections::SoftwareModelProjection projection{project, projection_store};

    const auto first_event = commit_envelope(
        core::events::listing_state_changed(
            project, make_listing(first_source, core::FlowKind::branch, core::Address{ram, 0x7200U}, false, 2U),
            core::CorrelationId{"live-reader-first"}),
        1U);
    ASSERT_TRUE(persist_and_apply(*projection_store, projection, first_event));
    const auto live_query = projection_store->reference_query();
    ASSERT_NE(live_query, nullptr);
    const auto first_page = live_query->page_from(first_source, 0U, 8U);
    ASSERT_TRUE(first_page);
    ASSERT_EQ(first_page->total_count, 1U);

    // A long-lived facade must not retain the writer connection or a read transaction that would pin stale rows.
    const auto second_event = commit_envelope(
        core::events::listing_state_changed(
            project, make_listing(second_source, core::FlowKind::call, core::Address{ram, 0x7300U}, true, 5U),
            core::CorrelationId{"live-reader-second"}),
        2U);
    ASSERT_TRUE(persist_and_apply(*projection_store, projection, second_event));
    const auto second_page = live_query->page_from(second_source, 0U, 8U);
    ASSERT_TRUE(second_page);
    ASSERT_EQ(second_page->total_count, 1U);
    EXPECT_EQ(second_page->references.front().kind, core::ReferenceKind::unconditional_call);

    const std::array source_batch{first_source, second_source};
    const auto source_pages = live_query->pages_from(source_batch, 0U, 8U);
    ASSERT_TRUE(source_pages);
    ASSERT_EQ(source_pages->size(), source_batch.size());
    EXPECT_EQ((*source_pages)[0U].total_count, 1U);
    EXPECT_EQ((*source_pages)[0U].references.front().kind, core::ReferenceKind::unconditional_jump);
    EXPECT_EQ((*source_pages)[1U].total_count, 1U);
    EXPECT_EQ((*source_pages)[1U].references.front().kind, core::ReferenceKind::unconditional_call);
}

/// Verifies a batched reference page retains exact totals for addresses with no rows at the requested offset.
TEST(SoftwareModelReferenceProjection, BatchedOutgoingPagesRetainTotalsForEmptyLaterPages) {
    constexpr std::string_view producer{"legacy.data-scalar-reference-profile"};
    const auto project = core::ProjectId{"batched-reference-empty-later-page-project"};
    const auto ram = core::AddressSpaceId{"ram"};
    const auto busy_source = core::Address{ram, 0x7400U};
    const auto sparse_source = core::Address{ram, 0x7500U};
    std::vector<core::Reference> references;
    references.reserve(19U);
    for (std::uint32_t index{}; index < 18U; ++index) {
        references.push_back(make_analyzer_reference(
            "batched-reference-empty-later-page", producer, busy_source,
            core::Address{ram, 0x8000U + index}, core::ReferenceKind::data, core::ReferenceAccess::read,
            std::nullopt));
    }
    references.push_back(make_analyzer_reference(
        "batched-reference-empty-later-page", producer, sparse_source, core::Address{ram, 0x9000U},
        core::ReferenceKind::data, core::ReferenceAccess::read, std::nullopt));
    const auto draft = core::events::analyzer_reference_set_state_changed(
        project, "batched-reference-empty-later-page", std::string{producer}, "legacy-reference-profile.v1:test",
        "readset-empty-later-page", references, core::CorrelationId{"empty-later-page-reference-batch"});
    ASSERT_TRUE(draft) << (draft ? "" : draft.error().message);

    const auto directory = reference_test_directory("empty-later-page-batch");
    auto projection_store = std::make_shared<storage::SqliteProjectionStore>(directory / "projection.sqlite");
    ASSERT_TRUE(projection_store->open(project));
    projections::SoftwareModelProjection projection{project, projection_store};
    const auto event = commit_envelope(std::move(*draft), 1U);
    ASSERT_TRUE(persist_and_apply(*projection_store, projection, event));

    const auto query = projection_store->reference_query();
    ASSERT_NE(query, nullptr);
    const std::array sources{busy_source, sparse_source};
    const auto first_page = query->pages_from(sources, 0U, 16U);
    ASSERT_TRUE(first_page);
    ASSERT_EQ(first_page->size(), sources.size());
    EXPECT_EQ((*first_page)[0U].total_count, 18U);
    EXPECT_EQ((*first_page)[0U].references.size(), 16U);
    EXPECT_EQ((*first_page)[1U].total_count, 1U);
    EXPECT_EQ((*first_page)[1U].references.size(), 1U);

    const auto later_page = query->pages_from(sources, 16U, 16U);
    ASSERT_TRUE(later_page);
    ASSERT_EQ(later_page->size(), sources.size());
    EXPECT_EQ((*later_page)[0U].total_count, 18U);
    EXPECT_EQ((*later_page)[0U].references.size(), 2U);
    EXPECT_EQ((*later_page)[1U].total_count, 1U);
    EXPECT_TRUE((*later_page)[1U].references.empty());
}

/// Verifies incoming Listing previews return bounded counts and the first eight references in stable event order.
TEST(SoftwareModelReferenceProjection, BatchedTargetPreviewsReturnBoundedCountsAndStableTopEight) {
    const auto project = core::ProjectId{"target-reference-preview-project"};
    const auto ram = core::AddressSpaceId{"ram"};
    const auto target = core::Address{ram, 0x9000U};
    const auto second_target = core::Address{ram, 0x9100U};
    const auto directory = reference_test_directory("target-preview");
    auto projection_store = std::make_shared<storage::SqliteProjectionStore>(directory / "projection.sqlite");
    ASSERT_TRUE(projection_store->open(project));
    projections::SoftwareModelProjection projection{project, projection_store};

    for (std::uint64_t index{}; index < 10U; ++index) {
        const auto source = core::Address{ram, 0x8000U + index * 0x10U};
        const auto event = commit_envelope(
            core::events::listing_state_changed(
                project, make_listing(source, core::FlowKind::branch, target, false, 2U),
                core::CorrelationId{"target-reference-preview-" + std::to_string(index)}),
            index + 1U);
        ASSERT_TRUE(persist_and_apply(*projection_store, projection, event));
    }
    const auto second_target_event = commit_envelope(
        core::events::listing_state_changed(
            project, make_listing(core::Address{ram, 0x8200U}, core::FlowKind::call, second_target, false, 5U),
            core::CorrelationId{"target-reference-preview-second-target"}),
        11U);
    ASSERT_TRUE(persist_and_apply(*projection_store, projection, second_target_event));

    const auto query = projection_store->reference_query();
    ASSERT_NE(query, nullptr);
    const std::array targets{target, second_target, target};
    const auto pages = query->pages_to(targets, 0U, 8U);
    ASSERT_TRUE(pages);
    ASSERT_EQ(pages->size(), targets.size());
    EXPECT_EQ((*pages)[0U].total_count, 8U);
    EXPECT_FALSE((*pages)[0U].total_count_is_exact);
    EXPECT_EQ((*pages)[0U].references.size(), 8U);
    EXPECT_EQ((*pages)[1U].total_count, 1U);
    EXPECT_EQ((*pages)[1U].references.size(), 1U);
    EXPECT_EQ((*pages)[2U].total_count, 8U);
    EXPECT_FALSE((*pages)[2U].total_count_is_exact);
    EXPECT_EQ((*pages)[2U].references.size(), 8U);

    const auto all_references = projection.references_to(target);
    ASSERT_EQ(all_references.size(), 10U);
    for (std::size_t index{}; index < 8U; ++index) {
        EXPECT_EQ((*pages)[0U].references[index].id, all_references[index].id);
        EXPECT_EQ((*pages)[2U].references[index].id, all_references[index].id);
    }
    EXPECT_EQ((*pages)[1U].references.front().kind, core::ReferenceKind::unconditional_call);
}

/// Verifies schema-one analyzer reference history is rejected instead of being upcast into the active typed model.
TEST(SoftwareModelReferenceEvents, RejectsSupersededSchemaOneRows) {
    const auto decoded = core::events::decode_analyzer_reference_set(
        core::events::analyzer_reference_set_state_changed_event_type, 1U, "");
    ASSERT_FALSE(decoded);
    EXPECT_EQ(decoded.error().code, core::DiagnosticCode::unsupported);
    EXPECT_NE(decoded.error().remediation.find("primary inputs"), std::string::npos);
}
/// Verifies a function's durable identity remains queryable while its hot/cold ranges survive projection replay.
TEST(SoftwareModelFunctionProjection, PreservesDiscontiguousFunctionBodiesAcrossReplay) {
    const auto project = core::ProjectId{"discontiguous-function-project"};
    const auto ram = core::AddressSpaceId{"ram"};
    const auto entry = core::Address{ram, 0x2200U};
    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{"discontiguous-function"}, entry};
    function.name = "qsort";
    function.namespace_name = "std::internal";
    function.body.add(core::AddressRange{entry, core::Address{ram, 0x244bU}});
    function.body.add(core::AddressRange{core::Address{ram, 0x2450U}, core::Address{ram, 0x2597U}});

    auto event = commit_envelope(core::events::function_state_changed(
                                     project, function, core::CorrelationId{"discontiguous-function-snapshot"}),
                                 1U);
    const auto fields = core::events::decode_fields(event.payload);
    EXPECT_EQ(fields.at("body_range_count"), "2");
    EXPECT_EQ(fields.at("body_range.0.start"), "8704");
    EXPECT_EQ(fields.at("body_range.0.end"), "9291");
    EXPECT_EQ(fields.at("body_range.1.start"), "9296");
    EXPECT_EQ(fields.at("body_range.1.end"), "9623");

    const std::vector<core::events::EventEnvelope> history{event};
    recode::runtime::projections::SoftwareModelProjection projection{project};
    ASSERT_TRUE(projection.apply(history.front()));
    const core::contracts::IProjectQuery& query = projection;
    const auto identity = query.function_at(entry);
    ASSERT_TRUE(identity.has_value());
    EXPECT_EQ(identity->key.entry, entry);
    EXPECT_EQ(identity->name, "qsort");
    const auto projected = projection.function_at(entry);
    ASSERT_TRUE(projected.has_value());
    EXPECT_EQ(projected->namespace_name, "std::internal");
    EXPECT_EQ(projected->body.ranges(), function.body.ranges());
    EXPECT_FALSE(projected->body.contains(core::Address{ram, 0x244cU}));
    ASSERT_TRUE(projection.rebuild(history));
    const auto replayed = projection.function_at(entry);
    ASSERT_TRUE(replayed.has_value());
    EXPECT_EQ(replayed->namespace_name, "std::internal");
    EXPECT_EQ(replayed->body.ranges(), function.body.ranges());
    EXPECT_FALSE(replayed->body.contains(core::Address{ram, 0x244cU}));
}

/// Verifies a superseded function schema is rejected before the reducer can infer a body from an old end-only shape.
TEST(SoftwareModelFunctionProjection, RejectsSupersededFunctionSchemaOne) {
    const auto project = core::ProjectId{"superseded-function-schema-project"};
    core::events::EventDraft draft{project,
                                   "function",
                                   "superseded-function",
                                   "FunctionStateChanged",
                                   1U,
                                   core::CorrelationId{"superseded-function-correlation"},
                                   std::nullopt,
                                   "runtime-test",
                                   "superseded-function-key",
                                   core::events::encode_fields({{"id", "superseded-function"},
                                                                {"space", "ram"},
                                                                {"entry", "4096"},
                                                                {"end", "4111"},
                                                                {"name", "old_function"}})};
    const auto event = commit_envelope(std::move(draft), 1U);
    recode::runtime::projections::SoftwareModelProjection projection{project};
    const auto applied = projection.apply(event);
    ASSERT_FALSE(applied);
    EXPECT_EQ(applied.error().code, core::DiagnosticCode::unsupported);
    EXPECT_NE(applied.error().remediation.find("primary inputs"), std::string::npos);
    EXPECT_EQ(projection.checkpoint().value, 0U);
}
/// Verifies complete analyzer reference replacements preserve independent listing and resource-scoped reference facts.
TEST(SoftwareModelReferenceProjection, AnalyzerReferenceSetsReplaceReplayAndFingerprintExactRows) {
    constexpr std::string_view producer{"legacy.data-scalar-reference-profile"};
    const auto project = core::ProjectId{"analyzer-reference-set-project"};
    const auto ram = core::AddressSpaceId{"ram"};
    const auto source = core::Address{ram, 0x1000U};
    const auto initial_data = make_analyzer_reference("resource-a", producer, source,
                                                      core::Address{ram, 0x4000U}, core::ReferenceKind::data,
                                                      core::ReferenceAccess::read, 0U);
    const auto initial_scalar = make_analyzer_reference("resource-a", producer, source,
                                                        core::Address{ram, 0x20U}, core::ReferenceKind::scalar,
                                                        core::ReferenceAccess::unspecified, 1U);
    const auto independent_resource = make_analyzer_reference(
        "resource-b", producer, source, core::Address{ram, 0x5000U}, core::ReferenceKind::data_indirect,
        core::ReferenceAccess::write, 2U);
    const auto replacement_data = make_analyzer_reference("resource-a", producer, source,
                                                          core::Address{ram, 0x4010U}, core::ReferenceKind::data,
                                                          core::ReferenceAccess::write, 0U);
    std::vector<core::events::EventEnvelope> history;
    history.push_back(commit_envelope(
        core::events::listing_state_changed(
            project, make_listing(source, core::FlowKind::branch, core::Address{ram, 0x2000U}, false, 5U),
            core::CorrelationId{"reference-set-listing"}),
        1U));
    const std::vector<core::Reference> first_set{initial_data, initial_scalar};
    const auto first_draft = core::events::analyzer_reference_set_state_changed(
        project, "resource-a", std::string{producer}, "legacy-reference-profile.v1:test-a", "readset-a", first_set,
        core::CorrelationId{"reference-set-first"});
    ASSERT_TRUE(first_draft) << (first_draft ? "" : first_draft.error().message);
    history.push_back(commit_envelope(std::move(*first_draft), 2U));
    const std::vector<core::Reference> second_scope_set{independent_resource};
    const auto second_scope_draft = core::events::analyzer_reference_set_state_changed(
        project, "resource-b", std::string{producer}, "legacy-reference-profile.v1:test-a", "readset-a",
        second_scope_set, core::CorrelationId{"reference-set-second-scope"});
    ASSERT_TRUE(second_scope_draft) << (second_scope_draft ? "" : second_scope_draft.error().message);
    history.push_back(commit_envelope(std::move(*second_scope_draft), 3U));

    const auto directory = reference_test_directory("analyzer-reference-sets");
    auto projection_store = std::make_shared<storage::SqliteProjectionStore>(directory / "projection.sqlite");
    ASSERT_TRUE(projection_store->open(project));
    projections::SoftwareModelProjection projection{project, projection_store};
    for (const auto& event : history)
        ASSERT_TRUE(persist_and_apply(*projection_store, projection, event));
    const auto source_partition = core::contracts::ProjectModelPartition{
        core::contracts::ProjectModelPartitionKind::references_from, source, {}};
    const auto initial_fingerprint = projection.project_model_partition_fingerprint(source_partition);
    ASSERT_TRUE(initial_fingerprint);
    const auto original_rows = projection.references_from(source);
    ASSERT_EQ(original_rows.size(), 4U);
    EXPECT_EQ(original_rows[0].kind, core::ReferenceKind::unconditional_jump);
    const auto initial_data_row = std::ranges::find(original_rows, initial_data.id, &core::Reference::id);
    ASSERT_NE(initial_data_row, original_rows.end());
    EXPECT_EQ(initial_data_row->kind, core::ReferenceKind::data);
    EXPECT_EQ(initial_data_row->access, core::ReferenceAccess::read);
    const auto initial_scalar_row = std::ranges::find(original_rows, initial_scalar.id, &core::Reference::id);
    ASSERT_NE(initial_scalar_row, original_rows.end());
    EXPECT_EQ(initial_scalar_row->kind, core::ReferenceKind::scalar);
    const auto independent_resource_row =
        std::ranges::find(original_rows, independent_resource.id, &core::Reference::id);
    ASSERT_NE(independent_resource_row, original_rows.end());
    EXPECT_EQ(independent_resource_row->kind, core::ReferenceKind::data_indirect);
    EXPECT_EQ(independent_resource_row->provenance, independent_resource.provenance);

    const std::vector<core::Reference> replacement_set{replacement_data};
    const auto replacement_draft = core::events::analyzer_reference_set_state_changed(
        project, "resource-a", std::string{producer}, "legacy-reference-profile.v1:test-b", "readset-b",
        replacement_set, core::CorrelationId{"reference-set-replacement"});
    ASSERT_TRUE(replacement_draft) << (replacement_draft ? "" : replacement_draft.error().message);
    history.push_back(commit_envelope(std::move(*replacement_draft), 4U));
    ASSERT_TRUE(persist_and_apply(*projection_store, projection, history.back()));
    const auto replaced_rows = projection.references_from(source);
    ASSERT_EQ(replaced_rows.size(), 3U);
    EXPECT_EQ(replaced_rows[0].kind, core::ReferenceKind::unconditional_jump);
    const auto replaced_analyzer_reference = std::ranges::find_if(replaced_rows, [&](const auto& reference) {
        return reference.id == replacement_data.id;
    });
    ASSERT_NE(replaced_analyzer_reference, replaced_rows.end());
    EXPECT_EQ(replaced_analyzer_reference->target, replacement_data.target);
    EXPECT_EQ(replaced_analyzer_reference->access, core::ReferenceAccess::write);
    EXPECT_TRUE(std::ranges::any_of(replaced_rows, [&](const auto& reference) {
        return reference.id == independent_resource.id;
    }));
    const auto replacement_fingerprint = projection.project_model_partition_fingerprint(source_partition);
    ASSERT_TRUE(replacement_fingerprint);
    EXPECT_NE(*initial_fingerprint, *replacement_fingerprint);

    // Applying an already committed replacement cannot duplicate rows, and replay must preserve its exact order and ID.
    ASSERT_TRUE(persist_and_apply(*projection_store, projection, history.back()));
    EXPECT_EQ(projection.references_from(source).size(), replaced_rows.size());
    ASSERT_TRUE(projection.rebuild(history));
    const auto replayed_rows = projection.references_from(source);
    ASSERT_EQ(replayed_rows.size(), replaced_rows.size());
    for (std::size_t index = 0; index < replaced_rows.size(); ++index) {
        EXPECT_EQ(replayed_rows[index].id, replaced_rows[index].id);
        EXPECT_EQ(replayed_rows[index].kind, replaced_rows[index].kind);
        EXPECT_EQ(replayed_rows[index].target, replaced_rows[index].target);
        EXPECT_EQ(replayed_rows[index].access, replaced_rows[index].access);
    }
    const auto replayed_fingerprint = projection.project_model_partition_fingerprint(source_partition);
    ASSERT_TRUE(replayed_fingerprint);
    EXPECT_EQ(*replacement_fingerprint, *replayed_fingerprint);

    // An empty successful set is authoritative: it removes only resource A's rows and keeps listing/resource B.
    const std::vector<core::Reference> empty_set;
    const auto empty_draft = core::events::analyzer_reference_set_state_changed(
        project, "resource-a", std::string{producer}, "legacy-reference-profile.v1:test-c", "readset-c", empty_set,
        core::CorrelationId{"reference-set-empty"});
    ASSERT_TRUE(empty_draft) << (empty_draft ? "" : empty_draft.error().message);
    history.push_back(commit_envelope(std::move(*empty_draft), 5U));
    ASSERT_TRUE(persist_and_apply(*projection_store, projection, history.back()));
    const auto empty_rows = projection.references_from(source);
    ASSERT_EQ(empty_rows.size(), 2U);
    EXPECT_EQ(empty_rows[0].kind, core::ReferenceKind::unconditional_jump);
    EXPECT_EQ(empty_rows[1].id, independent_resource.id);

    // Content changes without a recomputed stable row ID fail closed and leave the last good projection revision.
    auto malformed = core::events::decode_fields(history.back().payload);
    malformed["reference_count"] = "1";
    auto invalid_payload = core::events::encode_fields(malformed);
    auto invalid_event = history.back();
    invalid_event.event_id = core::EventId{"reference-set-malformed"};
    invalid_event.global_sequence = 6U;
    invalid_event.payload = std::move(invalid_payload);
    invalid_event.payload_length = invalid_event.payload.size();
    const auto revision_before_invalid = projection.current_revision();
    EXPECT_FALSE(projection.apply(invalid_event));
    EXPECT_EQ(projection.current_revision(), revision_before_invalid);
}

/// Verifies a large complete reference slice survives runtime-sized multi-row SQLite inserts without truncation.
TEST(SoftwareModelReferenceProjection, PersistsReferenceSlicesLargerThanLegacyStatementBatches) {
    constexpr std::string_view producer{"legacy.data-scalar-reference-profile"};
    constexpr std::uint32_t reference_count{600U};
    const auto project = core::ProjectId{"large-reference-insert-project"};
    const auto ram = core::AddressSpaceId{"ram"};
    const auto source = core::Address{ram, 0x9000U};
    std::vector<core::Reference> references;
    references.reserve(reference_count);
    for (std::uint32_t index{}; index < reference_count; ++index) {
        references.push_back(make_analyzer_reference(
            "large-reference-resource", producer, source, core::Address{ram, 0x10000U + index},
            core::ReferenceKind::data, core::ReferenceAccess::read, index));
    }
    const auto draft = core::events::analyzer_reference_set_state_changed(
        project, "large-reference-resource", std::string{producer}, "legacy-reference-profile.v1:large",
        "readset-large", references, core::CorrelationId{"large-reference-insert"});
    ASSERT_TRUE(draft) << (draft ? "" : draft.error().message);

    const auto directory = reference_test_directory("large-reference-insert");
    auto projection_store = std::make_shared<storage::SqliteProjectionStore>(directory / "projection.sqlite");
    ASSERT_TRUE(projection_store->open(project));
    projections::SoftwareModelProjection projection{project, projection_store};
    const auto event = commit_envelope(std::move(*draft), 1U);
    const auto applied = persist_and_apply(*projection_store, projection, event);
    ASSERT_TRUE(applied) << (applied ? "" : applied.error().message);

    EXPECT_EQ(projection.reference_count_from(source), reference_count);
    const auto projected = projection.references_from(source);
    ASSERT_EQ(projected.size(), reference_count);
    const auto first = std::ranges::find(projected, references.front().id, &core::Reference::id);
    ASSERT_NE(first, projected.end());
    EXPECT_EQ(first->target, references.front().target);
    const auto last = std::ranges::find(projected, references.back().id, &core::Reference::id);
    ASSERT_NE(last, projected.end());
    EXPECT_EQ(last->target, references.back().target);
}

/// Verifies multipart rows stay hidden until a digest-complete manifest atomically activates the owner scope.
TEST(SoftwareModelReferenceProjection, MultipartReferenceManifestKeepsOldRowsVisibleUntilComplete) {
    constexpr std::string_view producer{"legacy.data-scalar-reference-profile"};
    const auto project = core::ProjectId{"analyzer-reference-multipart-project"};
    const auto correlation = core::CorrelationId{"multipart-reference-run"};
    const auto ram = core::AddressSpaceId{"ram"};
    const auto source = core::Address{ram, 0xF000000000000123ULL};
    const auto old_reference = make_analyzer_reference(
        "multipart-resource", producer, source, core::Address{ram, 0x3000U}, core::ReferenceKind::data,
        core::ReferenceAccess::read, 0U);
    const std::vector<core::Reference> old_set{old_reference};
    const auto old_draft = core::events::analyzer_reference_set_state_changed(
        project, "multipart-resource", std::string{producer}, "legacy-reference-profile.v1:old", "readset-old",
        old_set, core::CorrelationId{"multipart-reference-old"});
    ASSERT_TRUE(old_draft) << (old_draft ? "" : old_draft.error().message);

    const auto first_reference = make_analyzer_reference(
        "multipart-resource", producer, source, core::Address{ram, 0x4000U}, core::ReferenceKind::read,
        core::ReferenceAccess::read, 1U);
    const auto second_reference = make_analyzer_reference(
        "multipart-resource", producer, source, core::Address{ram, 0xE000000000000200ULL}, core::ReferenceKind::write,
        core::ReferenceAccess::write, 2U);
    const std::vector<core::Reference> first_rows{first_reference};
    const std::vector<core::Reference> second_rows{second_reference};
    const auto set_id = core::events::analyzer_reference_set_publication_id(
        "multipart-resource", producer, "legacy-reference-profile.v1:new", "readset-new", correlation);
    const auto first_part = core::events::analyzer_reference_set_part(
        project, set_id, 0U, 2U, "multipart-resource", std::string{producer}, "legacy-reference-profile.v1:new",
        "readset-new", first_rows, correlation);
    ASSERT_TRUE(first_part) << (first_part ? "" : first_part.error().message);
    const auto compatibility_base = core::events::analyzer_reference_set_state_changed(
        project, "multipart-resource", std::string{producer}, "legacy-reference-profile.v1:new", "readset-new",
        first_rows, correlation);
    ASSERT_TRUE(compatibility_base) << (compatibility_base ? "" : compatibility_base.error().message);
    auto compatibility_fields = core::events::decode_fields(compatibility_base->payload);
    compatibility_fields["payload_schema"] = "analyzer-reference-set-part.v1";
    compatibility_fields["publication_id"] = set_id;
    compatibility_fields["part_index"] = "0";
    compatibility_fields["part_count"] = "2";
    EXPECT_EQ(first_part->payload, core::events::encode_fields(compatibility_fields));
    const auto decoded_first_part = core::events::decode_analyzer_reference_set_part(
        core::events::analyzer_reference_set_part_event_type,
        core::events::analyzer_reference_part_event_schema_version, first_part->payload);
    ASSERT_TRUE(decoded_first_part) << (decoded_first_part ? "" : decoded_first_part.error().message);
    EXPECT_EQ(decoded_first_part->set_id, set_id);
    EXPECT_EQ(decoded_first_part->part_index, 0U);
    EXPECT_EQ(decoded_first_part->part_count, 2U);
    ASSERT_EQ(decoded_first_part->rows.references.size(), 1U);
    EXPECT_EQ(decoded_first_part->rows.references.front().id, first_reference.id);
    auto generated_id_reference = first_reference;
    generated_id_reference.id = core::EntityId{};
    const std::vector<core::Reference> generated_id_rows{generated_id_reference};
    const auto generated_id_part = core::events::analyzer_reference_set_part(
        project, set_id, 0U, 2U, "multipart-resource", std::string{producer}, "legacy-reference-profile.v1:new",
        "readset-new", generated_id_rows, correlation);
    ASSERT_TRUE(generated_id_part) << (generated_id_part ? "" : generated_id_part.error().message);
    const auto decoded_generated_id_part = core::events::decode_analyzer_reference_set_part(
        core::events::analyzer_reference_set_part_event_type,
        core::events::analyzer_reference_part_event_schema_version, generated_id_part->payload);
    ASSERT_TRUE(decoded_generated_id_part)
        << (decoded_generated_id_part ? "" : decoded_generated_id_part.error().message);
    ASSERT_EQ(decoded_generated_id_part->rows.references.size(), 1U);
    EXPECT_EQ(decoded_generated_id_part->rows.references.front().id, first_reference.id);
    const auto second_part = core::events::analyzer_reference_set_part(
        project, set_id, 1U, 2U, "multipart-resource", std::string{producer}, "legacy-reference-profile.v1:new",
        "readset-new", second_rows, correlation);
    ASSERT_TRUE(second_part) << (second_part ? "" : second_part.error().message);
    const std::vector<std::string> part_digests{
        core::sha256_digest_hex(first_part->payload), core::sha256_digest_hex(second_part->payload)};
    const auto manifest = core::events::analyzer_reference_set_manifest(
        project, set_id, "multipart-resource", std::string{producer}, "legacy-reference-profile.v1:new",
        "readset-new", 2U, part_digests, correlation);
    ASSERT_TRUE(manifest) << (manifest ? "" : manifest.error().message);

    const auto directory = reference_test_directory("analyzer-reference-multipart");
    auto projection_store = std::make_shared<storage::SqliteProjectionStore>(directory / "projection.sqlite");
    ASSERT_TRUE(projection_store->open(project));
    projections::SoftwareModelProjection projection{project, projection_store};
    ASSERT_TRUE(persist_and_apply(*projection_store, projection, commit_envelope(std::move(*old_draft), 1U)));
    ASSERT_TRUE(persist_and_apply(*projection_store, projection, commit_envelope(std::move(*first_part), 2U)));
    ASSERT_TRUE(persist_and_apply(*projection_store, projection, commit_envelope(std::move(*second_part), 3U)));

    // A canceled or incomplete multipart run leaves both staged parts invisible and the prior complete rows queryable.
    const auto rows_before_manifest = projection.references_from(source);
    ASSERT_EQ(rows_before_manifest.size(), 1U);
    EXPECT_EQ(rows_before_manifest.front().id, old_reference.id);

    // A digest mismatch rejects the activation event and keeps the prior head unchanged.
    auto invalid_fields = core::events::decode_fields(manifest->payload);
    invalid_fields["part.0.sha256"] = std::string(64U, '0');
    auto invalid_manifest = *manifest;
    invalid_manifest.payload = core::events::encode_fields(invalid_fields);
    const auto rejected_activation = projection_store->persist(commit_envelope(std::move(invalid_manifest), 4U));
    ASSERT_FALSE(rejected_activation);
    EXPECT_EQ(projection.references_from(source).front().id, old_reference.id);

    ASSERT_TRUE(persist_and_apply(*projection_store, projection, commit_envelope(std::move(*manifest), 4U)));
    const auto active_rows = projection.references_from(source);
    ASSERT_EQ(active_rows.size(), 2U);
    EXPECT_EQ(active_rows[0].id, first_reference.id);
    EXPECT_EQ(active_rows[1].id, second_reference.id);
    EXPECT_EQ(active_rows[0].origin, core::ReferenceOrigin::analysis);
    EXPECT_EQ(active_rows[0].source.offset, source.offset);
    EXPECT_EQ(active_rows[0].operand_index, std::optional<std::uint32_t>{1U});
    EXPECT_EQ(active_rows[0].provenance, first_reference.provenance);
    const auto incoming_rows = projection.references_to(*second_reference.target);
    ASSERT_EQ(incoming_rows.size(), 1U);
    EXPECT_EQ(incoming_rows.front().id, second_reference.id);
    EXPECT_EQ(incoming_rows.front().target->offset, second_reference.target->offset);
}

/// Verifies an address-space ID cached by a failed projection transaction is discarded before the next write.
TEST(SoftwareModelReferenceProjection, AddressSpaceDictionaryCacheClearsAfterTransactionRollback) {
    const auto directory = reference_test_directory("address-space-rollback");
    const auto connection = storage::SqliteConnection::open(directory / "projection.sqlite");
    ASSERT_TRUE(connection);
    ASSERT_TRUE(storage::create_analyzer_reference_projection_schema(**connection));
    ASSERT_TRUE((*connection)->execute("BEGIN IMMEDIATE;"));

    const auto staged_id = storage::ensure_reference_address_space_id(**connection, "rollback-only-space");
    ASSERT_TRUE(staged_id);
    ASSERT_EQ((*connection)->cached_reference_address_space_id("rollback-only-space"),
              std::optional<std::int64_t>{*staged_id});
    ASSERT_TRUE((*connection)->execute("ROLLBACK;"));
    EXPECT_FALSE((*connection)->cached_reference_address_space_id("rollback-only-space"));

    const auto committed_id = storage::ensure_reference_address_space_id(**connection, "rollback-only-space");
    ASSERT_TRUE(committed_id);
    const std::vector<std::string> values{"rollback-only-space"};
    const auto persisted = (*connection)->query_text_rows(
        "SELECT space_id FROM reference_address_spaces WHERE name=?;", values);
    ASSERT_TRUE(persisted);
    ASSERT_EQ(persisted->size(), 1U);
    ASSERT_EQ(persisted->front().size(), 1U);
    EXPECT_EQ(persisted->front().front(), std::to_string(*committed_id));
}

} // namespace
} // namespace recode::runtime::project::tests
