// Module purpose: Verifies committed event replay, listing and symbol projection identity, and stable project-query snapshots.
module;

#include <gtest/gtest.h>

export module recode.runtime.tests.event_projection;

import recode.runtime.tests;
import recode.core;
import recode.runtime.event_bus;
import recode.runtime.event_store.log;
import recode.runtime.event_store.codec;
import recode.runtime.analysis.coalescer;
import recode.runtime.analysis.registry;
import recode.runtime.analysis.scheduler;
import recode.runtime.analysis.read_set_currentness;
import recode.runtime.projections.coordinator;
import recode.runtime.projections.software_model;
import recode.runtime.projections.software_model.query;
import recode.runtime.storage.sqlite_connection;
import recode.runtime.storage.projection;
import recode.runtime.storage.listing.instruction_chunk;
import recode.runtime.storage.listing.instruction_chunk_publisher;
import recode.runtime.storage.objects.store;
import recode.runtime.storage.retained_blob_store;
import recode.observability.telemetry;
import recode.runtime.workers.pool;
import recode.test_report_snapshots;
import std;
namespace recode::runtime::tests {
namespace {

namespace telemetry = recode::observability::telemetry;

/// Confirms a self-unsubscribe during one envelope stops delivery before the next envelope in the same batch.
TEST(RuntimeInfrastructureTest, EventBusUnsubscribeTakesEffectWithinPublishedBatch) {
    const core::ProjectId project{"event-bus-unsubscribe-project"};
    const core::CorrelationId correlation{"event-bus-unsubscribe-correlation"};
    auto bus = std::make_shared<event_bus::EventBus>();
    std::size_t delivery_count{};
    core::contracts::SubscriptionId subscription{};
    // The first callback removes its own subscription so the second envelope must observe the updated registry.
    subscription = bus->subscribe(project, [&](const core::events::EventEnvelope&) {
        ++delivery_count;
        bus->unsubscribe(subscription);
    });
    const std::array events{
        make_projection_test_envelope(
            core::events::EventDraft{project, "test", "first", "TestStateChanged", 1U, correlation, std::nullopt,
                                     "runtime-test", "event-bus-first-key", "first"},
            1U, "event-bus-first"),
        make_projection_test_envelope(
            core::events::EventDraft{project, "test", "second", "TestStateChanged", 1U, correlation, std::nullopt,
                                     "runtime-test", "event-bus-second-key", "second"},
            2U, "event-bus-second"),
    };

    const auto published = bus->publish(events);
    ASSERT_TRUE(published);
    EXPECT_EQ(delivery_count, 1U);
}

/// Verifies later instruction snapshots replace one listing row while exact retries remain idempotent through replay.
TEST(RuntimeInfrastructureTest, EventCommitAndReplayReconstructCurrentModel) {
    const auto directory = temporary_project_path("replay");
    const core::ProjectId project{"replay-project"};
    const core::CorrelationId correlation{"correlation-1"};
    auto store = event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(store);
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project);
    auto projection_store = std::make_shared<storage::SqliteProjectionStore>(directory / "projection.sqlite");
    ASSERT_TRUE(projection_store->open(project));
    auto bus = std::make_shared<event_bus::EventBus>();
    auto coordinator = projections::ProjectionCoordinator{*store, projection, projection_store, bus};

    core::Instruction instruction;
    instruction.key = core::InstructionKey{core::EntityId{"instruction-1"}, {core::AddressSpaceId{"ram"}, 0x140001000}};
    instruction.length = 1;
    instruction.mnemonic = "ret";
    instruction.assembly = "ret";
    instruction.provenance = "sleigh";
    const auto draft = core::events::listing_state_changed(project, instruction, correlation);
    const auto committed = coordinator.commit(project, std::span{&draft, 1});
    ASSERT_TRUE(committed);
    ASSERT_EQ(projection->instructions().size(), 1U);

    // Re-analysis can change decoded facts and provenance for the same entity, so both updates need distinct keys.
    auto updated_instruction = instruction;
    updated_instruction.mnemonic = "mov";
    updated_instruction.assembly = "mov rax, rbx";
    const auto updated_draft = core::events::listing_state_changed(project, updated_instruction, correlation);
    EXPECT_NE(draft.idempotency_key, updated_draft.idempotency_key);
    const auto updated_commit = coordinator.commit(project, std::span{&updated_draft, 1});
    ASSERT_TRUE(updated_commit);
    EXPECT_EQ(projection->instructions().front().mnemonic, "mov");

    updated_instruction.provenance = "legacy-analyzer";
    const core::CorrelationId analysis_correlation{"correlation-2"};
    const auto redecoded_draft = core::events::listing_state_changed(project, updated_instruction, analysis_correlation);
    EXPECT_NE(updated_draft.idempotency_key, redecoded_draft.idempotency_key);
    const auto redecoded_commit = coordinator.commit(project, std::span{&redecoded_draft, 1});
    ASSERT_TRUE(redecoded_commit);
    const auto duplicate_retry = coordinator.commit(project, std::span{&redecoded_draft, 1});
    ASSERT_TRUE(duplicate_retry);
    EXPECT_EQ(duplicate_retry->committed_revision, redecoded_commit->committed_revision);
    EXPECT_EQ(projection->instructions().front().provenance, "legacy-analyzer");

    auto reopened = event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(reopened);
    auto rebuilt = std::make_shared<projections::SoftwareModelProjection>(project);
    // Read from the first event sequence so replay includes each snapshot version in history.
    const auto stream = (*reopened)->read(project, core::Revision{1});
    ASSERT_TRUE(stream);
    ASSERT_EQ(stream->events.size(), 3U);
    ASSERT_TRUE(rebuilt->rebuild(stream->events));
    ASSERT_EQ(rebuilt->instructions().size(), 1U);
    EXPECT_EQ(rebuilt->instructions().front().mnemonic, "mov");
    EXPECT_EQ(rebuilt->instructions().front().provenance, "legacy-analyzer");
    EXPECT_EQ(rebuilt->checkpoint(), projection->checkpoint());
    std::error_code error;
    std::filesystem::remove_all(directory, error);
}

/// Verifies one SQLite projection batch advances one checkpoint, reuses its fixed SQL set, and emits no row-level spans.
TEST(RuntimeInfrastructureTest, SqliteProjectionBatchAggregatesWritesAndTelemetry) {
    constexpr std::size_t batch_size{8U};
    const auto directory = temporary_project_path("sqlite-batch-aggregate");
    const auto database_path = directory / "projection.sqlite";
    const core::ProjectId project{"sqlite-batch-aggregate-project"};
    const core::CorrelationId correlation{"sqlite-batch-aggregate-correlation"};
    storage::SqliteProjectionStore projection_store{database_path};
    ASSERT_TRUE(projection_store.open(project));

    std::vector<core::events::EventEnvelope> events;
    events.reserve(batch_size);
    for (std::size_t index = 0U; index < batch_size; ++index) {
        events.push_back(make_projection_test_envelope(
            core::events::project_created(project, correlation), index + 1U,
            "sqlite-batch-aggregate-event-" + std::to_string(index)));
    }

    std::size_t captured_span_count{};
    {
        telemetry::SpanCaptureScope captured_spans;
        const auto persisted = projection_store.persist_batch(events);
        ASSERT_TRUE(persisted);
        captured_span_count = captured_spans.spans().size();
        EXPECT_EQ(captured_spans.truncated_span_count(), 0U);
    }
    EXPECT_EQ(captured_span_count, 3U);

    const auto statistics = projection_store.statement_statistics();
    // Versioned listing manifest initialization adds one cached schema statement before the measured event batch.
    EXPECT_EQ(statistics.execution_calls, 42U);
    EXPECT_EQ(statistics.preparations, 7U);
    EXPECT_EQ(statistics.cache_hits, 35U);
    EXPECT_EQ(statistics.failure_count, 0U);

    const auto reader = storage::SqliteConnection::open_readonly(database_path);
    ASSERT_TRUE(reader);
    const auto checkpoint = (*reader)->scalar_u64(
        "SELECT sequence FROM projection_checkpoint WHERE project_id='sqlite-batch-aggregate-project';");
    ASSERT_TRUE(checkpoint);
    EXPECT_EQ(*checkpoint, batch_size);
    for (const auto& table : {"applied_events", "projection_events", "event_history", "event_history_fts_v2_keys",
                              "event_history_fts_v2"}) {
        const auto count = (*reader)->scalar_u64("SELECT COUNT(*) FROM " + std::string{table} + ";");
        ASSERT_TRUE(count) << table;
        EXPECT_EQ(*count, batch_size) << table;
    }
}

/// Forces a projection insert to fail after earlier cached writes and verifies SQLite rolls the whole batch back.
TEST(RuntimeInfrastructureTest, SqliteProjectionBatchFailureRollsBackEveryPriorWrite) {
    const auto directory = temporary_project_path("sqlite-batch-rollback");
    const auto database_path = directory / "projection.sqlite";
    const core::ProjectId project{"sqlite-batch-rollback-project"};
    const core::CorrelationId correlation{"sqlite-batch-rollback-correlation"};
    storage::SqliteProjectionStore projection_store{database_path};
    ASSERT_TRUE(projection_store.open(project));
    const auto fault_connection = storage::SqliteConnection::open(database_path);
    ASSERT_TRUE(fault_connection);
    ASSERT_TRUE((*fault_connection)->execute(
        "CREATE TRIGGER fail_second_event BEFORE INSERT ON projection_events "
        "WHEN NEW.event_id='sqlite-t04-injected-failure' BEGIN "
        "SELECT RAISE(ABORT,'injected failure after prior cached writes'); END;"));

    core::Instruction instruction;
    instruction.key = core::InstructionKey{core::EntityId{"sqlite-t04-instruction"},
                                           {core::AddressSpaceId{"ram"}, 0x1000U}};
    instruction.length = 1U;
    instruction.mnemonic = "ret";
    instruction.assembly = "ret";
    instruction.provenance = "test";
    const std::array events{
        make_projection_test_envelope(core::events::listing_state_changed(project, instruction, correlation), 1U,
                                      "sqlite-t04-first-event"),
        make_projection_test_envelope(core::events::project_created(project, correlation), 2U,
                                      "sqlite-t04-injected-failure"),
    };
    std::size_t captured_span_count{};
    {
        telemetry::SpanCaptureScope captured_spans;
        const auto persisted = projection_store.persist_batch(events);
        ASSERT_FALSE(persisted);
        captured_span_count = captured_spans.spans().size();
        EXPECT_NE(persisted.error().message.find("injected failure"), std::string::npos);
    }
    EXPECT_EQ(captured_span_count, 3U);

    const auto reader = storage::SqliteConnection::open_readonly(database_path);
    ASSERT_TRUE(reader);
    for (const auto& table : {"applied_events", "projection_events", "event_history", "event_history_fts_v2_keys",
                              "event_history_fts_v2", "instructions", "references_projection"}) {
        const auto count = (*reader)->scalar_u64("SELECT COUNT(*) FROM " + std::string{table} + ";");
        ASSERT_TRUE(count) << table;
        EXPECT_EQ(*count, 0U) << table;
    }
    const auto checkpoint = (*reader)->query_text_rows(
        "SELECT sequence FROM projection_checkpoint WHERE project_id='sqlite-batch-rollback-project';");
    ASSERT_TRUE(checkpoint);
    EXPECT_TRUE(checkpoint->empty());
}

/// Confirms exact instruction snapshots retry idempotently while changed decode facts can update the same entity.
TEST(RuntimeInfrastructureTest, ListingStateChangesAllowDistinctSnapshotsForSameInstructionEntity) {
    const auto directory = temporary_project_path("listing-snapshots");
    const core::ProjectId project{"listing-snapshot-project"};
    core::Instruction instruction;
    instruction.key =
        core::InstructionKey{core::EntityId{"instruction-140001000"}, {core::AddressSpaceId{"ram"}, 0x140001000U}};
    instruction.length = 1U;
    instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0x90U}};
    instruction.mnemonic = "nop";
    instruction.assembly = "nop";
    instruction.provenance = "legacy-analyzer";

    const auto first = core::events::listing_state_changed(project, instruction, core::CorrelationId{"listing-run-one"});
    const auto identical_retry =
        core::events::listing_state_changed(project, instruction, core::CorrelationId{"listing-run-retry"});
    EXPECT_EQ(first.idempotency_key, identical_retry.idempotency_key);

    auto store = event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(store);
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project);
    auto projection_store = std::make_shared<storage::SqliteProjectionStore>(directory / "projection.sqlite");
    ASSERT_TRUE(projection_store->open(project));
    auto bus = std::make_shared<event_bus::EventBus>();
    auto coordinator = projections::ProjectionCoordinator{*store, projection, projection_store, bus};
    ASSERT_TRUE(coordinator.commit(project, std::span{&first, 1U}));

    instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0xccU}};
    instruction.mnemonic = "int3";
    instruction.assembly = "int3";
    const auto changed = core::events::listing_state_changed(project, instruction, core::CorrelationId{"listing-run-two"});
    EXPECT_NE(first.idempotency_key, changed.idempotency_key);
    ASSERT_TRUE(coordinator.commit(project, std::span{&changed, 1U}));

    const auto current_instruction = projection->instruction_at(instruction.key.address);
    ASSERT_TRUE(current_instruction);
    EXPECT_EQ(current_instruction->mnemonic, "int3");
    std::error_code error;
    std::filesystem::remove_all(directory, error);
}

/// Verifies chunk publication order, deterministic retry identity, producer replacement, flow cleanup, and replay.
TEST(RuntimeInfrastructureTest, ListingChunkPublicationReplacesScopesIdempotentlyAndReplays) {
    const auto directory = temporary_project_path("listing-chunk-event-replay");
    const auto database_path = directory / "projection.sqlite";
    const core::ProjectId project{"listing-chunk-event-project"};
    const core::CorrelationId correlation{"listing-chunk-event-correlation"};
    const std::string module_id{"primary-image"};
    const std::string input_digest(64U, 'a');
    const std::string decoder_fingerprint{"decoder-adapter-v1-sha256-" + std::string(64U, 'b')};
    constexpr std::string_view producer{"sleigh"};
    constexpr std::string_view candidate{"primary-binary"};
    constexpr std::uint64_t instruction_address{0x140001000ULL};
    constexpr std::uint64_t scope_start{instruction_address - instruction_address %
                                        recode::runtime::storage::listing::instruction_chunk_scope_size};
    constexpr std::uint64_t scope_end{scope_start +
                                      recode::runtime::storage::listing::instruction_chunk_scope_size - 1U};
    auto object_store = recode::runtime::storage::objects::ObjectStore::open(directory / "objects");
    ASSERT_TRUE(object_store) << (object_store ? "" : object_store.error().message);
    auto log = event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(log) << (log ? "" : log.error().message);
    auto projection_store = std::make_shared<storage::SqliteProjectionStore>(
        database_path, storage::SqliteConnectionOptions{}, *object_store);
    ASSERT_TRUE(projection_store->open(project));
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project, projection_store, *object_store);
    auto bus = std::make_shared<event_bus::EventBus>();
    auto coordinator = projections::ProjectionCoordinator{*log, projection, projection_store, bus};

    core::Instruction original;
    original.key = core::InstructionKey{core::EntityId{"listing-chunk-instruction"},
                                       {core::AddressSpaceId{"ram"}, instruction_address}};
    original.length = 5U;
    original.bytes = core::Bytes{std::vector<std::uint8_t>{0xe9U, 0xfbU, 0x0fU, 0x00U, 0x00U}};
    original.mnemonic = "jmp";
    original.assembly = "jmp 0x140002000";
    original.provenance = std::string{producer};
    original.flow.kind = core::FlowKind::branch;
    original.flow.target = core::Address{core::AddressSpaceId{"ram"}, 0x140002000ULL};
    original.flow.has_fallthrough = false;
    core::Instruction second_original;
    second_original.key = core::InstructionKey{
        core::EntityId{"listing-chunk-second-instruction"},
        {core::AddressSpaceId{"ram"}, instruction_address + original.length}};
    second_original.length = 2U;
    second_original.bytes = core::Bytes{std::vector<std::uint8_t>{0x75U, 0x01U}};
    second_original.mnemonic = "jne";
    second_original.assembly = "jne 0x140003000";
    second_original.provenance = std::string{producer};
    second_original.flow.kind = core::FlowKind::conditional_branch;
    second_original.flow.target = core::Address{core::AddressSpaceId{"ram"}, 0x140003000ULL};
    second_original.flow.has_fallthrough = true;
    const auto original_instructions = std::array{original, second_original};
    const auto flow_query = "SELECT COUNT(*) FROM references_projection WHERE "
                            "producer_id='listing_flow_projection' AND source_space='ram';";
    // Hold scope identity constant across content retries so only the immutable snapshot changes publication identity.
    const auto make_header = [&] {
        return recode::runtime::storage::listing::InstructionChunkHeader{
            core::AddressSpaceId{"ram"}, module_id, scope_start, scope_end, std::string{producer},
            std::string{candidate}, input_digest, decoder_fingerprint};
    };
    auto first_draft = recode::runtime::storage::listing::publish_instruction_chunk(
        **object_store, project, make_header(), original_instructions,
        core::events::ListingChunkReplacementSemantics::replace_producer_scope, correlation);
    ASSERT_TRUE(first_draft) << (first_draft ? "" : first_draft.error().message);
    auto identical_draft = recode::runtime::storage::listing::publish_instruction_chunk(
        **object_store, project, make_header(), original_instructions,
        core::events::ListingChunkReplacementSemantics::replace_producer_scope,
        core::CorrelationId{"listing-chunk-retry-correlation"});
    ASSERT_TRUE(identical_draft) << (identical_draft ? "" : identical_draft.error().message);
    EXPECT_EQ(first_draft->idempotency_key, identical_draft->idempotency_key);
    EXPECT_EQ(first_draft->payload, identical_draft->payload);

    // Publishing an object without committing its event may leave an orphan, but it cannot create visible instructions.
    EXPECT_TRUE(projection->instructions().empty());
    ASSERT_TRUE(coordinator.commit(project, std::span{&*first_draft, 1U}));
    // The event-history record explains the new manifest effect rather than claiming per-instruction SQL rows exist.
    const auto publication_history = projection_store->event_history_page(core::events::EventHistoryFilter{
        .kind = std::string{"ListingChunkPublished"}, .page_size = 10U});
    ASSERT_TRUE(publication_history) << (publication_history ? "" : publication_history.error().message);
    ASSERT_EQ(publication_history->items.size(), 1U);
    EXPECT_NE(publication_history->items.front().description.find("active listing manifest"), std::string::npos);
    EXPECT_NE(publication_history->items.front().description.find("being duplicated as individual"), std::string::npos);
    ASSERT_EQ(projection->instructions().size(), 2U);
    EXPECT_EQ(projection->instruction_at(original.key.address)->mnemonic, "jmp");
    // The new chunk path exposes bounded candidate pages instead of writing one SQL instruction row per boundary.
    auto first_page = projection->listing_page(0U, 1U, core::contracts::ListingQueryDirection::forward);
    ASSERT_TRUE(first_page) << (first_page ? "" : first_page.error().message);
    EXPECT_EQ(first_page->total_count, 2U);
    ASSERT_EQ(first_page->records.size(), 1U);
    EXPECT_EQ(first_page->records.front().instruction.key.address.offset, instruction_address);
    const auto listing_connection = storage::SqliteConnection::open_readonly(database_path);
    ASSERT_TRUE(listing_connection);
    const auto duplicated_instruction_rows = (*listing_connection)->scalar_u64("SELECT COUNT(*) FROM instructions;");
    ASSERT_TRUE(duplicated_instruction_rows);
    EXPECT_EQ(*duplicated_instruction_rows, 0U);

    // A reverse page and an address-space-specific range keep the second wide-address boundary and its bytes intact.
    auto reverse_page = projection->listing_page(0U, 1U, core::contracts::ListingQueryDirection::reverse);
    ASSERT_TRUE(reverse_page) << (reverse_page ? "" : reverse_page.error().message);
    ASSERT_EQ(reverse_page->records.size(), 1U);
    EXPECT_EQ(reverse_page->records.front().instruction.key.address.offset, second_original.key.address.offset);
    const core::contracts::ListingQueryRange query_range{
        core::AddressSpaceId{"ram"}, instruction_address, instruction_address + 6U, 0U, 8U,
        core::contracts::ListingQueryDirection::forward};
    auto range_page = projection->listing_range_page(query_range);
    ASSERT_TRUE(range_page) << (range_page ? "" : range_page.error().message);
    EXPECT_EQ(range_page->total_count, 2U);
    const core::contracts::ListingQueryRange reverse_query_range{
        core::AddressSpaceId{"ram"}, instruction_address, instruction_address + 6U, 0U, 1U,
        core::contracts::ListingQueryDirection::reverse};
    auto reverse_range_page = projection->listing_range_page(reverse_query_range);
    ASSERT_TRUE(reverse_range_page) << (reverse_range_page ? "" : reverse_range_page.error().message);
    EXPECT_EQ(reverse_range_page->total_count, 2U);
    ASSERT_EQ(reverse_range_page->records.size(), 1U);
    EXPECT_EQ(reverse_range_page->records.front().instruction.key.address.offset, second_original.key.address.offset);

    // A point inside a multi-byte instruction resolves its owning boundary; an uncovered byte reports a known gap.
    auto overlapping = projection->lookup_listing_address(
        core::Address{core::AddressSpaceId{"ram"}, instruction_address + 2U});
    ASSERT_TRUE(overlapping) << (overlapping ? "" : overlapping.error().message);
    ASSERT_EQ(overlapping->candidates.size(), 1U);
    EXPECT_EQ(overlapping->candidates.front().instruction.key.address.offset, instruction_address);
    auto gap = projection->lookup_listing_address(
        core::Address{core::AddressSpaceId{"ram"}, instruction_address + 7U});
    ASSERT_TRUE(gap) << (gap ? "" : gap.error().message);
    EXPECT_TRUE(gap->candidates.empty());
    ASSERT_TRUE(gap->undecoded_gap);
    EXPECT_EQ(gap->undecoded_gap->start.offset, instruction_address + 7U);

    // Cancellation is observed before a manifest/object read, so a caller never receives a partial page as success.
    std::stop_source listing_stop;
    listing_stop.request_stop();
    const auto cancelled_page = projection->listing_page(
        0U, 1U, core::contracts::ListingQueryDirection::forward, listing_stop.get_token());
    ASSERT_FALSE(cancelled_page);
    EXPECT_EQ(cancelled_page.error().code, core::DiagnosticCode::cancelled);
    const auto flow_connection = storage::SqliteConnection::open(database_path);
    ASSERT_TRUE(flow_connection);
    auto direct_flow_rows = (*flow_connection)->scalar_u64(flow_query);
    ASSERT_TRUE(direct_flow_rows);
    EXPECT_EQ(*direct_flow_rows, 2U);

    auto legacy_point = original;
    legacy_point.provenance = "legacy-analyzer";
    legacy_point.mnemonic = "manual";
    legacy_point.assembly = "manual";
    legacy_point.flow = {};
    const auto legacy_point_draft = core::events::listing_state_changed(project, legacy_point, correlation);
    ASSERT_TRUE(coordinator.commit(project, std::span{&legacy_point_draft, 1U}));
    EXPECT_EQ(projection->instruction_at(legacy_point.key.address)->mnemonic, "manual");

    auto replacement = original;
    replacement.bytes = core::Bytes{std::vector<std::uint8_t>{0xccU}};
    replacement.length = 1U;
    replacement.mnemonic = "int3";
    replacement.assembly = "int3";
    replacement.flow = {};
    auto changed_draft = recode::runtime::storage::listing::publish_instruction_chunk(
        **object_store, project, make_header(), std::span{&replacement, 1U},
        core::events::ListingChunkReplacementSemantics::replace_producer_scope, correlation);
    ASSERT_TRUE(changed_draft) << (changed_draft ? "" : changed_draft.error().message);
    ASSERT_NE(first_draft->idempotency_key, changed_draft->idempotency_key);
    ASSERT_TRUE(coordinator.commit(project, std::span{&*changed_draft, 1U}));
    ASSERT_EQ(projection->instructions().size(), 1U);
    EXPECT_EQ(projection->instruction_at(replacement.key.address)->mnemonic, "int3");
    direct_flow_rows = (*flow_connection)->scalar_u64(flow_query);
    ASSERT_TRUE(direct_flow_rows);
    EXPECT_EQ(*direct_flow_rows, 0U);

    auto changed_retry = recode::runtime::storage::listing::publish_instruction_chunk(
        **object_store, project, make_header(), std::span{&replacement, 1U},
        core::events::ListingChunkReplacementSemantics::replace_producer_scope,
        core::CorrelationId{"listing-chunk-changed-retry"});
    ASSERT_TRUE(changed_retry) << (changed_retry ? "" : changed_retry.error().message);
    EXPECT_EQ(changed_draft->idempotency_key, changed_retry->idempotency_key);
    const auto retry_commit = coordinator.commit(project, std::span{&*changed_retry, 1U});
    ASSERT_TRUE(retry_commit);
    EXPECT_EQ(retry_commit->committed_revision, core::Revision{3U});

    // Simulate termination after the authoritative event append by failing its SQLite projection transaction.
    auto interrupted_instruction = replacement;
    interrupted_instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0xc3U}};
    interrupted_instruction.mnemonic = "ret";
    interrupted_instruction.assembly = "ret";
    interrupted_instruction.flow.kind = core::FlowKind::return_op;
    interrupted_instruction.flow.terminal = true;
    interrupted_instruction.flow.has_fallthrough = false;
    auto interrupted_draft = recode::runtime::storage::listing::publish_instruction_chunk(
        **object_store, project, make_header(), std::span{&interrupted_instruction, 1U},
        core::events::ListingChunkReplacementSemantics::replace_producer_scope, correlation);
    ASSERT_TRUE(interrupted_draft) << (interrupted_draft ? "" : interrupted_draft.error().message);
    auto fault_connection = storage::SqliteConnection::open(database_path);
    ASSERT_TRUE(fault_connection);
    ASSERT_TRUE((*fault_connection)->execute(
        "CREATE TRIGGER fail_listing_chunk_projection BEFORE INSERT ON listing_chunk_scopes BEGIN "
        "SELECT RAISE(ABORT,'injected listing chunk projection failure'); END;"));
    const auto interrupted_commit = coordinator.commit(project, std::span{&*interrupted_draft, 1U});
    ASSERT_FALSE(interrupted_commit);
    EXPECT_EQ(interrupted_commit.error().code, core::DiagnosticCode::committed_projection_pending);
    EXPECT_EQ(projection->checkpoint(), core::Revision{3U});
    EXPECT_EQ(projection->instruction_at(replacement.key.address)->mnemonic, "int3");
    ASSERT_TRUE((*fault_connection)->execute("DROP TRIGGER fail_listing_chunk_projection;"));
    ASSERT_TRUE(coordinator.rebuild(project));
    EXPECT_EQ(projection->checkpoint(), core::Revision{4U});
    EXPECT_EQ(projection->instruction_at(replacement.key.address)->mnemonic, "ret");
    const auto interrupted_retry = coordinator.commit(project, std::span{&*interrupted_draft, 1U});
    ASSERT_TRUE(interrupted_retry);
    EXPECT_EQ(interrupted_retry->committed_revision, core::Revision{4U});

    auto reopened_log = event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(reopened_log);
    auto recovered_store = std::make_shared<storage::SqliteProjectionStore>(
        directory / "recovered-projection.sqlite", storage::SqliteConnectionOptions{}, *object_store);
    ASSERT_TRUE(recovered_store->open(project));
    auto recovered_projection =
        std::make_shared<projections::SoftwareModelProjection>(project, recovered_store, *object_store);
    auto recovered_coordinator =
        projections::ProjectionCoordinator{*reopened_log, recovered_projection, recovered_store, bus};
    ASSERT_TRUE(recovered_coordinator.rebuild(project));
    ASSERT_EQ(recovered_projection->instructions().size(), 1U);
    EXPECT_EQ(recovered_projection->instruction_at(replacement.key.address)->mnemonic, "ret");
    auto recovered_connection = storage::SqliteConnection::open_readonly(directory / "recovered-projection.sqlite");
    ASSERT_TRUE(recovered_connection);
    direct_flow_rows = (*recovered_connection)->scalar_u64(
        "SELECT COUNT(*) FROM references_projection WHERE producer_id='listing_flow_projection';");
    ASSERT_TRUE(direct_flow_rows);
    EXPECT_EQ(*direct_flow_rows, 0U);
    auto history_page = recovered_store->event_history_page(core::events::EventHistoryFilter{
        .kind = std::string{"ListingChunkPublished"}, .page_size = 10U});
    ASSERT_TRUE(history_page);
    ASSERT_EQ(history_page->items.size(), 3U);
    EXPECT_NE(history_page->items.back().description.find("instruction"), std::string::npos);

    const auto invalidation = core::events::listing_chunk_unpublished(
        project, "ram", module_id, scope_start, scope_end, candidate, producer, input_digest, decoder_fingerprint,
        correlation);
    ASSERT_TRUE(coordinator.commit(project, std::span{&invalidation, 1U}));
    EXPECT_TRUE(projection->instructions().empty());
    const auto scopes = (*flow_connection)->scalar_u64("SELECT COUNT(*) FROM listing_chunk_scopes;");
    ASSERT_TRUE(scopes);
    EXPECT_EQ(*scopes, 0U);

    // A reader captured before the next scope commit keeps its manifest snapshot even after the writer advances.
    const auto before_scope_commit = projection->pinned_snapshot();
    ASSERT_EQ(before_scope_commit->current_revision().value, 5U);
    const auto next_scope_start = scope_start +
                                  recode::runtime::storage::listing::instruction_chunk_scope_size;
    const auto next_scope_end = next_scope_start +
                                recode::runtime::storage::listing::instruction_chunk_scope_size - 1U;
    auto next_scope_instruction = original;
    next_scope_instruction.key = core::InstructionKey{core::EntityId{"listing-chunk-next-scope"},
                                                      {core::AddressSpaceId{"ram"}, next_scope_start + 9U}};
    next_scope_instruction.mnemonic = "nop";
    next_scope_instruction.assembly = "nop";
    next_scope_instruction.flow = {};
    const auto next_scope_draft = recode::runtime::storage::listing::publish_instruction_chunk(
        **object_store, project,
        recode::runtime::storage::listing::InstructionChunkHeader{
            core::AddressSpaceId{"ram"}, module_id, next_scope_start, next_scope_end, std::string{producer},
            std::string{candidate}, input_digest, decoder_fingerprint},
        std::span{&next_scope_instruction, 1U},
        core::events::ListingChunkReplacementSemantics::replace_producer_scope, correlation);
    ASSERT_TRUE(next_scope_draft) << (next_scope_draft ? "" : next_scope_draft.error().message);
    ASSERT_TRUE(coordinator.commit(project, std::span{&*next_scope_draft, 1U}));
    const auto old_snapshot_page = before_scope_commit->listing_page(
        0U, 10U, core::contracts::ListingQueryDirection::forward);
    ASSERT_TRUE(old_snapshot_page) << (old_snapshot_page ? "" : old_snapshot_page.error().message);
    EXPECT_EQ(old_snapshot_page->total_count, 0U);
    const auto current_snapshot_page = projection->listing_page(
        0U, 10U, core::contracts::ListingQueryDirection::forward);
    ASSERT_TRUE(current_snapshot_page) << (current_snapshot_page ? "" : current_snapshot_page.error().message);
    EXPECT_EQ(current_snapshot_page->total_count, 1U);
    // The address index must jump to the later scope rather than scanning or aliasing the prior one.
    const auto next_scope_lookup = projection->lookup_listing_address(
        core::Address{core::AddressSpaceId{"ram"}, next_scope_start + 9U});
    ASSERT_TRUE(next_scope_lookup) << (next_scope_lookup ? "" : next_scope_lookup.error().message);
    ASSERT_EQ(next_scope_lookup->candidates.size(), 1U);
    EXPECT_EQ(next_scope_lookup->candidates.front().instruction.key.address.offset, next_scope_start + 9U);
    const core::contracts::ListingQueryRange next_scope_range{
        core::AddressSpaceId{"ram"}, next_scope_start, next_scope_end, 0U, 1U,
        core::contracts::ListingQueryDirection::forward};
    const auto next_scope_range_page = projection->listing_range_page(next_scope_range);
    ASSERT_TRUE(next_scope_range_page) << (next_scope_range_page ? "" : next_scope_range_page.error().message);
    EXPECT_EQ(next_scope_range_page->total_count, 1U);
}

/// Verifies 64-bit offsets with equal numeric values remain isolated by their named address-space identity.
TEST(RuntimeInfrastructureTest, ListingChunkRangeAndPointQueriesKeepAddressSpacesDistinct) {
    const auto directory = temporary_project_path("listing-chunk-address-spaces");
    const core::ProjectId project{"listing-chunk-address-space-project"};
    const core::CorrelationId correlation{"listing-chunk-address-space-correlation"};
    constexpr std::uint64_t instruction_address{0x100000005ULL};
    constexpr auto scope_size = recode::runtime::storage::listing::instruction_chunk_scope_size;
    constexpr auto scope_start = instruction_address - instruction_address % scope_size;
    constexpr auto scope_end = scope_start + scope_size - 1U;
    const std::string module{"shared-module"};
    const std::string input_digest(64U, 'c');
    const std::string decoder_fingerprint{"decoder-adapter-v1-sha256-" + std::string(64U, 'd')};
    auto object_store = recode::runtime::storage::objects::ObjectStore::open(directory / "objects");
    ASSERT_TRUE(object_store) << (object_store ? "" : object_store.error().message);
    auto log = event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(log) << (log ? "" : log.error().message);
    auto projection_store = std::make_shared<storage::SqliteProjectionStore>(
        directory / "projection.sqlite", storage::SqliteConnectionOptions{}, *object_store);
    ASSERT_TRUE(projection_store->open(project));
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project, projection_store, *object_store);
    auto bus = std::make_shared<event_bus::EventBus>();
    auto coordinator = projections::ProjectionCoordinator{*log, projection, projection_store, bus};

    core::Instruction ram_instruction;
    ram_instruction.key = core::InstructionKey{core::EntityId{"listing-ram-wide-address"},
                                                {core::AddressSpaceId{"ram"}, instruction_address}};
    ram_instruction.length = 1U;
    ram_instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0x90U}};
    ram_instruction.mnemonic = "nop";
    ram_instruction.assembly = "nop";
    core::Instruction register_instruction = ram_instruction;
    register_instruction.key = core::InstructionKey{core::EntityId{"listing-register-wide-address"},
                                                     {core::AddressSpaceId{"register"}, instruction_address}};
    register_instruction.mnemonic = "regop";
    register_instruction.assembly = "regop";

    const auto make_publication = [&](const core::Instruction& instruction, std::string_view producer) {
        return recode::runtime::storage::listing::publish_instruction_chunk(
            **object_store, project,
            recode::runtime::storage::listing::InstructionChunkHeader{
                instruction.key.address.space, module, scope_start, scope_end, std::string{producer}, "same-offset",
                input_digest, decoder_fingerprint},
            std::span{&instruction, 1U}, core::events::ListingChunkReplacementSemantics::replace_producer_scope,
            correlation);
    };
    auto ram_publication = make_publication(ram_instruction, "ram-decoder");
    ASSERT_TRUE(ram_publication) << (ram_publication ? "" : ram_publication.error().message);
    auto register_publication = make_publication(register_instruction, "register-decoder");
    ASSERT_TRUE(register_publication) << (register_publication ? "" : register_publication.error().message);
    const std::array publications{std::move(*ram_publication), std::move(*register_publication)};
    ASSERT_TRUE(coordinator.commit(project, publications));

    const auto read_space = [&](std::string_view space) {
        return projection->listing_range_page(core::contracts::ListingQueryRange{
            core::AddressSpaceId{std::string{space}}, instruction_address, instruction_address, 0U, 4U,
            core::contracts::ListingQueryDirection::forward});
    };
    auto ram_page = read_space("ram");
    ASSERT_TRUE(ram_page) << (ram_page ? "" : ram_page.error().message);
    ASSERT_EQ(ram_page->total_count, 1U);
    ASSERT_EQ(ram_page->records.size(), 1U);
    EXPECT_EQ(ram_page->records.front().instruction.key.address.space.name(), "ram");
    auto register_page = read_space("register");
    ASSERT_TRUE(register_page) << (register_page ? "" : register_page.error().message);
    ASSERT_EQ(register_page->total_count, 1U);
    EXPECT_EQ(register_page->records.front().instruction.key.address.space.name(), "register");
    auto point = projection->lookup_listing_address(core::Address{core::AddressSpaceId{"register"}, instruction_address});
    ASSERT_TRUE(point) << (point ? "" : point.error().message);
    ASSERT_EQ(point->candidates.size(), 1U);
    EXPECT_EQ(point->candidates.front().instruction.key.entity.value(), "listing-register-wide-address");

    std::error_code error;
    std::filesystem::remove_all(directory, error);
}

/// Verifies symbol classification and provenance survive event replay, including import rows from the legacy schema.
TEST(RuntimeInfrastructureTest, SymbolEventsPreserveClassificationAcrossReplay) {
    const core::ProjectId project_id{"symbol-event-replay"};
    core::Symbol imported;
    imported.id = core::EntityId{"import-17"};
    imported.address = core::Address{core::AddressSpaceId{"ram"}, 0x14000C0D8U};
    imported.external_identity = "KERNEL32.dll!FlsGetValue";
    imported.name = "FlsGetValue";
    imported.namespace_name = "KERNEL32.dll";
    imported.kind = core::SymbolKind::external;
    imported.primary = true;
    imported.source = core::SymbolSource::import;
    imported.source_priority = 4;
    imported.supersedes_symbol_id = core::EntityId{"import-previous"};

    const auto draft = core::events::symbol_state_changed(
        project_id, imported, core::CorrelationId{"symbol-event-replay-correlation"});
    EXPECT_EQ(draft.schema_version, core::events::symbol_event_schema_version);
    const auto event = make_projection_test_envelope(draft, 1U, "symbol-import-v2");
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project_id);
    ASSERT_TRUE(projection->apply(event));
    core::Symbol typed_global;
    typed_global.id = core::EntityId{"pdb-global-array"};
    typed_global.address = core::Address{core::AddressSpaceId{"ram"}, 0x14001A000U};
    typed_global.name = "function_pointers";
    typed_global.kind = core::SymbolKind::data;
    typed_global.primary = true;
    typed_global.source = core::SymbolSource::pdb;
    typed_global.source_priority = 3;
    typed_global.data_type = core::DataTypeId{"type.pdb.node.5910"};
    const auto typed_global_draft = core::events::symbol_state_changed(
        project_id, typed_global, core::CorrelationId{"symbol-event-replay-correlation"});
    const auto typed_global_event = make_projection_test_envelope(typed_global_draft, 2U, "symbol-pdb-array-v3");
    ASSERT_TRUE(projection->apply(typed_global_event));
    const auto projected_symbols = projection->symbols();
    const auto projected = std::ranges::find_if(projected_symbols, [](const core::Symbol& symbol) {
        return symbol.id == core::EntityId{"import-17"};
    });
    ASSERT_NE(projected, projected_symbols.end());
    EXPECT_EQ(projected->address, imported.address);
    EXPECT_EQ(projected->external_identity, imported.external_identity);
    EXPECT_EQ(projected->name, imported.name);
    EXPECT_EQ(projected->namespace_name, imported.namespace_name);
    EXPECT_EQ(projected->kind, imported.kind);
    EXPECT_EQ(projected->primary, imported.primary);
    EXPECT_EQ(projected->source, imported.source);
    EXPECT_EQ(projected->source_priority, imported.source_priority);
    EXPECT_EQ(projected->supersedes_symbol_id, imported.supersedes_symbol_id);
    const auto projected_global = std::ranges::find_if(projected_symbols, [](const core::Symbol& symbol) {
        return symbol.id == core::EntityId{"pdb-global-array"};
    });
    ASSERT_NE(projected_global, projected_symbols.end());
    EXPECT_EQ(projected_global->data_type, typed_global.data_type);

    // Rebuilding from the durable envelope is the path used after project reopen, so it must keep the same contract.
    auto replayed = std::make_shared<projections::SoftwareModelProjection>(project_id);
    const std::array replay_events{event, typed_global_event};
    ASSERT_TRUE(replayed->rebuild(replay_events));
    const auto replayed_symbols = replayed->symbols();
    const auto replayed_import = std::ranges::find_if(replayed_symbols, [](const core::Symbol& symbol) {
        return symbol.id == core::EntityId{"import-17"};
    });
    ASSERT_NE(replayed_import, replayed_symbols.end());
    EXPECT_EQ(replayed_import->kind, imported.kind);
    EXPECT_EQ(replayed_import->source, imported.source);
    EXPECT_EQ(replayed_import->address, imported.address);
    EXPECT_EQ(replayed_import->external_identity, imported.external_identity);
    EXPECT_EQ(replayed_import->supersedes_symbol_id, imported.supersedes_symbol_id);
    const auto replayed_global = std::ranges::find_if(replayed_symbols, [](const core::Symbol& symbol) {
        return symbol.id == core::EntityId{"pdb-global-array"};
    });
    ASSERT_NE(replayed_global, replayed_symbols.end());
    EXPECT_EQ(replayed_global->data_type, typed_global.data_type);

    // Existing project logs use v1 payloads without classification; the stable PE import ID recovers its known role.
    core::events::EventDraft legacy_draft = draft;
    legacy_draft.aggregate_id = "import-legacy";
    legacy_draft.idempotency_key = "symbol-import-v1";
    legacy_draft.schema_version = 1U;
    legacy_draft.payload = core::events::encode_fields({{"id", "import-legacy"},
                                                        {"address", std::to_string(imported.address->offset)},
                                                        {"name", imported.name},
                                                        {"namespace", imported.namespace_name},
                                                        {"priority", std::to_string(imported.source_priority)}});
    const auto legacy_event = make_projection_test_envelope(std::move(legacy_draft), 1U, "symbol-import-v1");
    auto legacy_projection = std::make_shared<projections::SoftwareModelProjection>(project_id);
    ASSERT_TRUE(legacy_projection->apply(legacy_event));
    const auto legacy_symbols = legacy_projection->symbols();
    const auto restored_legacy_import = std::ranges::find_if(legacy_symbols, [](const core::Symbol& symbol) {
        return symbol.id == core::EntityId{"import-legacy"};
    });
    ASSERT_NE(restored_legacy_import, legacy_symbols.end());
    EXPECT_EQ(restored_legacy_import->kind, core::SymbolKind::external);
    EXPECT_EQ(restored_legacy_import->source, core::SymbolSource::import);
    EXPECT_TRUE(restored_legacy_import->primary);
    ASSERT_TRUE(restored_legacy_import->address);
    EXPECT_EQ(restored_legacy_import->address->space, core::AddressSpaceId{"ram"});
    EXPECT_EQ(restored_legacy_import->address->offset, imported.address->offset);
}

/// Confirms a malformed priority throws after an earlier row replacement, while the batch journal restores its row,
/// event identity, and revision so the same valid event can be retried.
TEST(RuntimeInfrastructureTest, ProjectionBatchReducerExceptionRollsBackPriorRows) {
    const core::ProjectId project{"projection-exception-rollback-project"};
    const core::CorrelationId correlation{"projection-exception-rollback-correlation"};
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project);
    core::Symbol original;
    original.id = core::EntityId{"projection-exception-symbol"};
    original.name = "before-batch";
    core::DataTypeDescriptor type;
    type.id = "projection-exception-type";
    type.name = "ExceptionType";
    type.kind = core::DataTypeKind::structure;
    type.size = 4U;
    type.alignment = 4U;
    core::DataTypeFileBinding type_file;
    type_file.id = "projection-exception-type-file";
    type_file.relative_path = "types/exception-type.h";
    type_file.type_ids = {type.id};
    const std::array seed{
        make_projection_test_envelope(
            core::events::symbol_state_changed(project, original, correlation), 1U, "projection-exception-seed"),
        make_projection_test_envelope(
            core::events::type_state_changed(project, type, correlation), 2U, "projection-exception-type-seed"),
        make_projection_test_envelope(
            core::events::type_file_state_changed(project, type_file, correlation), 3U,
            "projection-exception-file-seed"),
    };
    ASSERT_TRUE(projection->apply_batch(seed));

    auto replacement = original;
    replacement.name = "tentative-batch-value";
    const auto first = make_projection_test_envelope(
        core::events::symbol_state_changed(project, replacement, correlation), 4U, "projection-exception-first");
    const auto removal = make_projection_test_envelope(
        core::events::type_removed(project, type.id, correlation), 5U, "projection-exception-type-removal");
    auto malformed = make_projection_test_envelope(
        core::events::symbol_state_changed(project, replacement, correlation), 6U, "projection-exception-second");
    auto fields = core::events::decode_fields(malformed.payload);
    fields["priority"] = "not-a-number";
    malformed.payload = core::events::encode_fields(fields);
    malformed.payload_length = malformed.payload.size();
    malformed.checksum = core::events::checksum(malformed.payload);
    const std::array batch{first, removal, malformed};

    const auto applied = projection->apply_batch(batch);
    ASSERT_FALSE(applied);
    EXPECT_EQ(applied.error().code, core::DiagnosticCode::projection_failure);
    EXPECT_EQ(projection->checkpoint().value, 3U);
    const auto restored_symbols = projection->symbols();
    const auto restored = std::ranges::find_if(restored_symbols, [&](const core::Symbol& symbol) {
        return symbol.id == original.id;
    });
    ASSERT_NE(restored, restored_symbols.end());
    EXPECT_EQ(restored->name, "before-batch");
    const auto restored_types = projection->data_types();
    ASSERT_EQ(restored_types.size(), 1U);
    EXPECT_EQ(restored_types.front().id, type.id);
    const auto restored_type_files = projection->data_type_files();
    ASSERT_EQ(restored_type_files.size(), 1U);
    ASSERT_EQ(restored_type_files.front().type_ids.size(), 1U);
    EXPECT_EQ(restored_type_files.front().type_ids.front(), type.id);

    // Retrying both successful prefixes proves rollback removed their event IDs and restored dependent type rows.
    ASSERT_TRUE(projection->apply(first));
    EXPECT_EQ(projection->checkpoint().value, 4U);
    const auto retried_symbols = projection->symbols();
    const auto retried = std::ranges::find_if(retried_symbols, [&](const core::Symbol& symbol) {
        return symbol.id == original.id;
    });
    ASSERT_NE(retried, retried_symbols.end());
    EXPECT_EQ(retried->name, "tentative-batch-value");
    ASSERT_TRUE(projection->apply(removal));
    EXPECT_EQ(projection->checkpoint().value, 5U);
    EXPECT_TRUE(projection->data_types().empty());
    const auto removed_type_files = projection->data_type_files();
    ASSERT_EQ(removed_type_files.size(), 1U);
    EXPECT_TRUE(removed_type_files.front().type_ids.empty());
}

/// Confirms a pre-cancelled projection batch returns the cancellation category without publishing any row or revision.
TEST(RuntimeInfrastructureTest, ProjectionBatchCancellationPreservesPriorRevision) {
    const core::ProjectId project{"projection-cancelled-batch-project"};
    const core::CorrelationId correlation{"projection-cancelled-batch-correlation"};
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project);
    core::Symbol first_symbol;
    first_symbol.id = core::EntityId{"projection-cancelled-symbol-one"};
    first_symbol.name = "first";
    core::Symbol second_symbol;
    second_symbol.id = core::EntityId{"projection-cancelled-symbol-two"};
    second_symbol.name = "second";
    const std::array batch{
        make_projection_test_envelope(core::events::symbol_state_changed(project, first_symbol, correlation), 1U,
                                      "projection-cancelled-first"),
        make_projection_test_envelope(core::events::symbol_state_changed(project, second_symbol, correlation), 2U,
                                      "projection-cancelled-second"),
    };
    core::contracts::OperationControl operation;
    operation.request_cancel();

    const auto applied = projection->apply_batch(batch, operation.cancellation());
    ASSERT_FALSE(applied);
    EXPECT_EQ(applied.error().code, core::DiagnosticCode::cancelled);
    EXPECT_EQ(projection->checkpoint().value, 0U);
    EXPECT_TRUE(projection->symbols().empty());
}

/// Runs a multi-row batch beside repeated immutable queries and accepts only complete revision-one or revision-N views.
TEST(RuntimeInfrastructureTest, ProjectionSnapshotsObserveOnlyCompleteBatchRevisions) {
    constexpr std::size_t batch_size{512U};
    const core::ProjectId project{"projection-concurrent-snapshots-project"};
    const core::CorrelationId correlation{"projection-concurrent-snapshots-correlation"};
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project);
    core::Symbol initial;
    initial.id = core::EntityId{"projection-snapshot-initial"};
    initial.name = "initial";
    ASSERT_TRUE(projection->apply(make_projection_test_envelope(
        core::events::symbol_state_changed(project, initial, correlation), 1U, "projection-snapshot-initial-event")));

    std::vector<core::events::EventEnvelope> batch;
    batch.reserve(batch_size);
    for (std::size_t index = 0U; index < batch_size; ++index) {
        core::Symbol symbol;
        symbol.id = core::EntityId{"projection-snapshot-batch-" + std::to_string(index)};
        symbol.name = "batch-" + std::to_string(index);
        batch.push_back(make_projection_test_envelope(
            core::events::symbol_state_changed(project, symbol, correlation), index + 2U,
            "projection-snapshot-event-" + std::to_string(index)));
    }

    std::atomic_bool stop_reader{};
    std::atomic_bool inconsistent_snapshot{};
    std::atomic<std::uint64_t> snapshot_count{};
    std::latch reader_ready{1U};
    std::thread reader([&] {
        reader_ready.count_down();
        while (!stop_reader.load(std::memory_order_acquire)) {
            const auto snapshot = projection->pinned_snapshot();
            const auto revision = snapshot->current_revision().value;
            const auto symbol_count = snapshot->symbols().size();
            // A snapshot may contain the prior or new revision, but its rows and revision must always match.
            if ((revision == 1U && symbol_count != 1U) ||
                (revision == batch_size + 1U && symbol_count != batch_size + 1U) ||
                (revision != 1U && revision != batch_size + 1U))
                inconsistent_snapshot.store(true, std::memory_order_relaxed);
            snapshot_count.fetch_add(1U, std::memory_order_relaxed);
            std::this_thread::yield();
        }
    });
    reader_ready.wait();
    while (snapshot_count.load(std::memory_order_relaxed) == 0U)
        std::this_thread::yield();
    core::Result<void> writer_result;
    std::thread writer([&] { writer_result = projection->apply_batch(batch); });
    writer.join();
    stop_reader.store(true, std::memory_order_release);
    reader.join();

    ASSERT_TRUE(writer_result);
    EXPECT_FALSE(inconsistent_snapshot.load(std::memory_order_relaxed));
    EXPECT_GT(snapshot_count.load(std::memory_order_relaxed), 0U);
    EXPECT_EQ(projection->checkpoint().value, batch_size + 1U);
    EXPECT_EQ(projection->symbols().size(), batch_size + 1U);
}

/// Verifies one captured project query keeps model rows and its revision fixed across later commits.
TEST(RuntimeInfrastructureTest, ProjectQuerySnapshotPinsAllModelReadsToOneRevision) {
    const auto directory = temporary_project_path("project-query-snapshot");
    const core::ProjectId project{"project-query-snapshot-project"};
    const core::CorrelationId correlation{"project-query-snapshot-correlation"};
    auto store = event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(store);
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project);
    auto projection_store = std::make_shared<storage::SqliteProjectionStore>(directory / "projection.sqlite");
    ASSERT_TRUE(projection_store->open(project));
    auto bus = std::make_shared<event_bus::EventBus>();
    auto coordinator = projections::ProjectionCoordinator{*store, projection, projection_store, bus};

    core::Instruction first;
    first.key = core::InstructionKey{core::EntityId{"snapshot-instruction-1"}, {core::AddressSpaceId{"ram"}, 0x1000}};
    first.length = 1;
    first.mnemonic = "nop";
    first.assembly = "nop";
    first.provenance = "test";
    const auto first_draft = core::events::listing_state_changed(project, first, correlation);
    const auto first_commit = coordinator.commit(project, std::span{&first_draft, 1});
    ASSERT_TRUE(first_commit);

    const auto pinned = projection->pinned_snapshot();
    ASSERT_EQ(pinned->current_revision(), first_commit->committed_revision);
    ASSERT_EQ(pinned->instructions().size(), 1U);

    // The second commit changes the live projection while the captured query must retain its first row set.
    core::Instruction later;
    later.key = core::InstructionKey{core::EntityId{"snapshot-instruction-2"}, {core::AddressSpaceId{"ram"}, 0x1001}};
    later.length = 1;
    later.mnemonic = "ret";
    later.assembly = "ret";
    later.provenance = "test";
    const auto later_draft = core::events::listing_state_changed(project, later, correlation);
    const auto later_commit = coordinator.commit(project, std::span{&later_draft, 1U});
    ASSERT_TRUE(later_commit);

    EXPECT_EQ(pinned->current_revision(), first_commit->committed_revision);
    EXPECT_EQ(pinned->instructions().size(), 1U);
    EXPECT_FALSE(pinned->instruction_at(later.key.address));
    EXPECT_EQ(projection->current_revision(), later_commit->committed_revision);
    EXPECT_EQ(projection->instructions().size(), 2U);
    std::error_code error;
    std::filesystem::remove_all(directory, error);
}

} // namespace
} // namespace recode::runtime::tests
