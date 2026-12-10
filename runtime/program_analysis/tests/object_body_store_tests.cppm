// Module purpose: Verify immutable Global DFG input bodies are indexed in SQLite and checked in ObjectStore.
module;

#include <gtest/gtest.h>

export module recode.runtime.program_analysis.object_body_store_tests;

import recode.core;
import recode.core.contracts.global_dfg;
import recode.observability.telemetry;
import recode.runtime.program_analysis.analysis_catalog;
import recode.runtime.program_analysis.graph_repository;
import recode.runtime.program_analysis.object_body_store;
import recode.runtime.storage.objects.store;
import recode.runtime.storage.sqlite_connection;
import recode.service.global_dfg;
import recode.service.global_dfg.snapshot_codec;
import std;

namespace recode::runtime::program_analysis::tests {
namespace {

namespace objects = recode::runtime::storage::objects;

/// Owns all SQLite/object files created by one body-store scenario.
class ScopedAnalysisStorage final {
public:
    /// Creates a unique temporary root for the projection and immutable objects.
    ScopedAnalysisStorage() {
        static std::atomic_uint64_t next_id{};
        path_ = std::filesystem::temp_directory_path() /
                ("recode-program-analysis-body-store-" + std::to_string(next_id.fetch_add(1U)));
        std::error_code error;
        std::filesystem::remove_all(path_, error);
        error.clear();
        std::filesystem::create_directories(path_, error);
        if (error)
            throw std::runtime_error("Unable to create program-analysis body-store test directory");
    }

    /// Removes only the temporary files owned by this test fixture.
    ~ScopedAnalysisStorage() {
        std::error_code ignored;
        std::filesystem::remove_all(path_, ignored);
    }

    /// Returns the fixture-owned directory.
    [[nodiscard]] const std::filesystem::path& path() const noexcept {
        return path_;
    }

private:
    /// Temporary path containing only this test's disposable databases and packs.
    std::filesystem::path path_;
};

/// Opens the fixture's checked immutable object root.
[[nodiscard]] std::shared_ptr<recode::runtime::storage::objects::ObjectStore>
open_object_store(const std::filesystem::path& root, objects::ObjectStoreFaultInjector fault_injector = {}) {
    auto store = recode::runtime::storage::objects::ObjectStore::open(root / "objects", {}, std::move(fault_injector));
    EXPECT_TRUE(store) << (store ? "" : store.error().message);
    return store ? std::move(*store) : nullptr;
}

/// Opens the disposable SQLite file used as the small locator index.
[[nodiscard]] std::shared_ptr<recode::runtime::storage::SqliteConnection>
open_catalog(const std::filesystem::path& root) {
    auto connection = recode::runtime::storage::SqliteConnection::open(root / "projection.sqlite");
    EXPECT_TRUE(connection) << (connection ? "" : connection.error().message);
    return connection ? std::move(*connection) : nullptr;
}

/// Seeds the indexed project source epoch required by atomic analysis-product publication.
void set_projection_revision(
    const std::shared_ptr<recode::runtime::storage::SqliteConnection>& connection,
    std::string_view project_id, std::uint64_t revision) {
    ASSERT_TRUE(connection->execute(
        "CREATE TABLE IF NOT EXISTS projection_checkpoint(project_id TEXT PRIMARY KEY, sequence INTEGER NOT NULL);"));
    ASSERT_TRUE(connection->execute_cached(
        "INSERT INTO projection_checkpoint(project_id,sequence) VALUES(?,?) "
        "ON CONFLICT(project_id) DO UPDATE SET sequence=excluded.sequence;",
        std::array<std::string, 2U>{std::string{project_id}, std::to_string(revision)}));
}

/// Builds a valid single-instruction canonical Low P-code input for repository-boundary tests.
[[nodiscard]] std::string make_encoded_body(std::string function_identity, std::uint64_t entry_offset,
                                            std::uint64_t body_revision, std::string function_name) {
    using namespace recode::core;
    recode::core::contracts::GlobalDfgFunctionInput input;
    const Address entry{AddressSpaceId{"ram"}, entry_offset};
    input.function.key = FunctionKey{EntityId{std::move(function_identity)}, entry};
    input.function.name = std::move(function_name);
    input.function.body.add(AddressRange{entry, entry});
    input.body_revision = body_revision;
    Instruction instruction;
    instruction.key = InstructionKey{EntityId{"body-store-instruction"}, entry};
    instruction.length = 1U;
    instruction.bytes = Bytes{std::vector<std::uint8_t>{0x90U}};
    instruction.mnemonic = "NOP";
    instruction.assembly = "NOP";
    instruction.architecture = "x86";
    instruction.pcode.instruction = entry;
    input.instructions.push_back(std::move(instruction));
    const auto encoded = recode::services::global_dfg::encode_global_dfg_function_input(input);
    if (!encoded)
        throw std::runtime_error("Unable to encode valid Global DFG body-store fixture: " + encoded.error().message);
    return *encoded;
}

/// Creates one stable one-byte instruction carrying exactly the supplied Low P-code operation.
/// @param function_name Stable fixture function identity used to derive the instruction entity.
/// @param address_offset Instruction address in the fixture's `ram` code space.
/// @param pcode Canonical machine operation preserved by the durable body codec.
/// @param flow Optional decoded control-flow fact associated with the instruction.
/// @return Value-owned instruction suitable for a synthetic runtime integration scenario.
[[nodiscard]] recode::core::Instruction make_low_pcode_instruction(
    std::string_view function_name, std::uint64_t address_offset, recode::core::PcodeOp pcode,
    recode::core::FlowInfo flow = {}) {
    using namespace recode::core;
    const Address address{AddressSpaceId{"ram"}, address_offset};
    Instruction instruction;
    instruction.key = InstructionKey{
        EntityId{std::string{function_name} + ".instruction." + std::to_string(address_offset)}, address};
    instruction.length = 1U;
    instruction.bytes = Bytes{std::vector<std::uint8_t>{0x90U}};
    instruction.mnemonic = "fixture";
    instruction.assembly = "hand-authored Low P-code";
    instruction.architecture = "x86-64";
    instruction.flow = std::move(flow);
    instruction.pcode.instruction = address;
    instruction.pcode.operations.push_back(std::move(pcode));
    return instruction;
}

/// Creates a complete canonical input with explicit Low P-code instructions and no source-level type information.
/// @param function_name Stable function identity and display name.
/// @param entry_offset Function entry address.
/// @param instructions Exact machine-derived instruction snapshots retained by the Global DFG body store.
/// @return Portable service input used by runtime persistence and cold-reload tests.
[[nodiscard]] recode::core::contracts::GlobalDfgFunctionInput make_low_pcode_function(
    std::string function_name, std::uint64_t entry_offset,
    std::vector<recode::core::Instruction> instructions) {
    using namespace recode::core;
    contracts::GlobalDfgFunctionInput input;
    input.function.key = FunctionKey{EntityId{function_name}, Address{AddressSpaceId{"ram"}, entry_offset}};
    input.function.name = function_name;
    input.function.source = "direct Low P-code runtime fixture";
    input.function.instruction_starts.reserve(instructions.size());
    for (const auto& instruction : instructions)
        input.function.instruction_starts.push_back(instruction.key.address.offset);
    input.instructions = std::move(instructions);
    input.body_revision = 1U;
    input.cfg_successors_complete = true;
    return input;
}

/// Returns the canonical catalog identity used by generation membership and body-store lookups.
[[nodiscard]] std::string stable_function_key(const recode::core::FunctionKey& function) {
    return function.entity.value() + "@" + function.entry.space.name() + ":" +
           std::to_string(function.entry.offset);
}

/// Builds the first revision used by the single-function body-store scenario.
[[nodiscard]] std::string make_encoded_body(std::string function_name) {
    return make_encoded_body("body-store-function", 0x401000U, 17U, std::move(function_name));
}

TEST(ProgramAnalysisObjectBodyStore, DurableRoundTripConflictEraseAndTelemetry) {
    ScopedAnalysisStorage directory;
    auto object_store = open_object_store(directory.path());
    ASSERT_TRUE(object_store);
    auto catalog = open_catalog(directory.path());
    ASSERT_TRUE(catalog);
    auto opened = ObjectStoreGlobalDfgFunctionBodyStore::open(object_store, catalog);
    ASSERT_TRUE(opened) << (opened ? "" : opened.error().message);
    auto body_store = std::move(*opened);

    const std::string locator(64U, 'a');
    const auto record = make_encoded_body("body-store-function");
    const auto different_record = make_encoded_body("different-function-name");
    const std::string newer_locator(64U, 'b');
    const auto newer_record = make_encoded_body("body-store-function", 0x401000U, 18U, "newer-body");
    const std::string other_locator(64U, 'c');
    const auto other_record = make_encoded_body("other-body-store-function", 0x402000U, 23U, "other-function");
    std::vector<recode::observability::telemetry::CapturedSpanRecord> captured;
    {
        recode::observability::telemetry::SpanCaptureScope spans;
        const auto written = body_store->write_function_body_record(locator, record);
        ASSERT_TRUE(written) << (written ? "" : written.error().message);
        const auto same = body_store->write_function_body_record(locator, record);
        ASSERT_TRUE(same) << (same ? "" : same.error().message);
        ASSERT_TRUE(body_store->write_function_body_record(newer_locator, newer_record));
        ASSERT_TRUE(body_store->write_function_body_record(other_locator, other_record));
        const auto conflicting = body_store->write_function_body_record(locator, different_record);
        ASSERT_FALSE(conflicting);
        EXPECT_EQ(conflicting.error().code, recode::core::DiagnosticCode::conflict);
        const auto loaded = body_store->read_function_body_record(locator);
        ASSERT_TRUE(loaded) << (loaded ? "" : loaded.error().message);
        EXPECT_EQ(*loaded, record);
        const auto latest = body_store->latest_function_body_record(
            recode::core::FunctionKey{recode::core::EntityId{"body-store-function"},
                                      recode::core::Address{recode::core::AddressSpaceId{"ram"}, 0x401000U}});
        ASSERT_TRUE(latest) << (latest ? "" : latest.error().message);
        ASSERT_TRUE(latest->has_value());
        EXPECT_EQ(latest->value().locator, newer_locator);
        EXPECT_EQ(latest->value().body_revision, 18U);
        EXPECT_EQ(latest->value().source_body_revision, 18U);
        const auto exact_source = body_store->find_function_body_record(
            recode::core::FunctionKey{recode::core::EntityId{"body-store-function"},
                                      recode::core::Address{recode::core::AddressSpaceId{"ram"}, 0x401000U}},
            17U);
        ASSERT_TRUE(exact_source) << (exact_source ? "" : exact_source.error().message);
        ASSERT_TRUE(exact_source->has_value());
        EXPECT_EQ(exact_source->value().locator, locator);
        const auto first_page = body_store->function_body_page(std::nullopt, 1U);
        ASSERT_TRUE(first_page) << (first_page ? "" : first_page.error().message);
        ASSERT_EQ(first_page->entries.size(), 1U);
        EXPECT_EQ(first_page->entries.front().function_key,
                  "body-store-function@ram:4198400");
        EXPECT_TRUE(first_page->has_more);
        ASSERT_TRUE(first_page->next_function_key);
        const auto second_page = body_store->function_body_page(*first_page->next_function_key, 1U);
        ASSERT_TRUE(second_page) << (second_page ? "" : second_page.error().message);
        ASSERT_EQ(second_page->entries.size(), 1U);
        EXPECT_EQ(second_page->entries.front().function_key,
                  "other-body-store-function@ram:4202496");
        EXPECT_FALSE(second_page->has_more);
        captured = spans.snapshot_spans();
    }
    EXPECT_TRUE(std::ranges::any_of(captured, [](const auto& span) {
        return span.name == "program_analysis.dfg_body_store.write";
    }));
    EXPECT_TRUE(std::ranges::any_of(captured, [](const auto& span) {
        return span.name == "program_analysis.dfg_body_store.read";
    }));
    EXPECT_TRUE(std::ranges::any_of(captured, [](const auto& span) {
        return span.name == "program_analysis.dfg_body_store.lookup_function";
    }));

    // Reopening the catalog connection must preserve the indexed mapping and make the same checked bytes readable.
    body_store.reset();
    catalog.reset();
    auto reopened_catalog = open_catalog(directory.path());
    ASSERT_TRUE(reopened_catalog);
    auto reopened_store = ObjectStoreGlobalDfgFunctionBodyStore::open(object_store, reopened_catalog);
    ASSERT_TRUE(reopened_store) << (reopened_store ? "" : reopened_store.error().message);
    const auto after_reopen = (*reopened_store)->read_function_body_record(newer_locator);
    ASSERT_TRUE(after_reopen) << (after_reopen ? "" : after_reopen.error().message);
    EXPECT_EQ(*after_reopen, newer_record);
    const auto latest_after_reopen = (*reopened_store)->latest_function_body_record(
        recode::core::FunctionKey{recode::core::EntityId{"body-store-function"},
                                  recode::core::Address{recode::core::AddressSpaceId{"ram"}, 0x401000U}});
    ASSERT_TRUE(latest_after_reopen) << (latest_after_reopen ? "" : latest_after_reopen.error().message);
    ASSERT_TRUE(latest_after_reopen->has_value());
    EXPECT_EQ(latest_after_reopen->value().locator, newer_locator);
    EXPECT_EQ(latest_after_reopen->value().source_body_revision, 18U);

    const auto restore_page = (*reopened_store)->function_body_page(std::nullopt, 8U);
    ASSERT_TRUE(restore_page) << (restore_page ? "" : restore_page.error().message);
    const auto indexed_body = std::ranges::find_if(restore_page->entries, [](const auto& entry) {
        return entry.function_key == "body-store-function@ram:4198400";
    });
    ASSERT_NE(indexed_body, restore_page->entries.end());
    recode::core::contracts::GlobalDfgServiceOptions options;
    auto fresh_service = recode::services::global_dfg::make_global_dfg_service(std::move(options));
    std::vector<recode::observability::telemetry::CapturedSpanRecord> restore_spans;
    std::shared_ptr<const recode::core::contracts::GlobalDfgLocalGraph> restored_graph;
    {
        recode::observability::telemetry::SpanCaptureScope spans;
        auto restored = restore_global_dfg_function_body(**reopened_store, *fresh_service, *indexed_body);
        ASSERT_TRUE(restored) << (restored ? "" : restored.error().message);
        restored_graph = std::move(*restored);
        restore_spans = spans.spans();
    }
    ASSERT_TRUE(restored_graph);
    EXPECT_EQ(restored_graph->function.entity.value(), "body-store-function");
    EXPECT_EQ(restored_graph->graph_version, 18U);
    EXPECT_TRUE(std::ranges::any_of(restore_spans, [](const auto& span) {
        return span.name == "program_analysis.dfg_body_store.restore_graph";
    }));
    EXPECT_TRUE(std::ranges::any_of(restore_spans, [](const auto& span) {
        return span.name == "global_dfg.service.build_function";
    }));

    {
        recode::observability::telemetry::SpanCaptureScope spans;
        const auto erased = (*reopened_store)->erase_function_body_record(newer_locator);
        ASSERT_TRUE(erased) << (erased ? "" : erased.error().message);
        EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
            return span.name == "program_analysis.dfg_body_store.erase";
        }));
    }
    const auto missing = (*reopened_store)->read_function_body_record(newer_locator);
    ASSERT_FALSE(missing);
    EXPECT_EQ(missing.error().code, recode::core::DiagnosticCode::resource_unavailable);
    const auto missing_function = (*reopened_store)->latest_function_body_record(
        recode::core::FunctionKey{recode::core::EntityId{"body-store-function"},
                                  recode::core::Address{recode::core::AddressSpaceId{"ram"}, 0x401000U}});
    ASSERT_TRUE(missing_function) << (missing_function ? "" : missing_function.error().message);
    ASSERT_TRUE(missing_function->has_value());
    EXPECT_EQ(missing_function->value().locator, locator);
}

/// Verifies an ENOSPC-style staging failure preserves last-good and allows an exact-content retry.
TEST(ProgramAnalysisObjectBodyStore, DiskFullDuringStagingPreservesLastGoodAndRetryPublishesBody) {
    ScopedAnalysisStorage directory;
    std::atomic_bool inject_disk_full{false};
    auto object_store = open_object_store(directory.path(), [&](objects::ObjectStoreFaultPoint point) {
        return point == objects::ObjectStoreFaultPoint::no_space_during_segment_write &&
               inject_disk_full.exchange(false);
    });
    ASSERT_TRUE(object_store);
    auto catalog = open_catalog(directory.path());
    ASSERT_TRUE(catalog);
    auto opened = ObjectStoreGlobalDfgFunctionBodyStore::open(object_store, catalog);
    ASSERT_TRUE(opened) << (opened ? "" : opened.error().message);
    auto body_store = std::move(*opened);

    constexpr std::string_view project_id = "body-staging-failure-project";
    constexpr std::string_view prior_generation_id = "body-staging-prior-generation";
    constexpr std::string_view prior_writer_owner = "body-staging-prior-writer";
    constexpr std::string_view generation_id = "body-staging-failure-generation";
    constexpr std::string_view writer_owner = "body-staging-failure-writer";
    const std::string prior_locator(64U, 'c');
    const std::string locator(64U, 'd');
    set_projection_revision(catalog, project_id, 11U);
    auto catalog_opened = ProgramAnalysisCatalog::open(catalog, std::string{project_id});
    ASSERT_TRUE(catalog_opened) << (catalog_opened ? "" : catalog_opened.error().message);
    auto analysis_catalog = std::move(*catalog_opened);
    ASSERT_TRUE(analysis_catalog->begin_dfg_generation(prior_generation_id, 11U, 1U, prior_writer_owner));

    const auto prior_record = make_encoded_body("body-staging-prior-function", 0x460000U, 40U,
                                                "last-good-before-staging-failure");
    {
        auto writer = body_store->scoped_writer_fence(prior_generation_id, 1U, prior_writer_owner);
        ASSERT_TRUE(writer) << (writer ? "" : writer.error().message);
        ASSERT_TRUE(body_store->write_function_body_record(
            prior_locator, prior_record, "body-staging-prior-function@ram:4587520",
            std::uint64_t{40}, std::uint64_t{40}));
    }
    DfgGenerationFunction prior_membership;
    prior_membership.function_key = "body-staging-prior-function@ram:4587520";
    prior_membership.availability = DfgFunctionAvailability::built;
    prior_membership.body_locator = prior_locator;
    prior_membership.graph_revision = 40U;
    prior_membership.source_body_revision = 40U;
    ASSERT_TRUE(analysis_catalog->write_dfg_function(
        prior_generation_id, 1U, prior_writer_owner, prior_membership));
    const auto prior_published = analysis_catalog->publish_dfg_generation(
        prior_generation_id, 1U, prior_writer_owner, 11U, DfgGenerationCoverage{1U, 1U, 0U, 0U});
    ASSERT_TRUE(prior_published) << (prior_published ? "" : prior_published.error().message);

    ASSERT_TRUE(analysis_catalog->begin_dfg_generation(generation_id, 11U, 1U, writer_owner));

    const auto record = make_encoded_body("body-staging-failure-function", 0x461000U, 41U,
                                          "retry-after-staging-failure");
    inject_disk_full.store(true);
    std::vector<recode::observability::telemetry::CapturedSpanRecord> failed_write_spans;
    {
        auto writer = body_store->scoped_writer_fence(generation_id, 1U, writer_owner);
        ASSERT_TRUE(writer) << (writer ? "" : writer.error().message);
        recode::core::Result<void> failed_write;
        {
            recode::observability::telemetry::SpanCaptureScope capture{
                "program_analysis.dfg_body_store.write"};
            failed_write = body_store->write_function_body_record(
                locator, record, "body-staging-failure-function@ram:4599808", std::uint64_t{41}, std::uint64_t{41});
            failed_write_spans = capture.spans();
        }
        ASSERT_FALSE(failed_write);
        EXPECT_EQ(failed_write.error().code, recode::core::DiagnosticCode::io_failure);
        EXPECT_NE(failed_write.error().message.find("No space left on device"), std::string::npos);
    }
    const auto failed_write_span = std::ranges::find_if(failed_write_spans, [](const auto& span) {
        return span.name == "program_analysis.dfg_body_store.write" && span.outcome == "error";
    });
    ASSERT_NE(failed_write_span, failed_write_spans.end());
    const auto failure_stage = std::ranges::find(failed_write_span->attributes,
        "recode.program_analysis.dfg_body.failure_stage",
        &recode::observability::telemetry::Field::key);
    ASSERT_NE(failure_stage, failed_write_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::string>(failure_stage->value));
    EXPECT_EQ(std::get<std::string>(failure_stage->value), "publish_object");

    const auto active_after_failure = analysis_catalog->active_dfg_generation();
    ASSERT_TRUE(active_after_failure) << (active_after_failure ? "" : active_after_failure.error().message);
    ASSERT_TRUE(active_after_failure->has_value());
    EXPECT_EQ(active_after_failure->value().generation_id, prior_generation_id)
        << "A body-object staging error must leave the last-good DFG active.";

    const auto pending = catalog->query_text_rows(
        "SELECT object_id FROM program_analysis_dfg_pending_body_object_v1 WHERE generation_id=?;",
        std::array<std::string, 1U>{std::string{generation_id}});
    ASSERT_TRUE(pending) << (pending ? "" : pending.error().message);
    EXPECT_TRUE(pending->empty()) << "A simulated disk-full failure must remove its pending marker.";
    const auto mapping = catalog->query_text_rows(
        "SELECT locator FROM program_analysis_global_dfg_bodies WHERE locator=?;",
        std::array<std::string, 1U>{std::string{locator}});
    ASSERT_TRUE(mapping) << (mapping ? "" : mapping.error().message);
    EXPECT_TRUE(mapping->empty()) << "A disk-full failure must not expose a body locator.";
    const auto staging_root = directory.path() / "objects" / ".staging";
    ASSERT_TRUE(std::filesystem::exists(staging_root));
    EXPECT_EQ(std::distance(std::filesystem::directory_iterator{staging_root},
                            std::filesystem::directory_iterator{}), 0)
        << "The disk-full writer must remove its private staging directory.";

    {
        auto writer = body_store->scoped_writer_fence(generation_id, 1U, writer_owner);
        ASSERT_TRUE(writer) << (writer ? "" : writer.error().message);
        ASSERT_TRUE(body_store->write_function_body_record(
            locator, record, "body-staging-failure-function@ram:4599808", std::uint64_t{41}, std::uint64_t{41}));
    }
    const auto loaded = body_store->read_function_body_record(locator);
    ASSERT_TRUE(loaded) << (loaded ? "" : loaded.error().message);
    EXPECT_EQ(*loaded, record);
    DfgGenerationFunction membership;
    membership.function_key = "body-staging-failure-function@ram:4599808";
    membership.availability = DfgFunctionAvailability::built;
    membership.body_locator = locator;
    membership.graph_revision = 41U;
    membership.source_body_revision = 41U;
    ASSERT_TRUE(analysis_catalog->write_dfg_function(generation_id, 1U, writer_owner, membership));
    const auto published = analysis_catalog->publish_dfg_generation(
        generation_id, 1U, writer_owner, 11U, DfgGenerationCoverage{1U, 1U, 0U, 0U});
    ASSERT_TRUE(published) << (published ? "" : published.error().message);
    EXPECT_EQ(published->generation_id, generation_id);
}

/// Confirms a crash after the body pack rename leaves a fenced marker that a later generation can reclaim safely.
TEST(ProgramAnalysisObjectBodyStore, ReconcilesUnreferencedPackAfterWriterFenceChanges) {
    ScopedAnalysisStorage directory;
    std::atomic_bool inject_after_rename{true};
    auto object_store = open_object_store(directory.path(), [&](objects::ObjectStoreFaultPoint point) {
        return point == objects::ObjectStoreFaultPoint::after_atomic_rename && inject_after_rename.exchange(false);
    });
    ASSERT_TRUE(object_store);
    auto catalog = open_catalog(directory.path());
    ASSERT_TRUE(catalog);
    auto opened = ObjectStoreGlobalDfgFunctionBodyStore::open(object_store, catalog);
    ASSERT_TRUE(opened) << (opened ? "" : opened.error().message);
    auto body_store = std::move(*opened);

    constexpr std::string_view project_id = "body-orphan-project";
    constexpr std::string_view generation_id = "body-orphan-generation";
    ASSERT_NO_FATAL_FAILURE(set_projection_revision(catalog, project_id, 9U));
    auto catalog_opened = ProgramAnalysisCatalog::open(catalog, std::string{project_id});
    ASSERT_TRUE(catalog_opened) << (catalog_opened ? "" : catalog_opened.error().message);
    auto analysis_catalog = std::move(*catalog_opened);
    ASSERT_TRUE(analysis_catalog->begin_dfg_generation(generation_id, 9U, 1U, "first-body-writer"));

    const auto record = make_encoded_body("body-orphan-function", 0x451000U, 31U, "orphan-body");
    const std::string locator(64U, 'f');
    {
        auto writer = body_store->scoped_writer_fence(generation_id, 1U, "first-body-writer");
        ASSERT_TRUE(writer) << (writer ? "" : writer.error().message);
        const auto failed_write = body_store->write_function_body_record(locator, record);
        ASSERT_FALSE(failed_write);
        EXPECT_EQ(failed_write.error().code, recode::core::DiagnosticCode::io_failure);
    }

    const auto pending = catalog->query_text_rows(
        "SELECT object_id,byte_length FROM program_analysis_dfg_pending_body_object_v1 "
        "WHERE generation_id=? AND writer_fence=1;",
        std::array<std::string, 1U>{std::string{generation_id}});
    ASSERT_TRUE(pending) << (pending ? "" : pending.error().message);
    ASSERT_EQ(pending->size(), 1U);
    const objects::ObjectReference orphan{
        objects::ObjectId{pending->front()[0]}, std::string{ObjectStoreGlobalDfgFunctionBodyStore::object_namespace},
        ObjectStoreGlobalDfgFunctionBodyStore::object_schema_version,
        static_cast<std::uint64_t>(std::stoull(pending->front()[1]))};
    const auto exists_before = object_store->exists(orphan);
    ASSERT_TRUE(exists_before) << (exists_before ? "" : exists_before.error().message);
    EXPECT_TRUE(*exists_before) << "The injected post-rename failure must leave a recoverable physical body pack.";

    std::vector<recode::observability::telemetry::CapturedSpanRecord> captured;
    {
        recode::observability::telemetry::SpanCaptureScope spans;
        const auto active_pass = body_store->reconcile_fenced_orphaned_body_objects();
        ASSERT_TRUE(active_pass) << (active_pass ? "" : active_pass.error().message);
        EXPECT_TRUE(active_pass->object_reference_index_ready);
        EXPECT_EQ(active_pass->candidates_examined, 0U)
            << "The marker owned by the current writer fence must not be reclaimed.";
        captured = spans.spans();
    }

    ASSERT_TRUE(analysis_catalog->begin_dfg_generation(generation_id, 9U, 2U, "retry-body-writer"));
    const auto reconciled = body_store->reconcile_fenced_orphaned_body_objects();
    ASSERT_TRUE(reconciled) << (reconciled ? "" : reconciled.error().message);
    EXPECT_TRUE(reconciled->object_reference_index_ready);
    EXPECT_EQ(reconciled->candidates_examined, 1U);
    EXPECT_EQ(reconciled->packs_removed, 1U);
    EXPECT_EQ(reconciled->reachable_objects_kept, 0U);
    const auto exists_after = object_store->exists(orphan);
    ASSERT_TRUE(exists_after) << (exists_after ? "" : exists_after.error().message);
    EXPECT_FALSE(*exists_after);

    {
        auto writer = body_store->scoped_writer_fence(generation_id, 2U, "retry-body-writer");
        ASSERT_TRUE(writer) << (writer ? "" : writer.error().message);
        ASSERT_TRUE(body_store->write_function_body_record(locator, record));
    }
    const auto reverse_reference = catalog->query_text_rows(
        "SELECT object_id,byte_length FROM program_analysis_dfg_body_object_ref_v1 WHERE locator=?;",
        std::array<std::string, 1U>{locator});
    ASSERT_TRUE(reverse_reference) << (reverse_reference ? "" : reverse_reference.error().message);
    ASSERT_EQ(reverse_reference->size(), 1U);
    EXPECT_EQ(reverse_reference->front()[0], pending->front()[0]);
    const auto pending_count = catalog->query_text_rows(
        "SELECT COUNT(*) FROM program_analysis_dfg_pending_body_object_v1 WHERE generation_id=?;",
        std::array<std::string, 1U>{std::string{generation_id}});
    ASSERT_TRUE(pending_count) << (pending_count ? "" : pending_count.error().message);
    ASSERT_EQ(pending_count->size(), 1U);
    EXPECT_EQ(pending_count->front()[0], "0");

    // A stale marker for bytes now mapped by a later body must be dropped without deleting the shared pack.
    ASSERT_TRUE(catalog->execute_cached(
        "INSERT INTO program_analysis_dfg_pending_body_object_v1(object_id,byte_length,generation_id,writer_fence,"
        "writer_owner) VALUES(?,?,?,1,?);",
        std::array<std::string, 4U>{pending->front()[0], pending->front()[1], std::string{generation_id},
                                    "first-body-writer"}));
    const auto retained = body_store->reconcile_fenced_orphaned_body_objects();
    ASSERT_TRUE(retained) << (retained ? "" : retained.error().message);
    EXPECT_EQ(retained->reachable_objects_kept, 1U);
    EXPECT_EQ(retained->packs_removed, 0U);
    const auto still_exists = object_store->exists(orphan);
    ASSERT_TRUE(still_exists) << (still_exists ? "" : still_exists.error().message);
    EXPECT_TRUE(*still_exists);
    EXPECT_TRUE(std::ranges::any_of(captured, [](const auto& span) {
        return span.name == "program_analysis.dfg_body_store.reconcile_orphans";
    }));
}

/// Ensures old body mappings are indexed through bounded keyset batches instead of a project-open scan.
TEST(ProgramAnalysisObjectBodyStore, BackfillsReferenceIndexInBoundedKeysetBatches) {
    ScopedAnalysisStorage directory;
    auto object_store = open_object_store(directory.path());
    ASSERT_TRUE(object_store);
    auto catalog = open_catalog(directory.path());
    ASSERT_TRUE(catalog);
    auto opened = ObjectStoreGlobalDfgFunctionBodyStore::open(object_store, catalog);
    ASSERT_TRUE(opened) << (opened ? "" : opened.error().message);
    ASSERT_NO_FATAL_FAILURE(set_projection_revision(catalog, "body-backfill-project", 1U));
    auto analysis_catalog = ProgramAnalysisCatalog::open(catalog, "body-backfill-project");
    ASSERT_TRUE(analysis_catalog) << (analysis_catalog ? "" : analysis_catalog.error().message);

    ASSERT_TRUE(catalog->execute(
        "WITH RECURSIVE body_number(value) AS (SELECT 1 UNION ALL SELECT value+1 FROM body_number WHERE value<1025) "
        "INSERT INTO program_analysis_global_dfg_bodies(locator,object_id,byte_length) "
        "SELECT printf('%064x',value),printf('%064x',value+5000),1 FROM body_number;"));

    const auto first_batch = (*opened)->reconcile_fenced_orphaned_body_objects(1024U);
    ASSERT_TRUE(first_batch) << (first_batch ? "" : first_batch.error().message);
    EXPECT_EQ(first_batch->object_reference_index_rows_backfilled, 1024U);
    EXPECT_FALSE(first_batch->object_reference_index_ready);
    const auto first_count = catalog->query_text_rows("SELECT COUNT(*) FROM program_analysis_dfg_body_object_ref_v1;");
    ASSERT_TRUE(first_count) << (first_count ? "" : first_count.error().message);
    ASSERT_EQ(first_count->size(), 1U);
    EXPECT_EQ(first_count->front()[0], "1024");

    const auto second_batch = (*opened)->reconcile_fenced_orphaned_body_objects(1024U);
    ASSERT_TRUE(second_batch) << (second_batch ? "" : second_batch.error().message);
    EXPECT_EQ(second_batch->object_reference_index_rows_backfilled, 1U);
    EXPECT_TRUE(second_batch->object_reference_index_ready);
    const auto final_count = catalog->query_text_rows("SELECT COUNT(*) FROM program_analysis_dfg_body_object_ref_v1;");
    ASSERT_TRUE(final_count) << (final_count ? "" : final_count.error().message);
    ASSERT_EQ(final_count->size(), 1U);
    EXPECT_EQ(final_count->front()[0], "1025");

    const auto query_plan = catalog->query_text_rows(
        "EXPLAIN QUERY PLAN SELECT 1 FROM program_analysis_dfg_body_object_ref_v1 WHERE object_id=? LIMIT 1;",
        std::array<std::string, 1U>{std::string(64U, '1')});
    ASSERT_TRUE(query_plan) << (query_plan ? "" : query_plan.error().message);
    EXPECT_TRUE(std::ranges::any_of(*query_plan, [](const auto& row) {
        return row.size() >= 4U && row[3].find("SEARCH program_analysis_dfg_body_object_ref_v1") !=
                                        std::string::npos &&
               row[3].find("PRIMARY KEY (object_id=?)") != std::string::npos;
    }));
}

TEST(ProgramAnalysisGraphRepository, ColdLoadsOneExactActiveGenerationMemberAndReturnsScopedLease) {
    ScopedAnalysisStorage directory;
    auto object_store = open_object_store(directory.path());
    ASSERT_TRUE(object_store);
    auto body_connection = open_catalog(directory.path());
    ASSERT_TRUE(body_connection);
    auto body_store_opened = ObjectStoreGlobalDfgFunctionBodyStore::open(object_store, body_connection);
    ASSERT_TRUE(body_store_opened) << (body_store_opened ? "" : body_store_opened.error().message);
    auto body_store = std::move(*body_store_opened);

    constexpr std::string_view function_key = "body-store-function@ram:4198400";
    constexpr std::string_view generation_id = "dfg-pinned-function";
    constexpr std::uint64_t source_revision = 9U;
    const std::string locator(64U, 'd');
    const auto encoded_body = make_encoded_body("body-store-function", 0x401000U, 17U, "graph-repository");
    ASSERT_TRUE(body_store->write_function_body_record(locator, encoded_body));

    auto generation_connection = open_catalog(directory.path());
    ASSERT_TRUE(generation_connection);
    constexpr std::string_view project_id = "body-store-test-project";
    set_projection_revision(generation_connection, project_id, source_revision);
    auto opened_generation_catalog = ProgramAnalysisCatalog::open(generation_connection, std::string{project_id});
    ASSERT_TRUE(opened_generation_catalog)
        << (opened_generation_catalog ? "" : opened_generation_catalog.error().message);
    auto generation_catalog = std::move(*opened_generation_catalog);
    ASSERT_TRUE(generation_catalog->begin_dfg_generation(generation_id, source_revision, 1U, "test-worker"));
    DfgGenerationFunction membership;
    membership.function_key = std::string{function_key};
    membership.availability = DfgFunctionAvailability::built;
    membership.body_locator = locator;
    membership.graph_revision = 17U;
    membership.source_body_revision = 17U;
    ASSERT_TRUE(generation_catalog->write_dfg_function(generation_id, 1U, "test-worker", membership));
    const auto published = generation_catalog->publish_dfg_generation(
        generation_id, 1U, "test-worker", source_revision, DfgGenerationCoverage{1U, 1U, 0U, 0U});
    ASSERT_TRUE(published) << (published ? "" : published.error().message);

    recode::core::contracts::GlobalDfgServiceOptions service_options;
    auto service = recode::services::global_dfg::make_global_dfg_service(std::move(service_options));
    std::vector<recode::observability::telemetry::CapturedSpanRecord> spans;
    std::optional<recode::core::contracts::GlobalDfgLocalGraphLease> graph_lease;
    {
        recode::observability::telemetry::SpanCaptureScope capture;
        auto lease = lease_active_dfg_function(*generation_catalog, *body_store, *service, generation_id,
                                               function_key, source_revision);
        ASSERT_TRUE(lease) << (lease ? "" : lease.error().message);
        graph_lease.emplace(std::move(*lease));
        spans = capture.spans();
    }
    ASSERT_TRUE(graph_lease.has_value());
    EXPECT_EQ((*graph_lease)->function.entity.value(), "body-store-function");
    EXPECT_EQ((*graph_lease)->graph_version, 17U);
    EXPECT_TRUE(std::ranges::any_of(spans, [](const auto& span) {
        return span.name == "program_analysis.graph_repository.lease_function";
    }));
    EXPECT_TRUE(std::ranges::any_of(spans, [](const auto& span) {
        return span.name == "program_analysis.dfg_body_store.restore_graph";
    }));

    const auto stale_revision = lease_active_dfg_function(*generation_catalog, *body_store, *service, generation_id,
                                                           function_key, source_revision + 1U);
    ASSERT_FALSE(stale_revision);
    EXPECT_EQ(stale_revision.error().code, recode::core::DiagnosticCode::conflict);
}

/// Verifies a fresh runtime DFG service can traverse caller state into a callee whose Low P-code was restored from
/// the exact published generation. A zero-byte graph cache forces both graph bodies to be reacquired from storage.
TEST(ProgramAnalysisGraphRepository, ForwardSliceCrossesColdRestoredCallerAndCalleeBodies) {
    using namespace recode::core;
    using namespace recode::core::contracts;
    using namespace recode::runtime::program_analysis;
    namespace telemetry = recode::observability::telemetry;

    ScopedAnalysisStorage directory;
    auto object_store = open_object_store(directory.path());
    ASSERT_TRUE(object_store);
    auto body_connection = open_catalog(directory.path());
    ASSERT_TRUE(body_connection);
    auto opened_body_store = ObjectStoreGlobalDfgFunctionBodyStore::open(object_store, body_connection);
    ASSERT_TRUE(opened_body_store) << (opened_body_store ? "" : opened_body_store.error().message);
    auto body_store = std::move(*opened_body_store);

    constexpr std::uint64_t caller_entry = 0x401100U;
    constexpr std::uint64_t callee_entry = 0x401200U;
    constexpr std::uint64_t source_revision = 41U;
    constexpr std::string_view generation_id = "dfg-cold-interprocedural-runtime";
    constexpr std::string_view writer_owner = "cold-interprocedural-test";
    const std::string caller_name{"runtime_persisted_caller"};
    const std::string callee_name{"runtime_persisted_callee"};
    const StorageLocation rcx{"register", 0x08U, 8U};
    const StorageLocation rax{"register", 0x00U, 8U};
    const StorageLocation sum{"unique", 0x20U, 8U};

    FlowInfo call_flow;
    call_flow.kind = FlowKind::call;
    call_flow.target = Address{AddressSpaceId{"ram"}, callee_entry};
    call_flow.has_fallthrough = true;
    FlowInfo return_flow;
    return_flow.kind = FlowKind::return_op;
    return_flow.has_fallthrough = false;
    return_flow.terminal = true;

    const auto callee = make_low_pcode_function(
        callee_name, callee_entry,
        {make_low_pcode_instruction(
             callee_name, callee_entry,
             PcodeOp{PcodeOpcode::int_add, sum, {rcx, StorageLocation{"const", 1U, 8U}}}),
         make_low_pcode_instruction(callee_name, callee_entry + 1U,
                                    PcodeOp{PcodeOpcode::copy, rax, {sum}}),
         make_low_pcode_instruction(callee_name, callee_entry + 2U,
                                    PcodeOp{PcodeOpcode::return_op, std::nullopt,
                                           {StorageLocation{"const", 0U, 8U}}},
                                    return_flow)});
    const auto caller = make_low_pcode_function(
        caller_name, caller_entry,
        {make_low_pcode_instruction(caller_name, caller_entry,
                                    PcodeOp{PcodeOpcode::copy, rcx, {StorageLocation{"const", 0x77U, 8U}}}),
         make_low_pcode_instruction(caller_name, caller_entry + 1U,
                                    PcodeOp{PcodeOpcode::call, std::nullopt,
                                           {StorageLocation{"const", callee_entry, 8U}}},
                                    call_flow),
         make_low_pcode_instruction(caller_name, caller_entry + 2U,
                                    PcodeOp{PcodeOpcode::return_op, std::nullopt,
                                           {StorageLocation{"const", 0U, 8U}}},
                                    return_flow)});
    const std::array<GlobalDfgFunctionInput, 2U> inputs{callee, caller};

    std::array<GlobalDfgFunctionBodyRecordRef, 2U> body_records;
    std::optional<GlobalDfgId> original_callee_consumer;
    {
        GlobalDfgServiceOptions build_options;
        build_options.function_body_store = body_store;
        build_options.maximum_resident_graph_body_bytes = 0U;
        auto build_service = recode::services::global_dfg::make_global_dfg_service(std::move(build_options));
        const auto built = build_service->build_functions(inputs);
        ASSERT_TRUE(built) << (built ? "" : built.error().message);
        ASSERT_EQ(built->size(), 2U);
        const auto original_consumer = std::ranges::find_if((*built)[0]->operations, [](const auto& operation) {
            return operation.low_pcode.opcode == PcodeOpcode::int_add;
        });
        ASSERT_NE(original_consumer, (*built)[0]->operations.end());
        original_callee_consumer = original_consumer->id;
        for (std::size_t index{}; index < inputs.size(); ++index) {
            const auto reference = body_store->latest_function_body_record(inputs[index].function.key);
            ASSERT_TRUE(reference) << (reference ? "" : reference.error().message);
            ASSERT_TRUE(reference->has_value());
            body_records[index] = **reference;
            EXPECT_EQ(body_records[index].body_revision, (*built)[index]->graph_version);
            EXPECT_EQ(body_records[index].source_body_revision, inputs[index].body_revision);
        }
    }

    auto generation_connection = open_catalog(directory.path());
    ASSERT_TRUE(generation_connection);
    constexpr std::string_view project_id = "body-store-test-project";
    set_projection_revision(generation_connection, project_id, source_revision);
    auto opened_generation = ProgramAnalysisCatalog::open(generation_connection, std::string{project_id});
    ASSERT_TRUE(opened_generation) << (opened_generation ? "" : opened_generation.error().message);
    auto generation_catalog = std::move(*opened_generation);
    ASSERT_TRUE(generation_catalog->begin_dfg_generation(generation_id, source_revision, 1U, writer_owner));
    for (std::size_t index{}; index < inputs.size(); ++index) {
        DfgGenerationFunction member;
        member.function_key = stable_function_key(inputs[index].function.key);
        member.availability = DfgFunctionAvailability::built;
        member.body_locator = body_records[index].locator;
        member.graph_revision = body_records[index].body_revision;
        member.source_body_revision = body_records[index].source_body_revision;
        ASSERT_TRUE(generation_catalog->write_dfg_function(generation_id, 1U, writer_owner, member));
    }
    const auto publication = generation_catalog->publish_dfg_generation(
        generation_id, 1U, writer_owner, source_revision, DfgGenerationCoverage{2U, 2U, 0U, 0U});
    ASSERT_TRUE(publication) << (publication ? "" : publication.error().message);

    GlobalDfgServiceOptions cold_options;
    cold_options.function_body_store = body_store;
    cold_options.maximum_resident_graph_body_bytes = 0U;
    auto cold_service = recode::services::global_dfg::make_global_dfg_service(std::move(cold_options));
    std::optional<GlobalDfgId> caller_definition;
    std::optional<GlobalDfgId> callee_consumer;
    std::vector<telemetry::CapturedSpanRecord> captured_spans;
    {
        telemetry::SpanCaptureScope capture;
        {
            auto caller_lease = lease_active_dfg_function(
                *generation_catalog, *body_store, *cold_service, generation_id,
                stable_function_key(caller.function.key), source_revision);
            ASSERT_TRUE(caller_lease) << (caller_lease ? "" : caller_lease.error().message);
            const auto definition = std::ranges::find_if((**caller_lease).operations, [&](const auto& operation) {
                return operation.low_pcode.opcode == PcodeOpcode::copy &&
                       operation.low_pcode.output == std::optional<StorageLocation>{rcx};
            });
            ASSERT_NE(definition, (**caller_lease).operations.end());
            ASSERT_TRUE(definition->output);
            caller_definition = definition->output;
        }
        {
            auto callee_lease = lease_active_dfg_function(
                *generation_catalog, *body_store, *cold_service, generation_id,
                stable_function_key(callee.function.key), source_revision);
            ASSERT_TRUE(callee_lease) << (callee_lease ? "" : callee_lease.error().message);
            EXPECT_EQ((**callee_lease).function, callee.function.key);
            const auto consumer = std::ranges::find_if((**callee_lease).operations, [](const auto& operation) {
                return operation.low_pcode.opcode == PcodeOpcode::int_add;
            });
            ASSERT_NE(consumer, (**callee_lease).operations.end());
            callee_consumer = consumer->id;
            EXPECT_EQ(consumer->id, original_callee_consumer)
                << "A cold restore must preserve the immutable generation's operation identity.";
        }

        ASSERT_TRUE(caller_definition.has_value());
        ASSERT_TRUE(callee_consumer.has_value());
        const auto slice = cold_service->forward_slice(
            GlobalDfgSliceOrigin{caller.function.key, *caller_definition, false});
        EXPECT_FALSE(slice.incomplete) << slice.incomplete_reason;
        EXPECT_TRUE(std::ranges::any_of(slice.nodes, [&](const GlobalDfgNodeRef& node) {
            return node.function == callee.function.key && node.is_operation &&
                   node.id == *callee_consumer;
        }));
        EXPECT_TRUE(std::ranges::any_of(slice.edges, [](const GlobalDfgSliceEdge& edge) {
            return edge.kind == GlobalDfgEdgeKind::call_argument_binding;
        })) << "The persisted cross-function route must retain its typed call argument binding.";
        captured_spans = capture.spans();
    }

    EXPECT_TRUE(std::ranges::any_of(captured_spans, [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "program_analysis.graph_repository.lease_function";
    }));
    EXPECT_GE(std::ranges::count_if(captured_spans, [](const telemetry::CapturedSpanRecord& span) {
                  return span.name == "program_analysis.dfg_body_store.restore_graph";
              }),
              2);
    EXPECT_TRUE(std::ranges::any_of(captured_spans, [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "global_dfg.service.reload_function_body";
    })) << "With a zero-byte graph cache, traversal must reacquire cold bodies after the repository leases end.";
}

} // namespace
} // namespace recode::runtime::program_analysis::tests
