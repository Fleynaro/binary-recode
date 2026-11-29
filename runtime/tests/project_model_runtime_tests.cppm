// Module purpose: Validates exact project-model read-set currentness, scoped partitions, stable bounded paging, and unsupported input handling.
module;

#include <gtest/gtest.h>

export module recode.runtime.tests.project_model;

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

/// Verifies exact function rows detect absence and content changes without staling after unrelated model commits.
TEST(RuntimeInfrastructureTest, ProjectModelFunctionPartitionTracksExactRowAndIgnoresUnrelatedRows) {
    const core::ProjectId project_id{"model-row-currentness"};
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project_id);
    const core::Address entry{core::AddressSpaceId{"ram"}, 0x5100U};
    const core::contracts::ProjectModelPartition scope{core::contracts::ProjectModelPartitionKind::function_entry,
                                                       entry};
    const auto encoded_scope = core::contracts::encode_project_model_partition_key(scope);
    ASSERT_TRUE(encoded_scope) << (encoded_scope ? "" : encoded_scope.error().message);
    core::contracts::AnalyzerPartitionRead partition{core::contracts::AnalyzerPartitionKind::project_model,
                                                     *encoded_scope, "placeholder", true};

    const auto empty_view = projection->pinned_snapshot();
    const auto absent_token = analysis::current_analyzer_partition_fingerprint(partition, *empty_view);
    ASSERT_TRUE(absent_token) << (absent_token ? "" : absent_token.error().message);
    partition.content_fingerprint = *absent_token;
    core::contracts::AnalyzerReadSet read_set;
    read_set.partitions.push_back(partition);
    EXPECT_TRUE(analysis::validate_analyzer_read_set_currentness(read_set, *empty_view));

    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{"test-function-5100"}, entry};
    function.name = "FUN_5100";
    function.analysis_status = "decoded";
    function.body.add(core::AddressRange{entry, core::Address{entry.space, entry.offset + 1U}});
    const auto function_event = core::events::function_state_changed(
        project_id, function, core::CorrelationId{"model-row-currentness"}, "test");
    ASSERT_TRUE(projection->apply(make_projection_test_envelope(function_event, 1U, "function-row-one")));
    const auto function_view = projection->pinned_snapshot();
    const auto stale_absent = analysis::validate_analyzer_read_set_currentness(read_set, *function_view);
    ASSERT_FALSE(stale_absent);
    EXPECT_EQ(stale_absent.error().code, core::DiagnosticCode::conflict);

    const auto present_token = analysis::current_analyzer_partition_fingerprint(partition, *function_view);
    ASSERT_TRUE(present_token) << (present_token ? "" : present_token.error().message);
    read_set.partitions.front().content_fingerprint = *present_token;
    EXPECT_TRUE(analysis::validate_analyzer_read_set_currentness(read_set, *function_view));

    core::Instruction unrelated_instruction;
    unrelated_instruction.key =
        core::InstructionKey{core::EntityId{"instruction-5200"}, core::Address{entry.space, entry.offset + 0x100U}};
    unrelated_instruction.length = 1U;
    unrelated_instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0x90U}};
    unrelated_instruction.mnemonic = "nop";
    unrelated_instruction.assembly = "nop";
    const auto unrelated_event = core::events::listing_state_changed(project_id, unrelated_instruction,
                                                                     core::CorrelationId{"model-row-currentness"});
    ASSERT_TRUE(projection->apply(make_projection_test_envelope(unrelated_event, 2U, "unrelated-row-two")));
    const auto unrelated_view = projection->pinned_snapshot();
    EXPECT_TRUE(analysis::validate_analyzer_read_set_currentness(read_set, *unrelated_view));
    // Pinned snapshots retain the original absence even after the live projection gains the row.
    EXPECT_TRUE(analysis::validate_analyzer_read_set_currentness(
        core::contracts::AnalyzerReadSet{{core::contracts::AnalyzerPartitionRead{
            core::contracts::AnalyzerPartitionKind::project_model, *encoded_scope, *absent_token, true}}},
        *empty_view));

    function.name = "FUN_5100_renamed";
    const auto changed_event = core::events::function_state_changed(
        project_id, function, core::CorrelationId{"model-row-currentness"}, "test");
    ASSERT_TRUE(projection->apply(make_projection_test_envelope(changed_event, 3U, "function-row-three")));
    const auto changed_view = projection->pinned_snapshot();
    const auto stale_content = analysis::validate_analyzer_read_set_currentness(read_set, *changed_view);
    ASSERT_FALSE(stale_content);
    EXPECT_EQ(stale_content.error().code, core::DiagnosticCode::conflict);

}

/// Verifies exact instruction rows distinguish absence, bytes, and semantics while ignoring other addresses.
TEST(RuntimeInfrastructureTest, ProjectModelInstructionPartitionTracksExactRowContent) {
    const core::ProjectId project_id{"instruction-row-currentness"};
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project_id);
    const core::Address address{core::AddressSpaceId{"ram"}, 0x6200U};
    const core::contracts::ProjectModelPartition scope{core::contracts::ProjectModelPartitionKind::instruction_address,
                                                       address};
    const auto encoded_scope = core::contracts::encode_project_model_partition_key(scope);
    ASSERT_TRUE(encoded_scope) << (encoded_scope ? "" : encoded_scope.error().message);
    core::contracts::AnalyzerPartitionRead partition{core::contracts::AnalyzerPartitionKind::project_model,
                                                     *encoded_scope, "placeholder", true};
    const auto empty_view = projection->pinned_snapshot();
    const auto absent_token = analysis::current_analyzer_partition_fingerprint(partition, *empty_view);
    ASSERT_TRUE(absent_token) << (absent_token ? "" : absent_token.error().message);
    partition.content_fingerprint = *absent_token;
    core::contracts::AnalyzerReadSet read_set;
    read_set.partitions.push_back(partition);

    core::Instruction other;
    other.key =
        core::InstructionKey{core::EntityId{"instruction-6300"}, core::Address{address.space, address.offset + 0x100U}};
    other.length = 1U;
    other.bytes = core::Bytes{std::vector<std::uint8_t>{0x90U}};
    other.mnemonic = "nop";
    other.assembly = "nop";
    const auto other_event =
        core::events::listing_state_changed(project_id, other, core::CorrelationId{"instruction-row-currentness"});
    ASSERT_TRUE(projection->apply(make_projection_test_envelope(other_event, 1U, "other-instruction-one")));
    EXPECT_TRUE(analysis::validate_analyzer_read_set_currentness(read_set, *projection->pinned_snapshot()));

    core::Instruction target = other;
    target.key = core::InstructionKey{core::EntityId{"instruction-6200"}, address};
    target.bytes = core::Bytes{std::vector<std::uint8_t>{0x48U, 0x89U}};
    target.length = 2U;
    target.mnemonic = "mov";
    target.assembly = "mov rax, rbx";
    const auto target_event =
        core::events::listing_state_changed(project_id, target, core::CorrelationId{"instruction-row-currentness"});
    ASSERT_TRUE(projection->apply(make_projection_test_envelope(target_event, 2U, "target-instruction-two")));
    const auto target_view = projection->pinned_snapshot();
    const auto stale_absent = analysis::validate_analyzer_read_set_currentness(read_set, *target_view);
    ASSERT_FALSE(stale_absent);
    EXPECT_EQ(stale_absent.error().code, core::DiagnosticCode::conflict);

    const auto present_token = analysis::current_analyzer_partition_fingerprint(partition, *target_view);
    ASSERT_TRUE(present_token) << (present_token ? "" : present_token.error().message);
    read_set.partitions.front().content_fingerprint = *present_token;
    EXPECT_TRUE(analysis::validate_analyzer_read_set_currentness(read_set, *target_view));
    target.assembly = "mov rax, rcx";
    const auto changed_event =
        core::events::listing_state_changed(project_id, target, core::CorrelationId{"instruction-row-currentness"});
    ASSERT_TRUE(projection->apply(make_projection_test_envelope(changed_event, 3U, "target-instruction-three")));
    const auto changed_view = projection->pinned_snapshot();
    const auto stale_content = analysis::validate_analyzer_read_set_currentness(read_set, *changed_view);
    ASSERT_FALSE(stale_content);
    EXPECT_EQ(stale_content.error().code, core::DiagnosticCode::conflict);

    const std::array addresses{address, core::Address{address.space, address.offset + 1U},
                               core::Address{address.space, address.offset + 2U}};
    const auto instruction_flags = changed_view->listing_instruction_flags_batch(addresses);
    ASSERT_TRUE(instruction_flags) << (instruction_flags ? "" : instruction_flags.error().message);
    EXPECT_EQ(*instruction_flags, (std::vector<std::uint8_t>{1U, 0U, 0U}))
        << "the batch query must match exact decoded instruction starts, not offcuts or gaps";
}

/// Verifies the pinned SQLite Listing query reports exact instruction boundaries in a bounded address batch.
TEST(RuntimeInfrastructureTest, ProjectModelListingInstructionFlagsMatchExactStarts) {
    const auto directory = temporary_project_path("listing-instruction-flags");
    const core::ProjectId project_id{"listing-instruction-flags-project"};
    const core::CorrelationId correlation{"listing-instruction-flags-correlation"};
    const core::AddressSpaceId ram_space{"ram"};
    constexpr std::uint64_t instruction_address{0x140001000U};
    constexpr std::uint64_t scope_start =
        instruction_address - instruction_address % recode::runtime::storage::listing::instruction_chunk_scope_size;
    constexpr std::uint64_t scope_end =
        scope_start + recode::runtime::storage::listing::instruction_chunk_scope_size - 1U;
    auto object_store = recode::runtime::storage::objects::ObjectStore::open(directory / "objects");
    ASSERT_TRUE(object_store) << (object_store ? "" : object_store.error().message);
    auto event_log = event_store::AppendOnlyLog::open(directory / "events.log");
    ASSERT_TRUE(event_log) << (event_log ? "" : event_log.error().message);
    auto projection_store = std::make_shared<storage::SqliteProjectionStore>(
        directory / "projection.sqlite", storage::SqliteConnectionOptions{}, *object_store);
    ASSERT_TRUE(projection_store->open(project_id));
    auto projection =
        std::make_shared<projections::SoftwareModelProjection>(project_id, projection_store, *object_store);
    auto bus = std::make_shared<event_bus::EventBus>();
    auto coordinator = projections::ProjectionCoordinator{*event_log, projection, projection_store, bus};

    core::Instruction instruction;
    instruction.key = core::InstructionKey{core::EntityId{"listing-instruction-flags-instruction"},
                                           core::Address{ram_space, instruction_address}};
    instruction.length = 2U;
    instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0x48U, 0x89U}};
    instruction.mnemonic = "mov";
    instruction.assembly = "mov rax, rbx";
    instruction.provenance = "listing-instruction-flags-test";
    const recode::runtime::storage::listing::InstructionChunkHeader header{ram_space,
                                                                           "listing-instruction-flags-module",
                                                                           scope_start,
                                                                           scope_end,
                                                                           "listing-instruction-flags-producer",
                                                                           "listing-instruction-flags-candidate",
                                                                           std::string(64U, 'a'),
                                                                           "listing-instruction-flags-decoder-v1-" +
                                                                               std::string(64U, 'b')};
    auto publication = recode::runtime::storage::listing::publish_instruction_chunk(
        **object_store, project_id, header, std::span{&instruction, 1U},
        core::events::ListingChunkReplacementSemantics::replace_producer_scope, correlation);
    ASSERT_TRUE(publication) << (publication ? "" : publication.error().message);
    ASSERT_TRUE(coordinator.commit(project_id, std::span{&*publication, 1U}));

    const std::array addresses{core::Address{ram_space, instruction_address},
                               core::Address{ram_space, instruction_address + 1U},
                               core::Address{ram_space, instruction_address + 2U}};
    const auto flags = projection->pinned_snapshot()->listing_instruction_flags_batch(addresses);
    ASSERT_TRUE(flags) << (flags ? "" : flags.error().message);
    EXPECT_EQ(*flags, (std::vector<std::uint8_t>{1U, 0U, 0U}));
}

/// Verifies project-model scope keys round-trip exactly and reject malformed or non-canonical address spellings.
TEST(RuntimeInfrastructureTest, ProjectModelPartitionKeysAreVersionedAndCanonical) {
    const core::contracts::ProjectModelPartition scope{core::contracts::ProjectModelPartitionKind::instruction_address,
                                                       core::Address{core::AddressSpaceId{"overlay:ram"}, 0xA123U}};
    const auto encoded = core::contracts::encode_project_model_partition_key(scope);
    ASSERT_TRUE(encoded) << (encoded ? "" : encoded.error().message);
    const auto decoded = core::contracts::decode_project_model_partition_key(*encoded);
    ASSERT_TRUE(decoded) << (decoded ? "" : decoded.error().message);
    EXPECT_EQ(*decoded, scope);
    EXPECT_FALSE(core::contracts::decode_project_model_partition_key("project-model-partition.v1"));
    EXPECT_FALSE(core::contracts::decode_project_model_partition_key("project-model-partition.v1"
                                                                     "19:instruction-address3:ram04:4123"));
    EXPECT_FALSE(core::contracts::decode_project_model_partition_key("project-model-partition.v1"
                                                                     "19:instruction-address3:ram5:04123"));
}

/// Verifies range sets, including an empty range set, and reference sources have distinct canonical project-model keys
/// with exact address scope.
TEST(RuntimeInfrastructureTest, ProjectModelScopedPartitionKeysRoundTripAndRejectAliases) {
    const core::contracts::ProjectModelPartition empty_range_scope{
        core::contracts::ProjectModelPartitionKind::instruction_range, core::Address{}, {}};
    const auto empty_range_key = core::contracts::encode_project_model_partition_key(empty_range_scope);
    ASSERT_TRUE(empty_range_key) << (empty_range_key ? "" : empty_range_key.error().message);
    const auto decoded_empty_range = core::contracts::decode_project_model_partition_key(*empty_range_key);
    ASSERT_TRUE(decoded_empty_range) << (decoded_empty_range ? "" : decoded_empty_range.error().message);
    EXPECT_EQ(*decoded_empty_range, empty_range_scope);

    core::AddressRangeSet ranges;
    ranges.add(core::AddressRange{core::Address{core::AddressSpaceId{"ram"}, 0x7000U},
                                  core::Address{core::AddressSpaceId{"ram"}, 0x700fU}});
    ranges.add(core::AddressRange{core::Address{core::AddressSpaceId{"ram"}, 0x7020U},
                                  core::Address{core::AddressSpaceId{"ram"}, 0x702fU}});
    const core::contracts::ProjectModelPartition range_scope{
        core::contracts::ProjectModelPartitionKind::instruction_range, core::Address{}, ranges.ranges()};
    const auto range_key = core::contracts::encode_project_model_partition_key(range_scope);
    ASSERT_TRUE(range_key) << (range_key ? "" : range_key.error().message);
    const auto decoded_range = core::contracts::decode_project_model_partition_key(*range_key);
    ASSERT_TRUE(decoded_range) << (decoded_range ? "" : decoded_range.error().message);
    EXPECT_EQ(*decoded_range, range_scope);

    const core::contracts::ProjectModelPartition reference_scope{
        core::contracts::ProjectModelPartitionKind::references_from,
        core::Address{core::AddressSpaceId{"ram"}, 0x7008U}};
    const auto reference_key = core::contracts::encode_project_model_partition_key(reference_scope);
    ASSERT_TRUE(reference_key) << (reference_key ? "" : reference_key.error().message);
    const auto decoded_reference = core::contracts::decode_project_model_partition_key(*reference_key);
    ASSERT_TRUE(decoded_reference) << (decoded_reference ? "" : decoded_reference.error().message);
    EXPECT_EQ(*decoded_reference, reference_scope);
    EXPECT_NE(*range_key, *reference_key);

    auto non_normalized = range_scope;
    non_normalized.ranges.push_back(core::AddressRange{core::Address{core::AddressSpaceId{"ram"}, 0x7008U},
                                                       core::Address{core::AddressSpaceId{"ram"}, 0x7010U}});
    EXPECT_FALSE(core::contracts::encode_project_model_partition_key(non_normalized));
    EXPECT_FALSE(core::contracts::decode_project_model_partition_key(*range_key + "x"));
}

/// Verifies instruction-range currentness tracks membership and content while ignoring instructions outside its ranges.
TEST(RuntimeInfrastructureTest, ProjectModelInstructionRangeTracksMembershipContentAndIsolation) {
    const core::ProjectId project_id{"instruction-range-currentness"};
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project_id);
    const core::AddressRange range{core::Address{core::AddressSpaceId{"ram"}, 0x7000U},
                                   core::Address{core::AddressSpaceId{"ram"}, 0x70ffU}};
    const core::contracts::ProjectModelPartition scope{
        core::contracts::ProjectModelPartitionKind::instruction_range, core::Address{}, {range}};
    const auto encoded_scope = core::contracts::encode_project_model_partition_key(scope);
    ASSERT_TRUE(encoded_scope) << (encoded_scope ? "" : encoded_scope.error().message);
    core::contracts::AnalyzerPartitionRead partition{core::contracts::AnalyzerPartitionKind::project_model,
                                                     *encoded_scope, "placeholder", true};
    const auto empty_view = projection->pinned_snapshot();
    const auto absent_token = analysis::current_analyzer_partition_fingerprint(partition, *empty_view);
    ASSERT_TRUE(absent_token) << (absent_token ? "" : absent_token.error().message);
    core::contracts::AnalyzerReadSet read_set{{partition}};
    read_set.partitions.front().content_fingerprint = *absent_token;
    EXPECT_TRUE(analysis::validate_analyzer_read_set_currentness(read_set, *empty_view));

    // Empty range sets are valid negative reads, so their page and fingerprint remain empty even when unrelated
    // instructions are later added.
    const core::contracts::ProjectModelPartition empty_scope{
        core::contracts::ProjectModelPartitionKind::instruction_range, core::Address{}, {}};
    const auto empty_page = empty_view->project_model_partition_page(empty_scope, 0U, 64U);
    ASSERT_TRUE(empty_page) << (empty_page ? "" : empty_page.error().message);
    EXPECT_EQ(empty_page->total_count, 0U);
    EXPECT_TRUE(std::holds_alternative<std::vector<core::Instruction>>(empty_page->rows));
    const auto empty_scope_key = core::contracts::encode_project_model_partition_key(empty_scope);
    ASSERT_TRUE(empty_scope_key) << (empty_scope_key ? "" : empty_scope_key.error().message);
    const core::contracts::AnalyzerPartitionRead empty_partition{core::contracts::AnalyzerPartitionKind::project_model,
                                                                 *empty_scope_key, "placeholder", true};
    const auto empty_scope_token = analysis::current_analyzer_partition_fingerprint(empty_partition, *empty_view);
    ASSERT_TRUE(empty_scope_token) << (empty_scope_token ? "" : empty_scope_token.error().message);

    core::Instruction unrelated;
    unrelated.key = core::InstructionKey{core::EntityId{"instruction-outside-range"},
                                         core::Address{range.start.space, range.end.offset + 1U}};
    unrelated.length = 1U;
    unrelated.bytes = core::Bytes{std::vector<std::uint8_t>{0x90U}};
    unrelated.mnemonic = "nop";
    unrelated.assembly = "nop";
    ASSERT_TRUE(projection->apply(make_projection_test_envelope(
        core::events::listing_state_changed(project_id, unrelated, core::CorrelationId{"range-currentness"}), 1U,
        "range-unrelated-instruction")));
    EXPECT_TRUE(analysis::validate_analyzer_read_set_currentness(read_set, *projection->pinned_snapshot()));
    const core::contracts::AnalyzerReadSet empty_range_read{
        {{empty_partition.kind, *empty_scope_key, *empty_scope_token, true}}};
    EXPECT_TRUE(analysis::validate_analyzer_read_set_currentness(empty_range_read, *projection->pinned_snapshot()));

    core::Instruction target = unrelated;
    target.key = core::InstructionKey{core::EntityId{"instruction-in-range"},
                                      core::Address{range.start.space, range.start.offset + 4U}};
    target.bytes = core::Bytes{std::vector<std::uint8_t>{0x48U, 0x89U}};
    target.length = 2U;
    target.mnemonic = "mov";
    target.assembly = "mov rax, rbx";
    ASSERT_TRUE(projection->apply(make_projection_test_envelope(
        core::events::listing_state_changed(project_id, target, core::CorrelationId{"range-currentness"}), 2U,
        "range-target-instruction")));
    const auto target_view = projection->pinned_snapshot();
    const auto stale_membership = analysis::validate_analyzer_read_set_currentness(read_set, *target_view);
    ASSERT_FALSE(stale_membership);
    EXPECT_EQ(stale_membership.error().code, core::DiagnosticCode::conflict);

    const auto target_token = analysis::current_analyzer_partition_fingerprint(partition, *target_view);
    ASSERT_TRUE(target_token) << (target_token ? "" : target_token.error().message);
    read_set.partitions.front().content_fingerprint = *target_token;
    EXPECT_TRUE(analysis::validate_analyzer_read_set_currentness(read_set, *target_view));
    target.assembly = "mov rax, rcx";
    ASSERT_TRUE(projection->apply(make_projection_test_envelope(
        core::events::listing_state_changed(project_id, target, core::CorrelationId{"range-currentness"}), 3U,
        "range-edited-instruction")));
    const auto stale_content =
        analysis::validate_analyzer_read_set_currentness(read_set, *projection->pinned_snapshot());
    ASSERT_FALSE(stale_content);
    EXPECT_EQ(stale_content.error().code, core::DiagnosticCode::conflict);
    const core::contracts::AnalyzerReadSet original_read{{{partition.kind, *encoded_scope, *absent_token, true}}};
    EXPECT_TRUE(analysis::validate_analyzer_read_set_currentness(original_read, *empty_view));
}

/// Verifies range pages stay bounded across the 64-row boundary and reject inconsistent provider page shapes.
TEST(RuntimeInfrastructureTest, ProjectModelInstructionRangePagesAreBoundedAndValidated) {
    constexpr std::size_t instruction_count{70U};
    const core::ProjectId project_id{"instruction-range-pages"};
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project_id);
    std::vector<core::events::EventEnvelope> events;
    events.reserve(instruction_count);
    for (std::size_t index = 0U; index < instruction_count; ++index) {
        core::Instruction instruction;
        const auto offset = 0x8000U + index;
        instruction.key = core::InstructionKey{core::EntityId{"range-page-" + std::to_string(index)},
                                               core::Address{core::AddressSpaceId{"ram"}, offset}};
        instruction.length = 1U;
        instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0x90U}};
        instruction.mnemonic = "nop";
        instruction.assembly = "nop";
        events.push_back(make_projection_test_envelope(
            core::events::listing_state_changed(project_id, instruction, core::CorrelationId{"range-pages"}),
            index + 1U, "range-page-event-" + std::to_string(index)));
    }
    ASSERT_TRUE(projection->apply_batch(events));
    const core::contracts::ProjectModelPartition scope{
        core::contracts::ProjectModelPartitionKind::instruction_range,
        core::Address{},
        {core::AddressRange{core::Address{core::AddressSpaceId{"ram"}, 0x8000U},
                            core::Address{core::AddressSpaceId{"ram"}, 0x80ffU}}}};
    const auto query = projection->pinned_snapshot();
    const auto first_page = query->project_model_partition_page(scope, 0U, 64U);
    ASSERT_TRUE(first_page) << (first_page ? "" : first_page.error().message);
    EXPECT_EQ(first_page->total_count, instruction_count);
    EXPECT_EQ(std::get<std::vector<core::Instruction>>(first_page->rows).size(), 64U);
    ASSERT_TRUE(core::contracts::validate_project_model_partition_page(*first_page, scope.kind, 0U, 64U));
    const auto second_page = query->project_model_partition_page(scope, 64U, 64U);
    ASSERT_TRUE(second_page) << (second_page ? "" : second_page.error().message);
    EXPECT_EQ(std::get<std::vector<core::Instruction>>(second_page->rows).size(), 6U);
    ASSERT_TRUE(
        core::contracts::validate_project_model_partition_page(*second_page, scope.kind, 64U, 64U, instruction_count));
    auto malformed = *second_page;
    malformed.total_count += 1U;
    EXPECT_FALSE(
        core::contracts::validate_project_model_partition_page(malformed, scope.kind, 64U, 64U, instruction_count));

    const auto encoded_scope = core::contracts::encode_project_model_partition_key(scope);
    ASSERT_TRUE(encoded_scope);
    const core::contracts::AnalyzerPartitionRead partition{core::contracts::AnalyzerPartitionKind::project_model,
                                                           *encoded_scope, "placeholder", true};
    const auto token = analysis::current_analyzer_partition_fingerprint(partition, *query);
    EXPECT_TRUE(token) << (token ? "" : token.error().message);
}

/// Verifies instruction-range providers reject oversized scopes before copying a partial page.
TEST(RuntimeInfrastructureTest, ProjectModelInstructionPartitionPagesRejectOversizedQueries) {
    constexpr std::size_t oversized_count{core::contracts::maximum_project_model_partition_rows + 1U};
    std::shared_mutex mutex;
    core::Revision revision{};
    std::map<std::string, std::uint64_t> modified_at;
    std::map<core::Address, core::Instruction> instructions;
    std::map<core::EntityId, core::FunctionSnapshot> functions;
    std::map<core::EntityId, core::DataObject> data_objects;
    std::map<core::EntityId, core::MemoryRegion> regions;
    std::map<core::EntityId, core::Symbol> symbols;
    const core::Address source{core::AddressSpaceId{"ram"}, 0xA000U};
    for (std::size_t index = 0U; index < oversized_count; ++index) {
        const auto address = core::Address{source.space, source.offset + index};
        core::Instruction instruction;
        instruction.key =
            core::InstructionKey{core::EntityId{"over-limit-instruction-" + std::to_string(index)}, address};
        instructions.emplace(address, std::move(instruction));
    }
    std::map<std::string, std::shared_ptr<const core::DataTypeDescriptor>> types;
    std::map<std::string, core::GeneratedSourceFile> generated_source_files;
    const projections::software_model::query::QueryContext context{
        mutex, revision, modified_at, instructions, functions, data_objects, regions, symbols, types,
        generated_source_files};
    const core::contracts::ProjectModelPartition instruction_scope{
        core::contracts::ProjectModelPartitionKind::instruction_range,
        core::Address{},
        {core::AddressRange{source, core::Address{source.space, source.offset + oversized_count - 1U}}}};
    const auto instruction_page = projections::software_model::query::SoftwareModelQuery::partition_page(
        context, instruction_scope, 0U, core::contracts::maximum_project_model_enumeration_page_size);
    ASSERT_FALSE(instruction_page);
    EXPECT_EQ(instruction_page.error().code, core::DiagnosticCode::resource_unavailable);

}

/// Verifies references-from keys and empty negative reads are isolated to the exact source address.
TEST(RuntimeInfrastructureTest, ProjectModelReferencesFromCurrentnessIsAddressScoped) {
    const core::ProjectId project_id{"references-from-currentness"};
    const auto directory = temporary_project_path("references-from-currentness");
    auto projection_store = std::make_shared<storage::SqliteProjectionStore>(directory / "projection.sqlite");
    ASSERT_TRUE(projection_store->open(project_id));
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project_id, projection_store);
    const core::Address source{core::AddressSpaceId{"ram"}, 0x9100U};
    const core::contracts::ProjectModelPartition scope{core::contracts::ProjectModelPartitionKind::references_from,
                                                       source};
    const auto encoded_scope = core::contracts::encode_project_model_partition_key(scope);
    ASSERT_TRUE(encoded_scope) << (encoded_scope ? "" : encoded_scope.error().message);
    const core::contracts::AnalyzerPartitionRead partition{core::contracts::AnalyzerPartitionKind::project_model,
                                                           *encoded_scope, "placeholder", true};
    const auto initial_view = projection->pinned_snapshot();
    const auto empty_token = analysis::current_analyzer_partition_fingerprint(partition, *initial_view);
    ASSERT_TRUE(empty_token) << (empty_token ? "" : empty_token.error().message);
    const core::contracts::AnalyzerReadSet read_set{{{partition.kind, partition.stable_key, *empty_token, true}}};
    EXPECT_TRUE(analysis::validate_analyzer_read_set_currentness(read_set, *initial_view));
    const auto empty_page = initial_view->project_model_partition_page(scope, 0U, 64U);
    ASSERT_TRUE(empty_page) << (empty_page ? "" : empty_page.error().message);
    EXPECT_EQ(empty_page->total_count, 0U);
    ASSERT_TRUE(core::contracts::validate_project_model_partition_page(*empty_page, scope.kind, 0U, 64U));

    core::Instruction unrelated;
    unrelated.key = core::InstructionKey{core::EntityId{"references-unrelated-instruction"},
                                         core::Address{source.space, source.offset + 1U}};
    unrelated.length = 1U;
    unrelated.bytes = core::Bytes{std::vector<std::uint8_t>{0x90U}};
    unrelated.mnemonic = "nop";
    unrelated.assembly = "nop";
    const auto unrelated_event = make_projection_test_envelope(
        core::events::listing_state_changed(project_id, unrelated, core::CorrelationId{"reference-source"}), 1U,
        "references-unrelated-event");
    ASSERT_TRUE(projection_store->persist(unrelated_event));
    ASSERT_TRUE(projection->apply(unrelated_event));
    EXPECT_TRUE(analysis::validate_analyzer_read_set_currentness(read_set, *projection->pinned_snapshot()));
    const auto other_source_key = core::contracts::encode_project_model_partition_key(
        core::contracts::ProjectModelPartition{core::contracts::ProjectModelPartitionKind::references_from,
                                               core::Address{source.space, source.offset + 1U}});
    ASSERT_TRUE(other_source_key);
    EXPECT_NE(*encoded_scope, *other_source_key);

    core::contracts::ProjectModelPartitionPage wrong_family{core::contracts::ProjectModelPartitionKind::references_from,
                                                            0U, 1U, std::vector<core::Instruction>{}};
    EXPECT_FALSE(core::contracts::validate_project_model_partition_page(
        wrong_family, core::contracts::ProjectModelPartitionKind::references_from, 0U, 1U));
}

/// Verifies whole-collection partition keys round-trip and reject non-canonical or unsupported scopes.
TEST(RuntimeInfrastructureTest, ProjectModelEnumerationKeysAreVersionedAndCanonical) {
    const std::vector<core::contracts::ProjectModelEnumerationKind> kinds{
        core::contracts::ProjectModelEnumerationKind::functions,
        core::contracts::ProjectModelEnumerationKind::instructions,
        core::contracts::ProjectModelEnumerationKind::data_objects,
        core::contracts::ProjectModelEnumerationKind::symbols,
        core::contracts::ProjectModelEnumerationKind::memory_regions,
        core::contracts::ProjectModelEnumerationKind::data_types};
    for (const auto kind : kinds) {
        const core::contracts::ProjectModelEnumeration enumeration{kind};
        const auto encoded = core::contracts::encode_project_model_enumeration_key(enumeration);
        ASSERT_TRUE(encoded) << (encoded ? "" : encoded.error().message);
        const auto decoded = core::contracts::decode_project_model_enumeration_key(*encoded);
        ASSERT_TRUE(decoded) << (decoded ? "" : decoded.error().message);
        EXPECT_EQ(*decoded, enumeration);
    }
    EXPECT_FALSE(core::contracts::decode_project_model_enumeration_key("project-model-enumeration.v1"));
    EXPECT_FALSE(core::contracts::decode_project_model_enumeration_key("project-model-enumeration.v101:functions"));
    EXPECT_FALSE(core::contracts::decode_project_model_enumeration_key("project-model-enumeration.v18:functionsx"));
    EXPECT_FALSE(core::contracts::decode_project_model_enumeration_key("project-model-enumeration.v18:unknowns"));
}

/// Verifies page providers copy stable bounded slices and the fingerprint consumes every row across page boundaries.
TEST(RuntimeInfrastructureTest, ProjectModelEnumerationPagesAreStableAndBounded) {
    constexpr std::size_t row_count{130U};
    const core::ProjectId project_id{"model-enumeration-pages"};
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project_id);
    std::vector<core::events::EventEnvelope> events;
    events.reserve(row_count);
    for (std::size_t index = 0U; index < row_count; ++index) {
        core::Symbol symbol;
        symbol.id = core::EntityId{"page-symbol-" + std::to_string(index)};
        symbol.name = "symbol-" + std::to_string(index);
        events.push_back(make_projection_test_envelope(
            core::events::symbol_state_changed(project_id, symbol, core::CorrelationId{"model-enumeration-pages"}),
            index + 1U, "page-symbol-event-" + std::to_string(index)));
    }
    ASSERT_TRUE(projection->apply_batch(events));
    const auto query = projection->pinned_snapshot();
    const core::contracts::ProjectModelEnumeration enumeration{core::contracts::ProjectModelEnumerationKind::symbols};
    std::size_t offset{};
    std::vector<std::string> observed_ids;
    while (true) {
        auto page = query->project_model_enumeration_page(enumeration, offset,
                                                          core::contracts::maximum_project_model_enumeration_page_size);
        ASSERT_TRUE(page) << (page ? "" : page.error().message);
        ASSERT_TRUE(core::contracts::validate_project_model_enumeration_page(
            *page, enumeration.kind, offset, core::contracts::maximum_project_model_enumeration_page_size,
            offset == 0U ? std::nullopt : std::optional<std::size_t>{row_count}));
        ASSERT_EQ(page->total_count, row_count);
        const auto* symbols = std::get_if<std::vector<core::Symbol>>(&page->rows);
        ASSERT_NE(symbols, nullptr);
        EXPECT_LE(symbols->size(), core::contracts::maximum_project_model_enumeration_page_size);
        for (const auto& symbol : *symbols)
            observed_ids.push_back(symbol.id.value());
        offset += symbols->size();
        if (offset == row_count)
            break;
        ASSERT_FALSE(symbols->empty());
    }
    ASSERT_EQ(observed_ids.size(), row_count);
    EXPECT_TRUE(std::ranges::is_sorted(observed_ids));

    const auto key = core::contracts::encode_project_model_enumeration_key(enumeration);
    ASSERT_TRUE(key) << (key ? "" : key.error().message);
    const core::contracts::AnalyzerPartitionRead read{core::contracts::AnalyzerPartitionKind::project_model, *key, "",
                                                      true};
    const auto fingerprint = analysis::current_analyzer_partition_fingerprint(read, *query);
    ASSERT_TRUE(fingerprint) << (fingerprint ? "" : fingerprint.error().message);
}

/// Verifies analysis memory-region catalogs page past one SQLite enumeration batch without exceeding the cap.
TEST(RuntimeInfrastructureTest, ProjectMemoryRegionCatalogReadsMultipleBoundedPages) {
    constexpr std::size_t row_count{core::contracts::maximum_project_model_enumeration_page_size + 73U};
    const core::ProjectId project_id{"memory-region-catalog-pages"};
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project_id);
    std::vector<core::events::EventEnvelope> events;
    events.reserve(row_count);
    const core::AddressSpaceId ram_space{"ram"};
    for (std::size_t index{}; index < row_count; ++index) {
        const auto start = 0x10000U + static_cast<std::uint64_t>(index) * 0x1000U;
        core::MemoryRegion region;
        region.id = core::EntityId{"memory-region-" + std::to_string(index)};
        region.range = core::AddressRange{core::Address{ram_space, start},
                                          core::Address{ram_space, start + 0xFFFU}};
        region.name = "section-" + std::to_string(index);
        region.permissions = {true, false, true};
        region.initialized = true;
        region.provenance = "bounded-catalog-test";
        events.push_back(make_projection_test_envelope(
            core::events::memory_state_changed(project_id, region,
                                               core::CorrelationId{"memory-region-catalog-pages"}),
            index + 1U, "memory-region-event-" + std::to_string(index)));
    }
    ASSERT_TRUE(projection->apply_batch(events));

    const auto query = projection->pinned_snapshot();
    const auto catalog = core::contracts::read_project_memory_region_catalog(*query);
    ASSERT_TRUE(catalog) << (catalog ? "" : catalog.error().message);
    ASSERT_EQ(catalog->size(), row_count);
    std::set<std::string, std::less<>> observed_ids;
    for (const auto& region : *catalog)
        observed_ids.emplace(region.id.value());
    EXPECT_EQ(observed_ids.size(), row_count);
    EXPECT_TRUE(observed_ids.contains("memory-region-0"));
    EXPECT_TRUE(observed_ids.contains("memory-region-" + std::to_string(row_count - 1U)));
}

/// Verifies identical importer and PE-loader rows resolve to one region with the stronger header flag retained.
TEST(RuntimeInfrastructureTest, ProjectMemoryRegionCatalogCollapsesEquivalentImportedAndLoaderRows) {
    const core::ProjectId project_id{"memory-region-canonicalization"};
    const core::CorrelationId correlation{"memory-region-canonicalization"};
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project_id);

    core::MemoryRegion imported_region;
    imported_region.id = core::EntityId{"memory_bytes:0"};
    imported_region.range = core::AddressRange{
        core::Address{core::AddressSpaceId{"ram"}, 0x140000000U},
        core::Address{core::AddressSpaceId{"ram"}, 0x1400003FFU}};
    imported_region.name = "Headers";
    imported_region.permissions = core::MemoryPermissions{true, false, false};
    imported_region.initialized = true;
    imported_region.file_backed = true;
    imported_region.provenance = "ghidra_gzf";
    imported_region.content_object_id = std::string(64U, 'a');
    imported_region.content_object_namespace = "project-memory";
    imported_region.content_object_schema_version = 1U;
    imported_region.content_object_byte_length = 0x400U;

    core::MemoryRegion loader_region = imported_region;
    loader_region.id = core::EntityId{"memory-0"};
    loader_region.headers = true;
    loader_region.provenance = "pe_loader";

    const std::array events{
        make_projection_test_envelope(
            core::events::memory_state_changed(project_id, imported_region, correlation), 1U,
            "canonical-imported-memory-region"),
        make_projection_test_envelope(
            core::events::memory_state_changed(project_id, loader_region, correlation), 2U,
            "canonical-loader-memory-region"),
    };
    ASSERT_TRUE(projection->apply_batch(events));

    const auto snapshot = projection->pinned_snapshot();
    const auto catalog = core::contracts::read_project_memory_region_catalog(*snapshot);
    ASSERT_TRUE(catalog) << (catalog ? "" : catalog.error().message);
    ASSERT_EQ(catalog->size(), 1U);
    EXPECT_EQ(catalog->front().range, loader_region.range);
    EXPECT_TRUE(catalog->front().headers);
    EXPECT_EQ(catalog->front().content_object_id, loader_region.content_object_id);
}

/// Verifies malformed page identity, counts, row variants, and limits fail closed before a fingerprint is trusted.
TEST(RuntimeInfrastructureTest, ProjectModelEnumerationPageValidatorRejectsMalformedResponses) {
    using Kind = core::contracts::ProjectModelEnumerationKind;
    using Page = core::contracts::ProjectModelEnumerationPage;
    constexpr std::size_t limit{2U};
    /// Builds the canonical two-symbol response used as the valid reference shape for malformed cases.
    const auto valid_page = [] {
        core::Symbol first;
        first.id = core::EntityId{"a"};
        core::Symbol second;
        second.id = core::EntityId{"b"};
        return Page{Kind::symbols, 0U, 2U, std::vector<core::Symbol>{first, second}};
    };
    const auto valid = valid_page();
    EXPECT_TRUE(core::contracts::validate_project_model_enumeration_page(valid, Kind::symbols, 0U, limit));

    auto wrong_kind = valid;
    wrong_kind.kind = Kind::functions;
    EXPECT_FALSE(core::contracts::validate_project_model_enumeration_page(wrong_kind, Kind::symbols, 0U, limit));
    EXPECT_FALSE(core::contracts::validate_project_model_enumeration_page(valid, Kind::symbols, 1U, limit));
    EXPECT_FALSE(core::contracts::validate_project_model_enumeration_page(valid, Kind::symbols, 0U, limit, 3U));

    auto wrong_variant = valid;
    wrong_variant.rows = std::vector<core::Instruction>{};
    EXPECT_FALSE(core::contracts::validate_project_model_enumeration_page(wrong_variant, Kind::symbols, 0U, limit));
    auto short_page = valid;
    std::get<std::vector<core::Symbol>>(short_page.rows).pop_back();
    EXPECT_FALSE(core::contracts::validate_project_model_enumeration_page(short_page, Kind::symbols, 0U, limit));
    EXPECT_FALSE(core::contracts::validate_project_model_enumeration_page(
        valid, Kind::symbols, 0U, core::contracts::maximum_project_model_enumeration_page_size + 1U));
}

/// Verifies collection membership/content currentness is scoped per model family and remains stable across unrelated
/// commits.
TEST(RuntimeInfrastructureTest, ProjectModelEnumerationTracksMembershipAndScopedRowChanges) {
    const core::ProjectId project_id{"model-enumeration-currentness"};
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project_id);
    const auto empty_view = projection->pinned_snapshot();
    const std::vector<core::contracts::ProjectModelEnumerationKind> kinds{
        core::contracts::ProjectModelEnumerationKind::functions,
        core::contracts::ProjectModelEnumerationKind::instructions,
        core::contracts::ProjectModelEnumerationKind::data_objects,
        core::contracts::ProjectModelEnumerationKind::symbols,
        core::contracts::ProjectModelEnumerationKind::memory_regions,
        core::contracts::ProjectModelEnumerationKind::data_types};
    std::map<core::contracts::ProjectModelEnumerationKind, core::contracts::AnalyzerPartitionRead> reads;
    for (const auto kind : kinds) {
        const auto key = core::contracts::encode_project_model_enumeration_key({kind});
        ASSERT_TRUE(key) << (key ? "" : key.error().message);
        core::contracts::AnalyzerPartitionRead read{core::contracts::AnalyzerPartitionKind::project_model, *key, "",
                                                    true};
        const auto token = analysis::current_analyzer_partition_fingerprint(read, *empty_view);
        ASSERT_TRUE(token) << (token ? "" : token.error().message);
        read.content_fingerprint = *token;
        reads.emplace(kind, std::move(read));
    }

    // This helper validates a single collection so one stale family cannot hide another family's result.
    const auto is_current = [&](core::contracts::ProjectModelEnumerationKind kind,
                                const core::contracts::IProjectQuery& query) {
        core::contracts::AnalyzerReadSet read_set{{reads.at(kind)}};
        return analysis::validate_analyzer_read_set_currentness(read_set, query).has_value();
    };
    core::FunctionSnapshot function;
    function.key =
        core::FunctionKey{core::EntityId{"enum-function"}, core::Address{core::AddressSpaceId{"ram"}, 0x8100U}};
    function.name = "FUN_8100";
    function.analysis_status = "decoded";
    function.body.add(core::AddressRange{function.key.entry,
                                         core::Address{function.key.entry.space, function.key.entry.offset + 1U}});
    core::Instruction instruction;
    instruction.key =
        core::InstructionKey{core::EntityId{"enum-instruction"}, core::Address{core::AddressSpaceId{"ram"}, 0x8200U}};
    instruction.length = 1U;
    instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0x90U}};
    instruction.mnemonic = "nop";
    instruction.assembly = "nop";
    core::Symbol symbol;
    symbol.id = core::EntityId{"enum-symbol"};
    symbol.address = function.key.entry;
    symbol.name = "initial-name";
    core::MemoryRegion region;
    region.id = core::EntityId{"enum-region"};
    region.range = core::AddressRange{function.key.entry,
                                      core::Address{function.key.entry.space, function.key.entry.offset + 0x20U}};
    region.name = "image-region";
    region.permissions.readable = true;
    region.initialized = true;
    region.headers = true;
    region.file_backed = true;
    region.artifact_range = std::pair<std::uint64_t, std::uint64_t>{0x40U, 0x20U};
    region.artifact_range_state = core::FactState::present;
    region.provenance = "primary-image-loader";
    core::DataObject data_object;
    data_object.id = core::EntityId{"enum-data-object"};
    data_object.range = core::AddressRange{function.key.entry,
                                           core::Address{function.key.entry.space, function.key.entry.offset + 3U}};
    data_object.type_state = core::FactState::unavailable;
    data_object.value_state = core::FactState::empty;
    data_object.selection = core::CandidateSelectionState::selected;
    data_object.provenance = "user-selection";
    core::DataTypeDescriptor type;
    type.id = "enum-type";
    type.name = "EnumType";
    type.kind = core::DataTypeKind::structure;
    type.size = 4U;
    type.alignment = 4U;
    std::vector<core::events::EventEnvelope> events;
    events.push_back(make_projection_test_envelope(
        core::events::function_state_changed(project_id, function, core::CorrelationId{"enum-currentness"}, "test"), 1U,
        "enum-function-one"));
    events.push_back(make_projection_test_envelope(
        core::events::listing_state_changed(project_id, instruction, core::CorrelationId{"enum-currentness"}), 2U,
        "enum-instruction-two"));
    events.push_back(make_projection_test_envelope(
        core::events::symbol_state_changed(project_id, symbol, core::CorrelationId{"enum-currentness"}), 3U,
        "enum-symbol-three"));
    events.push_back(make_projection_test_envelope(
        core::events::memory_state_changed(project_id, region, core::CorrelationId{"enum-currentness"}), 4U,
        "enum-region-four"));
    events.push_back(make_projection_test_envelope(
        core::events::type_state_changed(project_id, type, core::CorrelationId{"enum-currentness"}), 5U,
        "enum-type-five"));
    events.push_back(make_projection_test_envelope(
        core::events::data_object_state_changed(project_id, data_object, core::CorrelationId{"enum-currentness"}), 6U,
        "enum-data-object-six"));
    ASSERT_TRUE(projection->apply_batch(events));
    const auto populated_view = projection->pinned_snapshot();
    for (const auto kind : kinds)
        EXPECT_FALSE(is_current(kind, *populated_view))
            << "Collection membership changed unexpectedly for kind " << std::to_underlying(kind);
    const auto projected_regions = populated_view->memory_regions();
    ASSERT_EQ(projected_regions.size(), 1U);
    EXPECT_TRUE(projected_regions.front().initialized);
    EXPECT_TRUE(projected_regions.front().headers);
    EXPECT_TRUE(projected_regions.front().file_backed);
    EXPECT_EQ(projected_regions.front().artifact_range, region.artifact_range);
    EXPECT_EQ(projected_regions.front().artifact_range_state, core::FactState::present);
    EXPECT_EQ(projected_regions.front().provenance, "primary-image-loader");
    const auto projected_data_objects = populated_view->data_objects();
    ASSERT_EQ(projected_data_objects.size(), 1U);
    EXPECT_EQ(projected_data_objects.front().type_state, core::FactState::unavailable);
    EXPECT_EQ(projected_data_objects.front().value_state, core::FactState::empty);
    EXPECT_EQ(projected_data_objects.front().selection, core::CandidateSelectionState::selected);
    EXPECT_EQ(projected_data_objects.front().provenance, "user-selection");
    // The original empty snapshot must remain an immutable view even after all live collections were populated.
    for (const auto kind : kinds)
        EXPECT_TRUE(is_current(kind, *empty_view));

    // Capture new complete tokens before changing one row at a time so each assertion isolates collection scope.
    for (auto& [kind, read] : reads) {
        const auto token = analysis::current_analyzer_partition_fingerprint(read, *populated_view);
        ASSERT_TRUE(token) << (token ? "" : token.error().message);
        read.content_fingerprint = *token;
    }
    function.name = "FUN_8100_renamed";
    const auto renamed_function = core::events::function_state_changed(
        project_id, function, core::CorrelationId{"enum-currentness"}, "test", "function-rename-8");
    ASSERT_TRUE(projection->apply(make_projection_test_envelope(renamed_function, 8U, "enum-function-eight")));
    const auto renamed_view = projection->pinned_snapshot();
    for (const auto kind : kinds)
        EXPECT_EQ(is_current(kind, *renamed_view), kind != core::contracts::ProjectModelEnumerationKind::functions);

    // A symbol update is visible only to the symbol enumeration, despite advancing the global project revision.
    symbol.name = "renamed-symbol";
    ASSERT_TRUE(projection->apply(make_projection_test_envelope(
        core::events::symbol_state_changed(project_id, symbol, core::CorrelationId{"enum-currentness"}), 9U,
        "enum-symbol-nine")));
    const auto renamed_symbol_view = projection->pinned_snapshot();
    for (const auto kind : kinds)
        EXPECT_EQ(is_current(kind, *renamed_symbol_view),
                  kind != core::contracts::ProjectModelEnumerationKind::functions &&
                      kind != core::contracts::ProjectModelEnumerationKind::symbols);

    // Removing a type invalidates only the type descriptor collection.
    for (auto& [kind, read] : reads) {
        const auto token = analysis::current_analyzer_partition_fingerprint(read, *renamed_symbol_view);
        ASSERT_TRUE(token) << (token ? "" : token.error().message);
        read.content_fingerprint = *token;
    }
    ASSERT_TRUE(projection->apply(make_projection_test_envelope(
        core::events::type_removed(project_id, type.id, core::CorrelationId{"enum-currentness"}), 10U,
        "enum-type-removed-ten")));
    const auto removed_type_view = projection->pinned_snapshot();
    for (const auto kind : kinds)
        EXPECT_EQ(is_current(kind, *removed_type_view), kind != core::contracts::ProjectModelEnumerationKind::data_types);
}

/// Verifies complete collection fingerprints fail closed at both row-count and individual-row byte limits.
TEST(RuntimeInfrastructureTest, ProjectModelEnumerationRejectsOverBudgetCollectionsAndRows) {
    constexpr std::size_t row_limit_plus_one{4097U};
    const core::ProjectId project_id{"model-enumeration-budget"};
    auto projection = std::make_shared<projections::SoftwareModelProjection>(project_id);
    std::vector<core::events::EventEnvelope> events;
    events.reserve(row_limit_plus_one);
    for (std::size_t index = 0; index < row_limit_plus_one; ++index) {
        core::Symbol symbol;
        symbol.id = core::EntityId{"budget-symbol-" + std::to_string(index)};
        symbol.name = "symbol-" + std::to_string(index);
        events.push_back(make_projection_test_envelope(
            core::events::symbol_state_changed(project_id, symbol, core::CorrelationId{"model-enumeration-budget"}),
            index + 1U, "budget-symbol-event-" + std::to_string(index)));
    }
    ASSERT_TRUE(projection->apply_batch(events));
    const auto oversized_page_query = projection->pinned_snapshot();
    auto first_bounded_page = oversized_page_query->project_model_enumeration_page(
        {core::contracts::ProjectModelEnumerationKind::symbols}, 0U,
        core::contracts::maximum_project_model_enumeration_page_size);
    ASSERT_TRUE(first_bounded_page) << (first_bounded_page ? "" : first_bounded_page.error().message);
    ASSERT_EQ(first_bounded_page->total_count, row_limit_plus_one);
    ASSERT_EQ(std::get<std::vector<core::Symbol>>(first_bounded_page->rows).size(),
              core::contracts::maximum_project_model_enumeration_page_size);
    const auto symbols_key =
        core::contracts::encode_project_model_enumeration_key({core::contracts::ProjectModelEnumerationKind::symbols});
    ASSERT_TRUE(symbols_key) << (symbols_key ? "" : symbols_key.error().message);
    core::contracts::AnalyzerPartitionRead symbols_read{core::contracts::AnalyzerPartitionKind::project_model,
                                                        *symbols_key, "", true};
    const auto too_many = analysis::current_analyzer_partition_fingerprint(symbols_read, *oversized_page_query);
    ASSERT_FALSE(too_many);
    EXPECT_EQ(too_many.error().code, core::DiagnosticCode::resource_unavailable);

    auto oversized_projection =
        std::make_shared<projections::SoftwareModelProjection>(core::ProjectId{"model-enumeration-row-budget"});
    core::Symbol oversized_symbol;
    oversized_symbol.id = core::EntityId{"oversized-symbol"};
    oversized_symbol.name = std::string(256U * 1024U, 'x');
    ASSERT_TRUE(oversized_projection->apply(make_projection_test_envelope(
        core::events::symbol_state_changed(core::ProjectId{"model-enumeration-row-budget"}, oversized_symbol,
                                           core::CorrelationId{"model-enumeration-row-budget"}),
        1U, "oversized-symbol-one")));
    const auto too_large =
        analysis::current_analyzer_partition_fingerprint(symbols_read, *oversized_projection->pinned_snapshot());
    ASSERT_FALSE(too_large);
    EXPECT_EQ(too_large.error().code, core::DiagnosticCode::resource_unavailable);

    // Keep each row below its individual cap while forcing the combined canonical collection over 16 MiB.
    constexpr std::size_t aggregate_limit_row_count{66U};
    const core::ProjectId aggregate_project{"model-enumeration-aggregate-budget"};
    auto aggregate_projection = std::make_shared<projections::SoftwareModelProjection>(aggregate_project);
    std::vector<core::events::EventEnvelope> aggregate_events;
    aggregate_events.reserve(aggregate_limit_row_count);
    for (std::size_t index = 0; index < aggregate_limit_row_count; ++index) {
        core::Symbol symbol;
        symbol.id = core::EntityId{"aggregate-budget-symbol-" + std::to_string(index)};
        symbol.name = std::string(252U * 1024U, static_cast<char>('a' + (index % 26U)));
        aggregate_events.push_back(make_projection_test_envelope(
            core::events::symbol_state_changed(aggregate_project, symbol,
                                               core::CorrelationId{"model-enumeration-aggregate-budget"}),
            index + 1U, "aggregate-budget-event-" + std::to_string(index)));
    }
    ASSERT_TRUE(aggregate_projection->apply_batch(aggregate_events));
    const auto aggregate_limit =
        analysis::current_analyzer_partition_fingerprint(symbols_read, *aggregate_projection->pinned_snapshot());
    ASSERT_FALSE(aggregate_limit);
    EXPECT_EQ(aggregate_limit.error().code, core::DiagnosticCode::resource_unavailable);
}







/// Verifies unsupported provider-backed partitions fail closed instead of being assumed current.
TEST(RuntimeInfrastructureTest, AnalyzerReadSetCurrentnessRejectsUnsupportedPartitionFamily) {
    auto projection = std::make_shared<projections::SoftwareModelProjection>(core::ProjectId{"read-set-unsupported"});
    const auto query = projection->pinned_snapshot();
    core::contracts::AnalyzerReadSet read_set;
    read_set.partitions.push_back(core::contracts::AnalyzerPartitionRead{
        core::contracts::AnalyzerPartitionKind::artifact_content, "resource:binary", "opaque-token", true});

    const auto result = analysis::validate_analyzer_read_set_currentness(read_set, *query);
    ASSERT_FALSE(result);
    EXPECT_EQ(result.error().code, core::DiagnosticCode::unsupported);
}

} // namespace
} // namespace recode::runtime::tests
