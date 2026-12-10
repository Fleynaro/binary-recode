// Module purpose: This module verifies portable Global DFG contracts and service behavior with small controlled
// Low P-code fixtures. Each test protects a semantic invariant rather than depending only on Markdown formatting.
module;

#include <gtest/gtest.h>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <psapi.h>

export module global_dfg.tests;

import std;
import recode.core.abi_calling_convention;
import recode.core.address;
import recode.core.bytes;
import recode.core.contracts.global_dfg;
import recode.core.data_type;
import recode.core.flow;
import recode.core.function;
import recode.core.function_signature;
import recode.core.instruction;
import recode.core.pcode;
import recode.core.pcode_opcode;
import recode.core.storage_location;
import recode.observability.telemetry;
import recode.service.global_dfg;
import recode.service.global_dfg.function_body_store;
import recode.service.global_dfg.snapshot_codec;
import global_dfg.report_generator;
import global_dfg.test_support;

namespace recode::services::global_dfg::tests {

using namespace recode::core;
using namespace recode::core::contracts;
namespace telemetry = recode::observability::telemetry;

/// Test-only body store that can pause one canonical-input read at the storage boundary.
/// The pause lets concurrency tests prove whether graph reload retains the service publication lock while I/O waits.
class BlockingGlobalDfgFunctionBodyStore final : public IGlobalDfgFunctionBodyStore {
public:
    /// Creates a synchronization wrapper around a real store so records keep production encoding and validation.
    /// @param backing_store Durable store that owns the actual immutable function-body records.
    explicit BlockingGlobalDfgFunctionBodyStore(std::shared_ptr<IGlobalDfgFunctionBodyStore> backing_store)
        : backing_store_(std::move(backing_store)) {}

    /// Arms exactly one later read to pause until the test releases it.
    /// @return No value; the next read announces entry and waits on the test-controlled condition variable.
    void block_next_read() {
        block_read_after(0U);
    }

    /// Arms one later read after allowing a bounded number of intervening reads to pass through.
    /// @param successful_reads_before_block Number of subsequent body reads to forward before the barrier is armed.
    /// @return No value; the selected read announces entry and waits on the test-controlled condition variable.
    void block_read_after(std::size_t successful_reads_before_block) {
        std::lock_guard lock{mutex_};
        reads_before_block_ = successful_reads_before_block;
        release_read_ = false;
        read_blocked_ = false;
    }

    /// Waits until the armed read reaches the storage boundary.
    /// @param timeout Maximum time the test allows the worker to reach the barrier.
    /// @return True when the read is confirmed blocked before the deadline.
    [[nodiscard]] bool wait_until_read_blocked(std::chrono::milliseconds timeout) const {
        std::unique_lock lock{mutex_};
        return condition_.wait_for(lock, timeout, [this] { return read_blocked_; });
    }

    /// Releases a blocked read and leaves the wrapped store responsible for returning the record.
    /// @return No value; all waiters are notified after the release flag is published.
    void release_blocked_read() {
        {
            std::lock_guard lock{mutex_};
            release_read_ = true;
        }
        condition_.notify_all();
    }

    /// Reports how many publication attempts reached the durable-write stage.
    /// @return Monotonic number of calls forwarded to the backing store.
    [[nodiscard]] std::size_t write_attempt_count() const noexcept {
        return write_attempt_count_.load(std::memory_order_relaxed);
    }

    /// Reports reads that entered the storage boundary, including reads currently stopped at the test barrier.
    /// @return Monotonic number of body-store read requests.
    [[nodiscard]] std::size_t read_attempt_count() const noexcept {
        return read_attempt_count_.load(std::memory_order_relaxed);
    }

    /// Returns stable function identities for body-store reads observed by this wrapper.
    /// @return Snapshot of the function identities associated with all known read locators.
    [[nodiscard]] std::vector<std::string> read_function_identities() const {
        std::lock_guard lock{mutex_};
        return read_function_identities_;
    }

    /// Preserves immutable record writes by forwarding them to the real backing store.
    /// @param locator Opaque stable body-record identity supplied by Global DFG.
    /// @param encoded_record Checksummed canonical function input to persist.
    /// @return The backing store's write result without changing its error semantics.
    [[nodiscard]] Result<void> write_function_body_record(
        std::string_view locator, std::string_view encoded_record, bool aggregate_telemetry = false) override {
        write_attempt_count_.fetch_add(1U, std::memory_order_relaxed);
        // Resolve durable locators to catalog identities so residency tests can attribute reads without depending
        // on the store's opaque filename format or exposing function names through production telemetry.
        const auto decoded = decode_global_dfg_function_input(encoded_record);
        if (decoded) {
            const auto& key = decoded->function.key;
            const auto identity = key.entity.value() + "@" + key.entry.space.name() + ":" +
                                  std::to_string(key.entry.offset);
            std::lock_guard lock{mutex_};
            function_identity_by_locator_.insert_or_assign(std::string{locator}, identity);
        }
        return backing_store_->write_function_body_record(locator, encoded_record, aggregate_telemetry);
    }

    /// Pauses the next armed read, then forwards the canonical record request unchanged.
    /// @param locator Opaque body-record identity whose immutable input is requested.
    /// @return The backing store's encoded record or its typed storage error.
    [[nodiscard]] Result<std::string> read_function_body_record(
        std::string_view locator, bool aggregate_telemetry = false) const override {
        read_attempt_count_.fetch_add(1U, std::memory_order_relaxed);
        {
            std::unique_lock lock{mutex_};
            const auto identity = function_identity_by_locator_.find(std::string{locator});
            if (identity != function_identity_by_locator_.end())
                read_function_identities_.push_back(identity->second);
            if (reads_before_block_) {
                if (*reads_before_block_ > 0U) {
                    --*reads_before_block_;
                } else {
                    reads_before_block_.reset();
                    read_blocked_ = true;
                    condition_.notify_all();
                    condition_.wait(lock, [this] { return release_read_; });
                    read_blocked_ = false;
                }
            }
        }
        return backing_store_->read_function_body_record(locator, aggregate_telemetry);
    }

    /// Preserves repository cleanup and ownership behavior by forwarding record erasure.
    /// @param locator Opaque body-record identity to erase.
    /// @return The backing store's erase result without changing its error semantics.
    [[nodiscard]] Result<void> erase_function_body_record(std::string_view locator) override {
        return backing_store_->erase_function_body_record(locator);
    }

private:
    /// Underlying durable repository whose behavior is not replaced by this test synchronization layer.
    std::shared_ptr<IGlobalDfgFunctionBodyStore> backing_store_;
    /// Protects the one-shot barrier state shared between the test thread and a reload worker.
    mutable std::mutex mutex_;
    /// Wakes the test when a read reaches the barrier and wakes the reader after explicit release.
    mutable std::condition_variable condition_;
    /// Number of successful later reads to skip before the next read stops at the barrier.
    mutable std::optional<std::size_t> reads_before_block_;
    /// Whether the test has released the currently blocked read.
    bool release_read_{};
    /// Whether an armed read is currently waiting for release.
    mutable bool read_blocked_{};
    /// Counts writes that reached the storage boundary, helping tests identify a stalled publication phase.
    std::atomic<std::size_t> write_attempt_count_{};
    /// Counts read requests so body-free queries can be distinguished from fast cache/store reloads.
    mutable std::atomic<std::size_t> read_attempt_count_{};
    /// Maps opaque immutable record locators to function identities learned while forwarding valid publications.
    std::map<std::string, std::string, std::less<>> function_identity_by_locator_;
    /// Records body identities whose durable records were actually requested, for precise residency assertions.
    mutable std::vector<std::string> read_function_identities_;
};

/// Verifies immutable function-body artifacts survive store recreation and reject path traversal or locator reuse.
/// The file repository is deliberately tested independently of the graph cache so persistence errors are isolated
/// from graph-building semantics and cannot be hidden by an already-resident body.
TEST(GlobalDfgBodyStore, PersistsImmutableBoundedRecords) {
    telemetry::SpanCaptureScope spans;
    const auto sequence = std::to_string(
        std::chrono::steady_clock::now().time_since_epoch().count());
    const auto root = std::filesystem::temp_directory_path() / ("recode-gdf-body-store-test-" + sequence);
    const std::string locator(64U, 'a');
    const std::string encoded_record{"{\"schemaVersion\":7,\"function\":{},\"functionDigest\":\"test\"}"};

    {
        FileGlobalDfgFunctionBodyStore store{root};
        const auto written = store.write_function_body_record(locator, encoded_record);
        ASSERT_TRUE(written) << written.error().message;
        const auto repeated = store.write_function_body_record(locator, encoded_record);
        ASSERT_TRUE(repeated) << repeated.error().message;
        const auto loaded = store.read_function_body_record(locator);
        ASSERT_TRUE(loaded) << loaded.error().message;
        EXPECT_EQ(*loaded, encoded_record);

        const auto conflicting = store.write_function_body_record(locator, "different bytes");
        ASSERT_FALSE(conflicting);
        EXPECT_EQ(conflicting.error().code, DiagnosticCode::conflict);

        const auto invalid_locator = store.read_function_body_record("../escape");
        ASSERT_FALSE(invalid_locator);
        EXPECT_EQ(invalid_locator.error().code, DiagnosticCode::invalid_argument);
    }

    // A new store object proves the record is backed by the selected repository, not a process-local map.
    {
        FileGlobalDfgFunctionBodyStore restored_store{root};
        const auto restored = restored_store.read_function_body_record(locator);
        ASSERT_TRUE(restored) << restored.error().message;
        EXPECT_EQ(*restored, encoded_record);
        ASSERT_TRUE(restored_store.erase_function_body_record(locator));
        EXPECT_FALSE(restored_store.read_function_body_record(locator));
    }
    std::error_code cleanup_error;
    std::filesystem::remove(root, cleanup_error);
    ASSERT_FALSE(cleanup_error) << cleanup_error.message();

    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "global_dfg.body_store.write" && span.outcome == "ok" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
                   return field.key == "recode.global_dfg.body_record.reused" &&
                          std::get_if<bool>(&field.value) && *std::get_if<bool>(&field.value);
               });
    })) << "Idempotent body publication should expose a bounded reusable-record outcome.";
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "global_dfg.body_store.read" && span.outcome == "ok";
    })) << "Repository reloads should be visible without logging locator or body contents.";
}

/// Verifies service publication persists the exact revision before exposing its graph and reload reuses that record.
/// The final replacement/removal checks also document that immutable records remain available to another service
/// instance sharing the repository; stale-record reclamation requires a repository-wide ownership protocol.
TEST(GlobalDfgServiceBodyStore, PersistsPublishedRevisionsAndReloadsCanonicalInputs) {
    telemetry::SpanCaptureScope spans;
    const auto sequence = std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    const auto root = std::filesystem::temp_directory_path() / ("recode-gdf-service-body-store-test-" + sequence);
    auto body_store = std::make_shared<FileGlobalDfgFunctionBodyStore>(root);
    GlobalDfgServiceOptions options;
    options.function_body_store = body_store;

    /// Builds a byte-annotated one-operation body whose register source can distinguish successive revisions.
    /// @param entry Function entry shared by all revisions under test.
    /// @param source_register Register offset read by the sole COPY operation.
    /// @return Canonical Low P-code fixture with enough machine-byte provenance to verify the stored manifest.
    const auto make_input = [](std::uint64_t entry, std::uint64_t source_register) {
        auto instruction = one_operation_instruction(
            "service_body_store_fixture", "ram", entry,
            operation(PcodeOpcode::copy, storage("unique", 0x20U, 8U),
                      {storage("register", source_register, 8U)}));
        instruction.architecture = "x86_64-body-store-service-test";
        instruction.length = 2U;
        instruction.bytes = recode::core::Bytes{std::vector<std::uint8_t>{0x48U, 0x89U}};
        return function_input("service_body_store_fixture", "ram", entry, {std::move(instruction)});
    };

    /// Counts immutable record files under the test-owned temporary repository and surfaces iterator failures.
    /// @return Number of `.gdfbody` files currently present in the dedicated test directory.
    const auto count_records = [&]() {
        std::error_code iteration_error;
        std::size_t count{};
        for (std::filesystem::directory_iterator item{root, iteration_error}, end;
             !iteration_error && item != end; item.increment(iteration_error)) {
            if (item->path().extension() == ".gdfbody")
                ++count;
        }
        EXPECT_FALSE(iteration_error) << iteration_error.message();
        return count;
    };

    auto input = make_input(0x81900U, 0x00U);
    GlobalDataFlowService service{options};
    const auto first_graph = service.build_function(input);
    ASSERT_TRUE(first_graph) << (first_graph ? std::string{} : first_graph.error().message);
    ASSERT_EQ(count_records(), 1U);

    /// Reads and validates the sole immutable artifact using the production decoder rather than inspecting JSON text.
    /// @return Decoded canonical input record whose identity and graph revision match the published graph.
    const auto read_only_record = [&]() {
        std::error_code iteration_error;
        std::filesystem::directory_iterator item{root, iteration_error}, end;
        EXPECT_FALSE(iteration_error) << iteration_error.message();
        EXPECT_NE(item, end);
        if (iteration_error || item == end)
            return Result<GlobalDfgFunctionInput>{std::unexpected(Error::make(
                DiagnosticCode::resource_unavailable, "Stored body record is missing", "Inspect the test repository."))};
        const auto locator = item->path().stem().string();
        const auto encoded = body_store->read_function_body_record(locator);
        EXPECT_TRUE(encoded) << (encoded ? std::string{} : encoded.error().message);
        if (!encoded)
            return Result<GlobalDfgFunctionInput>{std::unexpected(encoded.error())};
        EXPECT_EQ(encoded->find("\"bytes\":"), std::string::npos)
            << "Persisted source provenance must not retain raw decoder bytes.";
        return decode_global_dfg_function_input(*encoded);
    };

    const auto stored_first = read_only_record();
    ASSERT_TRUE(stored_first) << (stored_first ? std::string{} : stored_first.error().message);
    EXPECT_EQ(stored_first->function.key.entity.value(), input.function.key.entity.value());
    EXPECT_EQ(stored_first->body_revision, (*first_graph)->graph_version);
    EXPECT_EQ(stored_first->source_body_manifest, (*first_graph)->source_body_manifest);

    const auto portable_snapshot = service.save_portable_snapshot();
    ASSERT_TRUE(portable_snapshot) << (portable_snapshot ? std::string{} : portable_snapshot.error().message);
    GlobalDataFlowService restored_service{options};
    const auto loaded = restored_service.load_portable_snapshot(*portable_snapshot);
    ASSERT_TRUE(loaded) << (loaded ? std::string{} : loaded.error().message);
    const auto restored_graph = restored_service.get_local_graph((*first_graph)->function);
    ASSERT_TRUE(restored_graph) << (restored_graph ? std::string{} : restored_graph.error().message);
    EXPECT_EQ((*restored_graph)->graph_version, (*first_graph)->graph_version);
    EXPECT_EQ(count_records(), 1U)
        << "Loading the same revision should reuse its immutable locator instead of duplicating the record.";

    const auto second_input = make_input(0x81900U, 0x08U);
    const auto second_graph = service.build_function(second_input);
    ASSERT_TRUE(second_graph) << (second_graph ? std::string{} : second_graph.error().message);
    EXPECT_GT((*second_graph)->graph_version, (*first_graph)->graph_version);
    EXPECT_EQ(count_records(), 2U)
        << "Replacing one service revision must not delete an older artifact still readable through a shared store.";

    const auto removed = service.remove_function((*second_graph)->function);
    ASSERT_TRUE(removed) << (removed ? std::string{} : removed.error().message);
    EXPECT_FALSE(service.get_local_graph((*second_graph)->function));
    EXPECT_EQ(count_records(), 2U)
        << "Removing one service catalog entry does not revoke immutable records from other store consumers.";

    const auto blocked_root = root / "not-a-directory";
    {
        std::ofstream blocker{blocked_root, std::ios::binary};
        ASSERT_TRUE(blocker.good());
        blocker << "file";
    }
    auto failing_store = std::make_shared<FileGlobalDfgFunctionBodyStore>(blocked_root);
    GlobalDfgServiceOptions failing_options;
    failing_options.function_body_store = failing_store;
    GlobalDataFlowService failing_service{failing_options};
    const auto failed_publication = failing_service.build_function(make_input(0x81a00U, 0x00U));
    ASSERT_FALSE(failed_publication);
    EXPECT_EQ(failed_publication.error().code, DiagnosticCode::resource_unavailable);
    EXPECT_FALSE(failing_service.get_local_graph(make_input(0x81a00U, 0x00U).function.key))
        << "A service configured for durable body reconstruction must not publish a graph when its record cannot be stored.";

    std::error_code cleanup_error;
    std::filesystem::remove_all(root, cleanup_error);
    ASSERT_FALSE(cleanup_error) << cleanup_error.message();

    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "global_dfg.service.build_function" && span.outcome == "ok" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
                   return field.key == "recode.global_dfg.body_record_persisted" &&
                          std::get_if<bool>(&field.value) && *std::get_if<bool>(&field.value);
               });
    })) << "Graph publication spans must distinguish durable and in-memory-only service configurations.";
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "global_dfg.service.build_function" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
                   const auto* value = std::get_if<std::string>(&field.value);
                   return field.key == "recode.error.stage" && value && *value == "body_record_persist";
               });
    })) << "A durable-record failure must remain visible on the parent graph-publication span.";
}

/// Verifies a zero-byte body budget preserves complete inventory metadata and reconstructs the same graph revision
/// for ordinary handles and explicit leases without retaining a service-owned strong body after each acquisition.
TEST(GlobalDfgServiceBodyResidency, ZeroBudgetReloadsRevisionAndInventoryDoesNotLoadBodies) {
    telemetry::SpanCaptureScope spans;
    const auto sequence = std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    const auto root = std::filesystem::temp_directory_path() / ("recode-gdf-zero-body-cache-" + sequence);
    auto backing_store = std::make_shared<FileGlobalDfgFunctionBodyStore>(root);
    auto store = std::make_shared<BlockingGlobalDfgFunctionBodyStore>(backing_store);
    GlobalDfgServiceOptions options;
    options.function_body_store = store;
    options.maximum_resident_graph_body_bytes = 0U;
    GlobalDataFlowService service{options};

    /// Creates a small immutable function whose operation ID is stable across body-store reconstruction.
    /// @param entry Instruction and function entry offset used to distinguish this catalog row.
    /// @return One-operation canonical input with a fixed COPY shape and register source.
    const auto make_input = [](std::uint64_t entry) {
        auto instruction = one_operation_instruction(
            "zero_body_cache_fixture", "ram", entry,
            operation(PcodeOpcode::copy, storage("unique", 0x20U, 8U), {storage("register", 0x08U, 8U)}));
        return function_input("zero_body_cache_fixture", "ram", entry, {std::move(instruction)});
    };

    const auto input = make_input(0x81920U);
    const auto function = input.function.key;
    std::uint64_t revision{};
    GlobalDfgId operation_id{};
    /// Counts body-reload spans to distinguish an external weak pin from a repository-owned cache entry.
    /// @return Number of graph-body reconstruction spans captured so far in this test.
    const auto body_reload_count = [&]() {
        return std::ranges::count_if(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
            return span.name == "global_dfg.service.graph_body_reload";
        });
    };
    const auto function_reload_span_count = [&]() {
        return std::ranges::count_if(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
            return span.name == "global_dfg.service.reload_function_body";
        });
    };
    {
        const auto built = service.build_function(input);
        ASSERT_TRUE(built) << (built ? std::string{} : built.error().message);
        revision = (*built)->graph_version;
        ASSERT_FALSE((*built)->operations.empty());
        operation_id = (*built)->operations.front().id;
        const auto externally_pinned = service.get_local_graph(function, revision);
        ASSERT_TRUE(externally_pinned) << (externally_pinned ? std::string{} : externally_pinned.error().message);
        EXPECT_EQ((*externally_pinned)->operations.front().id, operation_id);
        EXPECT_EQ(body_reload_count(), 0)
            << "An active builder result should be reused without becoming service-owned cache residency.";
    }

    const auto reloads_before_inventory = body_reload_count();
    GlobalDfgFunctionInventoryPageRequest page_request;
    page_request.limit = 8U;
    const auto inventory = service.get_function_inventory_page(page_request);
    ASSERT_TRUE(inventory) << (inventory ? std::string{} : inventory.error().message);
    ASSERT_EQ(inventory->functions.size(), 1U);
    EXPECT_EQ(inventory->functions.front().graph_version, revision);
    EXPECT_FALSE(inventory->next_cursor);
    const auto reloads_after_inventory = body_reload_count();
    EXPECT_EQ(reloads_after_inventory, reloads_before_inventory)
        << "Paged inventories must use the body-free function manifest.";

    /// Reacquires one body in a short scope so the next lookup proves the zero-budget cache did not keep it.
    /// @param expected_operation Stable operation identity captured before releasing the published handle.
    /// @return True when the revision and canonical operation identity were preserved.
    const auto verify_reload = [&](GlobalDfgId expected_operation) {
        const auto graph = service.get_local_graph(function, revision);
        EXPECT_TRUE(graph) << (graph ? std::string{} : graph.error().message);
        if (!graph || (*graph)->operations.empty())
            return false;
        EXPECT_EQ((*graph)->graph_version, revision);
        EXPECT_EQ((*graph)->operations.front().id, expected_operation);
        return (*graph)->operations.front().id == expected_operation;
    };
    const auto reloads_before_handles = body_reload_count();
    const auto reads_before_handles = std::ranges::count_if(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "global_dfg.body_store.read" && span.outcome == "ok";
    });
    EXPECT_TRUE(verify_reload(operation_id));
    EXPECT_TRUE(verify_reload(operation_id));

    const auto reloads_before_aggregate_lease = body_reload_count();
    const auto function_reload_spans_before_aggregate_lease = function_reload_span_count();
    const auto reads_before_aggregate_lease = std::ranges::count_if(
        spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
            return span.name == "global_dfg.body_store.read" && span.outcome == "ok";
        });
    const auto read_attempts_before_aggregate_lease = store->read_attempt_count();
    {
        const auto aggregate_lease = service.lease_local_graph(
            function, revision, GlobalDfgGraphLeasePolicy{.aggregate_telemetry = true});
        ASSERT_TRUE(aggregate_lease)
            << (aggregate_lease ? std::string{} : aggregate_lease.error().message);
        EXPECT_EQ((*aggregate_lease)->graph_version, revision);
    }
    EXPECT_EQ(body_reload_count(), reloads_before_aggregate_lease)
        << "Aggregate bulk leases must suppress the nested graph-body reload span as well as the lease span.";
    EXPECT_EQ(function_reload_span_count(), function_reload_spans_before_aggregate_lease)
        << "Aggregate bulk leases must suppress the nested local-body reconstruction span.";
    const auto reads_after_aggregate_lease = std::ranges::count_if(
        spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
            return span.name == "global_dfg.body_store.read" && span.outcome == "ok";
        });
    EXPECT_EQ(reads_after_aggregate_lease - reads_before_aggregate_lease, 0)
        << "An aggregate lease suppresses per-record body-store spans by contract.";
    EXPECT_EQ(store->read_attempt_count() - read_attempts_before_aggregate_lease, 1U)
        << "Suppressing per-record spans must not skip the durable body-store read itself.";

    {
        const auto lease = service.lease_local_graph(function, revision);
        ASSERT_TRUE(lease) << (lease ? std::string{} : lease.error().message);
        EXPECT_EQ((*lease)->graph_version, revision);
        ASSERT_FALSE((*lease)->operations.empty());
        EXPECT_EQ((*lease)->operations.front().id, operation_id);
    }

    const auto captured = spans.spans();
    const auto reload_count = std::ranges::count_if(captured, [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "global_dfg.service.graph_body_reload" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
                   return field.key == "recode.global_dfg.graph_body.cached" &&
                          std::get_if<bool>(&field.value) && !*std::get_if<bool>(&field.value);
               });
    });
    EXPECT_EQ(reload_count - reloads_before_handles, 3)
        << "Two graph-handle acquisitions and the detailed explicit lease should each reconstruct the body; the "
           "aggregate explicit lease remains intentionally absent from per-query span counts.";
    EXPECT_EQ(function_reload_span_count() - function_reload_spans_before_aggregate_lease, 1)
        << "Only the detailed explicit lease should emit the local-body reconstruction span in this suffix.";
    const auto read_count = std::ranges::count_if(captured, [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "global_dfg.body_store.read" && span.outcome == "ok";
    });
    EXPECT_EQ(read_count - reads_before_handles, 3)
        << "Two graph handles and the detailed lease report reads; the aggregate lease suppresses its per-record span.";
    EXPECT_EQ(store->read_attempt_count(), 4U)
        << "All four body acquisitions, including the aggregate lease, must reach the immutable body store.";
    EXPECT_TRUE(std::ranges::all_of(captured, [](const telemetry::CapturedSpanRecord& span) {
        if (span.name != "global_dfg.service.graph_body_reload")
            return true;
        return std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
            return field.key == "recode.global_dfg.graph_body.resident_bytes" &&
                   std::get_if<std::int64_t>(&field.value) && *std::get_if<std::int64_t>(&field.value) == 0;
        });
    })) << "A zero cache budget must report zero service-owned resident graph bytes.";

    std::error_code cleanup_error;
    std::filesystem::remove_all(root, cleanup_error);
    ASSERT_FALSE(cleanup_error) << cleanup_error.message();
}

/// Verifies small call-site target facts remain queryable while an unrelated local body reload is blocked.
/// The local query is stopped inside the store while target snapshots, target updates, metadata inventory, and a
/// second build run; those operations must use body-free indexes and publication must finish before release.
TEST(GlobalDfgServiceBodyResidency, BodyFreeCallSiteQueriesAndUpdatesDoNotReloadEvictedOwners) {
    telemetry::SpanCaptureScope spans;
    const auto sequence = std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    const auto root = std::filesystem::temp_directory_path() / ("recode-gdf-unlocked-body-read-" + sequence);
    auto backing_store = std::make_shared<FileGlobalDfgFunctionBodyStore>(root);
    auto blocking_store = std::make_shared<BlockingGlobalDfgFunctionBodyStore>(backing_store);
    GlobalDfgServiceOptions options;
    options.function_body_store = blocking_store;
    options.maximum_resident_graph_body_bytes = 0U;
    GlobalDataFlowService service{options};

    /// Creates independent one-operation bodies used to distinguish reload from concurrent publication.
    /// @param entry Function entry and instruction address for the fixture.
    /// @return Canonical function input with a direct CALL followed by a register read and a terminal RETURN.
    const auto make_input = [](std::uint64_t entry) {
        FlowInfo call_flow{FlowKind::call, Address{AddressSpaceId{"ram"}, entry + 0x100U}, std::nullopt, true,
                           false};
        auto call_instruction = one_operation_instruction(
            "unlocked_body_read_fixture", "ram", entry,
            operation(PcodeOpcode::call, std::nullopt, {storage("const", entry + 0x100U)}), call_flow);
        auto copy_instruction = one_operation_instruction(
            "unlocked_body_read_fixture", "ram", entry + 1U,
            operation(PcodeOpcode::copy, storage("unique", 0x20U, 8U),
                      {storage("register", 0x08U, 8U)}));
        auto return_instruction = one_operation_instruction(
            "unlocked_body_read_fixture", "ram", entry + 2U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}), return_flow());
        return function_input("unlocked_body_read_fixture", "ram", entry,
                              {std::move(call_instruction), std::move(copy_instruction),
                               std::move(return_instruction)});
    };

    const auto reload_input = make_input(0x81b00U);
    const auto publication_input = make_input(0x81b20U);
    std::uint64_t reload_revision{};
    GlobalDfgId reload_operation{};
    std::string reload_call_site;
    {
        const auto built = service.build_function(reload_input);
        ASSERT_TRUE(built) << (built ? std::string{} : built.error().message);
        reload_revision = (*built)->graph_version;
        ASSERT_FALSE((*built)->operations.empty());
        ASSERT_FALSE((*built)->call_boundaries.empty());
        reload_operation = (*built)->operations.front().id;
        reload_call_site = (*built)->call_boundaries.front().id;
    }

    blocking_store->block_next_read();
    const auto propagated_context = telemetry::capture_context();
    auto value_reader = std::async(std::launch::async, [&, propagated_context] {
        telemetry::ContextScope context_scope{propagated_context};
        GlobalDfgQueryPolicy query_policy;
        query_policy.expected_graph_version = reload_revision;
        return service.resolve_value_at(
            reload_input.function.key,
            GlobalDfgProgramPoint{reload_operation, GlobalDfgPointPosition::before, reload_revision},
            GlobalDfgLocation{storage("register", 0x08U, 8U), false, {}}, query_policy);
    });
    const bool read_reached_barrier = blocking_store->wait_until_read_blocked(std::chrono::seconds{5});
    if (!read_reached_barrier) {
        // Release before joining even on setup failure so a regression cannot strand a worker in the test store.
        blocking_store->release_blocked_read();
        const auto unexpected_result = value_reader.get();
        EXPECT_TRUE(unexpected_result) << (unexpected_result ? std::string{} : unexpected_result.error().message);
        FAIL() << "The graph body reload did not reach the test-controlled storage barrier.";
        return;
    }
    const auto blocked_read_count = blocking_store->read_attempt_count();

    std::promise<void> local_query_started;
    auto local_reader = std::async(std::launch::async, [&, propagated_context] {
        telemetry::ContextScope context_scope{propagated_context};
        local_query_started.set_value();
        return service.local_may_read_input(reload_input.function.key,
                                            storage("register", 0x08U, 8U), reload_revision);
    });
    local_query_started.get_future().wait();

    std::promise<void> call_input_started;
    auto call_input_reader = std::async(std::launch::async, [&, propagated_context] {
        telemetry::ContextScope context_scope{propagated_context};
        call_input_started.set_value();
        return service.resolve_call_input(
            reload_call_site, GlobalDfgLocation{storage("register", 0x08U, 8U), false, {}});
    });
    call_input_started.get_future().wait();

    std::promise<void> call_output_started;
    auto call_output_reader = std::async(std::launch::async, [&, propagated_context] {
        telemetry::ContextScope context_scope{propagated_context};
        call_output_started.set_value();
        return service.resolve_call_output(
            reload_call_site, GlobalDfgLocation{storage("register", 0x08U, 8U), false, {}});
    });
    call_output_started.get_future().wait();
    const bool call_input_waits_for_shared_reload =
        call_input_reader.wait_for(std::chrono::milliseconds{100}) == std::future_status::timeout;
    const bool call_output_waits_for_shared_reload =
        call_output_reader.wait_for(std::chrono::milliseconds{100}) == std::future_status::timeout;

    std::promise<void> call_site_query_started;
    auto call_site_reader = std::async(std::launch::async, [&, propagated_context] {
        telemetry::ContextScope context_scope{propagated_context};
        call_site_query_started.set_value();
        return service.get_call_site_snapshot(reload_call_site);
    });
    call_site_query_started.get_future().wait();
    auto targets_reader = std::async(std::launch::async, [&, propagated_context] {
        telemetry::ContextScope context_scope{propagated_context};
        return service.get_call_targets(reload_call_site);
    });
    std::promise<void> target_update_started;
    auto target_updater = std::async(std::launch::async, [&, propagated_context] {
        telemetry::ContextScope context_scope{propagated_context};
        target_update_started.set_value();
        return service.update_call_targets_at(
            reload_input.function.key, Address{AddressSpaceId{"ram"}, 0x81b00U},
            {Address{AddressSpaceId{"ram"}, 0x81c00U}}, true);
    });
    target_update_started.get_future().wait();
    const bool call_site_query_finished_before_read_release =
        call_site_reader.wait_for(std::chrono::seconds{2}) == std::future_status::ready;
    const bool target_query_finished_before_read_release =
        targets_reader.wait_for(std::chrono::seconds{2}) == std::future_status::ready;
    const bool target_update_finished_before_read_release =
        target_updater.wait_for(std::chrono::seconds{2}) == std::future_status::ready;

    const auto write_count_before_publication = blocking_store->write_attempt_count();
    GlobalDfgFunctionInventoryPageRequest inventory_request;
    inventory_request.limit = 4U;
    auto inventory_reader = std::async(std::launch::async, [&, propagated_context] {
        telemetry::ContextScope context_scope{propagated_context};
        return service.get_function_inventory_page(inventory_request);
    });
    const bool inventory_finished_before_read_release =
        inventory_reader.wait_for(std::chrono::seconds{2}) == std::future_status::ready;
    auto publisher = std::async(std::launch::async, [&, propagated_context] {
        telemetry::ContextScope context_scope{propagated_context};
        return service.build_function(publication_input);
    });
    const bool publication_finished_before_read_release =
        publisher.wait_for(std::chrono::seconds{2}) == std::future_status::ready;
    const auto write_attempts_before_read_release = blocking_store->write_attempt_count();
    // Always release and join both operations before asserting, including when publication regresses to blocking.
    blocking_store->release_blocked_read();
    {
        auto resolved_value = value_reader.get();
        auto local_summary = local_reader.get();
        auto call_input = call_input_reader.get();
        auto call_output = call_output_reader.get();
        auto call_site_snapshot = call_site_reader.get();
        auto call_targets = targets_reader.get();
        auto target_update = target_updater.get();
        auto inventory = inventory_reader.get();
        auto published_graph = publisher.get();
        ASSERT_TRUE(resolved_value) << (resolved_value ? std::string{} : resolved_value.error().message);
        ASSERT_TRUE(local_summary) << (local_summary ? std::string{} : local_summary.error().message);
        ASSERT_TRUE(call_input) << (call_input ? std::string{} : call_input.error().message);
        ASSERT_TRUE(call_output) << (call_output ? std::string{} : call_output.error().message);
        ASSERT_TRUE(call_site_snapshot) << (call_site_snapshot ? std::string{} : call_site_snapshot.error().message);
        ASSERT_TRUE(call_targets) << (call_targets ? std::string{} : call_targets.error().message);
        ASSERT_TRUE(target_update) << (target_update ? std::string{} : target_update.error().message);
        ASSERT_TRUE(inventory) << (inventory ? std::string{} : inventory.error().message);
        ASSERT_TRUE(published_graph) << (published_graph ? std::string{} : published_graph.error().message);

        EXPECT_TRUE(inventory_finished_before_read_release)
            << "Metadata-only inventory must not wait behind an unrelated function-body reload.";
        EXPECT_TRUE(call_site_query_finished_before_read_release)
            << "A call-site snapshot should be served from compact call-boundary facts without loading its owner graph.";
        EXPECT_TRUE(target_query_finished_before_read_release)
            << "A target query should resolve caller identity and direct targets from body-free metadata.";
        EXPECT_TRUE(target_update_finished_before_read_release)
            << "Address-based target updates should use indexed instruction ownership without waiting for a graph body.";
        EXPECT_TRUE(call_input_waits_for_shared_reload)
            << "Call-input resolution should wait for the existing owner-body reload instead of loading under the service lock.";
        EXPECT_TRUE(call_output_waits_for_shared_reload)
            << "Call-output resolution should wait for the existing owner-body reload instead of loading under the service lock.";
        EXPECT_TRUE(publication_finished_before_read_release)
            << "A blocked graph-body read must not hold the service graph-state lock needed to publish another function.";
        EXPECT_GT(write_attempts_before_read_release, write_count_before_publication)
            << "The concurrent publication should complete its durable body write before the blocked reload is released.";
        EXPECT_EQ(local_summary->graph_version, reload_revision);
        EXPECT_EQ(resolved_value->graph_version, reload_revision);
        EXPECT_EQ(call_input->graph_version, reload_revision);
        EXPECT_EQ(call_output->graph_version, reload_revision);
        EXPECT_EQ(call_site_snapshot->caller_graph_version, reload_revision);
        EXPECT_EQ(call_site_snapshot->call_site, reload_call_site);
        EXPECT_EQ(call_targets->functions.size(), 0U);
        EXPECT_EQ(blocking_store->read_attempt_count(), blocked_read_count)
            << "Concurrent queries for the same evicted owner must join the blocked body read instead of starting more reads.";
        /// Checks that a completed public call-site query records its body-free index contract in telemetry.
        /// @param span_name Exact service span identifying the tested target operation.
        /// @return True when the captured span marks the compact call-site index as its source.
        const auto has_body_free_call_site_span = [&](std::string_view span_name) {
            return std::ranges::any_of(spans.spans(), [&](const telemetry::CapturedSpanRecord& span) {
                if (span.name != span_name)
                    return false;
                return std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
                    const auto* value = std::get_if<bool>(&field.value);
                    return field.key == "recode.global_dfg.call_site.body_free_index" && value && *value;
                });
            });
        };
        EXPECT_TRUE(has_body_free_call_site_span("global_dfg.service.get_call_site_snapshot"));
        EXPECT_TRUE(has_body_free_call_site_span("global_dfg.service.get_call_targets"));
        EXPECT_TRUE(has_body_free_call_site_span("global_dfg.service.update_call_targets_at"));
        EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
            return span.name == "global_dfg.service.graph_body_reload" &&
                   std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
                       const auto* value = std::get_if<bool>(&field.value);
                       return field.key == "recode.global_dfg.graph_body.service_lock_released" && value && *value;
                   });
        })) << "Reload telemetry should state whether the service graph-state lock was released during body I/O.";
        EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
            return span.name == "global_dfg.query.resolve_value_at" &&
                   std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
                       const auto* value = std::get_if<bool>(&field.value);
                       return field.key == "recode.global_dfg.query.root_body_acquired_before_service_lock" && value &&
                              *value;
                   });
        })) << "A root value query must acquire an evicted body before taking the service snapshot lock.";
        EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
            return span.name == "global_dfg.query.resolve_call_input" &&
                   std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
                       const auto* value = std::get_if<bool>(&field.value);
                       return field.key == "recode.global_dfg.query.root_body_acquired_before_service_lock" && value &&
                              *value;
                   });
        })) << "Call-input resolution must acquire its root owner body before taking the service snapshot lock.";
        EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
            return span.name == "global_dfg.query.resolve_call_output" &&
                   std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
                       const auto* value = std::get_if<bool>(&field.value);
                       return field.key == "recode.global_dfg.query.root_body_acquired_before_service_lock" && value &&
                              *value;
                   });
        })) << "Call-output resolution must acquire its root owner body before taking the service snapshot lock.";
    }
    std::error_code cleanup_error;
    std::filesystem::remove_all(root, cleanup_error);
    ASSERT_FALSE(cleanup_error) << cleanup_error.message();
}

/// Verifies an exact direct return target is loaded before resolver snapshot locking.
/// Keeping the caller pinned isolates the cold callee read, and concurrent publication proves that read never owns
/// the service graph-state lock; the final constant check protects return-value behavior across the two-phase query.
TEST(GlobalDfgServiceBodyResidency, ExactReturnTargetReloadDoesNotHoldQueryLock) {
    telemetry::SpanCaptureScope spans;
    const auto sequence = std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    const auto root = std::filesystem::temp_directory_path() / ("recode-gdf-unlocked-target-read-" + sequence);
    auto backing_store = std::make_shared<FileGlobalDfgFunctionBodyStore>(root);
    auto blocking_store = std::make_shared<BlockingGlobalDfgFunctionBodyStore>(backing_store);
    GlobalDfgServiceOptions options;
    options.function_body_store = blocking_store;
    options.maximum_resident_graph_body_bytes = 0U;
    GlobalDataFlowService service{options};

    constexpr std::uint64_t caller_entry = 0x81d00U;
    constexpr std::uint64_t callee_entry = 0x81e00U;
    constexpr std::uint64_t returned_constant = 0x5a31U;
    FlowInfo call_flow{FlowKind::call, Address{AddressSpaceId{"ram"}, callee_entry}, std::nullopt, true, false};
    auto caller_input = function_input(
        "cold_return_caller", "ram", caller_entry,
        {one_operation_instruction("cold_return_caller", "ram", caller_entry,
                                   operation(PcodeOpcode::call, std::nullopt, {storage("const", callee_entry)}),
                                   call_flow),
         one_operation_instruction("cold_return_caller", "ram", caller_entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    auto callee_input = function_input(
        "cold_return_callee", "ram", callee_entry,
        {one_operation_instruction("cold_return_callee", "ram", callee_entry,
                                   operation(PcodeOpcode::copy, storage("register", 0U, 8U),
                                             {storage("const", returned_constant)})),
         one_operation_instruction("cold_return_callee", "ram", callee_entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});

    // Drop the target builder handle so its body must be reloaded, while retaining only the caller needed by the query.
    {
        const auto built = service.build_function(callee_input);
        ASSERT_TRUE(built) << (built ? std::string{} : built.error().message);
    }
    const auto caller_graph = service.build_function(caller_input);
    ASSERT_TRUE(caller_graph) << (caller_graph ? std::string{} : caller_graph.error().message);
    const auto call = std::ranges::find_if((*caller_graph)->call_boundaries, [](const auto& boundary) {
        return boundary.kind == GlobalDfgCallKind::direct;
    });
    ASSERT_NE(call, (*caller_graph)->call_boundaries.end());
    const auto call_site = call->id;

    auto publication_input = function_input(
        "unrelated_cold_target_publication", "ram", 0x81f00U,
        {one_operation_instruction("unrelated_cold_target_publication", "ram", 0x81f00U,
                                   operation(PcodeOpcode::copy, storage("unique", 0x20U, 8U),
                                             {storage("register", 0x08U, 8U)}))});
    blocking_store->block_next_read();
    const auto propagated_context = telemetry::capture_context();
    auto resolver = std::async(std::launch::async, [&, propagated_context] {
        telemetry::ContextScope context_scope{propagated_context};
        return service.resolve_call_output(call_site, GlobalDfgLocation{storage("register", 0U, 8U), false, {}});
    });
    const bool target_read_reached_barrier = blocking_store->wait_until_read_blocked(std::chrono::seconds{5});
    if (!target_read_reached_barrier) {
        blocking_store->release_blocked_read();
        const auto unexpected_result = resolver.get();
        EXPECT_TRUE(unexpected_result) << (unexpected_result ? std::string{} : unexpected_result.error().message);
        FAIL() << "The exact return-target body reload did not reach the test-controlled storage barrier.";
        return;
    }

    std::promise<void> publication_started;
    auto publisher = std::async(std::launch::async, [&, propagated_context] {
        telemetry::ContextScope context_scope{propagated_context};
        publication_started.set_value();
        return service.build_function(publication_input);
    });
    publication_started.get_future().wait();
    const bool publication_finished_before_target_release =
        publisher.wait_for(std::chrono::seconds{2}) == std::future_status::ready;
    blocking_store->release_blocked_read();
    const auto resolved = resolver.get();
    const auto published = publisher.get();
    ASSERT_TRUE(resolved) << (resolved ? std::string{} : resolved.error().message);
    ASSERT_TRUE(published) << (published ? std::string{} : published.error().message);
    EXPECT_TRUE(publication_finished_before_target_release)
        << "A cold exact callee body read must not retain the graph-state lock needed by unrelated publication.";
    EXPECT_FALSE(resolved->has_unresolved_remainder) << resolved->incomplete_reason;
    EXPECT_TRUE(std::ranges::any_of(resolved->alternatives, [&](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::operation_output &&
               alternative.value.function == callee_input.function.key;
    })) << "Two-phase target acquisition must preserve the exact callee SSA return value.";
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "global_dfg.query.resolve_call_output" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
                   const auto* value = std::get_if<bool>(&field.value);
                   return field.key == "recode.global_dfg.query.exact_target_body_prefetched" && value && *value;
               });
    }));
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        if (span.name != "global_dfg.query.resolve_call_output")
            return false;
        return std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
            const auto* value = std::get_if<std::int64_t>(&field.value);
            return field.key == "recode.global_dfg.query.target_body_prefetch_retry_count" && value && *value >= 1;
        });
    })) << "The resolver should reselect its target after unrelated publication changes the target snapshot.";

    std::error_code cleanup_error;
    std::filesystem::remove_all(root, cleanup_error);
    ASSERT_FALSE(cleanup_error) << cleanup_error.message();
}

/// Verifies a grounded recursive-return solver reloads each cold SCC proof member outside the service snapshot lock.
/// The requested root member remains pinned while its recursive peer is cold; unrelated publication proceeds while
/// the peer reload is paused, proving proof-member discovery follows the normal two-phase target-lock protocol.
TEST(GlobalDfgServiceBodyResidency, RecursiveReturnProofMemberReloadDoesNotHoldQueryLock) {
    telemetry::SpanCaptureScope spans;
    const auto sequence = std::to_string(
        std::chrono::steady_clock::now().time_since_epoch().count());
    const auto root = std::filesystem::temp_directory_path() /
                      ("recode-gdf-recursive-proof-member-reload-" + sequence);
    auto backing_store = std::make_shared<FileGlobalDfgFunctionBodyStore>(root);
    auto blocking_store = std::make_shared<BlockingGlobalDfgFunctionBodyStore>(backing_store);
    GlobalDfgServiceOptions options;
    options.function_body_store = blocking_store;
    options.maximum_resident_graph_body_bytes = 0U;
    GlobalDataFlowService service{options};

    constexpr std::uint64_t member_a_entry = 0x82200U;
    constexpr std::uint64_t member_b_entry = 0x82220U;
    constexpr std::uint64_t caller_entry = 0x82240U;
    constexpr std::uint64_t unrelated_entry = 0x82260U;
    const auto rcx = storage("register", 0x08U, 8U);
    const auto rax = storage("register", 0x00U, 8U);

    /// Builds a two-exit recursive SCC member with one unchanged recursive return and one independent constant.
    /// @param name Stable identity label used in generated graph nodes and body records.
    /// @param entry Function entry separating this local body from other fixture members.
    /// @param recursive_target Direct-call target whose return value this member relays on its recursive path.
    /// @param terminal_value Constant independently returned by the base branch.
    /// @return Complete Low P-code input with a branch-local grounded RAX return and a recursive relay return.
    const auto make_member = [&](std::string name, std::uint64_t entry, std::uint64_t recursive_target,
                                 std::uint64_t terminal_value) {
        const auto condition = storage("unique", entry + 0x10U, 1U);
        const auto decremented = storage("unique", entry + 0x18U, 8U);
        FlowInfo base_branch;
        base_branch.kind = FlowKind::conditional_branch;
        base_branch.target = Address{AddressSpaceId{"ram"}, entry + 6U};
        base_branch.has_fallthrough = true;
        FlowInfo recursive_call;
        recursive_call.kind = FlowKind::call;
        recursive_call.target = Address{AddressSpaceId{"ram"}, recursive_target};
        recursive_call.has_fallthrough = true;
        return function_input(
            name, "ram", entry,
            {one_operation_instruction(name, "ram", entry,
                                       operation(PcodeOpcode::int_equal, condition,
                                                 {rcx, storage("const", 0U, 8U)})),
             one_operation_instruction(name, "ram", entry + 1U,
                                       operation(PcodeOpcode::cbranch, std::nullopt,
                                                 {storage("const", entry + 6U, 8U), condition}), base_branch),
             one_operation_instruction(name, "ram", entry + 2U,
                                       operation(PcodeOpcode::int_sub, decremented,
                                                 {rcx, storage("const", 1U, 8U)})),
             one_operation_instruction(name, "ram", entry + 3U,
                                       operation(PcodeOpcode::copy, rcx, {decremented})),
             one_operation_instruction(name, "ram", entry + 4U,
                                       operation(PcodeOpcode::call, std::nullopt,
                                                 {storage("const", recursive_target, 8U)}), recursive_call),
             one_operation_instruction(name, "ram", entry + 5U,
                                       operation(PcodeOpcode::return_op, std::nullopt,
                                                 {storage("const", 0U)}), return_flow()),
             one_operation_instruction(name, "ram", entry + 6U,
                                       operation(PcodeOpcode::copy, rax,
                                                 {storage("const", terminal_value, 8U)})),
             one_operation_instruction(name, "ram", entry + 7U,
                                       operation(PcodeOpcode::return_op, std::nullopt,
                                                 {storage("const", 0U)}), return_flow())});
    };

    const auto member_a = make_member("cold_recursive_return_A", member_a_entry, member_b_entry, 0x41U);
    const auto member_b = make_member("cold_recursive_return_B", member_b_entry, member_a_entry, 0x52U);
    // Keep the query root body alive so a zero-byte cache cannot make its ordinary target acquisition consume the
    // barrier intended for the other SCC member's structural proof.
    const auto root_member_pin = service.build_function(member_a);
    ASSERT_TRUE(root_member_pin) << (root_member_pin ? std::string{} : root_member_pin.error().message);
    {
        const auto built_peer = service.build_function(member_b);
        ASSERT_TRUE(built_peer) << (built_peer ? std::string{} : built_peer.error().message);
    }

    const FlowInfo root_call_flow{FlowKind::call, Address{AddressSpaceId{"ram"}, member_a_entry},
                                  std::nullopt, true, false};
    const auto caller_input = function_input(
        "cold_recursive_return_caller", "ram", caller_entry,
        {one_operation_instruction("cold_recursive_return_caller", "ram", caller_entry,
                                   operation(PcodeOpcode::call, std::nullopt,
                                             {storage("const", member_a_entry, 8U)}), root_call_flow),
         one_operation_instruction("cold_recursive_return_caller", "ram", caller_entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}), return_flow())});
    const auto caller_graph = service.build_function(caller_input);
    ASSERT_TRUE(caller_graph) << (caller_graph ? std::string{} : caller_graph.error().message);
    const auto root_call = std::ranges::find((*caller_graph)->call_boundaries, member_a_entry,
                                             &GlobalDfgCallBoundary::direct_target);
    ASSERT_NE(root_call, (*caller_graph)->call_boundaries.end());
    const auto root_call_site = root_call->id;
    ASSERT_EQ(blocking_store->read_attempt_count(), 0U);

    // Prove this exact fixture enters the bounded component solver before using the barrier. The zero-byte cache
    // drops B again when the warm query releases its component handle, while the explicit A pin remains alive.
    const auto warm_summary = service.resolve_call_output(root_call_site, GlobalDfgLocation{rax, false, {}});
    ASSERT_TRUE(warm_summary) << (warm_summary ? std::string{} : warm_summary.error().message);
    ASSERT_FALSE(warm_summary->has_unresolved_remainder) << warm_summary->incomplete_reason;
    EXPECT_EQ(warm_summary->alternatives.size(), 2U);
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        if (span.name != "global_dfg.solve_grounded_recursive_return_component")
            return false;
        const auto outcome = std::ranges::find_if(span.attributes, [](const telemetry::Field& field) {
            return field.key == "recode.global_dfg.recursive_return.outcome";
        });
        return outcome != span.attributes.end() && std::get_if<std::string>(&outcome->value) &&
               *std::get_if<std::string>(&outcome->value) == "complete";
    })) << "The warm query must confirm this fixture is handled by the bounded two-member return-SCC solver.";

    const auto publication_input = function_input(
        "recursive_return_proof_member_unrelated_publication", "ram", unrelated_entry,
        {one_operation_instruction("recursive_return_proof_member_unrelated_publication", "ram", unrelated_entry,
                                   operation(PcodeOpcode::copy, storage("unique", 0x20U, 8U),
                                             {storage("register", 0x08U, 8U)}))});
    // A stays resident through the pinned handle; the next body-store read must therefore be B's SCC proof body.
    blocking_store->block_next_read();
    const auto propagated_context = telemetry::capture_context();
    auto resolver = std::async(std::launch::async, [&, propagated_context] {
        telemetry::ContextScope context_scope{propagated_context};
        return service.resolve_call_output(root_call_site, GlobalDfgLocation{rax, false, {}});
    });
    const bool proof_member_read_reached_barrier = blocking_store->wait_until_read_blocked(std::chrono::seconds{5});
    if (!proof_member_read_reached_barrier) {
        blocking_store->release_blocked_read();
        static_cast<void>(resolver.get());
        FAIL() << "Recursive return SCC analysis did not reload its second cold member body.";
        return;
    }

    std::promise<void> publication_started;
    auto publisher = std::async(std::launch::async, [&, propagated_context] {
        telemetry::ContextScope context_scope{propagated_context};
        publication_started.set_value();
        return service.build_function(publication_input);
    });
    publication_started.get_future().wait();
    const bool publication_finished_before_release =
        publisher.wait_for(std::chrono::seconds{2}) == std::future_status::ready;
    blocking_store->release_blocked_read();
    const auto resolved = resolver.get();
    const auto published = publisher.get();
    ASSERT_TRUE(published) << (published ? std::string{} : published.error().message);
    EXPECT_TRUE(publication_finished_before_release)
        << "Reloading a recursive component proof member must release the service lock before body-store I/O.";
    ASSERT_FALSE(resolved)
        << "The in-flight query must reject its partial SCC proof after publication changes the target snapshot.";
    EXPECT_EQ(resolved.error().code, DiagnosticCode::conflict);
    EXPECT_EQ(resolved.error().message,
              "Global DFG target snapshot changed while resolving call effects");

    const auto reload_spans = spans.spans();
    const auto reload_count = std::ranges::count_if(reload_spans, [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "global_dfg.service.graph_body_reload";
    });
    EXPECT_GE(reload_count, 2U)
        << "The test should observe both warm and blocked reloads of the recursive proof member.";
    EXPECT_TRUE(std::ranges::all_of(reload_spans, [](const telemetry::CapturedSpanRecord& span) {
        if (span.name != "global_dfg.service.graph_body_reload")
            return true;
        return std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
            const auto* released = std::get_if<bool>(&field.value);
            return field.key == "recode.global_dfg.graph_body.service_lock_released" && released && *released;
        });
    })) << "Every body reload in recursive-return query retries must report the service snapshot unlocked.";
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "global_dfg.solve_grounded_recursive_return_component" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
                   const auto* member_count = std::get_if<std::int64_t>(&field.value);
                   return field.key == "recode.global_dfg.recursive_return.component_member_count" &&
                          member_count && *member_count == 2;
               });
    })) << "The blocked second body acquisition must originate in the grounded two-member SCC solver.";

    std::error_code cleanup_error;
    std::filesystem::remove_all(root, cleanup_error);
    ASSERT_FALSE(cleanup_error) << cleanup_error.message();
}

/// Verifies a grounded recursive-return SCC obeys its aggregate cold-peer body budget before reloading members.
/// The metadata preflight must reject the proof as one bounded unit, report its estimated footprint, and leave every
/// peer body untouched by the SCC solver so the enclosing query can continue through its conservative fallback.
TEST(GlobalDfgServiceBodyResidency, RecursiveReturnComponentHonorsAggregatePeerBodyByteBudget) {
    telemetry::SpanCaptureScope spans;
    const auto sequence = std::to_string(
        std::chrono::steady_clock::now().time_since_epoch().count());
    const auto root = std::filesystem::temp_directory_path() /
                      ("recode-gdf-recursive-return-component-byte-budget-" + sequence);
    auto backing_store = std::make_shared<FileGlobalDfgFunctionBodyStore>(root);
    auto body_store = std::make_shared<BlockingGlobalDfgFunctionBodyStore>(backing_store);
    GlobalDfgServiceOptions options;
    options.function_body_store = body_store;
    options.maximum_resident_graph_body_bytes = 0U;
    options.maximum_recursive_return_component_peer_body_bytes = 1U;
    GlobalDataFlowService service{options};

    constexpr std::uint64_t member_a_entry = 0x82300U;
    constexpr std::uint64_t member_b_entry = 0x82320U;
    constexpr std::uint64_t caller_entry = 0x82340U;
    const auto rcx = storage("register", 0x08U, 8U);
    const auto rax = storage("register", 0x00U, 8U);

    /// Builds a bounded two-exit SCC member whose recursive return is an unchanged call result.
    /// @param name Stable identity label used for graph values and immutable body records.
    /// @param entry Function entry address assigned to the fixture member.
    /// @param recursive_target Direct-call target forming the two-member cycle.
    /// @param terminal_value Constant returned by the independent base branch.
    /// @return Complete Low P-code input containing one recursive relay and one grounded terminal return.
    const auto make_member = [&](std::string name, std::uint64_t entry, std::uint64_t recursive_target,
                                 std::uint64_t terminal_value) {
        const auto condition = storage("unique", entry + 0x10U, 1U);
        const auto decremented = storage("unique", entry + 0x18U, 8U);
        FlowInfo base_branch;
        base_branch.kind = FlowKind::conditional_branch;
        base_branch.target = Address{AddressSpaceId{"ram"}, entry + 6U};
        base_branch.has_fallthrough = true;
        FlowInfo recursive_call;
        recursive_call.kind = FlowKind::call;
        recursive_call.target = Address{AddressSpaceId{"ram"}, recursive_target};
        recursive_call.has_fallthrough = true;
        return function_input(
            name, "ram", entry,
            {one_operation_instruction(name, "ram", entry,
                                       operation(PcodeOpcode::int_equal, condition,
                                                 {rcx, storage("const", 0U, 8U)})),
             one_operation_instruction(name, "ram", entry + 1U,
                                       operation(PcodeOpcode::cbranch, std::nullopt,
                                                 {storage("const", entry + 6U, 8U), condition}), base_branch),
             one_operation_instruction(name, "ram", entry + 2U,
                                       operation(PcodeOpcode::int_sub, decremented,
                                                 {rcx, storage("const", 1U, 8U)})),
             one_operation_instruction(name, "ram", entry + 3U,
                                       operation(PcodeOpcode::copy, rcx, {decremented})),
             one_operation_instruction(name, "ram", entry + 4U,
                                       operation(PcodeOpcode::call, std::nullopt,
                                                 {storage("const", recursive_target, 8U)}), recursive_call),
             one_operation_instruction(name, "ram", entry + 5U,
                                       operation(PcodeOpcode::return_op, std::nullopt,
                                                 {storage("const", 0U)}), return_flow()),
             one_operation_instruction(name, "ram", entry + 6U,
                                       operation(PcodeOpcode::copy, rax,
                                                 {storage("const", terminal_value, 8U)})),
             one_operation_instruction(name, "ram", entry + 7U,
                                       operation(PcodeOpcode::return_op, std::nullopt,
                                                 {storage("const", 0U)}), return_flow())});
    };

    const auto member_a = make_member("budget_recursive_return_A", member_a_entry, member_b_entry, 0x61U);
    const auto member_b = make_member("budget_recursive_return_B", member_b_entry, member_a_entry, 0x72U);
    // Keep A pinned as the query root while B is represented only by body-free metadata and its durable record.
    const auto root_member_pin = service.build_function(member_a);
    ASSERT_TRUE(root_member_pin) << (root_member_pin ? std::string{} : root_member_pin.error().message);
    {
        const auto built_peer = service.build_function(member_b);
        ASSERT_TRUE(built_peer) << (built_peer ? std::string{} : built_peer.error().message);
    }

    const FlowInfo root_call_flow{FlowKind::call, Address{AddressSpaceId{"ram"}, member_a_entry},
                                  std::nullopt, true, false};
    const auto caller_input = function_input(
        "budget_recursive_return_caller", "ram", caller_entry,
        {one_operation_instruction("budget_recursive_return_caller", "ram", caller_entry,
                                   operation(PcodeOpcode::call, std::nullopt,
                                             {storage("const", member_a_entry, 8U)}), root_call_flow),
         one_operation_instruction("budget_recursive_return_caller", "ram", caller_entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}), return_flow())});
    const auto caller_graph = service.build_function(caller_input);
    ASSERT_TRUE(caller_graph) << (caller_graph ? std::string{} : caller_graph.error().message);
    const auto root_call = std::ranges::find((*caller_graph)->call_boundaries, member_a_entry,
                                             &GlobalDfgCallBoundary::direct_target);
    ASSERT_NE(root_call, (*caller_graph)->call_boundaries.end());

    const auto query = service.resolve_call_output(root_call->id, GlobalDfgLocation{rax, false, {}});
    ASSERT_TRUE(query) << (query ? std::string{} : query.error().message);
    const auto captured_spans = spans.spans();
    const auto component_span = std::ranges::find_if(captured_spans, [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "global_dfg.solve_grounded_recursive_return_component" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
                   const auto* value = std::get_if<std::string>(&field.value);
                   return field.key == "recode.global_dfg.recursive_return.outcome" && value &&
                          *value == "body_budget";
               });
    });
    ASSERT_NE(component_span, captured_spans.end())
        << "The fixture must reach the recursive-return SCC solver and take its byte-budget fallback.";

    /// Reads one bounded integer result attribute from the captured SCC span.
    /// @param key Exact telemetry attribute key whose recorded value is required.
    /// @return The signed integer attribute when present and correctly typed, otherwise no value.
    const auto integer_attribute = [&](std::string_view key) -> std::optional<std::int64_t> {
        const auto found = std::ranges::find_if(component_span->attributes, [key](const telemetry::Field& field) {
            return field.key == key;
        });
        if (found == component_span->attributes.end())
            return std::nullopt;
        const auto* value = std::get_if<std::int64_t>(&found->value);
        return value ? std::optional<std::int64_t>{*value} : std::nullopt;
    };
    EXPECT_EQ(integer_attribute("recode.global_dfg.recursive_return.component_member_count"), 2);
    EXPECT_EQ(integer_attribute("recode.global_dfg.recursive_return.peer_body_byte_budget"), 1);
    const auto estimate = integer_attribute("recode.global_dfg.recursive_return.estimated_peer_body_bytes");
    ASSERT_TRUE(estimate);
    EXPECT_GT(*estimate, 1);
    EXPECT_EQ(integer_attribute("recode.global_dfg.recursive_return.peer_body_acquisition_count"), 0);
    EXPECT_EQ(integer_attribute("recode.global_dfg.recursive_return.acquired_peer_body_bytes"), 0);

    std::error_code cleanup_error;
    std::filesystem::remove_all(root, cleanup_error);
    ASSERT_FALSE(cleanup_error) << cleanup_error.message();
}

/// Verifies the general leaf resolver reacquires a relay-chain leaf outside its active query lock.
/// A cold leaf is first loaded to reject it as another transparent relay, then released by the zero-byte cache; the
/// fallback leaf query must release the same lock for its second read so unrelated publication can finish.
TEST(GlobalDfgServiceBodyResidency, ReturnRelayLeafReloadDoesNotHoldQueryLock) {
    telemetry::SpanCaptureScope spans;
    const auto sequence = std::to_string(
        std::chrono::steady_clock::now().time_since_epoch().count());
    const auto root = std::filesystem::temp_directory_path() /
                      ("recode-gdf-return-relay-leaf-reload-" + sequence);
    auto backing_store = std::make_shared<FileGlobalDfgFunctionBodyStore>(root);
    auto blocking_store = std::make_shared<BlockingGlobalDfgFunctionBodyStore>(backing_store);
    GlobalDfgServiceOptions options;
    options.function_body_store = blocking_store;
    options.maximum_resident_graph_body_bytes = 0U;
    GlobalDataFlowService service{options};

    constexpr std::uint64_t leaf_entry = 0x82280U;
    constexpr std::uint64_t relay_entry = 0x82290U;
    constexpr std::uint64_t caller_entry = 0x822a0U;
    constexpr std::uint64_t unrelated_entry = 0x822b0U;
    constexpr std::uint64_t return_constant = 0xa641U;
    const auto rax = storage("register", 0x00U, 8U);
    const auto leaf_input = function_input(
        "cold_return_relay_leaf", "ram", leaf_entry,
        {one_operation_instruction("cold_return_relay_leaf", "ram", leaf_entry,
                                   operation(PcodeOpcode::copy, rax,
                                             {storage("const", return_constant, 8U)})),
         one_operation_instruction("cold_return_relay_leaf", "ram", leaf_entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}), return_flow())});
    {
        const auto built_leaf = service.build_function(leaf_input);
        ASSERT_TRUE(built_leaf) << (built_leaf ? std::string{} : built_leaf.error().message);
    }

    const FlowInfo leaf_call_flow{FlowKind::call, Address{AddressSpaceId{"ram"}, leaf_entry},
                                  std::nullopt, true, false};
    const auto relay_input = function_input(
        "cold_return_relay", "ram", relay_entry,
        {one_operation_instruction("cold_return_relay", "ram", relay_entry,
                                   operation(PcodeOpcode::call, std::nullopt,
                                             {storage("const", leaf_entry, 8U)}), leaf_call_flow),
         one_operation_instruction("cold_return_relay", "ram", relay_entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}), return_flow())});
    // Pin the relay and caller so both cold store reads in the query must belong to the leaf.
    const auto relay_pin = service.build_function(relay_input);
    ASSERT_TRUE(relay_pin) << (relay_pin ? std::string{} : relay_pin.error().message);

    const FlowInfo relay_call_flow{FlowKind::call, Address{AddressSpaceId{"ram"}, relay_entry},
                                   std::nullopt, true, false};
    const auto caller_input = function_input(
        "cold_return_relay_caller", "ram", caller_entry,
        {one_operation_instruction("cold_return_relay_caller", "ram", caller_entry,
                                   operation(PcodeOpcode::call, std::nullopt,
                                             {storage("const", relay_entry, 8U)}), relay_call_flow),
         one_operation_instruction("cold_return_relay_caller", "ram", caller_entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}), return_flow())});
    const auto caller_graph = service.build_function(caller_input);
    ASSERT_TRUE(caller_graph) << (caller_graph ? std::string{} : caller_graph.error().message);
    const auto root_call = std::ranges::find((*caller_graph)->call_boundaries, relay_entry,
                                             &GlobalDfgCallBoundary::direct_target);
    ASSERT_NE(root_call, (*caller_graph)->call_boundaries.end());
    const auto root_call_site = root_call->id;
    ASSERT_EQ(blocking_store->read_attempt_count(), 0U);

    const auto publication_input = function_input(
        "return_relay_leaf_unrelated_publication", "ram", unrelated_entry,
        {one_operation_instruction("return_relay_leaf_unrelated_publication", "ram", unrelated_entry,
                                   operation(PcodeOpcode::copy, storage("unique", 0x20U, 8U),
                                             {storage("register", 0x08U, 8U)}))});
    // The relay proof reads the leaf once; the non-relay fallback must acquire the evicted body a second time.
    blocking_store->block_read_after(1U);
    const auto propagated_context = telemetry::capture_context();
    auto resolver = std::async(std::launch::async, [&, propagated_context] {
        telemetry::ContextScope context_scope{propagated_context};
        return service.resolve_call_output(root_call_site, GlobalDfgLocation{rax, false, {}});
    });
    const bool fallback_leaf_read_reached_barrier =
        blocking_store->wait_until_read_blocked(std::chrono::seconds{5});
    if (!fallback_leaf_read_reached_barrier) {
        blocking_store->release_blocked_read();
        static_cast<void>(resolver.get());
        FAIL() << "The general leaf fallback did not reacquire its evicted return-relay target.";
        return;
    }

    std::promise<void> publication_started;
    auto publisher = std::async(std::launch::async, [&, propagated_context] {
        telemetry::ContextScope context_scope{propagated_context};
        publication_started.set_value();
        return service.build_function(publication_input);
    });
    publication_started.get_future().wait();
    const bool publication_finished_before_release =
        publisher.wait_for(std::chrono::seconds{2}) == std::future_status::ready;
    blocking_store->release_blocked_read();
    const auto resolved = resolver.get();
    const auto published = publisher.get();
    ASSERT_TRUE(published) << (published ? std::string{} : published.error().message);
    EXPECT_TRUE(publication_finished_before_release)
        << "The fallback query must release its active snapshot lock before reloading the relay leaf.";
    ASSERT_FALSE(resolved)
        << "The in-flight fallback must reject partial resolution after concurrent publication changes its epoch.";
    EXPECT_EQ(resolved.error().code, DiagnosticCode::conflict);

    const auto reload_spans = spans.spans();
    EXPECT_GE(std::ranges::count_if(reload_spans, [](const telemetry::CapturedSpanRecord& span) {
                  return span.name == "global_dfg.service.graph_body_reload";
              }),
              2U) << "Relay proof and general leaf evaluation must each reacquire the cold body.";
    EXPECT_TRUE(std::ranges::all_of(reload_spans, [](const telemetry::CapturedSpanRecord& span) {
        if (span.name != "global_dfg.service.graph_body_reload")
            return true;
        return std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
            const auto* released = std::get_if<bool>(&field.value);
            return field.key == "recode.global_dfg.graph_body.service_lock_released" && released && *released;
        });
    })) << "Both relay-chain body reads must report that the service snapshot lock was released.";

    std::error_code cleanup_error;
    std::filesystem::remove_all(root, cleanup_error);
    ASSERT_FALSE(cleanup_error) << cleanup_error.message();
}

/// Verifies positive reverse-summary caching does not materialize unrelated caller bodies while a slice is locked.
/// The queried target consumes the incoming register, while an additional caller exists only in the body-free reverse
/// call index; caching that caller's May summary needs its identity and revision, never its local graph body.
TEST(GlobalDfgServiceBodyResidency, SlicePositiveSummaryCacheSeedingUsesBodyFreeCallerFacts) {
    telemetry::SpanCaptureScope spans;
    const auto sequence = std::to_string(
        std::chrono::steady_clock::now().time_since_epoch().count());
    const auto root = std::filesystem::temp_directory_path() /
                      ("recode-gdf-summary-cache-body-free-" + sequence);
    auto backing_store = std::make_shared<FileGlobalDfgFunctionBodyStore>(root);
    auto counting_store = std::make_shared<BlockingGlobalDfgFunctionBodyStore>(backing_store);
    GlobalDfgServiceOptions options;
    options.function_body_store = counting_store;
    options.maximum_resident_graph_body_bytes = 0U;
    GlobalDataFlowService service{options};

    constexpr std::uint64_t consumer_entry = 0x822c0U;
    constexpr std::uint64_t queried_caller_entry = 0x822d0U;
    constexpr std::uint64_t unrelated_caller_entry = 0x822e0U;
    const auto rcx = storage("register", 0x08U, 8U);
    const auto consumer_entry_value = storage("unique", 0x40U, 8U);
    const FlowInfo consumer_call_flow{FlowKind::call, Address{AddressSpaceId{"ram"}, consumer_entry},
                                      std::nullopt, true, false};

    const auto consumer_input = function_input(
        "summary_cache_input_consumer", "ram", consumer_entry,
        {one_operation_instruction("summary_cache_input_consumer", "ram", consumer_entry,
                                   operation(PcodeOpcode::copy, consumer_entry_value, {rcx})),
         one_operation_instruction("summary_cache_input_consumer", "ram", consumer_entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}), return_flow())});
    {
        const auto built = service.build_function(consumer_input);
        ASSERT_TRUE(built) << (built ? std::string{} : built.error().message);
    }

    const auto queried_caller_input = function_input(
        "summary_cache_queried_caller", "ram", queried_caller_entry,
        {one_operation_instruction("summary_cache_queried_caller", "ram", queried_caller_entry,
                                   operation(PcodeOpcode::copy, rcx, {storage("const", 0x55U, 8U)})),
         one_operation_instruction("summary_cache_queried_caller", "ram", queried_caller_entry + 1U,
                                   operation(PcodeOpcode::call, std::nullopt,
                                             {storage("const", consumer_entry, 8U)}),
                                   consumer_call_flow),
         one_operation_instruction("summary_cache_queried_caller", "ram", queried_caller_entry + 2U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}), return_flow())});
    GlobalDfgId caller_register_definition{};
    {
        const auto built = service.build_function(queried_caller_input);
        ASSERT_TRUE(built) << (built ? std::string{} : built.error().message);
        const auto definition = std::ranges::find_if((*built)->operations, [](const auto& candidate) {
            return candidate.low_pcode.opcode == PcodeOpcode::copy && candidate.low_pcode.output.has_value();
        });
        ASSERT_NE(definition, (*built)->operations.end());
        ASSERT_TRUE(definition->output);
        caller_register_definition = *definition->output;
    }

    const auto unrelated_caller_input = function_input(
        "summary_cache_unrelated_caller", "ram", unrelated_caller_entry,
        {one_operation_instruction("summary_cache_unrelated_caller", "ram", unrelated_caller_entry,
                                   operation(PcodeOpcode::call, std::nullopt,
                                             {storage("const", consumer_entry, 8U)}),
                                   consumer_call_flow),
         one_operation_instruction("summary_cache_unrelated_caller", "ram", unrelated_caller_entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}), return_flow())});
    {
        const auto built = service.build_function(unrelated_caller_input);
        ASSERT_TRUE(built) << (built ? std::string{} : built.error().message);
    }
    ASSERT_EQ(counting_store->read_attempt_count(), 0U);

    const auto slice = service.forward_slice(
        GlobalDfgSliceOrigin{queried_caller_input.function.key, caller_register_definition, false});
    EXPECT_FALSE(slice.incomplete) << slice.incomplete_reason;
    EXPECT_TRUE(std::ranges::any_of(slice.nodes, [&](const GlobalDfgNodeRef& node) {
        return node.function == consumer_input.function.key && node.is_operation;
    })) << "The caller's register definition should still reach the target's local input consumer.";
    const auto function_identity = [](const FunctionKey& key) {
        return key.entity.value() + "@" + key.entry.space.name() + ":" + std::to_string(key.entry.offset);
    };
    const auto read_identities = counting_store->read_function_identities();
    EXPECT_GT(read_identities.size(), 0U)
        << "The zero-cache slice should reconstruct at least its root or selected callee graph.";
    EXPECT_EQ(read_identities.size(), counting_store->read_attempt_count())
        << "The test store must resolve every observed opaque locator to its owning function.";
    EXPECT_FALSE(std::ranges::contains(read_identities, function_identity(unrelated_caller_input.function.key)))
        << "Reverse-summary cache seeding must use body-free identity and revision facts for the unrelated caller.";
    EXPECT_TRUE(std::ranges::all_of(read_identities, [&](const std::string& identity) {
        return identity == function_identity(queried_caller_input.function.key) ||
               identity == function_identity(consumer_input.function.key);
    })) << "A zero-cache slice may reload its root and selected callee, but no caller discovered only by reverse "
           "catalog reachability.";

    const auto captured_spans = spans.spans();
    EXPECT_TRUE(std::ranges::any_of(captured_spans, [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "global_dfg.service.graph_body_reload";
    })) << "The cold slice should expose its graph-body reload spans.";
    EXPECT_TRUE(std::ranges::all_of(captured_spans, [](const telemetry::CapturedSpanRecord& span) {
        if (span.name != "global_dfg.service.graph_body_reload")
            return true;
        return std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
            const auto* released = std::get_if<bool>(&field.value);
            return field.key == "recode.global_dfg.graph_body.service_lock_released" && released && *released;
        });
    })) << "The two selected slice bodies must reload outside the service snapshot lock.";

    std::error_code cleanup_error;
    std::filesystem::remove_all(root, cleanup_error);
    ASSERT_FALSE(cleanup_error) << cleanup_error.message();
}

/// Verifies contextual-access search reloads both its root and cold reverse-indexed callers outside service state.
/// Each blocked read must permit unrelated publication to finish; after publication, the query rejects its old epoch
/// instead of returning contexts assembled from mixed call-site and graph revisions.
TEST(GlobalDfgServiceBodyResidency, ContextualAccessRootAndCallerReloadOutsideServiceLock) {
    constexpr std::uint64_t target_entry = 0x82300U;
    constexpr std::uint64_t caller_entry = 0x82310U;
    constexpr std::uint64_t root_publication_entry = 0x82320U;
    constexpr std::uint64_t caller_publication_entry = 0x82330U;
    const auto rcx = storage("register", 0x08U, 8U);
    const auto address = storage("unique", 0x20U, 8U);
    const auto loaded = storage("unique", 0x28U, 4U);
    const FlowInfo call_flow{FlowKind::call, Address{AddressSpaceId{"ram"}, target_entry},
                             std::nullopt, true, false};

    const auto store_root = std::filesystem::temp_directory_path() /
        ("recode-gdf-context-lock-" + std::to_string(
            std::chrono::steady_clock::now().time_since_epoch().count()));
    auto backing_store = std::make_shared<FileGlobalDfgFunctionBodyStore>(store_root);
    auto blocking_store = std::make_shared<BlockingGlobalDfgFunctionBodyStore>(backing_store);
    GlobalDfgServiceOptions options;
    options.function_body_store = blocking_store;
    options.maximum_resident_graph_body_bytes = 0U;
    GlobalDataFlowService service{options};

    const auto target_input = function_input(
        "context_lock_target", "ram", target_entry,
        {one_operation_instruction("context_lock_target", "ram", target_entry,
                                   operation(PcodeOpcode::int_add, address, {rcx, storage("const", 0x10U)})),
         one_operation_instruction("context_lock_target", "ram", target_entry + 1U,
                                   operation(PcodeOpcode::load, loaded,
                                             {storage("const", 1U), address}, memory_space("ram"))),
         one_operation_instruction("context_lock_target", "ram", target_entry + 2U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}), return_flow())});
    GlobalDfgId target_access{};
    std::uint64_t target_revision{};
    {
        const auto built = service.build_function(target_input);
        ASSERT_TRUE(built) << (built ? std::string{} : built.error().message);
        target_revision = (*built)->graph_version;
        const auto access = std::ranges::find_if((*built)->memory_accesses, [](const auto& candidate) {
            return !candidate.is_write;
        });
        ASSERT_NE(access, (*built)->memory_accesses.end());
        target_access = access->id;
    }

    const auto caller_input = function_input(
        "context_lock_caller", "ram", caller_entry,
        {one_operation_instruction("context_lock_caller", "ram", caller_entry,
                                   operation(PcodeOpcode::call, std::nullopt,
                                             {storage("const", target_entry, 8U)}), call_flow),
         one_operation_instruction("context_lock_caller", "ram", caller_entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}), return_flow())});
    GlobalDfgCallSiteId caller_site;
    {
        const auto built = service.build_function(caller_input);
        ASSERT_TRUE(built) << (built ? std::string{} : built.error().message);
        const auto call = std::ranges::find((*built)->call_boundaries, target_entry,
                                            &GlobalDfgCallBoundary::direct_target);
        ASSERT_NE(call, (*built)->call_boundaries.end());
        caller_site = call->id;
    }
    ASSERT_EQ(blocking_store->read_attempt_count(), 0U);

    const auto root_publication = function_input(
        "context_lock_root_publication", "ram", root_publication_entry,
        {one_operation_instruction("context_lock_root_publication", "ram", root_publication_entry,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}), return_flow())});
    const auto caller_publication = function_input(
        "context_lock_caller_publication", "ram", caller_publication_entry,
        {one_operation_instruction("context_lock_caller_publication", "ram", caller_publication_entry,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}), return_flow())});

    // The first query must load its root body without owning the service snapshot lock.
    {
        telemetry::SpanCaptureScope spans;
        blocking_store->block_next_read();
        const auto query_context = telemetry::capture_context();
        auto query = std::async(std::launch::async, [&, query_context] {
            telemetry::ContextScope context_scope{query_context};
            return service.find_contexts_of_access(target_input.function.key, target_access);
        });
        const bool root_read_blocked = blocking_store->wait_until_read_blocked(std::chrono::seconds{2});
        auto publication = std::async(std::launch::async, [&] {
            return service.build_function(root_publication);
        });
        const bool root_publication_completed =
            publication.wait_for(std::chrono::seconds{2}) == std::future_status::ready;
        blocking_store->release_blocked_read();
        const auto query_result = query.get();
        const auto publication_result = publication.get();
        EXPECT_TRUE(root_read_blocked);
        EXPECT_TRUE(root_publication_completed)
            << "A cold contextual-access root must not hold the service lock while reading its body record.";
        ASSERT_TRUE(publication_result) << (publication_result ? std::string{} : publication_result.error().message);
        ASSERT_FALSE(query_result);
        EXPECT_EQ(query_result.error().code, DiagnosticCode::conflict);
        const auto captured_spans = spans.spans();
        EXPECT_TRUE(std::ranges::any_of(captured_spans, [](const telemetry::CapturedSpanRecord& span) {
            return span.name == "global_dfg.service.graph_body_reload";
        }));
        EXPECT_TRUE(std::ranges::all_of(captured_spans, [](const telemetry::CapturedSpanRecord& span) {
            if (span.name != "global_dfg.service.graph_body_reload")
                return true;
            return std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
                const auto* released = std::get_if<bool>(&field.value);
                return field.key == "recode.global_dfg.graph_body.service_lock_released" && released && *released;
            });
        }));
    }

    // Pin only the root so the next cold store read is the reverse-indexed caller selected by the context walk.
    const auto pinned_target = service.get_local_graph(target_input.function.key, target_revision);
    ASSERT_TRUE(pinned_target) << pinned_target.error().message;
    {
        telemetry::SpanCaptureScope spans;
        blocking_store->block_next_read();
        const auto query_context = telemetry::capture_context();
        auto query = std::async(std::launch::async, [&, query_context] {
            telemetry::ContextScope context_scope{query_context};
            return service.find_contexts_of_access(target_input.function.key, target_access);
        });
        const bool caller_read_blocked = blocking_store->wait_until_read_blocked(std::chrono::seconds{2});
        auto publication = std::async(std::launch::async, [&] {
            return service.build_function(caller_publication);
        });
        const bool caller_publication_completed =
            publication.wait_for(std::chrono::seconds{2}) == std::future_status::ready;
        blocking_store->release_blocked_read();
        const auto query_result = query.get();
        const auto publication_result = publication.get();
        EXPECT_TRUE(caller_read_blocked)
            << "The pinned root should keep the barrier on the cold reverse-indexed caller body.";
        EXPECT_TRUE(caller_publication_completed)
            << "Context caller reload must release the service lock while reading its body record.";
        ASSERT_TRUE(publication_result) << (publication_result ? std::string{} : publication_result.error().message);
        ASSERT_FALSE(query_result);
        EXPECT_EQ(query_result.error().code, DiagnosticCode::conflict);
        const auto captured_spans = spans.spans();
        EXPECT_TRUE(std::ranges::any_of(captured_spans, [](const telemetry::CapturedSpanRecord& span) {
            return span.name == "global_dfg.service.graph_body_reload";
        }));
        EXPECT_TRUE(std::ranges::all_of(captured_spans, [](const telemetry::CapturedSpanRecord& span) {
            if (span.name != "global_dfg.service.graph_body_reload")
                return true;
            return std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
                const auto* released = std::get_if<bool>(&field.value);
                return field.key == "recode.global_dfg.graph_body.service_lock_released" && released && *released;
            });
        }));
    }

    const auto read_identities = blocking_store->read_function_identities();
    EXPECT_TRUE(std::ranges::contains(read_identities,
                                     target_input.function.key.entity.value() + "@ram:" +
                                         std::to_string(target_entry)));
    EXPECT_TRUE(std::ranges::contains(read_identities,
                                     caller_input.function.key.entity.value() + "@ram:" +
                                         std::to_string(caller_entry)));
    const auto complete_contexts = service.find_contexts_of_access(target_input.function.key, target_access);
    ASSERT_TRUE(complete_contexts) << complete_contexts.error().message;
    ASSERT_EQ(complete_contexts->contexts.size(), 1U);
    EXPECT_EQ(complete_contexts->contexts.front().call_chain.front(), caller_site);

    std::error_code cleanup_error;
    std::filesystem::remove_all(store_root, cleanup_error);
    ASSERT_FALSE(cleanup_error) << cleanup_error.message();
}

/// Verifies discriminator analysis reloads cold contextual callers without holding the global query snapshot lock.
/// The selected caller supplies a guarded tag check for the target's unconditional field access; publication during
/// the blocked caller load must complete, reject the old evidence snapshot, and allow a fresh analysis afterward.
TEST(GlobalDfgServiceBodyResidency, DiscriminatorCallerReloadRunsOutsideServiceLock) {
    constexpr std::uint64_t target_entry = 0x82400U;
    constexpr std::uint64_t caller_entry = 0x82410U;
    constexpr std::uint64_t publication_entry = 0x82420U;
    const auto object = storage("register", 0x08U, 8U);
    const auto target_address = storage("unique", 0x20U, 8U);
    const auto field_value = storage("unique", 0x28U, 4U);
    const auto call_flow = FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, target_entry},
                                    std::nullopt, true, false};
    auto target = function_input(
        "discriminator_lock_target", "ram", target_entry,
        {one_operation_instruction("discriminator_lock_target", "ram", target_entry,
                                   operation(PcodeOpcode::int_add, target_address,
                                             {object, storage("const", 0x30U)})),
         one_operation_instruction("discriminator_lock_target", "ram", target_entry + 1U,
                                   operation(PcodeOpcode::load, field_value,
                                             {storage("const", 1U), target_address}, memory_space("ram"))),
         one_operation_instruction("discriminator_lock_target", "ram", target_entry + 2U,
                                   operation(PcodeOpcode::copy, storage("register", 0U, 4U), {field_value})),
         one_operation_instruction("discriminator_lock_target", "ram", target_entry + 3U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}), return_flow())});

    /// Builds the caller whose object discriminator controls whether the field-reading target is invoked.
    /// @param name Stable function name embedded in instruction identities.
    /// @param entry Caller entry address used by its call boundary and fixture instructions.
    /// @param tag Discriminator constant checked before the target call.
    /// @return Caller input with one exact tag LOAD, comparison, guarded call, and return.
    const auto make_caller = [&](std::string name, std::uint64_t entry, std::uint64_t tag) {
        const auto tag_address = storage("unique", 0x40U, 8U);
        const auto tag_value = storage("unique", 0x48U, 4U);
        const auto condition = storage("unique", 0x50U, 1U);
        return function_input(
            name, "ram", entry,
            {one_operation_instruction(name, "ram", entry,
                                       operation(PcodeOpcode::int_add, tag_address,
                                                 {object, storage("const", 4U)})),
             one_operation_instruction(name, "ram", entry + 1U,
                                       operation(PcodeOpcode::load, tag_value,
                                                 {storage("const", 1U), tag_address}, memory_space("ram"))),
             one_operation_instruction(name, "ram", entry + 2U,
                                       operation(PcodeOpcode::int_equal, condition,
                                                 {tag_value, storage("const", tag, 4U)})),
             one_operation_instruction(name, "ram", entry + 3U,
                                       operation(PcodeOpcode::cbranch, std::nullopt,
                                                 {storage("const", entry + 5U), condition}),
                                       conditional_flow("ram", entry + 5U)),
             one_operation_instruction(name, "ram", entry + 4U,
                                       operation(PcodeOpcode::return_op, std::nullopt,
                                                 {storage("const", 0U)}), return_flow()),
             one_operation_instruction(name, "ram", entry + 5U,
                                       operation(PcodeOpcode::call, std::nullopt,
                                                 {storage("const", target_entry, 8U)}), call_flow),
             one_operation_instruction(name, "ram", entry + 6U,
                                       operation(PcodeOpcode::return_op, std::nullopt,
                                                 {storage("const", 0U)}), return_flow())});
    };
    auto caller = make_caller("discriminator_lock_caller", caller_entry, 1U);
    auto publication = function_input(
        "discriminator_lock_publication", "ram", publication_entry,
        {one_operation_instruction("discriminator_lock_publication", "ram", publication_entry,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}), return_flow())});

    const auto store_root = std::filesystem::temp_directory_path() /
        ("recode-gdf-discriminator-lock-" + std::to_string(
            std::chrono::steady_clock::now().time_since_epoch().count()));
    auto backing_store = std::make_shared<FileGlobalDfgFunctionBodyStore>(store_root);
    auto blocking_store = std::make_shared<BlockingGlobalDfgFunctionBodyStore>(backing_store);
    GlobalDfgServiceOptions options;
    options.function_body_store = blocking_store;
    options.maximum_resident_graph_body_bytes = 0U;
    GlobalDataFlowService service{options};
    std::uint64_t target_revision{};
    GlobalDfgId field_access{};
    {
        const auto built = service.build_function(target);
        ASSERT_TRUE(built) << (built ? std::string{} : built.error().message);
        target_revision = (*built)->graph_version;
        const auto access = std::ranges::find_if((*built)->memory_accesses, [](const auto& candidate) {
            return !candidate.is_write && candidate.normalized_offset == 0x30;
        });
        ASSERT_NE(access, (*built)->memory_accesses.end());
        field_access = access->id;
    }
    ASSERT_TRUE(service.build_function(caller));
    ASSERT_EQ(blocking_store->read_attempt_count(), 0U);
    const auto pinned_target = service.get_local_graph(target.function.key, target_revision);
    ASSERT_TRUE(pinned_target) << pinned_target.error().message;

    telemetry::SpanCaptureScope spans;
    blocking_store->block_next_read();
    const auto query_context = telemetry::capture_context();
    auto analysis = std::async(std::launch::async, [&, query_context] {
        telemetry::ContextScope context_scope{query_context};
        return service.analyze_discriminator(
            GlobalDfgObjectFamilyCandidate{target.function.key, object, 0x30, 0x34});
    });
    const bool caller_read_blocked = blocking_store->wait_until_read_blocked(std::chrono::seconds{2});
    auto publication_result = std::async(std::launch::async, [&] {
        return service.build_function(publication);
    });
    const bool publication_completed =
        publication_result.wait_for(std::chrono::seconds{2}) == std::future_status::ready;
    blocking_store->release_blocked_read();
    const auto stale_analysis = analysis.get();
    const auto published = publication_result.get();
    EXPECT_TRUE(caller_read_blocked)
        << "The target body is pinned, so discriminator analysis should block on its cold caller body.";
    EXPECT_TRUE(publication_completed)
        << "A cold contextual caller must not hold the service lock during discriminator analysis.";
    ASSERT_TRUE(published) << (published ? std::string{} : published.error().message);
    EXPECT_TRUE(stale_analysis.incomplete);
    EXPECT_EQ(stale_analysis.incomplete_reason, "target_snapshot_changed_during_body_reload");
    const auto captured_spans = spans.spans();
    EXPECT_TRUE(std::ranges::any_of(captured_spans, [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "global_dfg.service.graph_body_reload";
    }));
    EXPECT_TRUE(std::ranges::all_of(captured_spans, [](const telemetry::CapturedSpanRecord& span) {
        if (span.name != "global_dfg.service.graph_body_reload")
            return true;
        return std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
            const auto* released = std::get_if<bool>(&field.value);
            return field.key == "recode.global_dfg.graph_body.service_lock_released" && released && *released;
        });
    }));
    const auto read_identities = blocking_store->read_function_identities();
    EXPECT_TRUE(std::ranges::contains(read_identities,
                                     caller.function.key.entity.value() + "@ram:" +
                                         std::to_string(caller_entry)));

    const auto fresh_analysis = service.analyze_discriminator(
        GlobalDfgObjectFamilyCandidate{target.function.key, object, 0x30, 0x34});
    EXPECT_FALSE(fresh_analysis.incomplete) << fresh_analysis.incomplete_reason;
    ASSERT_EQ(fresh_analysis.evidence.size(), 1U);
    EXPECT_TRUE(fresh_analysis.evidence.front().contextual);
    EXPECT_TRUE(fresh_analysis.evidence.front().same_object_proven);
    EXPECT_EQ(fresh_analysis.evidence.front().discriminator_value, 1U);

    std::error_code cleanup_error;
    std::filesystem::remove_all(store_root, cleanup_error);
    ASSERT_FALSE(cleanup_error) << cleanup_error.message();
}

/// Verifies the compatibility inventory snapshot reloads outside the service lock and accounts every exported pin.
/// Concurrent publication must force one bounded retry, while the final snapshot contains one coherent epoch and its
/// telemetry reports deduplicated external body bytes that fall after the snapshot handles are released.
TEST(GlobalDfgServiceBodyResidency, InventorySnapshotReloadIsUnlockedAndExternalPinsAreAccounted) {
    constexpr std::uint64_t source_entry = 0x82500U;
    constexpr std::uint64_t publication_entry = 0x82510U;
    auto source = function_input(
        "inventory_pin_source", "ram", source_entry,
        {one_operation_instruction("inventory_pin_source", "ram", source_entry,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}), return_flow())});
    auto publication = function_input(
        "inventory_pin_publication", "ram", publication_entry,
        {one_operation_instruction("inventory_pin_publication", "ram", publication_entry,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}), return_flow())});
    const auto store_root = std::filesystem::temp_directory_path() /
        ("recode-gdf-inventory-pins-" + std::to_string(
            std::chrono::steady_clock::now().time_since_epoch().count()));
    auto backing_store = std::make_shared<FileGlobalDfgFunctionBodyStore>(store_root);
    auto blocking_store = std::make_shared<BlockingGlobalDfgFunctionBodyStore>(backing_store);
    GlobalDfgServiceOptions options;
    options.function_body_store = blocking_store;
    options.maximum_resident_graph_body_bytes = 0U;
    GlobalDataFlowService service{options};
    {
        const auto built = service.build_function(source);
        ASSERT_TRUE(built) << (built ? std::string{} : built.error().message);
    }
    ASSERT_EQ(blocking_store->read_attempt_count(), 0U);

    telemetry::SpanCaptureScope spans;
    blocking_store->block_next_read();
    const auto query_context = telemetry::capture_context();
    auto inventory = std::async(std::launch::async, [&, query_context] {
        telemetry::ContextScope context_scope{query_context};
        return service.get_function_inventory_snapshot();
    });
    const bool body_read_blocked = blocking_store->wait_until_read_blocked(std::chrono::seconds{2});
    auto concurrent_publication = std::async(std::launch::async, [&] {
        const auto result = service.build_function(publication);
        return static_cast<bool>(result);
    });
    const bool publication_completed =
        concurrent_publication.wait_for(std::chrono::seconds{2}) == std::future_status::ready;
    blocking_store->release_blocked_read();
    auto snapshot = inventory.get();
    const bool publication_succeeded = concurrent_publication.get();

    EXPECT_TRUE(body_read_blocked)
        << "The source graph is cold, so the compatibility snapshot should enter the body-store barrier.";
    EXPECT_TRUE(publication_completed)
        << "A compatibility inventory snapshot must not retain the service lock during its body reload.";
    ASSERT_TRUE(publication_succeeded);
    ASSERT_TRUE(snapshot.complete) << snapshot.incomplete_reason;
    ASSERT_EQ(snapshot.functions.size(), 2U);
    EXPECT_TRUE(std::ranges::any_of(snapshot.functions, [&](const auto& graph) {
        return graph->function == source.function.key;
    }));
    EXPECT_TRUE(std::ranges::any_of(snapshot.functions, [&](const auto& graph) {
        return graph->function == publication.function.key;
    }));

    /// Reads a numeric span attribute without depending on the order of unrelated service spans captured by the test.
    /// @param span Captured operation span containing the requested field.
    /// @param key Exact bounded OpenTelemetry attribute key.
    /// @return Signed numeric value, or no value when the span omitted or mistyped the attribute.
    const auto integer_attribute = [](const telemetry::CapturedSpanRecord& span,
                                      std::string_view key) -> std::optional<std::int64_t> {
        const auto field = std::ranges::find(span.attributes, key, &telemetry::Field::key);
        if (field == span.attributes.end())
            return std::nullopt;
        const auto* value = std::get_if<std::int64_t>(&field->value);
        return value ? std::optional<std::int64_t>{*value} : std::nullopt;
    };
    auto captured_spans = spans.spans();
    const auto inventory_span = std::ranges::find(
        captured_spans, "global_dfg.service.function_inventory_snapshot", &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(inventory_span, captured_spans.end());
    ASSERT_EQ(integer_attribute(*inventory_span, "recode.global_dfg.inventory_snapshot.attempt_count"), 2);
    ASSERT_EQ(integer_attribute(*inventory_span, "recode.global_dfg.graph_body.external_pin_handle_count"), 2);
    ASSERT_EQ(integer_attribute(*inventory_span, "recode.global_dfg.graph_body.external_pinned_graph_count"), 2);
    const auto pinned_bytes = integer_attribute(
        *inventory_span, "recode.global_dfg.graph_body.external_pinned_bytes");
    ASSERT_TRUE(pinned_bytes);
    EXPECT_GT(*pinned_bytes, 0);

    // Releasing the snapshot removes its two owner blocks; the next returned handle reports only its own pin.
    snapshot.functions.clear();
    const auto remaining_handle = service.get_local_graph(source.function.key);
    ASSERT_TRUE(remaining_handle) << remaining_handle.error().message;
    captured_spans = spans.spans();
    const auto local_graph_span = std::ranges::find(
        captured_spans, "global_dfg.service.get_local_graph", &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(local_graph_span, captured_spans.end());
    EXPECT_EQ(integer_attribute(*local_graph_span, "recode.global_dfg.graph_body.external_pin_handle_count"), 1);
    EXPECT_EQ(integer_attribute(*local_graph_span, "recode.global_dfg.graph_body.external_pinned_graph_count"), 1);

    std::error_code cleanup_error;
    std::filesystem::remove_all(store_root, cleanup_error);
    ASSERT_FALSE(cleanup_error) << cleanup_error.message();
}

/// Verifies compatibility handles and snapshots stop pinning bodies at the shared owner-count budget.
/// A rejected graph lookup must not increment accounting, and the first handle's release must immediately make one
/// owner slot available again without changing the installed function catalog.
TEST(GlobalDfgServiceBodyResidency, ExternalGraphHandleBudgetRejectsUntilRelease) {
    telemetry::SpanCaptureScope spans;
    GlobalDfgServiceOptions options;
    options.maximum_external_graph_pin_handles = 1U;
    GlobalDataFlowService service{options};
    constexpr std::uint64_t entry = 0x82480U;
    const auto input = function_input(
        "external_pin_budget_function", "ram", entry,
        {one_operation_instruction("external_pin_budget_function", "ram", entry,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}), return_flow())});
    {
        const auto built = service.build_function(input);
        ASSERT_TRUE(built) << (built ? std::string{} : built.error().message);
    }

    auto first_handle = service.get_local_graph(input.function.key);
    ASSERT_TRUE(first_handle) << first_handle.error().message;
    const auto rejected_handle = service.get_local_graph(input.function.key);
    ASSERT_FALSE(rejected_handle);
    EXPECT_EQ(rejected_handle.error().code, DiagnosticCode::resource_unavailable);

    const auto rejected_snapshot = service.get_function_inventory_snapshot();
    EXPECT_FALSE(rejected_snapshot.complete);
    EXPECT_EQ(rejected_snapshot.incomplete_reason, "inventory_snapshot_external_pin_limit");
    EXPECT_TRUE(rejected_snapshot.functions.empty())
        << "A compatibility inventory must not return a partial prefix when its shared pin budget is full.";

    first_handle->reset();
    const auto released_slot_handle = service.get_local_graph(input.function.key);
    ASSERT_TRUE(released_slot_handle) << released_slot_handle.error().message;
    const auto current_spans = spans.spans();
    EXPECT_TRUE(std::ranges::any_of(current_spans, [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "global_dfg.service.get_local_graph" && span.outcome == "error" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
                   const auto* count = std::get_if<std::int64_t>(&field.value);
                   return field.key == "recode.global_dfg.graph_body.maximum_external_pin_handle_count" && count &&
                          *count == 1;
               });
    })) << "The rejected lookup span must expose the configured service-wide owner cap.";
}

/// Verifies an output graph exceeding the global pin-byte limit is rejected before it becomes publicly installed.
/// This keeps the build contract atomic: callers never receive an error after the service has already published the
/// body whose returned owner could not be accounted.
TEST(GlobalDfgServiceBodyResidency, ExternalGraphByteBudgetRejectsBuildBeforePublication) {
    telemetry::SpanCaptureScope spans;
    GlobalDfgServiceOptions options;
    options.maximum_external_graph_pin_bytes = 1U;
    GlobalDataFlowService service{options};
    constexpr std::uint64_t entry = 0x824a0U;
    const auto input = function_input(
        "external_pin_byte_budget_function", "ram", entry,
        {one_operation_instruction("external_pin_byte_budget_function", "ram", entry,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}), return_flow())});

    const auto build = service.build_function(input);
    ASSERT_FALSE(build);
    EXPECT_EQ(build.error().code, DiagnosticCode::resource_unavailable);
    const auto lookup = service.get_local_graph(input.function.key);
    EXPECT_FALSE(lookup);
    EXPECT_EQ(lookup.error().code, DiagnosticCode::resource_unavailable);
    EXPECT_NE(lookup.error().message, build.error().message)
        << "The failed body build must leave no installed graph for a later lookup.";

    const auto current_spans = spans.spans();
    EXPECT_TRUE(std::ranges::any_of(current_spans, [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "global_dfg.service.build_function" && span.outcome == "error" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
                   return field.key == "recode.error.stage" &&
                          std::get_if<std::string>(&field.value) &&
                          *std::get_if<std::string>(&field.value) == "external_graph_pin_budget";
               });
    })) << "The build span must identify external-pin admission as the rejection stage.";
}

/// Verifies a batch that cannot reserve all returned graph pins publishes neither graph and leaks no partial pins.
/// The first staged result fits the one-owner budget, but admission of the second must fail before atomic publication;
/// releasing the reservation prefix must leave both keys absent and allow later graph requests to reach that absence.
TEST(GlobalDfgServiceBodyResidency, ExternalGraphHandleBudgetRejectsBatchBeforePublication) {
    GlobalDfgServiceOptions options;
    options.maximum_external_graph_pin_handles = 1U;
    GlobalDataFlowService service{options};
    constexpr std::uint64_t first_entry = 0x824c0U;
    constexpr std::uint64_t second_entry = 0x824d0U;
    const auto first_input = function_input(
        "external_pin_batch_first", "ram", first_entry,
        {one_operation_instruction("external_pin_batch_first", "ram", first_entry,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}), return_flow())});
    const auto second_input = function_input(
        "external_pin_batch_second", "ram", second_entry,
        {one_operation_instruction("external_pin_batch_second", "ram", second_entry,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}), return_flow())});
    const std::array inputs{first_input, second_input};

    const auto publication = service.build_functions(inputs);
    ASSERT_FALSE(publication);
    EXPECT_EQ(publication.error().code, DiagnosticCode::resource_unavailable);
    const auto first_lookup = service.get_local_graph(first_input.function.key);
    const auto second_lookup = service.get_local_graph(second_input.function.key);
    ASSERT_FALSE(first_lookup);
    ASSERT_FALSE(second_lookup);
    EXPECT_NE(first_lookup.error().message, publication.error().message)
        << "The failed reservation prefix must be released instead of consuming the sole external owner slot.";
    EXPECT_NE(second_lookup.error().message, publication.error().message)
        << "The later graph in the rejected batch must remain absent from the function catalog.";
}

/// Verifies ABI argument filtering reads a cold target's copied catalog facts instead of reloading its graph body.
/// A pinned caller and zero-byte cache isolate the target lookup; a register excluded by the target profile must
/// remain explicitly unresolved while the body store receives no read request.
TEST(GlobalDfgServiceBodyResidency, CallInputConventionFilterUsesBodyFreeTargetMetadata) {
    telemetry::SpanCaptureScope spans;
    const auto sequence = std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    const auto root = std::filesystem::temp_directory_path() / ("recode-gdf-body-free-abi-input-" + sequence);
    auto backing_store = std::make_shared<FileGlobalDfgFunctionBodyStore>(root);
    auto counting_store = std::make_shared<BlockingGlobalDfgFunctionBodyStore>(backing_store);
    GlobalDfgServiceOptions options;
    options.function_body_store = counting_store;
    options.maximum_resident_graph_body_bytes = 0U;
    GlobalDataFlowService service{options};

    constexpr std::uint64_t caller_entry = 0x81f80U;
    constexpr std::uint64_t callee_entry = 0x81f90U;
    const auto allowed_register = storage("register", 0x08U, 8U);
    const auto excluded_register = storage("register", 0x40U, 8U);
    recode::core::AbiCallingConventionProfile profile;
    profile.id = "global-dfg-test.integer-argument-only";
    profile.compiler_spec_id = "global-dfg-test";
    profile.argument_register_slots.push_back(recode::core::AbiRegisterSlot{
        0U, recode::core::AbiValueClass::integer_or_pointer, allowed_register});
    profile.stack_argument_alignment = 1U;

    const std::string callee_name{"cold_abi_input_target"};
    auto callee_input = function_input(
        callee_name, "ram", callee_entry,
        {one_operation_instruction(callee_name, "ram", callee_entry,
                                   operation(PcodeOpcode::copy, storage("unique", 0x20U, 8U),
                                             {allowed_register})),
         one_operation_instruction(callee_name, "ram", callee_entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    callee_input.calling_convention_profile = profile;
    {
        const auto built = service.build_function(callee_input);
        ASSERT_TRUE(built) << (built ? std::string{} : built.error().message);
    }

    const std::string caller_name{"cold_abi_input_caller"};
    const FlowInfo call_flow{FlowKind::call, Address{AddressSpaceId{"ram"}, callee_entry},
                             std::nullopt, true, false};
    const auto caller_input = function_input(
        caller_name, "ram", caller_entry,
        {one_operation_instruction(caller_name, "ram", caller_entry,
                                   operation(PcodeOpcode::call, std::nullopt,
                                             {storage("const", callee_entry, 8U)}), call_flow),
         one_operation_instruction(caller_name, "ram", caller_entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    const auto caller_graph = service.build_function(caller_input);
    ASSERT_TRUE(caller_graph) << (caller_graph ? std::string{} : caller_graph.error().message);
    const auto call = std::ranges::find_if((*caller_graph)->call_boundaries, [](const auto& boundary) {
        return boundary.kind == GlobalDfgCallKind::direct;
    });
    ASSERT_NE(call, (*caller_graph)->call_boundaries.end());
    ASSERT_EQ(counting_store->read_attempt_count(), 0U);

    const auto resolved = service.resolve_call_input(
        call->id, GlobalDfgLocation{excluded_register, false, {}});
    ASSERT_TRUE(resolved) << (resolved ? std::string{} : resolved.error().message);
    EXPECT_TRUE(resolved->has_unresolved_remainder);
    EXPECT_EQ(resolved->incomplete_reason, "storage_not_an_argument_for_calling_convention");
    EXPECT_FALSE(resolved->alternatives.empty());
    EXPECT_EQ(counting_store->read_attempt_count(), 0U)
        << "A cold direct target's ABI filter must not load its graph while the caller is already pinned.";

    const auto captured_spans = spans.spans();
    EXPECT_TRUE(std::ranges::any_of(captured_spans, [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "global_dfg.query.resolve_call_input" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
                   const auto* value = std::get_if<bool>(&field.value);
                   return field.key == "recode.global_dfg.calling_convention.filter_applied" && value && *value;
               });
    })) << "The compact body-free ABI facts should retain the same observable filter result.";

    std::error_code cleanup_error;
    std::filesystem::remove_all(root, cleanup_error);
    ASSERT_FALSE(cleanup_error) << cleanup_error.message();
}

/// Verifies forward value-flow preserves nonvolatile register semantics and reloads cold bodies outside service lock.
/// The first traversal must connect the caller's pre-call value to its call effect; a blocked second reload must not
/// prevent unrelated publication, and the mixed epoch must be reported as stale rather than combined.
TEST(GlobalDfgServiceBodyResidency, PreservedValueFlowReloadsColdBodiesOutsideServiceLock) {
    telemetry::SpanCaptureScope spans;
    const auto sequence = std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    const auto root = std::filesystem::temp_directory_path() / ("recode-gdf-body-free-abi-flow-" + sequence);
    auto backing_store = std::make_shared<FileGlobalDfgFunctionBodyStore>(root);
    auto counting_store = std::make_shared<BlockingGlobalDfgFunctionBodyStore>(backing_store);
    GlobalDfgServiceOptions options;
    options.function_body_store = counting_store;
    options.maximum_resident_graph_body_bytes = 0U;
    GlobalDataFlowService service{options};

    constexpr std::uint64_t caller_entry = 0x81fa0U;
    constexpr std::uint64_t callee_entry = 0x81fb0U;
    const auto rax = storage("register", 0x00U, 8U);
    const auto rbx = storage("register", 0x30U, 8U);
    recode::core::AbiCallingConventionProfile profile;
    profile.id = "global-dfg-test.preserved-register-flow";
    profile.compiler_spec_id = "global-dfg-test";
    profile.return_register_slots.push_back(recode::core::AbiRegisterSlot{
        0U, recode::core::AbiValueClass::integer_or_pointer, rax});
    profile.callee_preserved_registers.push_back(rbx);
    profile.stack_argument_alignment = 1U;

    const std::string callee_name{"cold_preservation_target"};
    auto callee_input = function_input(
        callee_name, "ram", callee_entry,
        {one_operation_instruction(callee_name, "ram", callee_entry,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    callee_input.calling_convention_profile = profile;
    {
        const auto built = service.build_function(callee_input);
        ASSERT_TRUE(built) << (built ? std::string{} : built.error().message);
    }

    const std::string caller_name{"cold_preservation_caller"};
    const FlowInfo call_flow{FlowKind::call, Address{AddressSpaceId{"ram"}, callee_entry},
                             std::nullopt, true, false};
    const auto caller_input = function_input(
        caller_name, "ram", caller_entry,
        {one_operation_instruction(caller_name, "ram", caller_entry,
                                   operation(PcodeOpcode::copy, rbx, {storage("const", 0x7755U, 8U)})),
         one_operation_instruction(caller_name, "ram", caller_entry + 1U,
                                   operation(PcodeOpcode::call, std::nullopt,
                                             {storage("const", callee_entry, 8U)}), call_flow),
         one_operation_instruction(caller_name, "ram", caller_entry + 2U,
                                   operation(PcodeOpcode::copy, storage("unique", 0x40U, 8U), {rbx})),
         one_operation_instruction(caller_name, "ram", caller_entry + 3U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    const auto caller_graph = service.build_function(caller_input);
    ASSERT_TRUE(caller_graph) << (caller_graph ? std::string{} : caller_graph.error().message);
    const auto initial_definition = std::ranges::find_if((*caller_graph)->operations, [&](const auto& candidate) {
        return candidate.low_pcode.opcode == PcodeOpcode::copy && candidate.low_pcode.output == rbx;
    });
    ASSERT_NE(initial_definition, (*caller_graph)->operations.end());
    ASSERT_TRUE(initial_definition->output);
    const auto call_effect = std::ranges::find_if((*caller_graph)->values, [&](const auto& candidate) {
        return candidate.kind == GlobalDfgValueKind::call_effect && candidate.storage == rbx;
    });
    ASSERT_NE(call_effect, (*caller_graph)->values.end());
    ASSERT_EQ(counting_store->read_attempt_count(), 0U);

    const GlobalDfgValueFlowOrigin origin{
        caller_input.function.key, *initial_definition->output, (*caller_graph)->graph_version, {{0U, 64U}}};
    const auto forward = service.forward_value_flow(origin);
    EXPECT_FALSE(forward.incomplete) << forward.incomplete_reason;
    EXPECT_TRUE(std::ranges::any_of(forward.transitions, [&](const GlobalDfgValueFlowTransition& transition) {
        return transition.source == std::optional<GlobalDfgNodeRef>{GlobalDfgNodeRef{
                   caller_input.function.key, (*caller_graph)->graph_version, *initial_definition->output, false}} &&
               transition.destination == GlobalDfgNodeRef{
                   caller_input.function.key, (*caller_graph)->graph_version, call_effect->id, false} &&
               transition.operation == PcodeOpcode::call &&
               transition.semantics == GlobalDfgValueFlowSemantics::exact_identity &&
               transition.precision == GlobalDfgValueFlowPrecision::exact_mapping;
    })) << "The registered preserved range must connect the actual pre-call SSA definition to its call-effect value.";
    EXPECT_GT(counting_store->read_attempt_count(), 0U)
        << "The interprocedural slice may need callee bodies, but those reloads must happen outside the state lock.";
    const auto reload_spans = spans.spans();
    const auto body_reload_span_count = std::ranges::count_if(reload_spans, [](const auto& span) {
        return span.name == "global_dfg.service.graph_body_reload";
    });
    EXPECT_GT(body_reload_span_count, 0U);
    std::string reload_lock_states;
    for (const auto& span : reload_spans) {
        if (span.name != "global_dfg.service.graph_body_reload")
            continue;
        bool lock_released{};
        bool lock_state_recorded{};
        for (const auto& field : span.attributes) {
            if (field.key != "recode.global_dfg.graph_body.service_lock_released")
                continue;
            if (const auto* released = std::get_if<bool>(&field.value)) {
                lock_released = *released;
                lock_state_recorded = true;
            }
        }
        reload_lock_states += lock_state_recorded && lock_released ? "released;" : "held-or-missing;";
    }
    EXPECT_TRUE(std::ranges::all_of(reload_spans, [](const telemetry::CapturedSpanRecord& span) {
        if (span.name != "global_dfg.service.graph_body_reload")
            return true;
        return std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
            const auto* released = std::get_if<bool>(&field.value);
            return field.key == "recode.global_dfg.graph_body.service_lock_released" && released && *released;
        });
    })) << "Every cold body needed by transparent value-flow must use the lock-releasing acquisition path. states="
         << reload_lock_states;

    const auto publication_input = function_input(
        "cold_preservation_unrelated_publication", "ram", 0x81fc0U,
        {one_operation_instruction("cold_preservation_unrelated_publication", "ram", 0x81fc0U,
                                   operation(PcodeOpcode::copy, storage("unique", 0x48U, 8U),
                                             {storage("register", 0x08U, 8U)}))});
    counting_store->block_next_read();
    const auto propagated_context = telemetry::capture_context();
    auto blocked_query = std::async(std::launch::async, [&, propagated_context] {
        telemetry::ContextScope context_scope{propagated_context};
        return service.forward_value_flow(origin);
    });
    const bool read_reached_barrier = counting_store->wait_until_read_blocked(std::chrono::seconds{5});
    if (!read_reached_barrier) {
        counting_store->release_blocked_read();
        static_cast<void>(blocked_query.get());
        FAIL() << "A cold target body needed by the second value-flow traversal did not reach the storage barrier.";
        return;
    }
    std::promise<void> publication_started;
    auto publisher = std::async(std::launch::async, [&, propagated_context] {
        telemetry::ContextScope context_scope{propagated_context};
        publication_started.set_value();
        return service.build_function(publication_input);
    });
    publication_started.get_future().wait();
    const bool publication_finished_before_reload_release =
        publisher.wait_for(std::chrono::seconds{2}) == std::future_status::ready;
    counting_store->release_blocked_read();
    const auto stale_flow = blocked_query.get();
    const auto published = publisher.get();
    ASSERT_TRUE(published) << (published ? std::string{} : published.error().message);
    EXPECT_TRUE(publication_finished_before_reload_release)
        << "A blocked cold body reload must not retain the graph-state lock needed by publication.";
    EXPECT_TRUE(stale_flow.incomplete);
    EXPECT_EQ(stale_flow.incomplete_reason, "stale_target_snapshot")
        << "Value-flow must discard partial transitions after publication changes its target epoch.";

    std::error_code cleanup_error;
    std::filesystem::remove_all(root, cleanup_error);
    ASSERT_FALSE(cleanup_error) << cleanup_error.message();
}

/// Verifies reverse memory-consumer discovery forwards the active value-flow lock into recursive memory resolution.
/// The caller LOAD observes a nested writer below the queried function; a blocked writer reload must not prevent
/// unrelated publication, and the traversal must discard its partial graph when that publication changes the epoch.
TEST(GlobalDfgServiceBodyResidency, ValueFlowMemoryConsumersReloadNestedWritersOutsideServiceLock) {
    telemetry::SpanCaptureScope spans;
    const auto sequence = std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    const auto root = std::filesystem::temp_directory_path() / ("recode-gdf-value-flow-memory-reload-" + sequence);
    auto backing_store = std::make_shared<FileGlobalDfgFunctionBodyStore>(root);
    auto blocking_store = std::make_shared<BlockingGlobalDfgFunctionBodyStore>(backing_store);
    GlobalDfgServiceOptions options;
    options.function_body_store = blocking_store;
    options.maximum_resident_graph_body_bytes = 0U;
    GlobalDataFlowService service{options};

    constexpr std::uint64_t writer_entry = 0x82140U;
    constexpr std::uint64_t queried_entry = 0x82150U;
    constexpr std::uint64_t caller_entry = 0x82160U;
    constexpr std::uint64_t unrelated_entry = 0x82170U;
    constexpr std::uint64_t memory_address = 0x6400U;
    const auto rax = storage("register", 0x00U, 8U);
    const auto memory_output = storage("unique", 0x40U, 4U);
    const auto writer_name = std::string{"value_flow_nested_memory_writer"};
    const auto queried_name = std::string{"value_flow_memory_query_target"};
    const auto caller_name = std::string{"value_flow_memory_consumer"};
    const auto writer_call = FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, writer_entry},
                                      std::nullopt, true, false};
    const auto queried_call = FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, queried_entry},
                                       std::nullopt, true, false};

    // The nested target owns the only concrete write; it is deliberately left cold after publication.
    auto writer_input = function_input(
        writer_name, "ram", writer_entry,
        {one_operation_instruction(writer_name, "ram", writer_entry,
                                   operation(PcodeOpcode::store, std::nullopt,
                                             {storage("const", 1U), storage("const", memory_address, 8U),
                                              storage("const", 0x9234U, 4U)}, memory_space("ram"))),
         one_operation_instruction(writer_name, "ram", writer_entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    {
        const auto built = service.build_function(writer_input);
        ASSERT_TRUE(built) << (built ? std::string{} : built.error().message);
    }

    // The queried function calls the writer but returns an independent value, so forward value flow does not
    // need to resolve this memory effect before reverse caller-load discovery reaches the nested call chain.
    const auto queried_input = function_input(
        queried_name, "ram", queried_entry,
        {one_operation_instruction(queried_name, "ram", queried_entry,
                                   operation(PcodeOpcode::call, std::nullopt,
                                             {storage("const", writer_entry, 8U)}), writer_call),
         one_operation_instruction(queried_name, "ram", queried_entry + 1U,
                                   operation(PcodeOpcode::copy, rax, {storage("const", 0x55U, 8U)})),
         one_operation_instruction(queried_name, "ram", queried_entry + 2U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {rax}), return_flow())});
    const auto queried_graph = service.build_function(queried_input);
    ASSERT_TRUE(queried_graph) << (queried_graph ? std::string{} : queried_graph.error().message);
    const auto independent_value = std::ranges::find_if((*queried_graph)->operations, [](const auto& candidate) {
        return candidate.low_pcode.opcode == PcodeOpcode::copy && candidate.low_pcode.output.has_value();
    });
    ASSERT_NE(independent_value, (*queried_graph)->operations.end());
    ASSERT_TRUE(independent_value->output);

    // This caller reaches the queried function and then reads the global range whose writer is nested beneath it.
    const auto caller_input = function_input(
        caller_name, "ram", caller_entry,
        {one_operation_instruction(caller_name, "ram", caller_entry,
                                   operation(PcodeOpcode::call, std::nullopt,
                                             {storage("const", queried_entry, 8U)}), queried_call),
         one_operation_instruction(caller_name, "ram", caller_entry + 1U,
                                   operation(PcodeOpcode::load, memory_output,
                                             {storage("const", 1U, 8U),
                                              storage("const", memory_address, 8U)}, memory_space("ram"))),
         one_operation_instruction(caller_name, "ram", caller_entry + 2U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {memory_output}), return_flow())});
    const auto caller_graph = service.build_function(caller_input);
    ASSERT_TRUE(caller_graph) << (caller_graph ? std::string{} : caller_graph.error().message);
    ASSERT_EQ(blocking_store->read_attempt_count(), 0U);

    const GlobalDfgValueFlowOrigin origin{queried_input.function.key, *independent_value->output,
                                          (*queried_graph)->graph_version, {{0U, 64U}}};
    const auto publication_input = function_input(
        "value_flow_memory_unrelated_publication", "ram", unrelated_entry,
        {one_operation_instruction("value_flow_memory_unrelated_publication", "ram", unrelated_entry,
                                   operation(PcodeOpcode::copy, storage("unique", 0x48U, 8U),
                                             {storage("register", 0x08U, 8U)}))});
    blocking_store->block_next_read();
    const auto propagated_context = telemetry::capture_context();
    auto blocked_query = std::async(std::launch::async, [&, propagated_context] {
        telemetry::ContextScope context_scope{propagated_context};
        return service.forward_value_flow(origin);
    });
    const bool read_reached_barrier = blocking_store->wait_until_read_blocked(std::chrono::seconds{5});
    if (!read_reached_barrier) {
        blocking_store->release_blocked_read();
        static_cast<void>(blocked_query.get());
        FAIL() << "Reverse value-flow memory discovery did not reload the nested writer body.";
        return;
    }

    std::promise<void> publication_started;
    auto publisher = std::async(std::launch::async, [&, propagated_context] {
        telemetry::ContextScope context_scope{propagated_context};
        publication_started.set_value();
        return service.build_function(publication_input);
    });
    publication_started.get_future().wait();
    const bool publication_finished_before_release =
        publisher.wait_for(std::chrono::seconds{2}) == std::future_status::ready;
    blocking_store->release_blocked_read();
    const auto stale_flow = blocked_query.get();
    const auto published = publisher.get();
    ASSERT_TRUE(published) << (published ? std::string{} : published.error().message);
    EXPECT_TRUE(publication_finished_before_release)
        << "A nested memory writer reload must not retain the service lock needed by graph publication.";
    EXPECT_TRUE(stale_flow.incomplete);
    EXPECT_EQ(stale_flow.incomplete_reason, "stale_target_snapshot")
        << "Transparent value flow must discard partial memory routes after an epoch change.";

    const auto reload_spans = spans.spans();
    std::string reload_lock_states;
    for (const auto& span : reload_spans) {
        if (span.name != "global_dfg.service.graph_body_reload")
            continue;
        const auto released = std::ranges::find_if(span.attributes, [](const telemetry::Field& field) {
            return field.key == "recode.global_dfg.graph_body.service_lock_released";
        });
        reload_lock_states += "revision=";
        const auto version = std::ranges::find_if(span.attributes, [](const telemetry::Field& field) {
            return field.key == "recode.global_dfg.graph_version";
        });
        if (version != span.attributes.end()) {
            if (const auto* value = std::get_if<std::int64_t>(&version->value))
                reload_lock_states += std::to_string(*value);
        }
        reload_lock_states += released == span.attributes.end() ? ":missing;" : ":";
        if (released != span.attributes.end()) {
            if (const auto* value = std::get_if<bool>(&released->value))
                reload_lock_states += *value ? "released;" : "held;";
        }
    }
    EXPECT_TRUE(std::ranges::any_of(reload_spans, [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "global_dfg.service.graph_body_reload";
    }));
    EXPECT_TRUE(std::ranges::all_of(reload_spans, [](const telemetry::CapturedSpanRecord& span) {
        if (span.name != "global_dfg.service.graph_body_reload")
            return true;
        return std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
            const auto* released = std::get_if<bool>(&field.value);
            return field.key == "recode.global_dfg.graph_body.service_lock_released" && released && *released;
        });
    })) << "Every body acquired during nested transparent memory resolution must report an unlocked service snapshot. "
         << "Reload states: " << reload_lock_states;

    std::error_code cleanup_error;
    std::filesystem::remove_all(root, cleanup_error);
    ASSERT_FALSE(cleanup_error) << cleanup_error.message();
}

/// Verifies memory resolution can reload a cold callee through a CALL without holding the service snapshot lock.
/// The exact STORE must remain visible on a stable query, while concurrent publication during a cold reload must
/// complete and cause the in-flight query to reject the mixed target snapshot.
TEST(GlobalDfgServiceBodyResidency, MemoryEffectCalleeReloadRunsOutsideServiceLock) {
    telemetry::SpanCaptureScope spans;
    const auto sequence = std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    const auto root = std::filesystem::temp_directory_path() / ("recode-gdf-memory-effect-reload-" + sequence);
    auto backing_store = std::make_shared<FileGlobalDfgFunctionBodyStore>(root);
    auto blocking_store = std::make_shared<BlockingGlobalDfgFunctionBodyStore>(backing_store);
    GlobalDfgServiceOptions options;
    options.function_body_store = blocking_store;
    options.maximum_resident_graph_body_bytes = 0U;
    GlobalDataFlowService service{options};

    constexpr std::uint64_t caller_entry = 0x82010U;
    constexpr std::uint64_t callee_entry = 0x82020U;
    constexpr std::uint64_t unrelated_entry = 0x82030U;
    constexpr std::uint64_t memory_address = 0x6300U;
    constexpr std::uint32_t stored_value = 0x7a31U;
    const auto call_flow = FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, callee_entry},
                                    std::nullopt, true, false};
    const auto callee_name = std::string{"cold_memory_effect_callee"};
    auto callee_input = function_input(
        callee_name, "ram", callee_entry,
        {one_operation_instruction(callee_name, "ram", callee_entry,
                                   operation(PcodeOpcode::store, std::nullopt,
                                             {storage("const", 1U), storage("const", memory_address, 8U),
                                              storage("const", stored_value, 4U)},
                                             memory_space("ram"))),
         one_operation_instruction(callee_name, "ram", callee_entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    const auto caller_name = std::string{"memory_effect_query_caller"};
    const auto load_output = storage("unique", 0x40U, 4U);
    auto caller_input = function_input(
        caller_name, "ram", caller_entry,
        {one_operation_instruction(caller_name, "ram", caller_entry,
                                   operation(PcodeOpcode::call, std::nullopt,
                                             {storage("const", callee_entry, 8U)}), call_flow),
         one_operation_instruction(caller_name, "ram", caller_entry + 1U,
                                   operation(PcodeOpcode::load, load_output,
                                             {storage("const", 1U, 8U),
                                              storage("const", memory_address, 8U)}, memory_space("ram"))),
         one_operation_instruction(caller_name, "ram", caller_entry + 2U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});

    // Releasing the callee builder handle leaves its exact body represented only by the durable repository.
    {
        const auto built_callee = service.build_function(callee_input);
        ASSERT_TRUE(built_callee) << (built_callee ? std::string{} : built_callee.error().message);
    }
    const auto caller_graph = service.build_function(caller_input);
    ASSERT_TRUE(caller_graph) << (caller_graph ? std::string{} : caller_graph.error().message);
    const auto load = std::ranges::find_if((*caller_graph)->operations, [&](const auto& candidate) {
        return candidate.low_pcode.opcode == PcodeOpcode::load &&
               candidate.low_pcode.output == std::optional<StorageLocation>{load_output};
    });
    ASSERT_NE(load, (*caller_graph)->operations.end());
    ASSERT_EQ(blocking_store->read_attempt_count(), 0U)
        << "The caller remains pinned while its callee body is cold and must not need a store read during setup.";

    /// Repeats the same exact pre-LOAD query so the stable and concurrently invalidated results are comparable.
    /// @return Caller-memory alternatives or a conflict when the published target snapshot changes mid-query.
    const auto query = [&] {
        return service.resolve_value_at(
            caller_input.function.key,
            GlobalDfgProgramPoint{load->id, GlobalDfgPointPosition::before, (*caller_graph)->graph_version},
            GlobalDfgLocation{storage("const", memory_address, 4U), true, memory_space("ram")});
    };
    const auto publication_input = function_input(
        "memory_effect_unrelated_publication", "ram", unrelated_entry,
        {one_operation_instruction("memory_effect_unrelated_publication", "ram", unrelated_entry,
                                   operation(PcodeOpcode::copy, storage("unique", 0x48U, 8U),
                                             {storage("register", 0x08U, 8U)}))});
    blocking_store->block_next_read();
    const auto propagated_context = telemetry::capture_context();
    auto blocked_query = std::async(std::launch::async, [&, propagated_context] {
        telemetry::ContextScope context_scope{propagated_context};
        return query();
    });
    const bool read_reached_barrier = blocking_store->wait_until_read_blocked(std::chrono::seconds{5});
    if (!read_reached_barrier) {
        blocking_store->release_blocked_read();
        static_cast<void>(blocked_query.get());
        FAIL() << "The cold memory-effect callee did not reach the controlled body-store read barrier.";
        return;
    }

    std::promise<void> publication_started;
    auto publisher = std::async(std::launch::async, [&, propagated_context] {
        telemetry::ContextScope context_scope{propagated_context};
        publication_started.set_value();
        return service.build_function(publication_input);
    });
    publication_started.get_future().wait();
    const bool publication_finished_before_release =
        publisher.wait_for(std::chrono::seconds{2}) == std::future_status::ready;
    blocking_store->release_blocked_read();
    const auto stale_result = blocked_query.get();
    const auto published = publisher.get();
    ASSERT_TRUE(published) << (published ? std::string{} : published.error().message);
    EXPECT_TRUE(publication_finished_before_release)
        << "A blocked callee memory-body read must not retain the service lock needed for graph publication.";
    ASSERT_FALSE(stale_result);
    EXPECT_EQ(stale_result.error().code, DiagnosticCode::conflict)
        << "The resolver must discard a result whose target snapshot changed during the cold body reload.";
    const auto stable_result = query();
    ASSERT_TRUE(stable_result) << (stable_result ? std::string{} : stable_result.error().message);
    ASSERT_FALSE(stable_result->has_unresolved_remainder) << stable_result->incomplete_reason;
    EXPECT_TRUE(std::ranges::any_of(stable_result->alternatives, [&](const auto& alternative) {
        return alternative.value.kind != GlobalDfgValueKind::unknown &&
               std::ranges::any_of(alternative.provenance, [&](const GlobalDfgNodeRef& node) {
                   return node.function == callee_input.function.key;
               });
    })) << "The call's memory effect must retain the callee STORE as provenance for the following LOAD.";
    const auto reload_span_count = std::ranges::count_if(
        spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
            return span.name == "global_dfg.service.graph_body_reload";
        });
    EXPECT_GT(reload_span_count, 0U);
    EXPECT_TRUE(std::ranges::all_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        if (span.name != "global_dfg.service.graph_body_reload")
            return true;
        return std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
            const auto* released = std::get_if<bool>(&field.value);
            return field.key == "recode.global_dfg.graph_body.service_lock_released" && released && *released;
        });
    })) << "Every cold graph-body reload in this test must explicitly report that the service lock was released.";

    std::error_code cleanup_error;
    std::filesystem::remove_all(root, cleanup_error);
    ASSERT_FALSE(cleanup_error) << cleanup_error.message();
}

/// Verifies multi-target memory and return queries release the service lock for each cold candidate body.
/// Separate barriers on each resolver path ensure publication can proceed during the second target reload and that
/// mixed target epochs are rejected without losing either candidate's exact effects on a fresh query.
TEST(GlobalDfgServiceBodyResidency, MultiTargetMemoryAndReturnEffectsReloadOutsideServiceLock) {
    telemetry::SpanCaptureScope spans;
    const auto sequence = std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    const auto root = std::filesystem::temp_directory_path() / ("recode-gdf-multi-memory-effect-reload-" + sequence);
    auto backing_store = std::make_shared<FileGlobalDfgFunctionBodyStore>(root);
    auto blocking_store = std::make_shared<BlockingGlobalDfgFunctionBodyStore>(backing_store);
    GlobalDfgServiceOptions options;
    options.function_body_store = blocking_store;
    options.maximum_resident_graph_body_bytes = 0U;
    GlobalDataFlowService service{options};

    constexpr std::uint64_t caller_entry = 0x82040U;
    constexpr std::uint64_t first_target_entry = 0x82050U;
    constexpr std::uint64_t second_target_entry = 0x82060U;
    constexpr std::uint64_t unrelated_entry = 0x82070U;
    constexpr std::uint64_t memory_address = 0x6340U;
    const auto call_flow = FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, first_target_entry},
                                    std::nullopt, true, false};
    /// Builds one candidate body that writes a distinct memory value and returns a distinct RAX constant.
    /// @param name Stable function name used for the candidate identity and instruction ownership.
    /// @param entry Entry address that anchors the candidate function graph.
    /// @param value Constant written to the shared memory location and returned in RAX.
    /// @return Candidate function input whose memory and return effects can be attributed independently.
    const auto make_writer = [&](std::string name, std::uint64_t entry, std::uint32_t value) {
        const auto return_register = storage("register", 0U, 8U);
        return function_input(
            name, "ram", entry,
            {one_operation_instruction(name, "ram", entry,
                                       operation(PcodeOpcode::store, std::nullopt,
                                                 {storage("const", 1U), storage("const", memory_address, 8U),
                                                  storage("const", value, 4U)}, memory_space("ram"))),
             one_operation_instruction(name, "ram", entry + 1U,
                                       operation(PcodeOpcode::copy, return_register, {storage("const", value, 8U)})),
             one_operation_instruction(name, "ram", entry + 2U,
                                       operation(PcodeOpcode::return_op, std::nullopt, {return_register}),
                                       return_flow())});
    };
    const auto first_target = make_writer("multi_memory_effect_alpha", first_target_entry, 0x1234U);
    const auto second_target = make_writer("multi_memory_effect_beta", second_target_entry, 0x5678U);
    const auto caller_name = std::string{"multi_memory_effect_caller"};
    const auto load_output = storage("unique", 0x60U, 4U);
    const auto caller = function_input(
        caller_name, "ram", caller_entry,
        {one_operation_instruction(caller_name, "ram", caller_entry,
                                   operation(PcodeOpcode::call, std::nullopt,
                                             {storage("const", first_target_entry, 8U)}), call_flow),
         one_operation_instruction(caller_name, "ram", caller_entry + 1U,
                                   operation(PcodeOpcode::load, load_output,
                                             {storage("const", 1U, 8U),
                                              storage("const", memory_address, 8U)}, memory_space("ram"))),
         one_operation_instruction(caller_name, "ram", caller_entry + 2U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});

    // Drop both builder handles so target bodies can only be read back from the durable body repository.
    {
        const auto built_first = service.build_function(first_target);
        ASSERT_TRUE(built_first) << (built_first ? std::string{} : built_first.error().message);
    }
    {
        const auto built_second = service.build_function(second_target);
        ASSERT_TRUE(built_second) << (built_second ? std::string{} : built_second.error().message);
    }
    const auto caller_graph = service.build_function(caller);
    ASSERT_TRUE(caller_graph) << (caller_graph ? std::string{} : caller_graph.error().message);
    const auto load = std::ranges::find_if((*caller_graph)->operations, [&](const auto& candidate) {
        return candidate.low_pcode.opcode == PcodeOpcode::load &&
               candidate.low_pcode.output == std::optional<StorageLocation>{load_output};
    });
    ASSERT_NE(load, (*caller_graph)->operations.end());
    const auto call = std::ranges::find_if((*caller_graph)->call_boundaries, [](const auto& boundary) {
        return boundary.kind == GlobalDfgCallKind::direct;
    });
    ASSERT_NE(call, (*caller_graph)->call_boundaries.end());
    const auto call_site = call->id;
    ASSERT_TRUE(service.update_call_targets(call_site,
                                            {first_target.function.key, second_target.function.key}, false));
    ASSERT_EQ(blocking_store->read_attempt_count(), 0U)
        << "The setup must not pre-load either candidate through a query or target update.";

    const auto publication_input = function_input(
        "multi_memory_effect_unrelated_publication", "ram", unrelated_entry,
        {one_operation_instruction("multi_memory_effect_unrelated_publication", "ram", unrelated_entry,
                                   operation(PcodeOpcode::copy, storage("unique", 0x68U, 8U),
                                             {storage("register", 0x08U, 8U)}))});
    blocking_store->block_read_after(1U);
    const auto propagated_context = telemetry::capture_context();
    auto blocked_query = std::async(std::launch::async, [&, propagated_context] {
        telemetry::ContextScope context_scope{propagated_context};
        return service.resolve_value_at(
            caller.function.key,
            GlobalDfgProgramPoint{load->id, GlobalDfgPointPosition::before, (*caller_graph)->graph_version},
            GlobalDfgLocation{storage("const", memory_address, 4U), true, memory_space("ram")});
    });
    const bool second_candidate_read_reached_barrier =
        blocking_store->wait_until_read_blocked(std::chrono::seconds{5});
    if (!second_candidate_read_reached_barrier) {
        blocking_store->release_blocked_read();
        static_cast<void>(blocked_query.get());
        FAIL() << "The second cold candidate body did not reach the controlled storage barrier.";
        return;
    }

    const auto read_identities_at_barrier = blocking_store->read_function_identities();
    const bool first_candidate_loaded_first = read_identities_at_barrier.size() >= 2U &&
        read_identities_at_barrier[0U].find("multi_memory_effect_alpha") != std::string::npos;
    const bool barrier_covers_second_candidate = read_identities_at_barrier.size() >= 2U &&
        read_identities_at_barrier[1U].find("multi_memory_effect_beta") != std::string::npos;

    std::promise<void> publication_started;
    auto publisher = std::async(std::launch::async, [&, propagated_context] {
        telemetry::ContextScope context_scope{propagated_context};
        publication_started.set_value();
        return service.build_function(publication_input);
    });
    publication_started.get_future().wait();
    const bool publication_finished_before_release =
        publisher.wait_for(std::chrono::seconds{2}) == std::future_status::ready;
    blocking_store->release_blocked_read();
    const auto stale_result = blocked_query.get();
    const auto published = publisher.get();
    ASSERT_TRUE(published) << (published ? std::string{} : published.error().message);
    EXPECT_GE(read_identities_at_barrier.size(), 2U);
    EXPECT_TRUE(first_candidate_loaded_first)
        << "The first candidate body must complete its reload before the second candidate reaches the barrier.";
    EXPECT_TRUE(barrier_covers_second_candidate)
        << "The test barrier must cover the later target after the first candidate completed its reload.";
    EXPECT_TRUE(publication_finished_before_release)
        << "A later candidate's cold memory-effect body read must not retain the service publication lock.";
    ASSERT_FALSE(stale_result);
    EXPECT_EQ(stale_result.error().code, DiagnosticCode::conflict)
        << "The service must reject candidate effects gathered across different target snapshots.";

    const auto stable_result = service.resolve_value_at(
        caller.function.key,
        GlobalDfgProgramPoint{load->id, GlobalDfgPointPosition::before, (*caller_graph)->graph_version},
        GlobalDfgLocation{storage("const", memory_address, 4U), true, memory_space("ram")});
    ASSERT_TRUE(stable_result) << (stable_result ? std::string{} : stable_result.error().message);
    ASSERT_FALSE(stable_result->has_unresolved_remainder) << stable_result->incomplete_reason;
    for (const auto& target : {first_target, second_target}) {
        EXPECT_TRUE(std::ranges::any_of(stable_result->alternatives, [&](const auto& alternative) {
            return alternative.value.kind != GlobalDfgValueKind::unknown &&
                   std::ranges::any_of(alternative.provenance, [&](const GlobalDfgNodeRef& node) {
                       return node.function == target.function.key;
                   });
        })) << "Each exhaustive candidate must retain its own STORE provenance.";
    }
    EXPECT_TRUE(std::ranges::any_of(stable_result->alternatives, [](const auto& alternative) {
        return alternative.guard.find("multi_memory_effect_alpha") != std::string::npos;
    }));
    EXPECT_TRUE(std::ranges::any_of(stable_result->alternatives, [](const auto& alternative) {
        return alternative.guard.find("multi_memory_effect_beta") != std::string::npos;
    }));

    // A second unrelated publication isolates the return-effects query's own target-epoch revalidation.
    const auto return_publication_input = function_input(
        "multi_return_effect_unrelated_publication", "ram", 0x82080U,
        {one_operation_instruction("multi_return_effect_unrelated_publication", "ram", 0x82080U,
                                   operation(PcodeOpcode::copy, storage("unique", 0x70U, 8U),
                                             {storage("register", 0x08U, 8U)}))});
    const auto return_read_begin = blocking_store->read_function_identities().size();
    blocking_store->block_read_after(1U);
    auto blocked_return_query = std::async(std::launch::async, [&, propagated_context] {
        telemetry::ContextScope context_scope{propagated_context};
        return service.resolve_call_output(
            call_site, GlobalDfgLocation{storage("register", 0U, 8U), false, {}});
    });
    const bool second_return_target_reached_barrier =
        blocking_store->wait_until_read_blocked(std::chrono::seconds{5});
    if (!second_return_target_reached_barrier) {
        blocking_store->release_blocked_read();
        static_cast<void>(blocked_return_query.get());
        FAIL() << "The second cold return-target body did not reach the controlled storage barrier.";
        return;
    }
    const auto return_read_identities = blocking_store->read_function_identities();
    const bool first_return_target_loaded_first = return_read_identities.size() >= return_read_begin + 2U &&
        return_read_identities[return_read_begin].find("multi_memory_effect_alpha") != std::string::npos;
    const bool barrier_covers_second_return_target = return_read_identities.size() >= return_read_begin + 2U &&
        return_read_identities[return_read_begin + 1U].find("multi_memory_effect_beta") != std::string::npos;

    std::promise<void> return_publication_started;
    auto return_publisher = std::async(std::launch::async, [&, propagated_context] {
        telemetry::ContextScope context_scope{propagated_context};
        return_publication_started.set_value();
        return service.build_function(return_publication_input);
    });
    return_publication_started.get_future().wait();
    const bool return_publication_finished_before_release =
        return_publisher.wait_for(std::chrono::seconds{2}) == std::future_status::ready;
    blocking_store->release_blocked_read();
    const auto stale_return_result = blocked_return_query.get();
    const auto return_published = return_publisher.get();
    ASSERT_TRUE(return_published) << (return_published ? std::string{} : return_published.error().message);
    EXPECT_TRUE(first_return_target_loaded_first)
        << "The first return target must finish reloading before the second target is blocked.";
    EXPECT_TRUE(barrier_covers_second_return_target)
        << "The return-effects barrier must cover the later target after the first target completed.";
    EXPECT_TRUE(return_publication_finished_before_release)
        << "A cold multi-target return-body read must not retain the service lock needed by publication.";
    ASSERT_FALSE(stale_return_result);
    EXPECT_EQ(stale_return_result.error().code, DiagnosticCode::conflict)
        << "Return effects gathered across distinct target epochs must be rejected.";

    // A fresh call-output query must recover both candidate-specific return routes after the stale attempt is rejected.
    const auto return_result = service.resolve_call_output(
        call_site, GlobalDfgLocation{storage("register", 0U, 8U), false, {}});
    ASSERT_TRUE(return_result) << (return_result ? std::string{} : return_result.error().message);
    ASSERT_FALSE(return_result->has_unresolved_remainder) << return_result->incomplete_reason;
    for (const auto& target : {first_target, second_target}) {
        EXPECT_TRUE(std::ranges::any_of(return_result->alternatives, [&](const auto& alternative) {
            return alternative.value.kind == GlobalDfgValueKind::operation_output &&
                   alternative.value.function == target.function.key &&
                   alternative.guard.find(target.function.key.entity.value()) != std::string::npos;
        })) << "Each call-output alternative must retain the exact candidate return value and target guard.";
    }
    EXPECT_TRUE(std::ranges::all_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        if (span.name != "global_dfg.service.graph_body_reload")
            return true;
        return std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
            const auto* released = std::get_if<bool>(&field.value);
            return field.key == "recode.global_dfg.graph_body.service_lock_released" && released && *released;
        });
    })) << "Every candidate body acquired by this test must report a released service query lock.";

    std::error_code cleanup_error;
    std::filesystem::remove_all(root, cleanup_error);
    ASSERT_FALSE(cleanup_error) << cleanup_error.message();
}

/// Verifies a tail-call input can expand through a cold incoming caller without holding the service snapshot lock.
/// A blocked caller-body reload must allow unrelated publication to finish, then reject the stale query epoch.
TEST(GlobalDfgServiceBodyResidency, TailInputCallerReloadRunsOutsideServiceLock) {
    telemetry::SpanCaptureScope spans;
    const auto sequence = std::to_string(
        std::chrono::steady_clock::now().time_since_epoch().count());
    const auto root = std::filesystem::temp_directory_path() / ("recode-gdf-tail-input-reload-" + sequence);
    auto backing_store = std::make_shared<FileGlobalDfgFunctionBodyStore>(root);
    auto blocking_store = std::make_shared<BlockingGlobalDfgFunctionBodyStore>(backing_store);
    GlobalDfgServiceOptions options;
    options.function_body_store = blocking_store;
    options.maximum_resident_graph_body_bytes = 0U;
    GlobalDataFlowService service{options};

    constexpr std::uint64_t transit_entry = 0x81fd0U;
    constexpr std::uint64_t caller_entry = 0x81fe0U;
    constexpr std::uint64_t external_tail_target = 0x81ff0U;
    /// Builds the established frame contract needed to map an entry stack slot through a normal or tail transfer.
    /// @param profile_id Stable fixture label that distinguishes the two independent function frame profiles.
    /// @return Established RSP-based profile with an eight-byte normal-call return-address width.
    const auto make_stack_profile = [](std::string profile_id) {
        GlobalDfgMachineEffectProfile profile;
        profile.id = std::move(profile_id);
        profile.return_address_size = 8U;
        profile.stack_pointer = storage("register", 0x20U, 8U);
        profile.convention_is_established = true;
        return profile;
    };

    const std::string transit_name{"tail_input_transit"};
    const auto tail_flow = branch_flow("ram", external_tail_target);
    auto transit_input = function_input(
        transit_name, "ram", transit_entry,
        {one_operation_instruction(transit_name, "ram", transit_entry,
                                   operation(PcodeOpcode::branch, std::nullopt,
                                             {storage("const", external_tail_target)}),
                                   tail_flow)},
        make_stack_profile("tail-input-transit-frame"));
    std::shared_ptr<const GlobalDfgLocalGraph> transit_graph;
    {
        const auto built = service.build_function(transit_input);
        ASSERT_TRUE(built) << (built ? std::string{} : built.error().message);
        transit_graph = *built; // This explicit client pin keeps only the query's root frame resident.
    }
    ASSERT_EQ(transit_graph->call_boundaries.size(), 1U);
    ASSERT_EQ(transit_graph->call_boundaries.front().kind, GlobalDfgCallKind::tail);
    const auto tail_site = transit_graph->call_boundaries.front().id;

    const std::string caller_name{"tail_input_outer_caller"};
    const FlowInfo caller_to_transit{FlowKind::call, Address{AddressSpaceId{"ram"}, transit_entry},
                                     std::nullopt, true, false};
    auto caller_input = function_input(
        caller_name, "ram", caller_entry,
        {one_operation_instruction(caller_name, "ram", caller_entry,
                                   operation(PcodeOpcode::call, std::nullopt,
                                             {storage("const", transit_entry, 8U)}),
                                   caller_to_transit),
         one_operation_instruction(caller_name, "ram", caller_entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())},
        make_stack_profile("tail-input-caller-frame"));
    std::string caller_site;
    {
        const auto built = service.build_function(caller_input);
        ASSERT_TRUE(built) << (built ? std::string{} : built.error().message);
        const auto direct_call = std::ranges::find(
            (*built)->call_boundaries, transit_entry, &GlobalDfgCallBoundary::direct_target);
        ASSERT_NE(direct_call, (*built)->call_boundaries.end());
        caller_site = direct_call->id;
    }
    ASSERT_EQ(blocking_store->read_attempt_count(), 0U);

    const GlobalDfgLocation requested_stack_input{storage("stack", 0x28U), false, {}};
    const auto resolved = service.resolve_call_input(tail_site, requested_stack_input);
    ASSERT_TRUE(resolved) << (resolved ? std::string{} : resolved.error().message);
    ASSERT_FALSE(resolved->has_unresolved_remainder) << resolved->incomplete_reason;
    ASSERT_EQ(resolved->alternatives.size(), 1U);
    EXPECT_EQ(resolved->alternatives.front().value.kind, GlobalDfgValueKind::local_entry);
    ASSERT_TRUE(resolved->alternatives.front().value.function);
    EXPECT_EQ(*resolved->alternatives.front().value.function, caller_input.function.key);
    EXPECT_EQ(resolved->alternatives.front().value.storage, storage("stack", 0x20U));
    EXPECT_GT(blocking_store->read_attempt_count(), 0U)
        << "Tail-input expansion must load the caller body to resolve the transit entry value.";

    const auto unrelated_input = function_input(
        "tail_input_unrelated_publication", "ram", 0x82000U,
        {one_operation_instruction("tail_input_unrelated_publication", "ram", 0x82000U,
                                   operation(PcodeOpcode::copy, storage("unique", 0x48U, 8U),
                                             {storage("register", 0x08U, 8U)}))});
    blocking_store->block_next_read();
    const auto propagated_context = telemetry::capture_context();
    auto blocked_query = std::async(std::launch::async, [&, propagated_context] {
        telemetry::ContextScope context_scope{propagated_context};
        return service.resolve_call_input(tail_site, requested_stack_input);
    });
    const bool read_reached_barrier = blocking_store->wait_until_read_blocked(std::chrono::seconds{5});
    if (!read_reached_barrier) {
        blocking_store->release_blocked_read();
        static_cast<void>(blocked_query.get());
        FAIL() << "A cold incoming caller body did not reach the tail-input storage barrier.";
        return;
    }
    std::promise<void> publication_started;
    auto publisher = std::async(std::launch::async, [&, propagated_context] {
        telemetry::ContextScope context_scope{propagated_context};
        publication_started.set_value();
        return service.build_function(unrelated_input);
    });
    publication_started.get_future().wait();
    const bool publication_finished_before_reload_release =
        publisher.wait_for(std::chrono::seconds{2}) == std::future_status::ready;
    blocking_store->release_blocked_read();
    const auto stale_query = blocked_query.get();
    const auto published = publisher.get();
    ASSERT_TRUE(published) << (published ? std::string{} : published.error().message);
    EXPECT_TRUE(publication_finished_before_reload_release)
        << "A cold tail-input caller reload must not hold the graph-state lock needed by publication.";
    ASSERT_FALSE(stale_query);
    EXPECT_EQ(stale_query.error().code, DiagnosticCode::conflict)
        << "A query cannot combine tail-call and caller facts after publication advances its target epoch.";

    const auto captured_spans = spans.spans();
    const auto reload_spans = std::ranges::count_if(captured_spans, [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "global_dfg.service.graph_body_reload";
    });
    EXPECT_GE(reload_spans, 2U);
    EXPECT_TRUE(std::ranges::all_of(captured_spans, [](const telemetry::CapturedSpanRecord& span) {
        if (span.name != "global_dfg.service.graph_body_reload")
            return true;
        return std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
            const auto* released = std::get_if<bool>(&field.value);
            return field.key == "recode.global_dfg.graph_body.service_lock_released" && released && *released;
        });
    })) << "Every cold graph reload used by this resolver must report that the service lock was released.";
    EXPECT_NE(caller_site, tail_site);

    std::error_code cleanup_error;
    std::filesystem::remove_all(root, cleanup_error);
    ASSERT_FALSE(cleanup_error) << cleanup_error.message();
}

/// Verifies structural SCC indexing uses published metadata instead of reloading every cold graph body.
/// A local input query needs only the root body; the unrelated mutual-recursion cycle still contributes two call edges
/// to the structural index, proving that avoiding body reads does not silently omit other installed functions.
TEST(GlobalDfgServiceBodyResidency, CallComponentIndexDoesNotReloadUnrelatedBodies) {
    telemetry::SpanCaptureScope spans;
    const auto sequence = std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    const auto root = std::filesystem::temp_directory_path() / ("recode-gdf-body-free-components-" + sequence);
    auto backing_store = std::make_shared<FileGlobalDfgFunctionBodyStore>(root);
    auto counting_store = std::make_shared<BlockingGlobalDfgFunctionBodyStore>(backing_store);
    GlobalDfgServiceOptions options;
    options.function_body_store = counting_store;
    options.maximum_resident_graph_body_bytes = 0U;
    GlobalDataFlowService service{options};

    constexpr std::uint64_t root_entry = 0x82000U;
    constexpr std::uint64_t first_cycle_entry = 0x82100U;
    constexpr std::uint64_t second_cycle_entry = 0x82200U;
    const auto register_input = storage("register", 0x08U, 8U);
    const auto local_sink = storage("unique", 0x40U, 8U);
    FlowInfo first_to_second{FlowKind::call, Address{AddressSpaceId{"ram"}, second_cycle_entry},
                             std::nullopt, true, false};
    FlowInfo second_to_first{FlowKind::call, Address{AddressSpaceId{"ram"}, first_cycle_entry},
                             std::nullopt, true, false};
    const auto inputs = std::vector<GlobalDfgFunctionInput>{
        function_input("body_free_component_root", "ram", root_entry,
                       {one_operation_instruction("body_free_component_root", "ram", root_entry,
                                                  operation(PcodeOpcode::copy, local_sink, {register_input}))}),
        function_input("body_free_cycle_A", "ram", first_cycle_entry,
                       {one_operation_instruction("body_free_cycle_A", "ram", first_cycle_entry,
                                                  operation(PcodeOpcode::call, std::nullopt,
                                                            {storage("const", second_cycle_entry)}),
                                                  first_to_second),
                        one_operation_instruction("body_free_cycle_A", "ram", first_cycle_entry + 1U,
                                                  operation(PcodeOpcode::return_op, std::nullopt,
                                                            {storage("const", 0U)}),
                                                  return_flow())}),
        function_input("body_free_cycle_B", "ram", second_cycle_entry,
                       {one_operation_instruction("body_free_cycle_B", "ram", second_cycle_entry,
                                                  operation(PcodeOpcode::call, std::nullopt,
                                                            {storage("const", first_cycle_entry)}),
                                                  second_to_first),
                        one_operation_instruction("body_free_cycle_B", "ram", second_cycle_entry + 1U,
                                                  operation(PcodeOpcode::return_op, std::nullopt,
                                                            {storage("const", 0U)}),
                                                  return_flow())})};
    {
        const auto published = service.build_functions(inputs);
        ASSERT_TRUE(published) << (published ? std::string{} : published.error().message);
        ASSERT_EQ(published->size(), inputs.size());
    }

    const auto summary = service.effective_may_read_input(inputs.front().function.key, register_input);
    ASSERT_TRUE(summary);
    EXPECT_EQ(summary->state, GlobalDfgProofState::may);
    EXPECT_EQ(counting_store->read_attempt_count(), 1U)
        << "The query should load its requested root only; constructing recursive SCC labels is body-free.";

    const auto captured_spans = spans.spans();
    const auto component_span = std::ranges::find_if(captured_spans, [](const auto& span) {
        return span.name == "global_dfg.index_call_components";
    });
    ASSERT_NE(component_span, captured_spans.end());
    /// Reads one integer span statistic while distinguishing an absent or mistyped attribute from zero.
    /// @param key Stable low-cardinality attribute name emitted by the SCC index builder.
    /// @return Captured integer value, or no value when the span did not publish the requested statistic.
    const auto integer_attribute = [&](std::string_view key) -> std::optional<std::int64_t> {
        const auto field = std::ranges::find_if(component_span->attributes, [&](const telemetry::Field& candidate) {
            return candidate.key == key;
        });
        if (field == component_span->attributes.end())
            return std::nullopt;
        const auto* value = std::get_if<std::int64_t>(&field->value);
        return value == nullptr ? std::nullopt : std::optional<std::int64_t>{*value};
    };
    EXPECT_EQ(integer_attribute("recode.global_dfg.function_count"), 3);
    EXPECT_EQ(integer_attribute("recode.global_dfg.call_edge_count"), 2);
    EXPECT_EQ(integer_attribute("recode.global_dfg.call_component_count"), 2);
    EXPECT_EQ(integer_attribute("recode.global_dfg.reachable_call_site_count"), 2);
    EXPECT_TRUE(std::ranges::any_of(component_span->attributes, [](const telemetry::Field& field) {
        const auto* value = std::get_if<bool>(&field.value);
        return field.key == "recode.global_dfg.call_index.body_free" && value && *value;
    }));

    std::error_code cleanup_error;
    std::filesystem::remove_all(root, cleanup_error);
    ASSERT_FALSE(cleanup_error) << cleanup_error.message();
}

/// Verifies an effective input query loads its cold root before locking the service snapshot.
/// The concurrent publisher must complete while the root read is blocked, and the query must still summarize the exact
/// pinned root revision after it enters the later target snapshot.
TEST(GlobalDfgServiceBodyResidency, EffectiveInputRootReloadDoesNotHoldQueryLock) {
    telemetry::SpanCaptureScope spans;
    const auto sequence = std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    const auto root = std::filesystem::temp_directory_path() / ("recode-gdf-input-root-lock-" + sequence);
    auto backing_store = std::make_shared<FileGlobalDfgFunctionBodyStore>(root);
    auto blocking_store = std::make_shared<BlockingGlobalDfgFunctionBodyStore>(backing_store);
    GlobalDfgServiceOptions options;
    options.function_body_store = blocking_store;
    options.maximum_resident_graph_body_bytes = 0U;
    GlobalDataFlowService service{options};

    constexpr std::uint64_t root_entry = 0x82300U;
    const auto register_input = storage("register", 0x08U, 8U);
    const auto root_input = function_input(
        "cold_effective_input_root", "ram", root_entry,
        {one_operation_instruction("cold_effective_input_root", "ram", root_entry,
                                   operation(PcodeOpcode::copy, storage("unique", 0x40U, 8U), {register_input}))});
    {
        const auto built = service.build_function(root_input);
        ASSERT_TRUE(built) << (built ? std::string{} : built.error().message);
    }

    const auto publication_input = function_input(
        "effective_input_unrelated_publication", "ram", 0x82400U,
        {one_operation_instruction("effective_input_unrelated_publication", "ram", 0x82400U,
                                   operation(PcodeOpcode::copy, storage("unique", 0x48U, 8U),
                                             {storage("register", 0x10U, 8U)}))});
    blocking_store->block_next_read();
    const auto propagated_context = telemetry::capture_context();
    auto query = std::async(std::launch::async, [&, propagated_context] {
        telemetry::ContextScope context_scope{propagated_context};
        return service.effective_may_read_input(root_input.function.key, register_input);
    });
    const bool root_read_reached_barrier = blocking_store->wait_until_read_blocked(std::chrono::seconds{5});
    if (!root_read_reached_barrier) {
        blocking_store->release_blocked_read();
        const auto unexpected_result = query.get();
        EXPECT_TRUE(unexpected_result) << (unexpected_result ? std::string{} : unexpected_result.error().message);
        FAIL() << "The effective-input root reload did not reach the controlled storage barrier.";
        return;
    }

    std::promise<void> publication_started;
    auto publisher = std::async(std::launch::async, [&, propagated_context] {
        telemetry::ContextScope context_scope{propagated_context};
        publication_started.set_value();
        return service.build_function(publication_input);
    });
    publication_started.get_future().wait();
    const bool publication_finished_before_root_release =
        publisher.wait_for(std::chrono::seconds{2}) == std::future_status::ready;
    blocking_store->release_blocked_read();
    const auto summary = query.get();
    const auto published = publisher.get();
    ASSERT_TRUE(summary) << (summary ? std::string{} : summary.error().message);
    ASSERT_TRUE(published) << (published ? std::string{} : published.error().message);
    EXPECT_TRUE(publication_finished_before_root_release)
        << "A cold effective-input root read must not retain the service snapshot lock.";
    EXPECT_EQ(summary->state, GlobalDfgProofState::may);
    EXPECT_EQ(summary->graph_version, 1U);
    EXPECT_EQ(blocking_store->read_attempt_count(), 1U)
        << "The effective-input solver should reuse its pre-acquired root body inside the query.";

    const auto captured_spans = spans.spans();
    EXPECT_TRUE(std::ranges::any_of(captured_spans, [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "global_dfg.query.effective_input_summary" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
                   const auto* value = std::get_if<bool>(&field.value);
                   return field.key == "recode.global_dfg.query.root_body_acquired_before_service_lock" &&
                          value && *value;
               });
    }));

    std::error_code cleanup_error;
    std::filesystem::remove_all(root, cleanup_error);
    ASSERT_FALSE(cleanup_error) << cleanup_error.message();
}

/// Verifies a cold slice root reload releases the service lock and rejects a mixed graph/target snapshot.
/// The follow-up traversal must then recover the exact local entry-to-copy path and report each successful cold load.
TEST(GlobalDfgServiceBodyResidency, SliceRootReloadDoesNotHoldQueryLock) {
    telemetry::SpanCaptureScope spans;
    const auto sequence = std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    const auto root = std::filesystem::temp_directory_path() / ("recode-gdf-slice-root-lock-" + sequence);
    auto backing_store = std::make_shared<FileGlobalDfgFunctionBodyStore>(root);
    auto blocking_store = std::make_shared<BlockingGlobalDfgFunctionBodyStore>(backing_store);
    GlobalDfgServiceOptions options;
    options.function_body_store = blocking_store;
    options.maximum_resident_graph_body_bytes = 0U;
    GlobalDataFlowService service{options};

    constexpr std::uint64_t root_entry = 0x82900U;
    const auto register_input = storage("register", 0x08U, 8U);
    const auto root_input = function_input(
        "cold_slice_root", "ram", root_entry,
        {one_operation_instruction("cold_slice_root", "ram", root_entry,
                                   operation(PcodeOpcode::copy, storage("unique", 0x40U, 8U), {register_input})),
         one_operation_instruction("cold_slice_root", "ram", root_entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    GlobalDfgId entry_value_id{};
    GlobalDfgId copy_operation_id{};
    std::uint64_t graph_version{};
    {
        const auto built = service.build_function(root_input);
        ASSERT_TRUE(built) << (built ? std::string{} : built.error().message);
        graph_version = (*built)->graph_version;
        const auto entry_value = std::ranges::find_if((*built)->values, [&](const GlobalDfgValue& value) {
            return value.kind == GlobalDfgValueKind::local_entry && value.storage == register_input;
        });
        ASSERT_NE(entry_value, (*built)->values.end());
        entry_value_id = entry_value->id;
        const auto copy = std::ranges::find_if((*built)->operations, [](const GlobalDfgOperation& operation) {
            return operation.low_pcode.opcode == PcodeOpcode::copy;
        });
        ASSERT_NE(copy, (*built)->operations.end());
        copy_operation_id = copy->id;
    }
    ASSERT_EQ(blocking_store->read_attempt_count(), 0U);

    const auto unrelated_input = function_input(
        "slice_root_unrelated_publication", "ram", 0x82a00U,
        {one_operation_instruction("slice_root_unrelated_publication", "ram", 0x82a00U,
                                   operation(PcodeOpcode::copy, storage("unique", 0x48U, 8U),
                                             {storage("register", 0x10U, 8U)}))});
    blocking_store->block_next_read();
    const auto propagated_context = telemetry::capture_context();
    auto stale_query = std::async(std::launch::async, [&, propagated_context] {
        telemetry::ContextScope context_scope{propagated_context};
        return service.forward_slice(
            GlobalDfgSliceOrigin{root_input.function.key, entry_value_id, false, graph_version});
    });
    const bool root_read_reached_barrier = blocking_store->wait_until_read_blocked(std::chrono::seconds{5});
    if (!root_read_reached_barrier) {
        blocking_store->release_blocked_read();
        const auto unexpected_result = stale_query.get();
        EXPECT_TRUE(unexpected_result.incomplete);
        FAIL() << "The slice root body reload did not reach the controlled storage barrier.";
        return;
    }

    std::promise<void> publication_started;
    auto publisher = std::async(std::launch::async, [&, propagated_context] {
        telemetry::ContextScope context_scope{propagated_context};
        publication_started.set_value();
        return service.build_function(unrelated_input);
    });
    publication_started.get_future().wait();
    const bool publication_finished_before_root_release =
        publisher.wait_for(std::chrono::seconds{2}) == std::future_status::ready;
    blocking_store->release_blocked_read();
    const auto stale_slice = stale_query.get();
    const auto unrelated_graph = publisher.get();
    ASSERT_TRUE(unrelated_graph) << (unrelated_graph ? std::string{} : unrelated_graph.error().message);
    EXPECT_TRUE(publication_finished_before_root_release)
        << "A cold slice-root body read must not retain the graph-state lock needed for publication.";
    EXPECT_TRUE(stale_slice.incomplete);
    EXPECT_EQ(stale_slice.incomplete_reason, "stale_target_snapshot")
        << "The traversal must stop instead of combining its pre-publication indexes with a later graph body.";
    EXPECT_TRUE(stale_slice.edges.empty())
        << "The changed snapshot was observed before the root state could contribute any relation.";

    // A fresh query uses the new target epoch while retaining the unchanged root graph revision.
    const auto current_slice = service.forward_slice(
        GlobalDfgSliceOrigin{root_input.function.key, entry_value_id, false, graph_version});
    EXPECT_FALSE(current_slice.incomplete);
    EXPECT_TRUE(std::ranges::any_of(current_slice.nodes, [&](const GlobalDfgNodeRef& node) {
        return node.function == root_input.function.key && node.is_operation && node.id == copy_operation_id;
    })) << "The reloaded local entry must still reach the copy operation in the canonical graph.";
    EXPECT_TRUE(std::ranges::any_of(current_slice.edges, [](const GlobalDfgSliceEdge& edge) {
        return edge.kind == GlobalDfgEdgeKind::value_def_use;
    }));

    // The resumable API reacquires bodies on each bounded page; a zero-byte service cache must preserve the same
    // exact graph revision and complete the cursor without keeping a body pinned in the checkpoint.
    GlobalDfgSlicePageRequest page_request;
    page_request.origin = GlobalDfgSliceOrigin{root_input.function.key, entry_value_id, false, graph_version};
    page_request.work_items = 1U;
    auto page = service.slice_page(page_request);
    ASSERT_TRUE(page);
    ASSERT_TRUE(page->next_cursor) << page->result.incomplete_reason;
    const auto page_snapshot = page->result.target_snapshot_version;
    auto cursor = page->next_cursor;
    std::size_t page_count{1U};
    while (cursor && page_count < 16U) {
        GlobalDfgSlicePageRequest continuation;
        continuation.cursor = cursor;
        continuation.work_items = 1U;
        page = service.slice_page(continuation);
        ASSERT_TRUE(page);
        EXPECT_EQ(page->result.target_snapshot_version, page_snapshot);
        EXPECT_FALSE(page->result.incomplete) << page->result.incomplete_reason;
        cursor = page->next_cursor;
        ++page_count;
    }
    EXPECT_FALSE(cursor) << "The paged traversal should exhaust this small one-function value cone.";

    const auto captured_spans = spans.spans();

    EXPECT_TRUE(std::ranges::any_of(captured_spans, [](const telemetry::CapturedSpanRecord& span) {
        if (span.name != "global_dfg.query.forward_slice")
            return false;
        return std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
            const auto* value = std::get_if<std::int64_t>(&field.value);
            return field.key == "recode.global_dfg.slice.cold_body_acquisitions_outside_lock" &&
                   value && *value == 1;
        });
    })) << "Slice telemetry must count a successful cold body reload even when later snapshot validation rejects it.";
    EXPECT_TRUE(std::ranges::any_of(captured_spans, [](const telemetry::CapturedSpanRecord& span) {
        if (span.name != "global_dfg.query.slice_page.begin" &&
            span.name != "global_dfg.query.slice_page.continue")
            return false;
        return std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
            const auto* value = std::get_if<std::int64_t>(&field.value);
            return field.key == "recode.global_dfg.slice.cold_body_acquisitions_outside_lock" &&
                   value && *value == 1;
        });
    })) << "Each cold page expansion must expose its body acquisition through bounded span attributes.";
    std::error_code cleanup_error;
    std::filesystem::remove_all(root, cleanup_error);
    ASSERT_FALSE(cleanup_error) << cleanup_error.message();
}

/// Verifies synthetic absolute-memory origins traverse the shared memory index without loading an arbitrary graph.
/// The sole installed body has no access to the requested address, so both materialized and paged queries should
/// return only the synthetic root and leave the zero-residency body store untouched.
TEST(GlobalDfgServiceBodyResidency, GlobalMemoryOriginDoesNotLoadSyntheticHostBody) {
    telemetry::SpanCaptureScope spans;
    const auto sequence = std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    const auto root = std::filesystem::temp_directory_path() / ("recode-gdf-global-memory-origin-" + sequence);
    auto backing_store = std::make_shared<FileGlobalDfgFunctionBodyStore>(root);
    auto counting_store = std::make_shared<BlockingGlobalDfgFunctionBodyStore>(backing_store);
    GlobalDfgServiceOptions options;
    options.function_body_store = counting_store;
    options.maximum_resident_graph_body_bytes = 0U;
    GlobalDataFlowService service{options};

    constexpr std::uint64_t function_entry = 0x82b00U;
    const auto function = function_input(
        "global_memory_origin_without_access", "ram", function_entry,
        {one_operation_instruction("global_memory_origin_without_access", "ram", function_entry,
                                   operation(PcodeOpcode::copy, storage("unique", 0x40U, 8U),
                                             {storage("register", 0x08U, 8U)}))});
    {
        const auto built = service.build_function(function);
        ASSERT_TRUE(built) << (built ? std::string{} : built.error().message);
    }
    ASSERT_EQ(counting_store->read_attempt_count(), 0U);

    GlobalDfgSliceOrigin origin{};
    origin.global_memory_location = GlobalDfgGlobalMemoryLocation{"ram", 0x900000U, 8U};
    const auto forward = service.forward_slice(origin);
    const auto backward = service.backward_slice(origin);
    EXPECT_FALSE(forward.incomplete) << forward.incomplete_reason;
    EXPECT_FALSE(backward.incomplete) << backward.incomplete_reason;
    ASSERT_EQ(forward.nodes.size(), 1U);
    ASSERT_EQ(backward.nodes.size(), 1U);
    EXPECT_EQ(forward.nodes.front().global_memory_location, origin.global_memory_location);
    EXPECT_EQ(backward.nodes.front().global_memory_location, origin.global_memory_location);
    EXPECT_TRUE(forward.edges.empty());
    EXPECT_TRUE(backward.edges.empty());
    EXPECT_EQ(counting_store->read_attempt_count(), 0U)
        << "A synthetic global-memory root must not load the first catalog body as a fake host graph.";

    GlobalDfgSlicePageRequest page_request;
    page_request.origin = origin;
    page_request.work_items = 1U;
    const auto page = service.slice_page(page_request);
    ASSERT_TRUE(page);
    EXPECT_FALSE(page->next_cursor);
    EXPECT_FALSE(page->result.incomplete) << page->result.incomplete_reason;
    EXPECT_EQ(counting_store->read_attempt_count(), 0U)
        << "The paged API must use the same host-free semantics as materialized slices.";

    const auto captured_spans = spans.spans();
    /// Checks the per-query cold-body metric for each exercised public slice API.
    /// @param span_name Exact materialized or paged query span expected from the operation above.
    /// @return True only when the named span explicitly records zero cold body loads.
    const auto reports_zero_cold_body_loads = [&](std::string_view span_name) {
        return std::ranges::any_of(captured_spans, [&](const telemetry::CapturedSpanRecord& span) {
            if (span.name != span_name)
                return false;
            return std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
                const auto* value = std::get_if<std::int64_t>(&field.value);
                return field.key == "recode.global_dfg.slice.cold_body_acquisitions_outside_lock" && value &&
                       *value == 0;
            });
        });
    };
    EXPECT_TRUE(reports_zero_cold_body_loads("global_dfg.query.forward_slice"));
    EXPECT_TRUE(reports_zero_cold_body_loads("global_dfg.query.backward_slice"));
    EXPECT_TRUE(reports_zero_cold_body_loads("global_dfg.query.slice_page.begin"));

    std::error_code cleanup_error;
    std::filesystem::remove_all(root, cleanup_error);
    ASSERT_FALSE(cleanup_error) << cleanup_error.message();
}

/// Verifies the effective-input worklist releases the service lock before loading a cold transit callee.
/// A concurrent function publication changes the target epoch during the read, so the query must retry against the
/// new coherent snapshot and still find the callee's local read without retaining every traversed body.
TEST(GlobalDfgServiceBodyResidency, EffectiveInputCalleeReloadDoesNotHoldQueryLock) {
    telemetry::SpanCaptureScope spans;
    const auto sequence = std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    const auto root = std::filesystem::temp_directory_path() / ("recode-gdf-input-callee-lock-" + sequence);
    auto backing_store = std::make_shared<FileGlobalDfgFunctionBodyStore>(root);
    auto blocking_store = std::make_shared<BlockingGlobalDfgFunctionBodyStore>(backing_store);
    GlobalDfgServiceOptions options;
    options.function_body_store = blocking_store;
    options.maximum_resident_graph_body_bytes = 0U;
    GlobalDataFlowService service{options};

    constexpr std::uint64_t caller_entry = 0x82500U;
    constexpr std::uint64_t callee_entry = 0x82600U;
    const auto register_input = storage("register", 0x08U, 8U);
    FlowInfo call_flow;
    call_flow.kind = FlowKind::call;
    call_flow.target = Address{AddressSpaceId{"ram"}, callee_entry};
    call_flow.has_fallthrough = true;
    const auto caller = function_input(
        "cold_effective_input_caller", "ram", caller_entry,
        {one_operation_instruction("cold_effective_input_caller", "ram", caller_entry,
                                   operation(PcodeOpcode::call, std::nullopt, {storage("const", callee_entry)}),
                                   call_flow),
         one_operation_instruction("cold_effective_input_caller", "ram", caller_entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    const auto callee = function_input(
        "cold_effective_input_callee", "ram", callee_entry,
        {one_operation_instruction("cold_effective_input_callee", "ram", callee_entry,
                                   operation(PcodeOpcode::copy, storage("unique", 0x40U, 8U), {register_input})),
         one_operation_instruction("cold_effective_input_callee", "ram", callee_entry + 1U,
                                  operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                  return_flow())});
    const std::array<GlobalDfgFunctionInput, 2U> functions{caller, callee};
    auto published = service.build_functions(functions);
    ASSERT_TRUE(published) << (published ? std::string{} : published.error().message);
    ASSERT_EQ(published->size(), 2U);
    const auto caller_graph = std::ranges::find_if(*published, [&](const auto& graph) {
        return graph->function == caller.function.key;
    });
    ASSERT_NE(caller_graph, published->end());
    auto caller_pin = std::move(*caller_graph);
    published->clear();
    ASSERT_EQ(blocking_store->read_attempt_count(), 0U)
        << "Both initial bodies are published directly and no store reload should happen before the query.";

    const auto publication_input = function_input(
        "effective_input_callee_unrelated_publication", "ram", 0x82700U,
        {one_operation_instruction("effective_input_callee_unrelated_publication", "ram", 0x82700U,
                                   operation(PcodeOpcode::copy, storage("unique", 0x48U, 8U),
                                             {storage("register", 0x10U, 8U)}))});
    blocking_store->block_next_read();
    const auto propagated_context = telemetry::capture_context();
    auto query = std::async(std::launch::async, [&, propagated_context] {
        telemetry::ContextScope context_scope{propagated_context};
        return service.effective_may_read_input(caller.function.key, register_input);
    });
    const bool callee_read_reached_barrier = blocking_store->wait_until_read_blocked(std::chrono::seconds{5});
    if (!callee_read_reached_barrier) {
        blocking_store->release_blocked_read();
        const auto unexpected_result = query.get();
        EXPECT_TRUE(unexpected_result) << (unexpected_result ? std::string{} : unexpected_result.error().message);
        FAIL() << "The effective-input callee reload did not reach the controlled storage barrier.";
        return;
    }

    std::promise<void> publication_started;
    auto publisher = std::async(std::launch::async, [&, propagated_context] {
        telemetry::ContextScope context_scope{propagated_context};
        publication_started.set_value();
        return service.build_function(publication_input);
    });
    publication_started.get_future().wait();
    const bool publication_finished_before_callee_release =
        publisher.wait_for(std::chrono::seconds{2}) == std::future_status::ready;
    blocking_store->release_blocked_read();
    const auto summary = query.get();
    const auto newly_published = publisher.get();
    ASSERT_TRUE(summary) << (summary ? std::string{} : summary.error().message);
    ASSERT_TRUE(newly_published) << (newly_published ? std::string{} : newly_published.error().message);
    EXPECT_TRUE(publication_finished_before_callee_release)
        << "A cold transit-callee read must not retain the service snapshot lock.";
    EXPECT_EQ(summary->state, GlobalDfgProofState::may)
        << "The retried summary must preserve the callee's local read across the target-snapshot change.";
    EXPECT_EQ(summary->target_snapshot_version,
              service.get_function_inventory_snapshot().target_snapshot_version);
    EXPECT_GE(blocking_store->read_attempt_count(), 2U)
        << "The cold callee must be loaded during the initial attempt and again after the target snapshot changes.";

    const auto captured_spans = spans.spans();
    EXPECT_TRUE(std::ranges::any_of(captured_spans, [](const telemetry::CapturedSpanRecord& span) {
        if (span.name != "global_dfg.query.effective_input_summary")
            return false;
        const bool retried_once = std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
            const auto* value = std::get_if<std::int64_t>(&field.value);
            return field.key == "recode.global_dfg.query.snapshot_retry_count" && value && *value == 1;
        });
        const bool acquired_cold_callee_outside_lock =
            std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
                const auto* value = std::get_if<std::int64_t>(&field.value);
                return field.key == "recode.global_dfg.query.cold_body_acquisitions_outside_lock" && value &&
                       *value >= 1;
            });
        return retried_once && acquired_cold_callee_outside_lock;
    })) << "Telemetry should show the bounded restart caused by the concurrent target-snapshot publication.";

    // A caller-pinned target epoch cannot be silently refreshed: if it changes during I/O, the API must reject the
    // query so downstream consumers never combine evidence from two call-target snapshots.
    const auto pinned_publication_input = function_input(
        "effective_input_pinned_snapshot_publication", "ram", 0x82800U,
        {one_operation_instruction("effective_input_pinned_snapshot_publication", "ram", 0x82800U,
                                   operation(PcodeOpcode::copy, storage("unique", 0x50U, 8U),
                                             {storage("register", 0x18U, 8U)}))});
    GlobalDfgQueryPolicy pinned_policy;
    pinned_policy.expected_target_snapshot_version =
        service.get_function_inventory_snapshot().target_snapshot_version;
    blocking_store->block_next_read();
    auto pinned_query = std::async(std::launch::async, [&, propagated_context, pinned_policy] {
        telemetry::ContextScope context_scope{propagated_context};
        return service.effective_may_read_input(caller.function.key, register_input, pinned_policy);
    });
    const bool pinned_callee_read_reached_barrier =
        blocking_store->wait_until_read_blocked(std::chrono::seconds{5});
    if (!pinned_callee_read_reached_barrier) {
        blocking_store->release_blocked_read();
        const auto unexpected_result = pinned_query.get();
        EXPECT_FALSE(unexpected_result)
            << (unexpected_result ? "The pinned-snapshot query unexpectedly completed without a cold read."
                                  : unexpected_result.error().message);
        FAIL() << "The pinned effective-input callee reload did not reach the controlled storage barrier.";
        return;
    }

    std::promise<void> pinned_publication_started;
    auto pinned_publisher = std::async(std::launch::async, [&, propagated_context] {
        telemetry::ContextScope context_scope{propagated_context};
        pinned_publication_started.set_value();
        return service.build_function(pinned_publication_input);
    });
    pinned_publication_started.get_future().wait();
    const bool pinned_publication_finished_before_release =
        pinned_publisher.wait_for(std::chrono::seconds{2}) == std::future_status::ready;
    blocking_store->release_blocked_read();
    const auto stale_summary = pinned_query.get();
    const auto pinned_publication = pinned_publisher.get();
    ASSERT_TRUE(pinned_publication) << (pinned_publication ? std::string{} : pinned_publication.error().message);
    EXPECT_TRUE(pinned_publication_finished_before_release)
        << "A caller-pinned summary must release the service lock while waiting for its callee body.";
    ASSERT_FALSE(stale_summary)
        << "A target epoch change must reject an explicitly pinned summary instead of retrying silently.";
    EXPECT_EQ(stale_summary.error().code, DiagnosticCode::invalid_argument);
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        if (span.name != "global_dfg.query.effective_input_summary")
            return false;
        return std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
            const auto* value = std::get_if<bool>(&field.value);
            return field.key == "recode.global_dfg.query.target_snapshot_change_rejected" && value && *value;
        });
    })) << "The stale-snapshot rejection should be visible as a bounded telemetry attribute.";

    std::error_code cleanup_error;
    std::filesystem::remove_all(root, cleanup_error);
    ASSERT_FALSE(cleanup_error) << cleanup_error.message();
}

/// Verifies call-boundary input resolution forwards the active lock handoff into nested call-effect resolution.
/// A second call observes the first call's return value, so resolving the root's input at that boundary must reload
/// the first callee while the effective-input query is already holding its coherent service snapshot.
TEST(GlobalDfgServiceBodyResidency, EffectiveInputBoundaryResolverReloadDoesNotHoldQueryLock) {
    telemetry::SpanCaptureScope spans;
    const auto sequence = std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    const auto root = std::filesystem::temp_directory_path() /
                      ("recode-gdf-input-boundary-lock-" + sequence);
    auto backing_store = std::make_shared<FileGlobalDfgFunctionBodyStore>(root);
    auto blocking_store = std::make_shared<BlockingGlobalDfgFunctionBodyStore>(backing_store);
    GlobalDfgServiceOptions options;
    options.function_body_store = blocking_store;
    options.maximum_resident_graph_body_bytes = 0U;
    GlobalDataFlowService service{options};

    constexpr std::uint64_t caller_entry = 0x82900U;
    constexpr std::uint64_t returner_entry = 0x82a00U;
    constexpr std::uint64_t consumer_entry = 0x82b00U;
    constexpr std::uint64_t unrelated_entry = 0x82c00U;
    const auto rax = storage("register", 0U, 8U);
    const auto first_call_flow = FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, returner_entry},
                                          std::nullopt, true, false};
    const auto second_call_flow = FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, consumer_entry},
                                           std::nullopt, true, false};
    const auto caller = function_input(
        "effective_input_boundary_caller", "ram", caller_entry,
        {one_operation_instruction("effective_input_boundary_caller", "ram", caller_entry,
                                   operation(PcodeOpcode::call, std::nullopt,
                                             {storage("const", returner_entry, 8U)}), first_call_flow),
         one_operation_instruction("effective_input_boundary_caller", "ram", caller_entry + 1U,
                                   operation(PcodeOpcode::call, std::nullopt,
                                             {storage("const", consumer_entry, 8U)}), second_call_flow),
         one_operation_instruction("effective_input_boundary_caller", "ram", caller_entry + 2U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U, 8U)}), return_flow())});
    const auto returner = function_input(
        "effective_input_boundary_returner", "ram", returner_entry,
        {one_operation_instruction("effective_input_boundary_returner", "ram", returner_entry,
                                   operation(PcodeOpcode::copy, rax, {storage("const", 0x55U, 8U)})),
         one_operation_instruction("effective_input_boundary_returner", "ram", returner_entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {rax}), return_flow())});
    const auto consumer = function_input(
        "effective_input_boundary_consumer", "ram", consumer_entry,
        {one_operation_instruction("effective_input_boundary_consumer", "ram", consumer_entry,
                                   operation(PcodeOpcode::copy, storage("unique", 0x50U, 8U), {rax})),
         one_operation_instruction("effective_input_boundary_consumer", "ram", consumer_entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U, 8U)}), return_flow())});
    const std::array<GlobalDfgFunctionInput, 3U> inputs{caller, returner, consumer};
    auto published = service.build_functions(inputs);
    ASSERT_TRUE(published) << (published ? std::string{} : published.error().message);
    ASSERT_EQ(published->size(), inputs.size());
    const auto caller_graph = std::ranges::find_if(*published, [&](const auto& graph) {
        return graph->function == caller.function.key;
    });
    ASSERT_NE(caller_graph, published->end());
    auto caller_pin = std::move(*caller_graph);
    published->clear();
    ASSERT_EQ(blocking_store->read_attempt_count(), 0U);

    const auto unrelated = function_input(
        "effective_input_boundary_unrelated_publication", "ram", unrelated_entry,
        {one_operation_instruction("effective_input_boundary_unrelated_publication", "ram", unrelated_entry,
                                   operation(PcodeOpcode::copy, storage("unique", 0x58U, 8U),
                                             {storage("register", 0x08U, 8U)}))});
    blocking_store->block_next_read();
    const auto propagated_context = telemetry::capture_context();
    auto query = std::async(std::launch::async, [&, propagated_context] {
        telemetry::ContextScope context_scope{propagated_context};
        return service.effective_may_read_input(caller.function.key, rax);
    });
    const bool nested_return_read_reached_barrier =
        blocking_store->wait_until_read_blocked(std::chrono::seconds{5});
    if (!nested_return_read_reached_barrier) {
        blocking_store->release_blocked_read();
        const auto unexpected_result = query.get();
        EXPECT_TRUE(unexpected_result) << (unexpected_result ? std::string{} : unexpected_result.error().message);
        FAIL() << "Resolving the second CALL boundary did not reload the first callee's cold return body.";
        return;
    }

    std::promise<void> publication_started;
    auto publisher = std::async(std::launch::async, [&, propagated_context] {
        telemetry::ContextScope context_scope{propagated_context};
        publication_started.set_value();
        return service.build_function(unrelated);
    });
    publication_started.get_future().wait();
    const bool publication_finished_before_return_read_release =
        publisher.wait_for(std::chrono::seconds{2}) == std::future_status::ready;
    blocking_store->release_blocked_read();
    const auto summary = query.get();
    const auto newly_published = publisher.get();
    ASSERT_TRUE(newly_published) << (newly_published ? std::string{} : newly_published.error().message);
    EXPECT_TRUE(publication_finished_before_return_read_release)
        << "Nested call-effect reload during input-summary construction must release the service lock.";
    ASSERT_TRUE(summary) << (summary ? std::string{} : summary.error().message);
    EXPECT_EQ(summary->state, GlobalDfgProofState::proven_no)
        << "The earlier caller RAX is overwritten by the first callee and must not be confused with its return value.";
    EXPECT_EQ(summary->target_snapshot_version,
              service.get_function_inventory_snapshot().target_snapshot_version);

    const auto captured_spans = spans.spans();
    EXPECT_TRUE(std::ranges::any_of(captured_spans, [](const telemetry::CapturedSpanRecord& span) {
        if (span.name != "global_dfg.service.graph_body_reload")
            return false;
        return std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
            const auto* released = std::get_if<bool>(&field.value);
            return field.key == "recode.global_dfg.graph_body.service_lock_released" && released && *released;
        });
    })) << "The nested return-body reload must expose that the effective-input query lock was released.";
    EXPECT_TRUE(std::ranges::any_of(captured_spans, [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "global_dfg.query.effective_input_summary" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
                   const auto* changed = std::get_if<bool>(&field.value);
                   return field.key == "recode.global_dfg.query.boundary_resolution_snapshot_changed" && changed &&
                          *changed;
               });
    })) << "The query should record when a nested call boundary forced coherent snapshot retry.";

    std::error_code cleanup_error;
    std::filesystem::remove_all(root, cleanup_error);
    ASSERT_FALSE(cleanup_error) << cleanup_error.message();
}

/// Verifies stack-slot mapping forwards its lock handoff while resolving an earlier CALL's stack-pointer effect.
/// The stack argument depends on the CALL immediately before the consumer; its cold callee body must be reconstructed
/// without keeping the service publication lock, even when another thread publishes a new graph during that read.
TEST(GlobalDfgServiceBodyResidency, StackArgumentCalleeReloadDoesNotHoldQueryLock) {
    telemetry::SpanCaptureScope spans;
    const auto sequence = std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    const auto root = std::filesystem::temp_directory_path() /
                      ("recode-gdf-stack-argument-call-lock-" + sequence);
    auto backing_store = std::make_shared<FileGlobalDfgFunctionBodyStore>(root);
    auto blocking_store = std::make_shared<BlockingGlobalDfgFunctionBodyStore>(backing_store);
    GlobalDfgServiceOptions options;
    options.function_body_store = blocking_store;
    options.maximum_resident_graph_body_bytes = 0U;
    GlobalDataFlowService service{options};

    constexpr std::uint64_t caller_entry = 0x82d00U;
    constexpr std::uint64_t writer_entry = 0x82e00U;
    constexpr std::uint64_t consumer_entry = 0x82f00U;
    constexpr std::uint64_t unrelated_entry = 0x83000U;
    const auto rsp = storage("register", 0x20U, 8U);
    GlobalDfgMachineEffectProfile profile;
    profile.id = "stack_argument_call_reload_profile";
    profile.return_address_size = 8U;
    profile.stack_pointer = rsp;
    profile.convention_is_established = true;
    profile.preserved_storage.push_back(rsp);

    const auto writer = function_input(
        "cold_stack_argument_call_writer", "ram", writer_entry,
        {one_operation_instruction("cold_stack_argument_call_writer", "ram", writer_entry,
                                   operation(PcodeOpcode::copy, storage("unique", 0x90U, 8U),
                                             {storage("const", 0x12345678U, 8U)})),
         one_operation_instruction("cold_stack_argument_call_writer", "ram", writer_entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U, 8U)}), return_flow())});
    const auto consumer = function_input(
        "cold_stack_argument_call_consumer", "ram", consumer_entry,
        {one_operation_instruction("cold_stack_argument_call_consumer", "ram", consumer_entry,
                                   operation(PcodeOpcode::copy, storage("register", 0U, 8U),
                                             {storage("stack", 0x28U, 8U)})),
         one_operation_instruction("cold_stack_argument_call_consumer", "ram", consumer_entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U, 8U)}), return_flow())});
    const auto caller = function_input(
        "cold_stack_argument_call_caller", "ram", caller_entry,
        {one_operation_instruction("cold_stack_argument_call_caller", "ram", caller_entry,
                                   operation(PcodeOpcode::call, std::nullopt,
                                             {storage("const", writer_entry, 8U)}),
                                   FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, writer_entry},
                                            std::nullopt, true, false}),
         one_operation_instruction("cold_stack_argument_call_caller", "ram", caller_entry + 1U,
                                   operation(PcodeOpcode::call, std::nullopt,
                                             {storage("const", consumer_entry, 8U)}),
                                   FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, consumer_entry},
                                            std::nullopt, true, false}),
         one_operation_instruction("cold_stack_argument_call_caller", "ram", caller_entry + 2U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U, 8U)}), return_flow())},
        profile);
    const std::array<GlobalDfgFunctionInput, 3U> inputs{caller, writer, consumer};
    auto published = service.build_functions(inputs);
    ASSERT_TRUE(published) << (published ? std::string{} : published.error().message);
    ASSERT_EQ(published->size(), inputs.size());
    const auto caller_graph = std::ranges::find_if(*published, [&](const auto& graph) {
        return graph->function == caller.function.key;
    });
    ASSERT_NE(caller_graph, published->end());
    auto caller_pin = std::move(*caller_graph);
    const auto consumer_call = std::ranges::find_if(caller_pin->call_boundaries, [&](const auto& boundary) {
        return boundary.kind == GlobalDfgCallKind::direct && boundary.direct_target == consumer_entry;
    });
    ASSERT_NE(consumer_call, caller_pin->call_boundaries.end());
    const std::string consumer_call_site = consumer_call->id;
    published->clear();
    ASSERT_EQ(blocking_store->read_attempt_count(), 0U);

    const auto unrelated = function_input(
        "stack_argument_call_unrelated_publication", "ram", unrelated_entry,
        {one_operation_instruction("stack_argument_call_unrelated_publication", "ram", unrelated_entry,
                                   operation(PcodeOpcode::copy, storage("unique", 0x68U, 8U),
                                             {storage("register", 0x08U, 8U)}))});
    blocking_store->block_next_read();
    const auto propagated_context = telemetry::capture_context();
    auto query = std::async(std::launch::async, [&, propagated_context] {
        telemetry::ContextScope context_scope{propagated_context};
        return service.resolve_call_input(consumer_call_site,
                                          GlobalDfgLocation{storage("stack", 0x28U, 8U), false, {}});
    });
    const bool writer_read_reached_barrier = blocking_store->wait_until_read_blocked(std::chrono::seconds{5});
    if (!writer_read_reached_barrier) {
        blocking_store->release_blocked_read();
        const auto unexpected_result = query.get();
        EXPECT_TRUE(unexpected_result) << (unexpected_result ? std::string{} : unexpected_result.error().message);
        FAIL() << "Stack-pointer resolution did not reload the earlier call's callee body.";
        return;
    }

    std::promise<void> publication_started;
    auto publisher = std::async(std::launch::async, [&, propagated_context] {
        telemetry::ContextScope context_scope{propagated_context};
        publication_started.set_value();
        return service.build_function(unrelated);
    });
    publication_started.get_future().wait();
    const bool publication_finished_before_writer_release =
        publisher.wait_for(std::chrono::seconds{2}) == std::future_status::ready;
    blocking_store->release_blocked_read();
    const auto resolved = query.get();
    const auto newly_published = publisher.get();
    ASSERT_TRUE(newly_published) << (newly_published ? std::string{} : newly_published.error().message);
    EXPECT_TRUE(publication_finished_before_writer_release)
        << "Stack-argument frame resolution must release the service lock while loading the prior call's stack effect.";
    ASSERT_FALSE(resolved)
        << "The query must reject the stack proof when publication changes the target epoch during body reload.";
    EXPECT_EQ(resolved.error().code, DiagnosticCode::conflict);

    const auto writer_identity = writer.function.key.entity.value() + "@ram:" + std::to_string(writer_entry);
    EXPECT_TRUE(std::ranges::contains(blocking_store->read_function_identities(), writer_identity))
        << "The blocked and completed cold reads must belong to the earlier call's callee.";
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        if (span.name != "global_dfg.service.graph_body_reload")
            return false;
        return std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
            const auto* released = std::get_if<bool>(&field.value);
            return field.key == "recode.global_dfg.graph_body.service_lock_released" && released && *released;
        });
    })) << "The nested stack-effect reload must report that the query snapshot lock was released.";

    std::error_code cleanup_error;
    std::filesystem::remove_all(root, cleanup_error);
    ASSERT_FALSE(cleanup_error) << cleanup_error.message();
}

/// Verifies approximate LRU admission evicts an unpinned older body and reloads it from its exact immutable record.
TEST(GlobalDfgServiceBodyResidency, ByteBudgetEvictsAndReloadsExactOlderRevision) {
    telemetry::SpanCaptureScope spans;
    const auto sequence = std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    const auto root = std::filesystem::temp_directory_path() / ("recode-gdf-lru-body-cache-" + sequence);
    auto store = std::make_shared<FileGlobalDfgFunctionBodyStore>(root);

    /// Creates same-shaped function bodies so the estimated cache charge can be calibrated before testing eviction.
    /// @param entry Distinct function and operation address used to create one catalog row.
    /// @return Canonical one-operation COPY input with equal vector and index shape across entries.
    const auto make_input = [](std::uint64_t entry) {
        auto instruction = one_operation_instruction(
            "lru_body_cache_fixture", "ram", entry,
            operation(PcodeOpcode::copy, storage("unique", 0x20U, 8U), {storage("register", 0x08U, 8U)}));
        return function_input("lru_body_cache_fixture", "ram", entry, {std::move(instruction)});
    };

    /// Reads a signed integer span attribute while avoiding assumptions about the attribute's variant position.
    /// @param span Captured telemetry span containing a bounded cache counter.
    /// @param key Exact stable attribute name to find.
    /// @return Integer value when the requested counter is present and has the expected type.
    const auto integer_attribute = [](const telemetry::CapturedSpanRecord& span,
                                      std::string_view key) -> std::optional<std::int64_t> {
        const auto found = std::ranges::find_if(span.attributes, [key](const telemetry::Field& field) {
            return field.key == key;
        });
        if (found == span.attributes.end())
            return std::nullopt;
        const auto* value = std::get_if<std::int64_t>(&found->value);
        return value ? std::optional<std::int64_t>{*value} : std::nullopt;
    };

    const auto first_input = make_input(0x81a00U);
    const auto second_input = make_input(0x81a20U);
    std::vector<std::size_t> estimated_sizes;
    {
        GlobalDfgServiceOptions probe_options;
        probe_options.function_body_store = store;
        probe_options.maximum_resident_graph_body_bytes = 0U;
        GlobalDataFlowService probe{probe_options};
        for (const auto& input : {first_input, second_input}) {
            const auto built = probe.build_function(input);
            ASSERT_TRUE(built) << (built ? std::string{} : built.error().message);
        }
        for (const auto& span : spans.spans()) {
            if (span.name != "global_dfg.service.build_function")
                continue;
            if (const auto estimated = integer_attribute(span, "recode.global_dfg.graph_body.estimated_bytes");
                estimated && *estimated > 0)
                estimated_sizes.push_back(static_cast<std::size_t>(*estimated));
        }
    }
    ASSERT_EQ(estimated_sizes.size(), 2U);
    ASSERT_GT(estimated_sizes.front(), 0U);
    ASSERT_GT(estimated_sizes[0] + estimated_sizes[1], 1U);
    const auto body_budget = estimated_sizes[0] + estimated_sizes[1] - 1U;

    GlobalDfgServiceOptions options;
    options.function_body_store = store;
    options.maximum_resident_graph_body_bytes = body_budget;
    GlobalDataFlowService service{options};
    std::uint64_t first_revision{};
    std::uint64_t second_revision{};
    {
        const auto first = service.build_function(first_input);
        ASSERT_TRUE(first) << (first ? std::string{} : first.error().message);
        first_revision = (*first)->graph_version;
    }
    {
        const auto second = service.build_function(second_input);
        ASSERT_TRUE(second) << (second ? std::string{} : second.error().message);
        second_revision = (*second)->graph_version;
    }
    ASSERT_GT(second_revision, first_revision);

    /// Finds the bounded service's publication span by both graph revision and configured byte limit.
    /// @param revision Graph revision emitted by the bounded service's build_function call.
    /// @return Captured publication span or no value when telemetry omitted the expected operation.
    const auto build_span_for = [&](std::uint64_t revision)
        -> std::optional<telemetry::CapturedSpanRecord> {
        for (const auto& span : spans.spans()) {
            if (span.name == "global_dfg.service.build_function" &&
                integer_attribute(span, "recode.global_dfg.graph_version") ==
                    std::optional<std::int64_t>{static_cast<std::int64_t>(revision)} &&
                integer_attribute(span, "recode.global_dfg.graph_body.maximum_bytes") ==
                    std::optional<std::int64_t>{static_cast<std::int64_t>(body_budget)})
                return span;
        }
        return std::nullopt;
    };
    const auto second_publication = build_span_for(second_revision);
    ASSERT_TRUE(second_publication);
    const auto evicted_count = integer_attribute(*second_publication,
                                                  "recode.global_dfg.graph_body.evicted_count");
    ASSERT_TRUE(evicted_count);
    EXPECT_GE(*evicted_count, 1)
        << "Admitting a second body into a one-body budget should evict the older unpinned LRU body.";

    const auto first = service.get_local_graph(first_input.function.key, first_revision);
    ASSERT_TRUE(first) << (first ? std::string{} : first.error().message);
    EXPECT_EQ((*first)->graph_version, first_revision);
    EXPECT_FALSE((*first)->operations.empty());
    EXPECT_EQ((*first)->operations.front().instruction_address.offset, first_input.function.key.entry.offset);
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "global_dfg.service.reload_function_body" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
                   return field.key == "recode.global_dfg.body_record_loaded" &&
                          std::get_if<bool>(&field.value) && *std::get_if<bool>(&field.value);
               });
    })) << "The evicted function must be reconstructed from its persisted canonical body record.";
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        if (span.name != "global_dfg.service.reload_function_body")
            return false;
        const auto loaded = std::ranges::find_if(span.attributes, [](const telemetry::Field& field) {
            return field.key == "recode.global_dfg.body_record_loaded";
        });
        const auto fallback = std::ranges::find_if(span.attributes, [](const telemetry::Field& field) {
            return field.key == "recode.global_dfg.retained_input_fallback";
        });
        return loaded != span.attributes.end() && std::get_if<bool>(&loaded->value) &&
               *std::get_if<bool>(&loaded->value) && fallback != span.attributes.end() &&
               std::get_if<bool>(&fallback->value) && !*std::get_if<bool>(&fallback->value);
    })) << "Store-backed reload should succeed without a duplicate in-memory Low P-code fallback.";

    std::error_code cleanup_error;
    std::filesystem::remove_all(root, cleanup_error);
    ASSERT_FALSE(cleanup_error) << cleanup_error.message();
}

/// Captures exact decoded source bytes as digest-only provenance and reports incomplete byte coverage truthfully.
/// The two complete bodies share function-relative coordinates but use different process bases; the incomplete body
/// proves a partial encoding cannot be promoted to a complete source-content identity.
TEST(GlobalDfgLocalGraph, CapturesSourceBodyContentAndCoverage) {
    telemetry::SpanCaptureScope spans;
    constexpr std::uint64_t first_entry = 0x1000U;
    constexpr std::uint64_t relocated_entry = 0x5000U;

    /// Builds a two-instruction body with caller-selected first-instruction byte coverage.
    /// @param entry Function and instruction base used to compare function-relative source coordinates.
    /// @param first_byte Exact first opcode byte used to distinguish machine-body changes from equal Low P-code.
    /// @param first_byte_count Number of first-instruction bytes supplied: zero, partial, or the declared full width.
    /// @return Immutable source-body digest manifest created by the production builder.
    const auto build_manifest = [](std::uint64_t entry, std::uint8_t first_byte, std::size_t first_byte_count) {
        const auto destination = storage("unique", 0x20U, 8U);
        auto first = one_operation_instruction(
            "source_body_manifest", "ram", entry,
            operation(PcodeOpcode::copy, destination, {storage("register", 0x00U, 8U)}));
        first.architecture = "x86_64-test";
        first.length = 2U;
        if (first_byte_count != 0U) {
            std::vector<std::uint8_t> encoding{first_byte};
            encoding.resize(first_byte_count, 0x47U);
            first.bytes = recode::core::Bytes{std::move(encoding)};
        }

        auto second = one_operation_instruction(
            "source_body_manifest", "ram", entry + 2U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow());
        second.architecture = "x86_64-test";
        second.bytes = recode::core::Bytes{std::vector<std::uint8_t>{0xC3U}};
        auto input = function_input("source_body_manifest", "ram", entry, {std::move(first), std::move(second)});
        GlobalDataFlowService service;
        const auto graph = service.build_function(input);
        EXPECT_TRUE(graph) << (graph ? std::string{} : graph.error().message);
        return graph ? std::optional<GlobalDfgSourceBodyManifest>{(*graph)->source_body_manifest} : std::nullopt;
    };

    const auto first = build_manifest(first_entry, 0x90U, 2U);
    const auto relocated = build_manifest(relocated_entry, 0x90U, 2U);
    const auto changed = build_manifest(first_entry, 0xCCU, 2U);
    const auto incomplete = build_manifest(first_entry, 0x90U, 0U);
    const auto partial = build_manifest(first_entry, 0x90U, 1U);
    ASSERT_TRUE(first);
    ASSERT_TRUE(relocated);
    ASSERT_TRUE(changed);
    ASSERT_TRUE(incomplete);
    ASSERT_TRUE(partial);

    EXPECT_EQ(first->manifest_id, relocated->manifest_id)
        << "Function-relative source coordinates must remove only the process load-base difference.";
    EXPECT_EQ(first->complete_content_id, relocated->complete_content_id);
    ASSERT_EQ(first->exact_ranges.size(), 1U);
    ASSERT_EQ(relocated->exact_ranges.size(), 1U);
    EXPECT_EQ(first->exact_ranges.front().content_id, relocated->exact_ranges.front().content_id);
    EXPECT_EQ(first->exact_ranges.front().start.offset, first_entry);
    EXPECT_EQ(relocated->exact_ranges.front().start.offset, relocated_entry);
    EXPECT_EQ(first->exact_ranges.front().size_bytes, 3U);
    EXPECT_EQ(first->exact_ranges.front().instruction_count, 2U);
    EXPECT_TRUE(first->exact_byte_coverage_complete);
    EXPECT_EQ(first->exact_instruction_count, 2U);
    EXPECT_EQ(first->observed_byte_count, 3U);
    ASSERT_TRUE(first->complete_content_id);
    EXPECT_NE(first->complete_content_id, changed->complete_content_id)
        << "Changing source opcodes must affect provenance even when the decoded Low P-code stays fixed.";
    EXPECT_NE(first->manifest_id, changed->manifest_id);

    EXPECT_FALSE(incomplete->exact_byte_coverage_complete);
    EXPECT_FALSE(incomplete->complete_content_id);
    EXPECT_EQ(incomplete->instruction_count, 2U);
    EXPECT_EQ(incomplete->exact_instruction_count, 1U);
    EXPECT_EQ(incomplete->observed_byte_count, 1U);
    ASSERT_EQ(incomplete->exact_ranges.size(), 1U);
    EXPECT_EQ(incomplete->exact_ranges.front().start.offset, first_entry + 2U)
        << "A missing encoding splits the exact source range instead of filling a synthetic byte.";
    EXPECT_FALSE(partial->exact_byte_coverage_complete);
    EXPECT_FALSE(partial->complete_content_id);
    EXPECT_EQ(partial->exact_instruction_count, 1U);
    EXPECT_EQ(partial->observed_byte_count, 2U);
    ASSERT_EQ(partial->exact_ranges.size(), 1U);
    EXPECT_EQ(partial->exact_ranges.front().start.offset, first_entry + 2U)
        << "A nonempty but short encoding must also be excluded from the exact-byte range directory.";
    EXPECT_NE(partial->manifest_id, incomplete->manifest_id)
        << "Partial byte observations remain in the provenance digest even though they cannot prove exact content.";

    const auto captured_span = std::ranges::find(spans.spans(), "global_dfg.build_local_graph",
                                                 &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(captured_span, spans.spans().end());
    EXPECT_TRUE(std::ranges::any_of(captured_span->attributes, [](const telemetry::Field& field) {
        return field.key == "recode.global_dfg.source_body.bytes_complete" &&
               std::holds_alternative<bool>(field.value) && std::get<bool>(field.value);
    })) << "The graph build span must expose bounded source-byte coverage without logging raw bytes.";
}

/// Verifies portable Global DFG snapshots preserve body digests, reject malformed provenance, and omit raw encodings.
/// A fresh graph builder cannot reproduce decoder metadata after reload, so the schema-v5 digest record must carry
/// that provenance and keep downstream content-qualified semantic references stable.
TEST(GlobalDfgSnapshot, PreservesDigestOnlySourceBodyManifest) {
    constexpr std::uint64_t entry = 0x81000U;
    auto first = one_operation_instruction(
        "portable_source_body", "ram", entry,
        operation(PcodeOpcode::copy, storage("unique", 0x20U, 8U), {storage("register", 0U, 8U)}));
    first.length = 2U;
    first.architecture = "x86_64-portable-test";
    first.instruction_mask = {0xffU, 0xf0U};
    first.bytes = recode::core::Bytes{std::vector<std::uint8_t>{0xa7U, 0x1cU}};
    auto second = one_operation_instruction(
        "portable_source_body", "ram", entry + 2U,
        operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow());
    second.architecture = "x86_64-portable-test";
    second.bytes = recode::core::Bytes{std::vector<std::uint8_t>{0xc3U}};
    auto input = function_input("portable_source_body", "ram", entry, {std::move(first), std::move(second)});

    GlobalDataFlowService source_service;
    const auto source_graph = source_service.build_function(input);
    ASSERT_TRUE(source_graph) << (source_graph ? std::string{} : source_graph.error().message);
    ASSERT_TRUE(recode::core::contracts::global_dfg_source_body_manifest_is_valid(
        (*source_graph)->source_body_manifest));
    EXPECT_TRUE((*source_graph)->source_body_manifest.exact_byte_coverage_complete);

    const auto encoded = source_service.save_portable_snapshot();
    ASSERT_TRUE(encoded) << (encoded ? std::string{} : encoded.error().message);
    EXPECT_NE(encoded->find("\"schemaVersion\":6"), std::string::npos);
    EXPECT_NE(encoded->find("\"sourceBodyManifest\":"), std::string::npos);
    EXPECT_EQ(encoded->find("\"bytes\":"), std::string::npos)
        << "Portable source-body provenance must remain digest-only and must not copy raw decoder bytes.";

    const auto decoded_snapshot = decode_global_dfg_snapshot(*encoded);
    ASSERT_TRUE(decoded_snapshot) << (decoded_snapshot ? std::string{} : decoded_snapshot.error().message);
    ASSERT_TRUE(decoded_snapshot->functions.front().source_body_manifest);
    EXPECT_EQ(*decoded_snapshot->functions.front().source_body_manifest, (*source_graph)->source_body_manifest);

    GlobalDataFlowService restored_service;
    ASSERT_TRUE(restored_service.load_portable_snapshot(*encoded));
    const auto restored_graph = restored_service.get_local_graph(input.function.key);
    ASSERT_TRUE(restored_graph) << (restored_graph ? std::string{} : restored_graph.error().message);
    EXPECT_EQ((*restored_graph)->source_body_manifest, (*source_graph)->source_body_manifest)
        << "Graph reload must retain source identity and exact ranges after raw instructions are discarded.";

    auto malformed_encoded = *encoded;
    const auto manifest_marker = malformed_encoded.find("\"manifestId\":\"");
    ASSERT_NE(manifest_marker, std::string::npos);
    const auto digest_character = manifest_marker + std::string_view{"\"manifestId\":\""}.size() +
                                  std::string_view{"gdf-source-body-manifest-sha256-v1-"}.size();
    ASSERT_LT(digest_character, malformed_encoded.size());
    malformed_encoded[digest_character] = 'g';
    EXPECT_FALSE(decode_global_dfg_snapshot(malformed_encoded))
        << "A snapshot cannot replace a validated digest label with malformed provenance text.";

    auto malformed_input = *decoded_snapshot;
    ASSERT_TRUE(malformed_input.functions.front().source_body_manifest);
    malformed_input.functions.front().source_body_manifest->manifest_id.back() = 'g';
    EXPECT_FALSE(encode_global_dfg_snapshot(malformed_input))
        << "The encoder must validate in-memory body manifests before publishing a portable cache.";
}

/// Verifies one function's canonical input can be stored and reloaded without materializing a whole program snapshot.
/// This per-function record is the reload boundary needed by a body repository: it preserves the graph revision and
/// digest-only byte provenance while keeping target overlays and unrelated functions outside the payload.
TEST(GlobalDfgSnapshot, EncodesIndependentFunctionBodyRecords) {
    constexpr std::uint64_t entry = 0x81200U;
    auto first = one_operation_instruction(
        "independent_function_record", "ram", entry,
        operation(PcodeOpcode::copy, storage("unique", 0x20U, 8U), {storage("register", 0U, 8U)}));
    first.length = 2U;
    first.architecture = "x86_64-independent-record-test";
    first.bytes = recode::core::Bytes{std::vector<std::uint8_t>{0x48U, 0x89U}};
    auto second = one_operation_instruction(
        "independent_function_record", "ram", entry + 2U,
        operation(PcodeOpcode::return_op, std::nullopt, {storage("unique", 0x20U, 8U)}), return_flow());
    second.architecture = "x86_64-independent-record-test";
    second.bytes = recode::core::Bytes{std::vector<std::uint8_t>{0xc3U}};
    auto input = function_input("independent_function_record", "ram", entry,
                                {std::move(first), std::move(second)});

    GlobalDataFlowService source_service;
    const auto source_graph = source_service.build_function(input);
    ASSERT_TRUE(source_graph) << (source_graph ? std::string{} : source_graph.error().message);
    input.source_body_manifest = (*source_graph)->source_body_manifest;

    const auto encoded = encode_global_dfg_function_input(input);
    ASSERT_TRUE(encoded) << (encoded ? std::string{} : encoded.error().message);
    EXPECT_NE(encoded->find("\"schemaVersion\":7"), std::string::npos);
    EXPECT_NE(encoded->find("\"functionDigest\":\"global_dfg_function_input_sha256_v1_"), std::string::npos)
        << "The repository must detect truncated or modified canonical input records before graph rebuilding.";
    EXPECT_EQ(encoded->find("\"bytes\":"), std::string::npos)
        << "Independent records retain digest-only provenance, never the decoder's raw instruction bytes.";

    const auto decoded = decode_global_dfg_function_input(*encoded);
    ASSERT_TRUE(decoded) << (decoded ? std::string{} : decoded.error().message);
    ASSERT_TRUE(decoded->source_body_manifest);
    EXPECT_EQ(*decoded->source_body_manifest, (*source_graph)->source_body_manifest);
    EXPECT_EQ(decoded->body_revision, input.body_revision);
    const auto reencoded = encode_global_dfg_function_input(*decoded);
    ASSERT_TRUE(reencoded) << (reencoded ? std::string{} : reencoded.error().message);
    EXPECT_EQ(*reencoded, *encoded)
        << "One-function storage must have canonical bytes so locators and checksums remain deterministic.";

    GlobalDataFlowService restored_service;
    const auto restored_graph = restored_service.build_function(*decoded);
    ASSERT_TRUE(restored_graph) << (restored_graph ? std::string{} : restored_graph.error().message);
    EXPECT_EQ((*restored_graph)->graph_version, (*source_graph)->graph_version);
    EXPECT_EQ((*restored_graph)->source_body_manifest, (*source_graph)->source_body_manifest);
    ASSERT_EQ((*restored_graph)->operations.size(), (*source_graph)->operations.size());
    for (std::size_t index = 0U; index < (*source_graph)->operations.size(); ++index)
        EXPECT_EQ((*restored_graph)->operations[index].id, (*source_graph)->operations[index].id);

    auto malformed = *encoded;
    const auto function_marker = malformed.find("\"function\":");
    ASSERT_NE(function_marker, std::string::npos);
    malformed.replace(function_marker, std::string_view{"\"function\":"}.size(), "\"function\":null");
    EXPECT_FALSE(decode_global_dfg_function_input(malformed))
        << "A function record with no canonical input object must fail closed.";

    auto checksum_mismatch = *encoded;
    const auto digest_marker = checksum_mismatch.find("\"functionDigest\":\"");
    ASSERT_NE(digest_marker, std::string::npos);
    const auto digest_character = digest_marker + std::string_view{"\"functionDigest\":\""}.size();
    checksum_mismatch[digest_character] = checksum_mismatch[digest_character] == 'a' ? 'b' : 'a';
    EXPECT_FALSE(decode_global_dfg_function_input(checksum_mismatch))
        << "A record with a changed checksum must not be used as a valid graph-body source.";

    auto malformed_input = *decoded;
    ASSERT_TRUE(malformed_input.source_body_manifest);
    malformed_input.source_body_manifest->manifest_id.back() = 'g';
    EXPECT_FALSE(encode_global_dfg_function_input(malformed_input))
        << "A body repository must not persist malformed source identity material.";
}

/// Reads process private-byte usage so the scale artifact can report a comparable before/after memory delta.
/// @return Current committed private bytes, or no value when Windows process accounting is unavailable.
[[nodiscard]] static std::optional<std::size_t> process_private_bytes() {
    PROCESS_MEMORY_COUNTERS_EX counters{};
    counters.cb = sizeof(counters);
    auto* const counters_base = reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&counters);
    if (GetProcessMemoryInfo(GetCurrentProcess(), counters_base, sizeof(counters)) == 0)
        return std::nullopt;
    return static_cast<std::size_t>(counters.PrivateUsage);
}

/// Finds one exact storage value and category without relying on the report printer.
/// @param graph Immutable function graph returned by the service.
/// @param kind Value category whose identity is requested.
/// @param location Exact machine storage slice to match.
/// @return Pointer into graph storage, or null when no matching value exists.
[[nodiscard]] static const GlobalDfgValue* find_value(const GlobalDfgLocalGraph& graph,
                                                       GlobalDfgValueKind kind,
                                                       const StorageLocation& location) {
    const auto found = std::ranges::find_if(graph.values, [&](const GlobalDfgValue& value) {
        return value.kind == kind && value.storage == location;
    });
    return found == graph.values.end() ? nullptr : &*found;
}

/// Finds the direct call-site record targeting one absolute function entry.
/// @param graph Caller graph containing machine-derived call boundaries.
/// @param target Absolute target value encoded by P-code or explicit direct-flow metadata.
/// @return Pointer to the first matching boundary or null when no direct call exists.
[[nodiscard]] static const GlobalDfgCallBoundary* find_direct_call(const GlobalDfgLocalGraph& graph,
                                                                   std::uint64_t target) {
    const auto found = std::ranges::find(graph.call_boundaries, target, &GlobalDfgCallBoundary::direct_target);
    return found == graph.call_boundaries.end() ? nullptr : &*found;
}

/// Uses decoded direct instruction flow when a CALL target varnode is not represented in the const space.
TEST(GlobalDfgLocalGraph, DirectCallFlowRecoversTargetFromNonConstantPcodeTarget) {
    constexpr std::uint64_t entry_offset = 0x1800U;
    constexpr std::uint64_t callee_offset = 0x2900U;
    const auto register_target = storage("register", 0x40U, 8U);
    std::vector<Instruction> instructions{
        one_operation_instruction(
            "flow_direct_call", "ram", entry_offset,
            operation(PcodeOpcode::call, std::nullopt, {register_target}),
            FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, callee_offset}, std::nullopt, true, false}),
        one_operation_instruction("flow_direct_call", "ram", entry_offset + 1U,
                                  operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
                                  return_flow())};
    const auto input = function_input("flow_direct_call", "ram", entry_offset, std::move(instructions));
    GlobalDataFlowService service;
    const auto built = service.build_function(input);
    ASSERT_TRUE(built);

    ASSERT_EQ((*built)->call_boundaries.size(), 1U);
    EXPECT_EQ((*built)->call_boundaries.front().kind, GlobalDfgCallKind::direct);
    EXPECT_EQ((*built)->call_boundaries.front().direct_target, callee_offset);
}

/// Verifies sparse entry materialization and conservative Unknown classification across a demanded opaque call effect.
TEST(GlobalDfgLocalGraph, SparseEntryValuesAndOpaqueCallEffects) {
    const Address entry{AddressSpaceId{"ram"}, 0x1000U};
    const auto rdx = storage("register", 0x10U);
    const auto rcx = storage("register", 0x08U);
    const auto unique = storage("unique", 0x20U);
    const auto rax = storage("register", 0x00U);
    std::vector<Instruction> instructions{
        one_operation_instruction(
            "sparse_inputs", "ram", 0x1000U,
            operation(PcodeOpcode::int_add, unique, {rdx, storage("const", 7U)})),
        one_operation_instruction(
            "sparse_inputs", "ram", 0x1001U,
            operation(PcodeOpcode::call, std::nullopt, {storage("const", 0x9000U)}),
            FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, 0x9000U}, std::nullopt, true, false}),
        one_operation_instruction(
            "sparse_inputs", "ram", 0x1002U, operation(PcodeOpcode::copy, rax, {rcx})),
        one_operation_instruction("sparse_inputs", "ram", 0x1003U,
                                  operation(PcodeOpcode::return_op, std::nullopt,
                                            {storage("const", 0U)}),
                                  return_flow())};
    auto input = function_input("sparse_inputs", "ram", 0x1000U, std::move(instructions));
    GlobalDataFlowService service;
    const auto built = service.build_function(input);
    ASSERT_TRUE(built);
    const auto& graph = **built;

    EXPECT_NE(find_value(graph, GlobalDfgValueKind::local_entry, rdx), nullptr);
    EXPECT_EQ(find_value(graph, GlobalDfgValueKind::local_entry, rcx), nullptr);
    EXPECT_NE(find_value(graph, GlobalDfgValueKind::call_effect, rcx), nullptr);
    EXPECT_TRUE(std::ranges::any_of(graph.call_boundaries, [](const auto& call) {
        return call.kind == GlobalDfgCallKind::direct && call.direct_target == 0x9000U;
    }));
    const auto local_read = service.local_may_read_input(input.function.key, rcx);
    ASSERT_TRUE(local_read);
    EXPECT_EQ(local_read->state, GlobalDfgProofState::unknown);
}

/// Ensures nested pointer arithmetic with a narrow two's-complement constant retains one symbolic base.
/// The exact `+0x20 - 4` normalization is required so a later memory query can match an equivalent `+0x1c` access.
TEST(GlobalDfgLocalGraph, FoldsNestedSignedConstantOffsetsForSymbolicMemory) {
    constexpr std::uint64_t entry_offset = 0x1800U;
    const auto receiver = storage("register", 0x08U, 8U);
    const auto wide_address = storage("unique", 0x40U, 8U);
    const auto narrowed_address = storage("unique", 0x48U, 8U);
    const auto loaded_value = storage("unique", 0x50U, 4U);
    std::vector<Instruction> instructions{
        one_operation_instruction(
            "nested_signed_address", "ram", entry_offset,
            operation(PcodeOpcode::int_add, wide_address,
                      {receiver, storage("const", 0x20U, 8U)})),
        one_operation_instruction(
            "nested_signed_address", "ram", entry_offset + 1U,
            operation(PcodeOpcode::int_add, narrowed_address,
                      {wide_address, storage("const", 0xfcU, 1U)})),
        one_operation_instruction(
            "nested_signed_address", "ram", entry_offset + 2U,
            operation(PcodeOpcode::load, loaded_value,
                      {storage("const", 1U, 8U), narrowed_address}, memory_space("ram"))),
        one_operation_instruction("nested_signed_address", "ram", entry_offset + 3U,
                                  operation(PcodeOpcode::return_op, std::nullopt,
                                            {storage("const", 0U, 8U)}),
                                  return_flow())};
    const auto input = function_input("nested_signed_address", "ram", entry_offset, std::move(instructions));
    GlobalDataFlowService service;
    const auto built = service.build_function(input);
    ASSERT_TRUE(built);
    const auto& graph = **built;
    ASSERT_EQ(graph.memory_accesses.size(), 1U);
    const auto& access = graph.memory_accesses.front();

    ASSERT_TRUE(access.normalized_base);
    EXPECT_EQ(access.normalized_base->space.name(), "register");
    EXPECT_EQ(access.normalized_base->offset, receiver.offset);
    EXPECT_EQ(access.normalized_base->size, receiver.size);
    ASSERT_TRUE(access.normalized_offset);
    EXPECT_EQ(*access.normalized_offset, 0x1c)
        << "The one-byte 0xfc P-code constant must sign-extend to -4 before it is added to +0x20.";
}

/// Checks that two conditional edge occurrences from one source retain separate PHI slots.
TEST(GlobalDfgLocalGraph, ParallelCfgEdgesKeepDistinctPhiIncomingSlots) {
    constexpr std::uint64_t entry_offset = 0x2000U;
    const auto code_space = AddressSpaceId{"ram"};
    const auto rcx = storage("register", 0x08U);
    const auto condition = storage("register", 0x80U, 1U);
    const auto rax = storage("register", 0x00U);
    std::vector<Instruction> instructions{
        one_operation_instruction(
            "parallel_edges", "ram", entry_offset,
            operation(PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", entry_offset + 1U), condition}),
            conditional_flow("ram", entry_offset + 1U)),
        one_operation_instruction("parallel_edges", "ram", entry_offset + 1U,
                                  operation(PcodeOpcode::copy, rax, {rcx})),
        one_operation_instruction("parallel_edges", "ram", entry_offset + 2U,
                                  operation(PcodeOpcode::return_op, std::nullopt,
                                            {storage("const", 0U)}),
                                  return_flow())};
    auto input = function_input("parallel_edges", "ram", entry_offset, std::move(instructions));
    GlobalDataFlowService service;
    const auto built = service.build_function(input);
    ASSERT_TRUE(built);
    const auto& graph = **built;
    ASSERT_EQ(graph.blocks.size(), 2U);

    const auto& merge = graph.blocks[1];
    ASSERT_EQ(merge.predecessors.size(), 2U);
    EXPECT_NE(merge.predecessors[0], merge.predecessors[1]);
    const auto& source = graph.blocks.front();
    ASSERT_EQ(source.successors.size(), 2U);
    for (std::size_t ordinal = 0; ordinal < source.successors.size(); ++ordinal) {
        const auto edge = std::ranges::find(graph.cfg_edges, source.successors[ordinal],
                                            &GlobalDfgCfgEdge::id);
        ASSERT_NE(edge, graph.cfg_edges.end());
        EXPECT_EQ(edge->source, source.id);
        EXPECT_EQ(edge->outgoing_ordinal, ordinal);
    }
    const auto phi = std::ranges::find_if(graph.values, [](const GlobalDfgValue& value) {
        return value.kind == GlobalDfgValueKind::phi;
    });
    ASSERT_NE(phi, graph.values.end());
    EXPECT_EQ(phi->inputs.size(), 2U);
    EXPECT_EQ(phi->phi_incoming_edges.size(), 2U);
    EXPECT_EQ(phi->phi_incoming_edges[0], merge.predecessors[0]);
    EXPECT_EQ(phi->phi_incoming_edges[1], merge.predecessors[1]);
    EXPECT_EQ(phi->inputs[0], phi->inputs[1]);
    EXPECT_NE(find_value(graph, GlobalDfgValueKind::local_entry, rcx), nullptr);
    static_cast<void>(code_space);
}

/// Verifies Lengauer-Tarjan dominators, terminating-path post-dominators, frontiers, and edge-specific control dependence.
/// The diamond's two arm blocks must be controlled by different branch edges and join at one immediate post-dominator.
TEST(GlobalDfgLocalGraph, DominanceAndControlDependenceDescribeDiamond) {
    constexpr std::uint64_t entry = 0x2100U;
    const auto condition = storage("register", 0x80U, 1U);
    auto input = function_input(
        "cfg_dominance_diamond", "ram", entry,
        {one_operation_instruction("cfg_dominance_diamond", "ram", entry,
                                   operation(PcodeOpcode::cbranch, std::nullopt,
                                             {storage("const", entry + 2U), condition}),
                                   conditional_flow("ram", entry + 2U)),
         one_operation_instruction("cfg_dominance_diamond", "ram", entry + 1U,
                                   operation(PcodeOpcode::branch, std::nullopt,
                                             {storage("const", entry + 3U)}),
                                   branch_flow("ram", entry + 3U)),
         one_operation_instruction("cfg_dominance_diamond", "ram", entry + 2U,
                                   operation(PcodeOpcode::branch, std::nullopt,
                                             {storage("const", entry + 3U)}),
                                   branch_flow("ram", entry + 3U)),
         one_operation_instruction("cfg_dominance_diamond", "ram", entry + 3U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    const auto graph = service.build_function(input);
    ASSERT_TRUE(graph);
    ASSERT_EQ((*graph)->blocks.size(), 4U);
    EXPECT_TRUE((*graph)->dominance_complete);
    EXPECT_TRUE((*graph)->post_dominance_complete);

    /// Finds the unique block that owns one decoded instruction address in this diamond fixture.
    /// @param address_offset Instruction offset whose block identity is needed for tree assertions.
    /// @return Stable local block ID, or zero when the CFG omitted that instruction.
    const auto block_at = [&](std::uint64_t address_offset) {
        const auto block = std::ranges::find_if((*graph)->blocks, [&](const auto& candidate) {
            return std::ranges::any_of(candidate.instructions, [&](const Address& address) {
                return address.offset == address_offset;
            });
        });
        return block == (*graph)->blocks.end() ? GlobalDfgId{} : block->id;
    };
    const auto branch_block = block_at(entry);
    const auto fallthrough_block = block_at(entry + 1U);
    const auto taken_block = block_at(entry + 2U);
    const auto join_block = block_at(entry + 3U);
    ASSERT_NE(branch_block, 0U);
    ASSERT_NE(fallthrough_block, 0U);
    ASSERT_NE(taken_block, 0U);
    ASSERT_NE(join_block, 0U);
    EXPECT_EQ((*graph)->immediate_dominators.at(fallthrough_block), branch_block);
    EXPECT_EQ((*graph)->immediate_dominators.at(taken_block), branch_block);
    EXPECT_EQ((*graph)->immediate_dominators.at(join_block), branch_block);
    EXPECT_EQ((*graph)->immediate_post_dominators.at(branch_block), join_block);
    EXPECT_EQ((*graph)->immediate_post_dominators.at(fallthrough_block), join_block);
    EXPECT_EQ((*graph)->immediate_post_dominators.at(taken_block), join_block);

    for (const auto arm : {fallthrough_block, taken_block}) {
        const auto frontier = (*graph)->dominance_frontiers.find(arm);
        ASSERT_NE(frontier, (*graph)->dominance_frontiers.end());
        EXPECT_TRUE(std::ranges::contains(frontier->second, join_block));
        const auto dependencies = (*graph)->control_dependencies.find(arm);
        ASSERT_NE(dependencies, (*graph)->control_dependencies.end());
        EXPECT_TRUE(std::ranges::any_of(dependencies->second, [&](const auto& dependency) {
            return dependency.controller_block == branch_block && dependency.complete &&
                   dependency.guard_expression != "true";
        }));
    }
}

/// Verifies graph and target revisions reject stale client references after immutable snapshot publication.
/// The old graph handle remains readable, but service queries must never reinterpret its local IDs in a new graph.
TEST(GlobalDfgContracts, StaleGraphAndTargetReferencesAreRejected) {
    constexpr std::uint64_t entry = 0x2180U;
    const auto rcx = storage("register", 0x08U, 8U);
    auto input = function_input(
        "revision_pinned_query", "ram", entry,
        {one_operation_instruction("revision_pinned_query", "ram", entry,
                                   operation(PcodeOpcode::copy, rcx, {storage("const", 7U, 8U)})),
         one_operation_instruction("revision_pinned_query", "ram", entry + 1U,
                                   operation(PcodeOpcode::call, std::nullopt, {storage("const", 0x9900U)}),
                                   FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, 0x9900U},
                                            std::nullopt, true, false}),
         one_operation_instruction("revision_pinned_query", "ram", entry + 2U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    const auto first = service.build_function(input);
    ASSERT_TRUE(first);
    const auto& original = **first;
    const auto selected = original.operations.back();
    const auto call = original.call_boundaries.front();
    const GlobalDfgProgramPoint original_point{selected.id, GlobalDfgPointPosition::before,
                                               original.graph_version};
    const auto initial = service.resolve_value_at(input.function.key, original_point,
                                                  GlobalDfgLocation{rcx, false, {}});
    ASSERT_TRUE(initial);
    EXPECT_EQ(initial->graph_version, original.graph_version);
    EXPECT_GT(initial->target_snapshot_version, 0U);

    GlobalDfgQueryPolicy target_pinned;
    target_pinned.expected_target_snapshot_version = initial->target_snapshot_version;
    ASSERT_TRUE(service.update_call_targets(call.id, {}, true));
    const auto stale_target = service.resolve_value_at(
        input.function.key, original_point, GlobalDfgLocation{rcx, false, {}}, target_pinned);
    ASSERT_FALSE(stale_target);
    EXPECT_NE(stale_target.error().message.find("stale target snapshot"), std::string::npos);

    input.body_revision = 2U;
    input.instructions[0].pcode.operations.front().inputs.front() = storage("const", 9U, 8U);
    const auto replacement = service.build_function(input);
    ASSERT_TRUE(replacement);
    EXPECT_NE((*replacement)->graph_version, original.graph_version);
    const auto stale_graph = service.get_local_graph(input.function.key, original.graph_version);
    ASSERT_FALSE(stale_graph);
    EXPECT_NE(stale_graph.error().message.find("stale graph revision"), std::string::npos);
    const auto stale_point = service.resolve_value_at(input.function.key, original_point,
                                                      GlobalDfgLocation{rcx, false, {}});
    ASSERT_FALSE(stale_point);
    EXPECT_NE(stale_point.error().message.find("stale graph revision"), std::string::npos);
    const auto stale_summary = service.local_may_read_input(input.function.key, rcx, original.graph_version);
    ASSERT_FALSE(stale_summary);
    EXPECT_NE(stale_summary.error().message.find("stale graph revision"), std::string::npos);
    const auto stale_call = service.update_call_targets(call.id, {}, true);
    ASSERT_FALSE(stale_call);
}

/// Verifies conflicting recovered names and signatures do not participate in canonical graph construction.
/// Both providers describe identical machine facts; the comparison protects the service's type-independent boundary.
TEST(GlobalDfgLocalGraph, TypeMetadataDoesNotChangeMachineGraph) {
    const auto rcx = storage("register", 0x08U);
    const auto rax = storage("register", 0x00U);
    auto first = function_input(
        "metadata_independent", "ram", 0x2800U,
        {one_operation_instruction("metadata_independent", "ram", 0x2800U,
                                   operation(PcodeOpcode::copy, rax, {rcx})),
         one_operation_instruction("metadata_independent", "ram", 0x2801U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}),
                                   return_flow())});
    auto second = first;
    first.function.name = "vehicle_transform";
    first.function.signature.emplace();
    first.function.signature->return_type = DataTypeId{"vehicle_pointer"};
    first.function.signature->return_storage.push_back(rax);
    first.function.signature->parameters.push_back(
        FunctionParameter{"vehicle", DataTypeId{"Vehicle"}, {rcx}, 0U, true, {}, "parameter-0"});
    second.function.name = "pedestrian_transform";
    second.function.signature.emplace();
    second.function.signature->return_type = DataTypeId{"integer"};
    second.function.signature->return_storage.push_back(storage("register", 0x10U));
    second.function.signature->parameters.push_back(
        FunctionParameter{"pedestrian", DataTypeId{"Pedestrian"}, {storage("register", 0x18U)}, 0U, false, {},
                          "parameter-0"});
    GlobalDataFlowService first_service;
    GlobalDataFlowService second_service;
    const auto first_graph = first_service.build_function(first);
    const auto second_graph = second_service.build_function(second);
    ASSERT_TRUE(first_graph);
    ASSERT_TRUE(second_graph);
    ASSERT_EQ((*first_graph)->operations.size(), (*second_graph)->operations.size());
    ASSERT_EQ((*first_graph)->values.size(), (*second_graph)->values.size());
    ASSERT_EQ((*first_graph)->cfg_edges.size(), (*second_graph)->cfg_edges.size());
    for (std::size_t index = 0; index < (*first_graph)->operations.size(); ++index) {
        EXPECT_EQ((*first_graph)->operations[index].id, (*second_graph)->operations[index].id);
        EXPECT_EQ((*first_graph)->operations[index].low_pcode, (*second_graph)->operations[index].low_pcode);
        EXPECT_EQ((*first_graph)->operations[index].inputs, (*second_graph)->operations[index].inputs);
        EXPECT_EQ((*first_graph)->operations[index].output, (*second_graph)->operations[index].output);
    }
    for (std::size_t index = 0; index < (*first_graph)->values.size(); ++index) {
        EXPECT_EQ((*first_graph)->values[index].id, (*second_graph)->values[index].id);
        EXPECT_EQ((*first_graph)->values[index].kind, (*second_graph)->values[index].kind);
        EXPECT_EQ((*first_graph)->values[index].storage, (*second_graph)->values[index].storage);
        EXPECT_EQ((*first_graph)->values[index].inputs, (*second_graph)->values[index].inputs);
    }
}

/// Verifies a BRANCHIND without recovered targets marks CFG and local guards incomplete.
/// This keeps path reasoning conservative when the instruction provider lacks a jump-table solution.
TEST(GlobalDfgLocalGraph, UnknownIndirectBranchKeepsGuardIncomplete) {
    const auto target = storage("register", 0x40U);
    FlowInfo indirect_flow;
    indirect_flow.kind = FlowKind::indirect_branch;
    indirect_flow.has_fallthrough = false;
    indirect_flow.terminal = true;
    auto input = function_input(
        "unknown_indirect_branch", "ram", 0x2900U,
        {one_operation_instruction("unknown_indirect_branch", "ram", 0x2900U,
                                   operation(PcodeOpcode::branch_ind, std::nullopt, {target}), indirect_flow),
         one_operation_instruction("unknown_indirect_branch", "ram", 0x2901U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    const auto built = service.build_function(input);
    ASSERT_TRUE(built);
    EXPECT_TRUE((*built)->cfg_incomplete);
    EXPECT_TRUE((*built)->has_unmodeled_control_flow);
    EXPECT_TRUE(std::ranges::any_of((*built)->cfg_edges, [](const auto& edge) {
        return !edge.destination && edge.predicate == GlobalDfgEdgePredicate::unknown;
    }));
    const auto branch = std::ranges::find_if((*built)->operations, [](const auto& operation) {
        return operation.low_pcode.opcode == PcodeOpcode::branch_ind;
    });
    ASSERT_NE(branch, (*built)->operations.end());
    const auto guard = service.get_local_guard(input.function.key, branch->id);
    ASSERT_TRUE(guard);
    EXPECT_FALSE(guard->complete);
    EXPECT_NE(guard->precision, GlobalDfgGuardPrecision::exact_under_cfg);
    ASSERT_TRUE(guard->typed_alternatives);
    EXPECT_FALSE(guard->typed_alternatives_complete)
        << "The typed route set must separately report that an unresolved indirect edge may add paths.";
    EXPECT_TRUE(std::ranges::any_of(*guard->typed_alternatives, [](const auto& alternative) {
        return !alternative.complete;
    })) << "The typed view must carry the unresolved indirect edge as an explicit path frontier.";
}

/// Verifies an unresolved terminal BRANCHIND exposes a tail-call boundary to external target analysis.
/// This keeps indirect JMP resolution address-based while preserving an explicit remainder until its candidate set
/// is exhaustive and the target graph is present.
TEST(GlobalDfgCallBoundary, ExternalAddressTargetsIndirectTailJump) {
    constexpr std::uint64_t caller_entry = 0x2950U;
    constexpr std::uint64_t callee_entry = 0x2960U;
    const auto rcx = storage("register", 0x08U, 8U);
    const auto rax = storage("register", 0x00U, 8U);
    const auto target_pointer = storage("register", 0x40U, 8U);
    FlowInfo unresolved_jump;
    unresolved_jump.kind = FlowKind::indirect_branch;
    unresolved_jump.has_fallthrough = false;
    unresolved_jump.terminal = true;
    auto caller = function_input(
        "indirect_tail_dispatch", "ram", caller_entry,
        {one_operation_instruction("indirect_tail_dispatch", "ram", caller_entry,
                                   operation(PcodeOpcode::branch_ind, std::nullopt, {target_pointer}),
                                   unresolved_jump)});
    auto callee = function_input(
        "indirect_tail_target", "ram", callee_entry,
        {one_operation_instruction("indirect_tail_target", "ram", callee_entry,
                                   operation(PcodeOpcode::int_add, rax, {rcx, storage("const", 1U, 8U)})),
         one_operation_instruction("indirect_tail_target", "ram", callee_entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});

    GlobalDataFlowService service;
    const auto caller_graph = service.build_function(caller);
    ASSERT_TRUE(caller_graph);
    ASSERT_EQ((*caller_graph)->call_boundaries.size(), 1U)
        << "A terminal BRANCHIND without recovered local successors must remain externally resolvable.";
    const auto& tail_call = (*caller_graph)->call_boundaries.front();
    EXPECT_EQ(tail_call.kind, GlobalDfgCallKind::tail);
    ASSERT_TRUE(service.build_function(callee));

    const Address call_address{AddressSpaceId{"ram"}, caller_entry};
    const auto update = service.update_call_targets_at(caller.function.key, call_address,
                                                       {Address{AddressSpaceId{"ram"}, callee_entry}}, false);
    ASSERT_TRUE(update);
    const auto targets = service.get_call_targets(tail_call.id);
    ASSERT_TRUE(targets);
    EXPECT_FALSE(targets->residual_unknown);
    ASSERT_EQ(targets->functions.size(), 1U);
    EXPECT_EQ(targets->functions.front(), callee.function.key);

    const auto tail_result = service.resolve_call_output(tail_call.id, GlobalDfgLocation{rax, false, {}});
    ASSERT_TRUE(tail_result);
    EXPECT_FALSE(tail_result->has_unresolved_remainder);
    ASSERT_EQ(tail_result->alternatives.size(), 1U);
    EXPECT_EQ(tail_result->alternatives.front().value.function, callee.function.key);
}

/// Verifies a fully recovered indirect jump table retains each case edge, predicate, and default guard.
/// Explicit provider successors avoid collapsing the switch to one unknown BRANCHIND exit.
TEST(GlobalDfgLocalGraph, RecoveredSwitchEdgesPreserveCaseGuards) {
    constexpr std::uint64_t entry = 0x2300U;
    const auto accumulator = storage("register", 0U, 4U);
    FlowInfo dispatch;
    dispatch.kind = FlowKind::indirect_branch;
    dispatch.has_fallthrough = false;
    dispatch.terminal = true;
    auto input = function_input(
        "recovered_switch", "ram", entry,
        {one_operation_instruction("recovered_switch", "ram", entry,
                                   operation(PcodeOpcode::branch_ind, std::nullopt,
                                             {storage("unique", 0x20U)}), dispatch),
         one_operation_instruction("recovered_switch", "ram", entry + 1U,
                                   operation(PcodeOpcode::copy, accumulator, {storage("const", 1U, 4U)})),
         one_operation_instruction("recovered_switch", "ram", entry + 2U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow()),
         one_operation_instruction("recovered_switch", "ram", entry + 3U,
                                   operation(PcodeOpcode::copy, accumulator, {storage("const", 2U, 4U)})),
         one_operation_instruction("recovered_switch", "ram", entry + 4U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow()),
         one_operation_instruction("recovered_switch", "ram", entry + 5U,
                                   operation(PcodeOpcode::copy, accumulator, {storage("const", 0U, 4U)})),
         one_operation_instruction("recovered_switch", "ram", entry + 6U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    input.explicit_successors = {
        GlobalDfgControlSuccessor{Address{AddressSpaceId{"ram"}, entry},
                                  Address{AddressSpaceId{"ram"}, entry + 1U},
                                  GlobalDfgEdgePredicate::switch_case, 1U,
                                  "register:144:4 == const:1:4"},
        GlobalDfgControlSuccessor{Address{AddressSpaceId{"ram"}, entry},
                                  Address{AddressSpaceId{"ram"}, entry + 3U},
                                  GlobalDfgEdgePredicate::switch_case, 2U,
                                  "register:144:4 == const:2:4"},
        GlobalDfgControlSuccessor{Address{AddressSpaceId{"ram"}, entry},
                                  Address{AddressSpaceId{"ram"}, entry + 5U},
                                  GlobalDfgEdgePredicate::switch_default, {},
                                  "register:144:4 != const:1:4 && register:144:4 != const:2:4"}};
    GlobalDataFlowService service;
    const auto graph = service.build_function(input);
    ASSERT_TRUE(graph);
    EXPECT_FALSE((*graph)->cfg_incomplete);
    ASSERT_EQ((*graph)->cfg_edges.size(), 4U);
    const auto case_one = std::ranges::find((*graph)->cfg_edges, 1U, &GlobalDfgCfgEdge::case_value);
    const auto case_two = std::ranges::find((*graph)->cfg_edges, 2U, &GlobalDfgCfgEdge::case_value);
    ASSERT_NE(case_one, (*graph)->cfg_edges.end());
    ASSERT_NE(case_two, (*graph)->cfg_edges.end());
    EXPECT_EQ(case_one->predicate, GlobalDfgEdgePredicate::switch_case);
    EXPECT_EQ(case_two->predicate, GlobalDfgEdgePredicate::switch_case);
    EXPECT_NE(case_one->destination, case_two->destination);
    const auto default_edge = std::ranges::find((*graph)->cfg_edges, GlobalDfgEdgePredicate::switch_default,
                                                &GlobalDfgCfgEdge::predicate);
    ASSERT_NE(default_edge, (*graph)->cfg_edges.end());
    EXPECT_NE(default_edge->guard_expression, "unknown");
}

/// Verifies a branch guard names the comparison value that actually reaches its condition operand.
/// Reusing one unique varnode for two comparisons exposes scans that select the first matching storage definition.
TEST(GlobalDfgLocalGraph, ReusedConditionStorageUsesTheReachingComparison) {
    constexpr std::uint64_t entry = 0x2400U;
    const auto flag = storage("unique", 0x30U, 1U);
    const auto negated_flag = storage("unique", 0x31U, 1U);
    const auto rdx = storage("register", 0x08U);
    const auto rcx = storage("register", 0x10U);
    auto input = function_input(
        "reused_condition", "ram", entry,
        {one_operation_instruction("reused_condition", "ram", entry,
                                   operation(PcodeOpcode::int_equal, flag, {rdx, storage("const", 1U)})),
         one_operation_instruction("reused_condition", "ram", entry + 1U,
                                   operation(PcodeOpcode::int_equal, flag, {rcx, storage("const", 2U)})),
         instruction("reused_condition", Address{AddressSpaceId{"ram"}, entry + 2U},
                     {operation(PcodeOpcode::bool_negate, negated_flag, {flag}),
                      operation(PcodeOpcode::cbranch, std::nullopt,
                                {storage("const", entry + 4U), negated_flag})},
                                   conditional_flow("ram", entry + 4U)),
         one_operation_instruction("reused_condition", "ram", entry + 3U,
                                   operation(PcodeOpcode::copy, storage("register", 0U),
                                             {storage("const", 0U)})),
         one_operation_instruction("reused_condition", "ram", entry + 4U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    const auto graph = service.build_function(input);
    ASSERT_TRUE(graph);
    const auto taken = std::ranges::find((*graph)->cfg_edges, GlobalDfgEdgePredicate::branch_taken,
                                         &GlobalDfgCfgEdge::predicate);
    ASSERT_NE(taken, (*graph)->cfg_edges.end());
    EXPECT_NE(taken->guard_expression.find("register:16:8 != const:2:8"), std::string::npos);
    EXPECT_EQ(taken->guard_expression.find("register:8:8 == const:1:8"), std::string::npos);

    const auto branch = std::ranges::find_if((*graph)->operations, [&](const GlobalDfgOperation& candidate) {
        return candidate.instruction_address.offset == entry + 2U &&
               candidate.low_pcode.opcode == PcodeOpcode::cbranch;
    });
    ASSERT_NE(branch, (*graph)->operations.end());
    ASSERT_EQ(branch->inputs.size(), 2U);
    ASSERT_TRUE(taken->typed_predicate);
    ASSERT_TRUE(taken->typed_predicate->comparison_operation);
    const auto comparison = std::ranges::find((*graph)->operations,
                                               *taken->typed_predicate->comparison_operation,
                                               &GlobalDfgOperation::id);
    ASSERT_NE(comparison, (*graph)->operations.end());
    ASSERT_EQ(comparison->inputs.size(), 2U);
    EXPECT_EQ(taken->typed_predicate->predicate, GlobalDfgPredicateOperator::not_equal)
        << "BOOL_NEGATE changes the effective comparison without replacing its original SSA operands.";
    EXPECT_EQ(taken->typed_predicate->branch_condition_value, branch->inputs[1]);
    EXPECT_EQ(taken->typed_predicate->comparison_operation, comparison->id);
    EXPECT_EQ(taken->typed_predicate->left_value, comparison->inputs[0]);
    EXPECT_EQ(taken->typed_predicate->right_value, comparison->inputs[1]);
    EXPECT_EQ(taken->typed_predicate->left_width_bits, 64U);
    EXPECT_EQ(taken->typed_predicate->right_width_bits, 64U);

    const auto not_taken = std::ranges::find_if((*graph)->cfg_edges, [&](const GlobalDfgCfgEdge& edge) {
        return edge.source == branch->parent_block && edge.predicate == GlobalDfgEdgePredicate::branch_not_taken;
    });
    ASSERT_NE(not_taken, (*graph)->cfg_edges.end());
    ASSERT_TRUE(not_taken->typed_predicate);
    EXPECT_EQ(not_taken->typed_predicate->predicate, GlobalDfgPredicateOperator::equal)
        << "The fallthrough route has the complement of the same reaching SSA comparison.";
    EXPECT_EQ(not_taken->typed_predicate->comparison_operation, comparison->id);
    EXPECT_EQ(not_taken->typed_predicate->left_value, comparison->inputs[0]);
    EXPECT_EQ(not_taken->typed_predicate->right_value, comparison->inputs[1]);

    // The query API exposes one conjunction per CFG path, with edge identity retained so callers need no text parser.
    const auto guarded_target = std::ranges::find_if((*graph)->operations, [&](const GlobalDfgOperation& candidate) {
        return candidate.instruction_address.offset == entry + 4U &&
               candidate.low_pcode.opcode == PcodeOpcode::return_op;
    });
    ASSERT_NE(guarded_target, (*graph)->operations.end());
    const auto target_guard = service.get_local_guard(input.function.key, guarded_target->id);
    ASSERT_TRUE(target_guard);
    ASSERT_TRUE(target_guard->typed_alternatives);
    EXPECT_TRUE(target_guard->typed_alternatives_complete)
        << "Both entry-rooted routes are represented even though their edge predicates differ.";
    ASSERT_EQ(target_guard->typed_alternatives->size(), 2U)
        << "The target block is reached both directly and through the fallthrough block; these are OR alternatives.";
    EXPECT_TRUE(std::ranges::all_of(*target_guard->typed_alternatives, [](const auto& alternative) {
        return alternative.complete && alternative.atoms.size() == 1U;
    }));
    const auto target_taken_alternative = std::ranges::find_if(
        *target_guard->typed_alternatives, [&](const auto& alternative) {
            return !alternative.atoms.empty() && alternative.atoms.front().controlling_edge == taken->id;
        });
    ASSERT_NE(target_taken_alternative, target_guard->typed_alternatives->end());
    EXPECT_EQ(target_taken_alternative->atoms.front().predicate.predicate,
              GlobalDfgPredicateOperator::not_equal);
    const auto target_fallthrough_alternative = std::ranges::find_if(
        *target_guard->typed_alternatives, [&](const auto& alternative) {
            return !alternative.atoms.empty() && alternative.atoms.front().controlling_edge == not_taken->id;
        });
    ASSERT_NE(target_fallthrough_alternative, target_guard->typed_alternatives->end());
    EXPECT_EQ(target_fallthrough_alternative->atoms.front().predicate.predicate,
              GlobalDfgPredicateOperator::equal);

    const auto guarded_fallthrough = std::ranges::find_if((*graph)->operations, [&](const GlobalDfgOperation& candidate) {
        return candidate.instruction_address.offset == entry + 3U &&
               candidate.low_pcode.opcode == PcodeOpcode::copy;
    });
    ASSERT_NE(guarded_fallthrough, (*graph)->operations.end());
    const auto fallthrough_guard = service.get_local_guard(input.function.key, guarded_fallthrough->id);
    ASSERT_TRUE(fallthrough_guard);
    ASSERT_TRUE(fallthrough_guard->typed_alternatives);
    ASSERT_EQ(fallthrough_guard->typed_alternatives->size(), 1U);
    ASSERT_EQ(fallthrough_guard->typed_alternatives->front().atoms.size(), 1U);
    EXPECT_EQ(fallthrough_guard->typed_alternatives->front().atoms.front().predicate.predicate,
              GlobalDfgPredicateOperator::equal);
    EXPECT_EQ(fallthrough_guard->typed_alternatives->front().atoms.front().controlling_edge, not_taken->id);
}

/// Verifies a branch fed by a PHI names the merged SSA predicate instead of a storage label with reused definitions.
/// This preserves which value the branch consumes when the same register is assigned independently on both arms.
TEST(GlobalDfgLocalGraph, PhiConditionGuardNamesTheMergedSsaValue) {
    constexpr std::uint64_t entry = 0x2440U;
    const auto condition = storage("register", 0x90U, 1U);
    auto input = function_input(
        "phi_condition_guard", "ram", entry,
        {one_operation_instruction("phi_condition_guard", "ram", entry,
                                   operation(PcodeOpcode::cbranch, std::nullopt,
                                             {storage("const", entry + 3U), condition}),
                                   conditional_flow("ram", entry + 3U)),
         one_operation_instruction("phi_condition_guard", "ram", entry + 1U,
                                   operation(PcodeOpcode::copy, condition, {storage("const", 1U, 1U)})),
         one_operation_instruction("phi_condition_guard", "ram", entry + 2U,
                                   operation(PcodeOpcode::branch, std::nullopt,
                                             {storage("const", entry + 4U)}),
                                   branch_flow("ram", entry + 4U)),
         one_operation_instruction("phi_condition_guard", "ram", entry + 3U,
                                   operation(PcodeOpcode::copy, condition, {storage("const", 0U, 1U)})),
         one_operation_instruction("phi_condition_guard", "ram", entry + 4U,
                                   operation(PcodeOpcode::cbranch, std::nullopt,
                                             {storage("const", entry + 6U), condition}),
                                   conditional_flow("ram", entry + 6U)),
         one_operation_instruction("phi_condition_guard", "ram", entry + 5U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow()),
         one_operation_instruction("phi_condition_guard", "ram", entry + 6U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    const auto graph = service.build_function(input);
    ASSERT_TRUE(graph);
    const auto branch = std::ranges::find_if((*graph)->operations, [&](const GlobalDfgOperation& operation) {
        return operation.instruction_address.offset == entry + 4U &&
               operation.low_pcode.opcode == PcodeOpcode::cbranch;
    });
    ASSERT_NE(branch, (*graph)->operations.end());
    ASSERT_EQ(branch->inputs.size(), 2U);
    const auto condition_value = std::ranges::find((*graph)->values, branch->inputs[1], &GlobalDfgValue::id);
    ASSERT_NE(condition_value, (*graph)->values.end());
    ASSERT_EQ(condition_value->kind, GlobalDfgValueKind::phi);
    const auto taken = std::ranges::find_if((*graph)->cfg_edges, [&](const GlobalDfgCfgEdge& edge) {
        return edge.source == branch->parent_block && edge.predicate == GlobalDfgEdgePredicate::branch_taken;
    });
    ASSERT_NE(taken, (*graph)->cfg_edges.end());
    EXPECT_EQ(taken->guard_expression, "value:v" + std::to_string(condition_value->id) + " != 0");
}

/// Verifies recursive single-predecessor cycle placeholders are sealed with exact incoming edge slots.
/// The only RCX read is in the loop body, so SSA resolution first enters the loop through its single predecessor.
TEST(GlobalDfgLocalGraph, SinglePredecessorCyclePhisAreSealed) {
    constexpr std::uint64_t entry = 0x2480U;
    const auto rcx = storage("register", 0x10U);
    const auto rax = storage("register", 0U);
    const auto rdx = storage("register", 0x08U);
    auto input = function_input(
        "cycle_placeholder", "ram", entry,
        {one_operation_instruction("cycle_placeholder", "ram", entry,
                                   operation(PcodeOpcode::cbranch, std::nullopt,
                                             {storage("const", entry + 3U), storage("register", 0x90U, 1U)}),
                                   conditional_flow("ram", entry + 3U)),
         instruction("cycle_placeholder", Address{AddressSpaceId{"ram"}, entry + 1U},
                     {operation(PcodeOpcode::copy, rax, {storage("const", 0U)}),
                      operation(PcodeOpcode::branch, std::nullopt, {storage("const", entry + 2U)})},
                     branch_flow("ram", entry + 2U)),
         instruction("cycle_placeholder", Address{AddressSpaceId{"ram"}, entry + 2U},
                     {operation(PcodeOpcode::copy, rdx, {rcx}),
                      operation(PcodeOpcode::branch, std::nullopt, {storage("const", entry + 1U)})},
                     branch_flow("ram", entry + 1U)),
         one_operation_instruction("cycle_placeholder", "ram", entry + 3U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    const auto graph = service.build_function(input);
    ASSERT_TRUE(graph);
    const auto phi_count = std::ranges::count_if((*graph)->values, [](const GlobalDfgValue& value) {
        return value.kind == GlobalDfgValueKind::phi;
    });
    ASSERT_GT(phi_count, 0);
    for (const auto& value : (*graph)->values) {
        if (value.kind != GlobalDfgValueKind::phi)
            continue;
        ASSERT_FALSE(value.inputs.empty()) << "PHI value " << value.id << " was left unsealed";
        ASSERT_EQ(value.inputs.size(), value.phi_incoming_edges.size());
        std::optional<GlobalDfgId> destination;
        for (const auto edge_id : value.phi_incoming_edges) {
            const auto edge = std::ranges::find((*graph)->cfg_edges, edge_id, &GlobalDfgCfgEdge::id);
            ASSERT_NE(edge, (*graph)->cfg_edges.end());
            ASSERT_TRUE(edge->destination);
            if (destination)
                EXPECT_EQ(*edge->destination, *destination);
            else
                destination = edge->destination;
        }
        ASSERT_TRUE(destination);
        const auto block = std::ranges::find((*graph)->blocks, *destination, &GlobalDfgBlock::id);
        ASSERT_NE(block, (*graph)->blocks.end());
        EXPECT_EQ(value.inputs.size(), block->predecessors.size());
    }
}

/// Verifies unsupported relative branches within one machine instruction cannot look complete or become calls.
/// Until operation-level blocks exist, the graph must advertise the lost control-flow precision explicitly.
TEST(GlobalDfgLocalGraph, IntraInstructionRelativeBranchesRemainExplicitlyIncomplete) {
    constexpr std::uint64_t entry = 0x24c0U;
    const auto rcx = storage("register", 0x10U);
    const auto rax = storage("register", 0U);
    auto input = function_input(
        "intra_instruction_branch", "ram", entry,
        {instruction("intra_instruction_branch", Address{AddressSpaceId{"ram"}, entry},
                     {operation(PcodeOpcode::cbranch, std::nullopt,
                               {storage("const", 3U), storage("register", 0x90U, 1U)}),
                      operation(PcodeOpcode::copy, rcx, {storage("const", 1U)}),
                      operation(PcodeOpcode::branch, std::nullopt, {storage("const", 2U)}),
                      operation(PcodeOpcode::copy, rcx, {storage("const", 2U)}),
                      operation(PcodeOpcode::copy, rax, {rcx})}),
         one_operation_instruction("intra_instruction_branch", "ram", entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    const auto graph = service.build_function(input);
    ASSERT_TRUE(graph);
    EXPECT_TRUE((*graph)->cfg_incomplete);
    EXPECT_TRUE((*graph)->has_unmodeled_control_flow);
    EXPECT_TRUE((*graph)->call_boundaries.empty());
    const auto field_use = std::ranges::find_if((*graph)->operations, [&](const GlobalDfgOperation& operation) {
        return operation.low_pcode.output == std::optional<StorageLocation>{rax};
    });
    ASSERT_NE(field_use, (*graph)->operations.end());
    const auto state = service.resolve_value_at(
        input.function.key, GlobalDfgProgramPoint{field_use->id, GlobalDfgPointPosition::before},
        GlobalDfgLocation{rcx, false, {}});
    ASSERT_TRUE(state);
    EXPECT_TRUE(state->has_unresolved_remainder);
    const auto slice = service.backward_slice(GlobalDfgSliceOrigin{input.function.key, field_use->id, true});
    EXPECT_TRUE(slice.incomplete);
    EXPECT_EQ(slice.incomplete_reason, "unmodeled_local_control_flow");
}

/// Verifies a terminal Low P-code branch without a decoded machine destination is not mistaken for a complete exit.
/// The final P-code ordinal can still branch to another operation, so an absent provider target is an explicit gap.
TEST(GlobalDfgLocalGraph, TerminalRelativeBranchWithoutDecodedTargetIsIncomplete) {
    constexpr std::uint64_t entry = 0x24e0U;
    auto input = function_input(
        "terminal_relative_branch", "ram", entry,
        {instruction("terminal_relative_branch", Address{AddressSpaceId{"ram"}, entry},
                     {operation(PcodeOpcode::copy, storage("register", 0U), {storage("const", 1U)}),
                      operation(PcodeOpcode::branch, std::nullopt, {storage("const", 0U)})}),
         one_operation_instruction("terminal_relative_branch", "ram", entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    const auto graph = service.build_function(input);
    ASSERT_TRUE(graph);
    EXPECT_TRUE((*graph)->cfg_incomplete);
    EXPECT_TRUE((*graph)->has_unmodeled_control_flow);
    EXPECT_TRUE((*graph)->call_boundaries.empty());
}

/// Verifies a partially recovered jump table keeps known cases and marks an unenumerated target path incomplete.
/// A known case guard stays useful, but the service does not treat it as a complete local path fact.
TEST(GlobalDfgLocalGraph, IncompleteJumpTableGuardRetainsResidualUnknown) {
    constexpr std::uint64_t entry = 0x2380U;
    FlowInfo dispatch;
    dispatch.kind = FlowKind::indirect_branch;
    dispatch.has_fallthrough = false;
    dispatch.terminal = true;
    auto input = function_input(
        "partial_jump_table", "ram", entry,
        {one_operation_instruction("partial_jump_table", "ram", entry,
                                   operation(PcodeOpcode::branch_ind, std::nullopt,
                                             {storage("unique", 0x20U)}), dispatch),
         one_operation_instruction("partial_jump_table", "ram", entry + 1U,
                                   operation(PcodeOpcode::copy, storage("register", 0U),
                                             {storage("const", 1U)})),
         one_operation_instruction("partial_jump_table", "ram", entry + 2U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    input.cfg_successors_complete = false;
    input.explicit_successors = {
        GlobalDfgControlSuccessor{Address{AddressSpaceId{"ram"}, entry},
                                  Address{AddressSpaceId{"ram"}, entry + 1U},
                                  GlobalDfgEdgePredicate::switch_case, 1U,
                                  "register:144:4 == const:1:4"},
        GlobalDfgControlSuccessor{Address{AddressSpaceId{"ram"}, entry}, {},
                                  GlobalDfgEdgePredicate::unknown, {}, "unknown_jump_table_target"}};
    GlobalDataFlowService service;
    const auto graph = service.build_function(input);
    ASSERT_TRUE(graph);
    EXPECT_TRUE((*graph)->cfg_incomplete);
    EXPECT_TRUE((*graph)->has_unmodeled_control_flow);
    const auto guarded_copy = std::ranges::find_if((*graph)->operations, [](const auto& operation) {
        return operation.low_pcode.opcode == PcodeOpcode::copy;
    });
    ASSERT_NE(guarded_copy, (*graph)->operations.end());
    const auto guard = service.get_local_guard(input.function.key, guarded_copy->id);
    ASSERT_TRUE(guard);
    EXPECT_FALSE(guard->complete);
}

/// Verifies a throwing call retains its normal return and typed exceptional handler as separate CFG routes.
/// The exception destination is machine/provider supplied, while its condition stays unknown; consumers may use the
/// handler route without mistaking it for ordinary fallthrough or inferring an exception type.
TEST(GlobalDfgLocalGraph, ExceptionalCallSuccessorIsTypedAndPreservesNormalContinuation) {
    telemetry::SpanCaptureScope spans;
    constexpr std::uint64_t entry = 0x23c0U;
    constexpr std::uint64_t handler = entry + 5U;
    FlowInfo call_flow;
    call_flow.kind = FlowKind::call;
    call_flow.target = Address{AddressSpaceId{"ram"}, 0x9000U};
    call_flow.has_fallthrough = true;
    auto input = function_input(
        "exceptional_call_routes", "ram", entry,
        {one_operation_instruction("exceptional_call_routes", "ram", entry,
                                   operation(PcodeOpcode::call, std::nullopt,
                                             {storage("const", 0x9000U, 8U)}), call_flow),
         one_operation_instruction("exceptional_call_routes", "ram", entry + 1U,
                                   operation(PcodeOpcode::copy, storage("register", 0x80U, 4U),
                                             {storage("const", 1U, 4U)})),
         one_operation_instruction("exceptional_call_routes", "ram", entry + 2U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U, 8U)}), return_flow()),
         one_operation_instruction("exceptional_call_routes", "ram", handler,
                                   operation(PcodeOpcode::copy, storage("register", 0x84U, 4U),
                                             {storage("const", 2U, 4U)})),
         one_operation_instruction("exceptional_call_routes", "ram", handler + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U, 8U)}), return_flow())});
    input.explicit_successors = {GlobalDfgControlSuccessor{
        Address{AddressSpaceId{"ram"}, entry}, Address{AddressSpaceId{"ram"}, handler},
        GlobalDfgEdgePredicate::unknown, std::nullopt, "unknown(exception_handler)",
        GlobalDfgControlTransferKind::exceptional}};

    GlobalDataFlowService service;
    const auto built = service.build_function(input);
    ASSERT_TRUE(built);
    /// Locates an instruction's containing block to compare exact successor edge destinations.
    /// @param address Instruction address in the graph's code address space.
    /// @return Matching block iterator, or the graph's end iterator when no block contains the address.
    const auto block_for = [&](std::uint64_t address) {
        return std::ranges::find_if((*built)->blocks, [&](const GlobalDfgBlock& block) {
            return std::ranges::find(block.instructions, Address{AddressSpaceId{"ram"}, address}) !=
                   block.instructions.end();
        });
    };
    const auto call_block = block_for(entry);
    const auto normal_block = block_for(entry + 1U);
    const auto handler_block = block_for(handler);
    ASSERT_NE(call_block, (*built)->blocks.end());
    ASSERT_NE(normal_block, (*built)->blocks.end());
    ASSERT_NE(handler_block, (*built)->blocks.end());
    const auto normal_edge = std::ranges::find_if((*built)->cfg_edges, [&](const GlobalDfgCfgEdge& edge) {
        return edge.source == call_block->id && edge.destination == normal_block->id;
    });
    const auto exceptional_edge = std::ranges::find_if((*built)->cfg_edges, [&](const GlobalDfgCfgEdge& edge) {
        return edge.source == call_block->id && edge.destination == handler_block->id;
    });
    ASSERT_NE(normal_edge, (*built)->cfg_edges.end());
    ASSERT_NE(exceptional_edge, (*built)->cfg_edges.end());
    EXPECT_EQ(normal_edge->transfer_kind, GlobalDfgControlTransferKind::normal);
    EXPECT_EQ(exceptional_edge->transfer_kind, GlobalDfgControlTransferKind::exceptional);
    EXPECT_NE(normal_edge->id, exceptional_edge->id)
        << "Normal and exceptional continuations retain distinct edge occurrences and incoming slots.";
    EXPECT_FALSE((*built)->cfg_incomplete)
        << "The provider supplied a concrete handler destination, so CFG shape is known even though the throw guard is not.";
    EXPECT_TRUE((*built)->has_unmodeled_control_flow)
        << "Unknown exception occurrence remains visible as incomplete control semantics.";
    const auto cfg_span = std::ranges::find(spans.spans(), "global_dfg.build_cfg",
                                             &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(cfg_span, spans.spans().end());
    const auto exceptional_edge_count = std::ranges::find(
        cfg_span->attributes, "recode.global_dfg.exceptional_control_edge_count", &telemetry::Field::key);
    ASSERT_NE(exceptional_edge_count, cfg_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(exceptional_edge_count->value));
    EXPECT_EQ(std::get<std::int64_t>(exceptional_edge_count->value), 1);

    const auto encoded = service.save_portable_snapshot();
    ASSERT_TRUE(encoded);
    EXPECT_NE(encoded->find("\"transferKind\":1"), std::string::npos)
        << "The typed exceptional transfer must survive the portable source snapshot.";
    GlobalDataFlowService restored;
    ASSERT_TRUE(restored.load_portable_snapshot(*encoded));
    const auto reloaded = restored.get_local_graph(input.function.key);
    ASSERT_TRUE(reloaded);
    EXPECT_TRUE(std::ranges::any_of((*reloaded)->cfg_edges, [](const GlobalDfgCfgEdge& edge) {
        return edge.transfer_kind == GlobalDfgControlTransferKind::exceptional;
    }));

    auto legacy_v3 = *encoded;
    const auto schema_v4 = legacy_v3.find("\"schemaVersion\":6");
    ASSERT_NE(schema_v4, std::string::npos);
    legacy_v3.replace(schema_v4, std::string{"\"schemaVersion\":6"}.size(), "\"schemaVersion\":3");
    const auto decoded_v3 = decode_global_dfg_snapshot(legacy_v3);
    ASSERT_TRUE(decoded_v3);
    EXPECT_EQ(decoded_v3->functions.front().explicit_successors.front().transfer_kind,
              GlobalDfgControlTransferKind::exceptional)
        << "Schema v3 must preserve its exceptional edge tag when schema v4 adds no-return routes.";

    auto legacy_v2 = *encoded;
    const auto schema_version = legacy_v2.find("\"schemaVersion\":6");
    ASSERT_NE(schema_version, std::string::npos);
    legacy_v2.replace(schema_version, std::string{"\"schemaVersion\":6"}.size(), "\"schemaVersion\":2");
    const auto typed_route = legacy_v2.find(",\"transferKind\":1");
    ASSERT_NE(typed_route, std::string::npos);
    legacy_v2.erase(typed_route, std::string{",\"transferKind\":1"}.size());
    const auto decoded_v2 = decode_global_dfg_snapshot(legacy_v2);
    ASSERT_TRUE(decoded_v2);
    ASSERT_EQ(decoded_v2->functions.front().explicit_successors.size(), 1U);
    EXPECT_EQ(decoded_v2->functions.front().explicit_successors.front().transfer_kind,
              GlobalDfgControlTransferKind::normal)
        << "Old snapshots have no transfer tag and must preserve their prior normal-route interpretation.";

    auto malformed = *encoded;
    const auto invalid_transfer = malformed.find("\"transferKind\":1");
    ASSERT_NE(invalid_transfer, std::string::npos);
    malformed.replace(invalid_transfer, std::string{"\"transferKind\":1"}.size(), "\"transferKind\":255");
    EXPECT_FALSE(decode_global_dfg_snapshot(malformed))
        << "An unsupported transfer value must not be coerced to a normal edge.";
}

/// Verifies a proven no-return call removes only normal return flow while retaining its explicit exception handler.
/// The test also reloads the portable inputs and checks that both edge contracts are rebuilt without conflation.
TEST(GlobalDfgLocalGraph, KnownNoReturnCallRetainsExceptionalHandlerWithoutNormalContinuation) {
    telemetry::SpanCaptureScope spans;
    constexpr std::uint64_t caller_entry = 0x23d0U;
    constexpr std::uint64_t handler_entry = caller_entry + 0x10U;
    constexpr std::uint64_t callee_entry = 0x90f0U;
    const Address expected_callee_address{AddressSpaceId{"ram"}, callee_entry};
    FlowInfo call_flow;
    call_flow.kind = FlowKind::call;
    call_flow.target = expected_callee_address;
    call_flow.has_fallthrough = true;

    auto caller = function_input(
        "noreturn_exception_caller", "ram", caller_entry,
        {one_operation_instruction("noreturn_exception_caller", "ram", caller_entry,
                                   operation(PcodeOpcode::call, std::nullopt,
                                             {storage("const", callee_entry, 8U)}), call_flow),
         one_operation_instruction("noreturn_exception_caller", "ram", caller_entry + 1U,
                                   operation(PcodeOpcode::copy, storage("register", 0x80U, 4U),
                                             {storage("const", 1U, 4U)})),
         one_operation_instruction("noreturn_exception_caller", "ram", caller_entry + 2U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U, 8U)}), return_flow()),
         one_operation_instruction("noreturn_exception_caller", "ram", handler_entry,
                                   operation(PcodeOpcode::copy, storage("register", 0x84U, 4U),
                                             {storage("const", 2U, 4U)})),
         one_operation_instruction("noreturn_exception_caller", "ram", handler_entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U, 8U)}), return_flow())});
    caller.explicit_successors = {GlobalDfgControlSuccessor{
        Address{AddressSpaceId{"ram"}, caller_entry}, Address{AddressSpaceId{"ram"}, handler_entry},
        GlobalDfgEdgePredicate::unknown, std::nullopt, "unknown(exception_handler)",
        GlobalDfgControlTransferKind::exceptional}};

    auto callee = function_input(
        "noreturn_exception_target", "ram", callee_entry,
        {one_operation_instruction("noreturn_exception_target", "ram", callee_entry,
                                   operation(PcodeOpcode::branch, std::nullopt,
                                             {storage("const", callee_entry, 8U)}),
                                   branch_flow("ram", callee_entry))});
    callee.function.no_return = true;

    GlobalDataFlowService service;
    const std::array inputs{caller, callee};
    const auto published = service.build_functions(inputs);
    ASSERT_TRUE(published);
    const auto caller_graph = service.get_local_graph(caller.function.key);
    ASSERT_TRUE(caller_graph);

    /// Locates the unique basic block containing one decoded instruction address.
    /// @param graph Immutable graph whose block ownership is inspected.
    /// @param address Machine address of the instruction to locate.
    /// @return Matching block iterator or the end iterator when no block owns the address.
    const auto block_for = [](const GlobalDfgLocalGraph& graph, std::uint64_t address) {
        return std::ranges::find_if(graph.blocks, [&](const GlobalDfgBlock& block) {
            return std::ranges::find(block.instructions, Address{AddressSpaceId{"ram"}, address}) !=
                   block.instructions.end();
        });
    };
    const auto call_block = block_for(**caller_graph, caller_entry);
    const auto normal_block = block_for(**caller_graph, caller_entry + 1U);
    const auto handler_block = block_for(**caller_graph, handler_entry);
    ASSERT_NE(call_block, (*caller_graph)->blocks.end());
    ASSERT_NE(normal_block, (*caller_graph)->blocks.end());
    ASSERT_NE(handler_block, (*caller_graph)->blocks.end());

    /// Checks one exact call-owned route by endpoints, transfer category, and its machine guard text.
    /// @param graph Immutable CFG revision containing the call.
    /// @param source Call block identity owning the outgoing edge.
    /// @param destination Expected local destination, or empty for an external terminal route.
    /// @param transfer_kind Normal, exceptional, or non-returning route classification.
    /// @param guard Exact bounded guard expression attached to this route.
    /// @return True when one edge matches every requested property.
    const auto has_call_edge = [&](const GlobalDfgLocalGraph& graph, GlobalDfgId source,
                                   std::optional<GlobalDfgId> destination,
                                   GlobalDfgControlTransferKind transfer_kind,
                                   std::string_view guard) {
        return std::ranges::any_of(graph.cfg_edges, [&](const GlobalDfgCfgEdge& edge) {
            return edge.source == source && edge.destination == destination &&
                   edge.transfer_kind == transfer_kind && edge.guard_expression == guard;
        });
    };
    EXPECT_FALSE(has_call_edge(**caller_graph, call_block->id, normal_block->id,
                               GlobalDfgControlTransferKind::normal, "true"))
        << "The known no-return target cannot resume at the ordinary post-call instruction.";
    EXPECT_TRUE(has_call_edge(**caller_graph, call_block->id, handler_block->id,
                              GlobalDfgControlTransferKind::exceptional, "unknown(exception_handler)"))
        << "The explicit exception route remains distinct even when no normal return is possible.";
    EXPECT_TRUE(has_call_edge(**caller_graph, call_block->id, std::nullopt,
                              GlobalDfgControlTransferKind::non_returning, "known_no_return_call"));
    const auto no_return_edge = std::ranges::find_if((*caller_graph)->cfg_edges, [&](const auto& edge) {
        return edge.source == call_block->id && !edge.destination &&
               edge.transfer_kind == GlobalDfgControlTransferKind::non_returning;
    });
    ASSERT_NE(no_return_edge, (*caller_graph)->cfg_edges.end());
    ASSERT_TRUE(no_return_edge->external_target);
    EXPECT_EQ(*no_return_edge->external_target, expected_callee_address);
    EXPECT_FALSE((*caller_graph)->cfg_incomplete)
        << "The provider supplied all successor destinations, although the exception predicate is not typed.";
    EXPECT_TRUE((*caller_graph)->has_unmodeled_control_flow)
        << "The unknown exception condition must remain visible as an unresolved control fact.";

    // Batch publication deliberately suppresses per-function stage spans, so verify its bounded aggregate instead.
    const auto batch_span = std::ranges::find_if(spans.spans(), [](const auto& span) {
        if (span.name != "global_dfg.service.build_functions")
            return false;
        const bool aggregate_stage_policy = std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
            return field.key == "recode.global_dfg.batch_stage_telemetry" &&
                   std::holds_alternative<std::string>(field.value) &&
                   std::get<std::string>(field.value) == "aggregate_only";
        });
        const bool published_both_graphs = std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
            return field.key == "recode.global_dfg.batch_graph_count" &&
                   std::holds_alternative<std::int64_t>(field.value) &&
                   std::get<std::int64_t>(field.value) == 2;
        });
        const bool counted_exception_and_terminal_edges =
            std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
                return field.key == "recode.global_dfg.batch_exceptional_control_edge_count" &&
                       std::holds_alternative<std::int64_t>(field.value) &&
                       std::get<std::int64_t>(field.value) == 1;
            }) && std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
                return field.key == "recode.global_dfg.batch_non_returning_edge_count" &&
                       std::holds_alternative<std::int64_t>(field.value) &&
                       std::get<std::int64_t>(field.value) == 1;
            });
        return aggregate_stage_policy && published_both_graphs && counted_exception_and_terminal_edges;
    });
    ASSERT_NE(batch_span, spans.spans().end())
        << "Batch telemetry must summarize exceptional and terminal routes without emitting one CFG span per graph.";

    const auto snapshot = service.save_portable_snapshot();
    ASSERT_TRUE(snapshot);
    GlobalDataFlowService restored;
    ASSERT_TRUE(restored.load_portable_snapshot(*snapshot));
    const auto restored_graph = restored.get_local_graph(caller.function.key);
    ASSERT_TRUE(restored_graph);
    const auto restored_call_block = block_for(**restored_graph, caller_entry);
    const auto restored_normal_block = block_for(**restored_graph, caller_entry + 1U);
    const auto restored_handler_block = block_for(**restored_graph, handler_entry);
    ASSERT_NE(restored_call_block, (*restored_graph)->blocks.end());
    ASSERT_NE(restored_normal_block, (*restored_graph)->blocks.end());
    ASSERT_NE(restored_handler_block, (*restored_graph)->blocks.end());
    EXPECT_FALSE(has_call_edge(**restored_graph, restored_call_block->id, restored_normal_block->id,
                               GlobalDfgControlTransferKind::normal, "true"));
    EXPECT_TRUE(has_call_edge(**restored_graph, restored_call_block->id, restored_handler_block->id,
                              GlobalDfgControlTransferKind::exceptional, "unknown(exception_handler)"));
    EXPECT_TRUE(has_call_edge(**restored_graph, restored_call_block->id, std::nullopt,
                              GlobalDfgControlTransferKind::non_returning, "known_no_return_call"));
    const auto restored_no_return_edge = std::ranges::find_if(
        (*restored_graph)->cfg_edges, [&](const auto& edge) {
            return edge.source == restored_call_block->id && !edge.destination &&
                   edge.transfer_kind == GlobalDfgControlTransferKind::non_returning;
        });
    ASSERT_NE(restored_no_return_edge, (*restored_graph)->cfg_edges.end());
    ASSERT_TRUE(restored_no_return_edge->external_target);
    EXPECT_EQ(*restored_no_return_edge->external_target, expected_callee_address);
}

/// Verifies direct no-return call edges follow the closed callee catalog across incremental graph publication.
/// The call instruction remains architecturally fallthrough-capable; only the installed callee's explicit metadata
/// removes the normal route, and changing or removing that metadata restores the caller continuation.
TEST(GlobalDfgLocalGraph, KnownDirectNoReturnTargetRebuildsCallersAndRestoresUnknownContinuation) {
    telemetry::SpanCaptureScope spans;
    constexpr std::uint64_t caller_entry = 0x23e0U;
    constexpr std::uint64_t callee_entry = 0x9000U;
    FlowInfo call_flow;
    call_flow.kind = FlowKind::call;
    call_flow.target = Address{AddressSpaceId{"ram"}, callee_entry};
    call_flow.has_fallthrough = true;
    auto caller = function_input(
        "incremental_noreturn_caller", "ram", caller_entry,
        {one_operation_instruction("incremental_noreturn_caller", "ram", caller_entry,
                                   operation(PcodeOpcode::call, std::nullopt,
                                             {storage("const", callee_entry, 8U)}), call_flow),
         one_operation_instruction("incremental_noreturn_caller", "ram", caller_entry + 1U,
                                   operation(PcodeOpcode::copy, storage("register", 0x80U, 4U),
                                             {storage("const", 1U, 4U)})),
         one_operation_instruction("incremental_noreturn_caller", "ram", caller_entry + 2U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U, 8U)}), return_flow())});
    auto callee = function_input(
        "incremental_noreturn_callee", "ram", callee_entry,
        {one_operation_instruction("incremental_noreturn_callee", "ram", callee_entry,
                                   operation(PcodeOpcode::branch, std::nullopt,
                                             {storage("const", callee_entry, 8U)}),
                                   branch_flow("ram", callee_entry))});
    callee.function.no_return = true;

    /// Checks whether the caller graph contains the exact fallthrough to its next instruction block.
    /// @param graph Immutable caller graph revision being inspected.
    /// @return True when a normal call-return CFG edge reaches the next instruction.
    const auto has_normal_continuation = [&](const GlobalDfgLocalGraph& graph) {
        const auto call_block = std::ranges::find_if(graph.blocks, [&](const GlobalDfgBlock& block) {
            return std::ranges::find(block.instructions, Address{AddressSpaceId{"ram"}, caller_entry}) !=
                   block.instructions.end();
        });
        const auto continuation = std::ranges::find_if(graph.blocks, [&](const GlobalDfgBlock& block) {
            return std::ranges::find(block.instructions, Address{AddressSpaceId{"ram"}, caller_entry + 1U}) !=
                   block.instructions.end();
        });
        if (call_block == graph.blocks.end() || continuation == graph.blocks.end())
            return false;
        return std::ranges::any_of(graph.cfg_edges, [&](const GlobalDfgCfgEdge& edge) {
            return edge.source == call_block->id && edge.destination == continuation->id &&
                   edge.transfer_kind == GlobalDfgControlTransferKind::normal;
        });
    };

    GlobalDataFlowService service;
    const auto initial_graph = service.build_function(caller);
    ASSERT_TRUE(initial_graph);
    ASSERT_TRUE(has_normal_continuation(**initial_graph));

    ASSERT_TRUE(service.build_function(callee));
    auto caller_graph = service.get_local_graph(caller.function.key);
    ASSERT_TRUE(caller_graph);
    EXPECT_NE((*caller_graph)->graph_version, (*initial_graph)->graph_version)
        << "Publishing a newly proven no-return target must replace dependent caller CFG revisions.";
    EXPECT_FALSE(has_normal_continuation(**caller_graph));
    const auto terminal_edge = std::ranges::find_if((*caller_graph)->cfg_edges, [&](const GlobalDfgCfgEdge& edge) {
        return edge.transfer_kind == GlobalDfgControlTransferKind::non_returning &&
               edge.external_target == Address{AddressSpaceId{"ram"}, callee_entry};
    });
    ASSERT_NE(terminal_edge, (*caller_graph)->cfg_edges.end());
    EXPECT_EQ(terminal_edge->guard_expression, "known_no_return_call");

    const auto rebuild_span = std::ranges::find_if(spans.spans(), [](const auto& record) {
        return record.name == "global_dfg.service.build_function" &&
               std::ranges::any_of(record.attributes, [](const telemetry::Field& field) {
                   return field.key == "recode.global_dfg.no_return_dependent_graph_count" &&
                          std::holds_alternative<std::int64_t>(field.value) &&
                          std::get<std::int64_t>(field.value) == 1;
               });
    });
    ASSERT_NE(rebuild_span, spans.spans().end())
        << "Target returnability changes must be observable as one bounded dependent-graph rebuild count.";

    callee.function.no_return = false;
    ASSERT_TRUE(service.build_function(callee));
    caller_graph = service.get_local_graph(caller.function.key);
    ASSERT_TRUE(caller_graph);
    EXPECT_TRUE(has_normal_continuation(**caller_graph))
        << "A now-returning target restores the ordinary call continuation.";

    callee.function.no_return = true;
    ASSERT_TRUE(service.build_function(callee));
    caller_graph = service.get_local_graph(caller.function.key);
    ASSERT_TRUE(caller_graph);
    EXPECT_FALSE(has_normal_continuation(**caller_graph));
    ASSERT_TRUE(service.remove_function(callee.function.key));
    caller_graph = service.get_local_graph(caller.function.key);
    ASSERT_TRUE(caller_graph);
    EXPECT_TRUE(has_normal_continuation(**caller_graph))
        << "Removing the only closed target removes the no-return proof and restores conservative fallthrough.";
}

/// Verifies call-free function batches update entry and returnability indexes from local facts only.
/// Two identities at one address ensure the fast path preserves alias-aware no-return semantics and candidates.
TEST(GlobalDfgServiceBatchPublication, CallFreeBatchesAppendEntryRowsAndApplyNoReturnDeltas) {
    telemetry::SpanCaptureScope spans;
    constexpr std::uint64_t shared_entry = 0x9030U;
    constexpr std::uint64_t caller_entry = 0x23f0U;

    auto non_returning_alias = function_input(
        "batch_append_nonreturning_alias", "ram", shared_entry,
        {one_operation_instruction("batch_append_nonreturning_alias", "ram", shared_entry,
                                   operation(PcodeOpcode::branch, std::nullopt,
                                             {storage("const", shared_entry, 8U)}),
                                   branch_flow("ram", shared_entry))});
    non_returning_alias.function.no_return = true;
    auto returning_alias = function_input(
        "batch_append_returning_alias", "ram", shared_entry,
        {one_operation_instruction("batch_append_returning_alias", "ram", shared_entry,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U, 8U)}),
                                   return_flow())});

    GlobalDfgServiceOptions options;
    options.maximum_resident_graph_body_bytes = 0U;
    GlobalDataFlowService service{options};
    const std::array first_batch{non_returning_alias};
    {
        const auto published = service.build_functions(first_batch);
        ASSERT_TRUE(published) << (published ? std::string{} : published.error().message);
        ASSERT_EQ(published->size(), 1U);
    }
    const std::array second_batch{returning_alias};
    {
        const auto published = service.build_functions(second_batch);
        ASSERT_TRUE(published) << (published ? std::string{} : published.error().message);
        ASSERT_EQ(published->size(), 1U);
    }

    const auto append_batch_count = std::ranges::count_if(spans.spans(), [](const auto& record) {
        if (record.name != "global_dfg.service.build_functions")
            return false;
        return std::ranges::any_of(record.attributes, [](const telemetry::Field& field) {
            const auto* value = std::get_if<std::string>(&field.value);
            return field.key == "recode.global_dfg.batch.function_index_update_strategy" && value &&
                   *value == "append_only_entry_rows";
        });
    });
    EXPECT_EQ(append_batch_count, 2)
        << "Each call-free batch should append only its own function-entry rows instead of rescanning the catalog.";
    const auto returnability_delta_count = std::ranges::count_if(spans.spans(), [](const auto& record) {
        if (record.name != "global_dfg.service.build_functions")
            return false;
        return std::ranges::any_of(record.attributes, [](const telemetry::Field& field) {
            const auto* value = std::get_if<std::int64_t>(&field.value);
            return field.key == "recode.global_dfg.batch.returnability_entry_delta_count" && value && *value == 1;
        });
    });
    EXPECT_EQ(returnability_delta_count, 2)
        << "No-return additions and alias invalidation should be reported as local entry-summary deltas.";

    FlowInfo call_flow;
    call_flow.kind = FlowKind::call;
    call_flow.target = Address{AddressSpaceId{"ram"}, shared_entry};
    call_flow.has_fallthrough = true;
    auto caller = function_input(
        "batch_append_alias_caller", "ram", caller_entry,
        {one_operation_instruction("batch_append_alias_caller", "ram", caller_entry,
                                   operation(PcodeOpcode::call, std::nullopt,
                                             {storage("const", shared_entry, 8U)}),
                                   call_flow),
         one_operation_instruction("batch_append_alias_caller", "ram", caller_entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U, 8U)}),
                                   return_flow())});
    const auto caller_graph = service.build_function(caller);
    ASSERT_TRUE(caller_graph) << (caller_graph ? std::string{} : caller_graph.error().message);
    const auto call = std::ranges::find_if((*caller_graph)->call_boundaries, [&](const auto& boundary) {
        return boundary.direct_target == shared_entry;
    });
    ASSERT_NE(call, (*caller_graph)->call_boundaries.end());
    const auto call_targets = service.get_call_targets(call->id);
    ASSERT_TRUE(call_targets) << (call_targets ? std::string{} : call_targets.error().message);
    EXPECT_FALSE(call_targets->residual_unknown);
    EXPECT_EQ(call_targets->functions.size(), 2U);
    EXPECT_TRUE(std::ranges::find(call_targets->functions, non_returning_alias.function.key) !=
                call_targets->functions.end());
    EXPECT_TRUE(std::ranges::find(call_targets->functions, returning_alias.function.key) !=
                call_targets->functions.end());
    EXPECT_TRUE(std::ranges::any_of((*caller_graph)->cfg_edges, [](const GlobalDfgCfgEdge& edge) {
        return edge.transfer_kind == GlobalDfgControlTransferKind::normal && edge.destination.has_value();
    })) << "A returning alias at the shared entry must remove the all-aliases no-return proof.";
}

/// Verifies store-backed services release Low P-code inputs yet can still rebuild callers after returnability changes.
/// The zero-byte body cache forces the published caller to be reconstructed only from its immutable canonical record.
TEST(GlobalDfgServiceBodyStore, RebuildsNoReturnDependentsWithoutRetainingInputs) {
    telemetry::SpanCaptureScope spans;
    const auto sequence = std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    const auto root = std::filesystem::temp_directory_path() / ("recode-gdf-noreturn-body-store-" + sequence);
    auto store = std::make_shared<FileGlobalDfgFunctionBodyStore>(root);
    GlobalDfgServiceOptions options;
    options.function_body_store = store;
    options.maximum_resident_graph_body_bytes = 0U;

    constexpr std::uint64_t caller_entry = 0x23e8U;
    constexpr std::uint64_t callee_entry = 0x9020U;
    FlowInfo call_flow;
    call_flow.kind = FlowKind::call;
    call_flow.target = Address{AddressSpaceId{"ram"}, callee_entry};
    call_flow.has_fallthrough = true;
    auto caller = function_input(
        "store_backed_noreturn_caller", "ram", caller_entry,
        {one_operation_instruction("store_backed_noreturn_caller", "ram", caller_entry,
                                   operation(PcodeOpcode::call, std::nullopt,
                                             {storage("const", callee_entry, 8U)}), call_flow),
         one_operation_instruction("store_backed_noreturn_caller", "ram", caller_entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U, 8U)}), return_flow())});
    auto callee = function_input(
        "store_backed_noreturn_callee", "ram", callee_entry,
        {one_operation_instruction("store_backed_noreturn_callee", "ram", callee_entry,
                                   operation(PcodeOpcode::branch, std::nullopt,
                                             {storage("const", callee_entry, 8U)}),
                                   branch_flow("ram", callee_entry))});
    callee.function.no_return = true;

    /// Detects whether the call terminates in the explicit external no-return target edge.
    /// @param graph Immutable caller revision whose call effects are being checked.
    /// @return True when the installed callee metadata produced the expected non-returning transfer.
    const auto has_non_returning_transfer = [&](const GlobalDfgLocalGraph& graph) {
        return std::ranges::any_of(graph.cfg_edges, [&](const GlobalDfgCfgEdge& edge) {
            return edge.external_target == Address{AddressSpaceId{"ram"}, callee_entry} &&
                   edge.transfer_kind == GlobalDfgControlTransferKind::non_returning;
        });
    };

    /// Detects whether ordinary call fallthrough reaches the decoded instruction after the call.
    /// @param graph Immutable caller revision whose local CFG continuation is being checked.
    /// @return True when an exact normal edge connects the call block to its next instruction block.
    const auto has_normal_continuation = [&](const GlobalDfgLocalGraph& graph) {
        const auto call_block = std::ranges::find_if(graph.blocks, [&](const GlobalDfgBlock& block) {
            return std::ranges::find(block.instructions, Address{AddressSpaceId{"ram"}, caller_entry}) !=
                   block.instructions.end();
        });
        const auto continuation = std::ranges::find_if(graph.blocks, [&](const GlobalDfgBlock& block) {
            return std::ranges::find(block.instructions, Address{AddressSpaceId{"ram"}, caller_entry + 1U}) !=
                   block.instructions.end();
        });
        if (call_block == graph.blocks.end() || continuation == graph.blocks.end())
            return false;
        return std::ranges::any_of(graph.cfg_edges, [&](const GlobalDfgCfgEdge& edge) {
            return edge.source == call_block->id && edge.destination == continuation->id &&
                   edge.transfer_kind == GlobalDfgControlTransferKind::normal;
        });
    };

    GlobalDataFlowService service{options};
    {
        const auto initial = service.build_function(caller);
        ASSERT_TRUE(initial) << (initial ? std::string{} : initial.error().message);
        EXPECT_TRUE(has_normal_continuation(**initial));
    }
    ASSERT_TRUE(service.build_function(callee));
    auto caller_graph = service.get_local_graph(caller.function.key);
    ASSERT_TRUE(caller_graph) << (caller_graph ? std::string{} : caller_graph.error().message);
    EXPECT_TRUE(has_non_returning_transfer(**caller_graph));
    EXPECT_FALSE(has_normal_continuation(**caller_graph));

    callee.function.no_return = false;
    ASSERT_TRUE(service.build_function(callee));
    caller_graph = service.get_local_graph(caller.function.key);
    ASSERT_TRUE(caller_graph) << (caller_graph ? std::string{} : caller_graph.error().message);
    EXPECT_TRUE(has_normal_continuation(**caller_graph));
    EXPECT_FALSE(has_non_returning_transfer(**caller_graph));

    callee.function.no_return = true;
    ASSERT_TRUE(service.build_function(callee));
    ASSERT_TRUE(service.remove_function(callee.function.key));
    caller_graph = service.get_local_graph(caller.function.key);
    ASSERT_TRUE(caller_graph) << (caller_graph ? std::string{} : caller_graph.error().message);
    EXPECT_TRUE(has_normal_continuation(**caller_graph));
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "global_dfg.body_store.read" && span.outcome == "ok";
    })) << "Dependent rebuilds and zero-cache reads must source canonical Low P-code from the body store.";

    std::error_code cleanup_error;
    std::filesystem::remove_all(root, cleanup_error);
    ASSERT_FALSE(cleanup_error) << cleanup_error.message();
}

/// Verifies batch order independence and refuses a no-return proof when entry aliases disagree.
/// A direct target address is closed only when all installed identities for that address agree on no-return.
TEST(GlobalDfgLocalGraph, BatchNoReturnTargetsAreOrderIndependentAndAliasConservative) {
    constexpr std::uint64_t caller_entry = 0x23f0U;
    constexpr std::uint64_t callee_entry = 0x9010U;
    FlowInfo call_flow;
    call_flow.kind = FlowKind::call;
    call_flow.target = Address{AddressSpaceId{"ram"}, callee_entry};
    call_flow.has_fallthrough = true;
    auto caller = function_input(
        "batch_noreturn_caller", "ram", caller_entry,
        {one_operation_instruction("batch_noreturn_caller", "ram", caller_entry,
                                   operation(PcodeOpcode::call, std::nullopt,
                                             {storage("const", callee_entry, 8U)}), call_flow),
         one_operation_instruction("batch_noreturn_caller", "ram", caller_entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U, 8U)}), return_flow())});
    auto noreturn = function_input(
        "batch_noreturn_callee", "ram", callee_entry,
        {one_operation_instruction("batch_noreturn_callee", "ram", callee_entry,
                                   operation(PcodeOpcode::branch, std::nullopt,
                                             {storage("const", callee_entry, 8U)}),
                                   branch_flow("ram", callee_entry))});
    noreturn.function.no_return = true;

    /// Confirms a call has the modeled no-return route and no local normal fallthrough.
    /// @param graph Caller graph built from the supplied batch.
    /// @return True when its call edge has the explicit no-return transfer kind.
    const auto has_noreturn_edge = [&](const GlobalDfgLocalGraph& graph) {
        return std::ranges::any_of(graph.cfg_edges, [](const GlobalDfgCfgEdge& edge) {
            return edge.transfer_kind == GlobalDfgControlTransferKind::non_returning;
        });
    };
    GlobalDataFlowService closed_service;
    const std::array closed_inputs{caller, noreturn};
    const auto closed_batch = closed_service.build_functions(closed_inputs);
    ASSERT_TRUE(closed_batch);
    ASSERT_EQ(closed_batch->size(), 2U);
    EXPECT_TRUE(has_noreturn_edge(*closed_batch->front()))
        << "The complete batch catalog applies even when the caller precedes its callee in input order.";
    const auto closed_snapshot = closed_service.save_portable_snapshot();
    ASSERT_TRUE(closed_snapshot);
    GlobalDataFlowService restored_service;
    ASSERT_TRUE(restored_service.load_portable_snapshot(*closed_snapshot));
    const auto restored_caller = restored_service.get_local_graph(caller.function.key);
    ASSERT_TRUE(restored_caller);
    EXPECT_TRUE(has_noreturn_edge(**restored_caller))
        << "Portable reload must rebuild derived no-return edges from the complete restored function catalog.";

    auto returning_alias = function_input(
        "batch_returning_alias", "ram", callee_entry,
        {one_operation_instruction("batch_returning_alias", "ram", callee_entry,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U, 8U)}), return_flow())});
    GlobalDataFlowService ambiguous_service;
    const std::array ambiguous_inputs{caller, noreturn, returning_alias};
    const auto ambiguous_batch = ambiguous_service.build_functions(ambiguous_inputs);
    ASSERT_TRUE(ambiguous_batch);
    const auto ambiguous_caller = ambiguous_service.get_local_graph(caller.function.key);
    ASSERT_TRUE(ambiguous_caller);
    EXPECT_FALSE(has_noreturn_edge(**ambiguous_caller))
        << "A returning function identity at the same entry address prevents a false exhaustive no-return proof.";

    // A conditional call retains its not-taken continuation because a no-return callee only constrains the taken
    // invocation path; suppressing every normal edge here would incorrectly make the caller's false path dead.
    FlowInfo conditional_call_flow = call_flow;
    conditional_call_flow.kind = FlowKind::conditional_call;
    auto conditional_caller = function_input(
        "batch_conditional_noreturn_caller", "ram", caller_entry + 0x20U,
        {one_operation_instruction("batch_conditional_noreturn_caller", "ram", caller_entry + 0x20U,
                                   operation(PcodeOpcode::call, std::nullopt,
                                             {storage("const", callee_entry, 8U)}), conditional_call_flow),
         one_operation_instruction("batch_conditional_noreturn_caller", "ram", caller_entry + 0x21U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U, 8U)}), return_flow())});
    GlobalDataFlowService conditional_service;
    const std::array conditional_inputs{conditional_caller, noreturn};
    const auto conditional_batch = conditional_service.build_functions(conditional_inputs);
    ASSERT_TRUE(conditional_batch);
    ASSERT_EQ(conditional_batch->size(), 2U);
    const auto conditional_graph = conditional_service.get_local_graph(conditional_caller.function.key);
    ASSERT_TRUE(conditional_graph);
    EXPECT_FALSE(has_noreturn_edge(**conditional_graph));
    EXPECT_TRUE(std::ranges::any_of((*conditional_graph)->cfg_edges, [](const GlobalDfgCfgEdge& edge) {
        return edge.source != 0U && edge.destination.has_value() &&
               edge.transfer_kind == GlobalDfgControlTransferKind::normal;
    })) << "The conditional not-taken route remains reachable even though the known callee is non-returning.";
}

/// Verifies exact constant CALLIND targets use the same alias-safe no-return CFG rule as direct CALL targets.
/// The computed-target and alias-conflict controls ensure that indirect syntax alone never removes a return route.
TEST(GlobalDfgLocalGraph, KnownConstantIndirectNoReturnTargetRebuildsCallerConservatively) {
    telemetry::SpanCaptureScope spans;
    constexpr std::uint64_t caller_entry = 0x2410U;
    constexpr std::uint64_t computed_caller_entry = 0x2420U;
    constexpr std::uint64_t callee_entry = 0x9020U;
    const auto target = storage("const", callee_entry, 8U);
    const auto computed_target = storage("register", 0x58U, 8U);

    /// Builds a caller with either an exact constant indirect operand or a runtime-computed target value.
    /// @param name Stable function identity used in operation and graph IDs.
    /// @param entry Caller entry address that keeps both CFG fixtures disjoint.
    /// @param call_target Low P-code target operand; a constant is exact and a register remains unresolved.
    /// @return Caller snapshot with an indirect call and a visible post-call continuation.
    const auto make_caller = [&](std::string name, std::uint64_t entry, StorageLocation call_target) {
        FlowInfo flow;
        flow.kind = FlowKind::indirect_call;
        flow.has_fallthrough = true;
        const auto instruction_name = name;
        return function_input(
            std::move(name), "ram", entry,
            {one_operation_instruction(instruction_name, "ram", entry,
                                       operation(PcodeOpcode::call_ind, std::nullopt, {call_target}), flow),
             one_operation_instruction(instruction_name, "ram", entry + 1U,
                                       operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
                                       return_flow())});
    };

    /// Checks whether a CFG revision retains the call's ordinary local return continuation.
    /// @param graph Immutable graph snapshot produced before or after a target fact change.
    /// @param entry Instruction address of the CALLIND whose continuation is inspected.
    /// @return True when a normal edge reaches the instruction immediately following the call.
    const auto has_normal_continuation = [](const GlobalDfgLocalGraph& graph, std::uint64_t entry) {
        const auto call_block = std::ranges::find_if(graph.blocks, [&](const GlobalDfgBlock& block) {
            return std::ranges::find(block.instructions, Address{AddressSpaceId{"ram"}, entry}) !=
                   block.instructions.end();
        });
        const auto continuation = std::ranges::find_if(graph.blocks, [&](const GlobalDfgBlock& block) {
            return std::ranges::find(block.instructions, Address{AddressSpaceId{"ram"}, entry + 1U}) !=
                   block.instructions.end();
        });
        if (call_block == graph.blocks.end() || continuation == graph.blocks.end())
            return false;
        return std::ranges::any_of(graph.cfg_edges, [&](const GlobalDfgCfgEdge& edge) {
            return edge.source == call_block->id && edge.destination == continuation->id &&
                   edge.transfer_kind == GlobalDfgControlTransferKind::normal;
        });
    };

    auto noreturn = function_input(
        "constant_indirect_noreturn_target", "ram", callee_entry,
        {one_operation_instruction("constant_indirect_noreturn_target", "ram", callee_entry,
                                   operation(PcodeOpcode::branch, std::nullopt, {storage("const", callee_entry, 8U)}),
                                   branch_flow("ram", callee_entry))});
    noreturn.function.no_return = true;

    GlobalDataFlowService service;
    const auto caller = make_caller("constant_indirect_noreturn_caller", caller_entry, target);
    const auto initial = service.build_function(caller);
    ASSERT_TRUE(initial);
    ASSERT_TRUE(has_normal_continuation(**initial, caller_entry));
    ASSERT_TRUE(service.build_function(noreturn));
    const auto rebuilt = service.get_local_graph(caller.function.key);
    ASSERT_TRUE(rebuilt);
    EXPECT_NE((*rebuilt)->graph_version, (*initial)->graph_version)
        << "The existing exact-entry reverse index must rebuild a constant CALLIND caller when returnability changes.";
    EXPECT_FALSE(has_normal_continuation(**rebuilt, caller_entry));
    const auto terminal = std::ranges::find_if((*rebuilt)->cfg_edges, [&](const GlobalDfgCfgEdge& edge) {
        return edge.transfer_kind == GlobalDfgControlTransferKind::non_returning &&
               edge.external_target == Address{AddressSpaceId{"ram"}, callee_entry};
    });
    ASSERT_NE(terminal, (*rebuilt)->cfg_edges.end());
    ASSERT_NE(std::ranges::find_if(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
                  if (span.name != "global_dfg.service.build_function")
                      return false;
                  const bool rebuilt_one_caller = std::ranges::any_of(
                      span.attributes, [](const telemetry::Field& field) {
                          return field.key == "recode.global_dfg.no_return_dependent_graph_count" &&
                                 std::holds_alternative<std::int64_t>(field.value) &&
                                 std::get<std::int64_t>(field.value) == 1;
                      });
                  const bool counted_one_terminal_route = std::ranges::any_of(
                      span.attributes, [](const telemetry::Field& field) {
                          return field.key == "recode.global_dfg.no_return_dependent_terminal_edge_count" &&
                                 std::holds_alternative<std::int64_t>(field.value) &&
                                 std::get<std::int64_t>(field.value) == 1;
                      });
                  return rebuilt_one_caller && counted_one_terminal_route;
              }),
              spans.spans().end())
        << "The target update must aggregate the rebuilt caller and its terminal route without restoring per-function CFG spans.";

    noreturn.function.no_return = false;
    ASSERT_TRUE(service.build_function(noreturn));
    const auto returning_revision = service.get_local_graph(caller.function.key);
    ASSERT_TRUE(returning_revision);
    EXPECT_TRUE(has_normal_continuation(**returning_revision, caller_entry))
        << "Changing the exact target back to returning must restore ordinary indirect-call fallthrough.";

    const auto computed_caller = make_caller("computed_indirect_noreturn_caller", computed_caller_entry,
                                             computed_target);
    const auto computed_graph = service.build_function(computed_caller);
    ASSERT_TRUE(computed_graph);
    EXPECT_TRUE(has_normal_continuation(**computed_graph, computed_caller_entry));
    EXPECT_FALSE(std::ranges::any_of((*computed_graph)->cfg_edges, [](const GlobalDfgCfgEdge& edge) {
        return edge.transfer_kind == GlobalDfgControlTransferKind::non_returning;
    })) << "A register-computed target is not made exhaustive by a no-return function elsewhere in the catalog.";

    auto returning_alias = function_input(
        "constant_indirect_returning_alias", "ram", callee_entry,
        {one_operation_instruction("constant_indirect_returning_alias", "ram", callee_entry,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
                                   return_flow())});
    noreturn.function.no_return = true;
    GlobalDataFlowService ambiguous_service;
    const std::array ambiguous_inputs{caller, noreturn, returning_alias};
    ASSERT_TRUE(ambiguous_service.build_functions(ambiguous_inputs));
    const auto ambiguous_graph = ambiguous_service.get_local_graph(caller.function.key);
    ASSERT_TRUE(ambiguous_graph);
    EXPECT_TRUE(has_normal_continuation(**ambiguous_graph, caller_entry))
        << "A second returning identity at the same exact entry prevents an indirect no-return proof.";
}

/// Verifies partially overlapping register writes do not masquerade as preservation of the entire old value.
/// The generic contract lacks target-specific extension and byte-order rules, so the resolver reports unknown.
TEST(GlobalDfgLocalGraph, PartialRegisterOverwriteRemainsUnknown) {
    const auto full = storage("register", 0x80U, 8U);
    const auto low_byte = storage("register", 0x80U, 1U);
    const auto read_result = storage("unique", 0x20U, 8U);
    auto input = function_input(
        "partial_register", "ram", 0x2a00U,
        {one_operation_instruction("partial_register", "ram", 0x2a00U,
                                   operation(PcodeOpcode::copy, full, {storage("const", 0x11223344U, 8U)})),
         one_operation_instruction("partial_register", "ram", 0x2a01U,
                                   operation(PcodeOpcode::copy, low_byte, {storage("const", 1U, 1U)})),
         one_operation_instruction("partial_register", "ram", 0x2a02U,
                                   operation(PcodeOpcode::copy, read_result, {full})),
         one_operation_instruction("partial_register", "ram", 0x2a03U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    const auto built = service.build_function(input);
    ASSERT_TRUE(built);
    const auto read = std::ranges::find_if((*built)->operations, [&](const auto& operation) {
        return operation.low_pcode.output == std::optional<StorageLocation>{read_result};
    });
    ASSERT_NE(read, (*built)->operations.end());
    ASSERT_EQ(read->inputs.size(), 1U);
    const auto reaching = std::ranges::find((*built)->values, read->inputs.front(), &GlobalDfgValue::id);
    ASSERT_NE(reaching, (*built)->values.end());
    EXPECT_EQ(reaching->kind, GlobalDfgValueKind::unknown);
    const auto resolved = service.resolve_value_at(
        input.function.key, GlobalDfgProgramPoint{read->id, GlobalDfgPointPosition::before},
        GlobalDfgLocation{full, false, {}});
    ASSERT_TRUE(resolved);
    EXPECT_TRUE(resolved->has_unresolved_remainder);
    EXPECT_TRUE(std::ranges::any_of(resolved->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::unknown;
    }));
}

/// Verifies a profile-defined AL-style write composes its byte with the prior full-width register value.
/// The composition node keeps both the untouched RAX bits and the one-byte Low P-code result as explicit inputs.
TEST(GlobalDfgLocalGraph, RegisterPartialOverwriteComposition) {
    constexpr std::uint64_t entry = 0x2a10U;
    const auto rax = storage("register", 0U, 8U);
    const auto al = storage("register", 0U, 1U);
    const auto result = storage("unique", 0x40U, 8U);
    GlobalDfgMachineEffectProfile profile;
    profile.id = "x86_64_register_slice_rules";
    profile.register_write_rules.push_back(
        GlobalDfgRegisterWriteRule{al, rax, GlobalDfgRegisterWriteMode::preserve_unwritten_bits});
    const auto input = function_input(
        "al_composition", "ram", entry,
        {one_operation_instruction("al_composition", "ram", entry,
                                   operation(PcodeOpcode::copy, rax, {rax})),
         one_operation_instruction("al_composition", "ram", entry + 1U,
                                   operation(PcodeOpcode::copy, al, {storage("const", 1U, 1U)})),
         one_operation_instruction("al_composition", "ram", entry + 2U,
                                   operation(PcodeOpcode::copy, result, {rax})),
         one_operation_instruction("al_composition", "ram", entry + 3U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())}, profile);
    GlobalDataFlowService service;
    const auto graph = service.build_function(input);
    ASSERT_TRUE(graph);
    const auto composition = std::ranges::find_if((*graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::register_composition && value.storage == rax;
    });
    ASSERT_NE(composition, (*graph)->values.end());
    ASSERT_TRUE(composition->register_composition);
    EXPECT_EQ(composition->register_composition->written_storage, al);
    EXPECT_EQ(composition->register_composition->mode, GlobalDfgRegisterWriteMode::preserve_unwritten_bits);
    ASSERT_EQ(composition->inputs.size(), 2U);
    const auto prior = std::ranges::find((*graph)->values, composition->inputs[0], &GlobalDfgValue::id);
    ASSERT_NE(prior, (*graph)->values.end());
    EXPECT_EQ(prior->kind, GlobalDfgValueKind::operation_output);
    EXPECT_EQ(prior->storage, rax);
    const auto low_write = std::ranges::find((*graph)->values, composition->inputs[1], &GlobalDfgValue::id);
    ASSERT_NE(low_write, (*graph)->values.end());
    EXPECT_EQ(low_write->storage, al);

    const auto read = std::ranges::find_if((*graph)->operations, [&](const auto& operation) {
        return operation.low_pcode.output == std::optional<StorageLocation>{result};
    });
    ASSERT_NE(read, (*graph)->operations.end());
    const auto resolved = service.resolve_value_at(
        input.function.key, GlobalDfgProgramPoint{read->id, GlobalDfgPointPosition::before},
        GlobalDfgLocation{rax, false, {}});
    ASSERT_TRUE(resolved);
    EXPECT_FALSE(resolved->has_unresolved_remainder);
    ASSERT_EQ(resolved->alternatives.size(), 1U);
    EXPECT_EQ(resolved->alternatives.front().value.kind, GlobalDfgValueKind::register_composition);
    const auto forward = service.forward_slice(
        GlobalDfgSliceOrigin{input.function.key, composition->inputs.front(), false});
    EXPECT_TRUE(std::ranges::any_of(forward.nodes, [&](const auto& node) {
        return !node.is_operation && node.id == composition->id;
    }));
}

/// Verifies an EAX-style write zeros the containing RAX value's upper half instead of reading an entry value.
/// The zero-extension rule depends on explicit processor metadata, not on register names or inferred source types.
TEST(GlobalDfgLocalGraph, EaxZeroExtends) {
    constexpr std::uint64_t entry = 0x2a20U;
    const auto rax = storage("register", 0U, 8U);
    const auto eax = storage("register", 0U, 4U);
    const auto result = storage("unique", 0x48U, 8U);
    GlobalDfgMachineEffectProfile profile;
    profile.id = "x86_64_register_slice_rules";
    profile.register_write_rules.push_back(
        GlobalDfgRegisterWriteRule{eax, rax, GlobalDfgRegisterWriteMode::zero_extend_high_bits});
    const auto input = function_input(
        "eax_zero_extend", "ram", entry,
        {one_operation_instruction("eax_zero_extend", "ram", entry,
                                   operation(PcodeOpcode::copy, eax, {storage("const", 1U, 4U)})),
         one_operation_instruction("eax_zero_extend", "ram", entry + 1U,
                                   operation(PcodeOpcode::copy, result, {rax})),
         one_operation_instruction("eax_zero_extend", "ram", entry + 2U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())}, profile);
    GlobalDataFlowService service;
    const auto graph = service.build_function(input);
    ASSERT_TRUE(graph);
    const auto composition = std::ranges::find_if((*graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::register_composition && value.storage == rax;
    });
    ASSERT_NE(composition, (*graph)->values.end());
    ASSERT_TRUE(composition->register_composition);
    EXPECT_EQ(composition->register_composition->written_storage, eax);
    EXPECT_EQ(composition->register_composition->mode, GlobalDfgRegisterWriteMode::zero_extend_high_bits);
    ASSERT_EQ(composition->inputs.size(), 1U);
    EXPECT_EQ(find_value(**graph, GlobalDfgValueKind::local_entry, rax), nullptr);
    const auto summary = service.local_may_read_input(input.function.key, rax);
    ASSERT_TRUE(summary);
    EXPECT_EQ(summary->state, GlobalDfgProofState::proven_no);
}

/// Verifies MayReadInput distinguishes a CFG path that consumes an incoming register from one that overwrites it.
/// The branch and its join ensure the local summary does not promote a may-read fact to a must-read fact.
TEST(GlobalDfgLocalGraph, ReadAfterWriteVersusReadBeforeWrite) {
    constexpr std::uint64_t entry = 0x2b00U;
    const auto rcx = storage("register", 0x08U);
    const auto rdx = storage("register", 0x10U);
    const auto condition = storage("register", 0x90U, 1U);
    FlowInfo skip_to_join;
    skip_to_join.kind = FlowKind::branch;
    skip_to_join.target = Address{AddressSpaceId{"ram"}, entry + 4U};
    skip_to_join.has_fallthrough = false;
    skip_to_join.terminal = true;
    auto input = function_input(
        "mixed_read_paths", "ram", entry,
        {one_operation_instruction("mixed_read_paths", "ram", entry,
                                   operation(PcodeOpcode::int_equal, condition,
                                             {rdx, storage("const", 0U)})),
         one_operation_instruction("mixed_read_paths", "ram", entry + 1U,
                                   operation(PcodeOpcode::cbranch, std::nullopt,
                                             {storage("const", entry + 3U), condition}),
                                   conditional_flow("ram", entry + 3U)),
         one_operation_instruction("mixed_read_paths", "ram", entry + 2U,
                                   operation(PcodeOpcode::branch, std::nullopt,
                                             {storage("const", entry + 4U)}),
                                   skip_to_join),
         one_operation_instruction("mixed_read_paths", "ram", entry + 3U,
                                   operation(PcodeOpcode::copy, rcx, {storage("const", 7U)})),
         one_operation_instruction("mixed_read_paths", "ram", entry + 4U,
                                   operation(PcodeOpcode::copy, storage("register", 0U), {rcx})),
         one_operation_instruction("mixed_read_paths", "ram", entry + 5U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    const auto built = service.build_function(input);
    ASSERT_TRUE(built);
    const auto rcx_summary = service.local_may_read_input(input.function.key, rcx);
    const auto rdx_summary = service.local_may_read_input(input.function.key, rdx);
    ASSERT_TRUE(rcx_summary);
    ASSERT_TRUE(rdx_summary);
    EXPECT_EQ(rcx_summary->state, GlobalDfgProofState::may);
    EXPECT_EQ(rdx_summary->state, GlobalDfgProofState::must);
    const auto rcx_input_summary = std::ranges::find((*built)->input_summaries, rcx,
                                                      &GlobalDfgInputSummary::storage);
    ASSERT_NE(rcx_input_summary, (*built)->input_summaries.end());
    EXPECT_NE(rcx_input_summary->state, GlobalDfgProofState::must);
}

/// Verifies local input summaries name the original entry slice after values move through other registers.
/// The destination register is definitely written before its later use, so reporting it as an incoming input would
/// invent a dependency; both consuming operations must instead retain the source register's entry provenance.
TEST(GlobalDfgLocalGraph, InputSummaryTracksOriginalEntryThroughDerivedValues) {
    constexpr std::uint64_t entry = 0x2b40U;
    const auto rcx = storage("register", 0x08U, 8U);
    const auto rdx = storage("register", 0x10U, 8U);
    const auto rax = storage("register", 0x00U, 8U);
    const auto input = function_input(
        "derived_input_summary", "ram", entry,
        {one_operation_instruction("derived_input_summary", "ram", entry,
                                   operation(PcodeOpcode::copy, rcx, {rdx})),
         one_operation_instruction("derived_input_summary", "ram", entry + 1U,
                                   operation(PcodeOpcode::copy, rax, {rcx})),
         one_operation_instruction("derived_input_summary", "ram", entry + 2U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    const auto graph = service.build_function(input);
    ASSERT_TRUE(graph);

    const auto rcx_summary = service.local_may_read_input(input.function.key, rcx);
    const auto rdx_summary = service.local_may_read_input(input.function.key, rdx);
    ASSERT_TRUE(rcx_summary);
    ASSERT_TRUE(rdx_summary);
    EXPECT_EQ(rcx_summary->state, GlobalDfgProofState::proven_no);
    EXPECT_EQ(rdx_summary->state, GlobalDfgProofState::must);
    EXPECT_FALSE(std::ranges::any_of((*graph)->local_input_reads, [&](const auto& read) {
        return read.storage == rcx;
    }));
    EXPECT_TRUE(std::ranges::any_of((*graph)->local_input_reads, [&](const auto& read) {
        return read.storage == rdx;
    }));
}

/// Verifies a same-operation read/modify/write consumes the incoming value before its output kills that value.
/// The old transfer incorrectly split this operation into a read state and a separate killed state, weakening Must.
TEST(GlobalDfgLocalGraph, ReadModifyWriteConsumesIncomingValueBeforeWrite) {
    constexpr std::uint64_t entry = 0x2b50U;
    const auto rcx = storage("register", 0x08U, 8U);
    const auto input = function_input(
        "read_modify_write_summary", "ram", entry,
        {one_operation_instruction("read_modify_write_summary", "ram", entry,
                                   operation(PcodeOpcode::int_add, rcx, {rcx, storage("const", 1U, 8U)})),
         one_operation_instruction("read_modify_write_summary", "ram", entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    ASSERT_TRUE(service.build_function(input));
    const auto summary = service.local_may_read_input(input.function.key, rcx);
    ASSERT_TRUE(summary);
    EXPECT_EQ(summary->state, GlobalDfgProofState::must);
}

/// Verifies an eight-byte entry read also answers a query for a contained low four-byte slice.
/// Input-summary queries use byte-range overlap because callers can request a register alias absent from the graph's
/// exact raw-operand widths.
TEST(GlobalDfgLocalGraph, WiderInputReadCoversNarrowerSummaryQuery) {
    constexpr std::uint64_t entry = 0x2b60U;
    const auto rcx = storage("register", 0x08U, 8U);
    const auto rcx_low = storage("register", 0x08U, 4U);
    const auto rax = storage("register", 0x00U, 8U);
    const auto input = function_input(
        "wide_input_summary", "ram", entry,
        {one_operation_instruction("wide_input_summary", "ram", entry,
                                   operation(PcodeOpcode::copy, rax, {rcx})),
         one_operation_instruction("wide_input_summary", "ram", entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    ASSERT_TRUE(service.build_function(input));
    const auto summary = service.local_may_read_input(input.function.key, rcx_low);
    ASSERT_TRUE(summary);
    EXPECT_EQ(summary->state, GlobalDfgProofState::must);
}

/// Verifies reading only the high half of a register cannot prove a low-half entry query was consumed.
/// The later full-width overwrite intentionally creates a wider tracked summary, which must not smear high-byte use
/// into the disjoint low-byte range.
TEST(GlobalDfgLocalGraph, HighSliceReadDoesNotProveDisjointLowSlice) {
    constexpr std::uint64_t entry = 0x2b68U;
    const auto full = storage("register", 0x200U, 8U);
    const auto low = storage("register", 0x200U, 4U);
    const auto high = storage("register", 0x204U, 4U);
    const auto sink = storage("unique", 0x38U, 4U);
    const auto input = function_input(
        "disjoint_input_slices", "ram", entry,
        {one_operation_instruction("disjoint_input_slices", "ram", entry,
                                   operation(PcodeOpcode::copy, sink, {high})),
         one_operation_instruction("disjoint_input_slices", "ram", entry + 1U,
                                   operation(PcodeOpcode::copy, full, {storage("const", 0U, 8U)})),
         one_operation_instruction("disjoint_input_slices", "ram", entry + 2U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    ASSERT_TRUE(service.build_function(input));
    const auto summary = service.local_may_read_input(input.function.key, low);
    ASSERT_TRUE(summary);
    EXPECT_EQ(summary->state, GlobalDfgProofState::proven_no);
}

/// Verifies an unreachable consumer does not turn an unused entry into a MayReadInput result.
/// The unconditional branch bypasses the only RAX use, so only reachable data-flow states may contribute to proof.
TEST(GlobalDfgLocalGraph, UnreachableInputReadDoesNotAffectSummary) {
    constexpr std::uint64_t entry = 0x2b70U;
    const auto rax = storage("register", 0x00U, 8U);
    const auto sink = storage("unique", 0x20U, 8U);
    auto skip_consumer = branch_flow("ram", entry + 2U);
    const auto input = function_input(
        "unreachable_input_summary", "ram", entry,
        {one_operation_instruction("unreachable_input_summary", "ram", entry,
                                   operation(PcodeOpcode::branch, std::nullopt,
                                             {storage("const", entry + 2U)}), skip_consumer),
         one_operation_instruction("unreachable_input_summary", "ram", entry + 1U,
                                   operation(PcodeOpcode::copy, sink, {rax})),
         one_operation_instruction("unreachable_input_summary", "ram", entry + 2U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    ASSERT_TRUE(service.build_function(input));
    const auto summary = service.local_may_read_input(input.function.key, rax);
    ASSERT_TRUE(summary);
    EXPECT_EQ(summary->state, GlobalDfgProofState::proven_no);
}

/// Verifies a reachable infinite loop that can avoid a later consumer weakens MustReadInput to May.
/// The branch's fallthrough cycles forever while its taken edge reaches the sole RAX use and return.
TEST(GlobalDfgLocalGraph, InfiniteUnreadPathPreventsMustInputSummary) {
    constexpr std::uint64_t entry = 0x2b80U;
    const auto rax = storage("register", 0x00U, 8U);
    const auto condition = storage("register", 0x90U, 1U);
    const auto sink = storage("unique", 0x28U, 8U);
    auto loop_back = branch_flow("ram", entry);
    const auto input = function_input(
        "infinite_input_path", "ram", entry,
        {one_operation_instruction("infinite_input_path", "ram", entry,
                                   operation(PcodeOpcode::cbranch, std::nullopt,
                                             {storage("const", entry + 2U), condition}),
                                   conditional_flow("ram", entry + 2U)),
         one_operation_instruction("infinite_input_path", "ram", entry + 1U,
                                   operation(PcodeOpcode::branch, std::nullopt,
                                             {storage("const", entry)}), loop_back),
         one_operation_instruction("infinite_input_path", "ram", entry + 2U,
                                   operation(PcodeOpcode::copy, sink, {rax})),
         one_operation_instruction("infinite_input_path", "ram", entry + 3U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    ASSERT_TRUE(service.build_function(input));
    const auto summary = service.local_may_read_input(input.function.key, rax);
    ASSERT_TRUE(summary);
    EXPECT_EQ(summary->state, GlobalDfgProofState::may);
}

/// Verifies an opaque call keeps a demanded entry slice Unknown when the post-call local use has no proven origin.
/// The call can consume, preserve, or overwrite RCX, so a local summary cannot incorrectly report ProvenNo or Must.
TEST(GlobalDfgLocalGraph, UnknownCallKeepsInputSummaryUnknown) {
    constexpr std::uint64_t entry = 0x2b90U;
    constexpr std::uint64_t unknown_target = 0x9900U;
    const auto rcx = storage("register", 0x08U, 8U);
    const auto rax = storage("register", 0x00U, 8U);
    const auto input = function_input(
        "opaque_call_input_summary", "ram", entry,
        {one_operation_instruction("opaque_call_input_summary", "ram", entry,
                                   operation(PcodeOpcode::call, std::nullopt,
                                             {storage("const", unknown_target)}),
                                   FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, unknown_target},
                                            std::nullopt, true, false}),
         one_operation_instruction("opaque_call_input_summary", "ram", entry + 1U,
                                   operation(PcodeOpcode::copy, rax, {rcx})),
         one_operation_instruction("opaque_call_input_summary", "ram", entry + 2U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    const auto graph = service.build_function(input);
    ASSERT_TRUE(graph);
    EXPECT_TRUE(std::ranges::any_of((*graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::call_effect && value.storage == rcx;
    }));
    const auto local = service.local_may_read_input(input.function.key, rcx);
    ASSERT_TRUE(local);
    EXPECT_EQ(local->state, GlobalDfgProofState::unknown);
    const auto effective = service.effective_may_read_input(input.function.key, rcx);
    ASSERT_TRUE(effective);
    EXPECT_EQ(effective->state, GlobalDfgProofState::unknown);
}

/// Verifies direct known preserving targets refine an unresolved call barrier in the resolved view only.
TEST(GlobalDfgCallBoundary, KnownPreservingTargetRefinesCallOutputWithoutRebuilding) {
    constexpr std::uint64_t caller_entry = 0x3000U;
    constexpr std::uint64_t callee_entry = 0x4000U;
    const auto rcx = storage("register", 0x08U);
    const auto rax = storage("register", 0x00U);
    auto callee = function_input(
        "preserving_callee", "ram", callee_entry,
        {one_operation_instruction("preserving_callee", "ram", callee_entry,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}),
                                   return_flow())});
    auto caller = function_input(
        "preserving_caller", "ram", caller_entry,
        {one_operation_instruction("preserving_caller", "ram", caller_entry,
                                   operation(PcodeOpcode::copy, rcx, {storage("const", 100U)})),
         one_operation_instruction("preserving_caller", "ram", caller_entry + 1U,
                                   operation(PcodeOpcode::call, std::nullopt,
                                             {storage("const", callee_entry)}),
                                   FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, callee_entry},
                                            std::nullopt, true, false}),
         one_operation_instruction("preserving_caller", "ram", caller_entry + 2U,
                                   operation(PcodeOpcode::copy, rax, {rcx})),
         one_operation_instruction("preserving_caller", "ram", caller_entry + 3U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    const auto callee_graph = service.build_function(callee);
    ASSERT_TRUE(callee_graph);
    const auto caller_graph = service.build_function(caller);
    ASSERT_TRUE(caller_graph);
    const auto* call = find_direct_call(**caller_graph, callee_entry);
    ASSERT_NE(call, nullptr);
    const auto stable_id = (*caller_graph)->operations.front().id;
    const auto output = service.resolve_call_output(call->id, GlobalDfgLocation{rcx, false, {}});
    ASSERT_TRUE(output);
    ASSERT_FALSE(output->has_unresolved_remainder);
    ASSERT_EQ(output->alternatives.size(), 1U);
    ASSERT_EQ(output->alternatives.front().value.kind, GlobalDfgValueKind::operation_output);
    ASSERT_TRUE(output->alternatives.front().value.value_id);
    const auto resolved_definition = std::ranges::find(
        (*caller_graph)->values, *output->alternatives.front().value.value_id, &GlobalDfgValue::id);
    ASSERT_NE(resolved_definition, (*caller_graph)->values.end());
    ASSERT_TRUE(resolved_definition->defining_operation);
    const auto resolved_copy = std::ranges::find((*caller_graph)->operations, *resolved_definition->defining_operation,
                                                  &GlobalDfgOperation::id);
    ASSERT_NE(resolved_copy, (*caller_graph)->operations.end());
    EXPECT_EQ(resolved_copy->low_pcode.opcode, PcodeOpcode::copy);
    EXPECT_EQ(resolved_copy->low_pcode.inputs.front().space.name(), "const");
    EXPECT_EQ(resolved_copy->low_pcode.inputs.front().offset, 100U);
    const auto use = std::ranges::find_if((*caller_graph)->operations, [&](const GlobalDfgOperation& operation) {
        return operation.low_pcode.output == std::optional<StorageLocation>{rax};
    });
    ASSERT_NE(use, (*caller_graph)->operations.end());
    const auto reaching_after_call = service.resolve_value_at(
        caller.function.key, GlobalDfgProgramPoint{use->id, GlobalDfgPointPosition::before},
        GlobalDfgLocation{rcx, false, {}});
    ASSERT_TRUE(reaching_after_call);
    ASSERT_FALSE(reaching_after_call->has_unresolved_remainder);
    ASSERT_EQ(reaching_after_call->alternatives.size(), 1U);
    EXPECT_TRUE(reaching_after_call->alternatives.front().guard.starts_with("target("));
    EXPECT_EQ(reaching_after_call->alternatives.front().value.kind, GlobalDfgValueKind::operation_output);
    EXPECT_EQ(reaching_after_call->alternatives.front().value.value_id,
              std::optional<GlobalDfgId>{resolved_definition->id});
    const auto after = service.get_local_graph(caller.function.key);
    ASSERT_TRUE(after);
    EXPECT_EQ(after->get(), caller_graph->get());
    EXPECT_EQ((*after)->operations.front().id, stable_id);
}

/// Verifies rebuilding a caller invalidates its old call overlay and resolves a newly installed exact callee write.
/// Revision-bearing call-site IDs reject the old handle, while the replacement must expose the new SSA definition.
TEST(GlobalDfgCallBoundary, BodyMutationInvalidatesCallTargetOverlay) {
    constexpr std::uint64_t caller_entry = 0x3a00U;
    constexpr std::uint64_t preserving_entry = 0x3b00U;
    constexpr std::uint64_t writing_entry = 0x3c00U;
    const auto rcx = storage("register", 0x08U);
    const auto rax = storage("register", 0x00U);
    auto preserving = function_input(
        "mutation_preserving_target", "ram", preserving_entry,
        {one_operation_instruction("mutation_preserving_target", "ram", preserving_entry,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    auto writing = function_input(
        "mutation_writing_target", "ram", writing_entry,
        {one_operation_instruction("mutation_writing_target", "ram", writing_entry,
                                   operation(PcodeOpcode::copy, rcx, {storage("const", 0x200U)})),
         one_operation_instruction("mutation_writing_target", "ram", writing_entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    auto caller = function_input(
        "mutation_target_caller", "ram", caller_entry,
        {one_operation_instruction("mutation_target_caller", "ram", caller_entry,
                                   operation(PcodeOpcode::copy, rcx, {storage("const", 0x100U)})),
         one_operation_instruction("mutation_target_caller", "ram", caller_entry + 1U,
                                   operation(PcodeOpcode::call, std::nullopt,
                                             {storage("const", preserving_entry)}),
                                   FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, preserving_entry},
                                            std::nullopt, true, false}),
         one_operation_instruction("mutation_target_caller", "ram", caller_entry + 2U,
                                   operation(PcodeOpcode::copy, rax, {rcx})),
         one_operation_instruction("mutation_target_caller", "ram", caller_entry + 3U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    ASSERT_TRUE(service.build_function(preserving));
    const auto writing_graph = service.build_function(writing);
    ASSERT_TRUE(writing_graph);
    const auto writing_definition = std::ranges::find_if((*writing_graph)->operations, [&](const auto& item) {
        return item.low_pcode.output == std::optional<StorageLocation>{rcx};
    });
    ASSERT_NE(writing_definition, (*writing_graph)->operations.end());
    const auto original = service.build_function(caller);
    ASSERT_TRUE(original);
    const auto* original_call = find_direct_call(**original, preserving_entry);
    ASSERT_NE(original_call, nullptr);
    const std::string stable_call_id = original_call->id;
    ASSERT_TRUE(service.update_call_targets(stable_call_id, {preserving.function.key}, false));

    const auto before = service.resolve_call_output(stable_call_id, GlobalDfgLocation{rcx, false, {}});
    ASSERT_TRUE(before);
    ASSERT_FALSE(before->has_unresolved_remainder);
    ASSERT_EQ(before->alternatives.size(), 1U);
    ASSERT_EQ(before->alternatives.front().value.kind, GlobalDfgValueKind::operation_output);

    // Rebuild with a new machine target; the graph revision must also create a new call-site identity.
    caller.body_revision = 2U;
    caller.instructions[1].pcode.operations.front().inputs.front() = storage("const", writing_entry);
    caller.instructions[1].flow =
        FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, writing_entry}, std::nullopt, true, false};
    const auto replacement = service.build_function(caller);
    ASSERT_TRUE(replacement);
    const auto* replacement_call = find_direct_call(**replacement, writing_entry);
    ASSERT_NE(replacement_call, nullptr);
    EXPECT_NE(replacement_call->id, stable_call_id);
    EXPECT_EQ(replacement_call->direct_target, writing_entry);

    const auto stale = service.resolve_call_output(stable_call_id, GlobalDfgLocation{rcx, false, {}});
    EXPECT_FALSE(stale) << "A call-site handle from the previous graph revision must not be reinterpreted";
    const auto after = service.resolve_call_output(replacement_call->id, GlobalDfgLocation{rcx, false, {}});
    ASSERT_TRUE(after);
    EXPECT_FALSE(after->has_unresolved_remainder) << after->incomplete_reason;
    EXPECT_TRUE(std::ranges::any_of(after->alternatives, [&](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::operation_output &&
               alternative.value.function == writing.function.key &&
               alternative.value.value_id == writing_definition->output;
    }));
    EXPECT_FALSE(std::ranges::any_of(after->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::unknown;
    }));
    const auto old_definition = (*original)->operations.front().output;
    EXPECT_FALSE(std::ranges::any_of(after->alternatives, [&](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::operation_output &&
               alternative.value.value_id == old_definition;
    }));
}

/// Verifies a callee cannot inherit a preservation claim through an unresolved nested call.
/// Its declared profile lists the queried register as preserved, but the inner call target remains unknown.
TEST(GlobalDfgCallBoundary, UnknownNestedCallCannotClaimPreservation) {
    constexpr std::uint64_t caller_entry = 0x3f00U;
    constexpr std::uint64_t wrapper_entry = 0x3f80U;
    const auto rcx = storage("register", 0x08U);
    const auto hidden_target = storage("const", 0x9f00U);
    GlobalDfgMachineEffectProfile wrapper_profile;
    wrapper_profile.id = "fixture-established-profile";
    wrapper_profile.return_address_size = 8U;
    wrapper_profile.stack_pointer = storage("register", 0x20U);
    wrapper_profile.preserved_storage.push_back(rcx);
    wrapper_profile.convention_is_established = true;
    auto wrapper = function_input(
        "nested_unknown_wrapper", "ram", wrapper_entry,
        {one_operation_instruction("nested_unknown_wrapper", "ram", wrapper_entry,
                                   operation(PcodeOpcode::call, std::nullopt, {hidden_target}),
                                   FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, hidden_target.offset},
                                            std::nullopt, true, false}),
         one_operation_instruction("nested_unknown_wrapper", "ram", wrapper_entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())},
        wrapper_profile);
    auto caller = function_input(
        "nested_unknown_caller", "ram", caller_entry,
        {one_operation_instruction("nested_unknown_caller", "ram", caller_entry,
                                   operation(PcodeOpcode::copy, rcx, {storage("const", 100U)})),
         one_operation_instruction("nested_unknown_caller", "ram", caller_entry + 1U,
                                   operation(PcodeOpcode::call, std::nullopt,
                                             {storage("const", wrapper_entry)}),
                                   FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, wrapper_entry},
                                            std::nullopt, true, false}),
         one_operation_instruction("nested_unknown_caller", "ram", caller_entry + 2U,
                                   operation(PcodeOpcode::copy, storage("register", 0U), {rcx})),
         one_operation_instruction("nested_unknown_caller", "ram", caller_entry + 3U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    ASSERT_TRUE(service.build_function(wrapper));
    const auto caller_graph = service.build_function(caller);
    ASSERT_TRUE(caller_graph);
    const auto call = find_direct_call(**caller_graph, wrapper_entry);
    ASSERT_NE(call, nullptr);
    const auto output = service.resolve_call_output(call->id, GlobalDfgLocation{rcx, false, {}});
    ASSERT_TRUE(output);
    EXPECT_TRUE(output->has_unresolved_remainder);
    EXPECT_EQ(output->incomplete_reason, "residual_unknown_call_target");
    EXPECT_TRUE(std::ranges::any_of(output->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::unknown;
    }));
    auto omit_unknown_policy = GlobalDfgQueryPolicy{};
    omit_unknown_policy.include_unknown_remainders = false;
    const auto omitted_unknown = service.resolve_call_output(
        call->id, GlobalDfgLocation{rcx, false, {}}, omit_unknown_policy);
    ASSERT_TRUE(omitted_unknown);
    EXPECT_TRUE(omitted_unknown->has_unresolved_remainder);
    EXPECT_EQ(omitted_unknown->incomplete_reason, "residual_unknown_call_target");
    EXPECT_TRUE(std::ranges::none_of(omitted_unknown->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::unknown;
    }));
    EXPECT_FALSE(std::ranges::any_of(output->alternatives, [](const auto& alternative) {
        return alternative.value.constant_value == std::optional<std::uint64_t>{100U};
    })) << "the caller's old value cannot bypass the unresolved nested call effect";
}

/// Verifies a known callee write is a hard reaching-state barrier for the caller's pre-call constant.
/// The exact post-call definition must replace the old value without an artificial unknown remainder.
TEST(GlobalDfgCallBoundary, DefiniteCalleeWriteStopsOlderCallerDefinition) {
    constexpr std::uint64_t caller_entry = 0x4ff0U;
    constexpr std::uint64_t callee_entry = 0x4fe0U;
    const auto rcx = storage("register", 0x08U, 8U);
    const auto rax = storage("register", 0x00U, 8U);
    const auto callee = function_input(
        "definitely_writes_rcx", "ram", callee_entry,
        {one_operation_instruction("definitely_writes_rcx", "ram", callee_entry,
                                   operation(PcodeOpcode::copy, rcx, {storage("const", 200U, 8U)})),
         one_operation_instruction("definitely_writes_rcx", "ram", callee_entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    const auto caller = function_input(
        "known_call_clobber", "ram", caller_entry,
        {one_operation_instruction("known_call_clobber", "ram", caller_entry,
                                   operation(PcodeOpcode::copy, rcx, {storage("const", 100U, 8U)})),
         one_operation_instruction("known_call_clobber", "ram", caller_entry + 1U,
                                   operation(PcodeOpcode::call, std::nullopt, {storage("const", callee_entry)}),
                                   FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, callee_entry},
                                            std::nullopt, true, false}),
         one_operation_instruction("known_call_clobber", "ram", caller_entry + 2U,
                                   operation(PcodeOpcode::copy, rax, {rcx})),
         one_operation_instruction("known_call_clobber", "ram", caller_entry + 3U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    const auto callee_graph = service.build_function(callee);
    ASSERT_TRUE(callee_graph);
    const auto callee_definition = std::ranges::find_if((*callee_graph)->operations, [&](const auto& item) {
        return item.low_pcode.output == std::optional<StorageLocation>{rcx};
    });
    ASSERT_NE(callee_definition, (*callee_graph)->operations.end());
    const auto graph = service.build_function(caller);
    ASSERT_TRUE(graph);
    const auto use = std::ranges::find_if((*graph)->operations, [&](const auto& operation) {
        return operation.low_pcode.output == std::optional<StorageLocation>{rax};
    });
    ASSERT_NE(use, (*graph)->operations.end());
    const auto output = service.resolve_value_at(
        caller.function.key, GlobalDfgProgramPoint{use->id, GlobalDfgPointPosition::before},
        GlobalDfgLocation{rcx, false, {}});
    ASSERT_TRUE(output);
    EXPECT_FALSE(output->has_unresolved_remainder) << output->incomplete_reason;
    EXPECT_TRUE(std::ranges::any_of(output->alternatives, [&](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::operation_output &&
               alternative.value.function == callee.function.key &&
               alternative.value.value_id == callee_definition->output;
    }));
    EXPECT_FALSE(std::ranges::any_of(output->alternatives, [](const auto& alternative) {
        return alternative.value.constant_value == std::optional<std::uint64_t>{100U};
    })) << "a known callee write replaces the caller's old RCX value on this path";
}

/// Verifies one indirect call widens before target discovery and narrows when an exhaustive preserving target is added.
/// Removing that set restores the unknown effect without rebuilding or renumbering the immutable caller graph.
TEST(GlobalDfgCallBoundary, TargetSetCanGrowAndShrinkWithoutRebuilding) {
    constexpr std::uint64_t caller_entry = 0x4100U;
    constexpr std::uint64_t callee_entry = 0x4200U;
    const auto rcx = storage("register", 0x08U);
    const auto target = storage("unique", 0x20U);
    FlowInfo indirect_flow;
    indirect_flow.kind = FlowKind::indirect_call;
    indirect_flow.indirect_target = target;
    auto caller = function_input(
        "target_set_caller", "ram", caller_entry,
        {one_operation_instruction("target_set_caller", "ram", caller_entry,
                                   operation(PcodeOpcode::copy, rcx, {storage("const", 100U)})),
         one_operation_instruction("target_set_caller", "ram", caller_entry + 1U,
                                   operation(PcodeOpcode::call_ind, std::nullopt, {target}), indirect_flow),
         one_operation_instruction("target_set_caller", "ram", caller_entry + 2U,
                                   operation(PcodeOpcode::copy, storage("register", 0U), {rcx})),
         one_operation_instruction("target_set_caller", "ram", caller_entry + 3U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}),
                                   return_flow())});
    auto callee = function_input(
        "target_set_callee", "ram", callee_entry,
        {one_operation_instruction("target_set_callee", "ram", callee_entry,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    const auto callee_graph = service.build_function(callee);
    ASSERT_TRUE(callee_graph);
    const auto caller_graph = service.build_function(caller);
    ASSERT_TRUE(caller_graph);
    const auto call = std::ranges::find_if((*caller_graph)->call_boundaries, [](const auto& boundary) {
        return boundary.kind == GlobalDfgCallKind::indirect;
    });
    ASSERT_NE(call, (*caller_graph)->call_boundaries.end());
    const auto before = service.resolve_call_output(call->id, GlobalDfgLocation{rcx, false, {}});
    ASSERT_TRUE(before);
    EXPECT_TRUE(before->has_unresolved_remainder);

    const auto added_revision = service.update_call_targets(call->id, {callee.function.key}, false);
    ASSERT_TRUE(added_revision);
    const auto refined = service.resolve_call_output(call->id, GlobalDfgLocation{rcx, false, {}});
    ASSERT_TRUE(refined);
    EXPECT_FALSE(refined->has_unresolved_remainder);
    EXPECT_EQ(refined->alternatives.size(), 1U);

    const auto removed_revision = service.update_call_targets(call->id, {}, true);
    ASSERT_TRUE(removed_revision);
    EXPECT_GT(*removed_revision, *added_revision);
    const auto widened = service.resolve_call_output(call->id, GlobalDfgLocation{rcx, false, {}});
    ASSERT_TRUE(widened);
    EXPECT_TRUE(widened->has_unresolved_remainder);
    const auto after = service.get_local_graph(caller.function.key);
    ASSERT_TRUE(after);
    EXPECT_EQ(after->get(), caller_graph->get());
}

/// Verifies a partial indirect target set retains a preserving candidate and an explicit residual unknown effect.
/// The known candidate contributes its caller value, but incomplete target coverage prevents a complete result.
/// Verifies replaceable analysis-owned target facts merge with manual facts, retract cleanly, and stay derived.
/// The test protects canonical local CALLIND graphs while target-only publications update cross-function queries.
TEST(GlobalDfgCallBoundary, AnalysisOwnedTargetSourcesMergeAndRetractAtomically) {
    constexpr std::uint64_t caller_entry = 0x65a0U;
    const auto indirect = storage("unique", 0x28U);
    FlowInfo call_flow;
    call_flow.kind = FlowKind::indirect_call;
    call_flow.indirect_target = indirect;
    const auto make_target = [](const std::string& name, std::uint64_t entry) {
        return function_input(name, "ram", entry,
                              {one_operation_instruction(name, "ram", entry,
                                                         operation(PcodeOpcode::return_op, std::nullopt,
                                                                   {storage("const", 0U)}),
                                                         return_flow())});
    };
    const auto first = make_target("analysis_overlay_first", 0x65b0U);
    const auto second = make_target("analysis_overlay_second", 0x65c0U);
    const auto external = make_target("analysis_overlay_external", 0x65d0U);
    const auto caller = function_input(
        "analysis_overlay_caller", "ram", caller_entry,
        {one_operation_instruction("analysis_overlay_caller", "ram", caller_entry,
                                   operation(PcodeOpcode::call_ind, std::nullopt, {indirect}), call_flow),
         one_operation_instruction("analysis_overlay_caller", "ram", caller_entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});

    GlobalDataFlowService service;
    telemetry::SpanCaptureScope spans;
    ASSERT_TRUE(service.build_function(first));
    ASSERT_TRUE(service.build_function(second));
    ASSERT_TRUE(service.build_function(external));
    const auto caller_graph = service.build_function(caller);
    ASSERT_TRUE(caller_graph);
    const auto call = std::ranges::find_if((*caller_graph)->call_boundaries, [](const auto& boundary) {
        return boundary.kind == GlobalDfgCallKind::indirect;
    });
    ASSERT_NE(call, (*caller_graph)->call_boundaries.end());

    const auto initial_revision = service.get_function_inventory_snapshot().target_snapshot_version;
    const auto first_source = service.replace_analysis_call_targets(
        "semantic-model.static-dispatch.v1",
        {GlobalDfgAnalysisCallTargetFact{call->id, {first.function.key}, {}, true}});
    ASSERT_TRUE(first_source);
    const auto repeated_source = service.replace_analysis_call_targets(
        "semantic-model.static-dispatch.v1",
        {GlobalDfgAnalysisCallTargetFact{call->id, {first.function.key}, {}, true}});
    ASSERT_TRUE(repeated_source);
    EXPECT_EQ(*repeated_source, *first_source) << "An exact producer replay must preserve the target epoch";
    EXPECT_GT(*first_source, initial_revision);

    const auto second_source = service.replace_analysis_call_targets(
        "semantic-model.secondary-dispatch.v1",
        {GlobalDfgAnalysisCallTargetFact{call->id, {second.function.key}, {}, true}});
    ASSERT_TRUE(second_source);
    auto targets = service.get_call_targets(call->id);
    ASSERT_TRUE(targets);
    EXPECT_TRUE(targets->explicit_overlay);
    EXPECT_TRUE(targets->residual_unknown);
    EXPECT_EQ(targets->functions,
              (std::vector<FunctionKey>{first.function.key, second.function.key}));

    // Source-owned rows are derived and intentionally absent from portable graph snapshots.
    const auto encoded = service.save_portable_snapshot();
    ASSERT_TRUE(encoded);
    GlobalDataFlowService restored;
    ASSERT_TRUE(restored.load_portable_snapshot(*encoded));
    const auto restored_caller = restored.get_local_graph(caller.function.key);
    ASSERT_TRUE(restored_caller);
    const auto restored_call = std::ranges::find_if((*restored_caller)->call_boundaries, [](const auto& boundary) {
        return boundary.kind == GlobalDfgCallKind::indirect;
    });
    ASSERT_NE(restored_call, (*restored_caller)->call_boundaries.end());
    const auto restored_targets = restored.get_call_targets(restored_call->id);
    ASSERT_TRUE(restored_targets);
    EXPECT_TRUE(restored_targets->functions.empty());
    EXPECT_TRUE(restored_targets->residual_unknown);

    // A manual producer remains an independent source; analysis facts augment rather than overwrite it.
    ASSERT_TRUE(service.update_call_targets(call->id, {external.function.key}, true));
    targets = service.get_call_targets(call->id);
    ASSERT_TRUE(targets);
    EXPECT_EQ(targets->functions,
              (std::vector<FunctionKey>{external.function.key, first.function.key, second.function.key}));
    EXPECT_TRUE(targets->residual_unknown);

    // Failed validation must not remove the producer's previously accepted complete row set.
    const auto invalid_replacement = service.replace_analysis_call_targets(
        "semantic-model.static-dispatch.v1",
        {GlobalDfgAnalysisCallTargetFact{"missing-call-site", {first.function.key}, {}, true}});
    ASSERT_FALSE(invalid_replacement);
    targets = service.get_call_targets(call->id);
    ASSERT_TRUE(targets);
    EXPECT_EQ(targets->functions.size(), 3U);

    ASSERT_TRUE(service.replace_analysis_call_targets("semantic-model.static-dispatch.v1", {}));
    targets = service.get_call_targets(call->id);
    ASSERT_TRUE(targets);
    EXPECT_EQ(targets->functions,
              (std::vector<FunctionKey>{external.function.key, second.function.key}));
    ASSERT_TRUE(service.replace_analysis_call_targets("semantic-model.secondary-dispatch.v1", {}));
    targets = service.get_call_targets(call->id);
    ASSERT_TRUE(targets);
    EXPECT_EQ(targets->functions, (std::vector<FunctionKey>{external.function.key}));

    const auto publish_span = std::ranges::find(spans.spans(),
                                                "global_dfg.service.replace_analysis_call_targets",
                                                &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(publish_span, spans.spans().end());
    EXPECT_TRUE(std::ranges::any_of(publish_span->attributes, [](const telemetry::Field& field) {
        return field.key == "recode.global_dfg.analysis_target_action" &&
               std::holds_alternative<std::string>(field.value) &&
               std::get<std::string>(field.value) == "replaced";
    }));
}

/// Verifies query-local CALLIND target views replace shared analysis rows without publishing into the service.
/// Candidate-specific call-output summaries must follow the selected immutable view, and a changed base revision
/// must reject the stale view instead of silently mixing target epochs. Forward slices must follow the same view.
TEST(GlobalDfgCallBoundary, QueryTargetOverlaysAreIsolatedAndRevisionPinned) {
    telemetry::SpanCaptureScope spans;
    constexpr std::uint64_t caller_entry = 0x65e0U;
    constexpr std::uint64_t first_entry = 0x65f0U;
    constexpr std::uint64_t second_entry = 0x6600U;
    constexpr std::uint64_t third_entry = 0x6610U;
    constexpr std::uint64_t manual_entry = 0x6620U;
    const auto rcx = storage("register", 0x08U, 8U);
    const auto indirect = storage("unique", 0x30U, 8U);
    FlowInfo call_flow;
    call_flow.kind = FlowKind::indirect_call;
    call_flow.indirect_target = indirect;

    /// Builds either a preserving callee or one that replaces RCX, allowing the query result to reveal target choice.
    /// @param name Stable function name used by the fixture and target assertions.
    /// @param entry Exact code address used to distinguish the installed function body.
    /// @param write_rcx Optional constant written to the Microsoft x64 first integer argument register.
    /// @return Complete Low P-code function input for the selected behavior.
    const auto make_target = [&](std::string name, std::uint64_t entry,
                                 std::optional<std::uint64_t> write_rcx) {
        std::vector<Instruction> instructions;
        if (write_rcx) {
            // Read-modify-write gives the target a real RCX dependency, so forward traversal must enter this body.
            const auto adjusted_rcx = storage("unique", entry + 0x80U, 8U);
            instructions.push_back(one_operation_instruction(
                name, "ram", entry,
                operation(PcodeOpcode::int_add, adjusted_rcx, {rcx, storage("const", *write_rcx, 8U)})));
            instructions.push_back(one_operation_instruction(
                name, "ram", entry + 1U, operation(PcodeOpcode::copy, rcx, {adjusted_rcx})));
        }
        instructions.push_back(one_operation_instruction(
            name, "ram", entry + (write_rcx ? 2U : 0U),
            operation(PcodeOpcode::copy, storage("register", 0U, 8U), {storage("const", entry, 8U)})));
        instructions.push_back(one_operation_instruction(
            name, "ram", entry + (write_rcx ? 3U : 1U),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()));
        return function_input(std::move(name), "ram", entry, std::move(instructions));
    };

    const auto first = make_target("query_overlay_first", first_entry, std::nullopt);
    const auto second = make_target("query_overlay_second", second_entry, 0x22U);
    const auto third = make_target("query_overlay_third", third_entry, 0x33U);
    const auto manual = make_target("query_overlay_manual", manual_entry, 0x44U);
    const auto caller = function_input(
        "query_overlay_caller", "ram", caller_entry,
        {one_operation_instruction("query_overlay_caller", "ram", caller_entry,
                                   operation(PcodeOpcode::copy, rcx, {storage("const", 0x11U, 8U)})),
         one_operation_instruction("query_overlay_caller", "ram", caller_entry + 1U,
                                   operation(PcodeOpcode::call_ind, std::nullopt, {indirect}), call_flow),
         one_operation_instruction("query_overlay_caller", "ram", caller_entry + 2U,
                                   operation(PcodeOpcode::copy, storage("register", 0U, 8U), {rcx})),
         one_operation_instruction("query_overlay_caller", "ram", caller_entry + 3U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U, 8U)}), return_flow())});

    GlobalDataFlowService service;
    ASSERT_TRUE(service.build_function(first));
    ASSERT_TRUE(service.build_function(second));
    ASSERT_TRUE(service.build_function(third));
    ASSERT_TRUE(service.build_function(manual));
    const auto caller_graph = service.build_function(caller);
    ASSERT_TRUE(caller_graph);
    const auto call = std::ranges::find_if((*caller_graph)->call_boundaries, [](const auto& boundary) {
        return boundary.kind == GlobalDfgCallKind::indirect;
    });
    ASSERT_NE(call, (*caller_graph)->call_boundaries.end());

    ASSERT_TRUE(service.replace_analysis_call_targets(
        "query-overlay-shared-source.v1",
        {GlobalDfgAnalysisCallTargetFact{call->id, {first.function.key}, {}, false}}));
    const auto inventory = service.get_function_inventory_snapshot();
    const auto pinned_revision = inventory.target_snapshot_version;

    /// Creates one deterministic view with an isolated candidate and the same pinned service revision.
    /// @param identity Stable session identifier used to prevent cache reuse across independent views.
    /// @param epoch Revision local to the view, independent of service mutations.
    /// @param target Candidate body selected by this view.
    /// @return Immutable query policy carrying the analysis-local target row.
    const auto make_policy = [&](std::string identity, std::uint64_t epoch,
                                 const GlobalDfgFunctionInput& target) {
        auto overlay = std::make_shared<GlobalDfgQueryAnalysisTargetOverlay>();
        overlay->session_identity = identity;
        overlay->source_target_snapshot_version = pinned_revision;
        overlay->epoch = epoch;
        overlay->facts_by_call_site.emplace(
            call->id, GlobalDfgAnalysisCallTargetFact{call->id, {target.function.key}, {}, false});
        rebuild_global_dfg_query_target_reverse_index(*overlay);
        auto environment = std::make_shared<GlobalDfgQueryTargetEnvironment>();
        environment->session_identity = identity + "-environment";
        environment->service_instance = inventory.service_instance;
        environment->target_snapshot_version = inventory.target_snapshot_version;
        environment->machine_data_snapshot_version = inventory.machine_data_snapshot_version;
        environment->analysis_target_overlay = overlay;
        GlobalDfgQueryPolicy policy;
        policy.expected_graph_version = (*caller_graph)->graph_version;
        policy.bind_target_environment(std::move(environment));
        return policy;
    };
    const auto second_policy = make_policy("query-view-second", 1U, second);
    const auto third_policy = make_policy("query-view-third", 9U, third);
    // Query-local target facts must be discoverable in reverse by function entry without rescanning every row.
    ASSERT_EQ(second_policy.analysis_target_overlay->call_sites_by_candidate_entry.at(second.function.key.entry),
              (std::vector<GlobalDfgCallSiteId>{call->id}));
    ASSERT_EQ(third_policy.analysis_target_overlay->call_sites_by_candidate_entry.at(third.function.key.entry),
              (std::vector<GlobalDfgCallSiteId>{call->id}));

    const auto shared_snapshot = service.get_call_site_snapshot(call->id);
    ASSERT_TRUE(shared_snapshot);
    ASSERT_EQ(shared_snapshot->targets.functions, (std::vector<FunctionKey>{first.function.key}));
    const auto second_snapshot = service.get_call_site_snapshot(call->id, second_policy);
    const auto third_snapshot = service.get_call_site_snapshot(call->id, third_policy);
    ASSERT_TRUE(second_snapshot);
    ASSERT_TRUE(third_snapshot);
    EXPECT_EQ(second_snapshot->targets.functions, (std::vector<FunctionKey>{second.function.key}));
    EXPECT_EQ(third_snapshot->targets.functions, (std::vector<FunctionKey>{third.function.key}));
    EXPECT_FALSE(second_snapshot->targets.residual_unknown);
    EXPECT_FALSE(third_snapshot->targets.residual_unknown);

    auto foreign_environment = std::make_shared<GlobalDfgQueryTargetEnvironment>(
        *second_policy.target_environment);
    ++foreign_environment->service_instance;
    auto foreign_policy = second_policy;
    foreign_policy.bind_target_environment(std::move(foreign_environment));
    const auto foreign_query = service.get_call_site_snapshot(call->id, foreign_policy);
    ASSERT_FALSE(foreign_query);
    EXPECT_EQ(foreign_query.error().code, DiagnosticCode::conflict)
        << "Matching numeric revisions cannot make a query environment portable between service instances.";

    auto diverged_policy = second_policy;
    ++*diverged_policy.expected_target_snapshot_version;
    const auto diverged_query = service.get_call_site_snapshot(call->id, diverged_policy);
    ASSERT_FALSE(diverged_query);
    EXPECT_EQ(diverged_query.error().code, DiagnosticCode::invalid_argument)
        << "A mutable compatibility field cannot silently diverge from the immutable environment it mirrors.";

    auto stale_image_environment = std::make_shared<GlobalDfgQueryTargetEnvironment>(
        *second_policy.target_environment);
    ++stale_image_environment->machine_data_snapshot_version;
    stale_image_environment->session_identity += "-stale-image";
    auto stale_image_policy = second_policy;
    stale_image_policy.bind_target_environment(std::move(stale_image_environment));
    const auto stale_image_query = service.get_call_site_snapshot(call->id, stale_image_policy);
    ASSERT_FALSE(stale_image_query);
    EXPECT_EQ(stale_image_query.error().code, DiagnosticCode::conflict)
        << "The image-data revision is part of the pinned query meaning even when the call overlay is unchanged.";

    const auto shared_output = service.resolve_call_output(call->id, GlobalDfgLocation{rcx, false, {}});
    const auto second_output = service.resolve_call_output(call->id, GlobalDfgLocation{rcx, false, {}}, second_policy);
    const auto third_output = service.resolve_call_output(call->id, GlobalDfgLocation{rcx, false, {}}, third_policy);
    ASSERT_TRUE(shared_output);
    ASSERT_TRUE(second_output);
    ASSERT_TRUE(third_output);
    EXPECT_FALSE(shared_output->has_unresolved_remainder) << shared_output->incomplete_reason;
    EXPECT_FALSE(second_output->has_unresolved_remainder) << second_output->incomplete_reason;
    EXPECT_FALSE(third_output->has_unresolved_remainder) << third_output->incomplete_reason;
    EXPECT_EQ(shared_output->alternatives.front().value.kind, GlobalDfgValueKind::operation_output)
        << "The shared preserving target must leave the caller's pre-call RCX definition intact.";
    EXPECT_EQ(shared_output->alternatives.front().value.function, std::optional<FunctionKey>{caller.function.key});
    EXPECT_EQ(second_output->alternatives.front().value.function, std::optional<FunctionKey>{second.function.key});
    EXPECT_EQ(third_output->alternatives.front().value.function, std::optional<FunctionKey>{third.function.key});

    const auto caller_seed_operation = std::ranges::find_if((*caller_graph)->operations, [&](const auto& operation) {
        return operation.low_pcode.output == std::optional<StorageLocation>{rcx};
    });
    ASSERT_NE(caller_seed_operation, (*caller_graph)->operations.end());
    const auto caller_seed = std::ranges::find_if((*caller_graph)->values, [&](const auto& value) {
        return value.defining_operation == caller_seed_operation->id;
    });
    ASSERT_NE(caller_seed, (*caller_graph)->values.end());
    GlobalDfgSliceOrigin seed_origin;
    seed_origin.function = caller.function.key;
    seed_origin.node = caller_seed->id;
    seed_origin.graph_version = (*caller_graph)->graph_version;
    const auto second_forward = service.forward_slice(seed_origin, second_policy);
    const auto third_forward = service.forward_slice(seed_origin, third_policy);
    EXPECT_TRUE(std::ranges::any_of(second_forward.nodes, [&](const auto& node) {
        return node.function == second.function.key;
    })) << "The second session's target must receive the source RCX value through its read-modify-write body.";
    EXPECT_FALSE(std::ranges::any_of(second_forward.nodes, [&](const auto& node) {
        return node.function == third.function.key;
    })) << "A different session's candidate must not leak into this forward traversal.";
    EXPECT_TRUE(std::ranges::any_of(third_forward.nodes, [&](const auto& node) {
        return node.function == third.function.key;
    }));

    // Query-local resolution must not alter default target lookup or the immutable canonical caller graph.
    const auto still_shared = service.get_call_targets(call->id);
    ASSERT_TRUE(still_shared);
    EXPECT_EQ(still_shared->functions, (std::vector<FunctionKey>{first.function.key}));
    const auto caller_after_overlay_queries = service.get_local_graph(caller.function.key);
    ASSERT_TRUE(caller_after_overlay_queries);
    EXPECT_EQ(caller_after_overlay_queries->get(), caller_graph->get());

    ASSERT_TRUE(service.update_call_targets(call->id, {manual.function.key}, true));
    const auto stale_view = service.get_call_site_snapshot(call->id, second_policy);
    ASSERT_FALSE(stale_view);
    EXPECT_EQ(stale_view.error().code, DiagnosticCode::conflict);

    // Remove the separate target-revision precondition so every following assertion exercises overlay validation
    // itself, rather than succeeding only because the generic query revision became stale at the same mutation.
    auto stale_overlay_policy = second_policy;
    stale_overlay_policy.target_environment.reset();
    stale_overlay_policy.expected_service_instance.reset();
    stale_overlay_policy.expected_target_snapshot_version.reset();
    const auto stale_input_summary = service.effective_may_read_input(
        caller.function.key, rcx, stale_overlay_policy);
    ASSERT_FALSE(stale_input_summary);
    EXPECT_EQ(stale_input_summary.error().code, DiagnosticCode::conflict);

    const auto stale_backward = service.backward_slice(seed_origin, stale_overlay_policy);
    EXPECT_TRUE(stale_backward.incomplete);
    EXPECT_EQ(stale_backward.incomplete_reason, "stale_analysis_target_overlay");
    const auto stale_forward = service.forward_slice(seed_origin, stale_overlay_policy);
    EXPECT_TRUE(stale_forward.incomplete);
    EXPECT_EQ(stale_forward.incomplete_reason, "stale_analysis_target_overlay");

    GlobalDfgValueFlowOrigin flow_origin;
    flow_origin.function = caller.function.key;
    flow_origin.value = caller_seed->id;
    flow_origin.graph_version = (*caller_graph)->graph_version;
    GlobalDfgValueFlowPolicy flow_policy;
    flow_policy.query = stale_overlay_policy;
    const auto stale_backward_flow = service.backward_value_flow(flow_origin, flow_policy);
    EXPECT_TRUE(stale_backward_flow.incomplete);
    EXPECT_EQ(stale_backward_flow.incomplete_reason, "stale_analysis_target_overlay");
    const auto stale_forward_flow = service.forward_value_flow(flow_origin, flow_policy);
    EXPECT_TRUE(stale_forward_flow.incomplete);
    EXPECT_EQ(stale_forward_flow.incomplete_reason, "stale_analysis_target_overlay");

    GlobalDfgContextSearchPolicy context_policy;
    context_policy.query = stale_overlay_policy;
    const auto stale_contexts = service.find_contexts_of_access(
        caller.function.key, std::numeric_limits<GlobalDfgId>::max(), context_policy);
    ASSERT_FALSE(stale_contexts);
    EXPECT_EQ(stale_contexts.error().code, DiagnosticCode::conflict);

    GlobalDfgObjectFamilyCandidate discriminator_candidate;
    discriminator_candidate.function = caller.function.key;
    discriminator_candidate.base_storage = rcx;
    discriminator_candidate.first_field_offset = 0;
    discriminator_candidate.end_field_offset = 8;
    const auto stale_discriminator = service.analyze_discriminator(
        discriminator_candidate, stale_overlay_policy);
    EXPECT_TRUE(stale_discriminator.incomplete);
    EXPECT_EQ(stale_discriminator.incomplete_reason, "stale_analysis_target_overlay");

    // A current base revision does not make an overlay usable when its session identity is malformed.
    auto malformed_overlay = std::make_shared<GlobalDfgQueryAnalysisTargetOverlay>();
    malformed_overlay->source_target_snapshot_version =
        service.get_function_inventory_snapshot().target_snapshot_version;
    malformed_overlay->epoch = 1U;
    malformed_overlay->facts_by_call_site.emplace(
        call->id, GlobalDfgAnalysisCallTargetFact{call->id, {second.function.key}, {}, false});
    auto malformed_policy = stale_overlay_policy;
    malformed_policy.analysis_target_overlay = std::move(malformed_overlay);
    const auto malformed_targets = service.get_call_targets(call->id, malformed_policy);
    ASSERT_FALSE(malformed_targets);
    EXPECT_EQ(malformed_targets.error().code, DiagnosticCode::invalid_argument);
    flow_policy.query = malformed_policy;
    const auto malformed_flow = service.forward_value_flow(flow_origin, flow_policy);
    EXPECT_TRUE(malformed_flow.incomplete);
    EXPECT_EQ(malformed_flow.incomplete_reason, "invalid_analysis_target_overlay");

    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "global_dfg.service.get_call_site_snapshot" && span.outcome == "ok" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
                   return field.key == "recode.global_dfg.query.target_environment_pinned" &&
                          std::get_if<bool>(&field.value) && *std::get_if<bool>(&field.value);
               });
    })) << "Query telemetry records that the target environment contract was used without exposing its identity.";
}

/// Verifies a partial indirect target set retains a preserving candidate and an explicit residual unknown effect.
/// The known candidate contributes its caller value, but incomplete target coverage prevents a complete result.
TEST(GlobalDfgCallBoundary, ResidualIndirectTargetKeepsUnknownEffect) {
    constexpr std::uint64_t caller_entry = 0x6580U;
    constexpr std::uint64_t target_entry = 0x6590U;
    const auto rcx = storage("register", 0x08U);
    const auto indirect = storage("unique", 0x20U);
    FlowInfo call_flow;
    call_flow.kind = FlowKind::indirect_call;
    call_flow.indirect_target = indirect;
    auto target = function_input(
        "partial_target_candidate", "ram", target_entry,
        {one_operation_instruction("partial_target_candidate", "ram", target_entry,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    auto caller = function_input(
        "partial_target_caller", "ram", caller_entry,
        {one_operation_instruction("partial_target_caller", "ram", caller_entry,
                                   operation(PcodeOpcode::copy, rcx, {storage("const", 0x55U)})),
         one_operation_instruction("partial_target_caller", "ram", caller_entry + 1U,
                                   operation(PcodeOpcode::call_ind, std::nullopt, {indirect}), call_flow),
         one_operation_instruction("partial_target_caller", "ram", caller_entry + 2U,
                                   operation(PcodeOpcode::copy, storage("register", 0U), {rcx})),
         one_operation_instruction("partial_target_caller", "ram", caller_entry + 3U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    ASSERT_TRUE(service.build_function(target));
    const auto caller_graph = service.build_function(caller);
    ASSERT_TRUE(caller_graph);
    const auto call = std::ranges::find_if((*caller_graph)->call_boundaries, [](const auto& boundary) {
        return boundary.kind == GlobalDfgCallKind::indirect;
    });
    ASSERT_NE(call, (*caller_graph)->call_boundaries.end());
    ASSERT_TRUE(service.update_call_targets(call->id, {target.function.key}, true));
    const auto output = service.resolve_call_output(call->id, GlobalDfgLocation{rcx, false, {}});
    ASSERT_TRUE(output);
    EXPECT_TRUE(output->has_unresolved_remainder);
    EXPECT_EQ(output->incomplete_reason, "residual_unknown_call_target");
    EXPECT_TRUE(std::ranges::any_of(output->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::unknown;
    }));
    EXPECT_TRUE(std::ranges::any_of(output->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::operation_output;
    }));
}

/// Verifies one register value crosses a call unchanged while another is locally transformed before the next call.
/// The query demonstrates separate transit origins and confirms the middle function has no transit-only RCX entry.
TEST(GlobalDfgCallBoundary, MixedTransitAndTransformAcrossThreeFunctions) {
    constexpr std::uint64_t a_entry = 0x6600U;
    constexpr std::uint64_t b_entry = 0x6700U;
    constexpr std::uint64_t c_entry = 0x6800U;
    const auto rcx = storage("register", 0x08U);
    const auto rdx = storage("register", 0x10U);
    const auto sum = storage("unique", 0x20U);
    auto function_c = function_input(
        "mixed_transit_c", "ram", c_entry,
        {one_operation_instruction("mixed_transit_c", "ram", c_entry,
                                   operation(PcodeOpcode::int_add, sum, {rcx, rdx})),
         one_operation_instruction("mixed_transit_c", "ram", c_entry + 1U,
                                   operation(PcodeOpcode::copy, storage("register", 0U), {sum})),
         one_operation_instruction("mixed_transit_c", "ram", c_entry + 2U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    auto function_b = function_input(
        "mixed_transit_b", "ram", b_entry,
        {one_operation_instruction("mixed_transit_b", "ram", b_entry,
                                   operation(PcodeOpcode::int_add, rdx, {rdx, storage("const", 1U)})),
         one_operation_instruction("mixed_transit_b", "ram", b_entry + 1U,
                                   operation(PcodeOpcode::call, std::nullopt, {storage("const", c_entry)}),
                                   FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, c_entry},
                                            std::nullopt, true, false}),
         one_operation_instruction("mixed_transit_b", "ram", b_entry + 2U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    auto function_a = function_input(
        "mixed_transit_a", "ram", a_entry,
        {one_operation_instruction("mixed_transit_a", "ram", a_entry,
                                   operation(PcodeOpcode::copy, rcx, {storage("const", 0x1234U)})),
         one_operation_instruction("mixed_transit_a", "ram", a_entry + 1U,
                                   operation(PcodeOpcode::copy, rdx, {storage("const", 10U)})),
         one_operation_instruction("mixed_transit_a", "ram", a_entry + 2U,
                                   operation(PcodeOpcode::call, std::nullopt, {storage("const", b_entry)}),
                                   FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, b_entry},
                                            std::nullopt, true, false}),
         one_operation_instruction("mixed_transit_a", "ram", a_entry + 3U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});

    GlobalDataFlowService service;
    const auto graph_c = service.build_function(function_c);
    ASSERT_TRUE(graph_c);
    const auto graph_b = service.build_function(function_b);
    ASSERT_TRUE(graph_b);
    const auto graph_a = service.build_function(function_a);
    ASSERT_TRUE(graph_a);
    const auto call_a_b = find_direct_call(**graph_a, b_entry);
    const auto call_b_c = find_direct_call(**graph_b, c_entry);
    ASSERT_NE(call_a_b, nullptr);
    ASSERT_NE(call_b_c, nullptr);
    EXPECT_EQ(std::ranges::find_if((*graph_b)->values, [&](const auto& value) {
                  return value.kind == GlobalDfgValueKind::local_entry && value.storage == rcx;
              }),
              (*graph_b)->values.end());
    EXPECT_NE(std::ranges::find_if((*graph_b)->values, [&](const auto& value) {
                  return value.kind == GlobalDfgValueKind::local_entry && value.storage == rdx;
              }),
              (*graph_b)->values.end());

    const auto rcx_at_c = service.resolve_call_input(call_b_c->id, GlobalDfgLocation{rcx, false, {}});
    const auto rdx_at_c = service.resolve_call_input(call_b_c->id, GlobalDfgLocation{rdx, false, {}});
    ASSERT_TRUE(rcx_at_c);
    ASSERT_TRUE(rdx_at_c);
    ASSERT_EQ(rcx_at_c->alternatives.size(), 1U);
    ASSERT_EQ(rdx_at_c->alternatives.size(), 1U);
    EXPECT_EQ(rcx_at_c->alternatives.front().value.kind, GlobalDfgValueKind::local_entry);
    ASSERT_EQ(rdx_at_c->alternatives.front().value.kind, GlobalDfgValueKind::operation_output);
    ASSERT_TRUE(rdx_at_c->alternatives.front().value.value_id);
    const auto transformed = std::ranges::find((*graph_b)->values,
                                                *rdx_at_c->alternatives.front().value.value_id,
                                                &GlobalDfgValue::id);
    ASSERT_NE(transformed, (*graph_b)->values.end());
    ASSERT_TRUE(transformed->defining_operation);
    const auto transform_operation = std::ranges::find((*graph_b)->operations, *transformed->defining_operation,
                                                        &GlobalDfgOperation::id);
    ASSERT_NE(transform_operation, (*graph_b)->operations.end());
    EXPECT_EQ(transform_operation->low_pcode.opcode, PcodeOpcode::int_add);
    EXPECT_EQ(transform_operation->inputs.size(), 2U);

    const auto effective_rcx = service.effective_may_read_input(function_b.function.key, rcx);
    const auto effective_rdx = service.effective_may_read_input(function_b.function.key, rdx);
    ASSERT_TRUE(effective_rcx);
    ASSERT_TRUE(effective_rdx);
    EXPECT_EQ(effective_rcx->state, GlobalDfgProofState::may);
    EXPECT_EQ(effective_rdx->state, GlobalDfgProofState::may);

    const auto entry_c_rdx = std::ranges::find_if((*graph_c)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::local_entry && value.storage == rdx;
    });
    ASSERT_NE(entry_c_rdx, (*graph_c)->values.end());
    const auto combine = std::ranges::find_if((*graph_c)->operations, [](const GlobalDfgOperation& operation) {
        return operation.low_pcode.opcode == PcodeOpcode::int_add;
    });
    ASSERT_NE(combine, (*graph_c)->operations.end());
    const auto slice = service.backward_slice(GlobalDfgSliceOrigin{function_c.function.key, combine->id, true});
    EXPECT_FALSE(slice.incomplete) << slice.incomplete_reason;
    for (const auto& input_storage : {rcx, rdx}) {
        const auto source = std::ranges::find_if((*graph_a)->operations, [&](const GlobalDfgOperation& operation) {
            return operation.low_pcode.output == std::optional<StorageLocation>{input_storage};
        });
        ASSERT_NE(source, (*graph_a)->operations.end());
        EXPECT_TRUE(std::ranges::any_of(slice.nodes, [&](const GlobalDfgNodeRef& node) {
            return node.function == function_a.function.key && node.is_operation && node.id == source->id;
        })) << "The interprocedural slice lost the " << input_storage.space.name() << " input route";
    }
}

/// Verifies a caller definition reaches a real callee operand through the call-site state binding.
/// Raw CALL inputs contain only the target, so the slice must discover machine-state reads from the target graph.
TEST(GlobalDfgCallBoundary, ForwardSliceFollowsBoundCallerStateIntoCallee) {
    constexpr std::uint64_t caller_entry = 0x68a0U;
    constexpr std::uint64_t callee_entry = 0x68c0U;
    const auto rcx = storage("register", 0x08U);
    const auto sum = storage("unique", 0x20U);
    auto callee = function_input(
        "forward_slice_callee", "ram", callee_entry,
        {one_operation_instruction("forward_slice_callee", "ram", callee_entry,
                                   operation(PcodeOpcode::int_add, sum, {rcx, storage("const", 1U)})),
         one_operation_instruction("forward_slice_callee", "ram", callee_entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    auto caller = function_input(
        "forward_slice_caller", "ram", caller_entry,
        {one_operation_instruction("forward_slice_caller", "ram", caller_entry,
                                   operation(PcodeOpcode::copy, rcx, {storage("const", 0x77U)})),
         one_operation_instruction("forward_slice_caller", "ram", caller_entry + 1U,
                                   operation(PcodeOpcode::call, std::nullopt, {storage("const", callee_entry)}),
                                   FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, callee_entry},
                                            std::nullopt, true, false}),
         one_operation_instruction("forward_slice_caller", "ram", caller_entry + 2U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    const auto callee_graph = service.build_function(callee);
    ASSERT_TRUE(callee_graph);
    const auto caller_graph = service.build_function(caller);
    ASSERT_TRUE(caller_graph);
    const auto definition = std::ranges::find_if((*caller_graph)->operations, [&](const GlobalDfgOperation& operation) {
        return operation.low_pcode.output == std::optional<StorageLocation>{rcx};
    });
    ASSERT_NE(definition, (*caller_graph)->operations.end());
    ASSERT_TRUE(definition->output);
    const auto slice = service.forward_slice(
        GlobalDfgSliceOrigin{caller.function.key, *definition->output, false});
    EXPECT_FALSE(slice.incomplete) << slice.incomplete_reason;
    EXPECT_TRUE(std::ranges::any_of(slice.nodes, [&](const GlobalDfgNodeRef& node) {
        return node.function == callee.function.key && node.is_operation &&
               node.id == (*callee_graph)->operations.front().id;
    }));
    EXPECT_TRUE(std::ranges::any_of(slice.edges, [](const GlobalDfgSliceEdge& edge) {
        return edge.kind == GlobalDfgEdgeKind::call_argument_binding;
    })) << "Interprocedural provenance must retain its typed argument-binding edge";
}

/// Verifies route IDs keep two invocations of one static callee distinct after compatibility chains are omitted.
/// The shared callee-local edge has identical endpoints in both invocations, so deduplication must include its
/// result-local call-context identity instead of collapsing the two caller paths.
TEST(GlobalDfgCallBoundary, ForwardSliceRetainsDistinctCompactRouteIds) {
    constexpr std::uint64_t callee_entry = 0x68e0U;
    constexpr std::uint64_t first_caller_entry = 0x6900U;
    constexpr std::uint64_t second_caller_entry = 0x6920U;
    const auto rcx = storage("register", 0x08U, 8U);
    const auto rax = storage("register", 0U, 8U);
    const auto callee = function_input(
        "compact_route_shared_callee", "ram", callee_entry,
        {one_operation_instruction("compact_route_shared_callee", "ram", callee_entry,
                                   operation(PcodeOpcode::copy, rax, {rcx})),
         one_operation_instruction("compact_route_shared_callee", "ram", callee_entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    /// Builds one caller whose RCX entry reaches the same static callee through a unique call-site identity.
    /// @param name Stable caller name used in all decoded instruction identities.
    /// @param caller_entry Address separating this caller's graph from the shared callee and peer caller.
    /// @return Caller graph input with one direct target edge and a terminal return.
    const auto make_caller = [&](std::string name, std::uint64_t caller_entry) {
        const auto instruction_name = name;
        return function_input(
            std::move(name), "ram", caller_entry,
            {one_operation_instruction(instruction_name, "ram", caller_entry,
                                       operation(PcodeOpcode::copy, storage("unique", caller_entry + 0x80U, 8U),
                                                 {rcx})),
             one_operation_instruction(instruction_name, "ram", caller_entry + 1U,
                                       operation(PcodeOpcode::call, std::nullopt,
                                                 {storage("const", callee_entry)}),
                                       FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, callee_entry},
                                                std::nullopt, true, false}),
             one_operation_instruction(instruction_name, "ram", caller_entry + 2U,
                                       operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                       return_flow())});
    };
    const auto first_caller = make_caller("compact_route_first_caller", first_caller_entry);
    const auto second_caller = make_caller("compact_route_second_caller", second_caller_entry);
    GlobalDataFlowService service;
    const auto callee_graph = service.build_function(callee);
    ASSERT_TRUE(callee_graph);
    const auto first_graph = service.build_function(first_caller);
    ASSERT_TRUE(first_graph);
    const auto second_graph = service.build_function(second_caller);
    ASSERT_TRUE(second_graph);
    const auto callee_entry_value = std::ranges::find_if((*callee_graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::local_entry && value.storage == rcx;
    });
    ASSERT_NE(callee_entry_value, (*callee_graph)->values.end());
    const auto callee_consumer = std::ranges::find_if((*callee_graph)->operations, [&](const auto& candidate) {
        return candidate.low_pcode.opcode == PcodeOpcode::copy &&
               candidate.low_pcode.output == std::optional<StorageLocation>{rax};
    });
    ASSERT_NE(callee_consumer, (*callee_graph)->operations.end());
    const auto find_entry = [&](const auto& graph) {
        return std::ranges::find_if(graph->values, [&](const auto& value) {
            return value.kind == GlobalDfgValueKind::local_entry && value.storage == rcx;
        });
    };
    const auto first_entry_value = find_entry(*first_graph);
    const auto second_entry_value = find_entry(*second_graph);
    ASSERT_NE(first_entry_value, (*first_graph)->values.end());
    ASSERT_NE(second_entry_value, (*second_graph)->values.end());
    const std::array origins{
        GlobalDfgSliceOrigin{first_caller.function.key, first_entry_value->id, false,
                             (*first_graph)->graph_version},
        GlobalDfgSliceOrigin{second_caller.function.key, second_entry_value->id, false,
                             (*second_graph)->graph_version}};
    GlobalDfgQueryPolicy policy;
    policy.maximum_materialized_call_chain_depth = 0U;
    telemetry::SpanCaptureScope spans;
    const auto slice = service.forward_slice_many(origins, policy);

    std::set<std::uint32_t> consumer_contexts;
    for (const auto& edge : slice.edges) {
        if (edge.dependency.function != callee.function.key ||
            edge.dependency.id != callee_entry_value->id ||
            edge.dependent.function != callee.function.key ||
            edge.dependent.id != callee_consumer->id || !edge.dependent.is_operation)
            continue;
        EXPECT_TRUE(edge.call_chain.empty());
        EXPECT_TRUE(edge.call_chain_truncated);
        EXPECT_NE(edge.call_context_id, 0U);
        consumer_contexts.insert(edge.call_context_id);
    }
    ASSERT_EQ(consumer_contexts.size(), 2U)
        << "Both invocation-specific edges share local endpoints and must survive context-aware edge deduplication.";
    std::set<GlobalDfgCallSiteId> recovered_sites;
    for (const auto context_id : consumer_contexts) {
        const auto route = materialize_slice_call_context(slice, context_id);
        ASSERT_TRUE(route);
        ASSERT_EQ(route->size(), 1U);
        recovered_sites.insert(route->front());
    }
    ASSERT_EQ(recovered_sites.size(), 2U);
    EXPECT_EQ(slice.call_contexts.size(), 2U);
    const auto slice_span = std::ranges::find_if(spans.spans(), [](const auto& span) {
        return span.name == "global_dfg.query.forward_slice_many";
    });
    ASSERT_NE(slice_span, spans.spans().end());
    const auto context_count = std::ranges::find(slice_span->attributes, "recode.global_dfg.slice.call_context_count",
                                                  &telemetry::Field::key);
    ASSERT_NE(context_count, slice_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(context_count->value));
    EXPECT_EQ(std::get<std::int64_t>(context_count->value), 2);
    const auto truncated_count = std::ranges::find(
        slice_span->attributes, "recode.global_dfg.slice.truncated_route_record_count", &telemetry::Field::key);
    ASSERT_NE(truncated_count, slice_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(truncated_count->value));
    EXPECT_GE(std::get<std::int64_t>(truncated_count->value), 2);
}

/// Verifies batched roots share overlapping dependency states while preserving the same union as single-root slices.
/// The workload is machine-only, and visited-state savings ensure the API does more than concatenate old results.
TEST(GlobalDfgSlice, BatchBackwardRootsShareCommonDependencyStates) {
    constexpr std::uint64_t entry = 0x68b0U;
    const auto rcx = storage("register", 0x08U, 8U);
    const auto shared = storage("unique", 0x20U, 8U);
    const auto left_value = storage("unique", 0x28U, 8U);
    const auto right_value = storage("unique", 0x30U, 8U);
    const auto combined_value = storage("unique", 0x38U, 8U);
    const auto input = function_input(
        "batch_slice_shared_cone", "ram", entry,
        {one_operation_instruction("batch_slice_shared_cone", "ram", entry,
                                   operation(PcodeOpcode::copy, rcx, {storage("const", 0x33U, 8U)})),
         one_operation_instruction("batch_slice_shared_cone", "ram", entry + 1U,
                                   operation(PcodeOpcode::copy, shared, {rcx})),
         one_operation_instruction("batch_slice_shared_cone", "ram", entry + 2U,
                                   operation(PcodeOpcode::copy, left_value, {shared})),
         one_operation_instruction("batch_slice_shared_cone", "ram", entry + 3U,
                                   operation(PcodeOpcode::copy, right_value, {shared})),
         one_operation_instruction("batch_slice_shared_cone", "ram", entry + 4U,
                                   operation(PcodeOpcode::int_add, combined_value, {left_value, right_value})),
         one_operation_instruction("batch_slice_shared_cone", "ram", entry + 5U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});

    GlobalDataFlowService service;
    const auto graph = service.build_function(input);
    ASSERT_TRUE(graph);
    /// Locates the unique Low P-code definition selected by its destination storage for this fixture.
    /// @param output Exact output slice expected from one operation.
    /// @return Iterator into the immutable function operation list, or end if the fixture is malformed.
    const auto find_output = [&](const StorageLocation& output) {
        return std::ranges::find_if((*graph)->operations, [&](const auto& candidate) {
            return candidate.low_pcode.output == std::optional<StorageLocation>{output};
        });
    };
    const auto left = find_output(left_value);
    const auto right = find_output(right_value);
    ASSERT_NE(left, (*graph)->operations.end());
    ASSERT_NE(right, (*graph)->operations.end());
    ASSERT_TRUE(left->output);
    ASSERT_TRUE(right->output);
    const std::array roots{
        GlobalDfgSliceOrigin{input.function.key, *left->output, false, (*graph)->graph_version},
        GlobalDfgSliceOrigin{input.function.key, *right->output, false, (*graph)->graph_version}};

    const auto first = service.backward_slice(roots[0]);
    const auto second = service.backward_slice(roots[1]);
    telemetry::SpanCaptureScope span_capture;
    const auto batch = service.backward_slice_many(roots);
    EXPECT_FALSE(first.incomplete) << first.incomplete_reason;
    EXPECT_FALSE(second.incomplete) << second.incomplete_reason;
    ASSERT_FALSE(batch.incomplete) << batch.incomplete_reason;
    EXPECT_LT(batch.visited_states, first.visited_states + second.visited_states)
        << "The common RCX-to-shared-value dependency cone must be visited once in the batch.";
    for (const auto& individual : {first, second}) {
        for (const auto& node : individual.nodes) {
            EXPECT_TRUE(std::ranges::find(batch.nodes, node) != batch.nodes.end())
                << "Batched traversal dropped node " << node.id << " from an individual result.";
        }
        for (const auto& edge : individual.edges) {
            EXPECT_TRUE(std::ranges::any_of(batch.edges, [&](const auto& candidate) {
                return candidate.dependency == edge.dependency && candidate.dependent == edge.dependent &&
                       candidate.kind == edge.kind && candidate.guard == edge.guard &&
                       candidate.call_chain == edge.call_chain;
            })) << "Batched traversal dropped a typed dependency edge.";
        }
    }
    const auto empty_batch = service.backward_slice_many(std::span<const GlobalDfgSliceOrigin>{});
    EXPECT_TRUE(empty_batch.nodes.empty());
    EXPECT_TRUE(empty_batch.edges.empty());
    EXPECT_FALSE(empty_batch.incomplete);

    const auto combined = find_output(combined_value);
    ASSERT_NE(combined, (*graph)->operations.end());
    ASSERT_TRUE(combined->output);
    const std::array forward_roots{
        GlobalDfgSliceOrigin{input.function.key, *left->output, false, (*graph)->graph_version},
        GlobalDfgSliceOrigin{input.function.key, *right->output, false, (*graph)->graph_version}};
    const auto first_forward = service.forward_slice(forward_roots[0]);
    const auto second_forward = service.forward_slice(forward_roots[1]);
    const auto forward_batch = service.forward_slice_many(forward_roots);
    EXPECT_FALSE(first_forward.incomplete) << first_forward.incomplete_reason;
    EXPECT_FALSE(second_forward.incomplete) << second_forward.incomplete_reason;
    ASSERT_FALSE(forward_batch.incomplete) << forward_batch.incomplete_reason;
    EXPECT_LT(forward_batch.visited_states, first_forward.visited_states + second_forward.visited_states)
        << "The common INT_ADD consumer and its output must be visited once in the forward batch.";
    for (const auto& individual : {first_forward, second_forward}) {
        for (const auto& node : individual.nodes)
            EXPECT_TRUE(std::ranges::find(forward_batch.nodes, node) != forward_batch.nodes.end());
        for (const auto& edge : individual.edges) {
            EXPECT_TRUE(std::ranges::any_of(forward_batch.edges, [&](const auto& candidate) {
                return candidate.dependency == edge.dependency && candidate.dependent == edge.dependent &&
                       candidate.kind == edge.kind && candidate.guard == edge.guard &&
                       candidate.call_chain == edge.call_chain;
            }));
        }
    }
    const auto backward_span = std::ranges::find_if(span_capture.spans(), [](const auto& span) {
        return span.name == "global_dfg.query.backward_slice_many";
    });
    const auto forward_span = std::ranges::find_if(span_capture.spans(), [](const auto& span) {
        return span.name == "global_dfg.query.forward_slice_many";
    });
    ASSERT_NE(backward_span, span_capture.spans().end());
    ASSERT_NE(forward_span, span_capture.spans().end());
    EXPECT_EQ(backward_span->outcome, "ok");
    EXPECT_EQ(forward_span->outcome, "ok");
    EXPECT_TRUE(std::ranges::any_of(backward_span->attributes, [](const auto& attribute) {
        return attribute.key == "recode.global_dfg.slice.origin_count" &&
               std::holds_alternative<std::int64_t>(attribute.value) &&
               std::get<std::int64_t>(attribute.value) == 2;
    }));
    EXPECT_TRUE(std::ranges::any_of(forward_span->attributes, [&](const auto& attribute) {
        return attribute.key == "recode.global_dfg.visited_states" &&
               std::holds_alternative<std::int64_t>(attribute.value) &&
               std::get<std::int64_t>(attribute.value) ==
                   static_cast<std::int64_t>(forward_batch.visited_states);
    }));
}

/// Verifies slice pages resume the pending worklist and return a lossless union of the materialized slice.
/// A one-state page budget forces several continuations; the persistent visited set must prevent duplicate expansion.
TEST(GlobalDfgSlicePage, ResumesWorklistAndMatchesMaterializedResult) {
    constexpr std::uint64_t entry = 0x6a20U;
    const auto source = storage("unique", 0x20U, 8U);
    const auto copied = storage("unique", 0x28U, 8U);
    const auto computed = storage("unique", 0x30U, 8U);
    const auto final_value = storage("unique", 0x38U, 8U);
    const auto input = function_input(
        "resumable_slice_chain", "ram", entry,
        {one_operation_instruction("resumable_slice_chain", "ram", entry,
                                   operation(PcodeOpcode::copy, source, {storage("register", 0x08U, 8U)})),
         one_operation_instruction("resumable_slice_chain", "ram", entry + 1U,
                                   operation(PcodeOpcode::copy, copied, {source})),
         one_operation_instruction("resumable_slice_chain", "ram", entry + 2U,
                                   operation(PcodeOpcode::int_add, computed,
                                             {copied, storage("const", 1U, 8U)})),
         one_operation_instruction("resumable_slice_chain", "ram", entry + 3U,
                                   operation(PcodeOpcode::copy, final_value, {computed})),
         one_operation_instruction("resumable_slice_chain", "ram", entry + 4U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    const auto graph = service.build_function(input);
    ASSERT_TRUE(graph);
    const auto definition = std::ranges::find_if((*graph)->operations, [&](const auto& candidate) {
        return candidate.low_pcode.output == std::optional<StorageLocation>{source};
    });
    ASSERT_NE(definition, (*graph)->operations.end());
    ASSERT_TRUE(definition->output);
    const GlobalDfgSliceOrigin origin{input.function.key, *definition->output, false, (*graph)->graph_version};
    const auto expected = service.forward_slice(origin);
    ASSERT_FALSE(expected.incomplete) << expected.incomplete_reason;
    ASSERT_GE(expected.edges.size(), 4U);

    telemetry::SpanCaptureScope span_capture;
    GlobalDfgSlicePageRequest first_request;
    first_request.origin = origin;
    first_request.work_items = 1U;
    const auto first_page = service.slice_page(first_request);
    ASSERT_TRUE(first_page);
    ASSERT_TRUE(first_page->next_cursor)
        << "has_more=" << first_page->has_more << ", work=" << first_page->work_items_processed
        << ", nodes=" << first_page->result.nodes.size() << ", edges=" << first_page->result.edges.size()
        << ", visited=" << first_page->result.visited_states << ", incomplete=" << first_page->result.incomplete
        << ", reason=" << first_page->result.incomplete_reason
        << ", unavailable=" << first_page->continuation_unavailable_reason;
    EXPECT_TRUE(first_page->has_more);
    EXPECT_LE(first_page->work_items_processed, 1U);
    const auto pinned_snapshot = first_page->result.target_snapshot_version;

    GlobalDfgSliceResult aggregate;
    append_global_dfg_slice_page(aggregate, *first_page);
    auto cursor = first_page->next_cursor;
    bool replay_rejected{};
    std::size_t page_count = 1U;
    while (cursor) {
        const auto consumed_cursor = cursor;
        GlobalDfgSlicePageRequest next_request;
        next_request.cursor = cursor;
        next_request.origin.reset();
        next_request.work_items = 1U;
        const auto page = service.slice_page(next_request);
        ASSERT_TRUE(page);
        EXPECT_EQ(page->result.target_snapshot_version, pinned_snapshot);
        EXPECT_LE(page->work_items_processed, 1U);
        append_global_dfg_slice_page(aggregate, *page);
        cursor = page->next_cursor;
        ++page_count;
        if (!replay_rejected && cursor) {
            GlobalDfgSlicePageRequest replay_request;
            replay_request.cursor = consumed_cursor;
            replay_request.origin.reset();
            replay_request.work_items = 1U;
            const auto replayed = service.slice_page(replay_request);
            ASSERT_FALSE(replayed);
            EXPECT_EQ(replayed.error().code, DiagnosticCode::conflict);
            replay_rejected = true;
        }
    }

    EXPECT_GT(page_count, 2U);
    EXPECT_FALSE(aggregate.incomplete) << aggregate.incomplete_reason;
    EXPECT_EQ(aggregate.visited_states, expected.visited_states);
    EXPECT_TRUE(expected.call_contexts.empty());
    EXPECT_TRUE(aggregate.call_contexts.empty());
    EXPECT_TRUE(aggregate.frontiers.empty());

    /// Encodes a node identity without depending on the process's allocation order or report formatting.
    /// @param node Stable graph node returned by one traversal page.
    /// @return Canonical local node identity for a set comparison.
    const auto node_key = [](const GlobalDfgNodeRef& node) {
        return node.function.entity.value() + "/" + node.function.entry.space.name() + "/" +
               std::to_string(node.function.entry.offset) + "/" + std::to_string(node.graph_version) + "/" +
               std::to_string(node.id) + "/" + std::to_string(node.is_operation);
    };
    /// Encodes all semantic slice-edge fields so pagination cannot lose or invent a dependency relation.
    /// @param edge Typed relation returned by one traversal page.
    /// @return Canonical endpoint, kind, guard, confidence, and call-route identity.
    const auto edge_key = [&](const GlobalDfgSliceEdge& edge) {
        auto key = node_key(edge.dependency) + "->" + node_key(edge.dependent) + "/" +
                   std::to_string(static_cast<unsigned>(edge.kind)) + "/" + edge.guard + "/" +
                   std::to_string(static_cast<unsigned>(edge.certainty)) + "/" +
                   std::to_string(edge.call_context_id) + "/" + std::to_string(edge.call_chain_truncated);
        for (const auto& call_site : edge.call_chain)
            key += "/" + call_site;
        return key;
    };
    std::vector<std::string> expected_nodes;
    std::vector<std::string> paged_nodes;
    std::ranges::transform(expected.nodes, std::back_inserter(expected_nodes), node_key);
    std::ranges::transform(aggregate.nodes, std::back_inserter(paged_nodes), node_key);
    std::ranges::sort(expected_nodes);
    std::ranges::sort(paged_nodes);
    paged_nodes.erase(std::unique(paged_nodes.begin(), paged_nodes.end()), paged_nodes.end());
    EXPECT_EQ(paged_nodes, expected_nodes);

    std::vector<std::string> expected_edges;
    std::vector<std::string> paged_edges;
    std::ranges::transform(expected.edges, std::back_inserter(expected_edges), edge_key);
    std::ranges::transform(aggregate.edges, std::back_inserter(paged_edges), edge_key);
    std::ranges::sort(expected_edges);
    std::ranges::sort(paged_edges);
    paged_edges.erase(std::unique(paged_edges.begin(), paged_edges.end()), paged_edges.end());
    EXPECT_EQ(paged_edges, expected_edges);

    EXPECT_TRUE(replay_rejected);

    const auto page_spans = std::ranges::count_if(span_capture.spans(), [](const auto& span) {
        return span.name == "global_dfg.query.slice_page";
    });
    EXPECT_EQ(page_spans, page_count + 1U);
    EXPECT_TRUE(std::ranges::any_of(span_capture.spans(), [](const auto& span) {
        return span.name == "global_dfg.query.slice_page" &&
               std::ranges::any_of(span.attributes, [](const auto& attribute) {
                   return attribute.key == "recode.global_dfg.slice.page.work_items_processed" &&
                          std::holds_alternative<std::int64_t>(attribute.value) &&
                          std::get<std::int64_t>(attribute.value) <= 1;
               });
    }));
}

/// Verifies call-context IDs remain resolvable when an invocation route is split across resumable pages.
/// The transit-only middle function contributes no local RCX access, so the cursor must preserve both call frames.
TEST(GlobalDfgSlicePage, PreservesInterproceduralCallContextAcrossPages) {
    constexpr std::uint64_t a_entry = 0x6ac0U;
    constexpr std::uint64_t b_entry = 0x6ae0U;
    constexpr std::uint64_t c_entry = 0x6b00U;
    const auto rcx = storage("register", 0x08U, 8U);
    const auto consumed = storage("unique", 0x28U, 8U);
    const auto function_a = function_input(
        "paged_transit_A", "ram", a_entry,
        {one_operation_instruction("paged_transit_A", "ram", a_entry,
                                   operation(PcodeOpcode::copy, rcx, {storage("const", 0x123400U, 8U)})),
         one_operation_instruction("paged_transit_A", "ram", a_entry + 1U,
                                   operation(PcodeOpcode::call, std::nullopt,
                                             {storage("const", b_entry)}),
                                   FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, b_entry},
                                            std::nullopt, true, false}),
         one_operation_instruction("paged_transit_A", "ram", a_entry + 2U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}),
                                   return_flow())});
    const auto function_b = function_input(
        "paged_transit_B", "ram", b_entry,
        {one_operation_instruction("paged_transit_B", "ram", b_entry,
                                   operation(PcodeOpcode::call, std::nullopt,
                                             {storage("const", c_entry)}),
                                   FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, c_entry},
                                            std::nullopt, true, false}),
         one_operation_instruction("paged_transit_B", "ram", b_entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}),
                                   return_flow())});
    const auto function_c = function_input(
        "paged_transit_C", "ram", c_entry,
        {one_operation_instruction("paged_transit_C", "ram", c_entry,
                                   operation(PcodeOpcode::copy, consumed, {rcx})),
         one_operation_instruction("paged_transit_C", "ram", c_entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    const auto graph_c = service.build_function(function_c);
    const auto graph_b = service.build_function(function_b);
    const auto graph_a = service.build_function(function_a);
    ASSERT_TRUE(graph_a);
    ASSERT_TRUE(graph_b);
    ASSERT_TRUE(graph_c);
    const auto definition = std::ranges::find_if((*graph_a)->operations, [&](const auto& candidate) {
        return candidate.low_pcode.output == std::optional<StorageLocation>{rcx};
    });
    ASSERT_NE(definition, (*graph_a)->operations.end());
    ASSERT_TRUE(definition->output);
    const GlobalDfgSliceOrigin origin{function_a.function.key, *definition->output, false,
                                      (*graph_a)->graph_version};

    GlobalDfgSlicePageRequest first_request;
    first_request.origin = origin;
    first_request.work_items = 1U;
    const auto first_page = service.slice_page(first_request);
    ASSERT_TRUE(first_page);
    ASSERT_TRUE(first_page->next_cursor)
        << "has_more=" << first_page->has_more << ", work=" << first_page->work_items_processed
        << ", nodes=" << first_page->result.nodes.size() << ", edges=" << first_page->result.edges.size()
        << ", visited=" << first_page->result.visited_states << ", incomplete=" << first_page->result.incomplete
        << ", reason=" << first_page->result.incomplete_reason
        << ", unavailable=" << first_page->continuation_unavailable_reason;
    GlobalDfgSliceResult aggregate;
    append_global_dfg_slice_page(aggregate, *first_page);
    auto cursor = first_page->next_cursor;
    std::size_t pages = 1U;
    while (cursor) {
        GlobalDfgSlicePageRequest next;
        next.cursor = cursor;
        next.origin.reset();
        next.work_items = 1U;
        const auto page = service.slice_page(next);
        ASSERT_TRUE(page);
        append_global_dfg_slice_page(aggregate, *page);
        cursor = page->next_cursor;
        ++pages;
    }
    EXPECT_GT(pages, 2U);
    EXPECT_FALSE(aggregate.incomplete) << aggregate.incomplete_reason;

    const auto call_a_b = (*graph_a)->call_boundaries.front().id;
    const auto call_b_c = (*graph_b)->call_boundaries.front().id;
    const auto b_call_operation = (*graph_b)->call_boundaries.front().operation;
    const auto c_entry_value = std::ranges::find_if((*graph_c)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::local_entry && value.storage == rcx;
    });
    ASSERT_NE(c_entry_value, (*graph_c)->values.end());
    const auto a_to_b = std::ranges::find_if(aggregate.edges, [&](const auto& edge) {
        return edge.kind == GlobalDfgEdgeKind::call_argument_binding &&
               edge.dependency.function == function_a.function.key && edge.dependent.function == function_b.function.key &&
               edge.dependency.id == *definition->output && edge.dependent.id == b_call_operation;
    });
    ASSERT_NE(a_to_b, aggregate.edges.end());
    const auto b_to_c = std::ranges::find_if(aggregate.edges, [&](const auto& edge) {
        return edge.kind == GlobalDfgEdgeKind::call_argument_binding &&
               edge.dependency.function == function_b.function.key && edge.dependent.function == function_c.function.key &&
               edge.dependency.id == b_call_operation && edge.dependent.id == c_entry_value->id;
    });
    ASSERT_NE(b_to_c, aggregate.edges.end());
    const std::optional<std::vector<GlobalDfgCallSiteId>> expected_a_route =
        std::vector<GlobalDfgCallSiteId>{call_a_b};
    const std::optional<std::vector<GlobalDfgCallSiteId>> expected_c_route =
        std::vector<GlobalDfgCallSiteId>{call_a_b, call_b_c};
    EXPECT_EQ(materialize_slice_call_context(aggregate, a_to_b->call_context_id), expected_a_route);
    EXPECT_EQ(materialize_slice_call_context(aggregate, b_to_c->call_context_id), expected_c_route);
}

/// Verifies cursor ownership, direction, graph-snapshot invalidation, and explicit release semantics.
/// These cases prevent a resumable query from silently mixing graph revisions or replaying consumed output.
TEST(GlobalDfgSlicePage, RejectsForeignAndStaleCursorsAndSupportsRelease) {
    constexpr std::uint64_t entry = 0x6a60U;
    const auto source = storage("unique", 0x20U, 8U);
    const auto copied = storage("unique", 0x28U, 8U);
    const auto final_value = storage("unique", 0x30U, 8U);
    const auto input = function_input(
        "slice_cursor_lifecycle", "ram", entry,
        {one_operation_instruction("slice_cursor_lifecycle", "ram", entry,
                                   operation(PcodeOpcode::copy, source, {storage("register", 0x08U, 8U)})),
         one_operation_instruction("slice_cursor_lifecycle", "ram", entry + 1U,
                                   operation(PcodeOpcode::copy, copied, {source})),
         one_operation_instruction("slice_cursor_lifecycle", "ram", entry + 2U,
                                   operation(PcodeOpcode::copy, final_value, {copied})),
         one_operation_instruction("slice_cursor_lifecycle", "ram", entry + 3U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    const auto graph = service.build_function(input);
    ASSERT_TRUE(graph);
    const auto definition = std::ranges::find_if((*graph)->operations, [&](const auto& candidate) {
        return candidate.low_pcode.output == std::optional<StorageLocation>{source};
    });
    ASSERT_NE(definition, (*graph)->operations.end());
    ASSERT_TRUE(definition->output);

    GlobalDfgSlicePageRequest first_request;
    first_request.origin = GlobalDfgSliceOrigin{input.function.key, *definition->output, false,
                                                (*graph)->graph_version};
    first_request.work_items = 1U;
    const auto first = service.slice_page(first_request);
    ASSERT_TRUE(first);
    ASSERT_TRUE(first->next_cursor);

    GlobalDataFlowService foreign_service;
    GlobalDfgSlicePageRequest foreign_request;
    foreign_request.cursor = first->next_cursor;
    foreign_request.origin.reset();
    foreign_request.work_items = 1U;
    const auto foreign = foreign_service.slice_page(foreign_request);
    ASSERT_FALSE(foreign);
    EXPECT_EQ(foreign.error().code, DiagnosticCode::conflict);

    auto wrong_direction = foreign_request;
    wrong_direction.cursor = first->next_cursor;
    wrong_direction.forward = false;
    const auto wrong_direction_result = service.slice_page(wrong_direction);
    ASSERT_FALSE(wrong_direction_result);
    EXPECT_EQ(wrong_direction_result.error().code, DiagnosticCode::conflict);

    auto unrelated = function_input(
        "slice_cursor_revision_change", "ram", entry + 0x100U,
        {one_operation_instruction("slice_cursor_revision_change", "ram", entry + 0x100U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}),
                                   return_flow())});
    ASSERT_TRUE(service.build_function(unrelated));
    const auto stale = service.slice_page(foreign_request);
    ASSERT_FALSE(stale);
    EXPECT_EQ(stale.error().code, DiagnosticCode::conflict);

    GlobalDfgSlicePageRequest release_request;
    release_request.origin = GlobalDfgSliceOrigin{input.function.key, *definition->output, false,
                                                  (*graph)->graph_version};
    release_request.work_items = 1U;
    const auto release_page = service.slice_page(release_request);
    ASSERT_TRUE(release_page);
    ASSERT_TRUE(release_page->next_cursor);
    const auto released = service.release_slice_cursor(*release_page->next_cursor);
    ASSERT_TRUE(released);
    EXPECT_TRUE(service.release_slice_cursor(*release_page->next_cursor));
    GlobalDfgSlicePageRequest after_release;
    after_release.cursor = release_page->next_cursor;
    after_release.origin.reset();
    after_release.work_items = 1U;
    const auto unavailable = service.slice_page(after_release);
    ASSERT_FALSE(unavailable);
    EXPECT_EQ(unavailable.error().code, DiagnosticCode::resource_unavailable);
}

/// Verifies an unavailable continuation budget becomes an explicit pending-state frontier.
/// A caller must never mistake a partially emitted first page for a complete graph slice.
TEST(GlobalDfgSlicePage, ReportsRetentionBudgetAndRejectsMalformedLimits) {
    constexpr std::uint64_t entry = 0x6aa0U;
    const auto first = storage("unique", 0x20U, 8U);
    const auto second = storage("unique", 0x28U, 8U);
    const auto input = function_input(
        "slice_cursor_disabled", "ram", entry,
        {one_operation_instruction("slice_cursor_disabled", "ram", entry,
                                   operation(PcodeOpcode::copy, first, {storage("register", 0x08U, 8U)})),
         one_operation_instruction("slice_cursor_disabled", "ram", entry + 1U,
                                   operation(PcodeOpcode::copy, second, {first})),
         one_operation_instruction("slice_cursor_disabled", "ram", entry + 2U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}),
                                   return_flow())});
    GlobalDfgServiceOptions options;
    options.maximum_slice_cursor_sessions = 0U;
    GlobalDataFlowService service{options};
    const auto graph = service.build_function(input);
    ASSERT_TRUE(graph);
    const auto definition = std::ranges::find_if((*graph)->operations, [&](const auto& candidate) {
        return candidate.low_pcode.output == std::optional<StorageLocation>{first};
    });
    ASSERT_NE(definition, (*graph)->operations.end());
    ASSERT_TRUE(definition->output);

    GlobalDfgSlicePageRequest request;
    request.origin = GlobalDfgSliceOrigin{input.function.key, *definition->output, false,
                                          (*graph)->graph_version};
    request.work_items = 1U;
    const auto page = service.slice_page(request);
    ASSERT_TRUE(page);
    EXPECT_TRUE(page->has_more);
    EXPECT_FALSE(page->next_cursor);
    EXPECT_EQ(page->continuation_unavailable_reason, "slice_cursor_cache_disabled");
    EXPECT_TRUE(page->result.incomplete);
    EXPECT_EQ(page->result.incomplete_reason, "slice_cursor_cache_disabled");
    ASSERT_FALSE(page->result.frontiers.empty());
    EXPECT_TRUE(std::ranges::any_of(page->result.frontiers, [](const auto& frontier) {
        return frontier.reason == "slice_cursor_cache_disabled";
    }));

    auto malformed = request;
    malformed.work_items = 0U;
    const auto invalid = service.slice_page(malformed);
    ASSERT_FALSE(invalid);
    EXPECT_EQ(invalid.error().code, DiagnosticCode::invalid_argument);

    GlobalDfgServiceOptions tiny_budget_options;
    tiny_budget_options.maximum_slice_cursor_bytes = 1U;
    GlobalDataFlowService tiny_budget_service{tiny_budget_options};
    const auto tiny_graph = tiny_budget_service.build_function(input);
    ASSERT_TRUE(tiny_graph);
    const auto tiny_definition = std::ranges::find_if((*tiny_graph)->operations, [&](const auto& candidate) {
        return candidate.low_pcode.output == std::optional<StorageLocation>{first};
    });
    ASSERT_NE(tiny_definition, (*tiny_graph)->operations.end());
    ASSERT_TRUE(tiny_definition->output);
    request.origin = GlobalDfgSliceOrigin{input.function.key, *tiny_definition->output, false,
                                          (*tiny_graph)->graph_version};
    const auto over_budget = tiny_budget_service.slice_page(request);
    ASSERT_TRUE(over_budget);
    EXPECT_EQ(over_budget->continuation_unavailable_reason, "slice_cursor_exceeds_retention_budget");
    EXPECT_FALSE(over_budget->next_cursor);
    EXPECT_TRUE(over_budget->result.incomplete);
    EXPECT_TRUE(std::ranges::any_of(over_budget->result.frontiers, [](const auto& frontier) {
        return frontier.reason == "slice_cursor_exceeds_retention_budget";
    }));
}

/// Verifies a disabled cursor cache reports an implicit ABI-entry frontier from its saved node reference.
/// The frontier is produced after the cold root reload has released its graph handle; rendering that diagnostic must
/// not issue a third body-store read while the service and cursor-cache locks are held.
TEST(GlobalDfgSlicePage, DisabledCursorFrontierDoesNotReloadImplicitEntryBody) {
    constexpr std::uint64_t entry = 0x6ab0U;
    const auto input_storage = storage("register", 0x08U, 8U);
    const auto output_storage = storage("unique", 0x20U, 8U);
    auto input = function_input(
        "slice_cursor_implicit_frontier", "ram", entry,
        {one_operation_instruction("slice_cursor_implicit_frontier", "ram", entry,
                                   operation(PcodeOpcode::copy, output_storage, {input_storage})),
         one_operation_instruction("slice_cursor_implicit_frontier", "ram", entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}),
                                   return_flow())});
    const auto store_root = std::filesystem::temp_directory_path() /
        ("recode-gdf-disabled-cursor-frontier-" + std::to_string(
            std::chrono::steady_clock::now().time_since_epoch().count()));
    auto backing_store = std::make_shared<FileGlobalDfgFunctionBodyStore>(store_root);
    auto blocking_store = std::make_shared<BlockingGlobalDfgFunctionBodyStore>(backing_store);
    GlobalDfgServiceOptions options;
    options.function_body_store = blocking_store;
    options.maximum_resident_graph_body_bytes = 0U;
    options.maximum_slice_cursor_sessions = 0U;
    GlobalDataFlowService service{options};
    auto built = service.build_function(input);
    ASSERT_TRUE(built) << (built ? std::string{} : built.error().message);
    const auto entry_value = std::ranges::find_if((*built)->values, [&](const GlobalDfgValue& value) {
        return value.kind == GlobalDfgValueKind::local_entry && value.storage == input_storage;
    });
    ASSERT_NE(entry_value, (*built)->values.end());
    const auto graph_revision = (*built)->graph_version;
    const auto entry_value_id = entry_value->id;
    std::string graph_value_details;
    for (const auto& value : (*built)->values) {
        graph_value_details += "[id=" + std::to_string(value.id) + ", kind=" +
                               std::to_string(std::to_underlying(value.kind)) + ", storage=";
        if (value.storage)
            graph_value_details += value.storage->space.name() + ":" +
                                   std::to_string(value.storage->offset) + ":" +
                                   std::to_string(value.storage->size);
        else
            graph_value_details += "none";
        graph_value_details += "]";
    }
    (*built).reset();

    GlobalDfgSlicePageRequest request;
    request.origin = GlobalDfgSliceOrigin{input.function.key, entry_value_id, false, graph_revision};
    request.work_items = 1U;
    request.forward = false;
    // Initialization validates the origin and the worklist then pins it again, so two root reads precede the frontier.
    blocking_store->block_read_after(2U);
    const auto query_context = telemetry::capture_context();
    auto page_future = std::async(std::launch::async, [&, query_context] {
        telemetry::ContextScope context_scope{query_context};
        return service.slice_page(request);
    });

    // A faulty frontier renderer performs a third body-store read and stops at this barrier under both locks.
    const bool page_finished_before_frontier_reload =
        page_future.wait_for(std::chrono::seconds{2}) == std::future_status::ready;
    const bool frontier_body_read_blocked = blocking_store->wait_until_read_blocked(std::chrono::milliseconds{50});
    auto publication_input = function_input(
        "slice_cursor_frontier_unrelated_publication", "ram", entry + 0x10U,
        {one_operation_instruction("slice_cursor_frontier_unrelated_publication", "ram", entry + 0x10U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}),
                                   return_flow())});
    auto publication_future = std::async(std::launch::async, [&] {
        return static_cast<bool>(service.build_function(publication_input));
    });
    const bool publication_completed_without_body_wait =
        publication_future.wait_for(std::chrono::seconds{2}) == std::future_status::ready;
    blocking_store->release_blocked_read();
    auto page = page_future.get();
    const bool publication_succeeded = publication_future.get();

    ASSERT_TRUE(page_finished_before_frontier_reload)
        << "Cursor-disabled frontier construction must not perform a third cold body read.";
    EXPECT_FALSE(frontier_body_read_blocked)
        << "Only origin validation and worklist expansion may reload this root body.";
    EXPECT_TRUE(publication_completed_without_body_wait)
        << "A diagnostic frontier must not hold the service lock across body-store I/O.";
    ASSERT_TRUE(publication_succeeded);
    ASSERT_TRUE(page) << page.error().message;
    EXPECT_TRUE(page->has_more);
    EXPECT_FALSE(page->next_cursor);
    EXPECT_TRUE(page->result.incomplete);
    EXPECT_EQ(page->continuation_unavailable_reason, "slice_cursor_cache_disabled");
    ASSERT_FALSE(page->result.frontiers.empty());
    const auto expected_frontier = std::ranges::any_of(page->result.frontiers, [&](const auto& frontier) {
        return frontier.reason == "slice_cursor_cache_disabled" && frontier.node &&
               frontier.node->function == input.function.key && frontier.node->graph_version == graph_revision &&
               frontier.node->id == entry_value_id;
    });
    std::string frontier_details;
    for (const auto& frontier : page->result.frontiers) {
        frontier_details += "[reason=" + frontier.reason + ", node=";
        if (frontier.node)
            frontier_details += frontier.node->function.entity.value() + ":" +
                                std::to_string(frontier.node->graph_version) + ":" +
                                std::to_string(frontier.node->id);
        else
            frontier_details += "none";
        frontier_details += "]";
    }
    EXPECT_TRUE(expected_frontier) << frontier_details << "; expected entry id=" << entry_value_id
                                  << " revision=" << graph_revision << "; values=" << graph_value_details;
    EXPECT_EQ(blocking_store->read_attempt_count(), 2U);

    std::error_code cleanup_error;
    std::filesystem::remove_all(store_root, cleanup_error);
    ASSERT_FALSE(cleanup_error) << cleanup_error.message();
}

/// Verifies a pending caller ABI-entry retains its exact node when the cursor cache cannot hold continuation state.
/// The caller has a local read of RCX, so the frontier must identify that persistent entry instead of only the call.
TEST(GlobalDfgSlicePage, DisabledCursorFrontierUsesPinnedCallerEntryIdentity) {
    constexpr std::uint64_t caller_entry = 0x6ac0U;
    constexpr std::uint64_t callee_entry = 0x6ae0U;
    const auto rcx = storage("register", 0x08U, 8U);
    const auto caller_copy = storage("unique", 0x20U, 8U);
    const auto callee_copy = storage("unique", 0x28U, 8U);
    const FlowInfo caller_to_callee{FlowKind::call, Address{AddressSpaceId{"ram"}, callee_entry},
                                    std::nullopt, true, false};
    const auto caller = function_input(
        "slice_cursor_persistent_caller_entry", "ram", caller_entry,
        {one_operation_instruction("slice_cursor_persistent_caller_entry", "ram", caller_entry,
                                   operation(PcodeOpcode::copy, caller_copy, {rcx})),
         one_operation_instruction("slice_cursor_persistent_caller_entry", "ram", caller_entry + 1U,
                                   operation(PcodeOpcode::call, std::nullopt,
                                             {storage("const", callee_entry)}),
                                   caller_to_callee),
         one_operation_instruction("slice_cursor_persistent_caller_entry", "ram", caller_entry + 2U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    const auto callee = function_input(
        "slice_cursor_callee_entry_consumer", "ram", callee_entry,
        {one_operation_instruction("slice_cursor_callee_entry_consumer", "ram", callee_entry,
                                   operation(PcodeOpcode::copy, callee_copy, {rcx})),
         one_operation_instruction("slice_cursor_callee_entry_consumer", "ram", callee_entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    GlobalDfgServiceOptions options;
    options.maximum_slice_cursor_sessions = 0U;
    GlobalDataFlowService service{options};
    const auto callee_graph = service.build_function(callee);
    const auto caller_graph = service.build_function(caller);
    ASSERT_TRUE(callee_graph) << (callee_graph ? std::string{} : callee_graph.error().message);
    ASSERT_TRUE(caller_graph) << (caller_graph ? std::string{} : caller_graph.error().message);
    const auto callee_entry_value = std::ranges::find_if((*callee_graph)->values, [&](const GlobalDfgValue& value) {
        return value.kind == GlobalDfgValueKind::local_entry && value.storage == rcx;
    });
    const auto caller_entry_value = std::ranges::find_if((*caller_graph)->values, [&](const GlobalDfgValue& value) {
        return value.kind == GlobalDfgValueKind::local_entry && value.storage == rcx;
    });
    ASSERT_NE(callee_entry_value, (*callee_graph)->values.end());
    ASSERT_NE(caller_entry_value, (*caller_graph)->values.end());

    GlobalDfgSlicePageRequest request;
    request.origin = GlobalDfgSliceOrigin{callee.function.key, callee_entry_value->id, false,
                                          (*callee_graph)->graph_version};
    request.forward = false;
    request.work_items = 2U;
    const auto page = service.slice_page(request);
    ASSERT_TRUE(page) << (page ? std::string{} : page.error().message);
    EXPECT_FALSE(page->next_cursor);
    EXPECT_EQ(page->continuation_unavailable_reason, "slice_cursor_cache_disabled");
    const auto caller_frontier = std::ranges::find_if(page->result.frontiers, [&](const auto& frontier) {
        return frontier.reason == "slice_cursor_cache_disabled" && frontier.node &&
               frontier.node->function == caller.function.key &&
               frontier.node->graph_version == (*caller_graph)->graph_version &&
               frontier.node->id == caller_entry_value->id && !frontier.node->is_operation;
    });
    ASSERT_NE(caller_frontier, page->result.frontiers.end())
        << "A caller with a persistent ABI-entry value must expose that exact frontier node.";
}

/// Verifies cursor sessions are evicted in least-recently-used order when their count budget is reached.
/// The evicted client receives an explicit expired-cursor error rather than a partial or recomputed continuation.
TEST(GlobalDfgSlicePage, BoundedCacheEvictsLeastRecentlyUsedWorklist) {
    constexpr std::uint64_t first_entry = 0x6ac0U;
    constexpr std::uint64_t second_entry = 0x6ae0U;
    /// Builds an independent chain with enough edges to require at least one continuation page.
    /// @param name Stable function identity used by local graph node references.
    /// @param entry Entry address separating the two cursor fixtures.
    /// @return A copy-chain Low P-code input with one register root.
    const auto make_chain = [](std::string name, std::uint64_t entry) {
        const auto function_name = name;
        const auto first = storage("unique", 0x20U, 8U);
        const auto second = storage("unique", 0x28U, 8U);
        const auto third = storage("unique", 0x30U, 8U);
        return function_input(
            std::move(name), "ram", entry,
            {one_operation_instruction(function_name, "ram", entry,
                                       operation(PcodeOpcode::copy, first, {storage("register", 0x08U, 8U)})),
             one_operation_instruction(function_name, "ram", entry + 1U,
                                       operation(PcodeOpcode::copy, second, {first})),
             one_operation_instruction(function_name, "ram", entry + 2U,
                                       operation(PcodeOpcode::copy, third, {second})),
             one_operation_instruction(function_name, "ram", entry + 3U,
                                       operation(PcodeOpcode::return_op, std::nullopt,
                                                 {storage("const", 0U)}),
                                       return_flow())});
    };
    GlobalDfgServiceOptions options;
    options.maximum_slice_cursor_sessions = 1U;
    options.maximum_slice_cursor_bytes = 1024U * 1024U;
    GlobalDataFlowService service{options};
    const auto first_graph = service.build_function(make_chain("slice_lru_first", first_entry));
    const auto second_graph = service.build_function(make_chain("slice_lru_second", second_entry));
    ASSERT_TRUE(first_graph);
    ASSERT_TRUE(second_graph);
    /// Finds a stable root output in each independent chain.
    /// @param graph Immutable graph whose first COPY defines the selected unique-space value.
    /// @return Revision-qualified local slice origin for the chain root.
    const auto origin_for = [](const GlobalDfgLocalGraph& graph) -> std::optional<GlobalDfgSliceOrigin> {
        const auto operation = std::ranges::find_if(graph.operations, [](const auto& candidate) {
            return candidate.low_pcode.output == std::optional<StorageLocation>{storage("unique", 0x20U, 8U)};
        });
        if (operation == graph.operations.end() || !operation->output)
            return std::nullopt;
        return GlobalDfgSliceOrigin{graph.function, *operation->output, false, graph.graph_version};
    };
    const auto first_origin = origin_for(**first_graph);
    const auto second_origin = origin_for(**second_graph);
    ASSERT_TRUE(first_origin);
    ASSERT_TRUE(second_origin);

    GlobalDfgSlicePageRequest first_request;
    first_request.origin = first_origin;
    first_request.work_items = 1U;
    const auto first_page = service.slice_page(first_request);
    ASSERT_TRUE(first_page);
    ASSERT_TRUE(first_page->next_cursor);
    GlobalDfgSlicePageRequest second_request;
    second_request.origin = second_origin;
    second_request.work_items = 1U;
    const auto second_page = service.slice_page(second_request);
    ASSERT_TRUE(second_page);
    ASSERT_TRUE(second_page->next_cursor);

    GlobalDfgSlicePageRequest evicted_request;
    evicted_request.cursor = first_page->next_cursor;
    evicted_request.origin.reset();
    evicted_request.work_items = 1U;
    const auto evicted = service.slice_page(evicted_request);
    ASSERT_FALSE(evicted);
    EXPECT_EQ(evicted.error().code, DiagnosticCode::resource_unavailable);
}

/// Verifies value-flow pages preserve exact transitions and their captured graph/target context between requests.
/// The function graph changes after page one; later pages must still describe the original immutable query result.
TEST(GlobalDfgValueFlowPage, PreservesTransitionsAcrossGraphPublication) {
    constexpr std::uint64_t entry = 0x68c0U;
    const auto rcx = storage("register", 0x08U, 8U);
    const auto source = storage("unique", 0x20U, 8U);
    const auto copied = storage("unique", 0x28U, 8U);
    const auto computed = storage("unique", 0x30U, 8U);
    const auto low = storage("unique", 0x38U, 4U);
    const auto high = storage("unique", 0x40U, 4U);
    const auto joined = storage("unique", 0x48U, 8U);
    const auto input = function_input(
        "paged_value_flow", "ram", entry,
        {one_operation_instruction("paged_value_flow", "ram", entry,
                                   operation(PcodeOpcode::copy, source, {rcx})),
         one_operation_instruction("paged_value_flow", "ram", entry + 1U,
                                   operation(PcodeOpcode::subpiece, low, {source, storage("const", 0U, 4U)})),
         one_operation_instruction("paged_value_flow", "ram", entry + 2U,
                                   operation(PcodeOpcode::subpiece, high, {source, storage("const", 4U, 4U)})),
         one_operation_instruction("paged_value_flow", "ram", entry + 3U,
                                   operation(PcodeOpcode::piece, joined, {high, low})),
         one_operation_instruction("paged_value_flow", "ram", entry + 4U,
                                   operation(PcodeOpcode::copy, copied, {source})),
         one_operation_instruction("paged_value_flow", "ram", entry + 5U,
                                   operation(PcodeOpcode::int_add, computed,
                                             {source, storage("const", 1U, 8U)})),
         one_operation_instruction("paged_value_flow", "ram", entry + 6U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    const auto built = service.build_function(input);
    ASSERT_TRUE(built);
    const auto source_operation = std::ranges::find_if((*built)->operations, [&](const auto& candidate) {
        return candidate.low_pcode.output == std::optional<StorageLocation>{source};
    });
    ASSERT_NE(source_operation, (*built)->operations.end());
    ASSERT_TRUE(source_operation->output);
    const GlobalDfgValueFlowOrigin origin{input.function.key, *source_operation->output,
                                          (*built)->graph_version, {{32U, 40U}}};
    const auto expected = service.forward_value_flow(origin);
    ASSERT_FALSE(expected.incomplete) << expected.incomplete_reason;
    ASSERT_GE(expected.transitions.size(), 4U);

    telemetry::SpanCaptureScope span_capture;
    GlobalDfgValueFlowPageRequest first_request;
    first_request.origin = origin;
    first_request.limit = 1U;
    first_request.work_items = 1U;
    auto first_page = service.value_flow_page(first_request);
    ASSERT_TRUE(first_page);
    ASSERT_TRUE(first_page->next_cursor);
    EXPECT_TRUE(first_page->continuation_unavailable_reason.empty());
    EXPECT_EQ(first_page->work_items_processed, 1U);
    EXPECT_TRUE(first_page->has_more)
        << "A returned cursor must represent pending semantic states, not only buffered completed records.";
    const auto original_snapshot = first_page->target_snapshot_version;

    // Publishing an unrelated graph advances the live service revision, but it cannot rewrite a retained page.
    auto later_input = function_input(
        "published_after_page_one", "ram", entry + 0x100U,
        {one_operation_instruction("published_after_page_one", "ram", entry + 0x100U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}),
                                   return_flow())});
    ASSERT_TRUE(service.build_function(later_input));
    EXPECT_NE(service.get_function_inventory_snapshot().target_snapshot_version, original_snapshot);

    GlobalDataFlowService foreign_service;
    GlobalDfgValueFlowPageRequest foreign_request;
    foreign_request.cursor = first_page->next_cursor;
    foreign_request.origin.reset();
    foreign_request.limit = 1U;
    const auto foreign_cursor = foreign_service.value_flow_page(foreign_request);
    ASSERT_FALSE(foreign_cursor);
    EXPECT_EQ(foreign_cursor.error().code, DiagnosticCode::conflict);

    auto altered_cursor = *first_page->next_cursor;
    ++altered_cursor.next_transition_index;
    GlobalDfgValueFlowPageRequest altered_request;
    altered_request.cursor = altered_cursor;
    altered_request.origin.reset();
    altered_request.limit = 1U;
    const auto altered_page = service.value_flow_page(altered_request);
    ASSERT_FALSE(altered_page);
    EXPECT_EQ(altered_page.error().code, DiagnosticCode::conflict);

    std::vector<GlobalDfgNodeRef> paged_nodes = first_page->nodes;
    std::vector<GlobalDfgValueFlowTransition> paged_transitions = first_page->transitions;
    std::vector<GlobalDfgTraversalFrontier> paged_frontiers = first_page->frontiers;
    auto cursor = first_page->next_cursor;
    std::size_t page_count = 1U;
    // Continue with only the returned opaque state; page boundaries must not recompute or flatten route context.
    while (cursor) {
        GlobalDfgValueFlowPageRequest next_request;
        next_request.cursor = cursor;
        next_request.origin.reset();
        next_request.limit = 1U;
        next_request.work_items = 1U;
        const auto next_page = service.value_flow_page(next_request);
        ASSERT_TRUE(next_page);
        EXPECT_EQ(next_page->target_snapshot_version, original_snapshot);
        EXPECT_FALSE(next_page->incomplete) << next_page->incomplete_reason;
        EXPECT_LE(next_page->work_items_processed, 1U);
        paged_nodes.insert(paged_nodes.end(), next_page->nodes.begin(), next_page->nodes.end());
        paged_transitions.insert(paged_transitions.end(), next_page->transitions.begin(),
                                 next_page->transitions.end());
        paged_frontiers.insert(paged_frontiers.end(), next_page->frontiers.begin(), next_page->frontiers.end());
        cursor = next_page->next_cursor;
        ++page_count;
    }
    EXPECT_TRUE(std::ranges::is_permutation(paged_nodes, expected.nodes));
    ASSERT_EQ(paged_transitions.size(), expected.transitions.size());
    /// Compares every externally meaningful transition field so paging cannot discard contextual or range evidence.
    /// @param actual Transition copied from a returned page.
    /// @param reference Corresponding transition in the materialized result.
    /// @return True only when endpoints, ranges, semantics, guards, certainty, call sites, and witnesses agree.
    const auto same_transition = [](const GlobalDfgValueFlowTransition& actual,
                                    const GlobalDfgValueFlowTransition& reference) {
        return actual.source == reference.source && actual.destination == reference.destination &&
               actual.source_ranges == reference.source_ranges &&
               actual.destination_ranges == reference.destination_ranges && actual.semantics == reference.semantics &&
               actual.precision == reference.precision && actual.constant_bit_value == reference.constant_bit_value &&
               actual.role == reference.role && actual.operation == reference.operation &&
               actual.input_ordinal == reference.input_ordinal && actual.guard == reference.guard &&
               actual.certainty == reference.certainty && actual.call_chain == reference.call_chain &&
               actual.witnesses == reference.witnesses && actual.detail == reference.detail;
    };
    EXPECT_TRUE(std::ranges::is_permutation(paged_transitions, expected.transitions, same_transition));
    EXPECT_TRUE(std::ranges::any_of(paged_transitions, [](const auto& transition) {
        return transition.semantics == GlobalDfgValueFlowSemantics::computed_dependency &&
               transition.precision == GlobalDfgValueFlowPrecision::conservative_support &&
               transition.source_ranges == std::vector<GlobalDfgBitRange>{{32U, 40U}};
    })) << "A page boundary must retain the computed carry-support range, not degrade it to identity.";
    EXPECT_TRUE(std::ranges::any_of(paged_transitions, [&](const auto& transition) {
        return transition.operation == PcodeOpcode::subpiece && transition.source &&
               transition.source->id == *source_operation->output &&
               transition.source_ranges == std::vector<GlobalDfgBitRange>{{32U, 40U}} &&
               transition.destination_ranges == std::vector<GlobalDfgBitRange>{{0U, 8U}} &&
               transition.semantics == GlobalDfgValueFlowSemantics::extraction_or_composition &&
               transition.precision == GlobalDfgValueFlowPrecision::exact_mapping;
    })) << "SUBPIECE must preserve the exact source-to-lane map across a resumed page.";
    EXPECT_TRUE(std::ranges::any_of(paged_transitions, [&](const auto& transition) {
        return transition.operation == PcodeOpcode::piece && transition.source &&
               transition.destination_ranges == std::vector<GlobalDfgBitRange>{{32U, 40U}} &&
               transition.semantics == GlobalDfgValueFlowSemantics::extraction_or_composition &&
               transition.precision == GlobalDfgValueFlowPrecision::exact_mapping;
    })) << "PIECE must recompose the extracted high lane into its original destination bits.";
    ASSERT_EQ(paged_frontiers.size(), expected.frontiers.size());
    /// Compares structured stopping-point evidence without reducing it to the legacy first-reason string.
    /// @param actual Frontier returned in a page.
    /// @param reference Corresponding frontier in the materialized query result.
    /// @return True when node, bit ranges, reason, predicate, call route, and confidence agree.
    const auto same_frontier = [](const GlobalDfgTraversalFrontier& actual,
                                 const GlobalDfgTraversalFrontier& reference) {
        return actual.node == reference.node && actual.ranges == reference.ranges &&
               actual.reason == reference.reason && actual.guard == reference.guard &&
               actual.call_chain == reference.call_chain && actual.certainty == reference.certainty;
    };
    EXPECT_TRUE(std::ranges::is_permutation(paged_frontiers, expected.frontiers, same_frontier));

    const auto page_spans = std::ranges::count_if(span_capture.spans(), [](const auto& span) {
        return span.name == "global_dfg.query.value_flow_page";
    });
    EXPECT_EQ(page_spans, page_count + 2U)
        << "Each successful page and each rejected cursor attempt must emit one bounded query span.";
    EXPECT_TRUE(std::ranges::any_of(span_capture.spans(), [](const auto& span) {
        return span.name == "global_dfg.query.value_flow_page" &&
               std::ranges::any_of(span.attributes, [](const auto& attribute) {
                   return attribute.key == "recode.global_dfg.value_flow.page.work_items_processed" &&
                          std::holds_alternative<std::int64_t>(attribute.value) &&
                          std::get<std::int64_t>(attribute.value) == 1;
               });
    })) << "Page telemetry must expose the work budget actually consumed by the resumable analysis.";
}

/// Verifies a suspended semantic worklist rejects a source graph revision that invalidates its node identities.
/// An unrelated target-snapshot increment is safe, but replacing a graph already referenced by the cursor is not.
TEST(GlobalDfgValueFlowPage, RejectsCursorWhenReferencedGraphChanges) {
    constexpr std::uint64_t entry = 0x68d0U;
    const auto first = storage("unique", 0x20U, 8U);
    const auto second = storage("unique", 0x28U, 8U);
    const auto third = storage("unique", 0x30U, 8U);
    auto input = function_input(
        "stale_value_flow_cursor", "ram", entry,
        {one_operation_instruction("stale_value_flow_cursor", "ram", entry,
                                   operation(PcodeOpcode::copy, first, {storage("register", 0x08U, 8U)})),
         one_operation_instruction("stale_value_flow_cursor", "ram", entry + 1U,
                                   operation(PcodeOpcode::copy, second, {first})),
         one_operation_instruction("stale_value_flow_cursor", "ram", entry + 2U,
                                   operation(PcodeOpcode::copy, third, {second})),
         one_operation_instruction("stale_value_flow_cursor", "ram", entry + 3U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    const auto graph = service.build_function(input);
    ASSERT_TRUE(graph);
    const auto definition = std::ranges::find_if((*graph)->operations, [&](const auto& candidate) {
        return candidate.low_pcode.output == std::optional<StorageLocation>{first};
    });
    ASSERT_NE(definition, (*graph)->operations.end());
    ASSERT_TRUE(definition->output);

    GlobalDfgValueFlowPageRequest first_request;
    first_request.origin = GlobalDfgValueFlowOrigin{input.function.key, *definition->output,
                                                    (*graph)->graph_version, {}};
    first_request.work_items = 1U;
    const auto first_page = service.value_flow_page(first_request);
    ASSERT_TRUE(first_page);
    ASSERT_TRUE(first_page->next_cursor);

    // A malformed continuation limit must fail before touching or consuming the live cursor.
    GlobalDfgValueFlowPageRequest malformed_request;
    malformed_request.cursor = first_page->next_cursor;
    malformed_request.origin.reset();
    malformed_request.work_items = 0U;
    const auto malformed_page = service.value_flow_page(malformed_request);
    ASSERT_FALSE(malformed_page);
    EXPECT_EQ(malformed_page.error().code, DiagnosticCode::invalid_argument);

    const auto replacement = service.build_function(input);
    ASSERT_TRUE(replacement);
    EXPECT_NE((*replacement)->graph_version, (*graph)->graph_version);
    GlobalDfgValueFlowPageRequest stale_request;
    stale_request.cursor = first_page->next_cursor;
    stale_request.origin.reset();
    stale_request.work_items = 1U;
    const auto stale_page = service.value_flow_page(stale_request);
    ASSERT_FALSE(stale_page);
    EXPECT_EQ(stale_page.error().code, DiagnosticCode::conflict);
}

/// Verifies cursor-cache exhaustion reports the exact pending bit ranges instead of implying complete traversal.
/// The service may return the first bounded page, but every unexpanded state must remain visible as a frontier.
TEST(GlobalDfgValueFlowPage, ReportsPendingRangesWhenCursorRetentionIsDisabled) {
    constexpr std::uint64_t entry = 0x68d4U;
    const auto first = storage("unique", 0x20U, 8U);
    const auto second = storage("unique", 0x28U, 8U);
    const auto third = storage("unique", 0x30U, 8U);
    const auto input = function_input(
        "unretained_value_flow_cursor", "ram", entry,
        {one_operation_instruction("unretained_value_flow_cursor", "ram", entry,
                                   operation(PcodeOpcode::copy, first, {storage("register", 0x08U, 8U)})),
         one_operation_instruction("unretained_value_flow_cursor", "ram", entry + 1U,
                                   operation(PcodeOpcode::copy, second, {first})),
         one_operation_instruction("unretained_value_flow_cursor", "ram", entry + 2U,
                                   operation(PcodeOpcode::copy, third, {second})),
         one_operation_instruction("unretained_value_flow_cursor", "ram", entry + 3U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    GlobalDfgServiceOptions options;
    options.maximum_value_flow_cursor_sessions = 0U;
    GlobalDataFlowService service{options};
    const auto graph = service.build_function(input);
    ASSERT_TRUE(graph);
    const auto definition = std::ranges::find_if((*graph)->operations, [&](const auto& candidate) {
        return candidate.low_pcode.output == std::optional<StorageLocation>{first};
    });
    ASSERT_NE(definition, (*graph)->operations.end());
    ASSERT_TRUE(definition->output);

    GlobalDfgValueFlowPageRequest request;
    request.origin = GlobalDfgValueFlowOrigin{input.function.key, *definition->output,
                                              (*graph)->graph_version, {{8U, 16U}}};
    request.limit = 1U;
    request.work_items = 1U;
    const auto page = service.value_flow_page(request);
    ASSERT_TRUE(page);
    EXPECT_FALSE(page->next_cursor);
    EXPECT_EQ(page->continuation_unavailable_reason, "cursor_cache_disabled");
    EXPECT_TRUE(page->incomplete);
    EXPECT_TRUE(std::ranges::any_of(page->frontiers, [](const auto& frontier) {
        return frontier.node && frontier.ranges == std::vector<GlobalDfgBitRange>{{8U, 16U}} &&
               frontier.reason == "cursor_cache_disabled";
    })) << "A bounded page without a retained cursor must identify each omitted state and selected range.";
}

/// Upstream call-target restoration limits remain explicit on every continuation page of the same query.
TEST(GlobalDfgValueFlowPage, PreservesQueryPreparationFrontierAcrossContinuation) {
    constexpr std::uint64_t entry = 0x68d5U;
    const auto first = storage("unique", 0x20U, 8U);
    const auto second = storage("unique", 0x28U, 8U);
    const auto third = storage("unique", 0x30U, 8U);
    const auto input = function_input(
        "query_preparation_frontier", "ram", entry,
        {one_operation_instruction("query_preparation_frontier", "ram", entry,
                                   operation(PcodeOpcode::copy, first, {storage("register", 0x08U, 8U)})),
         one_operation_instruction("query_preparation_frontier", "ram", entry + 1U,
                                   operation(PcodeOpcode::copy, second, {first})),
         one_operation_instruction("query_preparation_frontier", "ram", entry + 2U,
                                   operation(PcodeOpcode::copy, third, {second})),
         one_operation_instruction("query_preparation_frontier", "ram", entry + 3U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    const auto graph = service.build_function(input);
    ASSERT_TRUE(graph);
    const auto definition = std::ranges::find_if((*graph)->operations, [&](const auto& candidate) {
        return candidate.low_pcode.output == std::optional<StorageLocation>{first};
    });
    ASSERT_NE(definition, (*graph)->operations.end());
    ASSERT_TRUE(definition->output);

    GlobalDfgValueFlowPageRequest request;
    request.origin = GlobalDfgValueFlowOrigin{input.function.key, *definition->output,
                                              (*graph)->graph_version, {{0U, 64U}}};
    request.query_preparation_incomplete_reason = "call_target_expansion_limit";
    request.limit = 1U;
    request.work_items = 1U;
    auto page = service.value_flow_page(request);
    ASSERT_TRUE(page);
    ASSERT_TRUE(page->next_cursor);
    EXPECT_TRUE(page->incomplete);
    EXPECT_EQ(page->incomplete_reason, "call_target_expansion_limit");

    std::vector<GlobalDfgTraversalFrontier> frontiers = page->frontiers;
    auto cursor = page->next_cursor;
    std::size_t continuation_count{};
    while (cursor && continuation_count++ < 16U) {
        GlobalDfgValueFlowPageRequest continuation;
        continuation.cursor = cursor;
        continuation.limit = 1U;
        continuation.work_items = 1U;
        page = service.value_flow_page(continuation);
        ASSERT_TRUE(page);
        EXPECT_TRUE(page->incomplete) << page->incomplete_reason;
        EXPECT_EQ(page->incomplete_reason, "call_target_expansion_limit");
        frontiers.insert(frontiers.end(), page->frontiers.begin(), page->frontiers.end());
        cursor = page->next_cursor;
    }
    EXPECT_FALSE(cursor) << "The small fixture must finish within its bounded page count";
    EXPECT_EQ(std::ranges::count_if(frontiers, [](const auto& frontier) {
        return frontier.reason == "call_target_expansion_limit" && frontier.node.has_value();
    }), 1U);
}

/// Verifies a state-budget stop identifies the omitted value ranges and pages those frontiers without loss.
/// The legacy incomplete reason remains available, while clients can inspect every retained stopping context.
TEST(GlobalDfgValueFlowFrontier, StateBudgetReportsAndPagesExactPendingRanges) {
    constexpr std::uint64_t entry = 0x68d8U;
    const auto rcx = storage("register", 0x08U, 8U);
    const auto source = storage("unique", 0x20U, 8U);
    const auto copied = storage("unique", 0x28U, 8U);
    const auto computed = storage("unique", 0x30U, 8U);
    const auto input = function_input(
        "frontier_value_flow", "ram", entry,
        {one_operation_instruction("frontier_value_flow", "ram", entry,
                                   operation(PcodeOpcode::copy, source, {rcx})),
         one_operation_instruction("frontier_value_flow", "ram", entry + 1U,
                                   operation(PcodeOpcode::copy, copied, {source})),
         one_operation_instruction("frontier_value_flow", "ram", entry + 2U,
                                   operation(PcodeOpcode::int_add, computed,
                                             {source, storage("const", 1U, 8U)})),
         one_operation_instruction("frontier_value_flow", "ram", entry + 3U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    const auto built = service.build_function(input);
    ASSERT_TRUE(built);
    const auto source_operation = std::ranges::find_if((*built)->operations, [&](const auto& candidate) {
        return candidate.low_pcode.output == std::optional<StorageLocation>{source};
    });
    ASSERT_NE(source_operation, (*built)->operations.end());
    ASSERT_TRUE(source_operation->output);
    const GlobalDfgValueFlowOrigin origin{input.function.key, *source_operation->output,
                                          (*built)->graph_version, {{0U, 64U}}};
    GlobalDfgValueFlowPolicy policy;
    policy.query.maximum_visited_states = 1U;

    const auto slice = service.forward_slice(
        GlobalDfgSliceOrigin{input.function.key, *source_operation->output, false, (*built)->graph_version},
        policy.query);
    EXPECT_TRUE(slice.incomplete);
    EXPECT_EQ(slice.incomplete_reason, "visited_state_budget");
    ASSERT_FALSE(slice.frontiers.empty());
    EXPECT_TRUE(std::ranges::any_of(slice.frontiers, [](const auto& frontier) {
        return frontier.node.has_value() && frontier.reason == "visited_state_budget";
    })) << "A budget result must name a pending graph state instead of only reporting a global string.";

    const auto expected = service.forward_value_flow(origin, policy);
    ASSERT_TRUE(expected.incomplete);
    ASSERT_FALSE(expected.incomplete_reason.empty());
    ASSERT_GE(expected.frontiers.size(), 2U);
    EXPECT_FALSE(expected.frontiers_truncated);
    EXPECT_TRUE(std::ranges::any_of(expected.frontiers, [&](const auto& frontier) {
        return frontier.node && !frontier.node->is_operation && frontier.ranges == origin.ranges &&
               frontier.reason == expected.incomplete_reason && frontier.guard == "true";
    })) << "The exact selected bit interval and path predicate must reach the unresolved destination frontier.";

    GlobalDfgValueFlowPageRequest first_request;
    first_request.origin = origin;
    first_request.policy = policy;
    first_request.limit = 1U;
    const auto first_page = service.value_flow_page(first_request);
    ASSERT_TRUE(first_page);
    ASSERT_TRUE(first_page->next_cursor);
    EXPECT_TRUE(first_page->incomplete);
    EXPECT_EQ(first_page->incomplete_reason, expected.incomplete_reason);

    std::vector<GlobalDfgTraversalFrontier> paged_frontiers = first_page->frontiers;
    auto cursor = first_page->next_cursor;
    while (cursor) {
        GlobalDfgValueFlowPageRequest next_request;
        next_request.cursor = cursor;
        next_request.origin.reset();
        next_request.policy = policy;
        next_request.limit = 1U;
        next_request.work_items = 1U;
        const auto next_page = service.value_flow_page(next_request);
        ASSERT_TRUE(next_page);
        EXPECT_TRUE(next_page->incomplete);
        paged_frontiers.insert(paged_frontiers.end(), next_page->frontiers.begin(), next_page->frontiers.end());
        cursor = next_page->next_cursor;
    }
    ASSERT_EQ(paged_frontiers.size(), expected.frontiers.size());
    /// Matches every structured incomplete-frontier field while ignoring the intentionally different page order.
    /// @param actual Frontier produced by the resumable page worklist.
    /// @param reference Frontier from the sorted materialized result.
    /// @return True only when location, ranges, reason, guard, call route, and certainty all agree.
    const auto same_frontier = [](const GlobalDfgTraversalFrontier& actual,
                                  const GlobalDfgTraversalFrontier& reference) {
        return actual.node == reference.node && actual.ranges == reference.ranges &&
               actual.reason == reference.reason && actual.guard == reference.guard &&
               actual.call_chain == reference.call_chain && actual.certainty == reference.certainty;
    };
    EXPECT_TRUE(std::ranges::is_permutation(paged_frontiers, expected.frontiers, same_frontier));
}

/// Verifies the value-flow page cache evicts an old completed session at its configured capacity.
/// An evicted cursor must fail explicitly so clients can restart instead of silently omitting transitions.
TEST(GlobalDfgValueFlowPage, BoundedCursorCacheExpiresLeastRecentlyUsedSession) {
    constexpr std::uint64_t first_entry = 0x68e0U;
    constexpr std::uint64_t second_entry = 0x6900U;
    /// Builds two exact COPY transitions so a one-record page must keep a continuation alive.
    /// @param name Stable function identity for the independent fixture graph.
    /// @param entry Entry address used to derive deterministic instruction addresses.
    /// @return Function input whose first operation result reaches two later consumers.
    const auto make_chain = [](std::string name, std::uint64_t entry) {
        const auto function_name = name;
        const auto first = storage("unique", 0x20U, 8U);
        const auto second = storage("unique", 0x28U, 8U);
        const auto third = storage("unique", 0x30U, 8U);
        return function_input(
            std::move(name), "ram", entry,
            {one_operation_instruction(function_name, "ram", entry,
                                       operation(PcodeOpcode::copy, first, {storage("register", 0x08U, 8U)})),
             one_operation_instruction(function_name, "ram", entry + 1U,
                                       operation(PcodeOpcode::copy, second, {first})),
             one_operation_instruction(function_name, "ram", entry + 2U,
                                       operation(PcodeOpcode::copy, third, {second})),
             one_operation_instruction(function_name, "ram", entry + 3U,
                                       operation(PcodeOpcode::return_op, std::nullopt,
                                                 {storage("const", 0U)}),
                                       return_flow())});
    };
    GlobalDfgServiceOptions options;
    options.maximum_value_flow_cursor_sessions = 1U;
    options.maximum_value_flow_cursor_bytes = 1024U * 1024U;
    GlobalDataFlowService service{options};
    const auto first_graph = service.build_function(make_chain("first_cursor_chain", first_entry));
    const auto second_graph = service.build_function(make_chain("second_cursor_chain", second_entry));
    ASSERT_TRUE(first_graph);
    ASSERT_TRUE(second_graph);
    /// Finds the first operation's SSA result without relying on process-local ID values.
    /// @param graph Immutable graph containing one of the two independent copy-chain fixtures.
    /// @return Revision-qualified origin, or empty when the fixture shape changed unexpectedly.
    const auto origin_for = [](const GlobalDfgLocalGraph& graph) -> std::optional<GlobalDfgValueFlowOrigin> {
        const auto operation = std::ranges::find_if(graph.operations, [](const auto& candidate) {
            return candidate.low_pcode.output == std::optional<StorageLocation>{storage("unique", 0x20U, 8U)};
        });
        if (operation == graph.operations.end() || !operation->output)
            return std::nullopt;
        return GlobalDfgValueFlowOrigin{graph.function, *operation->output, graph.graph_version, {}};
    };
    const auto first_origin = origin_for(**first_graph);
    const auto second_origin = origin_for(**second_graph);
    ASSERT_TRUE(first_origin);
    ASSERT_TRUE(second_origin);

    GlobalDfgValueFlowPageRequest first_request;
    first_request.origin = first_origin;
    first_request.limit = 1U;
    const auto first_page = service.value_flow_page(first_request);
    ASSERT_TRUE(first_page);
    ASSERT_TRUE(first_page->next_cursor);

    GlobalDfgValueFlowPageRequest second_request;
    second_request.origin = second_origin;
    second_request.limit = 1U;
    const auto second_page = service.value_flow_page(second_request);
    ASSERT_TRUE(second_page);
    ASSERT_TRUE(second_page->next_cursor);

    GlobalDfgValueFlowPageRequest expired_request;
    expired_request.cursor = first_page->next_cursor;
    expired_request.origin.reset();
    expired_request.limit = 1U;
    const auto expired_page = service.value_flow_page(expired_request);
    ASSERT_FALSE(expired_page);
    EXPECT_EQ(expired_page.error().code, DiagnosticCode::resource_unavailable);
}

/// Verifies abandoned slice and transparent value-flow cursors expire by idle time, even without cache pressure.
TEST(GlobalDfgTraversalPage, IdleTimeoutReleasesAbandonedWorklists) {
    constexpr std::uint64_t entry = 0x6930U;
    const auto first = storage("unique", 0x20U, 8U);
    const auto second = storage("unique", 0x28U, 8U);
    const auto third = storage("unique", 0x30U, 8U);
    auto input = function_input(
        "idle_cursor_chain", "ram", entry,
        {one_operation_instruction("idle_cursor_chain", "ram", entry,
                                   operation(PcodeOpcode::copy, first, {storage("register", 0x08U, 8U)})),
         one_operation_instruction("idle_cursor_chain", "ram", entry + 1U,
                                   operation(PcodeOpcode::copy, second, {first})),
         one_operation_instruction("idle_cursor_chain", "ram", entry + 2U,
                                   operation(PcodeOpcode::copy, third, {second})),
         one_operation_instruction("idle_cursor_chain", "ram", entry + 3U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}),
                                   return_flow())});
    GlobalDfgServiceOptions options;
    options.cursor_idle_timeout = std::chrono::milliseconds{1};
    GlobalDataFlowService service{options};
    const auto graph = service.build_function(input);
    ASSERT_TRUE(graph);
    const auto definition = std::ranges::find_if((*graph)->operations, [&](const auto& candidate) {
        return candidate.low_pcode.output == std::optional<StorageLocation>{first};
    });
    ASSERT_NE(definition, (*graph)->operations.end());
    ASSERT_TRUE(definition->output);

    GlobalDfgSlicePageRequest slice_request;
    slice_request.origin = GlobalDfgSliceOrigin{input.function.key, *definition->output, false,
                                                (*graph)->graph_version};
    slice_request.work_items = 1U;
    const auto slice_page = service.slice_page(slice_request);
    ASSERT_TRUE(slice_page);
    ASSERT_TRUE(slice_page->next_cursor);

    GlobalDfgValueFlowPageRequest value_flow_request;
    value_flow_request.origin = GlobalDfgValueFlowOrigin{input.function.key, *definition->output,
                                                         (*graph)->graph_version, {}};
    value_flow_request.limit = 1U;
    value_flow_request.work_items = 1U;
    const auto value_flow_page = service.value_flow_page(value_flow_request);
    ASSERT_TRUE(value_flow_page);
    ASSERT_TRUE(value_flow_page->next_cursor);

    std::this_thread::sleep_for(std::chrono::milliseconds{20});

    GlobalDfgValueFlowPageRequest expired_value_flow;
    expired_value_flow.cursor = value_flow_page->next_cursor;
    expired_value_flow.origin.reset();
    expired_value_flow.limit = 1U;
    const auto expired_value_flow_page = service.value_flow_page(expired_value_flow);
    ASSERT_FALSE(expired_value_flow_page);
    EXPECT_EQ(expired_value_flow_page.error().code, DiagnosticCode::resource_unavailable);
    EXPECT_NE(expired_value_flow_page.error().message.find("expired"), std::string::npos);

    GlobalDfgSlicePageRequest expired_slice;
    expired_slice.cursor = slice_page->next_cursor;
    expired_slice.origin.reset();
    expired_slice.work_items = 1U;
    const auto expired_slice_page = service.slice_page(expired_slice);
    ASSERT_FALSE(expired_slice_page);
    EXPECT_EQ(expired_slice_page.error().code, DiagnosticCode::resource_unavailable);
    EXPECT_NE(expired_slice_page.error().message.find("expired"), std::string::npos);
}

/// Verifies clients can release a partially consumed page session and immediately discard its continuation.
/// Explicit release bounds memory when a consumer abandons a large traversal before reading its final page.
TEST(GlobalDfgValueFlowPage, ExplicitReleaseDiscardsRetainedResult) {
    constexpr std::uint64_t entry = 0x6920U;
    const auto first = storage("unique", 0x20U, 8U);
    const auto second = storage("unique", 0x28U, 8U);
    const auto third = storage("unique", 0x30U, 8U);
    auto input = function_input(
        "released_cursor_chain", "ram", entry,
        {one_operation_instruction("released_cursor_chain", "ram", entry,
                                   operation(PcodeOpcode::copy, first, {storage("register", 0x08U, 8U)})),
         one_operation_instruction("released_cursor_chain", "ram", entry + 1U,
                                   operation(PcodeOpcode::copy, second, {first})),
         one_operation_instruction("released_cursor_chain", "ram", entry + 2U,
                                   operation(PcodeOpcode::copy, third, {second})),
         one_operation_instruction("released_cursor_chain", "ram", entry + 3U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    const auto graph = service.build_function(input);
    ASSERT_TRUE(graph);
    const auto definition = std::ranges::find_if((*graph)->operations, [&](const auto& candidate) {
        return candidate.low_pcode.output == std::optional<StorageLocation>{first};
    });
    ASSERT_NE(definition, (*graph)->operations.end());
    ASSERT_TRUE(definition->output);

    GlobalDfgValueFlowPageRequest first_request;
    first_request.origin = GlobalDfgValueFlowOrigin{input.function.key, *definition->output,
                                                    (*graph)->graph_version, {}};
    first_request.limit = 1U;
    const auto first_page = service.value_flow_page(first_request);
    ASSERT_TRUE(first_page);
    ASSERT_TRUE(first_page->next_cursor);

    const auto released = service.release_value_flow_cursor(*first_page->next_cursor);
    ASSERT_TRUE(released);
    const auto released_again = service.release_value_flow_cursor(*first_page->next_cursor);
    EXPECT_TRUE(released_again) << "Release is idempotent for a session that has already been discarded.";

    GlobalDfgValueFlowPageRequest continuation;
    continuation.cursor = first_page->next_cursor;
    continuation.origin.reset();
    continuation.limit = 1U;
    const auto after_release = service.value_flow_page(continuation);
    ASSERT_FALSE(after_release);
    EXPECT_EQ(after_release.error().code, DiagnosticCode::resource_unavailable);
}

/// Verifies a callee entry remains distinct for each known caller when one backward slice expands its context.
/// Both definitions must survive traversal even though the callee-local input node and storage are identical.
TEST(GlobalDfgCallBoundary, BackwardSliceKeepsMultipleCallerContexts) {
    constexpr std::uint64_t callee_entry = 0x68d0U;
    constexpr std::uint64_t first_entry = 0x68f0U;
    constexpr std::uint64_t second_entry = 0x6910U;
    const auto rcx = storage("register", 0x08U);
    const auto result = storage("register", 0U);
    auto callee = function_input(
        "multi_context_callee", "ram", callee_entry,
        {one_operation_instruction("multi_context_callee", "ram", callee_entry,
                                   operation(PcodeOpcode::copy, result, {rcx})),
         one_operation_instruction("multi_context_callee", "ram", callee_entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    /// Creates one caller with a distinct entry definition and an otherwise identical direct call boundary.
    /// @param name Stable function identity reused by its decoded instruction records.
    /// @param caller_entry Address separating this caller's local graph.
    /// @param constant Register value that must remain attributable to this caller.
    /// @return Function input for one caller context.
    const auto make_caller = [&](std::string name, std::uint64_t caller_entry, std::uint64_t constant) {
        const auto instruction_name = name;
        return function_input(
            std::move(name), "ram", caller_entry,
            {one_operation_instruction(instruction_name, "ram", caller_entry,
                                       operation(PcodeOpcode::copy, rcx, {storage("const", constant)})),
             one_operation_instruction(instruction_name, "ram", caller_entry + 1U,
                                       operation(PcodeOpcode::call, std::nullopt,
                                                 {storage("const", callee_entry)}),
                                       FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, callee_entry},
                                                std::nullopt, true, false}),
             one_operation_instruction(instruction_name, "ram", caller_entry + 2U,
                                       operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                       return_flow())});
    };
    auto first_caller = make_caller("multi_context_first", first_entry, 0x11U);
    auto second_caller = make_caller("multi_context_second", second_entry, 0x22U);
    GlobalDataFlowService service;
    const auto callee_graph = service.build_function(callee);
    ASSERT_TRUE(callee_graph);
    const auto first_graph = service.build_function(first_caller);
    ASSERT_TRUE(first_graph);
    const auto second_graph = service.build_function(second_caller);
    ASSERT_TRUE(second_graph);
    const auto consumer = std::ranges::find_if((*callee_graph)->operations, [&](const GlobalDfgOperation& operation) {
        return operation.low_pcode.opcode == PcodeOpcode::copy &&
               operation.low_pcode.output == std::optional<StorageLocation>{result};
    });
    ASSERT_NE(consumer, (*callee_graph)->operations.end());
    const auto slice = service.backward_slice(
        GlobalDfgSliceOrigin{callee.function.key, consumer->id, true});
    EXPECT_FALSE(slice.incomplete);
    for (const auto& caller_graph : {*first_graph, *second_graph}) {
        const auto definition = std::ranges::find_if(caller_graph->operations, [&](const GlobalDfgOperation& operation) {
            return operation.low_pcode.output == std::optional<StorageLocation>{rcx};
        });
        ASSERT_NE(definition, caller_graph->operations.end());
        EXPECT_TRUE(std::ranges::any_of(slice.nodes, [&](const GlobalDfgNodeRef& node) {
            return node.function == caller_graph->function && node.is_operation && node.id == definition->id;
        }));
    }
}

/// Verifies call effects connect callee exit definitions to the matching caller continuation in both slice directions.
/// The callee overwrites RCX, so neither direction may substitute an unrelated caller's input or another exit value.
TEST(GlobalDfgCallBoundary, SlicesMatchCalleeOutputToCallerContinuation) {
    constexpr std::uint64_t callee_entry = 0x6920U;
    constexpr std::uint64_t caller_entry = 0x6940U;
    const auto rcx = storage("register", 0x08U);
    const auto rax = storage("register", 0U);
    auto callee = function_input(
        "matched_return_callee", "ram", callee_entry,
        {one_operation_instruction("matched_return_callee", "ram", callee_entry,
                                   operation(PcodeOpcode::copy, rcx, {storage("const", 0x99U)})),
         one_operation_instruction("matched_return_callee", "ram", callee_entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    auto caller = function_input(
        "matched_return_caller", "ram", caller_entry,
        {one_operation_instruction("matched_return_caller", "ram", caller_entry,
                                   operation(PcodeOpcode::call, std::nullopt, {storage("const", callee_entry)}),
                                   FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, callee_entry},
                                            std::nullopt, true, false}),
         one_operation_instruction("matched_return_caller", "ram", caller_entry + 1U,
                                   operation(PcodeOpcode::copy, rax, {rcx})),
         one_operation_instruction("matched_return_caller", "ram", caller_entry + 2U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    const auto callee_graph = service.build_function(callee);
    ASSERT_TRUE(callee_graph);
    const auto caller_graph = service.build_function(caller);
    ASSERT_TRUE(caller_graph);
    const auto definition = std::ranges::find_if((*callee_graph)->operations, [&](const GlobalDfgOperation& operation) {
        return operation.low_pcode.output == std::optional<StorageLocation>{rcx};
    });
    const auto continuation = std::ranges::find_if((*caller_graph)->operations, [&](const GlobalDfgOperation& operation) {
        return operation.low_pcode.output == std::optional<StorageLocation>{rax};
    });
    ASSERT_NE(definition, (*callee_graph)->operations.end());
    ASSERT_NE(continuation, (*caller_graph)->operations.end());
    ASSERT_TRUE(definition->output);
    const auto forward = service.forward_slice(
        GlobalDfgSliceOrigin{callee.function.key, *definition->output, false});
    EXPECT_FALSE(forward.incomplete) << forward.incomplete_reason;
    EXPECT_TRUE(std::ranges::any_of(forward.nodes, [&](const GlobalDfgNodeRef& node) {
        return node.function == caller.function.key && node.is_operation && node.id == continuation->id;
    }));
    EXPECT_TRUE(std::ranges::any_of(forward.edges, [](const GlobalDfgSliceEdge& edge) {
        return edge.kind == GlobalDfgEdgeKind::call_effect;
    })) << "Returned state must retain its typed call-effect edge";
    const auto backward = service.backward_slice(
        GlobalDfgSliceOrigin{caller.function.key, continuation->id, true});
    EXPECT_FALSE(backward.incomplete);
    EXPECT_TRUE(std::ranges::any_of(backward.nodes, [&](const GlobalDfgNodeRef& node) {
        return node.function == callee.function.key && node.is_operation && node.id == definition->id;
    }));
}

/// Verifies shared callee output contexts return to their own guarded caller continuations.
/// The flattened result must preserve each caller guard and never pair Y's continuation with Z's discriminator path.
TEST(GlobalDfgCallBoundary, CrossReturnContextsKeepCallerGuardsMatched) {
    constexpr std::uint64_t callee_entry = 0x6950U;
    constexpr std::uint64_t first_entry = 0x6970U;
    constexpr std::uint64_t second_entry = 0x6990U;
    const auto object = storage("register", 0x08U, 8U);
    const auto rcx = storage("register", 0x08U, 8U);
    const auto rax = storage("register", 0U, 8U);
    const auto callee = function_input(
        "cross_return_shared_callee", "ram", callee_entry,
        {one_operation_instruction("cross_return_shared_callee", "ram", callee_entry,
                                   operation(PcodeOpcode::copy, rcx, {storage("const", 0x99U, 8U)})),
         one_operation_instruction("cross_return_shared_callee", "ram", callee_entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}), return_flow())});
    /// Builds one caller whose tag value guards the shared call and resulting RCX continuation.
    /// @param name Stable function label used by its Low P-code instruction identities.
    /// @param entry Caller entry separating its graph from the other call context.
    /// @param tag Discriminator value required to reach this caller's call continuation.
    /// @return Low P-code snapshot containing a tag LOAD, guarded CALL, and post-call RCX consumer.
    const auto make_caller = [&](std::string name, std::uint64_t entry, std::uint64_t tag) {
        const auto caller_tag_address = storage("unique", entry + 0x10U, 8U);
        const auto caller_tag_value = storage("unique", entry + 0x18U, 4U);
        const auto caller_condition = storage("unique", entry + 0x20U, 1U);
        FlowInfo branch_flow;
        branch_flow.kind = FlowKind::conditional_branch;
        branch_flow.target = Address{AddressSpaceId{"ram"}, entry + 5U};
        branch_flow.has_fallthrough = true;
        FlowInfo call_flow;
        call_flow.kind = FlowKind::call;
        call_flow.target = Address{AddressSpaceId{"ram"}, callee_entry};
        call_flow.has_fallthrough = true;
        return function_input(
            name, "ram", entry,
            {one_operation_instruction(name, "ram", entry,
                                       operation(PcodeOpcode::int_add, caller_tag_address,
                                                 {object, storage("const", 4U, 8U)})),
             one_operation_instruction(name, "ram", entry + 1U,
                                       operation(PcodeOpcode::load, caller_tag_value,
                                                 {storage("const", 1U), caller_tag_address}, memory_space("ram"))),
             one_operation_instruction(name, "ram", entry + 2U,
                                       operation(PcodeOpcode::int_equal, caller_condition,
                                                 {caller_tag_value, storage("const", tag, 4U)})),
             one_operation_instruction(name, "ram", entry + 3U,
                                       operation(PcodeOpcode::cbranch, std::nullopt,
                                                 {storage("const", entry + 5U), caller_condition}), branch_flow),
             one_operation_instruction(name, "ram", entry + 4U,
                                       operation(PcodeOpcode::return_op, std::nullopt,
                                                 {storage("const", 0U)}), return_flow()),
             one_operation_instruction(name, "ram", entry + 5U,
                                       operation(PcodeOpcode::call, std::nullopt,
                                                 {storage("const", callee_entry)}), call_flow),
             one_operation_instruction(name, "ram", entry + 6U,
                                       operation(PcodeOpcode::copy, rax, {rcx})),
             one_operation_instruction(name, "ram", entry + 7U,
                                       operation(PcodeOpcode::return_op, std::nullopt,
                                                 {storage("const", 0U)}), return_flow())});
    };
    const auto first_caller = make_caller("cross_return_vehicle", first_entry, 1U);
    const auto second_caller = make_caller("cross_return_ped", second_entry, 2U);

    GlobalDataFlowService service;
    const auto callee_graph = service.build_function(callee);
    ASSERT_TRUE(callee_graph);
    const auto first_graph = service.build_function(first_caller);
    ASSERT_TRUE(first_graph);
    const auto second_graph = service.build_function(second_caller);
    ASSERT_TRUE(second_graph);
    const auto callee_definition = std::ranges::find_if((*callee_graph)->operations, [&](const auto& op) {
        return op.low_pcode.output == std::optional<StorageLocation>{rcx};
    });
    const auto first_continuation = std::ranges::find_if((*first_graph)->operations, [&](const auto& op) {
        return op.low_pcode.output == std::optional<StorageLocation>{rax};
    });
    const auto second_continuation = std::ranges::find_if((*second_graph)->operations, [&](const auto& op) {
        return op.low_pcode.output == std::optional<StorageLocation>{rax};
    });
    ASSERT_FALSE((*first_graph)->call_boundaries.empty());
    ASSERT_FALSE((*second_graph)->call_boundaries.empty());
    const auto find_returned_call_value = [&](const GlobalDfgLocalGraph& graph) {
        return std::ranges::find_if(graph.values, [&](const auto& value) {
            return value.kind == GlobalDfgValueKind::call_effect && value.storage == rcx &&
                   value.call_site == graph.call_boundaries.front().id;
        });
    };
    const auto first_returned = find_returned_call_value(**first_graph);
    const auto second_returned = find_returned_call_value(**second_graph);
    ASSERT_NE(callee_definition, (*callee_graph)->operations.end());
    ASSERT_TRUE(callee_definition->output);
    ASSERT_NE(first_continuation, (*first_graph)->operations.end());
    ASSERT_NE(second_continuation, (*second_graph)->operations.end());
    ASSERT_NE(first_returned, (*first_graph)->values.end());
    ASSERT_NE(second_returned, (*second_graph)->values.end());

    const auto forward = service.forward_slice(
        GlobalDfgSliceOrigin{callee.function.key, *callee_definition->output, false});
    EXPECT_FALSE(forward.incomplete) << forward.incomplete_reason;
    /// Checks each call-effect result is linked to its own caller and carries that caller's guard.
    /// @param caller_function Function that owns the matched call-site result.
    /// @param returned_value Stable call-effect value ID materialized for that exact caller call site.
    /// @param continuation Stable operation ID that consumes the call-effect value after the return.
    /// @param expected_tag Guard fragment that must identify the caller's own branch.
    /// @param forbidden_tag Guard fragment that would indicate cross-return context pairing.
    /// @return No value; assertions validate value ownership, local use, and caller-specific guard ownership.
    const auto matching_return_guard = [&](const FunctionKey& caller_function, GlobalDfgId returned_value,
                                           GlobalDfgId continuation,
                                           std::string_view expected_tag, std::string_view forbidden_tag) {
        std::vector<std::string> guards;
        for (const auto& edge : forward.edges) {
            if (edge.kind == GlobalDfgEdgeKind::call_effect && edge.dependent.function == caller_function &&
                !edge.dependent.is_operation && edge.dependent.id == returned_value)
                guards.push_back(edge.guard);
        }
        EXPECT_FALSE(guards.empty()) << "The callee output must reach the matching call-site result";
        const auto caller_graph = caller_function == first_caller.function.key ? *first_graph : *second_graph;
        const auto returned = std::ranges::find(caller_graph->values, returned_value, &GlobalDfgValue::id);
        ASSERT_NE(returned, caller_graph->values.end());
        EXPECT_TRUE(std::ranges::any_of(returned->uses, [&](const GlobalDfgUseRef& use) {
            return !use.consumer_is_value && use.consumer == continuation;
        })) << "The call-site result must feed only its own caller's continuation graph";
        EXPECT_TRUE(std::ranges::all_of(guards, [&](const std::string& guard) {
            return guard.find(expected_tag) != std::string::npos && guard.find(forbidden_tag) == std::string::npos;
        })) << "A return edge was paired with a different caller's tag path";
    };
    matching_return_guard(first_caller.function.key, first_returned->id, first_continuation->id,
                          "const:1:4", "const:2:4");
    matching_return_guard(second_caller.function.key, second_returned->id, second_continuation->id,
                          "const:2:4", "const:1:4");
}

/// Verifies a definition entering one side of a diamond reaches the join PHI and its consumer in a forward slice.
/// The PHI use index must mirror its ordered incoming-value list for bidirectional traversal to agree.
TEST(GlobalDfgSlice, ForwardSliceTraversesPhiInputs) {
    constexpr std::uint64_t entry = 0x68e0U;
    const auto rax = storage("register", 0U);
    const auto rdx = storage("register", 0x08U);
    auto input = function_input(
        "phi_forward_slice", "ram", entry,
        {one_operation_instruction("phi_forward_slice", "ram", entry,
                                   operation(PcodeOpcode::cbranch, std::nullopt,
                                             {storage("const", entry + 3U), storage("register", 0x90U, 1U)}),
                                   conditional_flow("ram", entry + 3U)),
         one_operation_instruction("phi_forward_slice", "ram", entry + 1U,
                                   operation(PcodeOpcode::copy, rax, {storage("const", 1U)})),
         one_operation_instruction("phi_forward_slice", "ram", entry + 2U,
                                   operation(PcodeOpcode::branch, std::nullopt,
                                             {storage("const", entry + 4U)}),
                                   branch_flow("ram", entry + 4U)),
         one_operation_instruction("phi_forward_slice", "ram", entry + 3U,
                                   operation(PcodeOpcode::copy, rax, {storage("const", 2U)})),
         one_operation_instruction("phi_forward_slice", "ram", entry + 4U,
                                   operation(PcodeOpcode::copy, rdx, {rax})),
         one_operation_instruction("phi_forward_slice", "ram", entry + 5U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    const auto graph = service.build_function(input);
    ASSERT_TRUE(graph);
    const auto left_definition = std::ranges::find_if((*graph)->operations, [&](const GlobalDfgOperation& operation) {
        return operation.instruction_address.offset == entry + 1U;
    });
    const auto consumer = std::ranges::find_if((*graph)->operations, [&](const GlobalDfgOperation& operation) {
        return operation.instruction_address.offset == entry + 4U;
    });
    ASSERT_NE(left_definition, (*graph)->operations.end());
    ASSERT_NE(consumer, (*graph)->operations.end());
    ASSERT_TRUE(left_definition->output);
    const auto slice = service.forward_slice(
        GlobalDfgSliceOrigin{input.function.key, *left_definition->output, false});
    EXPECT_TRUE(std::ranges::any_of(slice.nodes, [&](const GlobalDfgNodeRef& node) {
        return node.function == input.function.key && !node.is_operation &&
               std::ranges::any_of((*graph)->values, [&](const GlobalDfgValue& value) {
                   return value.id == node.id && value.kind == GlobalDfgValueKind::phi;
               });
    }));
    EXPECT_TRUE(std::ranges::any_of(slice.nodes, [&](const GlobalDfgNodeRef& node) {
        return node.function == input.function.key && node.is_operation && node.id == consumer->id;
    }));
    EXPECT_TRUE(std::ranges::any_of(slice.edges, [](const GlobalDfgSliceEdge& edge) {
        return edge.kind == GlobalDfgEdgeKind::phi_incoming;
    })) << "The arm-to-PHI path must retain its exact incoming-edge relation type";
}

/// Verifies complete indirect candidates join the caller's preserved definition with an exact callee write.
/// Both operation-output references must remain guarded by their selected target, independent of registry order.
TEST(GlobalDfgCallBoundary, MultipleTargetsJoinPreservedAndExactWriteEffects) {
    constexpr std::uint64_t caller_entry = 0x4300U;
    constexpr std::uint64_t preserving_entry = 0x4400U;
    constexpr std::uint64_t writing_entry = 0x4500U;
    const auto rcx = storage("register", 0x08U);
    const auto target = storage("unique", 0x28U);
    FlowInfo indirect_flow;
    indirect_flow.kind = FlowKind::indirect_call;
    indirect_flow.indirect_target = target;
    auto caller = function_input(
        "multi_target_caller", "ram", caller_entry,
        {one_operation_instruction("multi_target_caller", "ram", caller_entry,
                                   operation(PcodeOpcode::copy, rcx, {storage("const", 100U)})),
         one_operation_instruction("multi_target_caller", "ram", caller_entry + 1U,
                                   operation(PcodeOpcode::call_ind, std::nullopt, {target}), indirect_flow),
         one_operation_instruction("multi_target_caller", "ram", caller_entry + 2U,
                                   operation(PcodeOpcode::copy, storage("register", 0U), {rcx})),
         one_operation_instruction("multi_target_caller", "ram", caller_entry + 3U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}),
                                   return_flow())});
    auto preserving = function_input(
        "preserving_target", "ram", preserving_entry,
        {one_operation_instruction("preserving_target", "ram", preserving_entry,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}),
                                   return_flow())});
    auto writing = function_input(
        "writing_target", "ram", writing_entry,
        {one_operation_instruction("writing_target", "ram", writing_entry,
                                   operation(PcodeOpcode::copy, rcx, {storage("const", 200U)})),
         one_operation_instruction("writing_target", "ram", writing_entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    ASSERT_TRUE(service.build_function(preserving));
    const auto writing_graph = service.build_function(writing);
    ASSERT_TRUE(writing_graph);
    const auto writing_definition = std::ranges::find_if((*writing_graph)->operations, [&](const auto& item) {
        return item.low_pcode.output == std::optional<StorageLocation>{rcx};
    });
    ASSERT_NE(writing_definition, (*writing_graph)->operations.end());
    const auto caller_graph = service.build_function(caller);
    ASSERT_TRUE(caller_graph);
    const auto call = std::ranges::find_if((*caller_graph)->call_boundaries, [](const auto& boundary) {
        return boundary.kind == GlobalDfgCallKind::indirect;
    });
    ASSERT_NE(call, (*caller_graph)->call_boundaries.end());
    const auto caller_definition = std::ranges::find_if((*caller_graph)->operations, [&](const auto& item) {
        return item.low_pcode.output == std::optional<StorageLocation>{rcx};
    });
    ASSERT_NE(caller_definition, (*caller_graph)->operations.end());
    ASSERT_TRUE(service.update_call_targets(call->id,
                                            {preserving.function.key, writing.function.key}, false));
    const auto output = service.resolve_call_output(call->id, GlobalDfgLocation{rcx, false, {}});
    ASSERT_TRUE(output);
    EXPECT_FALSE(output->has_unresolved_remainder) << output->incomplete_reason;
    const auto preserved_value = std::ranges::find_if(output->alternatives, [&](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::operation_output &&
               alternative.value.function == caller.function.key &&
               alternative.value.value_id == caller_definition->output;
    });
    const auto written_value = std::ranges::find_if(output->alternatives, [&](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::operation_output &&
               alternative.value.function == writing.function.key &&
               alternative.value.value_id == writing_definition->output;
    });
    ASSERT_NE(preserved_value, output->alternatives.end());
    ASSERT_NE(written_value, output->alternatives.end());
    EXPECT_TRUE(preserved_value->guard.starts_with("target("));
    EXPECT_TRUE(written_value->guard.starts_with("target("));
    EXPECT_NE(preserved_value->guard, written_value->guard)
        << "Each exact value must remain associated with its distinct indirect-target branch";
    EXPECT_FALSE(std::ranges::any_of(output->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::unknown;
    }));
}

/// Verifies a same-block full-width exact store strongly resolves a following memory read to its stored constant.
/// The query precedes the LOAD, and its telemetry must distinguish this singleton proof from a weak path alternative.
TEST(GlobalDfgMemory, ExactDominatingStoreResolvesLoadContents) {
    telemetry::SpanCaptureScope spans;
    constexpr std::uint64_t entry = 0x4a00U;
    const auto load_output = storage("unique", 0x20U, 4U);
    auto input = function_input(
        "exact_memory", "ram", entry,
        {one_operation_instruction("exact_memory", "ram", entry,
                                   operation(PcodeOpcode::store, std::nullopt,
                                             {storage("const", 1U), storage("const", 0x500U, 8U),
                                              storage("const", 0x42U, 4U)},
                                             memory_space("ram"))),
         one_operation_instruction("exact_memory", "ram", entry + 1U,
                                   operation(PcodeOpcode::load, load_output,
                                             {storage("const", 1U), storage("const", 0x500U, 8U)},
                                             memory_space("ram"))),
         one_operation_instruction("exact_memory", "ram", entry + 2U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    const auto graph = service.build_function(input);
    ASSERT_TRUE(graph);
    const auto load = std::ranges::find_if((*graph)->operations, [](const auto& item) {
        return item.low_pcode.opcode == PcodeOpcode::load;
    });
    ASSERT_NE(load, (*graph)->operations.end());
    const auto contents = service.resolve_value_at(
        input.function.key, GlobalDfgProgramPoint{load->id, GlobalDfgPointPosition::before},
        GlobalDfgLocation{storage("const", 0x500U, 4U), true, AddressSpaceId{"ram"}});
    ASSERT_TRUE(contents);
    ASSERT_FALSE(contents->has_unresolved_remainder);
    ASSERT_EQ(contents->alternatives.size(), 1U);
    EXPECT_EQ(contents->alternatives.front().value.kind, GlobalDfgValueKind::constant);
    EXPECT_EQ(contents->alternatives.front().value.constant_value, 0x42U);
    EXPECT_EQ(contents->alternatives.front().certainty, GlobalDfgProofState::must)
        << "A complete memory walk with one concrete reaching STORE is a strong update.";
    const auto query_span = std::ranges::find_if(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "global_dfg.query.resolve_value_at";
    });
    ASSERT_NE(query_span, spans.spans().end());
    const auto must_count = std::ranges::find(query_span->attributes,
                                              "recode.global_dfg.memory.must_alternative_count",
                                              &telemetry::Field::key);
    const auto may_count = std::ranges::find(query_span->attributes,
                                             "recode.global_dfg.memory.may_alternative_count",
                                             &telemetry::Field::key);
    ASSERT_NE(must_count, query_span->attributes.end());
    ASSERT_NE(may_count, query_span->attributes.end());
    EXPECT_EQ(std::get<std::int64_t>(must_count->value), 1);
    EXPECT_EQ(std::get<std::int64_t>(may_count->value), 0);
}

/// Verifies an absolute address computed by constant-only P-code arithmetic stays an exact STORE target.
/// The address is materialized in unique space, as typical lowered pointer arithmetic does before STORE.
TEST(GlobalDfgMemory, ConstantDerivedAbsoluteStoreAddressResolvesExactLoad) {
    constexpr std::uint64_t entry = 0x4a08U;
    constexpr std::uint64_t memory_address = 0x5100U;
    const auto computed_address = storage("unique", 0x18U, 8U);
    const auto load_output = storage("unique", 0x20U, 4U);
    auto input = function_input(
        "constant_derived_memory", "ram", entry,
        {one_operation_instruction("constant_derived_memory", "ram", entry,
                                   operation(PcodeOpcode::int_add, computed_address,
                                             {storage("const", memory_address, 8U), storage("const", 0x10U, 8U)})),
         one_operation_instruction("constant_derived_memory", "ram", entry + 1U,
                                   operation(PcodeOpcode::store, std::nullopt,
                                             {storage("const", 1U), computed_address, storage("const", 0xdecafbadU, 4U)},
                                             memory_space("ram"))),
         one_operation_instruction("constant_derived_memory", "ram", entry + 2U,
                                   operation(PcodeOpcode::load, load_output,
                                             {storage("const", 1U), storage("const", memory_address + 0x10U, 8U)},
                                             memory_space("ram"))),
         one_operation_instruction("constant_derived_memory", "ram", entry + 3U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    const auto graph = service.build_function(input);
    ASSERT_TRUE(graph);
    const auto load = std::ranges::find_if((*graph)->operations, [](const auto& candidate) {
        return candidate.low_pcode.opcode == PcodeOpcode::load;
    });
    ASSERT_NE(load, (*graph)->operations.end());

    const auto contents = service.resolve_value_at(
        input.function.key,
        GlobalDfgProgramPoint{load->id, GlobalDfgPointPosition::before, (*graph)->graph_version},
        GlobalDfgLocation{storage("const", memory_address + 0x10U, 4U), true, AddressSpaceId{"ram"}});
    ASSERT_TRUE(contents);
    ASSERT_FALSE(contents->has_unresolved_remainder) << contents->incomplete_reason;
    ASSERT_EQ(contents->alternatives.size(), 1U);
    EXPECT_EQ(contents->alternatives.front().value.kind, GlobalDfgValueKind::constant);
    EXPECT_EQ(contents->alternatives.front().value.constant_value, 0xdecafbadU);
    EXPECT_EQ(contents->alternatives.front().certainty, GlobalDfgProofState::must);
}

/// Verifies overlapping unconditional STOREs compose an exact byte interval without inventing scalar endianness.
/// The result retains the older outer bytes and the newer two-byte middle write as typed source fragments.
TEST(GlobalDfgMemory, OverlappingFieldStoresComposeAddressOrderedBytes) {
    constexpr std::uint64_t entry = 0x4a10U;
    constexpr std::uint64_t memory_address = 0x5200U;
    const auto first_store = operation(PcodeOpcode::store, std::nullopt,
                                       {storage("const", 1U), storage("const", memory_address),
                                        storage("const", 0x11223344U, 4U)},
                                       memory_space("ram"));
    const auto second_store = operation(PcodeOpcode::store, std::nullopt,
                                        {storage("const", 1U), storage("const", memory_address + 1U),
                                         storage("const", 0xaabbU, 2U)},
                                        memory_space("ram"));
    auto input = function_input(
        "overlapping_memory_bytes", "ram", entry,
        {one_operation_instruction("overlapping_memory_bytes", "ram", entry, first_store),
         one_operation_instruction("overlapping_memory_bytes", "ram", entry + 1U, second_store),
         one_operation_instruction("overlapping_memory_bytes", "ram", entry + 2U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    const auto graph = service.build_function(input);
    ASSERT_TRUE(graph);
    const auto later_store = std::ranges::find_if((*graph)->operations, [&](const auto& candidate) {
        return candidate.instruction_address.offset == entry + 1U &&
               candidate.low_pcode.opcode == PcodeOpcode::store;
    });
    ASSERT_NE(later_store, (*graph)->operations.end());

    const auto contents = service.resolve_value_at(
        input.function.key, GlobalDfgProgramPoint{later_store->id, GlobalDfgPointPosition::after},
        GlobalDfgLocation{storage("const", memory_address, 4U), true, memory_space("ram")});
    ASSERT_TRUE(contents);
    ASSERT_FALSE(contents->has_unresolved_remainder);
    ASSERT_EQ(contents->alternatives.size(), 1U);
    const auto& composed = contents->alternatives.front();
    EXPECT_EQ(composed.value.kind, GlobalDfgValueKind::memory_result);
    EXPECT_EQ(composed.certainty, GlobalDfgProofState::must);
    EXPECT_EQ(composed.value.detail,
              "address_ordered_byte_fragments; scalar endianness is not inferred");
    ASSERT_EQ(composed.value.memory_components.size(), 3U);
    EXPECT_EQ(composed.value.memory_components[0].destination_byte_offset, 0U);
    EXPECT_EQ(composed.value.memory_components[0].source_byte_offset, 0U);
    EXPECT_EQ(composed.value.memory_components[0].size_bytes, 1U);
    EXPECT_EQ(composed.value.memory_components[1].destination_byte_offset, 1U);
    EXPECT_EQ(composed.value.memory_components[1].source_byte_offset, 0U);
    EXPECT_EQ(composed.value.memory_components[1].size_bytes, 2U);
    EXPECT_EQ(composed.value.memory_components[2].destination_byte_offset, 3U);
    EXPECT_EQ(composed.value.memory_components[2].source_byte_offset, 3U);
    EXPECT_EQ(composed.value.memory_components[2].size_bytes, 1U);
    EXPECT_EQ(composed.value.memory_components[0].source_value.id, (*graph)->operations.front().inputs[2]);
    EXPECT_EQ(composed.value.memory_components[1].source_value.id, later_store->inputs[2]);
    EXPECT_EQ(composed.value.memory_components[0].source_value.graph_version, (*graph)->graph_version);
    EXPECT_FALSE(composed.value.memory_components[0].source_value.is_operation);
}

/// Verifies complementary half-width stores compose separately on both guarded paths through a CFG diamond.
/// Keeping both guarded source maps proves the merge does not mix bytes written by mutually exclusive branches.
TEST(GlobalDfgMemory, DiamondPathsComposeComplementaryByteFragments) {
    telemetry::SpanCaptureScope spans;
    constexpr std::uint64_t entry = 0x4b00U;
    constexpr std::uint64_t memory_address = 0x5300U;
    constexpr std::uint64_t join = entry + 6U;
    const auto condition = storage("register", 0x90U, 1U);
    const auto lower_left = operation(PcodeOpcode::store, std::nullopt,
                                      {storage("const", 1U), storage("const", memory_address),
                                       storage("const", 0x1122U, 2U)},
                                      memory_space("ram"));
    const auto upper_left = operation(PcodeOpcode::store, std::nullopt,
                                      {storage("const", 1U), storage("const", memory_address + 2U),
                                       storage("const", 0x3344U, 2U)},
                                      memory_space("ram"));
    const auto lower_right = operation(PcodeOpcode::store, std::nullopt,
                                       {storage("const", 1U), storage("const", memory_address),
                                        storage("const", 0xaabbU, 2U)},
                                       memory_space("ram"));
    const auto upper_right = operation(PcodeOpcode::store, std::nullopt,
                                       {storage("const", 1U), storage("const", memory_address + 2U),
                                        storage("const", 0xccddU, 2U)},
                                       memory_space("ram"));
    auto input = function_input(
        "diamond_fragmented_memory", "ram", entry,
        {one_operation_instruction("diamond_fragmented_memory", "ram", entry,
                                   operation(PcodeOpcode::cbranch, std::nullopt,
                                             {storage("const", entry + 4U), condition}),
                                   conditional_flow("ram", entry + 4U)),
         one_operation_instruction("diamond_fragmented_memory", "ram", entry + 1U, lower_left),
         one_operation_instruction("diamond_fragmented_memory", "ram", entry + 2U, upper_left),
         one_operation_instruction("diamond_fragmented_memory", "ram", entry + 3U,
                                   operation(PcodeOpcode::branch, std::nullopt, {storage("const", join)}),
                                   branch_flow("ram", join)),
         one_operation_instruction("diamond_fragmented_memory", "ram", entry + 4U, lower_right),
         one_operation_instruction("diamond_fragmented_memory", "ram", entry + 5U, upper_right),
         one_operation_instruction("diamond_fragmented_memory", "ram", join,
                                   operation(PcodeOpcode::load, storage("unique", 0x20U, 4U),
                                             {storage("const", 1U), storage("const", memory_address, 8U)},
                                             memory_space("ram"))),
         one_operation_instruction("diamond_fragmented_memory", "ram", join + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    const auto graph = service.build_function(input);
    ASSERT_TRUE(graph);
    // Select the joined LOAD as a pre-operation query point for its two branch-local memory histories.
    const auto load = std::ranges::find_if((*graph)->operations, [](const auto& item) {
        return item.low_pcode.opcode == PcodeOpcode::load;
    });
    ASSERT_NE(load, (*graph)->operations.end());

    const auto contents = service.resolve_value_at(
        input.function.key, GlobalDfgProgramPoint{load->id, GlobalDfgPointPosition::before},
        GlobalDfgLocation{storage("const", memory_address, 4U), true, memory_space("ram")});
    ASSERT_TRUE(contents);
    // Include compact edge and operation guards in assertion failures to make a path-proof regression diagnosable.
    std::string cfg_diagnostic;
    for (const auto& edge : (*graph)->cfg_edges)
        cfg_diagnostic += " edge=" + std::to_string(edge.source) + "->" +
                          (edge.destination ? std::to_string(*edge.destination) : "unknown") +
                          " guard=" + edge.guard_expression;
    for (const auto& store : (*graph)->operations) {
        if (store.low_pcode.opcode != PcodeOpcode::store)
            continue;
        const auto guard = (*graph)->operation_guards.find(store.id);
        cfg_diagnostic += " store@" + std::to_string(store.instruction_address.offset) + " guard=" +
                          (guard == (*graph)->operation_guards.end() ? "missing" : guard->second.expression);
    }
    EXPECT_FALSE(contents->has_unresolved_remainder) << contents->incomplete_reason << cfg_diagnostic;
    ASSERT_EQ(contents->alternatives.size(), 2U);
    // Require two complete guarded memory maps; an Unknown or a flattened map must fail this contract.
    EXPECT_TRUE(std::ranges::all_of(contents->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::memory_result &&
               alternative.certainty == GlobalDfgProofState::may &&
               alternative.value.detail.starts_with("cfg_path_") &&
               alternative.value.memory_components.size() == 2U;
    })) << "Each complete byte map remains a separate guarded alternative at the join.";

    // Resolve each path by instruction address so writes to the same memory ranges remain branch-distinct.
    const std::array<std::array<std::uint64_t, 2>, 2> expected_store_addresses{{
        {entry + 1U, entry + 2U},
        {entry + 4U, entry + 5U},
    }};
    const std::array<std::string_view, 2> expected_path_predicates{
        "register:144:1 == 0", "register:144:1 != 0"};
    for (std::size_t path_index = 0U; path_index < expected_store_addresses.size(); ++path_index) {
        const auto& path_store_addresses = expected_store_addresses[path_index];
        const auto expected_predicate = expected_path_predicates[path_index];
        const auto first = std::ranges::find_if((*graph)->operations, [&](const auto& item) {
            return item.low_pcode.opcode == PcodeOpcode::store &&
                   item.instruction_address.offset == path_store_addresses[0];
        });
        ASSERT_NE(first, (*graph)->operations.end());
        const auto second = std::ranges::find_if((*graph)->operations, [&](const auto& item) {
            return item.low_pcode.opcode == PcodeOpcode::store &&
                   item.instruction_address.offset == path_store_addresses[1];
        });
        ASSERT_NE(second, (*graph)->operations.end());
        // A passing route must retain both exact STORE identities and their adjacent destination byte ranges.
        EXPECT_TRUE(std::ranges::any_of(contents->alternatives, [&](const auto& alternative) {
            if (alternative.value.kind != GlobalDfgValueKind::memory_result ||
                alternative.value.memory_components.size() != 2U)
                return false;
            return alternative.value.memory_components[0].source_store &&
                   alternative.value.memory_components[1].source_store &&
                   alternative.value.memory_components[0].source_store->id == first->id &&
                   alternative.value.memory_components[1].source_store->id == second->id &&
                   alternative.guard.find(expected_predicate) != std::string::npos &&
                   alternative.value.memory_components[0].destination_byte_offset == 0U &&
                   alternative.value.memory_components[0].size_bytes == 2U &&
                   alternative.value.memory_components[1].destination_byte_offset == 2U &&
                   alternative.value.memory_components[1].size_bytes == 2U;
        })) << "Both adjacent source stores must be retained in address order for one branch.";
    }
    EXPECT_NE(contents->alternatives[0].guard, contents->alternatives[1].guard)
        << "The left and right source maps must retain distinct CFG path predicates.";
    GlobalDfgQueryPolicy bounded_policy;
    bounded_policy.maximum_visited_states = 1U;
    const auto budget_result = service.resolve_value_at(
        input.function.key, GlobalDfgProgramPoint{load->id, GlobalDfgPointPosition::before},
        GlobalDfgLocation{storage("const", memory_address, 4U), true, memory_space("ram")}, bounded_policy);
    ASSERT_TRUE(budget_result);
    EXPECT_TRUE(budget_result->has_unresolved_remainder);
    EXPECT_EQ(budget_result->incomplete_reason, "visited_state_budget");
    EXPECT_TRUE(std::ranges::any_of(budget_result->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::unknown;
    })) << "A small route budget must stop with explicit Unknown instead of a partial exact composition.";

    const auto captured_spans = spans.spans();
    // The aggregate span must identify the CFG composition mode and its bounded alternative count.
    const auto query_span = std::ranges::find_if(captured_spans, [](const auto& span) {
        return span.name == "global_dfg.query.resolve_value_at";
    });
    ASSERT_NE(query_span, captured_spans.end());
    const auto path_count = std::ranges::find(query_span->attributes,
                                              "recode.global_dfg.memory.cfg_path_alternative_count",
                                              &telemetry::Field::key);
    ASSERT_NE(path_count, query_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(path_count->value));
    EXPECT_EQ(std::get<std::int64_t>(path_count->value), 2);
}

/// Verifies incomplete branch-local coverage never becomes a complete four-byte value at the join.
/// Each branch contributes only one half-word, so the other half must remain caller-state Unknown.
TEST(GlobalDfgMemory, DiamondPathsKeepUncoveredByteFragmentsUnknown) {
    constexpr std::uint64_t entry = 0x4b20U;
    constexpr std::uint64_t memory_address = 0x5340U;
    constexpr std::uint64_t join = entry + 5U;
    const auto condition = storage("register", 0x90U, 1U);
    auto input = function_input(
        "diamond_partial_memory", "ram", entry,
        {one_operation_instruction("diamond_partial_memory", "ram", entry,
                                   operation(PcodeOpcode::cbranch, std::nullopt,
                                             {storage("const", entry + 3U), condition}),
                                   conditional_flow("ram", entry + 3U)),
         one_operation_instruction("diamond_partial_memory", "ram", entry + 1U,
                                   operation(PcodeOpcode::store, std::nullopt,
                                             {storage("const", 1U), storage("const", memory_address),
                                              storage("const", 0x1122U, 2U)},
                                             memory_space("ram"))),
         one_operation_instruction("diamond_partial_memory", "ram", entry + 2U,
                                   operation(PcodeOpcode::branch, std::nullopt, {storage("const", join)}),
                                   branch_flow("ram", join)),
         one_operation_instruction("diamond_partial_memory", "ram", entry + 3U,
                                   operation(PcodeOpcode::store, std::nullopt,
                                             {storage("const", 1U), storage("const", memory_address + 2U),
                                              storage("const", 0x3344U, 2U)},
                                             memory_space("ram"))),
         one_operation_instruction("diamond_partial_memory", "ram", entry + 4U,
                                   operation(PcodeOpcode::copy, storage("unique", 0x18U, 1U),
                                             {storage("const", 0U, 1U)})),
         one_operation_instruction("diamond_partial_memory", "ram", join,
                                   operation(PcodeOpcode::load, storage("unique", 0x20U, 4U),
                                             {storage("const", 1U), storage("const", memory_address, 8U)},
                                             memory_space("ram"))),
         one_operation_instruction("diamond_partial_memory", "ram", join + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    const auto graph = service.build_function(input);
    ASSERT_TRUE(graph);
    // The query point is the join LOAD before any value is materialized from its output.
    const auto load = std::ranges::find_if((*graph)->operations, [](const auto& item) {
        return item.low_pcode.opcode == PcodeOpcode::load;
    });
    ASSERT_NE(load, (*graph)->operations.end());

    const auto contents = service.resolve_value_at(
        input.function.key, GlobalDfgProgramPoint{load->id, GlobalDfgPointPosition::before},
        GlobalDfgLocation{storage("const", memory_address, 4U), true, memory_space("ram")});
    ASSERT_TRUE(contents);
    EXPECT_TRUE(contents->has_unresolved_remainder);
    EXPECT_EQ(contents->incomplete_reason, "partial_memory_byte_coverage");
    // Both known halves remain path-local partial values instead of being combined across exclusive branches.
    EXPECT_EQ(std::ranges::count_if(contents->alternatives, [](const auto& alternative) {
                  return alternative.value.kind == GlobalDfgValueKind::memory_result &&
                         alternative.value.memory_reaches_entry &&
                         alternative.value.memory_components.size() == 1U &&
                         alternative.value.memory_components.front().size_bytes == 2U &&
                         alternative.certainty == GlobalDfgProofState::may;
              }),
              2U) << "Each branch may retain its own known half while the other half reaches entry.";
    // Each partial value is paired with an Unknown entry remainder under the same path guard.
    EXPECT_EQ(std::ranges::count_if(contents->alternatives, [](const auto& alternative) {
                  return alternative.value.kind == GlobalDfgValueKind::unknown;
              }),
              2U) << "Each partial route needs an explicit unresolved remainder, not a fabricated four-byte value.";
}

/// Verifies a versioned PSM memory overlay joins stores through distinct SSA bases by exact region coordinates.
/// The exact binding composes two byte fragments; closed disjoint regions are skipped, while open bindings retain
/// an explicit may-alias route and stale overlays are rejected against the current graph/target snapshot.
TEST(GlobalDfgMemory, SemanticRegionOverlayComposesDistinctPointerBasesConservatively) {
    telemetry::SpanCaptureScope spans;
    constexpr std::uint64_t entry = 0x4a14U;
    const auto address_one = storage("unique", 0x100U, 8U);
    const auto address_two = storage("unique", 0x108U, 8U);
    const auto load_address = storage("unique", 0x110U, 8U);
    const auto loaded_value = storage("unique", 0x118U, 4U);
    auto input = function_input(
        "semantic_region_overlay", "ram", entry,
        {one_operation_instruction("semantic_region_overlay", "ram", entry,
                                   operation(PcodeOpcode::int_add, address_one,
                                             {storage("register", 0x08U, 8U), storage("const", 0x10U, 8U)})),
         one_operation_instruction("semantic_region_overlay", "ram", entry + 1U,
                                   operation(PcodeOpcode::store, std::nullopt,
                                             {storage("const", 1U), address_one, storage("const", 0x1122U, 2U)},
                                             memory_space("ram"))),
         one_operation_instruction("semantic_region_overlay", "ram", entry + 2U,
                                   operation(PcodeOpcode::int_add, address_two,
                                             {storage("register", 0x10U, 8U), storage("const", 0x12U, 8U)})),
         one_operation_instruction("semantic_region_overlay", "ram", entry + 3U,
                                   operation(PcodeOpcode::store, std::nullopt,
                                             {storage("const", 1U), address_two, storage("const", 0x3344U, 2U)},
                                             memory_space("ram"))),
         one_operation_instruction("semantic_region_overlay", "ram", entry + 4U,
                                   operation(PcodeOpcode::int_add, load_address,
                                             {storage("register", 0x18U, 8U), storage("const", 0x10U, 8U)})),
         one_operation_instruction("semantic_region_overlay", "ram", entry + 5U,
                                   operation(PcodeOpcode::load, loaded_value,
                                             {storage("const", 1U), load_address}, memory_space("ram"))),
         one_operation_instruction("semantic_region_overlay", "ram", entry + 6U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});

    GlobalDataFlowService service;
    const auto graph = service.build_function(input);
    ASSERT_TRUE(graph) << (graph ? std::string{} : graph.error().message);
    const auto store_accesses = graph ? std::vector<GlobalDfgMemoryAccess>{
        [&]() {
            const auto operation = std::ranges::find_if((*graph)->operations, [&](const auto& candidate) {
                return candidate.low_pcode.opcode == PcodeOpcode::store &&
                       candidate.low_pcode.inputs.size() >= 3U &&
                       candidate.low_pcode.inputs[2].size == 2U &&
                       candidate.low_pcode.inputs[2].offset == 0x1122U;
            });
            const auto access = operation == (*graph)->operations.end()
                ? (*graph)->memory_accesses.end()
                : std::ranges::find_if((*graph)->memory_accesses, [&](const auto& candidate) {
                      return candidate.operation == operation->id;
                  });
            return access == (*graph)->memory_accesses.end() ? GlobalDfgMemoryAccess{} : *access;
        }(),
        [&]() {
            const auto operation = std::ranges::find_if((*graph)->operations, [&](const auto& candidate) {
                return candidate.low_pcode.opcode == PcodeOpcode::store &&
                       candidate.low_pcode.inputs.size() >= 3U &&
                       candidate.low_pcode.inputs[2].size == 2U &&
                       candidate.low_pcode.inputs[2].offset == 0x3344U;
            });
            const auto access = operation == (*graph)->operations.end()
                ? (*graph)->memory_accesses.end()
                : std::ranges::find_if((*graph)->memory_accesses, [&](const auto& candidate) {
                      return candidate.operation == operation->id;
                  });
            return access == (*graph)->memory_accesses.end() ? GlobalDfgMemoryAccess{} : *access;
        }()} : std::vector<GlobalDfgMemoryAccess>{};
    ASSERT_EQ(store_accesses.size(), 2U);
    ASSERT_NE(store_accesses[0].id, 0U);
    ASSERT_NE(store_accesses[1].id, 0U);
    const auto load = std::ranges::find_if((*graph)->operations, [](const auto& candidate) {
        return candidate.low_pcode.opcode == PcodeOpcode::load;
    });
    ASSERT_NE(load, (*graph)->operations.end());

    const auto snapshot = service.get_function_inventory_snapshot();
    auto overlay = std::make_shared<GlobalDfgQueryAnalysisMemoryOverlay>();
    overlay->session_identity = "semantic-region-overlay-test";
    overlay->source_target_snapshot_version = snapshot.target_snapshot_version;
    overlay->epoch = 1U;
    overlay->ranges_by_access.emplace(
        GlobalDfgMemoryAccessRef{input.function.key, (*graph)->graph_version, store_accesses[0].id},
        GlobalDfgMemoryRegionCoordinate{"object:fixture", 0x10, 2U, true, GlobalDfgProofState::must});
    overlay->ranges_by_access.emplace(
        GlobalDfgMemoryAccessRef{input.function.key, (*graph)->graph_version, store_accesses[1].id},
        GlobalDfgMemoryRegionCoordinate{"object:fixture", 0x12, 2U, true, GlobalDfgProofState::must});

    GlobalDfgLocation query{storage("unique", 0x200U, 4U), true, memory_space("ram")};
    query.semantic_memory_range =
        GlobalDfgMemoryRegionCoordinate{"object:fixture", 0x10, 4U, true, GlobalDfgProofState::must};
    GlobalDfgQueryPolicy policy;
    policy.expected_graph_version = (*graph)->graph_version;
    policy.expected_target_snapshot_version = snapshot.target_snapshot_version;
    policy.memory_region_overlay = overlay;
    const auto composed = service.resolve_value_at(
        input.function.key, GlobalDfgProgramPoint{load->id, GlobalDfgPointPosition::before,
                                                  (*graph)->graph_version},
        query, policy);
    ASSERT_TRUE(composed) << (composed ? std::string{} : composed.error().message);
    ASSERT_FALSE(composed->has_unresolved_remainder) << composed->incomplete_reason;
    ASSERT_EQ(composed->alternatives.size(), 1U);
    const auto& composed_value = composed->alternatives.front().value;
    EXPECT_EQ(composed_value.kind, GlobalDfgValueKind::memory_result);
    ASSERT_EQ(composed_value.memory_components.size(), 2U);
    EXPECT_EQ(composed_value.memory_components[0].destination_byte_offset, 0U);
    EXPECT_EQ(composed_value.memory_components[0].size_bytes, 2U);
    EXPECT_EQ(composed_value.memory_components[0].source_store->id, store_accesses[0].operation);
    EXPECT_EQ(composed_value.memory_components[1].destination_byte_offset, 2U);
    EXPECT_EQ(composed_value.memory_components[1].size_bytes, 2U);
    EXPECT_EQ(composed_value.memory_components[1].source_store->id, store_accesses[1].operation);

    auto disjoint_overlay = std::make_shared<GlobalDfgQueryAnalysisMemoryOverlay>(*overlay);
    disjoint_overlay->session_identity = "semantic-region-disjoint-test";
    disjoint_overlay->epoch = 2U;
    for (auto& [reference, coordinate] : disjoint_overlay->ranges_by_access) {
        static_cast<void>(reference);
        coordinate.region_identity = "object:other";
    }
    auto disjoint_policy = policy;
    disjoint_policy.memory_region_overlay = disjoint_overlay;
    const auto disjoint = service.resolve_value_at(
        input.function.key, GlobalDfgProgramPoint{load->id, GlobalDfgPointPosition::before,
                                                  (*graph)->graph_version},
        query, disjoint_policy);
    ASSERT_TRUE(disjoint);
    EXPECT_TRUE(disjoint->has_unresolved_remainder)
        << "No reaching store is still an open function-entry memory value.";
    EXPECT_FALSE(std::ranges::any_of(disjoint->alternatives, [&](const auto& alternative) {
        return std::ranges::any_of(alternative.provenance, [&](const auto& node) {
            return node.id == store_accesses[0].operation || node.id == store_accesses[1].operation;
        });
    })) << "Two closed, distinct regions must not leak their stores into the requested object's value.";

    auto open_overlay = std::make_shared<GlobalDfgQueryAnalysisMemoryOverlay>(*disjoint_overlay);
    open_overlay->session_identity = "semantic-region-open-test";
    open_overlay->epoch = 3U;
    for (auto& [reference, coordinate] : open_overlay->ranges_by_access) {
        static_cast<void>(reference);
        coordinate.complete_single_target = false;
    }
    auto open_policy = policy;
    open_policy.memory_region_overlay = open_overlay;
    const auto possibly_aliased = service.resolve_value_at(
        input.function.key, GlobalDfgProgramPoint{load->id, GlobalDfgPointPosition::before,
                                                  (*graph)->graph_version},
        query, open_policy);
    ASSERT_TRUE(possibly_aliased);
    EXPECT_TRUE(possibly_aliased->has_unresolved_remainder);
    EXPECT_TRUE(std::ranges::any_of(possibly_aliased->alternatives, [&](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::unknown &&
               std::ranges::any_of(alternative.provenance, [&](const auto& node) {
                   return node.id == store_accesses[0].operation || node.id == store_accesses[1].operation;
               });
    })) << "An open points-to set can alias the queried range and must retain its STORE as a may-clobber.";

    auto stale_overlay = std::make_shared<GlobalDfgQueryAnalysisMemoryOverlay>(*overlay);
    stale_overlay->session_identity = "semantic-region-stale-test";
    ++stale_overlay->source_target_snapshot_version;
    auto stale_policy = policy;
    stale_policy.memory_region_overlay = stale_overlay;
    const auto stale = service.resolve_value_at(
        input.function.key, GlobalDfgProgramPoint{load->id, GlobalDfgPointPosition::before,
                                                  (*graph)->graph_version},
        query, stale_policy);
    ASSERT_FALSE(stale);
    EXPECT_EQ(stale.error().code, DiagnosticCode::conflict);

    auto malformed_query = query;
    malformed_query.semantic_memory_range->size_bytes = 8U;
    const auto malformed = service.resolve_value_at(
        input.function.key, GlobalDfgProgramPoint{load->id, GlobalDfgPointPosition::before,
                                                  (*graph)->graph_version},
        malformed_query, policy);
    ASSERT_FALSE(malformed);
    EXPECT_EQ(malformed.error().code, DiagnosticCode::invalid_argument);

    const auto overlay_span = std::ranges::find_if(spans.spans(), [](const auto& span) {
        return span.name == "global_dfg.query.resolve_value_at" && span.outcome == "ok" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
                   return field.key == "recode.global_dfg.query.memory_region_overlay_epoch" &&
                          std::holds_alternative<std::int64_t>(field.value) &&
                          std::get<std::int64_t>(field.value) == 1;
               });
    });
    EXPECT_NE(overlay_span, spans.spans().end())
        << "A memory-query span must expose the bounded overlay epoch used for this resolution.";
}

/// Verifies the query cache distinguishes root-local stack facts from the same range owned by another activation.
/// The region's byte shape is identical in both queries, but only the query whose activation owner matches the root
/// function may resolve its local STORE. Reusing the first result would leak a boundary Unknown into the valid query.
TEST(GlobalDfgMemory, SemanticRegionCacheIncludesStackActivationOwner) {
    telemetry::SpanCaptureScope spans;
    constexpr std::uint64_t entry = 0x4a15U;
    const auto stack_base = storage("register", 0x08U, 8U);
    const auto store_address = storage("unique", 0x150U, 8U);
    const auto load_address = storage("unique", 0x158U, 8U);
    const auto loaded_value = storage("unique", 0x160U, 4U);
    auto input = function_input(
        "semantic_region_cache_activation_owner", "ram", entry,
        {one_operation_instruction("semantic_region_cache_activation_owner", "ram", entry,
                                   operation(PcodeOpcode::int_add, store_address,
                                             {stack_base, storage("const", 0x10U, 8U)})),
         one_operation_instruction("semantic_region_cache_activation_owner", "ram", entry + 1U,
                                   operation(PcodeOpcode::store, std::nullopt,
                                             {storage("const", 1U), store_address,
                                              storage("const", 0x5aU, 4U)},
                                             memory_space("ram"))),
         one_operation_instruction("semantic_region_cache_activation_owner", "ram", entry + 2U,
                                   operation(PcodeOpcode::int_add, load_address,
                                             {stack_base, storage("const", 0x10U, 8U)})),
         one_operation_instruction("semantic_region_cache_activation_owner", "ram", entry + 3U,
                                   operation(PcodeOpcode::load, loaded_value,
                                             {storage("const", 1U), load_address}, memory_space("ram"))),
         one_operation_instruction("semantic_region_cache_activation_owner", "ram", entry + 4U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {loaded_value}),
                                   return_flow())});

    GlobalDataFlowService service;
    const auto graph = service.build_function(input);
    ASSERT_TRUE(graph) << (graph ? std::string{} : graph.error().message);
    const auto store_operation = std::ranges::find_if((*graph)->operations, [](const auto& candidate) {
        return candidate.low_pcode.opcode == PcodeOpcode::store;
    });
    const auto load_operation = std::ranges::find_if((*graph)->operations, [](const auto& candidate) {
        return candidate.low_pcode.opcode == PcodeOpcode::load;
    });
    ASSERT_NE(store_operation, (*graph)->operations.end());
    ASSERT_NE(load_operation, (*graph)->operations.end());
    const auto store_access = std::ranges::find((*graph)->memory_accesses, store_operation->id,
                                               &GlobalDfgMemoryAccess::operation);
    const auto load_access = std::ranges::find((*graph)->memory_accesses, load_operation->id,
                                              &GlobalDfgMemoryAccess::operation);
    ASSERT_NE(store_access, (*graph)->memory_accesses.end());
    ASSERT_NE(load_access, (*graph)->memory_accesses.end());

    const auto snapshot = service.get_function_inventory_snapshot();
    auto overlay = std::make_shared<GlobalDfgQueryAnalysisMemoryOverlay>();
    overlay->session_identity = "semantic-region-cache-activation-owner-test";
    overlay->source_target_snapshot_version = snapshot.target_snapshot_version;
    overlay->epoch = 1U;
    GlobalDfgMemoryRegionCoordinate root_range{
        "stack-object:cache-owner", 0x10, 4U, true, GlobalDfgProofState::must, (*graph)->function};
    overlay->ranges_by_access.emplace(
        GlobalDfgMemoryAccessRef{(*graph)->function, (*graph)->graph_version, store_access->id}, root_range);

    GlobalDfgLocation query{loaded_value, true, memory_space("ram")};
    query.memory_base = load_access->normalized_base;
    query.memory_offset = load_access->normalized_offset;
    GlobalDfgQueryPolicy policy;
    policy.expected_graph_version = (*graph)->graph_version;
    policy.expected_target_snapshot_version = snapshot.target_snapshot_version;
    policy.memory_region_overlay = overlay;
    const GlobalDfgProgramPoint point{
        load_operation->id, GlobalDfgPointPosition::before, (*graph)->graph_version};

    auto foreign_range = root_range;
    foreign_range.activation_owner->entry.offset += 0x10000U;
    query.semantic_memory_range = foreign_range;
    const auto foreign_activation = service.resolve_value_at(input.function.key, point, query, policy);
    ASSERT_TRUE(foreign_activation) << (foreign_activation ? std::string{} : foreign_activation.error().message);
    EXPECT_TRUE(foreign_activation->has_unresolved_remainder);
    EXPECT_EQ(foreign_activation->incomplete_reason, "stack_frame_activation_context_unavailable");
    EXPECT_FALSE(std::ranges::any_of(foreign_activation->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::memory_result;
    })) << "A foreign activation must not borrow this function's local stack STORE.";

    query.semantic_memory_range = root_range;
    const auto root_activation = service.resolve_value_at(input.function.key, point, query, policy);
    ASSERT_TRUE(root_activation) << (root_activation ? std::string{} : root_activation.error().message);
    EXPECT_FALSE(root_activation->has_unresolved_remainder) << root_activation->incomplete_reason;
    ASSERT_EQ(root_activation->alternatives.size(), 1U);
    EXPECT_EQ(root_activation->alternatives.front().value.kind, GlobalDfgValueKind::constant);
    EXPECT_EQ(root_activation->alternatives.front().value.constant_value, 0x5aU);
    EXPECT_TRUE(std::ranges::any_of(root_activation->alternatives.front().provenance, [&](const auto& node) {
        return node.id == store_operation->id;
    })) << "The root-local result must retain the exact source STORE.";

    std::vector<bool> cache_hits;
    for (const auto& span : spans.spans()) {
        if (span.name != "global_dfg.query.resolve_value_at")
            continue;
        const auto hit = std::ranges::find(span.attributes, "recode.global_dfg.query_cache_hit",
                                           &telemetry::Field::key);
        ASSERT_NE(hit, span.attributes.end());
        ASSERT_TRUE(std::holds_alternative<bool>(hit->value));
        cache_hits.push_back(std::get<bool>(hit->value));
    }
    ASSERT_EQ(cache_hits.size(), 2U);
    EXPECT_FALSE(cache_hits[0]);
    EXPECT_FALSE(cache_hits[1]) << "Activation ownership changes query semantics and must partition the result cache.";
}

/// Verifies an omitted symbolic-memory offset cannot collide with the exact zero-offset query in the result cache.
/// Without the optional-presence bit in the key, the conservative missing-offset result can mask an exact STORE.
TEST(GlobalDfgMemory, QueryCacheDistinguishesMissingMemoryOffsetFromZero) {
    telemetry::SpanCaptureScope spans;
    constexpr std::uint64_t entry = 0x4a17U;
    const auto base = storage("register", 0x08U, 8U);
    const auto loaded_value = storage("unique", 0x178U, 4U);
    auto input = function_input(
        "query_cache_memory_offset_presence", "ram", entry,
        {one_operation_instruction("query_cache_memory_offset_presence", "ram", entry,
                                   operation(PcodeOpcode::store, std::nullopt,
                                             {storage("const", 1U), base, storage("const", 0x6bU, 4U)},
                                             memory_space("ram"))),
         one_operation_instruction("query_cache_memory_offset_presence", "ram", entry + 1U,
                                   operation(PcodeOpcode::load, loaded_value,
                                             {storage("const", 1U), base}, memory_space("ram"))),
         one_operation_instruction("query_cache_memory_offset_presence", "ram", entry + 2U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {loaded_value}),
                                   return_flow())});

    GlobalDataFlowService service;
    const auto graph = service.build_function(input);
    ASSERT_TRUE(graph) << (graph ? std::string{} : graph.error().message);
    const auto load_operation = std::ranges::find_if((*graph)->operations, [](const auto& operation) {
        return operation.low_pcode.opcode == PcodeOpcode::load;
    });
    ASSERT_NE(load_operation, (*graph)->operations.end());
    const auto snapshot = service.get_function_inventory_snapshot();
    const GlobalDfgProgramPoint point{
        load_operation->id, GlobalDfgPointPosition::before, (*graph)->graph_version};
    GlobalDfgQueryPolicy policy;
    policy.expected_graph_version = (*graph)->graph_version;
    policy.expected_target_snapshot_version = snapshot.target_snapshot_version;

    GlobalDfgLocation incomplete_query{storage("unique", 0x178U, 4U), true, memory_space("ram")};
    incomplete_query.memory_base = base;
    const auto missing_offset = service.resolve_value_at(input.function.key, point, incomplete_query, policy);
    ASSERT_TRUE(missing_offset) << (missing_offset ? std::string{} : missing_offset.error().message);
    EXPECT_TRUE(missing_offset->has_unresolved_remainder)
        << "A symbolic base without a byte offset must not be treated as an exact address.";

    auto exact_query = incomplete_query;
    exact_query.memory_offset = 0;
    const auto zero_offset = service.resolve_value_at(input.function.key, point, exact_query, policy);
    ASSERT_TRUE(zero_offset) << (zero_offset ? std::string{} : zero_offset.error().message);
    EXPECT_FALSE(zero_offset->has_unresolved_remainder) << zero_offset->incomplete_reason;
    ASSERT_EQ(zero_offset->alternatives.size(), 1U);
    EXPECT_EQ(zero_offset->alternatives.front().value.kind, GlobalDfgValueKind::constant);
    EXPECT_EQ(zero_offset->alternatives.front().value.constant_value, 0x6bU);

    std::vector<bool> cache_hits;
    for (const auto& span : spans.spans()) {
        if (span.name != "global_dfg.query.resolve_value_at")
            continue;
        const auto hit = std::ranges::find(span.attributes, "recode.global_dfg.query_cache_hit",
                                           &telemetry::Field::key);
        ASSERT_NE(hit, span.attributes.end());
        ASSERT_TRUE(std::holds_alternative<bool>(hit->value));
        cache_hits.push_back(std::get<bool>(hit->value));
    }
    ASSERT_EQ(cache_hits.size(), 2U);
    EXPECT_FALSE(cache_hits[0]);
    EXPECT_FALSE(cache_hits[1]) << "Offset presence changes memory matching semantics and must partition the cache.";
}

/// Verifies exact region coordinates implement byte-precise strong updates over an earlier wider STORE.
/// The newer one-byte writes replace only their own lanes; untouched bytes retain the older source operation.
TEST(GlobalDfgMemory, SemanticRegionOverlayAppliesStrongPartialByteUpdates) {
    constexpr std::uint64_t entry = 0x4a16U;
    const auto first_base = storage("unique", 0x300U, 8U);
    const auto second_base = storage("unique", 0x308U, 8U);
    const auto third_base = storage("unique", 0x310U, 8U);
    const auto loaded_value = storage("unique", 0x318U, 4U);
    auto input = function_input(
        "semantic_region_strong_update", "ram", entry,
        {one_operation_instruction("semantic_region_strong_update", "ram", entry,
                                   operation(PcodeOpcode::int_add, first_base,
                                             {storage("register", 0x08U, 8U), storage("const", 0x10U, 8U)})),
         one_operation_instruction("semantic_region_strong_update", "ram", entry + 1U,
                                   operation(PcodeOpcode::store, std::nullopt,
                                             {storage("const", 1U), first_base, storage("const", 0x11223344U, 4U)},
                                             memory_space("ram"))),
         one_operation_instruction("semantic_region_strong_update", "ram", entry + 2U,
                                   operation(PcodeOpcode::int_add, second_base,
                                             {storage("register", 0x10U, 8U), storage("const", 0x11U, 8U)})),
         one_operation_instruction("semantic_region_strong_update", "ram", entry + 3U,
                                   operation(PcodeOpcode::store, std::nullopt,
                                             {storage("const", 1U), second_base, storage("const", 0xaaU, 1U)},
                                             memory_space("ram"))),
         one_operation_instruction("semantic_region_strong_update", "ram", entry + 4U,
                                   operation(PcodeOpcode::int_add, third_base,
                                             {storage("register", 0x18U, 8U), storage("const", 0x13U, 8U)})),
         one_operation_instruction("semantic_region_strong_update", "ram", entry + 5U,
                                   operation(PcodeOpcode::store, std::nullopt,
                                             {storage("const", 1U), third_base, storage("const", 0xbbU, 1U)},
                                             memory_space("ram"))),
         one_operation_instruction("semantic_region_strong_update", "ram", entry + 6U,
                                   operation(PcodeOpcode::load, loaded_value,
                                             {storage("const", 1U), storage("register", 0x20U, 8U)},
                                             memory_space("ram"))),
         one_operation_instruction("semantic_region_strong_update", "ram", entry + 7U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});

    GlobalDataFlowService service;
    const auto graph = service.build_function(input);
    ASSERT_TRUE(graph) << (graph ? std::string{} : graph.error().message);
    const auto snapshot = service.get_function_inventory_snapshot();
    auto overlay = std::make_shared<GlobalDfgQueryAnalysisMemoryOverlay>();
    overlay->session_identity = "semantic-region-strong-update-test";
    overlay->source_target_snapshot_version = snapshot.target_snapshot_version;
    overlay->epoch = 1U;
    std::array<GlobalDfgId, 3U> store_operation_ids{};
    const std::array<std::uint64_t, 3U> stored_values{0x11223344U, 0xaaU, 0xbbU};
    const std::array<std::int64_t, 3U> byte_offsets{0x10, 0x11, 0x13};
    const std::array<std::uint32_t, 3U> widths{4U, 1U, 1U};
    for (std::size_t index = 0U; index < stored_values.size(); ++index) {
        const auto store = std::ranges::find_if((*graph)->operations, [&](const auto& candidate) {
            return candidate.low_pcode.opcode == PcodeOpcode::store && candidate.low_pcode.inputs.size() >= 3U &&
                   candidate.low_pcode.inputs[2].offset == stored_values[index] &&
                   candidate.low_pcode.inputs[2].size == widths[index];
        });
        ASSERT_NE(store, (*graph)->operations.end());
        const auto access = std::ranges::find_if((*graph)->memory_accesses, [&](const auto& candidate) {
            return candidate.operation == store->id;
        });
        ASSERT_NE(access, (*graph)->memory_accesses.end());
        // Memory components cite the source STORE operation, while the overlay itself is keyed by access identity.
        store_operation_ids[index] = store->id;
        overlay->ranges_by_access.emplace(
            GlobalDfgMemoryAccessRef{input.function.key, (*graph)->graph_version, access->id},
            GlobalDfgMemoryRegionCoordinate{"object:strong-update", byte_offsets[index], widths[index], true,
                                            GlobalDfgProofState::must});
    }
    const auto load = std::ranges::find_if((*graph)->operations, [](const auto& candidate) {
        return candidate.low_pcode.opcode == PcodeOpcode::load;
    });
    ASSERT_NE(load, (*graph)->operations.end());

    GlobalDfgLocation query{storage("unique", 0x400U, 4U), true, memory_space("ram")};
    query.semantic_memory_range = GlobalDfgMemoryRegionCoordinate{
        "object:strong-update", 0x10, 4U, true, GlobalDfgProofState::must};
    GlobalDfgQueryPolicy policy;
    policy.expected_graph_version = (*graph)->graph_version;
    policy.expected_target_snapshot_version = snapshot.target_snapshot_version;
    policy.memory_region_overlay = std::move(overlay);
    const auto resolved = service.resolve_value_at(
        input.function.key, GlobalDfgProgramPoint{load->id, GlobalDfgPointPosition::before,
                                                  (*graph)->graph_version},
        query, policy);
    ASSERT_TRUE(resolved) << (resolved ? std::string{} : resolved.error().message);
    ASSERT_FALSE(resolved->has_unresolved_remainder) << resolved->incomplete_reason;
    ASSERT_EQ(resolved->alternatives.size(), 1U);
    const auto& components = resolved->alternatives.front().value.memory_components;
    ASSERT_EQ(components.size(), 4U);
    const std::array<std::uint32_t, 4U> expected_destinations{0U, 1U, 2U, 3U};
    const std::array<GlobalDfgId, 4U> expected_sources{
        store_operation_ids[0], store_operation_ids[1], store_operation_ids[0], store_operation_ids[2]};
    for (std::size_t index = 0U; index < components.size(); ++index) {
        EXPECT_EQ(components[index].destination_byte_offset, expected_destinations[index]);
        EXPECT_EQ(components[index].size_bytes, 1U);
        EXPECT_EQ(components[index].source_store->id, expected_sources[index]);
    }
}

/// Verifies a non-singleton semantic store is a weak update: the prior value remains one possible route.
/// The result also retains an Unknown route carrying the potentially clobbering STORE's provenance.
TEST(GlobalDfgMemory, SemanticRegionOverlayPreservesValueAcrossMayAliasStore) {
    constexpr std::uint64_t entry = 0x4a17U;
    const auto exact_base = storage("unique", 0x500U, 8U);
    const auto possible_base = storage("unique", 0x508U, 8U);
    const auto loaded_value = storage("unique", 0x510U, 4U);
    auto input = function_input(
        "semantic_region_weak_update", "ram", entry,
        {one_operation_instruction("semantic_region_weak_update", "ram", entry,
                                   operation(PcodeOpcode::int_add, exact_base,
                                             {storage("register", 0x08U, 8U), storage("const", 0x10U, 8U)})),
         one_operation_instruction("semantic_region_weak_update", "ram", entry + 1U,
                                   operation(PcodeOpcode::store, std::nullopt,
                                             {storage("const", 1U), exact_base,
                                              storage("const", 0x11223344U, 4U)},
                                             memory_space("ram"))),
         one_operation_instruction("semantic_region_weak_update", "ram", entry + 2U,
                                   operation(PcodeOpcode::int_add, possible_base,
                                             {storage("register", 0x10U, 8U), storage("const", 0x10U, 8U)})),
         one_operation_instruction("semantic_region_weak_update", "ram", entry + 3U,
                                   operation(PcodeOpcode::store, std::nullopt,
                                             {storage("const", 1U), possible_base,
                                              storage("const", 0xaabbccddU, 4U)},
                                             memory_space("ram"))),
         one_operation_instruction("semantic_region_weak_update", "ram", entry + 4U,
                                   operation(PcodeOpcode::load, loaded_value,
                                             {storage("const", 1U), storage("register", 0x18U, 8U)},
                                             memory_space("ram"))),
         one_operation_instruction("semantic_region_weak_update", "ram", entry + 5U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});

    GlobalDataFlowService service;
    const auto graph = service.build_function(input);
    ASSERT_TRUE(graph) << (graph ? std::string{} : graph.error().message);
    const auto snapshot = service.get_function_inventory_snapshot();
    auto overlay = std::make_shared<GlobalDfgQueryAnalysisMemoryOverlay>();
    overlay->session_identity = "semantic-region-weak-update-test";
    overlay->source_target_snapshot_version = snapshot.target_snapshot_version;
    overlay->epoch = 1U;
    const auto store_for_value = [&](std::uint64_t value) {
        return std::ranges::find_if((*graph)->operations, [&](const auto& candidate) {
            return candidate.low_pcode.opcode == PcodeOpcode::store && candidate.low_pcode.inputs.size() >= 3U &&
                   candidate.low_pcode.inputs[2].offset == value;
        });
    };
    const auto exact_store = store_for_value(0x11223344U);
    const auto possible_store = store_for_value(0xaabbccddU);
    ASSERT_NE(exact_store, (*graph)->operations.end());
    ASSERT_NE(possible_store, (*graph)->operations.end());
    const auto exact_access = std::ranges::find_if((*graph)->memory_accesses, [&](const auto& candidate) {
        return candidate.operation == exact_store->id;
    });
    const auto possible_access = std::ranges::find_if((*graph)->memory_accesses, [&](const auto& candidate) {
        return candidate.operation == possible_store->id;
    });
    ASSERT_NE(exact_access, (*graph)->memory_accesses.end());
    ASSERT_NE(possible_access, (*graph)->memory_accesses.end());
    overlay->ranges_by_access.emplace(
        GlobalDfgMemoryAccessRef{input.function.key, (*graph)->graph_version, exact_access->id},
        GlobalDfgMemoryRegionCoordinate{"object:weak-update", 0x10, 4U, true, GlobalDfgProofState::must});
    overlay->ranges_by_access.emplace(
        GlobalDfgMemoryAccessRef{input.function.key, (*graph)->graph_version, possible_access->id},
        GlobalDfgMemoryRegionCoordinate{"object:possibly-aliased", 0x10, 4U, false,
                                        GlobalDfgProofState::may});
    const auto load = std::ranges::find_if((*graph)->operations, [](const auto& candidate) {
        return candidate.low_pcode.opcode == PcodeOpcode::load;
    });
    ASSERT_NE(load, (*graph)->operations.end());

    GlobalDfgLocation query{storage("unique", 0x600U, 4U), true, memory_space("ram")};
    query.semantic_memory_range = GlobalDfgMemoryRegionCoordinate{
        "object:weak-update", 0x10, 4U, true, GlobalDfgProofState::must};
    GlobalDfgQueryPolicy policy;
    policy.expected_graph_version = (*graph)->graph_version;
    policy.expected_target_snapshot_version = snapshot.target_snapshot_version;
    policy.memory_region_overlay = std::move(overlay);
    const auto resolved = service.resolve_value_at(
        input.function.key, GlobalDfgProgramPoint{load->id, GlobalDfgPointPosition::before,
                                                  (*graph)->graph_version},
        query, policy);
    ASSERT_TRUE(resolved) << (resolved ? std::string{} : resolved.error().message);
    EXPECT_TRUE(resolved->has_unresolved_remainder) << "A weak store can replace the queried bytes.";
    EXPECT_TRUE(std::ranges::any_of(resolved->alternatives, [&](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::unknown &&
               std::ranges::any_of(alternative.provenance, [&](const auto& node) {
                   return node.id == possible_store->id;
               });
    })) << "The uncertain write must remain visible as a possible memory clobber.";
    EXPECT_TRUE(std::ranges::any_of(resolved->alternatives, [](const auto& alternative) {
        return alternative.value.constant_value == 0x11223344U;
    })) << "The non-aliasing execution route must preserve the earlier exact value.";
}

/// Verifies one semantic memory interval composes caller and callee writes across an exact CALL boundary.
/// Both functions use different SSA address bases for the same object, so the overlay must carry byte identity.
TEST(GlobalDfgMemory, SemanticRegionOverlayComposesInterproceduralPartialWrites) {
    constexpr std::uint64_t caller_entry = 0x4a30U;
    constexpr std::uint64_t callee_entry = 0x4a40U;
    const auto caller_address = storage("unique", 0x700U, 8U);
    const auto caller_load_output = storage("unique", 0x708U, 4U);
    const auto callee_address = storage("unique", 0x710U, 8U);
    const auto callee = function_input(
        "semantic_region_callee", "ram", callee_entry,
        {one_operation_instruction("semantic_region_callee", "ram", callee_entry,
                                   operation(PcodeOpcode::int_add, callee_address,
                                             {storage("register", 0x08U, 8U), storage("const", 0x11U, 8U)})),
         one_operation_instruction("semantic_region_callee", "ram", callee_entry + 1U,
                                   operation(PcodeOpcode::store, std::nullopt,
                                             {storage("const", 1U), callee_address,
                                              storage("const", 0xaabbU, 2U)},
                                             memory_space("ram"))),
         one_operation_instruction("semantic_region_callee", "ram", callee_entry + 2U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    FlowInfo call_flow;
    call_flow.kind = FlowKind::call;
    call_flow.target = Address{AddressSpaceId{"ram"}, callee_entry};
    call_flow.has_fallthrough = true;
    const auto caller = function_input(
        "semantic_region_caller", "ram", caller_entry,
        {one_operation_instruction("semantic_region_caller", "ram", caller_entry,
                                   operation(PcodeOpcode::int_add, caller_address,
                                             {storage("register", 0x08U, 8U), storage("const", 0x10U, 8U)})),
         one_operation_instruction("semantic_region_caller", "ram", caller_entry + 1U,
                                   operation(PcodeOpcode::store, std::nullopt,
                                             {storage("const", 1U), caller_address,
                                              storage("const", 0x11223344U, 4U)},
                                             memory_space("ram"))),
         one_operation_instruction("semantic_region_caller", "ram", caller_entry + 2U,
                                   operation(PcodeOpcode::call, std::nullopt,
                                             {storage("const", callee_entry), storage("register", 0x08U, 8U)}),
                                   call_flow),
         one_operation_instruction("semantic_region_caller", "ram", caller_entry + 3U,
                                   operation(PcodeOpcode::load, caller_load_output,
                                             {storage("const", 1U), storage("register", 0x18U, 8U)},
                                             memory_space("ram"))),
         one_operation_instruction("semantic_region_caller", "ram", caller_entry + 4U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});

    GlobalDataFlowService service;
    const auto callee_graph = service.build_function(callee);
    ASSERT_TRUE(callee_graph) << (callee_graph ? std::string{} : callee_graph.error().message);
    const auto caller_graph = service.build_function(caller);
    ASSERT_TRUE(caller_graph) << (caller_graph ? std::string{} : caller_graph.error().message);
    const auto snapshot = service.get_function_inventory_snapshot();
    auto overlay = std::make_shared<GlobalDfgQueryAnalysisMemoryOverlay>();
    overlay->session_identity = "semantic-region-interprocedural-test";
    overlay->source_target_snapshot_version = snapshot.target_snapshot_version;
    overlay->epoch = 1U;
    const auto access_for_value = [](const GlobalDfgLocalGraph& graph, std::uint64_t value) {
        const auto operation = std::ranges::find_if(graph.operations, [&](const auto& candidate) {
            return candidate.low_pcode.opcode == PcodeOpcode::store && candidate.low_pcode.inputs.size() >= 3U &&
                   candidate.low_pcode.inputs[2].offset == value;
        });
        if (operation == graph.operations.end())
            return graph.memory_accesses.end();
        return std::ranges::find_if(graph.memory_accesses, [&](const auto& candidate) {
            return candidate.operation == operation->id;
        });
    };
    const auto caller_store = access_for_value(**caller_graph, 0x11223344U);
    const auto callee_store = access_for_value(**callee_graph, 0xaabbU);
    ASSERT_NE(caller_store, (*caller_graph)->memory_accesses.end());
    ASSERT_NE(callee_store, (*callee_graph)->memory_accesses.end());
    overlay->ranges_by_access.emplace(
        GlobalDfgMemoryAccessRef{caller.function.key, (*caller_graph)->graph_version, caller_store->id},
        GlobalDfgMemoryRegionCoordinate{"object:call-boundary", 0x10, 4U, true, GlobalDfgProofState::must});
    overlay->ranges_by_access.emplace(
        GlobalDfgMemoryAccessRef{callee.function.key, (*callee_graph)->graph_version, callee_store->id},
        GlobalDfgMemoryRegionCoordinate{"object:call-boundary", 0x11, 2U, true, GlobalDfgProofState::must});
    const auto call = std::ranges::find_if((*caller_graph)->call_boundaries, [&](const auto& candidate) {
        return candidate.operation != 0U;
    });
    ASSERT_NE(call, (*caller_graph)->call_boundaries.end());
    GlobalDfgLocation query{storage("unique", 0x720U, 4U), true, memory_space("ram")};
    query.semantic_memory_range = GlobalDfgMemoryRegionCoordinate{
        "object:call-boundary", 0x10, 4U, true, GlobalDfgProofState::must};
    GlobalDfgQueryPolicy policy;
    policy.expected_graph_version = (*caller_graph)->graph_version;
    policy.expected_target_snapshot_version = snapshot.target_snapshot_version;
    policy.memory_region_overlay = std::move(overlay);

    const auto call_output = service.resolve_call_output(call->id, query, policy);
    ASSERT_TRUE(call_output) << (call_output ? std::string{} : call_output.error().message);
    ASSERT_FALSE(call_output->has_unresolved_remainder) << call_output->incomplete_reason;
    ASSERT_EQ(call_output->alternatives.size(), 1U);
    const auto& components = call_output->alternatives.front().value.memory_components;
    ASSERT_EQ(components.size(), 3U);
    EXPECT_EQ(components[0].destination_byte_offset, 0U);
    EXPECT_EQ(components[0].size_bytes, 1U);
    EXPECT_EQ(components[0].source_value.function.entity.value(), caller.function.key.entity.value());
    EXPECT_EQ(components[1].destination_byte_offset, 1U);
    EXPECT_EQ(components[1].size_bytes, 2U);
    EXPECT_EQ(components[1].source_value.function.entity.value(), callee.function.key.entity.value());
    EXPECT_EQ(components[2].destination_byte_offset, 3U);
    EXPECT_EQ(components[2].size_bytes, 1U);
    EXPECT_EQ(components[2].source_value.function.entity.value(), caller.function.key.entity.value());

    const auto load = std::ranges::find_if((*caller_graph)->operations, [](const auto& candidate) {
        return candidate.low_pcode.opcode == PcodeOpcode::load;
    });
    ASSERT_NE(load, (*caller_graph)->operations.end());
    const auto after_call = service.resolve_value_at(
        caller.function.key, GlobalDfgProgramPoint{load->id, GlobalDfgPointPosition::before,
                                                   (*caller_graph)->graph_version},
        query, policy);
    ASSERT_TRUE(after_call) << (after_call ? std::string{} : after_call.error().message);
    ASSERT_FALSE(after_call->has_unresolved_remainder) << after_call->incomplete_reason;
    ASSERT_EQ(after_call->alternatives.size(), 1U);
    EXPECT_EQ(after_call->alternatives.front().value.memory_components, components);
}

/// Verifies exact frame-relative caller addresses are rebased onto the callee's passed pointer per callsite.
/// Two calls reuse one writer body for different RSP-relative objects; each query must select the same callee STORE
/// while retaining its own caller offset and the translated callee offset, so stack frames cannot cross-contaminate.
TEST(GlobalDfgMemory, ExactStackAddressCallTranslationKeepsCallsiteOffsetsSeparate) {
    telemetry::SpanCaptureScope spans;
    constexpr std::uint64_t caller_entry = 0x4a80U;
    constexpr std::uint64_t callee_entry = 0x4a90U;
    const auto rsp = storage("register", 0x20U, 8U);
    const auto rcx = storage("register", 0x08U, 8U);
    const auto first_object = storage("unique", 0x780U, 8U);
    const auto first_read_address = storage("unique", 0x788U, 8U);
    const auto first_read = storage("unique", 0x790U, 4U);
    const auto second_object = storage("unique", 0x798U, 8U);
    const auto second_read_address = storage("unique", 0x7a0U, 8U);
    const auto second_read = storage("unique", 0x7a8U, 4U);
    const auto field_address = storage("unique", 0x7b0U, 8U);

    const std::string callee_name{"stack_address_writer"};
    auto callee = function_input(callee_name, "ram", callee_entry, {
        one_operation_instruction(callee_name, "ram", callee_entry,
            operation(PcodeOpcode::int_add, field_address, {rcx, storage("const", 4U, 8U)})),
        one_operation_instruction(callee_name, "ram", callee_entry + 1U,
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), field_address, storage("const", 0x42U, 4U)},
                      memory_space("ram"))),
        one_operation_instruction(callee_name, "ram", callee_entry + 2U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });

    const std::string caller_name{"stack_address_caller"};
    const auto first_call = caller_entry + 2U;
    const auto second_call = caller_entry + 7U;
    const auto caller = function_input(caller_name, "ram", caller_entry, {
        one_operation_instruction(caller_name, "ram", caller_entry,
            operation(PcodeOpcode::int_add, first_object, {rsp, storage("const", 0x100U, 8U)})),
        one_operation_instruction(caller_name, "ram", caller_entry + 1U,
            operation(PcodeOpcode::copy, rcx, {first_object})),
        one_operation_instruction(caller_name, "ram", first_call,
            operation(PcodeOpcode::call, std::nullopt, {storage("const", callee_entry, 8U), rcx}),
            FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, callee_entry}, std::nullopt, true, false}),
        one_operation_instruction(caller_name, "ram", caller_entry + 3U,
            operation(PcodeOpcode::int_add, first_read_address, {rsp, storage("const", 0x104U, 8U)})),
        one_operation_instruction(caller_name, "ram", caller_entry + 4U,
            operation(PcodeOpcode::load, first_read,
                      {storage("const", 1U, 8U), first_read_address}, memory_space("ram"))),
        one_operation_instruction(caller_name, "ram", caller_entry + 5U,
            operation(PcodeOpcode::int_add, second_object, {rsp, storage("const", 0x200U, 8U)})),
        one_operation_instruction(caller_name, "ram", caller_entry + 6U,
            operation(PcodeOpcode::copy, rcx, {second_object})),
        one_operation_instruction(caller_name, "ram", second_call,
            operation(PcodeOpcode::call, std::nullopt, {storage("const", callee_entry, 8U), rcx}),
            FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, callee_entry}, std::nullopt, true, false}),
        one_operation_instruction(caller_name, "ram", caller_entry + 8U,
            operation(PcodeOpcode::int_add, second_read_address, {rsp, storage("const", 0x204U, 8U)})),
        one_operation_instruction(caller_name, "ram", caller_entry + 9U,
            operation(PcodeOpcode::load, second_read,
                      {storage("const", 1U, 8U), second_read_address}, memory_space("ram"))),
        one_operation_instruction(caller_name, "ram", caller_entry + 10U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });

    const auto abi_profile = microsoft_x64_test_profile();
    ASSERT_TRUE(abi_profile) << abi_profile.error().message;
    ASSERT_TRUE(*abi_profile);
    GlobalDfgServiceOptions service_options;
    service_options.default_calling_convention_profile = **abi_profile;
    GlobalDataFlowService service{std::move(service_options)};
    const auto callee_graph = service.build_function(callee);
    ASSERT_TRUE(callee_graph);
    const auto caller_graph = service.build_function(caller);
    ASSERT_TRUE(caller_graph);
    const auto snapshot = service.get_function_inventory_snapshot();

    /// Finds the newest call-output span so each invocation assertion inspects its own aggregate rebase outcome.
    /// @return Pointer to the latest completed resolver span, or null before any call-output query completes.
    const auto latest_call_output_span = [&]() -> const telemetry::CapturedSpanRecord* {
        for (auto span = spans.spans().rbegin(); span != spans.spans().rend(); ++span)
            if (span->name == "global_dfg.query.resolve_call_output")
                return &*span;
        return nullptr;
    };

    /// Queries the bytes read by one caller LOAD immediately before the operation executes.
    /// @param output Exact Low P-code LOAD output used as the query's result storage label.
    /// @param caller_offset Expected frame-relative caller displacement used for the same field bytes.
    /// @return Resolved memory alternatives, or an error if the selected access has no exact normalized address.
    const auto resolve_load = [&](const StorageLocation& output, std::int64_t caller_offset) {
        const auto operation = std::ranges::find_if((*caller_graph)->operations, [&](const auto& candidate) {
            return candidate.low_pcode.opcode == PcodeOpcode::load && candidate.low_pcode.output == output;
        });
        if (operation == (*caller_graph)->operations.end())
            return Result<GlobalDfgResolutionResult>{std::unexpected(Error::make(
                DiagnosticCode::resource_unavailable, "Fixture LOAD operation was not emitted"))};
        const auto access = std::ranges::find_if((*caller_graph)->memory_accesses, [&](const auto& candidate) {
            return candidate.operation == operation->id;
        });
        if (access == (*caller_graph)->memory_accesses.end() || !access->normalized_base ||
            access->normalized_offset != caller_offset)
            return Result<GlobalDfgResolutionResult>{std::unexpected(Error::make(
                DiagnosticCode::invalid_argument, "Fixture LOAD did not retain its expected frame-relative address"))};
        GlobalDfgLocation location{output, true, memory_space("ram")};
        location.memory_base = access->normalized_base;
        location.memory_offset = access->normalized_offset;
        GlobalDfgQueryPolicy policy;
        policy.expected_graph_version = (*caller_graph)->graph_version;
        policy.expected_target_snapshot_version = snapshot.target_snapshot_version;
        return service.resolve_value_at(
            caller.function.key,
            GlobalDfgProgramPoint{operation->id, GlobalDfgPointPosition::before,
                                  (*caller_graph)->graph_version},
            location, policy);
    };

    for (const auto& [output, caller_offset, expected_argument_offset, expected_call] : {
             std::tuple{first_read, std::int64_t{0x104}, std::uint64_t{0x100}, first_call},
             std::tuple{second_read, std::int64_t{0x204}, std::uint64_t{0x200}, second_call}}) {
        const auto expected_boundary = std::ranges::find_if((*caller_graph)->call_boundaries,
            [&](const GlobalDfgCallBoundary& boundary) {
                const auto call_operation = std::ranges::find((*caller_graph)->operations, boundary.operation,
                                                               &GlobalDfgOperation::id);
                return boundary.direct_target == std::optional<std::uint64_t>{callee_entry} &&
                       call_operation != (*caller_graph)->operations.end() &&
                       call_operation->instruction_address.offset == expected_call;
            });
        ASSERT_NE(expected_boundary, (*caller_graph)->call_boundaries.end());

        // Confirm that each reused callsite resolves its pointer from the current caller definition.
        const auto passed_pointer = service.resolve_call_input(
            expected_boundary->id, GlobalDfgLocation{rcx, false, {}});
        ASSERT_TRUE(passed_pointer);
        ASSERT_FALSE(passed_pointer->has_unresolved_remainder) << passed_pointer->incomplete_reason;
        ASSERT_EQ(passed_pointer->alternatives.size(), 1U);
        EXPECT_EQ(passed_pointer->alternatives.front().value.function,
                  std::optional<FunctionKey>{caller.function.key});
        ASSERT_TRUE(passed_pointer->alternatives.front().value.value_id);
        const auto passed_value = std::ranges::find((*caller_graph)->values,
            *passed_pointer->alternatives.front().value.value_id, &GlobalDfgValue::id);
        ASSERT_NE(passed_value, (*caller_graph)->values.end());
        ASSERT_TRUE(passed_value->defining_operation);
        const auto copy_definition = std::ranges::find((*caller_graph)->operations,
            *passed_value->defining_operation, &GlobalDfgOperation::id);
        ASSERT_NE(copy_definition, (*caller_graph)->operations.end());
        ASSERT_EQ(copy_definition->low_pcode.opcode, PcodeOpcode::copy);
        ASSERT_EQ(copy_definition->inputs.size(), 1U);
        const auto pointer_value = std::ranges::find((*caller_graph)->values, copy_definition->inputs.front(),
                                                       &GlobalDfgValue::id);
        ASSERT_NE(pointer_value, (*caller_graph)->values.end());
        ASSERT_TRUE(pointer_value->defining_operation);
        const auto add_definition = std::ranges::find((*caller_graph)->operations,
            *pointer_value->defining_operation, &GlobalDfgOperation::id);
        ASSERT_NE(add_definition, (*caller_graph)->operations.end());
        ASSERT_EQ(add_definition->low_pcode.opcode, PcodeOpcode::int_add);
        EXPECT_TRUE(std::ranges::any_of(add_definition->inputs, [&](GlobalDfgId input_id) {
            const auto input = std::ranges::find((*caller_graph)->values, input_id, &GlobalDfgValue::id);
            return input != (*caller_graph)->values.end() && input->storage == rsp;
        }));
        EXPECT_TRUE(std::ranges::any_of(add_definition->inputs, [&](GlobalDfgId input_id) {
            const auto input = std::ranges::find((*caller_graph)->values, input_id, &GlobalDfgValue::id);
            return input != (*caller_graph)->values.end() && input->constant_value == expected_argument_offset;
        })) << "The selected callsite must retain its own exact RSP-relative pointer displacement";
        ASSERT_EQ((*callee_graph)->memory_accesses.size(), 1U);
        EXPECT_EQ((*callee_graph)->memory_accesses.front().memory_space, std::optional<AddressSpaceId>{AddressSpaceId{"ram"}});
        EXPECT_EQ((*callee_graph)->memory_accesses.front().normalized_base, std::optional<StorageLocation>{rcx});
        EXPECT_EQ((*callee_graph)->memory_accesses.front().normalized_offset, 4);
        const auto caller_stack = service.resolve_value_at(
            caller.function.key,
            GlobalDfgProgramPoint{expected_boundary->operation, GlobalDfgPointPosition::before,
                                  (*caller_graph)->graph_version},
            GlobalDfgLocation{rsp, false, {}},
            GlobalDfgQueryPolicy{.expected_graph_version = (*caller_graph)->graph_version});
        GlobalDfgLocation call_memory{output, true, memory_space("ram")};
        call_memory.memory_base = rsp;
        call_memory.memory_offset = caller_offset;
        const auto direct_call_result = service.resolve_call_output(expected_boundary->id, call_memory);
        ASSERT_TRUE(direct_call_result);
        ASSERT_FALSE(direct_call_result->has_unresolved_remainder) << direct_call_result->incomplete_reason;
        const auto* call_output_span = latest_call_output_span();
        ASSERT_NE(call_output_span, nullptr);
        const auto exact_rebase_count = std::ranges::find(
            call_output_span->attributes, "recode.global_dfg.memory_rebase.exact_route_count",
            &telemetry::Field::key);
        ASSERT_NE(exact_rebase_count, call_output_span->attributes.end());
        ASSERT_TRUE(std::holds_alternative<std::int64_t>(exact_rebase_count->value));
        EXPECT_EQ(std::get<std::int64_t>(exact_rebase_count->value), 1);

        const auto resolved = resolve_load(output, caller_offset);
        ASSERT_TRUE(resolved) << resolved.error().message;
        std::string alternative_summary;
        /// Formats an SSA value and its bounded definition chain to expose address-normalization inputs on failure.
        /// @param root Stable value id in the caller graph whose exact dataflow chain is under investigation.
        /// @return Compact value/operation descriptions; cyclic or missing records are rendered explicitly.
        const auto describe_value_chain = [&](GlobalDfgId root) {
            std::string description;
            std::vector<GlobalDfgId> pending{root};
            std::set<GlobalDfgId> visited;
            while (!pending.empty() && visited.size() < 12U) {
                const auto current = pending.back();
                pending.pop_back();
                if (!visited.insert(current).second)
                    continue;
                const auto value = std::ranges::find((*caller_graph)->values, current, &GlobalDfgValue::id);
                if (value == (*caller_graph)->values.end()) {
                    description += "missing-value=" + std::to_string(current) + ";";
                    continue;
                }
                description += "value=" + std::to_string(current) + "/kind=" +
                    std::to_string(static_cast<unsigned>(value->kind));
                if (value->storage)
                    description += "/storage=" + std::string{value->storage->space.name()} + ":" +
                        std::to_string(value->storage->offset) + ":" + std::to_string(value->storage->size);
                if (value->constant_value)
                    description += "/constant=" + std::to_string(*value->constant_value);
                if (value->defining_operation) {
                    const auto definition = std::ranges::find((*caller_graph)->operations, *value->defining_operation,
                                                              &GlobalDfgOperation::id);
                    if (definition != (*caller_graph)->operations.end()) {
                        description += "/opcode=" +
                            std::to_string(static_cast<unsigned>(definition->low_pcode.opcode));
                        pending.insert(pending.end(), definition->inputs.begin(), definition->inputs.end());
                    }
                }
                description += ";";
            }
            return description;
        };
        for (const auto& candidate : resolved->alternatives) {
            if (!alternative_summary.empty())
                alternative_summary += "; ";
            alternative_summary += "kind=" + std::to_string(static_cast<unsigned>(candidate.value.kind)) +
                ", detail=" + candidate.value.detail + ", guard=" + candidate.guard;
            for (const auto& route : candidate.call_context_guards) {
                alternative_summary += ", call=" + route.call_site + ", caller-offset=" +
                    (route.caller_memory_offset ? std::to_string(*route.caller_memory_offset) : "unknown") +
                    ", callee-offset=" +
                    (route.callee_memory_offset ? std::to_string(*route.callee_memory_offset) : "unknown");
            }
        }
        const auto& input_value = passed_pointer->alternatives.front().value;
        alternative_summary += "; passed-input-kind=" +
            std::to_string(static_cast<unsigned>(input_value.kind)) + ", passed-input-id=" +
            (input_value.value_id ? std::to_string(*input_value.value_id) : "none");
        if (input_value.storage)
            alternative_summary += ", passed-input-storage=" + std::string{input_value.storage->space.name()} +
                ":" + std::to_string(input_value.storage->offset) + ":" +
                std::to_string(input_value.storage->size);
        alternative_summary += std::string{"; caller-sp="} + (caller_stack ? "ok" : "error");
        if (caller_stack) {
            alternative_summary += caller_stack->has_unresolved_remainder
                ? std::string{", unresolved/"} + caller_stack->incomplete_reason : ", resolved";
            for (const auto& stack_alternative : caller_stack->alternatives) {
                alternative_summary += ", kind=" +
                    std::to_string(static_cast<unsigned>(stack_alternative.value.kind));
                if (stack_alternative.value.value_id)
                    alternative_summary += ", id=" + std::to_string(*stack_alternative.value.value_id);
            }
        }
        alternative_summary += std::string{"; direct-call="} + (direct_call_result ? "ok" : "error");
        if (direct_call_result) {
            alternative_summary += direct_call_result->has_unresolved_remainder
                ? std::string{", direct-unresolved/"} + direct_call_result->incomplete_reason
                : ", direct-resolved";
            for (const auto& direct_alternative : direct_call_result->alternatives) {
                alternative_summary += ", direct-kind=" +
                    std::to_string(static_cast<unsigned>(direct_alternative.value.kind)) +
                    ", direct-detail=" + direct_alternative.value.detail;
                for (const auto& route : direct_alternative.call_context_guards)
                    alternative_summary += std::string{", direct-route-offsets="} +
                        (route.caller_memory_offset ? std::to_string(*route.caller_memory_offset) : "unknown") + "/" +
                        (route.callee_memory_offset ? std::to_string(*route.callee_memory_offset) : "unknown");
            }
        }
        if (input_value.value_id) {
            alternative_summary += "; passed-input-chain=" + describe_value_chain(*input_value.value_id);
            const auto input_node = std::ranges::find((*caller_graph)->values, *input_value.value_id,
                                                       &GlobalDfgValue::id);
            if (input_node != (*caller_graph)->values.end() && input_node->defining_operation) {
                const auto definition = std::ranges::find((*caller_graph)->operations,
                    *input_node->defining_operation, &GlobalDfgOperation::id);
                if (definition != (*caller_graph)->operations.end()) {
                    alternative_summary += ", passed-input-opcode=" +
                        std::to_string(static_cast<unsigned>(definition->low_pcode.opcode)) + ", input-ids=";
                    for (const auto input_id : definition->inputs)
                        alternative_summary += std::to_string(input_id) + ",";
                }
            }
        }
        if (caller_stack && !caller_stack->alternatives.empty() && caller_stack->alternatives.front().value.value_id)
            alternative_summary += "; caller-sp-chain=" +
                describe_value_chain(*caller_stack->alternatives.front().value.value_id);
        ASSERT_FALSE(resolved->has_unresolved_remainder)
            << resolved->incomplete_reason << "; alternatives=" << alternative_summary;
        ASSERT_EQ(resolved->alternatives.size(), 1U);
        const auto& alternative = resolved->alternatives.front();
        // A whole-width STORE deliberately keeps its ordinary scalar SSA source; only split writes use byte fragments.
        EXPECT_EQ(alternative.value.function, std::optional<FunctionKey>{callee.function.key});
        ASSERT_TRUE(alternative.value.storage);
        EXPECT_EQ(*alternative.value.storage, storage("const", 0x42U, 4U));
        ASSERT_EQ(alternative.call_context_guards.size(), 1U);
        const auto& route = alternative.call_context_guards.front();
        EXPECT_EQ(route.call_site, expected_boundary->id);
        EXPECT_EQ(route.caller_memory_base, std::optional<StorageLocation>{rsp});
        EXPECT_EQ(route.caller_memory_offset, caller_offset);
        EXPECT_EQ(route.callee_memory_base, std::optional<StorageLocation>{rcx});
        EXPECT_EQ(route.callee_memory_offset, 4);
    }

}

/// Verifies a callee's partial STORE replaces only its bytes while untouched memory remains from the caller.
/// The joined result carries source graph revisions across the call boundary and excludes the callee-entry Unknown.
TEST(GlobalDfgMemory, OverlappingCalleeStoresComposeCallerMemoryBytes) {
    constexpr std::uint64_t caller_entry = 0x4a18U;
    constexpr std::uint64_t callee_entry = 0x4a28U;
    constexpr std::uint64_t memory_address = 0x5300U;
    const auto memory_location = GlobalDfgLocation{storage("const", memory_address, 4U), true,
                                                   memory_space("ram")};
    const auto callee = function_input(
        "partial_memory_callee", "ram", callee_entry,
        {one_operation_instruction("partial_memory_callee", "ram", callee_entry,
                                   operation(PcodeOpcode::store, std::nullopt,
                                             {storage("const", 1U), storage("const", memory_address + 1U),
                                              storage("const", 0xaabbU, 2U)},
                                             memory_space("ram"))),
         one_operation_instruction("partial_memory_callee", "ram", callee_entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    FlowInfo call_flow;
    call_flow.kind = FlowKind::call;
    call_flow.target = Address{AddressSpaceId{"ram"}, callee_entry};
    call_flow.has_fallthrough = true;
    const auto caller = function_input(
        "partial_memory_caller", "ram", caller_entry,
        {one_operation_instruction("partial_memory_caller", "ram", caller_entry,
                                   operation(PcodeOpcode::store, std::nullopt,
                                             {storage("const", 1U), storage("const", memory_address),
                                              storage("const", 0x11223344U, 4U)},
                                             memory_space("ram"))),
         one_operation_instruction("partial_memory_caller", "ram", caller_entry + 1U,
                                   operation(PcodeOpcode::call, std::nullopt,
                                             {storage("const", callee_entry)}), call_flow),
         one_operation_instruction("partial_memory_caller", "ram", caller_entry + 2U,
                                   operation(PcodeOpcode::load, storage("unique", 0x60U, 4U),
                                             {storage("const", 1U), storage("const", memory_address)},
                                             memory_space("ram"))),
         one_operation_instruction("partial_memory_caller", "ram", caller_entry + 3U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});

    GlobalDataFlowService service;
    ASSERT_TRUE(service.build_function(callee));
    const auto caller_graph = service.build_function(caller);
    ASSERT_TRUE(caller_graph);
    const auto* call = find_direct_call(**caller_graph, callee_entry);
    ASSERT_NE(call, nullptr);
    const auto direct_output = service.resolve_call_output(call->id, memory_location);
    ASSERT_TRUE(direct_output);
    ASSERT_FALSE(direct_output->has_unresolved_remainder) << direct_output->incomplete_reason;
    ASSERT_EQ(direct_output->alternatives.size(), 1U);
    ASSERT_EQ(direct_output->alternatives.front().value.memory_components.size(), 3U);
    EXPECT_EQ(direct_output->alternatives.front().value.memory_components[0].source_value.function.entity.value(),
              caller.function.key.entity.value());
    EXPECT_EQ(direct_output->alternatives.front().value.memory_components[1].source_value.function.entity.value(),
              callee.function.key.entity.value());
    EXPECT_EQ(direct_output->alternatives.front().value.memory_components[2].source_value.function.entity.value(),
              caller.function.key.entity.value());

    const auto load = std::ranges::find_if((*caller_graph)->operations, [](const auto& candidate) {
        return candidate.low_pcode.opcode == PcodeOpcode::load;
    });
    ASSERT_NE(load, (*caller_graph)->operations.end());
    const auto after_call = service.resolve_value_at(
        caller.function.key, GlobalDfgProgramPoint{load->id, GlobalDfgPointPosition::before}, memory_location);
    ASSERT_TRUE(after_call);
    ASSERT_FALSE(after_call->has_unresolved_remainder) << after_call->incomplete_reason;
    ASSERT_EQ(after_call->alternatives.size(), 1U);
    EXPECT_EQ(after_call->alternatives.front().value.memory_components,
              direct_output->alternatives.front().value.memory_components);
}

/// Verifies one shared callee's partial memory effect retains the distinct caller guard for each invocation.
/// A call boundary carries its own reachability condition even when the caller's memory seed predates the branch.
TEST(GlobalDfgMemory, CallOutputMemoryAlternativesRetainCallerGuards) {
    telemetry::SpanCaptureScope spans;
    constexpr std::uint64_t callee_entry = 0x4a48U;
    constexpr std::uint64_t first_caller_entry = 0x4a58U;
    constexpr std::uint64_t second_caller_entry = 0x4a68U;
    constexpr std::uint64_t memory_address = 0x5380U;
    const auto memory_location = GlobalDfgLocation{storage("const", memory_address, 2U), true,
                                                   memory_space("ram")};
    const auto callee = function_input(
        "guarded_memory_shared_callee", "ram", callee_entry,
        {one_operation_instruction("guarded_memory_shared_callee", "ram", callee_entry,
                                   operation(PcodeOpcode::store, std::nullopt,
                                             {storage("const", 1U), storage("const", memory_address + 1U),
                                              storage("const", 0xaaU, 1U)},
                                             memory_space("ram"))),
         one_operation_instruction("guarded_memory_shared_callee", "ram", callee_entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}),
                                   return_flow())});

    /// Builds a caller that reaches the shared callee only after comparing one argument with a distinct tag.
    /// @param name Stable caller identity used to derive distinct graph and operation IDs.
    /// @param entry Entry address separating this caller's local graph.
    /// @param tag Constant whose equality predicate selects the call block.
    /// @param initial_word Two caller-owned bytes that the callee's one-byte STORE must preserve partially.
    /// @return Function snapshot containing an unconditional seed, guarded CALL, and both branch exits.
    const auto make_caller = [&](std::string name, std::uint64_t entry, std::uint64_t tag,
                                 std::uint64_t initial_word) {
        const auto condition = storage("unique", entry + 0x20U, 1U);
        FlowInfo branch_flow;
        branch_flow.kind = FlowKind::conditional_branch;
        branch_flow.target = Address{AddressSpaceId{"ram"}, entry + 4U};
        branch_flow.has_fallthrough = true;
        FlowInfo call_flow;
        call_flow.kind = FlowKind::call;
        call_flow.target = Address{AddressSpaceId{"ram"}, callee_entry};
        call_flow.has_fallthrough = true;
        return function_input(
            name, "ram", entry,
            {one_operation_instruction(name, "ram", entry,
                                       operation(PcodeOpcode::store, std::nullopt,
                                                 {storage("const", 1U), storage("const", memory_address),
                                                  storage("const", initial_word, 2U)},
                                                 memory_space("ram"))),
             one_operation_instruction(name, "ram", entry + 1U,
                                       operation(PcodeOpcode::int_equal, condition,
                                                 {storage("register", 0x90U, 1U), storage("const", tag, 1U)})),
             one_operation_instruction(name, "ram", entry + 2U,
                                       operation(PcodeOpcode::cbranch, std::nullopt,
                                                 {storage("const", entry + 4U), condition}), branch_flow),
             one_operation_instruction(name, "ram", entry + 3U,
                                       operation(PcodeOpcode::return_op, std::nullopt,
                                                 {storage("const", 0U)}),
                                       return_flow()),
             one_operation_instruction(name, "ram", entry + 4U,
                                       operation(PcodeOpcode::call, std::nullopt,
                                                 {storage("const", callee_entry)}),
                                       call_flow),
             one_operation_instruction(name, "ram", entry + 5U,
                                       operation(PcodeOpcode::return_op, std::nullopt,
                                                 {storage("const", 0U)}),
                                       return_flow())});
    };

    const auto first_caller = make_caller("guarded_memory_vehicle", first_caller_entry, 1U, 0x1122U);
    const auto second_caller = make_caller("guarded_memory_ped", second_caller_entry, 2U, 0x3344U);
    GlobalDataFlowService service;
    const auto callee_graph = service.build_function(callee);
    ASSERT_TRUE(callee_graph) << (callee_graph ? std::string{} : callee_graph.error().message);
    const auto first_graph = service.build_function(first_caller);
    ASSERT_TRUE(first_graph) << (first_graph ? std::string{} : first_graph.error().message);
    const auto second_graph = service.build_function(second_caller);
    ASSERT_TRUE(second_graph) << (second_graph ? std::string{} : second_graph.error().message);

    /// Checks that the resolved map and its caller path belong to exactly one invocation.
    /// @param graph Caller graph whose exact call-site guard defines this invocation.
    /// @param caller_function Function snapshot used to retrieve that graph's stable call-site identity.
    /// @param expected_guard_fragment Semantic predicate text that must remain after redundant `true` removal.
    /// @param forbidden_guard Other caller's predicate, which must not leak into this result.
    /// @return No value; assertions protect composition, provenance, guard ownership, and exact query telemetry.
    const auto expect_invocation = [&](const std::shared_ptr<const GlobalDfgLocalGraph>& graph,
                                      const GlobalDfgFunctionInput& caller_function,
                                      std::string_view expected_guard_fragment,
                                      std::string_view forbidden_guard) {
        ASSERT_EQ(graph->call_boundaries.size(), 1U);
        const auto& call = graph->call_boundaries.front();
        const auto operation_guard = graph->operation_guards.find(call.operation);
        ASSERT_NE(operation_guard, graph->operation_guards.end());
        ASSERT_TRUE(operation_guard->second.complete);
        ASSERT_NE(operation_guard->second.expression, "true");
        const auto output = service.resolve_call_output(call.id, memory_location);
        ASSERT_TRUE(output) << (output ? std::string{} : output.error().message);
        ASSERT_FALSE(output->has_unresolved_remainder) << output->incomplete_reason;
        ASSERT_EQ(output->alternatives.size(), 1U);
        const auto& alternative = output->alternatives.front();
        ASSERT_EQ(alternative.value.kind, GlobalDfgValueKind::memory_result);
        ASSERT_EQ(alternative.certainty, GlobalDfgProofState::must);
        ASSERT_EQ(alternative.value.memory_components.size(), 2U);
        EXPECT_EQ(alternative.value.memory_components[0].destination_byte_offset, 0U);
        EXPECT_EQ(alternative.value.memory_components[0].source_value.function, caller_function.function.key);
        EXPECT_EQ(alternative.value.memory_components[1].destination_byte_offset, 1U);
        EXPECT_EQ(alternative.value.memory_components[1].source_value.function, callee.function.key);
        EXPECT_NE(alternative.guard.find(expected_guard_fragment), std::string::npos)
            << "The memory map must be qualified by the exact caller path that reached this call; result guard="
            << alternative.guard << "; caller guard=" << operation_guard->second.expression;
        const auto invocation_guard = std::ranges::find_if(
            alternative.call_context_guards, [&](const auto& context) { return context.call_site == call.id; });
        ASSERT_NE(invocation_guard, alternative.call_context_guards.end());
        EXPECT_EQ(invocation_guard->expression, operation_guard->second.expression)
            << "The structured invocation context must keep the full local guard before display normalization.";
        EXPECT_EQ(alternative.guard.find(forbidden_guard), std::string::npos)
            << "The shared callee must not import another invocation's path condition.";

        const auto captured_spans = spans.spans();
        const auto query_span = std::ranges::find_if(captured_spans, [](const auto& span) {
            return span.name == "global_dfg.query.resolve_call_output";
        });
        ASSERT_NE(query_span, captured_spans.end());
        const auto applied = std::ranges::find(query_span->attributes,
                                               "recode.global_dfg.call_context_guard.applied",
                                               &telemetry::Field::key);
        ASSERT_NE(applied, query_span->attributes.end());
        ASSERT_TRUE(std::holds_alternative<bool>(applied->value));
        EXPECT_TRUE(std::get<bool>(applied->value));
        const auto context_count = std::ranges::find(query_span->attributes,
                                                     "recode.global_dfg.call_context_guard.alternative_count",
                                                     &telemetry::Field::key);
        ASSERT_NE(context_count, query_span->attributes.end());
        ASSERT_TRUE(std::holds_alternative<std::int64_t>(context_count->value));
        EXPECT_EQ(std::get<std::int64_t>(context_count->value), 1);
    };

    const auto first_guard = (*first_graph)->operation_guards.at((*first_graph)->call_boundaries.front().operation)
                                 .expression;
    const auto second_guard = (*second_graph)->operation_guards.at((*second_graph)->call_boundaries.front().operation)
                                  .expression;
    ASSERT_NE(first_guard, second_guard);
    expect_invocation(*first_graph, first_caller, "register:144:1 == const:1:1", "register:144:1 == const:2:1");
    expect_invocation(*second_graph, second_caller, "register:144:1 == const:2:1", "register:144:1 == const:1:1");
}

/// Verifies an unresolved callee body does not become a concrete guarded memory result.
/// The known caller condition qualifies the Unknown effect but cannot repair a missing interprocedural binding.
TEST(GlobalDfgMemory, UnresolvedCallOutputMemoryRetainsGuardedUnknown) {
    constexpr std::uint64_t entry = 0x4a78U;
    constexpr std::uint64_t missing_callee_entry = 0x4a98U;
    constexpr std::uint64_t memory_address = 0x5390U;
    const auto condition = storage("unique", entry + 0x20U, 1U);
    FlowInfo branch_flow;
    branch_flow.kind = FlowKind::conditional_branch;
    branch_flow.target = Address{AddressSpaceId{"ram"}, entry + 4U};
    branch_flow.has_fallthrough = true;
    FlowInfo call_flow;
    call_flow.kind = FlowKind::call;
    call_flow.target = Address{AddressSpaceId{"ram"}, missing_callee_entry};
    call_flow.has_fallthrough = true;
    auto caller = function_input(
        "guarded_unknown_memory_call", "ram", entry,
        {one_operation_instruction("guarded_unknown_memory_call", "ram", entry,
                                   operation(PcodeOpcode::int_equal, condition,
                                             {storage("register", 0x90U, 1U), storage("const", 7U, 1U)})),
         one_operation_instruction("guarded_unknown_memory_call", "ram", entry + 1U,
                                   operation(PcodeOpcode::cbranch, std::nullopt,
                                             {storage("const", entry + 4U), condition}), branch_flow),
         one_operation_instruction("guarded_unknown_memory_call", "ram", entry + 2U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}),
                                   return_flow()),
         one_operation_instruction("guarded_unknown_memory_call", "ram", entry + 4U,
                                   operation(PcodeOpcode::call, std::nullopt,
                                             {storage("const", missing_callee_entry)}),
                                   call_flow),
         one_operation_instruction("guarded_unknown_memory_call", "ram", entry + 5U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    const auto graph = service.build_function(caller);
    ASSERT_TRUE(graph) << (graph ? std::string{} : graph.error().message);
    ASSERT_EQ((*graph)->call_boundaries.size(), 1U);
    const auto& call = (*graph)->call_boundaries.front();
    const auto call_guard = (*graph)->operation_guards.find(call.operation);
    ASSERT_NE(call_guard, (*graph)->operation_guards.end());
    ASSERT_TRUE(call_guard->second.complete);
    const auto output = service.resolve_call_output(
        call.id, GlobalDfgLocation{storage("const", memory_address, 4U), true, memory_space("ram")});
    ASSERT_TRUE(output) << (output ? std::string{} : output.error().message);
    EXPECT_TRUE(output->has_unresolved_remainder);
    EXPECT_TRUE(std::ranges::any_of(output->alternatives, [&](const auto& alternative) {
        const auto invocation_guard = std::ranges::find_if(
            alternative.call_context_guards, [&](const auto& context) { return context.call_site == call.id; });
        return alternative.value.kind == GlobalDfgValueKind::unknown &&
               invocation_guard != alternative.call_context_guards.end() &&
               invocation_guard->expression == call_guard->second.expression;
    })) << "The missing callee remains Unknown while its exact caller invocation guard is retained; caller guard="
         << call_guard->second.expression << "; alternatives=" << output->alternatives.size();
    EXPECT_FALSE(std::ranges::any_of(output->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::memory_result;
    })) << "A caller guard cannot substitute for an unavailable callee memory summary.";
}

/// Verifies graph memory metadata remains linear in access count instead of retaining every prior access per row.
/// The ID-position index and one-predecessor chain are the compact representation used by larger function graphs.
TEST(GlobalDfgMemory, MemoryIndexStoresLinearPredecessorLinks) {
    constexpr std::uint64_t entry = 0x4a20U;
    constexpr std::size_t access_count = 4096U;
    std::vector<Instruction> instructions;
    instructions.reserve(access_count + 1U);
    for (std::size_t index = 0; index < access_count; ++index) {
        const auto address = 0x100000U + static_cast<std::uint64_t>(index * 8U);
        instructions.push_back(one_operation_instruction(
            "linear_memory_index", "ram", entry + index,
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U), storage("const", address),
                       storage("const", static_cast<std::uint64_t>(index))},
                      memory_space("ram"))));
    }
    instructions.push_back(one_operation_instruction("linear_memory_index", "ram", entry + access_count,
                                                       operation(PcodeOpcode::return_op, std::nullopt,
                                                                 {storage("const", 0U)}),
                                                       return_flow()));
    auto input = function_input("linear_memory_index", "ram", entry, std::move(instructions));
    GlobalDataFlowService service;
    const auto graph = service.build_function(input);
    ASSERT_TRUE(graph);
    ASSERT_EQ((*graph)->memory_accesses.size(), access_count);
    ASSERT_EQ((*graph)->memory_access_index.size(), access_count);

    std::size_t predecessor_edges = 0U;
    for (std::size_t index = 0; index < (*graph)->memory_accesses.size(); ++index) {
        const auto& access = (*graph)->memory_accesses[index];
        EXPECT_LE(access.may_reach_accesses.size(), 1U);
        predecessor_edges += access.may_reach_accesses.size();
        if (index == 0U) {
            EXPECT_TRUE(access.may_reach_accesses.empty());
        } else {
            ASSERT_EQ(access.may_reach_accesses.size(), 1U);
            EXPECT_EQ(access.may_reach_accesses.front(), (*graph)->memory_accesses[index - 1U].id);
        }
    }
    EXPECT_EQ(predecessor_edges, access_count - 1U);
}

/// Verifies a backward slice from a LOAD operation includes an earlier same-address STORE as a memory origin.
/// Without explicit memory dependencies, only the LOAD address expression is followed and the stored value vanishes.
TEST(GlobalDfgMemory, BackwardSliceFollowsReachingStore) {
    constexpr std::uint64_t entry = 0x4a30U;
    const auto address = storage("const", 0x180U, 8U);
    const auto loaded = storage("unique", 0x28U, 4U);
    auto input = function_input(
        "memory_backward_slice", "ram", entry,
        {one_operation_instruction("memory_backward_slice", "ram", entry,
                                   operation(PcodeOpcode::store, std::nullopt,
                                             {storage("const", 1U), address, storage("const", 0x55U, 4U)},
                                             memory_space("ram"))),
         one_operation_instruction("memory_backward_slice", "ram", entry + 1U,
                                   operation(PcodeOpcode::load, loaded,
                                             {storage("const", 1U), address}, memory_space("ram"))),
         one_operation_instruction("memory_backward_slice", "ram", entry + 2U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    const auto graph = service.build_function(input);
    ASSERT_TRUE(graph);
    const auto store = std::ranges::find_if((*graph)->operations, [](const GlobalDfgOperation& operation) {
        return operation.low_pcode.opcode == PcodeOpcode::store;
    });
    const auto load = std::ranges::find_if((*graph)->operations, [](const GlobalDfgOperation& operation) {
        return operation.low_pcode.opcode == PcodeOpcode::load;
    });
    ASSERT_NE(store, (*graph)->operations.end());
    ASSERT_NE(load, (*graph)->operations.end());
    const auto slice = service.backward_slice(GlobalDfgSliceOrigin{input.function.key, load->id, true});
    EXPECT_FALSE(slice.incomplete);
    EXPECT_TRUE(std::ranges::any_of(slice.nodes, [&](const GlobalDfgNodeRef& node) {
        return node.function == input.function.key && node.is_operation && node.id == store->id;
    }));
    EXPECT_TRUE(std::ranges::any_of(slice.edges, [](const GlobalDfgSliceEdge& edge) {
        return edge.kind == GlobalDfgEdgeKind::memory_content;
    })) << "The supplying STORE must be distinguished from the LOAD address dependency";
}

/// Verifies a register's storage offset is never treated as an absolute memory address.
/// Without an address SSA relation, a symbolic LOAD must remain unknown even when its register offset matches a STORE.
TEST(GlobalDfgMemory, SymbolicPointerDoesNotMatchAbsoluteStoreOffset) {
    constexpr std::uint64_t entry = 0x4a40U;
    const auto rcx = storage("register", 0x08U, 8U);
    const auto load_output = storage("unique", 0x20U, 8U);
    auto input = function_input(
        "symbolic_pointer_memory", "ram", entry,
        {one_operation_instruction("symbolic_pointer_memory", "ram", entry,
                                   operation(PcodeOpcode::store, std::nullopt,
                                             {storage("const", 1U), storage("const", 0x08U, 8U),
                                              storage("const", 0x42U, 8U)},
                                             memory_space("ram"))),
         one_operation_instruction("symbolic_pointer_memory", "ram", entry + 1U,
                                   operation(PcodeOpcode::load, load_output,
                                             {storage("const", 1U), rcx}, memory_space("ram"))),
         one_operation_instruction("symbolic_pointer_memory", "ram", entry + 2U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    const auto graph = service.build_function(input);
    ASSERT_TRUE(graph);
    const auto load = std::ranges::find_if((*graph)->operations, [](const auto& item) {
        return item.low_pcode.opcode == PcodeOpcode::load;
    });
    ASSERT_NE(load, (*graph)->operations.end());

    const auto contents = service.resolve_value_at(
        input.function.key, GlobalDfgProgramPoint{load->id, GlobalDfgPointPosition::before},
        GlobalDfgLocation{rcx, true, AddressSpaceId{"ram"}});
    ASSERT_TRUE(contents);
    EXPECT_TRUE(contents->has_unresolved_remainder);
    EXPECT_TRUE(std::ranges::any_of(contents->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::unknown;
    }));
    EXPECT_FALSE(std::ranges::any_of(contents->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::constant &&
               alternative.value.constant_value == 0x42U;
    }));
}

/// Verifies two-level pointer-field resolution keeps the pointer-field address distinct from the pointee field.
/// The first LOAD reads `base + 0x20`; its pointer result is then advanced by eight bytes before the second LOAD.
TEST(GlobalDfgMemory, PointerChaseResolvesPointerFieldAndPointeeField) {
    constexpr std::uint64_t entry = 0x4a50U;
    constexpr std::uint64_t object_base = 0x1000U;
    constexpr std::uint64_t pointee_base = 0x2000U;
    const auto base = storage("register", 0x08U, 8U);
    const auto pointer_field_address = storage("unique", 0x20U, 8U);
    const auto loaded_pointer = storage("unique", 0x28U, 8U);
    const auto pointee_field_address = storage("unique", 0x30U, 8U);
    const auto loaded_field = storage("unique", 0x38U, 4U);
    auto input = function_input(
        "pointer_chase", "ram", entry,
        {one_operation_instruction("pointer_chase", "ram", entry,
                                   operation(PcodeOpcode::copy, base, {storage("const", object_base, 8U)})),
         one_operation_instruction("pointer_chase", "ram", entry + 1U,
                                   operation(PcodeOpcode::store, std::nullopt,
                                             {storage("const", 1U), storage("const", object_base + 0x20U, 8U),
                                              storage("const", pointee_base, 8U)},
                                             memory_space("ram"))),
         one_operation_instruction("pointer_chase", "ram", entry + 2U,
                                   operation(PcodeOpcode::store, std::nullopt,
                                             {storage("const", 1U), storage("const", pointee_base + 8U, 8U),
                                              storage("const", 0x66U, 4U)},
                                             memory_space("ram"))),
         one_operation_instruction("pointer_chase", "ram", entry + 3U,
                                   operation(PcodeOpcode::int_add, pointer_field_address,
                                             {base, storage("const", 0x20U, 8U)})),
         one_operation_instruction("pointer_chase", "ram", entry + 4U,
                                   operation(PcodeOpcode::load, loaded_pointer,
                                             {storage("const", 1U), pointer_field_address}, memory_space("ram"))),
         one_operation_instruction("pointer_chase", "ram", entry + 5U,
                                   operation(PcodeOpcode::int_add, pointee_field_address,
                                             {loaded_pointer, storage("const", 8U, 8U)})),
         one_operation_instruction("pointer_chase", "ram", entry + 6U,
                                   operation(PcodeOpcode::load, loaded_field,
                                             {storage("const", 1U), pointee_field_address}, memory_space("ram"))),
         one_operation_instruction("pointer_chase", "ram", entry + 7U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    const auto graph = service.build_function(input);
    ASSERT_TRUE(graph);
    const auto second_load = std::ranges::find_if((*graph)->operations, [&](const auto& operation) {
        return operation.low_pcode.opcode == PcodeOpcode::load && operation.low_pcode.output == loaded_field;
    });
    ASSERT_NE(second_load, (*graph)->operations.end());
    const auto first_load = std::ranges::find_if((*graph)->operations, [&](const auto& operation) {
        return operation.low_pcode.opcode == PcodeOpcode::load && operation.low_pcode.output == loaded_pointer;
    });
    ASSERT_NE(first_load, (*graph)->operations.end());

    GlobalDfgLocation pointer_slot{storage("unique", 0x48U, 8U), true, AddressSpaceId{"ram"}};
    pointer_slot.memory_base = base;
    pointer_slot.memory_offset = 0x20;
    const auto pointer_value = service.resolve_value_at(
        input.function.key, GlobalDfgProgramPoint{first_load->id, GlobalDfgPointPosition::before},
        pointer_slot, GlobalDfgQueryPolicy{.maximum_pointer_dereference_depth = 4U});
    ASSERT_TRUE(pointer_value);
    EXPECT_FALSE(pointer_value->has_unresolved_remainder) << pointer_value->incomplete_reason;
    ASSERT_EQ(pointer_value->alternatives.size(), 1U);
    EXPECT_EQ(pointer_value->alternatives.front().value.constant_value, pointee_base);

    GlobalDfgLocation pointer_field{storage("unique", 0x40U, 4U), true, AddressSpaceId{"ram"}};
    pointer_field.memory_base = loaded_pointer;
    pointer_field.memory_offset = 8;
    GlobalDfgQueryPolicy policy;
    policy.maximum_pointer_dereference_depth = 4U;
    const auto field_value = service.resolve_value_at(
        input.function.key, GlobalDfgProgramPoint{second_load->id, GlobalDfgPointPosition::before},
        pointer_field, policy);
    ASSERT_TRUE(field_value);
    EXPECT_FALSE(field_value->has_unresolved_remainder) << field_value->incomplete_reason;
    for (const auto& alternative : field_value->alternatives) {
        EXPECT_NE(alternative.value.kind, GlobalDfgValueKind::unknown)
            << "detail=" << alternative.value.detail << ", guard=" << alternative.guard;
    }
    ASSERT_EQ(field_value->alternatives.size(), 1U);
    EXPECT_EQ(field_value->alternatives.front().value.kind, GlobalDfgValueKind::constant);
    EXPECT_EQ(field_value->alternatives.front().value.constant_value, 0x66U);
    EXPECT_TRUE(std::ranges::any_of(field_value->alternatives.front().provenance,
                                   [&](const GlobalDfgNodeRef& reference) {
                                       return reference.function == input.function.key &&
                                              reference.id == first_load->id;
                                   })) << "The pointer-producing LOAD must remain visible in the explanation";
}

/// Verifies call-output memory queries do not reuse caller bytes when a known callee performs a STORE.
/// A complete callee store summary replaces prior caller bytes at both the call boundary and a later caller load.
TEST(GlobalDfgMemory, KnownCalleeStoreInvalidatesCallerMemoryValue) {
    constexpr std::uint64_t caller_entry = 0x4a60U;
    constexpr std::uint64_t callee_entry = 0x4a70U;
    const auto memory_address = storage("const", 0x500U, 8U);
    const auto memory_contents = GlobalDfgLocation{storage("const", 0x500U, 4U), true,
                                                   AddressSpaceId{"ram"}};
    const auto load_output = storage("unique", 0x20U, 4U);
    auto callee = function_input(
        "known_memory_writer", "ram", callee_entry,
        {one_operation_instruction("known_memory_writer", "ram", callee_entry,
                                   operation(PcodeOpcode::store, std::nullopt,
                                             {storage("const", 1U), memory_address,
                                              storage("const", 0x43U, 4U)},
                                             memory_space("ram"))),
         one_operation_instruction("known_memory_writer", "ram", callee_entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    auto caller = function_input(
        "memory_call_output", "ram", caller_entry,
        {one_operation_instruction("memory_call_output", "ram", caller_entry,
                                   operation(PcodeOpcode::store, std::nullopt,
                                             {storage("const", 1U), memory_address,
                                              storage("const", 0x42U, 4U)},
                                             memory_space("ram"))),
         one_operation_instruction("memory_call_output", "ram", caller_entry + 1U,
                                   operation(PcodeOpcode::call, std::nullopt,
                                             {storage("const", callee_entry)}),
                                   FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, callee_entry},
                                            std::nullopt, true, false}),
         one_operation_instruction("memory_call_output", "ram", caller_entry + 2U,
                                   operation(PcodeOpcode::load, load_output,
                                             {storage("const", 1U), memory_address}, memory_space("ram"))),
         one_operation_instruction("memory_call_output", "ram", caller_entry + 3U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    ASSERT_TRUE(service.build_function(callee));
    const auto caller_graph = service.build_function(caller);
    ASSERT_TRUE(caller_graph);
    const auto* call = find_direct_call(**caller_graph, callee_entry);
    ASSERT_NE(call, nullptr);

    const auto call_output = service.resolve_call_output(call->id, memory_contents);
    ASSERT_TRUE(call_output);
    EXPECT_FALSE(call_output->has_unresolved_remainder);
    EXPECT_TRUE(std::ranges::any_of(call_output->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::constant &&
               alternative.value.constant_value == 0x43U;
    }));
    EXPECT_FALSE(std::ranges::any_of(call_output->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::constant &&
               alternative.value.constant_value == 0x42U;
    }));

    const auto load = std::ranges::find_if((*caller_graph)->operations, [](const auto& item) {
        return item.low_pcode.opcode == PcodeOpcode::load;
    });
    ASSERT_NE(load, (*caller_graph)->operations.end());
    const auto after_call = service.resolve_value_at(
        caller.function.key, GlobalDfgProgramPoint{load->id, GlobalDfgPointPosition::before}, memory_contents);
    ASSERT_TRUE(after_call);
    EXPECT_FALSE(after_call->has_unresolved_remainder);
    EXPECT_TRUE(std::ranges::any_of(after_call->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::constant &&
               alternative.value.constant_value == 0x43U;
    }));
}

/// Verifies recursive call cycles preserve caller memory only when every reachable SCC member is write-free.
/// The positive case must converge despite a shallow call-depth bound; source replacement and target mutation must
/// invalidate that proof, while a cycle containing one local STORE cannot reuse caller bytes.
TEST(GlobalDfgMemory, RecursiveNoWriteSccPreservesCallerMemoryAndWriterRemainsUnknown) {
    constexpr std::uint64_t read_first_entry = 0x4b00U;
    constexpr std::uint64_t read_second_entry = 0x4b10U;
    constexpr std::uint64_t write_first_entry = 0x4b20U;
    constexpr std::uint64_t write_second_entry = 0x4b30U;
    constexpr std::uint64_t root_entry = 0x4b40U;
    constexpr std::uint64_t memory_address = 0x700U;
    const auto memory_location = GlobalDfgLocation{storage("const", memory_address, 4U), true,
                                                   AddressSpaceId{"ram"}};

    /// Builds one recursive call member with an optional write to the queried address space.
    /// @param name Stable fixture label used for every instruction identity in this member.
    /// @param entry Entry address that identifies this isolated function graph.
    /// @param target Direct target address of the next recursive member.
    /// @param writes_memory True when this member overwrites the queried RAM range before recursing.
    /// @return Low-P-code function with one recursive call and one normal exit.
    const auto make_member = [&](std::string name, std::uint64_t entry, std::uint64_t target,
                                 bool writes_memory) {
        FlowInfo call_flow;
        call_flow.kind = FlowKind::call;
        call_flow.target = Address{AddressSpaceId{"ram"}, target};
        call_flow.has_fallthrough = true;
        std::vector<Instruction> instructions;
        if (writes_memory) {
            instructions.push_back(one_operation_instruction(
                name, "ram", entry,
                operation(PcodeOpcode::store, std::nullopt,
                          {storage("const", 1U), storage("const", memory_address, 8U),
                           storage("const", 0x99U, 4U)}, memory_space("ram"))));
        }
        const auto call_address = entry + (writes_memory ? 1U : 0U);
        instructions.push_back(one_operation_instruction(
            name, "ram", call_address,
            operation(PcodeOpcode::call, std::nullopt, {storage("const", target)}), call_flow));
        instructions.push_back(one_operation_instruction(
            name, "ram", call_address + 1U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}), return_flow()));
        return function_input(name, "ram", entry, std::move(instructions));
    };

    /// Builds a caller that seeds a global range before invoking one recursive component.
    /// @param name Stable fixture label used in the caller's instruction identities.
    /// @param entry Entry address separating this caller from other fixture graphs.
    /// @param target Direct entry address of the recursive component under test.
    /// @return Caller whose memory state can be queried at the call boundary.
    const auto make_root = [&](std::string name, std::uint64_t entry, std::uint64_t target) {
        FlowInfo call_flow;
        call_flow.kind = FlowKind::call;
        call_flow.target = Address{AddressSpaceId{"ram"}, target};
        call_flow.has_fallthrough = true;
        return function_input(
            name, "ram", entry,
            {one_operation_instruction(name, "ram", entry,
                                       operation(PcodeOpcode::store, std::nullopt,
                                                 {storage("const", 1U), storage("const", memory_address, 8U),
                                                  storage("const", 0x77U, 4U)}, memory_space("ram"))),
             one_operation_instruction(name, "ram", entry + 1U,
                                       operation(PcodeOpcode::call, std::nullopt,
                                                 {storage("const", target)}), call_flow),
             one_operation_instruction(name, "ram", entry + 2U,
                                       operation(PcodeOpcode::return_op, std::nullopt,
                                                 {storage("const", 0U)}), return_flow())});
    };

    const std::array inputs{
        make_member("recursive_read_first", read_first_entry, read_second_entry, false),
        make_member("recursive_read_second", read_second_entry, read_first_entry, false),
        make_member("recursive_write_first", write_first_entry, write_second_entry, false),
        make_member("recursive_write_second", write_second_entry, write_first_entry, true),
        make_root("recursive_memory_root", root_entry, read_first_entry),
        make_root("recursive_memory_writer_root", root_entry + 0x10U, write_first_entry)};
    GlobalDataFlowService service;
    telemetry::SpanCaptureScope spans;
    const auto published = service.build_functions(inputs);
    ASSERT_TRUE(published) << published.error().message;
    ASSERT_EQ(published->size(), inputs.size());

    /// Finds the root call by matching its raw direct target, keeping test assertions independent of generated IDs.
    /// @param graph Published graph whose call boundaries are inspected.
    /// @param target Direct entry address of the selected recursive component.
    /// @return Stable call-site ID or an empty string if the fixture did not publish the expected boundary.
    const auto root_call = [&](const GlobalDfgLocalGraph& graph, std::uint64_t target) {
        const auto call = find_direct_call(graph, target);
        return call ? call->id : std::string{};
    };
    const auto read_root = std::ranges::find_if(*published, [](const auto& graph) {
        return graph->function.entry.offset == root_entry;
    });
    const auto write_root = std::ranges::find_if(*published, [](const auto& graph) {
        return graph->function.entry.offset == root_entry + 0x10U;
    });
    ASSERT_NE(read_root, published->end());
    ASSERT_NE(write_root, published->end());
    const auto read_call = root_call(**read_root, read_first_entry);
    const auto write_call = root_call(**write_root, write_first_entry);
    ASSERT_FALSE(read_call.empty());
    ASSERT_FALSE(write_call.empty());

    GlobalDfgQueryPolicy shallow_policy;
    shallow_policy.maximum_call_depth = 1U;
    const auto preserved = service.resolve_call_output(read_call, memory_location, shallow_policy);
    ASSERT_TRUE(preserved);
    EXPECT_FALSE(preserved->has_unresolved_remainder) << preserved->incomplete_reason;
    ASSERT_EQ(preserved->alternatives.size(), 1U);
    EXPECT_EQ(preserved->alternatives.front().value.kind, GlobalDfgValueKind::constant);
    EXPECT_EQ(preserved->alternatives.front().value.constant_value, 0x77U);
    EXPECT_FALSE(preserved->alternatives.front().provenance.empty());
    const auto cached_preserved = service.resolve_call_output(read_call, memory_location, shallow_policy);
    ASSERT_TRUE(cached_preserved);
    EXPECT_FALSE(cached_preserved->has_unresolved_remainder) << cached_preserved->incomplete_reason;
    EXPECT_GT(cached_preserved->summary_cache_hits, 0U)
        << "A completed recursive no-write fact should be reused under the same graph and target revisions";

    const auto previous_second_member = service.get_local_graph(inputs[1U].function.key);
    ASSERT_TRUE(previous_second_member);
    // A body edit inside the already summarized closure must change its dependency signature even though all
    // callers and call-target rows stay fixed. The rebuilt member writes the queried bytes before recurring.
    const auto revised_second_member = make_member("recursive_read_second", read_second_entry,
                                                   read_first_entry, true);
    ASSERT_TRUE(service.build_function(revised_second_member));
    const auto updated_second_member = service.get_local_graph(revised_second_member.function.key);
    ASSERT_TRUE(updated_second_member);
    EXPECT_NE((*updated_second_member)->graph_version, (*previous_second_member)->graph_version);
    telemetry::SpanCaptureScope source_revision_spans;
    const auto after_body_change = service.resolve_call_output(read_call, memory_location, shallow_policy);
    ASSERT_TRUE(after_body_change);
    EXPECT_TRUE(after_body_change->has_unresolved_remainder)
        << "A STORE introduced in the revised SCC member must retract the cached exact caller-memory result.";
    EXPECT_TRUE(std::ranges::any_of(after_body_change->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::unknown;
    })) << "The changed recursive writer must leave an explicit possible-clobber alternative.";
    EXPECT_TRUE(std::ranges::any_of(source_revision_spans.spans(), [](const auto& span) {
        if (span.name != "global_dfg.solve_recursive_memory_preservation")
            return false;
        return std::ranges::any_of(span.attributes, [](const auto& attribute) {
            return attribute.key == "recode.global_dfg.memory_summary.cache_hit" &&
                   std::holds_alternative<bool>(attribute.value) && !std::get<bool>(attribute.value);
        });
    })) << "The mutated closure must be re-solved instead of accepting its prior cached certificate.";

    const auto clobbered = service.resolve_call_output(write_call, memory_location, shallow_policy);
    ASSERT_TRUE(clobbered);
    EXPECT_TRUE(clobbered->has_unresolved_remainder);
    EXPECT_TRUE(std::ranges::any_of(clobbered->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::unknown;
    })) << "A STORE anywhere in the recursive closure must block caller-memory preservation";

    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "global_dfg.solve_recursive_memory_preservation";
    })) << "Recursive memory summary solving must remain observable at the aggregate boundary";

    // Replacing the direct target with the writing SCC changes the reachable dependency signature and must retract
    // the old no-write proof instead of reusing a cache entry produced for the read-only component.
    ASSERT_TRUE(service.update_call_targets(read_call, {inputs[2U].function.key}, false));
    const auto after_target_change = service.resolve_call_output(read_call, memory_location, shallow_policy);
    ASSERT_TRUE(after_target_change);
    EXPECT_TRUE(after_target_change->has_unresolved_remainder);
    EXPECT_TRUE(std::ranges::any_of(after_target_change->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::unknown;
    }));
}

/// Verifies predecessor-aware memory resolution returns guarded sources for each branch-local must-alias store.
/// Both raw absolute matching and the semantic region overlay must retain the edge alternatives at the CFG join.
TEST(GlobalDfgMemory, DiamondJoinRetainsBothGuardedStores) {
    constexpr std::uint64_t entry = 0x4a80U;
    constexpr std::uint64_t join = entry + 4U;
    const auto condition = storage("register", 0x90U, 1U);
    const auto load_output = storage("unique", 0x20U, 4U);
    const auto branch_to_join = branch_flow("ram", join);
    auto input = function_input(
        "diamond_memory", "ram", entry,
        {one_operation_instruction("diamond_memory", "ram", entry,
                                   operation(PcodeOpcode::cbranch, std::nullopt,
                                             {storage("const", entry + 3U), condition}),
                                   conditional_flow("ram", entry + 3U)),
         one_operation_instruction("diamond_memory", "ram", entry + 1U,
                                   operation(PcodeOpcode::store, std::nullopt,
                                             {storage("const", 1U), storage("const", 0x600U, 8U),
                                              storage("const", 0x11U, 4U)},
                                             memory_space("ram"))),
         one_operation_instruction("diamond_memory", "ram", entry + 2U,
                                   operation(PcodeOpcode::branch, std::nullopt, {storage("const", join)}),
                                   branch_to_join),
         one_operation_instruction("diamond_memory", "ram", entry + 3U,
                                   operation(PcodeOpcode::store, std::nullopt,
                                             {storage("const", 1U), storage("const", 0x600U, 8U),
                                              storage("const", 0x22U, 4U)},
                                             memory_space("ram"))),
         one_operation_instruction("diamond_memory", "ram", join,
                                   operation(PcodeOpcode::load, load_output,
                                             {storage("const", 1U), storage("const", 0x600U, 8U)},
                                             memory_space("ram"))),
         one_operation_instruction("diamond_memory", "ram", join + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    const auto graph = service.build_function(input);
    ASSERT_TRUE(graph);
    const auto load = std::ranges::find_if((*graph)->operations, [](const auto& item) {
        return item.low_pcode.opcode == PcodeOpcode::load;
    });
    ASSERT_NE(load, (*graph)->operations.end());
    const auto contents = service.resolve_value_at(
        input.function.key, GlobalDfgProgramPoint{load->id, GlobalDfgPointPosition::before},
        GlobalDfgLocation{storage("const", 0x600U, 4U), true, AddressSpaceId{"ram"}});
    ASSERT_TRUE(contents);
    EXPECT_FALSE(contents->has_unresolved_remainder)
        << "reason=" << contents->incomplete_reason << ", alternatives=" << contents->alternatives.size();
    ASSERT_EQ(contents->alternatives.size(), 2U);
    EXPECT_TRUE(std::ranges::all_of(contents->alternatives, [](const auto& alternative) {
        return alternative.certainty == GlobalDfgProofState::may;
    })) << "Each branch-specific STORE is only one member of a complete alternative set.";
    EXPECT_TRUE(std::ranges::any_of(contents->alternatives, [](const auto& alternative) {
        return alternative.value.constant_value == 0x11U && alternative.guard.find("register:144:1") != std::string::npos;
    })) << "guards/values: " << contents->alternatives[0].guard << ", " << contents->alternatives[1].guard;
    EXPECT_TRUE(std::ranges::any_of(contents->alternatives, [](const auto& alternative) {
        return alternative.value.constant_value == 0x22U && alternative.guard.find("register:144:1") != std::string::npos;
    })) << "guards/values: " << contents->alternatives[0].guard << ", " << contents->alternatives[1].guard;

    // Re-run the same merge with a symbolic query location so only the semantic address bindings identify stores.
    auto overlay = std::make_shared<GlobalDfgQueryAnalysisMemoryOverlay>();
    overlay->session_identity = "semantic-region-guarded-diamond";
    overlay->source_target_snapshot_version = service.get_function_inventory_snapshot().target_snapshot_version;
    overlay->epoch = 1U;
    for (const auto& store : (*graph)->operations) {
        if (store.low_pcode.opcode != PcodeOpcode::store || store.low_pcode.inputs.size() < 3U)
            continue;
        const auto access = std::ranges::find_if((*graph)->memory_accesses, [&](const auto& candidate) {
            return candidate.operation == store.id;
        });
        ASSERT_NE(access, (*graph)->memory_accesses.end());
        overlay->ranges_by_access.emplace(
            GlobalDfgMemoryAccessRef{input.function.key, (*graph)->graph_version, access->id},
            GlobalDfgMemoryRegionCoordinate{"object:guarded-diamond", 0x10, 4U, true,
                                            GlobalDfgProofState::must});
    }
    GlobalDfgLocation semantic_query{storage("unique", 0x500U, 4U), true, AddressSpaceId{"ram"}};
    semantic_query.semantic_memory_range = GlobalDfgMemoryRegionCoordinate{
        "object:guarded-diamond", 0x10, 4U, true, GlobalDfgProofState::must};
    GlobalDfgQueryPolicy semantic_policy;
    semantic_policy.expected_graph_version = (*graph)->graph_version;
    semantic_policy.expected_target_snapshot_version = overlay->source_target_snapshot_version;
    semantic_policy.memory_region_overlay = std::move(overlay);
    const auto semantic_contents = service.resolve_value_at(
        input.function.key, GlobalDfgProgramPoint{load->id, GlobalDfgPointPosition::before,
                                                  (*graph)->graph_version},
        semantic_query, semantic_policy);
    ASSERT_TRUE(semantic_contents)
        << (semantic_contents ? std::string{} : semantic_contents.error().message);
    EXPECT_FALSE(semantic_contents->has_unresolved_remainder)
        << "A complete diamond with one exact store on each path must remain complete under semantic addressing.";
    ASSERT_EQ(semantic_contents->alternatives.size(), 2U);
    EXPECT_TRUE(std::ranges::any_of(semantic_contents->alternatives, [](const auto& alternative) {
        return alternative.value.constant_value == 0x11U &&
               alternative.guard.find("register:144:1") != std::string::npos;
    }));
    EXPECT_TRUE(std::ranges::any_of(semantic_contents->alternatives, [](const auto& alternative) {
        return alternative.value.constant_value == 0x22U &&
               alternative.guard.find("register:144:1") != std::string::npos;
    }));
}

/// Verifies an exceptional predecessor retains a possible exact memory write but cannot claim it is the only state.
/// The provider supplies control reachability without a machine-state transfer contract, so the query must expose an
/// explicit Unknown alternative alongside the normal-path constant and remain incomplete.
TEST(GlobalDfgMemory, ExceptionalPredecessorKeepsMemoryStateUnknown) {
    constexpr std::uint64_t entry = 0x4a90U;
    constexpr std::uint64_t memory_address = 0x680U;
    constexpr std::uint32_t written_value = 0x5aU;
    const auto load_output = storage("unique", 0x20U, 4U);
    auto input = function_input(
        "exceptional_memory_state", "ram", entry,
        {one_operation_instruction("exceptional_memory_state", "ram", entry,
                                   operation(PcodeOpcode::store, std::nullopt,
                                             {storage("const", 1U), storage("const", memory_address, 8U),
                                              storage("const", written_value, 4U)},
                                             memory_space("ram"))),
         one_operation_instruction("exceptional_memory_state", "ram", entry + 1U,
                                   operation(PcodeOpcode::int_div, storage("unique", 0x28U, 4U),
                                             {storage("const", 8U, 4U), storage("const", 2U, 4U)})),
         one_operation_instruction("exceptional_memory_state", "ram", entry + 2U,
                                   operation(PcodeOpcode::load, load_output,
                                             {storage("const", 1U), storage("const", memory_address, 8U)},
                                             memory_space("ram"))),
         one_operation_instruction("exceptional_memory_state", "ram", entry + 3U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}),
                                   return_flow())});
    input.explicit_successors.push_back(GlobalDfgControlSuccessor{
        Address{AddressSpaceId{"ram"}, entry + 1U}, Address{AddressSpaceId{"ram"}, entry + 2U},
        GlobalDfgEdgePredicate::unknown, std::nullopt, "unknown(exceptional_completion)",
        GlobalDfgControlTransferKind::exceptional});

    GlobalDataFlowService service;
    const auto graph = service.build_function(input);
    ASSERT_TRUE(graph);
    ASSERT_FALSE((*graph)->cfg_incomplete);
    const auto load = std::ranges::find_if((*graph)->operations, [](const auto& candidate) {
        return candidate.low_pcode.opcode == PcodeOpcode::load;
    });
    ASSERT_NE(load, (*graph)->operations.end());
    const auto result = service.resolve_value_at(
        input.function.key, GlobalDfgProgramPoint{load->id, GlobalDfgPointPosition::before},
        GlobalDfgLocation{storage("const", memory_address, 4U), true, AddressSpaceId{"ram"}});
    ASSERT_TRUE(result);
    EXPECT_TRUE(result->has_unresolved_remainder) << result->incomplete_reason;
    EXPECT_EQ(result->incomplete_reason, "exceptional_control_transfer");
    EXPECT_TRUE(std::ranges::any_of(result->alternatives, [](const auto& alternative) {
        return alternative.value.constant_value == written_value;
    })) << "The normal route's exact STORE remains useful evidence despite the exceptional route.";
    EXPECT_TRUE(std::ranges::any_of(result->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::unknown;
    })) << "The exceptional route must not inherit a complete memory-state claim from its predecessor.";
}

/// Verifies an unknown call after a store prevents the resolver from treating stale memory as unchanged.
/// The exact earlier store remains provenance, but the result carries an explicit unresolved call-effect alternative.
TEST(GlobalDfgMemory, UnknownCallAfterStoreKeepsMemoryRemainder) {
    constexpr std::uint64_t entry = 0x4b00U;
    const auto load_output = storage("unique", 0x20U, 4U);
    auto input = function_input(
        "call_clobbered_memory", "ram", entry,
        {one_operation_instruction("call_clobbered_memory", "ram", entry,
                                   operation(PcodeOpcode::store, std::nullopt,
                                             {storage("const", 1U), storage("const", 0x500U, 8U),
                                              storage("const", 0x42U, 4U)},
                                             memory_space("ram"))),
         one_operation_instruction("call_clobbered_memory", "ram", entry + 1U,
                                   operation(PcodeOpcode::call, std::nullopt,
                                             {storage("const", 0x9900U)}),
                                   FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, 0x9900U},
                                            std::nullopt, true, false}),
         one_operation_instruction("call_clobbered_memory", "ram", entry + 2U,
                                   operation(PcodeOpcode::load, load_output,
                                             {storage("const", 1U), storage("const", 0x500U, 8U)},
                                             memory_space("ram"))),
         one_operation_instruction("call_clobbered_memory", "ram", entry + 3U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    const auto graph = service.build_function(input);
    ASSERT_TRUE(graph);
    const auto load = std::ranges::find_if((*graph)->operations, [](const auto& item) {
        return item.low_pcode.opcode == PcodeOpcode::load;
    });
    ASSERT_NE(load, (*graph)->operations.end());
    const auto contents = service.resolve_value_at(
        input.function.key, GlobalDfgProgramPoint{load->id, GlobalDfgPointPosition::before},
        GlobalDfgLocation{storage("const", 0x500U, 4U), true, AddressSpaceId{"ram"}});
    ASSERT_TRUE(contents);
    EXPECT_TRUE(contents->has_unresolved_remainder);
    EXPECT_EQ(contents->incomplete_reason, "unknown_call_or_memory_history");
    EXPECT_TRUE(std::ranges::any_of(contents->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::unknown;
    }));
}

/// Verifies a later call does not taint a memory query located before that call in the CFG.
/// The resolver's reason must describe the observed entry-state path rather than merely the graph's call inventory.
TEST(GlobalDfgMemory, FutureCallDoesNotRelabelEntryMemoryHistory) {
    constexpr std::uint64_t entry = 0x4b80U;
    const auto load_output = storage("unique", 0x28U, 8U);
    auto input = function_input(
        "future_call_memory", "ram", entry,
        {one_operation_instruction("future_call_memory", "ram", entry,
                                   operation(PcodeOpcode::load, load_output,
                                             {storage("const", 1U), storage("const", 0x550U, 8U)},
                                             memory_space("ram"))),
         one_operation_instruction("future_call_memory", "ram", entry + 1U,
                                   operation(PcodeOpcode::call, std::nullopt,
                                             {storage("const", 0x9950U)}),
                                   FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, 0x9950U},
                                            std::nullopt, true, false}),
         one_operation_instruction("future_call_memory", "ram", entry + 2U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    const auto graph = service.build_function(input);
    ASSERT_TRUE(graph);
    const auto load = std::ranges::find_if((*graph)->operations, [](const auto& item) {
        return item.low_pcode.opcode == PcodeOpcode::load;
    });
    ASSERT_NE(load, (*graph)->operations.end());
    ASSERT_EQ((*graph)->call_boundaries.size(), 1U);
    const auto contents = service.resolve_value_at(
        input.function.key, GlobalDfgProgramPoint{load->id, GlobalDfgPointPosition::before,
                                                  (*graph)->graph_version},
        GlobalDfgLocation{storage("const", 0x550U, 8U), true, AddressSpaceId{"ram"}});
    ASSERT_TRUE(contents);
    EXPECT_TRUE(contents->has_unresolved_remainder);
    EXPECT_EQ(contents->incomplete_reason, "no_dominating_exact_store");
    EXPECT_FALSE(std::ranges::any_of(contents->alternatives, [](const auto& alternative) {
        return alternative.value.detail.find("call memory effect") != std::string::npos;
    })) << "An unreachable future call must not appear as a memory clobber on this pre-call point.";
}

/// Verifies one unresolved dynamic store is not promoted to a must-alias source for an absolute memory query.
/// The unknown result prevents a possible alias from being silently reported as a definite constant.
TEST(GlobalDfgMemory, DynamicStoreAddressRemainsUnknownForAbsoluteRead) {
    constexpr std::uint64_t entry = 0x4c00U;
    const auto address = storage("register", 0x10U, 8U);
    const auto load_output = storage("unique", 0x20U, 4U);
    auto input = function_input(
        "may_alias_memory", "ram", entry,
        {one_operation_instruction("may_alias_memory", "ram", entry,
                                   operation(PcodeOpcode::store, std::nullopt,
                                             {storage("const", 1U), address, storage("const", 0x42U, 4U)},
                                             memory_space("ram"))),
         one_operation_instruction("may_alias_memory", "ram", entry + 1U,
                                   operation(PcodeOpcode::load, load_output,
                                             {storage("const", 1U), storage("const", 0x500U, 8U)},
                                             memory_space("ram"))),
         one_operation_instruction("may_alias_memory", "ram", entry + 2U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    const auto graph = service.build_function(input);
    ASSERT_TRUE(graph);
    const auto load = std::ranges::find_if((*graph)->operations, [](const auto& item) {
        return item.low_pcode.opcode == PcodeOpcode::load;
    });
    ASSERT_NE(load, (*graph)->operations.end());
    const auto contents = service.resolve_value_at(
        input.function.key, GlobalDfgProgramPoint{load->id, GlobalDfgPointPosition::before},
        GlobalDfgLocation{storage("const", 0x500U, 4U), true, AddressSpaceId{"ram"}});
    ASSERT_TRUE(contents);
    EXPECT_TRUE(contents->has_unresolved_remainder);
    EXPECT_EQ(contents->incomplete_reason, "no_dominating_exact_store");
}

/// Verifies a function with unresolved control flow cannot classify an unobserved storage input as definitely unused.
/// The incomplete branch may hide a consumer, so the negative proof must widen to Unknown.
TEST(GlobalDfgLocalGraph, UnknownNeverBecomesProvenNo) {
    constexpr std::uint64_t entry = 0x45f0U;
    const auto indirect_target = storage("register", 0x40U);
    FlowInfo flow;
    flow.kind = FlowKind::indirect_branch;
    flow.has_fallthrough = false;
    flow.terminal = true;
    auto input = function_input(
        "unknown_input_proof", "ram", entry,
        {one_operation_instruction("unknown_input_proof", "ram", entry,
                                   operation(PcodeOpcode::branch_ind, std::nullopt, {indirect_target}), flow)});
    input.cfg_successors_complete = false;
    GlobalDataFlowService service;
    const auto graph = service.build_function(input);
    ASSERT_TRUE(graph);
    const auto summary = service.local_may_read_input(input.function.key, storage("register", 0x18U));
    ASSERT_TRUE(summary);
    EXPECT_EQ(summary->state, GlobalDfgProofState::unknown);
}

/// Verifies the caller's established return-address size maps a callee stack input to the matching pre-call bytes.
/// Without an established profile, the resolver refuses to invent an RSP-relative correspondence.
TEST(GlobalDfgCallBoundary, StackInputUsesOnlyAnEstablishedFrameTransform) {
    constexpr std::uint64_t callee_entry = 0x4700U;
    const auto stack_slot = storage("stack", 0x20U);
    auto callee = function_input(
        "stack_callee", "ram", callee_entry,
        {one_operation_instruction("stack_callee", "ram", callee_entry,
                                   operation(PcodeOpcode::copy, storage("register", 0U),
                                             {storage("stack", 0x28U)})),
         one_operation_instruction("stack_callee", "ram", callee_entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}),
                                   return_flow())});
    GlobalDfgMachineEffectProfile profile;
    profile.id = "fixture_stack_call";
    profile.return_address_size = 8U;
    profile.stack_pointer = storage("register", 0x18U);
    profile.convention_is_established = true;
    auto mapped_caller = function_input(
        "mapped_stack_caller", "ram", 0x4600U,
        {one_operation_instruction("mapped_stack_caller", "ram", 0x4600U,
                                   operation(PcodeOpcode::copy, stack_slot, {storage("const", 0xfeedU)})),
         one_operation_instruction("mapped_stack_caller", "ram", 0x4601U,
                                   operation(PcodeOpcode::call, std::nullopt,
                                             {storage("const", callee_entry)}),
                                   FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, callee_entry},
                                            std::nullopt, true, false}),
         one_operation_instruction("mapped_stack_caller", "ram", 0x4602U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}),
                                   return_flow())}, profile);
    auto unknown_caller = function_input(
        "unknown_stack_caller", "ram", 0x4800U,
        {one_operation_instruction("unknown_stack_caller", "ram", 0x4800U,
                                   operation(PcodeOpcode::call, std::nullopt,
                                             {storage("const", callee_entry)}),
                                   FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, callee_entry},
                                            std::nullopt, true, false}),
         one_operation_instruction("unknown_stack_caller", "ram", 0x4801U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    ASSERT_TRUE(service.build_function(callee));
    const auto mapped_graph = service.build_function(mapped_caller);
    const auto unknown_graph = service.build_function(unknown_caller);
    ASSERT_TRUE(mapped_graph);
    ASSERT_TRUE(unknown_graph);
    const auto mapped = service.resolve_call_input(
        (*mapped_graph)->call_boundaries.front().id, GlobalDfgLocation{storage("stack", 0x28U), false, {}});
    ASSERT_TRUE(mapped);
    ASSERT_FALSE(mapped->has_unresolved_remainder);
    ASSERT_FALSE(mapped->alternatives.empty());
    EXPECT_EQ(mapped->alternatives.front().value.kind, GlobalDfgValueKind::operation_output);
    const auto unknown = service.resolve_call_input(
        (*unknown_graph)->call_boundaries.front().id, GlobalDfgLocation{storage("stack", 0x28U), false, {}});
    ASSERT_TRUE(unknown);
    EXPECT_TRUE(unknown->has_unresolved_remainder);
    EXPECT_EQ(unknown->incomplete_reason, "unknown_stack_frame_transform");
}

/// Verifies Win64 fifth and sixth stack arguments resolve through real SP-relative Low P-code STORE addresses.
/// The callee's corresponding LOAD expressions use entry-SP+0x28/+0x30, while the caller stores at pre-call
/// SP+0x20/+0x28 after accounting for the normal CALL return-address push.
TEST(GlobalDfgCallBoundary, Win64StackArgumentsResolveFromRawStores) {
    constexpr std::uint64_t callee_entry = 0x4710U;
    constexpr std::uint64_t caller_entry = 0x4610U;
    const auto stack_pointer = storage("register", 0x18U, 8U);
    const auto fifth_address = storage("unique", 0x100U, 8U);
    const auto sixth_address = storage("unique", 0x108U, 8U);
    const auto fifth_loaded = storage("unique", 0x110U, 8U);
    const auto sixth_loaded = storage("unique", 0x118U, 8U);
    GlobalDfgMachineEffectProfile profile;
    profile.id = "raw_win64_stack_profile";
    profile.return_address_size = 8U;
    profile.stack_pointer = stack_pointer;
    profile.convention_is_established = true;
    const auto callee = function_input(
        "raw_stack_callee", "ram", callee_entry,
        {one_operation_instruction("raw_stack_callee", "ram", callee_entry,
                                   operation(PcodeOpcode::int_add, fifth_address,
                                             {stack_pointer, storage("const", 0x28U, 8U)})),
         one_operation_instruction("raw_stack_callee", "ram", callee_entry + 1U,
                                   operation(PcodeOpcode::load, fifth_loaded,
                                             {storage("const", 1U, 8U), fifth_address}, memory_space("ram"))),
         one_operation_instruction("raw_stack_callee", "ram", callee_entry + 2U,
                                   operation(PcodeOpcode::int_add, sixth_address,
                                             {stack_pointer, storage("const", 0x30U, 8U)})),
         one_operation_instruction("raw_stack_callee", "ram", callee_entry + 3U,
                                   operation(PcodeOpcode::load, sixth_loaded,
                                             {storage("const", 1U, 8U), sixth_address}, memory_space("ram"))),
         one_operation_instruction("raw_stack_callee", "ram", callee_entry + 4U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    const auto caller = function_input(
        "raw_stack_caller", "ram", caller_entry,
        {one_operation_instruction("raw_stack_caller", "ram", caller_entry,
                                   operation(PcodeOpcode::int_add, fifth_address,
                                             {stack_pointer, storage("const", 0x20U, 8U)})),
         one_operation_instruction("raw_stack_caller", "ram", caller_entry + 1U,
                                   operation(PcodeOpcode::store, std::nullopt,
                                             {storage("const", 1U, 8U), fifth_address,
                                              storage("const", 0x5555U, 8U)},
                                             memory_space("ram"))),
         one_operation_instruction("raw_stack_caller", "ram", caller_entry + 2U,
                                   operation(PcodeOpcode::int_add, sixth_address,
                                             {stack_pointer, storage("const", 0x28U, 8U)})),
         one_operation_instruction("raw_stack_caller", "ram", caller_entry + 3U,
                                   operation(PcodeOpcode::store, std::nullopt,
                                             {storage("const", 1U, 8U), sixth_address,
                                              storage("const", 0x6666U, 8U)},
                                             memory_space("ram"))),
         one_operation_instruction("raw_stack_caller", "ram", caller_entry + 4U,
                                   operation(PcodeOpcode::call, std::nullopt,
                                             {storage("const", callee_entry)}),
                                   FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, callee_entry},
                                            std::nullopt, true, false}),
         one_operation_instruction("raw_stack_caller", "ram", caller_entry + 5U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())},
        profile);
    GlobalDataFlowService service;
    ASSERT_TRUE(service.build_function(callee));
    const auto caller_graph = service.build_function(caller);
    ASSERT_TRUE(caller_graph);
    const auto call = find_direct_call(**caller_graph, callee_entry);
    ASSERT_NE(call, nullptr);

    const auto fifth = service.resolve_call_input(call->id,
                                                  GlobalDfgLocation{storage("stack", 0x28U, 8U), false, {}});
    ASSERT_TRUE(fifth);
    ASSERT_FALSE(fifth->has_unresolved_remainder);
    ASSERT_EQ(fifth->alternatives.size(), 1U);
    EXPECT_EQ(fifth->alternatives.front().value.constant_value, 0x5555U);
    const auto sixth = service.resolve_call_input(call->id,
                                                  GlobalDfgLocation{storage("stack", 0x30U, 8U), false, {}});
    ASSERT_TRUE(sixth);
    ASSERT_FALSE(sixth->has_unresolved_remainder);
    ASSERT_EQ(sixth->alternatives.size(), 1U);
    EXPECT_EQ(sixth->alternatives.front().value.constant_value, 0x6666U);
}

/// Verifies a demand-driven global-memory input query resolves an exact caller STORE across a call boundary.
/// Unlike stack-slot mapping, the global address needs no call-frame transform; an unwritten address remains Unknown.
TEST(GlobalDfgCallBoundary, GlobalMemoryInputResolvesFromCallerStore) {
    constexpr std::uint64_t caller_entry = 0x46f0U;
    constexpr std::uint64_t callee_entry = 0x4700U;
    const auto global_address = storage("const", 0x500U, 8U);
    const auto requested_contents = GlobalDfgLocation{storage("const", 0x500U, 4U), true,
                                                       AddressSpaceId{"ram"}};
    const auto loaded_global = storage("unique", 0x20U, 4U);

    // The callee's ordinary LOAD proves which global address its body consumes, while its call-boundary query
    // asks the service to resolve those memory bytes in the caller's pre-call state.
    auto callee = function_input(
        "global_memory_input_callee", "ram", callee_entry,
        {one_operation_instruction("global_memory_input_callee", "ram", callee_entry,
                                   operation(PcodeOpcode::load, loaded_global,
                                             {storage("const", 1U), global_address}, memory_space("ram"))),
         one_operation_instruction("global_memory_input_callee", "ram", callee_entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    auto caller = function_input(
        "global_memory_input_caller", "ram", caller_entry,
        {one_operation_instruction("global_memory_input_caller", "ram", caller_entry,
                                   operation(PcodeOpcode::store, std::nullopt,
                                             {storage("const", 1U), global_address,
                                              storage("const", 0x1234U, 4U)},
                                             memory_space("ram"))),
         one_operation_instruction("global_memory_input_caller", "ram", caller_entry + 1U,
                                   operation(PcodeOpcode::call, std::nullopt,
                                             {storage("const", callee_entry)}),
                                   FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, callee_entry},
                                            std::nullopt, true, false}),
         one_operation_instruction("global_memory_input_caller", "ram", caller_entry + 2U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});

    GlobalDataFlowService service;
    ASSERT_TRUE(service.build_function(callee));
    const auto caller_graph = service.build_function(caller);
    ASSERT_TRUE(caller_graph);
    const auto* call = find_direct_call(**caller_graph, callee_entry);
    ASSERT_NE(call, nullptr);

    const auto resolved = service.resolve_call_input(call->id, requested_contents);
    ASSERT_TRUE(resolved);
    EXPECT_FALSE(resolved->has_unresolved_remainder) << resolved->incomplete_reason;
    ASSERT_EQ(resolved->alternatives.size(), 1U);
    EXPECT_EQ(resolved->alternatives.front().value.kind, GlobalDfgValueKind::constant);
    EXPECT_EQ(resolved->alternatives.front().value.constant_value, 0x1234U);
    const auto store = std::ranges::find_if((*caller_graph)->operations, [](const auto& candidate) {
        return candidate.low_pcode.opcode == PcodeOpcode::store;
    });
    ASSERT_NE(store, (*caller_graph)->operations.end());
    EXPECT_TRUE(std::ranges::any_of(resolved->alternatives.front().provenance, [&](const auto& reference) {
        return reference.function == caller.function.key && reference.is_operation && reference.id == store->id;
    })) << "The resolved global contents must retain the caller STORE that supplies them";

    const auto unwritten_address = GlobalDfgLocation{storage("const", 0x600U, 4U), true,
                                                      AddressSpaceId{"ram"}};
    const auto unresolved = service.resolve_call_input(call->id, unwritten_address);
    ASSERT_TRUE(unresolved);
    EXPECT_TRUE(unresolved->has_unresolved_remainder);
    EXPECT_TRUE(std::ranges::any_of(unresolved->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::unknown;
    })) << "An unobserved global value must not be invented as a concrete entry value";
}

/// Verifies real memory-based stack forwarding composes a local frame adjustment with a LOAD-to-STORE copy.
/// The callee argument maps to entry-SP+0, matching a STORE at adjusted-SP+0x20 after a 0x20-byte allocation.
TEST(GlobalDfgCallBoundary, StackFrameAdjustmentWithRawLoadStoreCopy) {
    constexpr std::uint64_t callee_entry = 0x4730U;
    constexpr std::uint64_t caller_entry = 0x4720U;
    const auto stack_pointer = storage("register", 0x18U, 8U);
    const auto incoming_address = storage("unique", 0x120U, 8U);
    const auto outgoing_address = storage("unique", 0x128U, 8U);
    const auto loaded = storage("unique", 0x130U, 8U);
    GlobalDfgMachineEffectProfile profile;
    profile.id = "raw_adjusted_stack_profile";
    profile.return_address_size = 8U;
    profile.stack_pointer = stack_pointer;
    profile.convention_is_established = true;
    const auto callee = function_input(
        "raw_forwarded_callee", "ram", callee_entry,
        {one_operation_instruction("raw_forwarded_callee", "ram", callee_entry,
                                   operation(PcodeOpcode::copy, storage("register", 0U, 8U),
                                             {storage("stack", 0x28U, 8U)})),
         one_operation_instruction("raw_forwarded_callee", "ram", callee_entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    const auto caller = function_input(
        "raw_forwarding_caller", "ram", caller_entry,
        {one_operation_instruction("raw_forwarding_caller", "ram", caller_entry,
                                   operation(PcodeOpcode::int_sub, stack_pointer,
                                             {stack_pointer, storage("const", 0x20U, 8U)})),
         one_operation_instruction("raw_forwarding_caller", "ram", caller_entry + 1U,
                                   operation(PcodeOpcode::int_add, incoming_address,
                                             {stack_pointer, storage("const", 0x48U, 8U)})),
         one_operation_instruction("raw_forwarding_caller", "ram", caller_entry + 2U,
                                   operation(PcodeOpcode::load, loaded,
                                             {storage("const", 1U, 8U), incoming_address}, memory_space("ram"))),
         one_operation_instruction("raw_forwarding_caller", "ram", caller_entry + 3U,
                                   operation(PcodeOpcode::int_add, outgoing_address,
                                             {stack_pointer, storage("const", 0x20U, 8U)})),
         one_operation_instruction("raw_forwarding_caller", "ram", caller_entry + 4U,
                                   operation(PcodeOpcode::store, std::nullopt,
                                             {storage("const", 1U, 8U), outgoing_address, loaded},
                                             memory_space("ram"))),
         one_operation_instruction("raw_forwarding_caller", "ram", caller_entry + 5U,
                                   operation(PcodeOpcode::call, std::nullopt,
                                             {storage("const", callee_entry)}),
                                   FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, callee_entry},
                                            std::nullopt, true, false}),
         one_operation_instruction("raw_forwarding_caller", "ram", caller_entry + 6U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())},
        profile);
    GlobalDataFlowService service;
    ASSERT_TRUE(service.build_function(callee));
    const auto graph = service.build_function(caller);
    ASSERT_TRUE(graph);
    const auto call = find_direct_call(**graph, callee_entry);
    ASSERT_NE(call, nullptr);
    const auto forwarded = service.resolve_call_input(
        call->id, GlobalDfgLocation{storage("stack", 0x28U, 8U), false, {}});
    ASSERT_TRUE(forwarded);
    ASSERT_FALSE(forwarded->has_unresolved_remainder);
    ASSERT_EQ(forwarded->alternatives.size(), 1U);
    EXPECT_EQ(forwarded->alternatives.front().value.kind, GlobalDfgValueKind::operation_output);
    ASSERT_TRUE(forwarded->alternatives.front().value.value_id);
    const auto source = std::ranges::find((*graph)->values, *forwarded->alternatives.front().value.value_id,
                                          &GlobalDfgValue::id);
    ASSERT_NE(source, (*graph)->values.end());
    ASSERT_TRUE(source->defining_operation);
    const auto defining_operation = std::ranges::find((*graph)->operations, *source->defining_operation,
                                                       &GlobalDfgOperation::id);
    ASSERT_NE(defining_operation, (*graph)->operations.end());
    EXPECT_EQ(defining_operation->low_pcode.opcode, PcodeOpcode::load);
}

/// Verifies an SP-relative local-frame STORE cannot be mistaken for a positive incoming argument slot.
/// The known negative displacement is disjoint from the requested fifth argument, so it contributes no constant.
TEST(GlobalDfgCallBoundary, NegativeLocalFrameStoreDoesNotAliasStackArgument) {
    constexpr std::uint64_t callee_entry = 0x4750U;
    constexpr std::uint64_t caller_entry = 0x4740U;
    const auto stack_pointer = storage("register", 0x18U, 8U);
    const auto local_address = storage("unique", 0x140U, 8U);
    GlobalDfgMachineEffectProfile profile;
    profile.id = "negative_local_stack_profile";
    profile.return_address_size = 8U;
    profile.stack_pointer = stack_pointer;
    profile.convention_is_established = true;
    const auto callee = function_input(
        "negative_local_callee", "ram", callee_entry,
        {one_operation_instruction("negative_local_callee", "ram", callee_entry,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    const auto caller = function_input(
        "negative_local_caller", "ram", caller_entry,
        {one_operation_instruction("negative_local_caller", "ram", caller_entry,
                                   operation(PcodeOpcode::int_sub, local_address,
                                             {stack_pointer, storage("const", 8U, 8U)})),
         one_operation_instruction("negative_local_caller", "ram", caller_entry + 1U,
                                   operation(PcodeOpcode::store, std::nullopt,
                                             {storage("const", 1U, 8U), local_address,
                                              storage("const", 0xdeadU, 8U)}, memory_space("ram"))),
         one_operation_instruction("negative_local_caller", "ram", caller_entry + 2U,
                                   operation(PcodeOpcode::call, std::nullopt, {storage("const", callee_entry)}),
                                   FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, callee_entry},
                                            std::nullopt, true, false}),
         one_operation_instruction("negative_local_caller", "ram", caller_entry + 3U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())},
        profile);
    GlobalDataFlowService service;
    ASSERT_TRUE(service.build_function(callee));
    const auto graph = service.build_function(caller);
    ASSERT_TRUE(graph);
    const auto call = find_direct_call(**graph, callee_entry);
    ASSERT_NE(call, nullptr);
    const auto input = service.resolve_call_input(
        call->id, GlobalDfgLocation{storage("stack", 0x28U, 8U), false, {}});
    ASSERT_TRUE(input);
    EXPECT_TRUE(input->has_unresolved_remainder);
    EXPECT_FALSE(std::ranges::any_of(input->alternatives, [](const auto& alternative) {
        return alternative.value.constant_value == std::optional<std::uint64_t>{0xdeadU};
    }));
}

/// Verifies an overlapping but non-identical stack STORE remains unresolved instead of returning a whole value.
/// The byte-range mismatch is explicit so the resolver cannot silently treat a partial slot as a full argument.
TEST(GlobalDfgCallBoundary, OverlappingRawStackStoreRemainsPartial) {
    constexpr std::uint64_t callee_entry = 0x4770U;
    constexpr std::uint64_t caller_entry = 0x4760U;
    const auto stack_pointer = storage("register", 0x18U, 8U);
    const auto address = storage("unique", 0x150U, 8U);
    GlobalDfgMachineEffectProfile profile;
    profile.id = "overlap_stack_profile";
    profile.return_address_size = 8U;
    profile.stack_pointer = stack_pointer;
    profile.convention_is_established = true;
    const auto callee = function_input(
        "overlap_stack_callee", "ram", callee_entry,
        {one_operation_instruction("overlap_stack_callee", "ram", callee_entry,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    const auto caller = function_input(
        "overlap_stack_caller", "ram", caller_entry,
        {one_operation_instruction("overlap_stack_caller", "ram", caller_entry,
                                   operation(PcodeOpcode::int_add, address,
                                             {stack_pointer, storage("const", 0x20U, 8U)})),
         one_operation_instruction("overlap_stack_caller", "ram", caller_entry + 1U,
                                   operation(PcodeOpcode::store, std::nullopt,
                                             {storage("const", 1U, 8U), address,
                                              storage("const", 0xfaceU, 8U)}, memory_space("ram"))),
         one_operation_instruction("overlap_stack_caller", "ram", caller_entry + 2U,
                                   operation(PcodeOpcode::call, std::nullopt, {storage("const", callee_entry)}),
                                   FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, callee_entry},
                                            std::nullopt, true, false}),
         one_operation_instruction("overlap_stack_caller", "ram", caller_entry + 3U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())},
        profile);
    GlobalDataFlowService service;
    ASSERT_TRUE(service.build_function(callee));
    const auto graph = service.build_function(caller);
    ASSERT_TRUE(graph);
    const auto call = find_direct_call(**graph, callee_entry);
    ASSERT_NE(call, nullptr);
    const auto input = service.resolve_call_input(
        call->id, GlobalDfgLocation{storage("stack", 0x28U, 4U), false, {}});
    ASSERT_TRUE(input);
    EXPECT_TRUE(input->has_unresolved_remainder);
    EXPECT_FALSE(std::ranges::any_of(input->alternatives, [](const auto& alternative) {
        return alternative.value.constant_value == std::optional<std::uint64_t>{0xfaceU};
    }));
}

/// Verifies a constant stack-pointer adjustment participates in caller-to-callee slot translation.
/// A 0x20-byte frame allocation moves the caller SP down, so callee entry offset 0x28 maps to caller entry offset 0.
TEST(GlobalDfgCallBoundary, StackFrameAdjustment) {
    constexpr std::uint64_t callee_entry = 0x4820U;
    constexpr std::uint64_t caller_entry = 0x4810U;
    const auto stack_pointer = storage("register", 0x20U);
    GlobalDfgMachineEffectProfile profile;
    profile.id = "adjusted_stack_profile";
    profile.return_address_size = 8U;
    profile.stack_pointer = stack_pointer;
    profile.convention_is_established = true;
    const auto callee = function_input(
        "adjusted_stack_callee", "ram", callee_entry,
        {one_operation_instruction("adjusted_stack_callee", "ram", callee_entry,
                                   operation(PcodeOpcode::copy, storage("register", 0U),
                                             {storage("stack", 0x28U)})),
         one_operation_instruction("adjusted_stack_callee", "ram", callee_entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    const auto caller = function_input(
        "adjusted_stack_caller", "ram", caller_entry,
        {one_operation_instruction("adjusted_stack_caller", "ram", caller_entry,
                                   operation(PcodeOpcode::int_sub, stack_pointer,
                                             {stack_pointer, storage("const", 0x20U)})),
         one_operation_instruction("adjusted_stack_caller", "ram", caller_entry + 1U,
                                   operation(PcodeOpcode::copy, storage("stack", 0U),
                                             {storage("const", 0xcafeU)})),
         one_operation_instruction("adjusted_stack_caller", "ram", caller_entry + 2U,
                                   operation(PcodeOpcode::call, std::nullopt,
                                             {storage("const", callee_entry)}),
                                   FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, callee_entry},
                                            std::nullopt, true, false}),
         one_operation_instruction("adjusted_stack_caller", "ram", caller_entry + 3U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())}, profile);
    GlobalDataFlowService service;
    ASSERT_TRUE(service.build_function(callee));
    const auto graph = service.build_function(caller);
    ASSERT_TRUE(graph);
    const auto call = find_direct_call(**graph, callee_entry);
    ASSERT_NE(call, nullptr);
    const auto mapped = service.resolve_call_input(call->id, GlobalDfgLocation{storage("stack", 0x28U), false, {}});
    ASSERT_TRUE(mapped);
    ASSERT_FALSE(mapped->has_unresolved_remainder);
    ASSERT_EQ(mapped->alternatives.size(), 1U);
    ASSERT_EQ(mapped->alternatives.front().value.kind, GlobalDfgValueKind::operation_output);
    ASSERT_TRUE(mapped->alternatives.front().value.value_id);
    const auto value = std::ranges::find((*graph)->values, *mapped->alternatives.front().value.value_id,
                                         &GlobalDfgValue::id);
    ASSERT_NE(value, (*graph)->values.end());
    ASSERT_TRUE(value->defining_operation);
    const auto store = std::ranges::find((*graph)->operations, *value->defining_operation,
                                         &GlobalDfgOperation::id);
    ASSERT_NE(store, (*graph)->operations.end());
    EXPECT_EQ(store->low_pcode.inputs.front().offset, 0xcafeU);
}

/// Verifies a dynamically sourced stack pointer prevents the resolver from inventing a concrete argument address.
/// The established ABI profile alone is insufficient when the Low P-code SP value no longer has a constant frame map.
TEST(GlobalDfgCallBoundary, StackUnknownSP) {
    constexpr std::uint64_t callee_entry = 0x48a0U;
    constexpr std::uint64_t caller_entry = 0x4890U;
    const auto stack_pointer = storage("register", 0x20U);
    const auto dynamic_pointer = storage("register", 0x28U);
    GlobalDfgMachineEffectProfile profile;
    profile.id = "dynamic_stack_profile";
    profile.return_address_size = 8U;
    profile.stack_pointer = stack_pointer;
    profile.convention_is_established = true;
    const auto callee = function_input(
        "dynamic_stack_callee", "ram", callee_entry,
        {one_operation_instruction("dynamic_stack_callee", "ram", callee_entry,
                                   operation(PcodeOpcode::copy, storage("register", 0U),
                                             {storage("stack", 0x28U)})),
         one_operation_instruction("dynamic_stack_callee", "ram", callee_entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    const auto caller = function_input(
        "dynamic_stack_caller", "ram", caller_entry,
        {one_operation_instruction("dynamic_stack_caller", "ram", caller_entry,
                                   operation(PcodeOpcode::copy, stack_pointer, {dynamic_pointer})),
         one_operation_instruction("dynamic_stack_caller", "ram", caller_entry + 1U,
                                   operation(PcodeOpcode::call, std::nullopt, {storage("const", callee_entry)}),
                                   FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, callee_entry},
                                            std::nullopt, true, false}),
         one_operation_instruction("dynamic_stack_caller", "ram", caller_entry + 2U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())}, profile);
    GlobalDataFlowService service;
    ASSERT_TRUE(service.build_function(callee));
    const auto graph = service.build_function(caller);
    ASSERT_TRUE(graph);
    const auto call = find_direct_call(**graph, callee_entry);
    ASSERT_NE(call, nullptr);
    const auto mapped = service.resolve_call_input(call->id, GlobalDfgLocation{storage("stack", 0x28U), false, {}});
    ASSERT_TRUE(mapped);
    EXPECT_TRUE(mapped->has_unresolved_remainder);
    EXPECT_EQ(mapped->incomplete_reason, "unknown_stack_pointer_transform");
}

/// Verifies an incoming stack slot is not assumed to become the outgoing slot of a nested call automatically.
/// Function B does not copy A's incoming bytes to B's own outgoing argument area, so C receives only B's symbolic
/// local stack state rather than A's unrelated concrete store.
TEST(GlobalDfgCallBoundary, StackTransitNotAutomatic) {
    constexpr std::uint64_t a_entry = 0x4850U;
    constexpr std::uint64_t b_entry = 0x4860U;
    constexpr std::uint64_t c_entry = 0x4870U;
    GlobalDfgMachineEffectProfile profile;
    profile.id = "nested_stack_call_profile";
    profile.return_address_size = 8U;
    profile.stack_pointer = storage("register", 0x20U);
    profile.convention_is_established = true;
    const auto c = function_input(
        "stack_transit_c", "ram", c_entry,
        {one_operation_instruction("stack_transit_c", "ram", c_entry,
                                   operation(PcodeOpcode::copy, storage("register", 0U),
                                             {storage("stack", 0x28U)})),
         one_operation_instruction("stack_transit_c", "ram", c_entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    const auto b = function_input(
        "stack_transit_b", "ram", b_entry,
        {one_operation_instruction("stack_transit_b", "ram", b_entry,
                                   operation(PcodeOpcode::call, std::nullopt, {storage("const", c_entry)}),
                                   FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, c_entry}, std::nullopt,
                                            true, false}),
         one_operation_instruction("stack_transit_b", "ram", b_entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())}, profile);
    const auto a = function_input(
        "stack_transit_a", "ram", a_entry,
        {one_operation_instruction("stack_transit_a", "ram", a_entry,
                                   operation(PcodeOpcode::copy, storage("stack", 0x20U),
                                             {storage("const", 0xfeedU)})),
         one_operation_instruction("stack_transit_a", "ram", a_entry + 1U,
                                   operation(PcodeOpcode::call, std::nullopt, {storage("const", b_entry)}),
                                   FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, b_entry}, std::nullopt,
                                            true, false}),
         one_operation_instruction("stack_transit_a", "ram", a_entry + 2U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())}, profile);
    GlobalDataFlowService service;
    ASSERT_TRUE(service.build_function(c));
    const auto b_graph = service.build_function(b);
    ASSERT_TRUE(b_graph);
    ASSERT_TRUE(service.build_function(a));
    const auto b_to_c = find_direct_call(**b_graph, c_entry);
    ASSERT_NE(b_to_c, nullptr);
    const auto input = service.resolve_call_input(b_to_c->id, GlobalDfgLocation{storage("stack", 0x28U), false, {}});
    ASSERT_TRUE(input);
    ASSERT_EQ(input->alternatives.size(), 1U);
    EXPECT_EQ(input->alternatives.front().value.kind, GlobalDfgValueKind::local_entry);
    ASSERT_TRUE(input->alternatives.front().value.function);
    EXPECT_EQ(*input->alternatives.front().value.function, b.function.key);
    EXPECT_FALSE(input->alternatives.front().value.constant_value.has_value());
}

/// Verifies an out-of-body tail branch maps the callee stack without inventing another pushed return address.
/// The caller deliberately stores different constants at both candidate offsets to make the mapping observable.
TEST(GlobalDfgCallBoundary, TailcallDoesNotPushAnotherReturnAddress) {
    constexpr std::uint64_t entry = 0x4a40U;
    constexpr std::uint64_t target = 0x9a00U;
    GlobalDfgMachineEffectProfile profile;
    profile.id = "fixture-tail-profile";
    profile.return_address_size = 8U;
    profile.stack_pointer = storage("register", 0x20U);
    profile.convention_is_established = true;
    auto input = function_input(
        "tail_stack_mapping", "ram", entry,
        {one_operation_instruction("tail_stack_mapping", "ram", entry,
                                   operation(PcodeOpcode::copy, storage("stack", 0x20U),
                                             {storage("const", 0x1111U)})),
         one_operation_instruction("tail_stack_mapping", "ram", entry + 1U,
                                   operation(PcodeOpcode::copy, storage("stack", 0x28U),
                                             {storage("const", 0x2222U)})),
         one_operation_instruction("tail_stack_mapping", "ram", entry + 2U,
                                   operation(PcodeOpcode::branch, std::nullopt, {storage("const", target)}),
                                   branch_flow("ram", target))},
        profile);
    GlobalDataFlowService service;
    const auto graph = service.build_function(input);
    ASSERT_TRUE(graph);
    ASSERT_EQ((*graph)->call_boundaries.size(), 1U);
    const auto& tail = (*graph)->call_boundaries.front();
    ASSERT_EQ(tail.kind, GlobalDfgCallKind::tail);
    const auto mapped = service.resolve_call_input(tail.id,
                                                   GlobalDfgLocation{storage("stack", 0x28U), false, {}});
    ASSERT_TRUE(mapped);
    ASSERT_FALSE(mapped->has_unresolved_remainder);
    ASSERT_EQ(mapped->alternatives.size(), 1U);
    ASSERT_EQ(mapped->alternatives.front().value.kind, GlobalDfgValueKind::operation_output);
    ASSERT_TRUE(mapped->alternatives.front().value.value_id);
    const auto definition = std::ranges::find((*graph)->values, *mapped->alternatives.front().value.value_id,
                                              &GlobalDfgValue::id);
    ASSERT_NE(definition, (*graph)->values.end());
    ASSERT_TRUE(definition->defining_operation);
    const auto write = std::ranges::find((*graph)->operations, *definition->defining_operation,
                                         &GlobalDfgOperation::id);
    ASSERT_NE(write, (*graph)->operations.end());
    ASSERT_FALSE(write->low_pcode.inputs.empty());
    EXPECT_EQ(write->low_pcode.inputs.front().offset, 0x2222U);
}

/// Verifies an out-of-function direct BRANCH is a complete local tail exit with a query-time callee boundary.
/// The local graph ends at the transfer even when the destination function graph has not yet been installed.
TEST(GlobalDfgCallBoundary, ExternalBranchIsACompleteTailTransfer) {
    FlowInfo tail_flow;
    tail_flow.kind = FlowKind::branch;
    tail_flow.target = Address{AddressSpaceId{"ram"}, 0xf000U};
    tail_flow.has_fallthrough = false;
    tail_flow.terminal = true;
    auto input = function_input(
        "tail_transfer", "ram", 0x4900U,
        {one_operation_instruction("tail_transfer", "ram", 0x4900U,
                                   operation(PcodeOpcode::branch, std::nullopt,
                                             {storage("const", 0xf000U)}),
                                   tail_flow)});
    GlobalDataFlowService service;
    const auto built = service.build_function(input);
    ASSERT_TRUE(built);
    ASSERT_EQ((*built)->call_boundaries.size(), 1U);
    EXPECT_EQ((*built)->call_boundaries.front().kind, GlobalDfgCallKind::tail);
    EXPECT_FALSE((*built)->cfg_incomplete);
    EXPECT_TRUE(std::ranges::any_of((*built)->cfg_edges, [](const auto& edge) {
        return !edge.destination;
    }));
}

/// Verifies a type-free tag comparison can be linked to a field load guarded on the same raw object base.
/// The result records evidence only and never mutates the canonical graph with a C++ class or inheritance claim.
TEST(GlobalDfgDiscriminator, LocalTagGuardProducesMachineEvidence) {
    constexpr std::uint64_t entry = 0x4d00U;
    const auto base = storage("register", 0x08U);
    const auto tag_address = storage("unique", 0x20U);
    const auto tag = storage("unique", 0x28U, 4U);
    const auto condition = storage("register", 0x90U, 1U);
    const auto field_address = storage("unique", 0x38U);
    const auto field = storage("unique", 0x40U, 4U);
    auto input = function_input(
        "tagged_object", "ram", entry,
        {one_operation_instruction("tagged_object", "ram", entry,
                                   operation(PcodeOpcode::int_add, tag_address,
                                             {base, storage("const", 4U)})),
         one_operation_instruction("tagged_object", "ram", entry + 1U,
                                   operation(PcodeOpcode::load, tag,
                                             {storage("const", 1U), tag_address}, memory_space("ram"))),
         one_operation_instruction("tagged_object", "ram", entry + 2U,
                                   operation(PcodeOpcode::int_equal, condition,
                                             {tag, storage("const", 1U, 4U)})),
         one_operation_instruction("tagged_object", "ram", entry + 3U,
                                   operation(PcodeOpcode::cbranch, std::nullopt,
                                             {storage("const", entry + 5U), condition}),
                                   conditional_flow("ram", entry + 5U)),
         one_operation_instruction("tagged_object", "ram", entry + 4U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}),
                                   return_flow()),
         one_operation_instruction("tagged_object", "ram", entry + 5U,
                                   operation(PcodeOpcode::int_add, field_address,
                                             {base, storage("const", 0x30U)})),
         one_operation_instruction("tagged_object", "ram", entry + 6U,
                                   operation(PcodeOpcode::load, field,
                                             {storage("const", 1U), field_address}, memory_space("ram"))),
         one_operation_instruction("tagged_object", "ram", entry + 7U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    const auto built = service.build_function(input);
    ASSERT_TRUE(built);
    const auto evidence = service.analyze_discriminator(
        GlobalDfgObjectFamilyCandidate{input.function.key, base, 0x30, 0x34});
    ASSERT_FALSE(evidence.incomplete);
    std::string graph_facts;
    for (const auto& access : (*built)->memory_accesses) {
        graph_facts += "\naccess M" + std::to_string(access.id) + " offset=" +
                       (access.normalized_offset ? std::to_string(*access.normalized_offset) : "unknown") +
                       " base=" + (access.normalized_base ? report::storage_text(*access.normalized_base) : "unknown");
        const auto operation = std::ranges::find((*built)->operations, access.operation, &GlobalDfgOperation::id);
        if (operation != (*built)->operations.end()) {
            const auto guard = (*built)->operation_guards.find(operation->id);
            graph_facts += " guard=" + (guard == (*built)->operation_guards.end() ? "missing" : guard->second.expression);
        }
    }
    ASSERT_EQ(evidence.evidence.size(), 1U) << graph_facts;
    EXPECT_TRUE(evidence.evidence.front().same_object_proven);
    EXPECT_FALSE(evidence.evidence.front().contextual);
    EXPECT_EQ(evidence.evidence.front().discriminator_value, 1U);
    EXPECT_EQ(evidence.evidence.front().discriminator_offset, 4);
    EXPECT_EQ(evidence.evidence.front().field_access, (*built)->memory_accesses.back().id);
}

/// Verifies the discriminator solver rejects a field route whose exact same-LOAD predicates have no common value.
/// The four paths exercise equality, mixed signed/unsigned ranges, contradictory masks, and a constant outside the
/// exact mask's value domain; each route is statically present in CFG but impossible for its unchanged SSA value.
TEST(GlobalDfgDiscriminator, ImpossibleSameEpochPredicateRoutesProduceNoVariantEvidence) {
    telemetry::SpanCaptureScope spans;
    constexpr std::uint64_t first_entry = 0x4d80U;
    constexpr std::uint64_t second_entry = 0x4e00U;
    constexpr std::uint64_t third_entry = 0x4e40U;
    constexpr std::uint64_t fourth_entry = 0x4e80U;

    /// Builds a two-branch field reader whose positive branch sequence is contradictory for the selected case.
    /// @param name Stable local function name used to derive function and instruction identities.
    /// @param entry Function entry that keeps each case's Low P-code identities disjoint.
    /// @param first_comparison First comparison opcode evaluated against the discriminator.
    /// @param first_constant Raw right-hand constant for the first comparison.
    /// @param second_comparison Second comparison opcode evaluated against the same discriminator expression.
    /// @param second_constant Raw right-hand constant for the second comparison.
    /// @param masked True when both comparisons consume the composed `(tag & 0x0f) & 0x0c` expression.
    /// @return Machine-only function input with the payload read after both taken edges.
    /// @pre Both branch predicates use four-byte values and the branch target blocks are distinct.
    /// @post The same loaded discriminator SSA value supplies both predicates, so a proved contradiction is epoch-safe.
    const auto make_fixture = [&](std::string name, std::uint64_t entry, PcodeOpcode first_comparison,
                                  std::uint64_t first_constant, PcodeOpcode second_comparison,
                                  std::uint64_t second_constant, bool masked) {
        const auto object = storage("register", 0x08U, 8U);
        const auto tag_address = storage("unique", entry + 0x100U, 8U);
        const auto tag = storage("unique", entry + 0x108U, 4U);
        const auto first_mask = storage("unique", entry + 0x10cU, 4U);
        const auto compared_tag = storage("unique", entry + 0x110U, 4U);
        const auto first_condition = storage("unique", entry + 0x118U, 1U);
        const auto second_condition = storage("unique", entry + 0x119U, 1U);
        const auto field_address = storage("unique", entry + 0x120U, 8U);
        const auto field_value = storage("unique", entry + 0x128U, 4U);
        const auto predicate_value = masked ? compared_tag : tag;
        std::vector<recode::core::PcodeOp> entry_operations{
            operation(PcodeOpcode::int_add, tag_address, {object, storage("const", 4U, 8U)}),
            operation(PcodeOpcode::load, tag, {storage("const", 1U, 8U), tag_address}, memory_space("ram"))};
        if (masked) {
            entry_operations.push_back(operation(PcodeOpcode::int_and, first_mask,
                                                {tag, storage("const", 0x0fU, 4U)}));
            entry_operations.push_back(operation(PcodeOpcode::int_and, compared_tag,
                                                {first_mask, storage("const", 0x0cU, 4U)}));
        }
        entry_operations.push_back(operation(first_comparison, first_condition,
                                             {predicate_value, storage("const", first_constant, 4U)}));
        entry_operations.push_back(operation(PcodeOpcode::cbranch, std::nullopt,
                                             {storage("const", entry + 4U, 8U), first_condition}));
        const auto second_block = instruction(name, Address{AddressSpaceId{"ram"}, entry + 4U}, {
            operation(second_comparison, second_condition,
                      {predicate_value, storage("const", second_constant, 4U)}),
            operation(PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", entry + 8U, 8U), second_condition}),
        }, conditional_flow("ram", entry + 8U));
        return function_input(name, "ram", entry, {
            instruction(name, Address{AddressSpaceId{"ram"}, entry}, std::move(entry_operations),
                        conditional_flow("ram", entry + 4U)),
            one_operation_instruction(name, "ram", entry + 1U,
                operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
            second_block,
            one_operation_instruction(name, "ram", entry + 5U,
                operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
            instruction(name, Address{AddressSpaceId{"ram"}, entry + 8U}, {
                operation(PcodeOpcode::int_add, field_address, {object, storage("const", 0x30U, 8U)}),
                operation(PcodeOpcode::load, field_value,
                          {storage("const", 1U, 8U), field_address}, memory_space("ram")),
                operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
            }, return_flow()),
        });
    };

    const std::array cases{
        make_fixture("same_epoch_equalities", first_entry, PcodeOpcode::int_equal, 1U,
                     PcodeOpcode::int_equal, 2U, false),
        make_fixture("same_epoch_signed_unsigned_ranges", second_entry, PcodeOpcode::int_sless, 0U,
                     PcodeOpcode::int_less, 5U, false),
        make_fixture("same_epoch_masked_equalities", third_entry, PcodeOpcode::int_equal, 8U,
                     PcodeOpcode::int_equal, 4U, true),
        make_fixture("same_epoch_mask_has_no_matching_value", fourth_entry, PcodeOpcode::int_equal, 1U,
                     PcodeOpcode::int_equal, 1U, true),
    };
    const std::array<std::string_view, 4U> case_names{
        "same_epoch_equalities", "same_epoch_signed_unsigned_ranges", "same_epoch_masked_equalities",
        "same_epoch_mask_has_no_matching_value"};
    for (std::size_t index = 0U; index < cases.size(); ++index) {
        GlobalDataFlowService service;
        const auto graph = service.build_function(cases[index]);
        ASSERT_TRUE(graph) << graph.error().message;
        const auto payload = std::ranges::find_if((*graph)->memory_accesses, [](const auto& access) {
            return !access.is_write && access.normalized_offset == 0x30;
        });
        ASSERT_NE(payload, (*graph)->memory_accesses.end()) << case_names[index];
        const auto route = (*graph)->operation_guards.at(payload->operation).typed_alternatives;
        ASSERT_TRUE(route) << case_names[index];
        ASSERT_TRUE((*graph)->operation_guards.at(payload->operation).typed_alternatives_complete)
            << case_names[index];
        ASSERT_FALSE(route->empty()) << case_names[index];
        EXPECT_EQ(route->front().atoms.size(), 2U) << case_names[index];

        const auto evidence = service.analyze_discriminator(
            GlobalDfgObjectFamilyCandidate{cases[index].function.key, storage("register", 0x08U, 8U),
                                           0x30, 0x34, (*graph)->graph_version});
        EXPECT_TRUE(evidence.evidence.empty()) << case_names[index]
            << ": an infeasible CFG route must not emit a discriminator value or variant-field proof.";
        EXPECT_FALSE(evidence.incomplete) << case_names[index]
            << ": a complete route proved infeasible is not an unresolved discriminator frontier.";
    }
    const auto analysis_span = std::ranges::find(spans.spans(), "global_dfg.query.analyze_discriminator",
                                                 &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(analysis_span, spans.spans().end());
    const auto excluded_accesses = std::ranges::find(
        analysis_span->attributes, "recode.global_dfg.infeasible_discriminator_accesses",
        &telemetry::Field::key);
    ASSERT_NE(excluded_accesses, analysis_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(excluded_accesses->value));
    EXPECT_GE(std::get<std::int64_t>(excluded_accesses->value), 1)
        << "The aggregate query span records that exact unsatisfiable routes were excluded.";
}

/// Verifies a not-equal predicate and another object's tag remain contextual facts rather than exact variants.
/// The first path proves only `kind != 1`; the second guards p's field with q's kind and must not associate q's tag
/// with p even though both values use the same field displacement.
TEST(GlobalDfgDiscriminator, InequalityAndUnrelatedObjectGuardDoNotNameCandidateVariant) {
    constexpr std::uint64_t inequality_entry = 0x4f00U;
    constexpr std::uint64_t unrelated_entry = 0x4f40U;
    const auto object = storage("register", 0x08U, 8U);
    const auto unrelated_object = storage("register", 0x10U, 8U);

    const auto tag_address = storage("unique", 0x100U, 8U);
    const auto tag = storage("unique", 0x108U, 4U);
    const auto condition = storage("unique", 0x10cU, 1U);
    const auto field_address = storage("unique", 0x110U, 8U);
    const auto field_value = storage("unique", 0x118U, 4U);
    const std::string inequality_name{"tag_not_equal_reader"};
    const auto inequality = function_input(inequality_name, "ram", inequality_entry, {
        instruction(inequality_name, Address{AddressSpaceId{"ram"}, inequality_entry}, {
            operation(PcodeOpcode::int_add, tag_address, {object, storage("const", 4U, 8U)}),
            operation(PcodeOpcode::load, tag, {storage("const", 1U, 8U), tag_address}, memory_space("ram")),
            operation(PcodeOpcode::int_not_equal, condition, {tag, storage("const", 1U, 4U)}),
            operation(PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", inequality_entry + 3U, 8U), condition}),
        }, conditional_flow("ram", inequality_entry + 3U)),
        one_operation_instruction(inequality_name, "ram", inequality_entry + 1U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
        instruction(inequality_name, Address{AddressSpaceId{"ram"}, inequality_entry + 3U}, {
            operation(PcodeOpcode::int_add, field_address, {object, storage("const", 0x30U, 8U)}),
            operation(PcodeOpcode::load, field_value,
                      {storage("const", 1U, 8U), field_address}, memory_space("ram")),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });

    const auto unrelated_tag_address = storage("unique", 0x200U, 8U);
    const auto unrelated_tag = storage("unique", 0x208U, 4U);
    const auto unrelated_condition = storage("unique", 0x20cU, 1U);
    const auto unrelated_field_address = storage("unique", 0x210U, 8U);
    const auto unrelated_field_value = storage("unique", 0x218U, 4U);
    const std::string unrelated_name{"other_object_tag_reader"};
    const auto unrelated = function_input(unrelated_name, "ram", unrelated_entry, {
        instruction(unrelated_name, Address{AddressSpaceId{"ram"}, unrelated_entry}, {
            operation(PcodeOpcode::int_add, unrelated_tag_address,
                      {unrelated_object, storage("const", 4U, 8U)}),
            operation(PcodeOpcode::load, unrelated_tag,
                      {storage("const", 1U, 8U), unrelated_tag_address}, memory_space("ram")),
            operation(PcodeOpcode::int_equal, unrelated_condition,
                      {unrelated_tag, storage("const", 1U, 4U)}),
            operation(PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", unrelated_entry + 3U, 8U), unrelated_condition}),
        }, conditional_flow("ram", unrelated_entry + 3U)),
        one_operation_instruction(unrelated_name, "ram", unrelated_entry + 1U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
        instruction(unrelated_name, Address{AddressSpaceId{"ram"}, unrelated_entry + 3U}, {
            operation(PcodeOpcode::int_add, unrelated_field_address,
                      {object, storage("const", 0x30U, 8U)}),
            operation(PcodeOpcode::load, unrelated_field_value,
                      {storage("const", 1U, 8U), unrelated_field_address}, memory_space("ram")),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });

    GlobalDataFlowService service;
    const auto inequality_graph = service.build_function(inequality);
    ASSERT_TRUE(inequality_graph) << inequality_graph.error().message;
    const auto unrelated_graph = service.build_function(unrelated);
    ASSERT_TRUE(unrelated_graph) << unrelated_graph.error().message;
    const auto inequality_payload = std::ranges::find_if((*inequality_graph)->memory_accesses, [](const auto& access) {
        return !access.is_write && access.normalized_offset == 0x30;
    });
    const auto unrelated_payload = std::ranges::find_if((*unrelated_graph)->memory_accesses, [](const auto& access) {
        return !access.is_write && access.normalized_offset == 0x30;
    });
    ASSERT_NE(inequality_payload, (*inequality_graph)->memory_accesses.end());
    ASSERT_NE(unrelated_payload, (*unrelated_graph)->memory_accesses.end());

    const auto inequality_guard = (*inequality_graph)->operation_guards.at(inequality_payload->operation);
    ASSERT_TRUE(inequality_guard.typed_alternatives);
    ASSERT_EQ(inequality_guard.typed_alternatives->front().atoms.size(), 1U);
    EXPECT_EQ(inequality_guard.typed_alternatives->front().atoms.front().predicate.predicate,
              GlobalDfgPredicateOperator::not_equal);
    const auto inequality_evidence = service.analyze_discriminator(GlobalDfgObjectFamilyCandidate{
        inequality.function.key, object, 0x30, 0x34, (*inequality_graph)->graph_version});
    EXPECT_TRUE(inequality_evidence.evidence.empty())
        << "Not equal to one value leaves many possible tags and cannot name a concrete variant.";
    EXPECT_TRUE(inequality_evidence.incomplete)
        << "The non-equality is retained as a useful guard, but exact discriminator enumeration is open.";

    const auto unrelated_guard = (*unrelated_graph)->operation_guards.at(unrelated_payload->operation);
    ASSERT_TRUE(unrelated_guard.typed_alternatives);
    ASSERT_EQ(unrelated_guard.typed_alternatives->front().atoms.size(), 1U);
    const auto& unrelated_predicate = unrelated_guard.typed_alternatives->front().atoms.front().predicate;
    EXPECT_EQ(unrelated_predicate.predicate, GlobalDfgPredicateOperator::equal);
    ASSERT_TRUE(unrelated_payload->normalized_base);
    EXPECT_EQ(*unrelated_payload->normalized_base, object);
    const auto unrelated_tag_load = std::ranges::find_if((*unrelated_graph)->memory_accesses,
        [&](const auto& access) { return !access.is_write && access.content_value.has_value(); });
    ASSERT_NE(unrelated_tag_load, (*unrelated_graph)->memory_accesses.end());
    ASSERT_TRUE(unrelated_tag_load->content_value);
    EXPECT_EQ(unrelated_predicate.left_value, *unrelated_tag_load->content_value)
        << "The p-field context keeps q's exact tag LOAD as its comparison subject.";
    EXPECT_NE(unrelated_tag_load->normalized_base, unrelated_payload->normalized_base);
    const auto unrelated_evidence = service.analyze_discriminator(GlobalDfgObjectFamilyCandidate{
        unrelated.function.key, object, 0x30, 0x34, (*unrelated_graph)->graph_version});
    EXPECT_TRUE(unrelated_evidence.evidence.empty());
    EXPECT_FALSE(unrelated_evidence.incomplete)
        << "A fully modeled guard on q does not imply that p has a discriminator at the same offset.";
}

/// Verifies an exact same-range STORE replaces a guarded tag LOAD as current-state evidence at a later field access.
/// The original `kind == 1` predicate remains historical CFG evidence, while the STORE proves current `kind == 2`.
TEST(GlobalDfgDiscriminator, ExactStoreReplacementEstablishesCurrentTagAtLocalAccess) {
    constexpr std::uint64_t entry = 0x4e80U;
    const auto base = storage("register", 0x08U);
    const auto tag_address = storage("unique", 0x20U);
    const auto tag = storage("unique", 0x28U, 4U);
    const auto condition = storage("register", 0x90U, 1U);
    const auto field_address = storage("unique", 0x38U);
    const auto field = storage("unique", 0x40U, 4U);
    auto input = function_input(
        "mutated_tag", "ram", entry,
        {one_operation_instruction("mutated_tag", "ram", entry,
                                   operation(PcodeOpcode::int_add, tag_address,
                                             {base, storage("const", 4U)})),
         one_operation_instruction("mutated_tag", "ram", entry + 1U,
                                   operation(PcodeOpcode::load, tag,
                                             {storage("const", 1U), tag_address}, memory_space("ram"))),
         one_operation_instruction("mutated_tag", "ram", entry + 2U,
                                   operation(PcodeOpcode::int_equal, condition,
                                             {tag, storage("const", 1U, 4U)})),
         one_operation_instruction("mutated_tag", "ram", entry + 3U,
                                   operation(PcodeOpcode::cbranch, std::nullopt,
                                             {storage("const", entry + 5U), condition}),
                                   conditional_flow("ram", entry + 5U)),
         one_operation_instruction("mutated_tag", "ram", entry + 4U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow()),
         one_operation_instruction("mutated_tag", "ram", entry + 5U,
                                   operation(PcodeOpcode::store, std::nullopt,
                                             {storage("const", 1U), tag_address, storage("const", 2U, 4U)},
                                             memory_space("ram"))),
         one_operation_instruction("mutated_tag", "ram", entry + 6U,
                                   operation(PcodeOpcode::int_add, field_address,
                                             {base, storage("const", 0x30U)})),
         one_operation_instruction("mutated_tag", "ram", entry + 7U,
                                   operation(PcodeOpcode::load, field,
                                             {storage("const", 1U), field_address}, memory_space("ram"))),
         one_operation_instruction("mutated_tag", "ram", entry + 8U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    const auto graph = service.build_function(input);
    ASSERT_TRUE(graph);
    const auto field_access = std::ranges::find_if((*graph)->memory_accesses, [](const auto& access) {
        return !access.is_write && access.normalized_offset == 0x30;
    });
    ASSERT_NE(field_access, (*graph)->memory_accesses.end());
    const auto evidence = service.analyze_discriminator(
        GlobalDfgObjectFamilyCandidate{input.function.key, base, 0x30, 0x34});
    ASSERT_FALSE(evidence.incomplete) << evidence.incomplete_reason;
    ASSERT_EQ(evidence.evidence.size(), 1U);
    const auto& current_state = evidence.evidence.front();
    EXPECT_EQ(current_state.kind, GlobalDfgDiscriminatorEvidenceKind::exact_reaching_store);
    EXPECT_EQ(current_state.discriminator_value, 2U);
    EXPECT_EQ(current_state.discriminator_offset, 4);
    EXPECT_EQ(current_state.state_certainty, GlobalDfgProofState::must);
    EXPECT_TRUE(current_state.state_alternatives_complete);
    ASSERT_TRUE(current_state.discriminator_access);
    const auto state_access = std::ranges::find((*graph)->memory_accesses, *current_state.discriminator_access,
                                                &GlobalDfgMemoryAccess::id);
    ASSERT_NE(state_access, (*graph)->memory_accesses.end());
    EXPECT_TRUE(state_access->is_write);
    const auto state_operation = std::ranges::find((*graph)->operations, state_access->operation,
                                                   &GlobalDfgOperation::id);
    ASSERT_NE(state_operation, (*graph)->operations.end());
    EXPECT_EQ(state_operation->low_pcode.opcode, PcodeOpcode::store);
    const auto local_guard = service.get_local_guard(input.function.key, field_access->operation);
    ASSERT_TRUE(local_guard);
    EXPECT_NE(local_guard->expression.find("const:1:4"), std::string::npos)
        << "The earlier kind == 1 check remains a historical branch predicate after the field was rewritten.";
}

/// Verifies an unknown value written to the tag cannot be upgraded into a concrete discriminator state.
/// This negative companion protects exact-STORE handling from treating any same-range write as a known value.
TEST(GlobalDfgDiscriminator, UnknownStoreValueKeepsCurrentTagFrontierOpen) {
    constexpr std::uint64_t entry = 0x4f00U;
    const auto base = storage("register", 0x08U);
    const auto tag_address = storage("unique", 0x20U);
    const auto tag = storage("unique", 0x28U, 4U);
    const auto condition = storage("register", 0x90U, 1U);
    const auto field_address = storage("unique", 0x38U);
    const auto field = storage("unique", 0x40U, 4U);
    const auto unknown_tag = storage("register", 0x18U, 4U);
    auto input = function_input(
        "unknown_mutated_tag", "ram", entry,
        {one_operation_instruction("unknown_mutated_tag", "ram", entry,
                                   operation(PcodeOpcode::int_add, tag_address,
                                             {base, storage("const", 4U)})),
         one_operation_instruction("unknown_mutated_tag", "ram", entry + 1U,
                                   operation(PcodeOpcode::load, tag,
                                             {storage("const", 1U), tag_address}, memory_space("ram"))),
         one_operation_instruction("unknown_mutated_tag", "ram", entry + 2U,
                                   operation(PcodeOpcode::int_equal, condition,
                                             {tag, storage("const", 1U, 4U)})),
         one_operation_instruction("unknown_mutated_tag", "ram", entry + 3U,
                                   operation(PcodeOpcode::cbranch, std::nullopt,
                                             {storage("const", entry + 5U), condition}),
                                   conditional_flow("ram", entry + 5U)),
         one_operation_instruction("unknown_mutated_tag", "ram", entry + 4U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}),
                                   return_flow()),
         one_operation_instruction("unknown_mutated_tag", "ram", entry + 5U,
                                   operation(PcodeOpcode::store, std::nullopt,
                                             {storage("const", 1U), tag_address, unknown_tag},
                                             memory_space("ram"))),
         one_operation_instruction("unknown_mutated_tag", "ram", entry + 6U,
                                   operation(PcodeOpcode::int_add, field_address,
                                             {base, storage("const", 0x30U)})),
         one_operation_instruction("unknown_mutated_tag", "ram", entry + 7U,
                                   operation(PcodeOpcode::load, field,
                                             {storage("const", 1U), field_address}, memory_space("ram"))),
         one_operation_instruction("unknown_mutated_tag", "ram", entry + 8U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    ASSERT_TRUE(service.build_function(input));
    const auto evidence = service.analyze_discriminator(
        GlobalDfgObjectFamilyCandidate{input.function.key, base, 0x30, 0x34});
    EXPECT_TRUE(evidence.incomplete);
    EXPECT_EQ(evidence.incomplete_reason, "stale_local_discriminator_evidence");
    EXPECT_TRUE(evidence.evidence.empty())
        << "A same-range STORE with an unknown input is not proof of either the old tag or a new constant tag.";
}

/// Verifies overwriting the object register between a tag check and field load invalidates same-object evidence.
/// Register storage equality is insufficient because the branch can retain an old object while the register changes.
TEST(GlobalDfgDiscriminator, ReassignedObjectRegisterDoesNotProveSameObject) {
    constexpr std::uint64_t entry = 0x4f40U;
    const auto base = storage("register", 0x08U);
    const auto other = storage("register", 0x10U);
    const auto tag_address = storage("unique", 0x20U);
    const auto tag = storage("unique", 0x28U, 4U);
    const auto condition = storage("unique", 0x30U, 1U);
    const auto field_address = storage("unique", 0x38U);
    const auto field = storage("unique", 0x40U, 4U);
    auto input = function_input(
        "reassigned_object", "ram", entry,
        {one_operation_instruction("reassigned_object", "ram", entry,
                                   operation(PcodeOpcode::int_add, tag_address, {base, storage("const", 4U)})),
         one_operation_instruction("reassigned_object", "ram", entry + 1U,
                                   operation(PcodeOpcode::load, tag,
                                             {storage("const", 1U), tag_address}, memory_space("ram"))),
         one_operation_instruction("reassigned_object", "ram", entry + 2U,
                                   operation(PcodeOpcode::int_equal, condition,
                                             {tag, storage("const", 1U, 4U)})),
         one_operation_instruction("reassigned_object", "ram", entry + 3U,
                                   operation(PcodeOpcode::cbranch, std::nullopt,
                                             {storage("const", entry + 5U), condition}),
                                   conditional_flow("ram", entry + 5U)),
         one_operation_instruction("reassigned_object", "ram", entry + 4U,
                                   operation(PcodeOpcode::branch, std::nullopt,
                                             {storage("const", entry + 5U)}),
                                   branch_flow("ram", entry + 5U)),
         one_operation_instruction("reassigned_object", "ram", entry + 5U,
                                   operation(PcodeOpcode::copy, base, {other})),
         one_operation_instruction("reassigned_object", "ram", entry + 6U,
                                   operation(PcodeOpcode::int_add, field_address,
                                             {base, storage("const", 0x30U)})),
         one_operation_instruction("reassigned_object", "ram", entry + 7U,
                                   operation(PcodeOpcode::load, field,
                                             {storage("const", 1U), field_address}, memory_space("ram"))),
         one_operation_instruction("reassigned_object", "ram", entry + 8U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    ASSERT_TRUE(service.build_function(input));
    const auto evidence = service.analyze_discriminator(
        GlobalDfgObjectFamilyCandidate{input.function.key, base, 0x30, 0x34});
    EXPECT_TRUE(evidence.incomplete);
    EXPECT_EQ(evidence.incomplete_reason, "stale_local_discriminator_evidence")
        << "Typed SSA predicates identify the old exact tag comparison, then the object-register reassignment "
           "invalidates it before the field access.";
    EXPECT_TRUE(evidence.evidence.empty());
}

/// Verifies a callee STORE to the caller-checked tag prevents contextual evidence for a later callee field read.
/// A caller guard remains historical control flow and does not guarantee that the callee observes the same tag.
TEST(GlobalDfgDiscriminator, CalleeTagMutationInvalidatesCallerContext) {
    constexpr std::uint64_t callee_entry = 0x4fc0U;
    constexpr std::uint64_t caller_entry = 0x5000U;
    const auto base = storage("register", 0x08U);
    const auto tag_address = storage("unique", 0x20U);
    const auto tag = storage("unique", 0x28U, 4U);
    const auto condition = storage("unique", 0x30U, 1U);
    const auto callee_field_address = storage("unique", 0x38U);
    const auto callee_field = storage("unique", 0x40U, 4U);
    auto callee = function_input(
        "contextual_tag_callee", "ram", callee_entry,
        {one_operation_instruction("contextual_tag_callee", "ram", callee_entry,
                                   operation(PcodeOpcode::int_add, tag_address,
                                             {base, storage("const", 4U)})),
         one_operation_instruction("contextual_tag_callee", "ram", callee_entry + 1U,
                                   operation(PcodeOpcode::store, std::nullopt,
                                             {storage("const", 1U), tag_address, storage("const", 2U, 4U)},
                                             memory_space("ram"))),
         one_operation_instruction("contextual_tag_callee", "ram", callee_entry + 2U,
                                   operation(PcodeOpcode::int_add, callee_field_address,
                                             {base, storage("const", 0x30U)})),
         one_operation_instruction("contextual_tag_callee", "ram", callee_entry + 3U,
                                   operation(PcodeOpcode::load, callee_field,
                                             {storage("const", 1U), callee_field_address}, memory_space("ram"))),
         one_operation_instruction("contextual_tag_callee", "ram", callee_entry + 4U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    FlowInfo call_flow;
    call_flow.kind = FlowKind::call;
    call_flow.target = Address{AddressSpaceId{"ram"}, callee_entry};
    call_flow.has_fallthrough = true;
    auto caller = function_input(
        "contextual_tag_caller", "ram", caller_entry,
        {one_operation_instruction("contextual_tag_caller", "ram", caller_entry,
                                   operation(PcodeOpcode::int_add, tag_address,
                                             {base, storage("const", 4U)})),
         one_operation_instruction("contextual_tag_caller", "ram", caller_entry + 1U,
                                   operation(PcodeOpcode::load, tag,
                                             {storage("const", 1U), tag_address}, memory_space("ram"))),
         one_operation_instruction("contextual_tag_caller", "ram", caller_entry + 2U,
                                   operation(PcodeOpcode::int_equal, condition,
                                             {tag, storage("const", 1U, 4U)})),
         one_operation_instruction("contextual_tag_caller", "ram", caller_entry + 3U,
                                   operation(PcodeOpcode::cbranch, std::nullopt,
                                             {storage("const", caller_entry + 5U), condition}),
                                   conditional_flow("ram", caller_entry + 5U)),
         one_operation_instruction("contextual_tag_caller", "ram", caller_entry + 4U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow()),
         one_operation_instruction("contextual_tag_caller", "ram", caller_entry + 5U,
                                   operation(PcodeOpcode::call, std::nullopt, {storage("const", callee_entry)}),
                                   call_flow),
         one_operation_instruction("contextual_tag_caller", "ram", caller_entry + 6U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    ASSERT_TRUE(service.build_function(callee));
    ASSERT_TRUE(service.build_function(caller));
    const auto evidence = service.analyze_discriminator(
        GlobalDfgObjectFamilyCandidate{callee.function.key, base, 0x30, 0x34});
    EXPECT_TRUE(evidence.incomplete);
    EXPECT_TRUE(evidence.evidence.empty());
}

/// Verifies one immutable callee access keeps separate guarded contexts from two callers that pass the same object register.
/// Exact-base and guarded-load matching prevents a tag checked on a different register from binding accidentally.
TEST(GlobalDfgDiscriminator, XZTwoCallerGuardsKeepObjectContextsSeparate) {
    constexpr std::uint64_t x_entry = 0x6100U;
    constexpr std::uint64_t y_entry = 0x6200U;
    constexpr std::uint64_t z_entry = 0x6300U;
    constexpr std::uint64_t w_entry = 0x6400U;
    constexpr std::uint64_t m_entry = 0x6500U;
    const auto object = storage("register", 0x08U);
    const auto different_object = storage("register", 0x10U);
    const auto x_address = storage("unique", 0x20U);
    const auto field_value = storage("unique", 0x28U, 4U);
    auto target_function = function_input(
        "context_target", "ram", x_entry,
        {one_operation_instruction("context_target", "ram", x_entry,
                                   operation(PcodeOpcode::int_add, x_address,
                                             {object, storage("const", 0x30U)})),
         one_operation_instruction("context_target", "ram", x_entry + 1U,
                                   operation(PcodeOpcode::load, field_value,
                                             {storage("const", 1U), x_address}, memory_space("ram"))),
         one_operation_instruction("context_target", "ram", x_entry + 2U,
                                   operation(PcodeOpcode::copy, storage("register", 0U, 4U), {field_value})),
         one_operation_instruction("context_target", "ram", x_entry + 3U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});

    /// Creates a caller whose object tag controls whether it reaches the shared target function.
    /// @param name Stable local function name used by instruction identities.
    /// @param entry Caller entry address.
    /// @param tag Tag value tested on the object before the call.
    /// @return Function input containing one same-object guarded call context.
    const auto make_caller = [&](std::string name, std::uint64_t entry, std::uint64_t tag,
                                 StorageLocation checked_object, bool mutate_memory_before_call) {
        const auto tag_address = storage("unique", 0x40U);
        const auto tag_value = storage("unique", 0x48U, 4U);
        const auto condition = storage("unique", 0x50U, 1U);
        FlowInfo call_flow;
        call_flow.kind = FlowKind::call;
        call_flow.target = Address{AddressSpaceId{"ram"}, x_entry};
        call_flow.has_fallthrough = true;
        const auto call_offset = mutate_memory_before_call ? 6U : 5U;
        std::vector<Instruction> instructions{
            one_operation_instruction(name, "ram", entry,
                                      operation(PcodeOpcode::int_add, tag_address,
                                                {checked_object, storage("const", 4U)})),
            one_operation_instruction(name, "ram", entry + 1U,
                                      operation(PcodeOpcode::load, tag_value,
                                                {storage("const", 1U), tag_address}, memory_space("ram"))),
            one_operation_instruction(name, "ram", entry + 2U,
                                      operation(PcodeOpcode::int_equal, condition,
                                                {tag_value, storage("const", tag, 4U)})),
            one_operation_instruction(name, "ram", entry + 3U,
                                      operation(PcodeOpcode::cbranch, std::nullopt,
                                                {storage("const", entry + 5U), condition}),
                                      conditional_flow("ram", entry + 5U)),
            one_operation_instruction(name, "ram", entry + 4U,
                                      operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                      return_flow())};
        if (mutate_memory_before_call)
            instructions.push_back(one_operation_instruction(
                name, "ram", entry + 5U,
                operation(PcodeOpcode::store, std::nullopt,
                          {storage("const", 1U), different_object, storage("const", 0U, 4U)}, memory_space("ram"))));
        instructions.push_back(one_operation_instruction(name, "ram", entry + call_offset,
                                                         operation(PcodeOpcode::call, std::nullopt,
                                                                   {storage("const", x_entry)}),
                                                         call_flow));
        instructions.push_back(one_operation_instruction(
            name, "ram", entry + call_offset + 1U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}), return_flow()));
        return function_input(name, "ram", entry, std::move(instructions));
    };
    auto y = make_caller("context_caller_y", y_entry, 1U, object, false);
    auto z = make_caller("context_caller_z", z_entry, 2U, object, false);
    auto w = make_caller("context_wrong_object_w", w_entry, 3U, different_object, false);
    auto mutating = make_caller("context_mutated_tag_m", m_entry, 4U, object, true);

    GlobalDataFlowService service;
    const auto target_graph = service.build_function(target_function);
    ASSERT_TRUE(target_graph);
    ASSERT_TRUE(service.build_function(y));
    ASSERT_TRUE(service.build_function(z));
    ASSERT_TRUE(service.build_function(w));
    ASSERT_TRUE(service.build_function(mutating));
    const auto field_access = std::ranges::find_if((*target_graph)->memory_accesses, [](const auto& access) {
        return !access.is_write && access.normalized_offset == 0x30;
    });
    ASSERT_NE(field_access, (*target_graph)->memory_accesses.end());
    const auto contexts = service.find_contexts_of_access(target_function.function.key, field_access->id);
    ASSERT_TRUE(contexts);
    ASSERT_EQ(contexts->contexts.size(), 4U);
    EXPECT_FALSE(contexts->incomplete) << contexts->incomplete_reason;
    EXPECT_GT(contexts->visited_states, contexts->contexts.size());
    EXPECT_EQ(std::ranges::count_if(contexts->contexts, [](const auto& context) {
                  return context.object_binding_proven && !context.unresolved_context;
              }),
              2U);
    EXPECT_TRUE(std::ranges::any_of(contexts->contexts, [](const auto& context) {
        return !context.object_binding_proven && !context.unresolved_context;
    }));
    EXPECT_TRUE(std::ranges::any_of(contexts->contexts, [](const auto& context) {
        return context.object_binding_proven && context.unresolved_context;
    }));
    EXPECT_TRUE(std::ranges::any_of(contexts->contexts, [](const auto& context) {
        return context.caller_guard.find("const:1:4") != std::string::npos;
    }));
    EXPECT_TRUE(std::ranges::any_of(contexts->contexts, [](const auto& context) {
        return context.caller_guard.find("const:2:4") != std::string::npos;
    }));
    EXPECT_EQ((*target_graph)->operation_guards.at(field_access->operation).expression, "true");
    const auto evidence = service.analyze_discriminator(
        GlobalDfgObjectFamilyCandidate{target_function.function.key, object, 0x30, 0x34});
    EXPECT_TRUE(evidence.incomplete);
    ASSERT_EQ(evidence.evidence.size(), 2U);
    EXPECT_TRUE(std::ranges::all_of(evidence.evidence, [](const auto& item) {
        return item.contextual && item.same_object_proven && item.discriminator_function.has_value() &&
               item.context_call_chain.size() == 1U;
    }));
    std::set<std::uint64_t> observed_tags;
    for (const auto& item : evidence.evidence) {
        if (item.discriminator_value)
            observed_tags.insert(*item.discriminator_value);
    }
    EXPECT_EQ(observed_tags, (std::set<std::uint64_t>{1U, 2U}));
    ASSERT_EQ(evidence.shared_layout_observations.size(), 1U);
    EXPECT_EQ(evidence.shared_layout_observations.front().common_field_offsets,
              (std::vector<std::int64_t>{0x30}));
    EXPECT_EQ(evidence.shared_layout_observations.front().discriminator_values,
              (std::vector<std::uint64_t>{1U, 2U}));
    EXPECT_FALSE(evidence.shared_layout_observations.front().proves_inheritance);

    // Each policy limit is reflected in the result envelope even if a budget stop happens on the last queued item.
    GlobalDfgContextSearchPolicy one_context;
    one_context.maximum_contexts = 1U;
    const auto truncated_contexts = service.find_contexts_of_access(target_function.function.key,
                                                                     field_access->id, one_context);
    ASSERT_TRUE(truncated_contexts);
    ASSERT_EQ(truncated_contexts->contexts.size(), 1U);
    EXPECT_TRUE(truncated_contexts->incomplete);
    EXPECT_EQ(truncated_contexts->incomplete_reason, "context_count_budget");
    GlobalDfgContextSearchPolicy no_contexts;
    no_contexts.maximum_contexts = 0U;
    const auto zero_contexts = service.find_contexts_of_access(target_function.function.key,
                                                                field_access->id, no_contexts);
    ASSERT_TRUE(zero_contexts);
    EXPECT_TRUE(zero_contexts->contexts.empty());
    EXPECT_TRUE(zero_contexts->incomplete);
    EXPECT_EQ(zero_contexts->incomplete_reason, "context_count_budget");
    GlobalDfgContextSearchPolicy no_depth;
    no_depth.query.maximum_call_depth = 0U;
    const auto depth_limited_contexts = service.find_contexts_of_access(
        target_function.function.key, field_access->id, no_depth);
    ASSERT_TRUE(depth_limited_contexts);
    EXPECT_TRUE(depth_limited_contexts->contexts.empty());
    EXPECT_TRUE(depth_limited_contexts->incomplete);
    EXPECT_EQ(depth_limited_contexts->incomplete_reason, "context_call_depth_budget");
    GlobalDfgContextSearchPolicy no_states;
    no_states.query.maximum_visited_states = 1U;
    const auto state_limited_contexts = service.find_contexts_of_access(
        target_function.function.key, field_access->id, no_states);
    ASSERT_TRUE(state_limited_contexts);
    EXPECT_TRUE(state_limited_contexts->incomplete);
    EXPECT_EQ(state_limited_contexts->incomplete_reason, "context_visited_state_budget");
    EXPECT_LE(state_limited_contexts->visited_states, no_states.query.maximum_visited_states);
}

/// Verifies caller tag values filter incompatible internal field branches without mutating the shared callee graph.
/// X keeps both local guards; a type-1 caller sees only its type-1 field, and a type-2 caller sees the other field.
TEST(GlobalDfgDiscriminator, ContextSpecificXFields) {
    constexpr std::uint64_t target_entry = 0x6600U;
    constexpr std::uint64_t first_caller_entry = 0x6700U;
    constexpr std::uint64_t second_caller_entry = 0x6800U;
    const auto object = storage("register", 0x08U);
    const auto tag_address = storage("unique", 0x20U, 8U);
    const auto tag_value = storage("unique", 0x28U, 4U);
    const auto first_condition = storage("unique", 0x30U, 1U);
    const auto second_condition = storage("unique", 0x31U, 1U);
    const auto first_field_address = storage("unique", 0x38U, 8U);
    const auto first_field_value = storage("unique", 0x40U, 4U);
    const auto second_field_address = storage("unique", 0x48U, 8U);
    const auto second_field_value = storage("unique", 0x50U, 4U);
    const auto target = function_input(
        "context_specific_x", "ram", target_entry,
        {one_operation_instruction("context_specific_x", "ram", target_entry,
                                   operation(PcodeOpcode::int_add, tag_address,
                                             {object, storage("const", 4U)})),
         one_operation_instruction("context_specific_x", "ram", target_entry + 1U,
                                   operation(PcodeOpcode::load, tag_value,
                                             {storage("const", 1U), tag_address}, memory_space("ram"))),
         one_operation_instruction("context_specific_x", "ram", target_entry + 2U,
                                   operation(PcodeOpcode::int_equal, first_condition,
                                             {tag_value, storage("const", 1U, 4U)})),
         one_operation_instruction("context_specific_x", "ram", target_entry + 3U,
                                   operation(PcodeOpcode::cbranch, std::nullopt,
                                             {storage("const", target_entry + 8U), first_condition}),
                                   conditional_flow("ram", target_entry + 8U)),
         one_operation_instruction("context_specific_x", "ram", target_entry + 4U,
                                   operation(PcodeOpcode::int_equal, second_condition,
                                             {tag_value, storage("const", 2U, 4U)})),
         one_operation_instruction("context_specific_x", "ram", target_entry + 5U,
                                   operation(PcodeOpcode::cbranch, std::nullopt,
                                             {storage("const", target_entry + 12U), second_condition}),
                                   conditional_flow("ram", target_entry + 12U)),
         one_operation_instruction("context_specific_x", "ram", target_entry + 6U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow()),
         one_operation_instruction("context_specific_x", "ram", target_entry + 8U,
                                   operation(PcodeOpcode::int_add, first_field_address,
                                             {object, storage("const", 0x30U)})),
         one_operation_instruction("context_specific_x", "ram", target_entry + 9U,
                                   operation(PcodeOpcode::load, first_field_value,
                                             {storage("const", 1U), first_field_address}, memory_space("ram"))),
         one_operation_instruction("context_specific_x", "ram", target_entry + 10U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow()),
         one_operation_instruction("context_specific_x", "ram", target_entry + 12U,
                                   operation(PcodeOpcode::int_add, second_field_address,
                                             {object, storage("const", 0x40U)})),
         one_operation_instruction("context_specific_x", "ram", target_entry + 13U,
                                   operation(PcodeOpcode::load, second_field_value,
                                             {storage("const", 1U), second_field_address}, memory_space("ram"))),
         one_operation_instruction("context_specific_x", "ram", target_entry + 14U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});

    /// Creates one caller that checks the same object tag before entering X under one concrete value.
    /// @param name Stable function label used by fixture instruction identities.
    /// @param entry Caller entry address.
    /// @param tag Tag value required at the call site.
    /// @return Low P-code caller with a guarded direct call to X.
    const auto make_caller = [&](std::string name, std::uint64_t entry, std::uint64_t tag) {
        const auto caller_tag_address = storage("unique", 0x60U, 8U);
        const auto caller_tag_value = storage("unique", 0x68U, 4U);
        const auto caller_condition = storage("unique", 0x70U, 1U);
        FlowInfo call_flow;
        call_flow.kind = FlowKind::call;
        call_flow.target = Address{AddressSpaceId{"ram"}, target_entry};
        call_flow.has_fallthrough = true;
        return function_input(
            name, "ram", entry,
            {one_operation_instruction(name, "ram", entry,
                                       operation(PcodeOpcode::int_add, caller_tag_address,
                                                 {object, storage("const", 4U)})),
             one_operation_instruction(name, "ram", entry + 1U,
                                       operation(PcodeOpcode::load, caller_tag_value,
                                                 {storage("const", 1U), caller_tag_address}, memory_space("ram"))),
             one_operation_instruction(name, "ram", entry + 2U,
                                       operation(PcodeOpcode::int_equal, caller_condition,
                                                 {caller_tag_value, storage("const", tag, 4U)})),
             one_operation_instruction(name, "ram", entry + 3U,
                                       operation(PcodeOpcode::cbranch, std::nullopt,
                                                 {storage("const", entry + 5U), caller_condition}),
                                       conditional_flow("ram", entry + 5U)),
             one_operation_instruction(name, "ram", entry + 4U,
                                       operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                       return_flow()),
             one_operation_instruction(name, "ram", entry + 5U,
                                       operation(PcodeOpcode::call, std::nullopt,
                                                 {storage("const", target_entry)}), call_flow),
             one_operation_instruction(name, "ram", entry + 6U,
                                       operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                       return_flow())});
    };
    const auto first_caller = make_caller("context_specific_y", first_caller_entry, 1U);
    const auto second_caller = make_caller("context_specific_z", second_caller_entry, 2U);

    GlobalDataFlowService service;
    const auto target_graph = service.build_function(target);
    ASSERT_TRUE(target_graph);
    const auto first_caller_graph = service.build_function(first_caller);
    const auto second_caller_graph = service.build_function(second_caller);
    ASSERT_TRUE(first_caller_graph);
    ASSERT_TRUE(second_caller_graph);
    const auto first_access = std::ranges::find_if((*target_graph)->memory_accesses, [](const auto& access) {
        return !access.is_write && access.normalized_offset == 0x30;
    });
    const auto second_access = std::ranges::find_if((*target_graph)->memory_accesses, [](const auto& access) {
        return !access.is_write && access.normalized_offset == 0x40;
    });
    ASSERT_NE(first_access, (*target_graph)->memory_accesses.end());
    ASSERT_NE(second_access, (*target_graph)->memory_accesses.end());
    const auto first_contexts = service.find_contexts_of_access(target.function.key, first_access->id);
    const auto second_contexts = service.find_contexts_of_access(target.function.key, second_access->id);
    ASSERT_TRUE(first_contexts);
    ASSERT_TRUE(second_contexts);
    ASSERT_EQ(first_contexts->contexts.size(), 1U)
        << "target_guard=" << (*target_graph)->operation_guards.at(first_access->operation).expression
        << "; caller_guard="
        << (*first_caller_graph)->operation_guards.at((*first_caller_graph)->call_boundaries.front().operation).expression
        << "; filtered=" << first_contexts->filtered_incompatible_contexts;
    ASSERT_EQ(second_contexts->contexts.size(), 1U)
        << "target_guard=" << (*target_graph)->operation_guards.at(second_access->operation).expression
        << "; caller_guard="
        << (*second_caller_graph)->operation_guards.at((*second_caller_graph)->call_boundaries.front().operation).expression
        << "; filtered=" << second_contexts->filtered_incompatible_contexts;
    EXPECT_EQ(first_contexts->filtered_incompatible_contexts, 1U);
    EXPECT_EQ(second_contexts->filtered_incompatible_contexts, 1U);
    EXPECT_EQ(first_contexts->contexts.front().compatibility, GlobalDfgContextCompatibility::compatible);
    EXPECT_EQ(second_contexts->contexts.front().compatibility, GlobalDfgContextCompatibility::compatible);
    EXPECT_TRUE(first_contexts->contexts.front().caller_guard.find("const:1:4") != std::string::npos);
    EXPECT_TRUE(second_contexts->contexts.front().caller_guard.find("const:2:4") != std::string::npos);
    EXPECT_NE((*target_graph)->operation_guards.at(first_access->operation).expression.find("const:1:4"),
              std::string::npos);
    EXPECT_NE((*target_graph)->operation_guards.at(second_access->operation).expression.find("const:2:4"),
              std::string::npos);
}

/// Verifies a disjunctive caller predicate cannot be treated as if each comparison were independently required.
/// The target needs type == 1; the caller can satisfy type == 2 || flags == 3 through flags, so this context is Unknown.
TEST(GlobalDfgDiscriminator, DisjunctionGuardRemainsUnknownForContextFiltering) {
    constexpr std::uint64_t target_entry = 0x6c00U;
    constexpr std::uint64_t caller_entry = 0x6c80U;
    const auto object = storage("register", 0x08U, 8U);
    const auto target_type_address = storage("unique", 0x20U, 8U);
    const auto target_type_value = storage("unique", 0x28U, 4U);
    const auto target_type_condition = storage("unique", 0x30U, 1U);
    const auto field_address = storage("unique", 0x38U, 8U);
    const auto field_value = storage("unique", 0x40U, 4U);
    auto target = function_input(
        "disjunction_context_target", "ram", target_entry,
        {one_operation_instruction("disjunction_context_target", "ram", target_entry,
                                   operation(PcodeOpcode::int_add, target_type_address,
                                             {object, storage("const", 4U)})),
         one_operation_instruction("disjunction_context_target", "ram", target_entry + 1U,
                                   operation(PcodeOpcode::load, target_type_value,
                                             {storage("const", 1U), target_type_address}, memory_space("ram"))),
         one_operation_instruction("disjunction_context_target", "ram", target_entry + 2U,
                                   operation(PcodeOpcode::int_equal, target_type_condition,
                                             {target_type_value, storage("const", 1U, 4U)})),
         one_operation_instruction("disjunction_context_target", "ram", target_entry + 3U,
                                   operation(PcodeOpcode::cbranch, std::nullopt,
                                             {storage("const", target_entry + 6U), target_type_condition}),
                                   conditional_flow("ram", target_entry + 6U)),
         one_operation_instruction("disjunction_context_target", "ram", target_entry + 4U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow()),
         one_operation_instruction("disjunction_context_target", "ram", target_entry + 6U,
                                   operation(PcodeOpcode::int_add, field_address,
                                             {object, storage("const", 0x30U)})),
         one_operation_instruction("disjunction_context_target", "ram", target_entry + 7U,
                                   operation(PcodeOpcode::load, field_value,
                                             {storage("const", 1U), field_address}, memory_space("ram"))),
         one_operation_instruction("disjunction_context_target", "ram", target_entry + 8U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});

    const auto caller_type_address = storage("unique", 0x50U, 8U);
    const auto caller_type_value = storage("unique", 0x58U, 4U);
    const auto caller_type_condition = storage("unique", 0x60U, 1U);
    const auto caller_flags_address = storage("unique", 0x68U, 8U);
    const auto caller_flags_value = storage("unique", 0x70U, 4U);
    const auto caller_flags_condition = storage("unique", 0x78U, 1U);
    const auto caller_disjunction = storage("unique", 0x80U, 1U);
    FlowInfo call_flow;
    call_flow.kind = FlowKind::call;
    call_flow.target = Address{AddressSpaceId{"ram"}, target_entry};
    call_flow.has_fallthrough = true;
    auto caller = function_input(
        "disjunction_context_caller", "ram", caller_entry,
        {one_operation_instruction("disjunction_context_caller", "ram", caller_entry,
                                   operation(PcodeOpcode::int_add, caller_type_address,
                                             {object, storage("const", 4U)})),
         one_operation_instruction("disjunction_context_caller", "ram", caller_entry + 1U,
                                   operation(PcodeOpcode::load, caller_type_value,
                                             {storage("const", 1U), caller_type_address}, memory_space("ram"))),
         one_operation_instruction("disjunction_context_caller", "ram", caller_entry + 2U,
                                   operation(PcodeOpcode::int_equal, caller_type_condition,
                                             {caller_type_value, storage("const", 2U, 4U)})),
         one_operation_instruction("disjunction_context_caller", "ram", caller_entry + 3U,
                                   operation(PcodeOpcode::int_add, caller_flags_address,
                                             {object, storage("const", 8U)})),
         one_operation_instruction("disjunction_context_caller", "ram", caller_entry + 4U,
                                   operation(PcodeOpcode::load, caller_flags_value,
                                             {storage("const", 1U), caller_flags_address}, memory_space("ram"))),
         one_operation_instruction("disjunction_context_caller", "ram", caller_entry + 5U,
                                   operation(PcodeOpcode::int_equal, caller_flags_condition,
                                             {caller_flags_value, storage("const", 3U, 4U)})),
         one_operation_instruction("disjunction_context_caller", "ram", caller_entry + 6U,
                                   operation(PcodeOpcode::bool_or, caller_disjunction,
                                             {caller_type_condition, caller_flags_condition})),
         one_operation_instruction("disjunction_context_caller", "ram", caller_entry + 7U,
                                   operation(PcodeOpcode::cbranch, std::nullopt,
                                             {storage("const", caller_entry + 9U), caller_disjunction}),
                                   conditional_flow("ram", caller_entry + 9U)),
         one_operation_instruction("disjunction_context_caller", "ram", caller_entry + 8U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow()),
         one_operation_instruction("disjunction_context_caller", "ram", caller_entry + 9U,
                                   operation(PcodeOpcode::call, std::nullopt,
                                             {storage("const", target_entry)}), call_flow),
         one_operation_instruction("disjunction_context_caller", "ram", caller_entry + 10U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});

    GlobalDataFlowService service;
    const auto target_graph = service.build_function(target);
    ASSERT_TRUE(target_graph);
    ASSERT_TRUE(service.build_function(caller));
    const auto field_access = std::ranges::find_if((*target_graph)->memory_accesses, [](const auto& access) {
        return !access.is_write && access.normalized_offset == 0x30;
    });
    ASSERT_NE(field_access, (*target_graph)->memory_accesses.end());

    // The disjunction can be true through flags even when type is not two, so it cannot contradict type == 1.
    const auto contexts = service.find_contexts_of_access(target.function.key, field_access->id);
    ASSERT_TRUE(contexts);
    ASSERT_EQ(contexts->contexts.size(), 1U);
    EXPECT_TRUE(contexts->filtered_incompatible_contexts == 0U);
    EXPECT_EQ(contexts->contexts.front().compatibility, GlobalDfgContextCompatibility::unknown);
    EXPECT_NE(contexts->contexts.front().caller_guard.find("||"), std::string::npos);
}

/// Verifies nested type and flag tags preserve only matching caller contexts for distinct field groups.
/// Each caller and local access must agree on both object-relative tag offsets before compatibility is reported.
TEST(GlobalDfgDiscriminator, NestedTagHierarchy) {
    constexpr std::uint64_t target_entry = 0x6900U;
    constexpr std::uint64_t first_caller_entry = 0x6a00U;
    constexpr std::uint64_t second_caller_entry = 0x6b00U;
    const auto object = storage("register", 0x08U);
    const auto type_address = storage("unique", 0x20U, 8U);
    const auto type_value = storage("unique", 0x28U, 4U);
    const auto type_condition = storage("unique", 0x30U, 1U);
    const auto flags_address = storage("unique", 0x38U, 8U);
    const auto flags_value = storage("unique", 0x40U, 4U);
    const auto flags_condition = storage("unique", 0x48U, 1U);
    const auto first_field_address = storage("unique", 0x50U, 8U);
    const auto first_field_value = storage("unique", 0x58U, 4U);
    const auto second_field_address = storage("unique", 0x60U, 8U);
    const auto second_field_value = storage("unique", 0x68U, 4U);
    const auto target = function_input(
        "nested_context_target", "ram", target_entry,
        {one_operation_instruction("nested_context_target", "ram", target_entry,
                                   operation(PcodeOpcode::int_add, type_address,
                                             {object, storage("const", 4U)})),
         one_operation_instruction("nested_context_target", "ram", target_entry + 1U,
                                   operation(PcodeOpcode::load, type_value,
                                             {storage("const", 1U), type_address}, memory_space("ram"))),
         one_operation_instruction("nested_context_target", "ram", target_entry + 2U,
                                   operation(PcodeOpcode::int_equal, type_condition,
                                             {type_value, storage("const", 1U, 4U)})),
         one_operation_instruction("nested_context_target", "ram", target_entry + 3U,
                                   operation(PcodeOpcode::cbranch, std::nullopt,
                                             {storage("const", target_entry + 8U), type_condition}),
                                   conditional_flow("ram", target_entry + 8U)),
         one_operation_instruction("nested_context_target", "ram", target_entry + 4U,
                                   operation(PcodeOpcode::int_equal, type_condition,
                                             {type_value, storage("const", 2U, 4U)})),
         one_operation_instruction("nested_context_target", "ram", target_entry + 5U,
                                   operation(PcodeOpcode::cbranch, std::nullopt,
                                             {storage("const", target_entry + 20U), type_condition}),
                                   conditional_flow("ram", target_entry + 20U)),
         one_operation_instruction("nested_context_target", "ram", target_entry + 6U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow()),
         one_operation_instruction("nested_context_target", "ram", target_entry + 8U,
                                   operation(PcodeOpcode::int_add, flags_address,
                                             {object, storage("const", 8U)})),
         one_operation_instruction("nested_context_target", "ram", target_entry + 9U,
                                   operation(PcodeOpcode::load, flags_value,
                                             {storage("const", 1U), flags_address}, memory_space("ram"))),
         one_operation_instruction("nested_context_target", "ram", target_entry + 10U,
                                   operation(PcodeOpcode::int_equal, flags_condition,
                                             {flags_value, storage("const", 3U, 4U)})),
         one_operation_instruction("nested_context_target", "ram", target_entry + 11U,
                                   operation(PcodeOpcode::cbranch, std::nullopt,
                                             {storage("const", target_entry + 16U), flags_condition}),
                                   conditional_flow("ram", target_entry + 16U)),
         one_operation_instruction("nested_context_target", "ram", target_entry + 12U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow()),
         one_operation_instruction("nested_context_target", "ram", target_entry + 16U,
                                   operation(PcodeOpcode::int_add, first_field_address,
                                             {object, storage("const", 0x50U)})),
         one_operation_instruction("nested_context_target", "ram", target_entry + 17U,
                                   operation(PcodeOpcode::load, first_field_value,
                                             {storage("const", 1U), first_field_address}, memory_space("ram"))),
         one_operation_instruction("nested_context_target", "ram", target_entry + 18U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow()),
         one_operation_instruction("nested_context_target", "ram", target_entry + 20U,
                                   operation(PcodeOpcode::int_add, flags_address,
                                             {object, storage("const", 8U)})),
         one_operation_instruction("nested_context_target", "ram", target_entry + 21U,
                                   operation(PcodeOpcode::load, flags_value,
                                             {storage("const", 1U), flags_address}, memory_space("ram"))),
         one_operation_instruction("nested_context_target", "ram", target_entry + 22U,
                                   operation(PcodeOpcode::int_equal, flags_condition,
                                             {flags_value, storage("const", 4U, 4U)})),
         one_operation_instruction("nested_context_target", "ram", target_entry + 23U,
                                   operation(PcodeOpcode::cbranch, std::nullopt,
                                             {storage("const", target_entry + 28U), flags_condition}),
                                   conditional_flow("ram", target_entry + 28U)),
         one_operation_instruction("nested_context_target", "ram", target_entry + 24U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow()),
         one_operation_instruction("nested_context_target", "ram", target_entry + 28U,
                                   operation(PcodeOpcode::int_add, second_field_address,
                                             {object, storage("const", 0x60U)})),
         one_operation_instruction("nested_context_target", "ram", target_entry + 29U,
                                   operation(PcodeOpcode::load, second_field_value,
                                             {storage("const", 1U), second_field_address}, memory_space("ram"))),
         one_operation_instruction("nested_context_target", "ram", target_entry + 30U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});

    /// Creates one caller that constrains both nested fields of the same object before calling the target.
    /// @param name Stable function label used by fixture instruction identities.
    /// @param entry Caller entry address.
    /// @param type Tag value required by the outer branch.
    /// @param flags Tag value required by the nested branch.
    /// @return Low P-code caller with two positive tag facts and a compound negation around the same facts.
    const auto make_nested_caller = [&](std::string name, std::uint64_t entry, std::uint64_t type,
                                        std::uint64_t flags) {
        const auto caller_type_address = storage("unique", 0x70U, 8U);
        const auto caller_type_value = storage("unique", 0x78U, 4U);
        const auto caller_type_condition = storage("unique", 0x80U, 1U);
        const auto caller_flags_address = storage("unique", 0x88U, 8U);
        const auto caller_flags_value = storage("unique", 0x90U, 4U);
        const auto caller_flags_condition = storage("unique", 0x98U, 1U);
        FlowInfo call_flow;
        call_flow.kind = FlowKind::call;
        call_flow.target = Address{AddressSpaceId{"ram"}, target_entry};
        call_flow.has_fallthrough = true;
        return function_input(
            name, "ram", entry,
            {one_operation_instruction(name, "ram", entry,
                                       operation(PcodeOpcode::int_add, caller_type_address,
                                                 {object, storage("const", 4U)})),
             one_operation_instruction(name, "ram", entry + 1U,
                                       operation(PcodeOpcode::load, caller_type_value,
                                                 {storage("const", 1U), caller_type_address}, memory_space("ram"))),
             one_operation_instruction(name, "ram", entry + 2U,
                                       operation(PcodeOpcode::int_equal, caller_type_condition,
                                                 {caller_type_value, storage("const", type, 4U)})),
             one_operation_instruction(name, "ram", entry + 3U,
                                       operation(PcodeOpcode::cbranch, std::nullopt,
                                                 {storage("const", entry + 8U), caller_type_condition}),
                                       conditional_flow("ram", entry + 8U)),
             one_operation_instruction(name, "ram", entry + 4U,
                                       operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                       return_flow()),
             one_operation_instruction(name, "ram", entry + 8U,
                                       operation(PcodeOpcode::int_add, caller_flags_address,
                                                 {object, storage("const", 8U)})),
             one_operation_instruction(name, "ram", entry + 9U,
                                       operation(PcodeOpcode::load, caller_flags_value,
                                                 {storage("const", 1U), caller_flags_address}, memory_space("ram"))),
             one_operation_instruction(name, "ram", entry + 10U,
                                       operation(PcodeOpcode::int_equal, caller_flags_condition,
                                                 {caller_flags_value, storage("const", flags, 4U)})),
             one_operation_instruction(name, "ram", entry + 11U,
                                       operation(PcodeOpcode::cbranch, std::nullopt,
                                                 {storage("const", entry + 15U), caller_flags_condition}),
                                       conditional_flow("ram", entry + 15U)),
             one_operation_instruction(name, "ram", entry + 12U,
                                       operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                       return_flow()),
             one_operation_instruction(name, "ram", entry + 15U,
                                       operation(PcodeOpcode::bool_and, storage("unique", 0xa0U, 1U),
                                                 {caller_type_condition, caller_flags_condition})),
             one_operation_instruction(name, "ram", entry + 16U,
                                       operation(PcodeOpcode::bool_negate, storage("unique", 0xa8U, 1U),
                                                 {storage("unique", 0xa0U, 1U)})),
             one_operation_instruction(name, "ram", entry + 17U,
                                       operation(PcodeOpcode::cbranch, std::nullopt,
                                                 {storage("const", entry + 21U, 8U), storage("unique", 0xa8U, 1U)}),
                                       conditional_flow("ram", entry + 21U)),
             // The call remains reachable when both earlier tag tests are true; the false branch goes to a return.
             one_operation_instruction(name, "ram", entry + 18U,
                                       operation(PcodeOpcode::call, std::nullopt,
                                                 {storage("const", target_entry)}), call_flow),
             one_operation_instruction(name, "ram", entry + 19U,
                                       operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                       return_flow()),
             one_operation_instruction(name, "ram", entry + 21U,
                                       operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                       return_flow())});
    };
    const auto first_caller = make_nested_caller("nested_context_y", first_caller_entry, 1U, 3U);
    const auto second_caller = make_nested_caller("nested_context_z", second_caller_entry, 2U, 4U);

    GlobalDataFlowService service;
    const auto target_graph = service.build_function(target);
    ASSERT_TRUE(target_graph);
    const auto first_caller_graph = service.build_function(first_caller);
    const auto second_caller_graph = service.build_function(second_caller);
    ASSERT_TRUE(first_caller_graph);
    ASSERT_TRUE(second_caller_graph);
    const auto& first_call_guard = (*first_caller_graph)->operation_guards.at(
        (*first_caller_graph)->call_boundaries.front().operation);
    EXPECT_FALSE(first_call_guard.typed_alternatives_complete)
        << "The final compound predicate is not flattened into fabricated atomic facts.";
    EXPECT_TRUE(first_call_guard.typed_route_coverage_complete)
        << "The control-flow route is still enumerated, so earlier exact tag atoms can reject contradictions.";
    ASSERT_EQ(first_call_guard.typed_alternatives->size(), 1U);
    EXPECT_FALSE(first_call_guard.typed_alternatives->front().complete)
        << "Unsupported compound conditions mark the route's predicate summary incomplete.";
    EXPECT_EQ(first_call_guard.typed_alternatives->front().atoms.size(), 2U)
        << "Known same-object tag facts must survive an unsupported conjunct on the route.";
    /// Summarizes the exact graph links used by typed guard matching for failure diagnostics.
    /// @param graph Local graph owning each operation, value, and access in the guard.
    /// @param guard Typed local CFG routes returned by the builder.
    /// @param base Object storage whose tag LOADs should participate in the predicate.
    /// @return Compact route, comparison, value-width, and exact-load-match summary for a test failure.
    const auto typed_guard_summary = [](const GlobalDfgLocalGraph& graph, const GlobalDfgGuardResult& guard,
                                        const StorageLocation& base) {
        std::ostringstream output;
        if (!guard.typed_alternatives)
            return std::string{"<no typed routes>"};
        for (std::size_t route_index = 0U; route_index < guard.typed_alternatives->size(); ++route_index) {
            output << "route" << route_index << '[';
            for (const auto& atom : (*guard.typed_alternatives)[route_index].atoms) {
                const auto& predicate = atom.predicate;
                const auto comparison = std::ranges::find(graph.operations, predicate.comparison_operation.value_or(0U),
                                                          &GlobalDfgOperation::id);
                const auto left = std::ranges::find(graph.values, predicate.left_value, &GlobalDfgValue::id);
                const auto right = predicate.right_value
                                       ? std::ranges::find(graph.values, *predicate.right_value,
                                                           &GlobalDfgValue::id)
                                       : graph.values.end();
                const auto matching_load = std::ranges::find_if(graph.memory_accesses, [&](const auto& access) {
                    return !access.is_write && access.normalized_base == base &&
                           access.content_value == predicate.left_value;
                });
                output << static_cast<unsigned>(std::to_underlying(predicate.predicate)) << ':'
                       << predicate.comparison_operation.value_or(0U)
                       << ':' << predicate.left_value << ':' << predicate.right_value.value_or(0U) << ':'
                       << predicate.left_width_bits << '/' << predicate.right_width_bits << ":op="
                       << (comparison != graph.operations.end()) << ":left="
                       << (left == graph.values.end()
                               ? "missing"
                               : std::to_string(std::to_underlying(left->kind)) + "/" +
                                     (left->storage ? std::to_string(left->storage->size) : "no-storage") + "/" +
                                     (left->constant_value ? std::to_string(*left->constant_value) : "no-constant"))
                       << ":right="
                       << (right == graph.values.end()
                               ? "missing"
                               : std::to_string(std::to_underlying(right->kind)) + "/" +
                                     (right->storage ? std::to_string(right->storage->size) : "no-storage") + "/" +
                                     (right->constant_value ? std::to_string(*right->constant_value) : "no-constant"))
                       << ":load="
                       << (matching_load == graph.memory_accesses.end()
                               ? "missing"
                               : matching_load->normalized_offset
                                     ? std::to_string(*matching_load->normalized_offset)
                                     : "unknown-offset")
                       << ';';
            }
            output << ']';
        }
        return output.str();
    };
    const auto first_access = std::ranges::find_if((*target_graph)->memory_accesses, [](const auto& access) {
        return !access.is_write && access.normalized_offset == 0x50;
    });
    const auto second_access = std::ranges::find_if((*target_graph)->memory_accesses, [](const auto& access) {
        return !access.is_write && access.normalized_offset == 0x60;
    });
    ASSERT_NE(first_access, (*target_graph)->memory_accesses.end());
    ASSERT_NE(second_access, (*target_graph)->memory_accesses.end());
    const auto first_contexts = service.find_contexts_of_access(target.function.key, first_access->id);
    const auto second_contexts = service.find_contexts_of_access(target.function.key, second_access->id);
    ASSERT_TRUE(first_contexts);
    ASSERT_TRUE(second_contexts);
    ASSERT_EQ(first_contexts->contexts.size(), 1U)
        << "target_guard=" << (*target_graph)->operation_guards.at(first_access->operation).expression
        << "; caller_guard="
        << (*first_caller_graph)->operation_guards.at((*first_caller_graph)->call_boundaries.front().operation).expression
        << "; local route coverage="
        << (*target_graph)->operation_guards.at(first_access->operation).typed_route_coverage_complete
        << "; local typed routes="
        << (*target_graph)->operation_guards.at(first_access->operation).typed_alternatives->size()
        << "; local atoms="
        << (*target_graph)->operation_guards.at(first_access->operation).typed_alternatives->front().atoms.size()
        << "; caller route coverage=" << first_call_guard.typed_route_coverage_complete
        << "; caller typed routes=" << first_call_guard.typed_alternatives->size()
        << "; caller atoms=" << first_call_guard.typed_alternatives->front().atoms.size()
        << "; local typed values="
        << typed_guard_summary(**target_graph,
                               (*target_graph)->operation_guards.at(first_access->operation), object)
        << "; caller typed values=" << typed_guard_summary(**first_caller_graph, first_call_guard, object)
        << "; filtered=" << first_contexts->filtered_incompatible_contexts;
    ASSERT_EQ(second_contexts->contexts.size(), 1U)
        << "target_guard=" << (*target_graph)->operation_guards.at(second_access->operation).expression
        << "; caller_guard="
        << (*second_caller_graph)->operation_guards.at((*second_caller_graph)->call_boundaries.front().operation).expression
        << "; filtered=" << second_contexts->filtered_incompatible_contexts;
    EXPECT_EQ(first_contexts->filtered_incompatible_contexts, 1U);
    EXPECT_EQ(second_contexts->filtered_incompatible_contexts, 1U);
    EXPECT_EQ(first_contexts->contexts.front().compatibility, GlobalDfgContextCompatibility::compatible);
    EXPECT_EQ(second_contexts->contexts.front().compatibility, GlobalDfgContextCompatibility::compatible);
    EXPECT_TRUE(first_contexts->contexts.front().caller_guard.find("const:1:4") != std::string::npos);
    EXPECT_TRUE(first_contexts->contexts.front().caller_guard.find("const:3:4") != std::string::npos);
    EXPECT_TRUE(second_contexts->contexts.front().caller_guard.find("const:2:4") != std::string::npos);
    EXPECT_TRUE(second_contexts->contexts.front().caller_guard.find("const:4:4") != std::string::npos);
}

/// Verifies a prototype return register does not become an input to an unmodified raw RETURN operation.
/// The local operation snapshot records only the raw Low P-code operands supplied to the builder.
TEST(GlobalDfgLocalGraph, ReturnDoesNotGainPrototypeOperands) {
    auto input = function_input(
        "raw_return", "ram", 0x4e00U,
        {one_operation_instruction("raw_return", "ram", 0x4e00U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}),
                                   return_flow())});
    input.function.signature.emplace();
    input.function.signature->return_type = DataTypeId{"wide_result"};
    input.function.signature->return_storage.push_back(storage("register", 0U, 8U));
    input.function.signature->parameters.push_back(
        FunctionParameter{"argument", DataTypeId{"pointer"}, {storage("register", 0x08U)}, 0U, true, {}, "p0"});
    GlobalDataFlowService service;
    const auto graph = service.build_function(input);
    ASSERT_TRUE(graph);
    ASSERT_EQ((*graph)->operations.size(), 1U);
    EXPECT_EQ((*graph)->operations.front().low_pcode.opcode, PcodeOpcode::return_op);
    EXPECT_EQ((*graph)->operations.front().low_pcode.inputs,
              std::vector<StorageLocation>{storage("const", 0U)});
}

/// Verifies an unusual machine register is retained as a real local input without an ABI guess.
/// The service must not mark an unconfigured register unused merely because it is outside a common calling convention.
TEST(GlobalDfgLocalGraph, UnknownAbiStillReportsMachineInput) {
    const auto unusual_register = storage("register", 0x150U, 8U);
    auto input = function_input(
        "nonstandard_register", "ram", 0x4f00U,
        {one_operation_instruction("nonstandard_register", "ram", 0x4f00U,
                                   operation(PcodeOpcode::copy, storage("register", 0U), {unusual_register})),
         one_operation_instruction("nonstandard_register", "ram", 0x4f01U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    const auto graph = service.build_function(input);
    ASSERT_TRUE(graph);
    const auto summary = service.local_may_read_input(input.function.key, unusual_register);
    ASSERT_TRUE(summary);
    EXPECT_EQ(summary->state, GlobalDfgProofState::must);
    EXPECT_NE(std::ranges::find((*graph)->local_input_reads, unusual_register,
                                &GlobalDfgLocalInputRead::storage),
              (*graph)->local_input_reads.end());
}

/// Verifies an unknown CALL cannot leak a pre-call register definition into a subsequent local consumer.
/// A demanded call-effect value is preserved in the graph and the resolver keeps an unresolved post-call alternative.
TEST(GlobalDfgCallBoundary, UnknownCallCannotLeakOldRegisterValue) {
    constexpr std::uint64_t entry = 0x5000U;
    const auto rcx = storage("register", 0x08U);
    const auto rax = storage("register", 0U);
    auto input = function_input(
        "call_clobber", "ram", entry,
        {one_operation_instruction("call_clobber", "ram", entry,
                                   operation(PcodeOpcode::copy, rcx, {storage("const", 100U)})),
         one_operation_instruction("call_clobber", "ram", entry + 1U,
                                   operation(PcodeOpcode::call, std::nullopt,
                                             {storage("const", 0x9900U)}),
                                   FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, 0x9900U},
                                            std::nullopt, true, false}),
         one_operation_instruction("call_clobber", "ram", entry + 2U,
                                   operation(PcodeOpcode::copy, rax, {rcx})),
         one_operation_instruction("call_clobber", "ram", entry + 3U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    const auto graph = service.build_function(input);
    ASSERT_TRUE(graph);
    ASSERT_TRUE(std::ranges::any_of((*graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::call_effect && value.storage == rcx;
    }));
    const auto use = std::ranges::find_if((*graph)->operations, [&](const auto& operation) {
        return operation.low_pcode.output == std::optional<StorageLocation>{rax};
    });
    ASSERT_NE(use, (*graph)->operations.end());
    const auto output = service.resolve_value_at(
        input.function.key, GlobalDfgProgramPoint{use->id, GlobalDfgPointPosition::before},
        GlobalDfgLocation{rcx, false, {}});
    ASSERT_TRUE(output);
    EXPECT_TRUE(output->has_unresolved_remainder);
    EXPECT_TRUE(std::ranges::any_of(output->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::unknown;
    }));
    EXPECT_FALSE(std::ranges::any_of(output->alternatives, [](const auto& alternative) {
        return alternative.value.constant_value == std::optional<std::uint64_t>{100U};
    })) << "the value assigned before the unknown call cannot reach its post-call use";
    GlobalDfgQueryPolicy exhausted_call_budget;
    exhausted_call_budget.maximum_call_depth = 0U;
    const auto limited = service.resolve_value_at(
        input.function.key, GlobalDfgProgramPoint{use->id, GlobalDfgPointPosition::before},
        GlobalDfgLocation{rcx, false, {}}, exhausted_call_budget);
    ASSERT_TRUE(limited);
    EXPECT_TRUE(limited->has_unresolved_remainder);
    EXPECT_EQ(limited->incomplete_reason, "call_depth_or_cycle");
    EXPECT_FALSE(std::ranges::any_of(limited->alternatives, [](const auto& alternative) {
        return alternative.value.constant_value == std::optional<std::uint64_t>{100U};
    })) << "budget exhaustion stops at the call effect and cannot revive a pre-call value";
}

/// Verifies a loop-carried input receives a PHI with distinct initial and back-edge identities and resolves finitely.
/// The query budget assertion protects callers from cyclic reaching-definition recursion.
TEST(GlobalDfgLocalGraph, LoopPhiRetainsBackEdgeAndTerminates) {
    constexpr std::uint64_t entry = 0x5100U;
    const auto rcx = storage("register", 0x08U);
    const auto condition = storage("register", 0x90U, 1U);
    auto input = function_input(
        "loop_phi", "ram", entry,
        {one_operation_instruction("loop_phi", "ram", entry,
                                   operation(PcodeOpcode::copy, rcx, {storage("const", 0U)})),
         one_operation_instruction("loop_phi", "ram", entry + 1U,
                                   operation(PcodeOpcode::branch, std::nullopt,
                                             {storage("const", entry + 2U)}),
                                   branch_flow("ram", entry + 2U)),
         one_operation_instruction("loop_phi", "ram", entry + 2U,
                                   operation(PcodeOpcode::int_add, rcx,
                                             {rcx, storage("const", 1U)})),
         one_operation_instruction("loop_phi", "ram", entry + 3U,
                                   operation(PcodeOpcode::int_equal, condition,
                                             {rcx, storage("const", 3U)})),
         one_operation_instruction("loop_phi", "ram", entry + 4U,
                                   operation(PcodeOpcode::cbranch, std::nullopt,
                                             {storage("const", entry + 6U), condition}),
                                   conditional_flow("ram", entry + 6U)),
         one_operation_instruction("loop_phi", "ram", entry + 5U,
                                   operation(PcodeOpcode::branch, std::nullopt,
                                             {storage("const", entry + 2U)}),
                                   branch_flow("ram", entry + 2U)),
         one_operation_instruction("loop_phi", "ram", entry + 6U,
                                   operation(PcodeOpcode::copy, storage("register", 0U), {rcx})),
         one_operation_instruction("loop_phi", "ram", entry + 7U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    const auto graph = service.build_function(input);
    ASSERT_TRUE(graph);
    EXPECT_TRUE((*graph)->dominance_complete);
    EXPECT_FALSE((*graph)->post_dominance_complete)
        << "A loop can diverge, so terminating-path post-dominators carry an incomplete marker";
    const auto phi = std::ranges::find_if((*graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::phi && value.storage == rcx;
    });
    ASSERT_NE(phi, (*graph)->values.end());
    ASSERT_EQ(phi->inputs.size(), 2U);
    ASSERT_EQ(phi->phi_incoming_edges.size(), 2U);
    EXPECT_NE(phi->phi_incoming_edges[0], phi->phi_incoming_edges[1]);
    const auto increment = std::ranges::find_if((*graph)->operations, [](const auto& operation) {
        return operation.low_pcode.opcode == PcodeOpcode::int_add;
    });
    ASSERT_NE(increment, (*graph)->operations.end());
    const auto reaching = service.resolve_value_at(
        input.function.key, GlobalDfgProgramPoint{increment->id, GlobalDfgPointPosition::before},
        GlobalDfgLocation{rcx, false, {}});
    ASSERT_TRUE(reaching);
    EXPECT_LT(reaching->visited_states, 32U);
}

/// Verifies a changed Low P-code body publishes a new immutable graph version and a slice budget reports truncation.
/// The retained old handle remains a valid snapshot after publication of the replacement body.
TEST(GlobalDfgIncremental, BodyMutationPublishesNewSnapshotAndBudgetIsExplicit) {
    constexpr std::uint64_t entry = 0x5200U;
    const auto rax = storage("register", 0U);
    auto input = function_input(
        "mutable_body", "ram", entry,
        {one_operation_instruction("mutable_body", "ram", entry,
                                   operation(PcodeOpcode::copy, rax, {storage("const", 1U)})),
         one_operation_instruction("mutable_body", "ram", entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    const auto original = service.build_function(input);
    ASSERT_TRUE(original);
    input.body_revision = 2U;
    input.instructions.front().pcode.operations.front().inputs.front() = storage("const", 2U);
    const auto replacement = service.build_function(input);
    ASSERT_TRUE(replacement);
    EXPECT_GT((*replacement)->graph_version, (*original)->graph_version);
    EXPECT_NE(replacement->get(), original->get());
    EXPECT_EQ((*original)->operations.front().low_pcode.inputs.front().offset, 1U);
    EXPECT_EQ((*replacement)->operations.front().low_pcode.inputs.front().offset, 2U);

    GlobalDfgQueryPolicy policy;
    policy.maximum_visited_states = 1U;
    const auto slice = service.backward_slice(
        GlobalDfgSliceOrigin{input.function.key, (*replacement)->operations.front().id, true}, policy);
    EXPECT_TRUE(slice.incomplete);
    EXPECT_EQ(slice.incomplete_reason, "visited_state_budget");
}

/// Verifies concurrent target publication and state queries observe whole target-set revisions.
/// Each result must be either the complete preserving target or an explicit unknown from the clobbering target.
TEST(GlobalDfgIncremental, SnapshotConsistency) {
    constexpr std::uint64_t caller_entry = 0x6a00U;
    constexpr std::uint64_t preserving_entry = 0x6b00U;
    constexpr std::uint64_t writing_entry = 0x6c00U;
    const auto rcx = storage("register", 0x08U);
    const auto target_value = storage("unique", 0x38U);
    FlowInfo flow;
    flow.kind = FlowKind::indirect_call;
    flow.indirect_target = target_value;
    const auto caller = function_input(
        "snapshot_caller", "ram", caller_entry,
        {one_operation_instruction("snapshot_caller", "ram", caller_entry,
                                   operation(PcodeOpcode::copy, rcx, {storage("const", 0x77U)})),
         one_operation_instruction("snapshot_caller", "ram", caller_entry + 1U,
                                   operation(PcodeOpcode::call_ind, std::nullopt, {target_value}), flow),
         one_operation_instruction("snapshot_caller", "ram", caller_entry + 2U,
                                   operation(PcodeOpcode::copy, storage("register", 0U), {rcx})),
         one_operation_instruction("snapshot_caller", "ram", caller_entry + 3U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    const auto preserving = function_input(
        "snapshot_preserving", "ram", preserving_entry,
        {one_operation_instruction("snapshot_preserving", "ram", preserving_entry,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    const auto writing = function_input(
        "snapshot_writing", "ram", writing_entry,
        {one_operation_instruction("snapshot_writing", "ram", writing_entry,
                                   operation(PcodeOpcode::copy, rcx, {storage("const", 0x99U)})),
         one_operation_instruction("snapshot_writing", "ram", writing_entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    ASSERT_TRUE(service.build_function(preserving));
    ASSERT_TRUE(service.build_function(writing));
    const auto caller_graph = service.build_function(caller);
    ASSERT_TRUE(caller_graph);
    const auto call = std::ranges::find_if((*caller_graph)->call_boundaries, [](const auto& boundary) {
        return boundary.kind == GlobalDfgCallKind::indirect;
    });
    ASSERT_NE(call, (*caller_graph)->call_boundaries.end());
    ASSERT_TRUE(service.update_call_targets(call->id, {preserving.function.key}, false));

    std::atomic<std::size_t> invalid_results{};
    std::atomic<std::size_t> observations{};
    std::latch writer_started{1U};
    std::jthread writer([&] {
        writer_started.count_down();
        for (std::size_t index = 0; index < 128U; ++index) {
            const auto& target = index % 2U == 0U ? writing.function.key : preserving.function.key;
            if (!service.update_call_targets(call->id, {target}, false))
                invalid_results.fetch_add(1U, std::memory_order_relaxed);
            std::this_thread::yield();
        }
    });
    writer_started.wait();
    for (std::size_t index = 0; index < 128U; ++index) {
        const auto result = service.resolve_call_output(call->id, GlobalDfgLocation{rcx, false, {}});
        if (!result) {
            invalid_results.fetch_add(1U, std::memory_order_relaxed);
            continue;
        }
        observations.fetch_add(1U, std::memory_order_relaxed);
        const bool has_unknown = std::ranges::any_of(result->alternatives, [](const auto& alternative) {
            return alternative.value.kind == GlobalDfgValueKind::unknown;
        });
        // Atomic target snapshots may select either revision, but never a partial mixture of both candidates.
        if (result->has_unresolved_remainder != has_unknown || result->alternatives.size() != 1U)
            invalid_results.fetch_add(1U, std::memory_order_relaxed);
    }
    writer.join();
    EXPECT_EQ(observations.load(std::memory_order_relaxed), 128U);
    EXPECT_EQ(invalid_results.load(std::memory_order_relaxed), 0U);
}

/// Verifies portable snapshots deterministically rebuild graphs and call overlays with transactional failure behavior.
/// The round trip must preserve interprocedural answers, while malformed data must leave the destination service live.
TEST(GlobalDfgPersistence, PersistenceReload) {
    constexpr std::uint64_t caller_entry = 0x6d00U;
    constexpr std::uint64_t callee_entry = 0x6e00U;
    const auto rcx = storage("register", 0x08U);
    const auto rax = storage("register", 0x00U);
    const auto target_value = storage("unique", 0x48U);
    FlowInfo indirect_call;
    indirect_call.kind = FlowKind::indirect_call;
    indirect_call.indirect_target = target_value;
    const auto caller = function_input(
        "portable_caller", "ram", caller_entry,
        {one_operation_instruction("portable_caller", "ram", caller_entry,
                                   operation(PcodeOpcode::copy, rcx, {storage("const", 0x77U)})),
         one_operation_instruction("portable_caller", "ram", caller_entry + 1U,
                                   operation(PcodeOpcode::call_ind, std::nullopt, {target_value}), indirect_call),
         one_operation_instruction("portable_caller", "ram", caller_entry + 2U,
                                   operation(PcodeOpcode::copy, rax, {rcx})),
         one_operation_instruction("portable_caller", "ram", caller_entry + 3U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    const auto callee = function_input(
        "portable_callee", "ram", callee_entry,
        {one_operation_instruction("portable_callee", "ram", callee_entry,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});

    GlobalDataFlowService original;
    const auto machine_data_revision = original.replace_machine_data(
        {GlobalDfgMachineDataRegion{Address{AddressSpaceId{"ram"}, 0x7a000U},
                                    {0x00U, 0x20U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U}, true, false},
         GlobalDfgMachineDataRegion{Address{AddressSpaceId{"ram"}, 0x7a100U}, {0xaaU}, true, false,
                                    false, false}},
        {GlobalDfgMachineDataRelocation{Address{AddressSpaceId{"ram"}, 0x7a000U}, 8U,
                                        Address{AddressSpaceId{"ram"}, 0x7b000U}, 0,
                                        GlobalDfgRelocationKind::absolute}});
    ASSERT_TRUE(machine_data_revision);
    ASSERT_TRUE(original.build_function(callee));
    const auto original_caller = original.build_function(caller);
    ASSERT_TRUE(original_caller);
    const auto original_call = std::ranges::find_if((*original_caller)->call_boundaries, [](const auto& boundary) {
        return boundary.kind == GlobalDfgCallKind::indirect;
    });
    ASSERT_NE(original_call, (*original_caller)->call_boundaries.end());
    ASSERT_TRUE(original.update_call_targets(original_call->id, {callee.function.key}, false));
    const auto encoded = original.save_portable_snapshot();
    ASSERT_TRUE(encoded);
    const auto repeated_encoding = original.save_portable_snapshot();
    ASSERT_TRUE(repeated_encoding);
    EXPECT_EQ(*repeated_encoding, *encoded);

    GlobalDataFlowService restored;
    ASSERT_TRUE(restored.load_portable_snapshot(*encoded));
    const auto image_read = restored.read_machine_data(
        Address{AddressSpaceId{"ram"}, 0x7a000U}, 8U,
        GlobalDfgMachineDataReadPolicy{8U, std::nullopt});
    ASSERT_TRUE(image_read);
    ASSERT_TRUE(image_read->complete);
    ASSERT_EQ(image_read->relocations.size(), 1U);
    EXPECT_EQ(image_read->relocations.front().target,
              (std::optional<Address>{Address{AddressSpaceId{"ram"}, 0x7b000U}}));
    EXPECT_EQ(image_read->relocations.front().kind, GlobalDfgRelocationKind::absolute);
    const auto unreadable_image_read = restored.read_machine_data(
        Address{AddressSpaceId{"ram"}, 0x7a100U}, 1U,
        GlobalDfgMachineDataReadPolicy{1U, std::nullopt});
    ASSERT_TRUE(unreadable_image_read);
    EXPECT_FALSE(unreadable_image_read->complete);
    ASSERT_EQ(unreadable_image_read->chunks.size(), 1U);
    EXPECT_FALSE(unreadable_image_read->chunks.front().readable)
        << "Portable snapshots must preserve no-read permissions instead of restoring legacy readability.";
    const auto restored_caller = restored.get_local_graph(caller.function.key);
    ASSERT_TRUE(restored_caller);
    const auto restored_call = std::ranges::find_if((*restored_caller)->call_boundaries, [](const auto& boundary) {
        return boundary.kind == GlobalDfgCallKind::indirect;
    });
    ASSERT_NE(restored_call, (*restored_caller)->call_boundaries.end());
    const auto original_output = original.resolve_call_output(original_call->id, GlobalDfgLocation{rcx, false, {}});
    const auto restored_output = restored.resolve_call_output(restored_call->id, GlobalDfgLocation{rcx, false, {}});
    ASSERT_TRUE(original_output);
    ASSERT_TRUE(restored_output);
    EXPECT_FALSE(restored_output->has_unresolved_remainder);
    ASSERT_EQ(restored_output->alternatives.size(), 1U);
    EXPECT_EQ(restored_output->alternatives.front().value.kind,
              original_output->alternatives.front().value.kind);
    EXPECT_EQ(restored_output->alternatives.front().value.value_id,
              original_output->alternatives.front().value.value_id);

    const auto before_rejected_load = restored.resolve_call_output(
        restored_call->id, GlobalDfgLocation{rcx, false, {}});
    const auto rejected = restored.load_portable_snapshot("{\"schemaVersion\":99}");
    EXPECT_FALSE(rejected);
    const auto after_rejected_load = restored.resolve_call_output(
        restored_call->id, GlobalDfgLocation{rcx, false, {}});
    ASSERT_TRUE(before_rejected_load);
    ASSERT_TRUE(after_rejected_load);
    EXPECT_EQ(after_rejected_load->alternatives.size(), before_rejected_load->alternatives.size());
    EXPECT_EQ(after_rejected_load->alternatives.front().value.value_id,
              before_rejected_load->alternatives.front().value.value_id);
}

/// Verifies atomic access metadata survives schema-v6 persistence and defaults conservatively when loading schema v5.
/// A legacy snapshot had no atomicity bit, so reload must not invent one for older ordinary memory operations.
TEST(GlobalDfgPersistence, AtomicAccessMetadataRoundTripsAndLegacySnapshotsDefaultIt) {
    constexpr std::uint64_t entry = 0x6f00U;
    auto input = function_input("portable_atomic_access", "ram", entry, {
        one_operation_instruction("portable_atomic_access", "ram", entry,
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), storage("const", 0x9000U, 8U),
                       storage("register", 0x08U, 4U)}, memory_space("ram"), false, true)),
        one_operation_instruction("portable_atomic_access", "ram", entry + 1U,
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), storage("const", 0x9004U, 8U),
                       storage("register", 0x10U, 4U)}, memory_space("ram"), true, false)),
        one_operation_instruction("portable_atomic_access", "ram", entry + 2U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });

    GlobalDataFlowService service;
    const auto graph = service.build_function(input);
    ASSERT_TRUE(graph) << graph.error().message;
    ASSERT_EQ((*graph)->memory_accesses.size(), 2U);
    EXPECT_TRUE((*graph)->memory_accesses[0].atomic_access);
    EXPECT_FALSE((*graph)->memory_accesses[0].volatile_access);
    EXPECT_TRUE((*graph)->memory_accesses[1].volatile_access);
    EXPECT_FALSE((*graph)->memory_accesses[1].atomic_access);

    const auto encoded = service.save_portable_snapshot();
    ASSERT_TRUE(encoded) << encoded.error().message;
    EXPECT_NE(encoded->find("\"schemaVersion\":6"), std::string::npos);
    EXPECT_NE(encoded->find("\"atomicAccess\":true"), std::string::npos);
    const auto decoded = decode_global_dfg_snapshot(*encoded);
    ASSERT_TRUE(decoded) << decoded.error().message;
    const auto& restored_operations = decoded->functions.front().instructions.front().pcode.operations;
    ASSERT_EQ(restored_operations.size(), 1U);
    EXPECT_TRUE(restored_operations.front().atomic_access);

    auto legacy_v5 = *encoded;
    const auto schema_marker = legacy_v5.find("\"schemaVersion\":6");
    ASSERT_NE(schema_marker, std::string::npos);
    legacy_v5.replace(schema_marker, std::string{"\"schemaVersion\":6"}.size(), "\"schemaVersion\":5");
    // The migration fixture emulates a v5 producer, which had no atomicAccess property in operation records.
    for (const auto property : {std::string{"\"atomicAccess\":true,"},
                                std::string{"\"atomicAccess\":false,"}}) {
        std::size_t property_position{};
        while ((property_position = legacy_v5.find(property)) != std::string::npos)
            legacy_v5.erase(property_position, property.size());
    }
    const auto legacy_decoded = decode_global_dfg_snapshot(legacy_v5);
    ASSERT_TRUE(legacy_decoded) << legacy_decoded.error().message;
    const auto& legacy_operations = legacy_decoded->functions.front().instructions.front().pcode.operations;
    ASSERT_EQ(legacy_operations.size(), 1U);
    EXPECT_FALSE(legacy_operations.front().atomic_access)
        << "Schema-v5 inputs have no atomic fact and must retain the historical ordinary-access default.";
}

/// Verifies exact image coverage, relocation provenance, hard bounds, and stale revision rejection.
/// Unmapped bytes stay absent so analyses cannot mistake loader gaps or zero-filled placeholders for evidence.
TEST(GlobalDfgMachineData, ReadsMappedChunksAndPreservesRelocations) {
    telemetry::SpanCaptureScope spans;
    GlobalDataFlowService service;
    const auto published = service.replace_machine_data(
        {GlobalDfgMachineDataRegion{Address{AddressSpaceId{"ram"}, 0xa000U}, {0x10U, 0x11U, 0x12U, 0x13U},
                                    true, false},
         GlobalDfgMachineDataRegion{Address{AddressSpaceId{"ram"}, 0xa004U}, {0x14U, 0x15U, 0x16U, 0x17U},
                                    true, false}},
        {GlobalDfgMachineDataRelocation{Address{AddressSpaceId{"ram"}, 0xa004U}, 4U,
                                        Address{AddressSpaceId{"ram"}, 0x1234U}, -4,
                                        GlobalDfgRelocationKind::absolute}});
    ASSERT_TRUE(published);
    const auto inventory = service.get_function_inventory_snapshot();
    EXPECT_EQ(inventory.machine_data_snapshot_version, *published);

    const auto partial = service.read_machine_data(Address{AddressSpaceId{"ram"}, 0xa002U}, 8U,
                                                    GlobalDfgMachineDataReadPolicy{16U, *published});
    ASSERT_TRUE(partial);
    EXPECT_FALSE(partial->complete);
    EXPECT_EQ(partial->mapped_byte_count, 6U);
    ASSERT_EQ(partial->chunks.size(), 2U);
    EXPECT_EQ(partial->chunks[0].request_offset, 0U);
    EXPECT_EQ(partial->chunks[0].bytes, (std::vector<std::uint8_t>{0x12U, 0x13U}));
    EXPECT_EQ(partial->chunks[1].request_offset, 2U);
    EXPECT_EQ(partial->chunks[1].bytes, (std::vector<std::uint8_t>{0x14U, 0x15U, 0x16U, 0x17U}));
    ASSERT_EQ(partial->relocations.size(), 1U);
    EXPECT_EQ(partial->relocations.front().place.offset, 0xa004U);
    EXPECT_TRUE(partial->chunks[0].read_only);
    EXPECT_FALSE(partial->chunks[0].executable);

    const auto complete = service.read_machine_data(Address{AddressSpaceId{"ram"}, 0xa002U}, 6U,
                                                    GlobalDfgMachineDataReadPolicy{16U, *published});
    ASSERT_TRUE(complete);
    EXPECT_TRUE(complete->complete);
    EXPECT_EQ(complete->mapped_byte_count, 6U);

    const auto excessive = service.read_machine_data(Address{AddressSpaceId{"ram"}, 0xa000U}, 5U,
                                                     GlobalDfgMachineDataReadPolicy{4U, *published});
    EXPECT_FALSE(excessive);
    EXPECT_EQ(excessive.error().code, DiagnosticCode::invalid_argument);

    const auto cleared = service.replace_machine_data({});
    ASSERT_TRUE(cleared);
    const auto stale = service.read_machine_data(Address{AddressSpaceId{"ram"}, 0xa000U}, 1U,
                                                 GlobalDfgMachineDataReadPolicy{4U, *published});
    EXPECT_FALSE(stale);
    EXPECT_EQ(stale.error().code, DiagnosticCode::invalid_argument);
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "global_dfg.service.replace_machine_data" && span.outcome == "ok";
    }));
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "global_dfg.query.read_machine_data" && span.outcome == "partial";
    })) << "Image gaps must be reflected as partial coverage without exposing raw bytes in telemetry.";
}

/// Verifies the service can expose every installed data range as digest-only provenance under one revision pin.
/// Input order is canonicalized, byte or relocation mutations change the inventory digest, and stale callers fail.
TEST(GlobalDfgMachineData, PublishesDeterministicDigestOnlyInventory) {
    telemetry::SpanCaptureScope spans;
    GlobalDataFlowService service;
    const GlobalDfgMachineDataRegion first_region{Address{AddressSpaceId{"ram"}, 0xa100U},
                                                  {0x01U, 0x02U, 0x03U, 0x04U,
                                                   0x05U, 0x06U, 0x07U, 0x08U}, true, false, false, false};
    const GlobalDfgMachineDataRegion second_region{Address{AddressSpaceId{"ram"}, 0xa110U},
                                                   {0x10U, 0x20U, 0x30U, 0x40U}, false, true, false};
    const GlobalDfgMachineDataRelocation relocation{Address{AddressSpaceId{"ram"}, 0xa100U}, 4U,
                                                    Address{AddressSpaceId{"ram"}, 0xb200U}, 8,
                                                    GlobalDfgRelocationKind::absolute};

    const auto published = service.replace_machine_data({second_region, first_region}, {relocation});
    ASSERT_TRUE(published);
    const auto initial = service.get_machine_data_manifest(*published);
    ASSERT_TRUE(initial);
    EXPECT_EQ(initial->snapshot_version, *published);
    EXPECT_EQ(initial->mapped_byte_count, 12U);
    ASSERT_EQ(initial->regions.size(), 2U);
    EXPECT_EQ(initial->regions.front().start.offset, 0xa100U)
        << "The manifest orders regions by address instead of by provider insertion order.";
    EXPECT_TRUE(initial->regions.front().content_id.starts_with("gdf-machine-data-region-sha256-v1-"));
    EXPECT_TRUE(initial->regions.front().relocation_normalized_content_id.starts_with(
        "gdf-machine-data-region-relocation-normalized-sha256-v1-"));
    EXPECT_EQ(initial->regions.front().size_bytes, 8U);
    EXPECT_FALSE(initial->regions.front().readable);
    EXPECT_TRUE(initial->regions.back().readable);
    ASSERT_EQ(initial->relocations.size(), 1U);
    EXPECT_EQ(initial->relocations.front(), relocation);
    const auto initial_content_id = initial->content_id;
    EXPECT_TRUE(initial_content_id.starts_with("gdf-machine-data-inventory-sha256-v3-"));
    const auto initial_normalized_region_id = initial->regions.front().relocation_normalized_content_id;
    const auto unreadable_read = service.read_machine_data(
        first_region.start, 1U, GlobalDfgMachineDataReadPolicy{1U, *published});
    ASSERT_TRUE(unreadable_read);
    EXPECT_FALSE(unreadable_read->complete)
        << "The byte remains visible as provenance but does not satisfy a runtime memory read on a no-read page.";
    ASSERT_EQ(unreadable_read->chunks.size(), 1U);
    EXPECT_FALSE(unreadable_read->chunks.front().readable);

    const auto reordered = service.replace_machine_data({first_region, second_region}, {relocation});
    ASSERT_TRUE(reordered);
    const auto reordered_manifest = service.get_machine_data_manifest(*reordered);
    ASSERT_TRUE(reordered_manifest);
    EXPECT_EQ(reordered_manifest->content_id, initial_content_id)
        << "Equivalent bytes and relocations produce one inventory identity independent of insertion order.";
    const auto stale = service.get_machine_data_manifest(*published);
    EXPECT_FALSE(stale);
    EXPECT_EQ(stale.error().code, DiagnosticCode::invalid_argument)
        << "Snapshot mismatch uses the service's established stale-revision diagnostic category.";

    auto changed_region = first_region;
    changed_region.bytes.front() ^= 0xffU;
    ASSERT_TRUE(service.replace_machine_data({changed_region, second_region}, {relocation}));
    const auto changed_bytes_manifest = service.get_machine_data_manifest();
    ASSERT_TRUE(changed_bytes_manifest);
    EXPECT_NE(changed_bytes_manifest->content_id, initial_content_id)
        << "Exact mapped source-byte mutation changes the complete inventory identity.";
    EXPECT_EQ(changed_bytes_manifest->regions.front().relocation_normalized_content_id,
              initial_normalized_region_id)
        << "Changes confined to loader-owned relocation bytes do not perturb the normalized byte digest.";

    auto changed_unrelocated_byte = first_region;
    changed_unrelocated_byte.bytes.back() ^= 0xffU;
    ASSERT_TRUE(service.replace_machine_data({changed_unrelocated_byte, second_region}, {relocation}));
    const auto changed_unrelocated_manifest = service.get_machine_data_manifest();
    ASSERT_TRUE(changed_unrelocated_manifest);
    EXPECT_NE(changed_unrelocated_manifest->regions.front().relocation_normalized_content_id,
              initial_normalized_region_id)
        << "Mutations outside relocation slots remain visible in the rebase-comparable digest.";

    auto changed_permission = first_region;
    changed_permission.readable = true;
    ASSERT_TRUE(service.replace_machine_data({changed_permission, second_region}, {relocation}));
    const auto changed_permission_manifest = service.get_machine_data_manifest();
    ASSERT_TRUE(changed_permission_manifest);
    EXPECT_NE(changed_permission_manifest->content_id, initial_content_id)
        << "Read permission participates in the exact machine-data inventory identity.";

    auto changed_relocation = relocation;
    changed_relocation.addend += 1;
    ASSERT_TRUE(service.replace_machine_data({first_region, second_region}, {changed_relocation}));
    const auto changed_relocation_manifest = service.get_machine_data_manifest();
    ASSERT_TRUE(changed_relocation_manifest);
    EXPECT_NE(changed_relocation_manifest->content_id, initial_content_id)
        << "Loader relocation semantics are part of image-data identity even when placeholder bytes match.";
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        if (span.name != "global_dfg.query.get_machine_data_manifest" || span.outcome != "ok")
            return false;
        return std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
            return field.key == "recode.global_dfg.machine_data_region_count" &&
                   std::get_if<std::int64_t>(&field.value) && *std::get_if<std::int64_t>(&field.value) == 2;
        });
    })) << "The inventory query span exposes bounded counts without high-cardinality identities or source bytes.";
}

/// Measures indexed queries on a million-node local graph and a separate 128-function/127-call chain.
/// Cold/warm cache behavior, shared call-graph traversal, and process memory are recorded outside golden reports.
TEST(GlobalDfgScale, MillionNodeIndexedQueries) {
    constexpr std::uint64_t entry = 0x700000U;
    constexpr std::size_t operation_count = 500000U;
    constexpr std::size_t warm_query_count = 1000U;
    constexpr std::size_t call_graph_function_count = 128U;
    constexpr std::size_t call_graph_operations_per_function = 64U;
    const auto accumulator = storage("register", 0x08U);
    const auto constant = storage("const", 0x55U);

    // One large machine instruction keeps the stress fixture's metadata small while each Low P-code op still gets
    // its own operation and SSA output identity in the immutable graph.
    std::vector<PcodeOp> low_operations(operation_count,
                                        operation(PcodeOpcode::copy, accumulator, {constant}));
    auto machine_instruction = instruction(
        "million_node_indexed_query", Address{AddressSpaceId{"ram"}, entry}, std::move(low_operations));
    auto input = function_input("million_node_indexed_query", "ram", entry, {std::move(machine_instruction)});
    telemetry::SpanCaptureScope spans;
    GlobalDataFlowService service;

    const auto private_bytes_before = process_private_bytes();
    const auto build_started = std::chrono::steady_clock::now();
    const auto built = service.build_function(input);
    const auto build_elapsed = std::chrono::duration<double, std::milli>(
        std::chrono::steady_clock::now() - build_started).count();
    ASSERT_TRUE(built);
    const auto graph_node_count = (*built)->operations.size() + (*built)->values.size();
    ASSERT_GE(graph_node_count, 1000000U);
    ASSERT_EQ((*built)->operations.size(), operation_count);
    const GlobalDfgProgramPoint point{(*built)->operations.back().id, GlobalDfgPointPosition::after,
                                      (*built)->graph_version};
    const GlobalDfgLocation location{accumulator, false, {}};

    const auto cold_started = std::chrono::steady_clock::now();
    const auto cold_result = service.resolve_value_at(input.function.key, point, location);
    const auto cold_elapsed = std::chrono::duration<double, std::micro>(
        std::chrono::steady_clock::now() - cold_started).count();
    ASSERT_TRUE(cold_result);
    ASSERT_FALSE(cold_result->has_unresolved_remainder);
    ASSERT_EQ(cold_result->alternatives.size(), 1U);
    ASSERT_TRUE(cold_result->alternatives.front().value.value_id);

    const auto warm_started = std::chrono::steady_clock::now();
    for (std::size_t index = 0; index < warm_query_count; ++index) {
        const auto result = service.resolve_value_at(input.function.key, point, location);
        ASSERT_TRUE(result);
        ASSERT_FALSE(result->has_unresolved_remainder);
        ASSERT_EQ(result->alternatives.size(), 1U);
        EXPECT_EQ(result->alternatives.front().value.value_id,
                  cold_result->alternatives.front().value.value_id);
    }
    const auto warm_elapsed = std::chrono::duration<double, std::micro>(
        std::chrono::steady_clock::now() - warm_started).count();

    std::vector<bool> cache_hits;
    for (const auto& span : spans.spans()) {
        if (span.name != "global_dfg.query.resolve_value_at")
            continue;
        const auto attribute = std::ranges::find(span.attributes, "recode.global_dfg.query_cache_hit",
                                                 &telemetry::Field::key);
        ASSERT_NE(attribute, span.attributes.end());
        ASSERT_TRUE(std::holds_alternative<bool>(attribute->value));
        cache_hits.push_back(std::get<bool>(attribute->value));
    }
    ASSERT_EQ(cache_hits.size(), warm_query_count + 1U);
    EXPECT_FALSE(cache_hits.front());
    EXPECT_TRUE(std::ranges::all_of(cache_hits | std::views::drop(1U), std::identity{}));

    // Keep a second, many-function graph installed beside the large local graph so the query must use call indexes
    // and a bounded worklist across real function/call boundaries, not one oversized node vector alone.
    GlobalDataFlowService call_graph_service;
    std::optional<FunctionKey> call_graph_root;
    const auto call_graph_build_started = std::chrono::steady_clock::now();
    for (std::size_t function_index = 0; function_index < call_graph_function_count; ++function_index) {
        const auto function_entry = entry + 0x100000U + function_index * 0x100U;
        const auto function_name = "indexed_call_graph_" + std::to_string(function_index);
        std::vector<Instruction> instructions;
        instructions.reserve(call_graph_operations_per_function + 2U);
        for (std::size_t operation_index = 0; operation_index < call_graph_operations_per_function;
             ++operation_index) {
            instructions.push_back(one_operation_instruction(
                function_name, "ram", function_entry + operation_index,
                operation(PcodeOpcode::copy, storage("unique", 0x100U), {storage("const", 0x34U)})));
        }
        // Every nonterminal graph has one direct edge to its successor; the terminal graph anchors the chain.
        if (function_index + 1U < call_graph_function_count) {
            const auto next_entry = function_entry + 0x100U;
            instructions.push_back(one_operation_instruction(
                function_name, "ram", function_entry + call_graph_operations_per_function,
                operation(PcodeOpcode::call, std::nullopt, {storage("const", next_entry)}),
                FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, next_entry}, std::nullopt, true, false}));
            instructions.push_back(one_operation_instruction(
                function_name, "ram", function_entry + call_graph_operations_per_function + 1U,
                operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}), return_flow()));
        } else {
            instructions.push_back(one_operation_instruction(
                function_name, "ram", function_entry + call_graph_operations_per_function,
                operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}), return_flow()));
        }
        auto function = function_input(function_name, "ram", function_entry, std::move(instructions));
        if (function_index == 0U)
            call_graph_root = function.function.key;
        ASSERT_TRUE(call_graph_service.build_function(function));
    }
    const auto call_graph_build_elapsed = std::chrono::duration<double, std::milli>(
        std::chrono::steady_clock::now() - call_graph_build_started).count();
    ASSERT_TRUE(call_graph_root);
    GlobalDfgQueryPolicy call_graph_policy;
    call_graph_policy.maximum_call_depth = call_graph_function_count + 1U;
    call_graph_policy.maximum_visited_states = call_graph_function_count * 4U;
    const auto call_graph_query_started = std::chrono::steady_clock::now();
    const auto call_graph_result = call_graph_service.effective_may_read_input(
        *call_graph_root, storage("register", 0x08U), call_graph_policy);
    const auto call_graph_query_elapsed = std::chrono::duration<double, std::micro>(
        std::chrono::steady_clock::now() - call_graph_query_started).count();
    ASSERT_TRUE(call_graph_result);
    EXPECT_EQ(call_graph_result->state, GlobalDfgProofState::proven_no);
    EXPECT_TRUE(call_graph_result->incomplete_reason.empty());
    EXPECT_GE(call_graph_result->visited_states, call_graph_function_count);
    EXPECT_LE(call_graph_result->visited_states, call_graph_policy.maximum_visited_states);

    // Include both the one-function node stress case and installed call graph in the measured process footprint.
    const auto private_bytes_after = process_private_bytes();
    const auto private_byte_delta = private_bytes_before && private_bytes_after
                                        ? std::optional<std::int64_t>{
                                              static_cast<std::int64_t>(*private_bytes_after) -
                                              static_cast<std::int64_t>(*private_bytes_before)}
                                        : std::nullopt;
    if (private_byte_delta && *private_byte_delta > 0)
        EXPECT_LT(static_cast<std::uint64_t>(*private_byte_delta), 1024ULL * 1024ULL * 1024ULL)
            << "The million-node fixture exceeded its one-gibibyte incremental private-memory budget";

    // Keep noisy timing data in the build tree so repeated runs never rewrite semantic Markdown goldens.
    const std::filesystem::path report_directory =
        std::filesystem::path{RECODE_GLOBAL_DFG_REPORT_PATH} / "performance";
    std::filesystem::create_directories(report_directory);
    const auto report_path = report_directory / "MillionNodeIndexedQueries.performance.md";
    std::ofstream report{report_path, std::ios::binary | std::ios::trunc};
    ASSERT_TRUE(report.good());
    report << "# Million-node indexed query measurement\n\n"
           << "This generated artifact records one focused run; timing and process-memory values are not golden.\n\n"
           << "| Environment / measurement | Result |\n|---|---:|\n"
           << "| Operating system | Windows |\n"
           << "| Compiler | MSVC " << _MSC_VER << " |\n"
           << "| Build configuration | " << RECODE_GLOBAL_DFG_BUILD_CONFIGURATION << " |\n"
           << "| Repetitions | 1 |\n"
           << "| Graph operation/value nodes | " << graph_node_count << " |\n"
           << "| Low P-code operations | " << (*built)->operations.size() << " |\n"
           << "| Build time (ms) | " << build_elapsed << " |\n"
           << "| Cold indexed query (us) | " << cold_elapsed << " |\n"
           << "| Warm cached queries | " << warm_query_count << " |\n"
           << "| Warm cached queries total (us) | " << warm_elapsed << " |\n"
           << "| Cache misses / hits | 1 / " << warm_query_count << " |\n"
           << "| Cold query visited states | " << cold_result->visited_states << " |\n"
           << "| Additional call-graph functions / calls | " << call_graph_function_count << " / "
           << call_graph_function_count - 1U << " |\n"
           << "| Call-graph Low P-code operations | "
           << call_graph_function_count * call_graph_operations_per_function << " |\n"
           << "| Call-graph build time (ms) | " << call_graph_build_elapsed << " |\n"
           << "| Effective input result | proven no / " << call_graph_result->visited_states
           << " visited states |\n"
           << "| Effective input query (us) | " << call_graph_query_elapsed << " |\n"
           << "| Private bytes before build | "
           << (private_bytes_before ? std::to_string(*private_bytes_before) : "unavailable") << " |\n"
           << "| Private bytes after warm and call-graph queries | "
           << (private_bytes_after ? std::to_string(*private_bytes_after) : "unavailable") << " |\n"
           << "| Private-byte delta | "
           << (private_byte_delta ? std::to_string(*private_byte_delta) : "unavailable") << " |\n"
           << "| Allowed positive private-byte delta | less than 1073741824 |\n"
           << "| Hardware concurrency hint | " << std::thread::hardware_concurrency() << " |\n";
    report.flush();
    ASSERT_TRUE(report.good());
}

/// Verifies a recursive caller graph returns a finite context prefix and reports the recursive edge widening.
/// The same call site eventually reappears while walking callers outward, so the result must not claim completeness.
TEST(GlobalDfgDiscriminator, CallContextCyclesAreBoundedAndReported) {
    constexpr std::uint64_t first_entry = 0x6d00U;
    constexpr std::uint64_t second_entry = 0x6e00U;
    const auto object = storage("register", 0x08U);
    const auto field_address = storage("unique", 0x10U, 8U);
    const auto field_value = storage("unique", 0x18U, 4U);
    FlowInfo first_to_second;
    first_to_second.kind = FlowKind::call;
    first_to_second.target = Address{AddressSpaceId{"ram"}, second_entry};
    first_to_second.has_fallthrough = true;
    FlowInfo second_to_first;
    second_to_first.kind = FlowKind::call;
    second_to_first.target = Address{AddressSpaceId{"ram"}, first_entry};
    second_to_first.has_fallthrough = true;
    const auto first = function_input(
        "context_cycle_first", "ram", first_entry,
        {one_operation_instruction("context_cycle_first", "ram", first_entry,
                                   operation(PcodeOpcode::int_add, field_address,
                                             {object, storage("const", 4U)})),
         one_operation_instruction("context_cycle_first", "ram", first_entry + 1U,
                                   operation(PcodeOpcode::load, field_value,
                                             {storage("const", 1U), field_address}, memory_space("ram"))),
         one_operation_instruction("context_cycle_first", "ram", first_entry + 2U,
                                   operation(PcodeOpcode::call, std::nullopt,
                                             {storage("const", second_entry)}), first_to_second),
         one_operation_instruction("context_cycle_first", "ram", first_entry + 3U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}), return_flow())});
    const auto second = function_input(
        "context_cycle_second", "ram", second_entry,
        {one_operation_instruction("context_cycle_second", "ram", second_entry,
                                   operation(PcodeOpcode::call, std::nullopt,
                                             {storage("const", first_entry)}), second_to_first),
         one_operation_instruction("context_cycle_second", "ram", second_entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}), return_flow())});

    GlobalDataFlowService service;
    const auto first_graph = service.build_function(first);
    ASSERT_TRUE(first_graph);
    ASSERT_TRUE(service.build_function(second));
    const auto access = std::ranges::find_if((*first_graph)->memory_accesses, [](const auto& candidate) {
        return !candidate.is_write && candidate.normalized_offset == 4;
    });
    ASSERT_NE(access, (*first_graph)->memory_accesses.end());
    GlobalDfgContextSearchPolicy policy;
    policy.maximum_contexts = 8U;
    policy.query.maximum_call_depth = 8U;
    policy.query.maximum_visited_states = 64U;
    const auto contexts = service.find_contexts_of_access(first.function.key, access->id, policy);
    ASSERT_TRUE(contexts);
    EXPECT_TRUE(contexts->incomplete);
    EXPECT_EQ(contexts->incomplete_reason, "context_cycle_widened");
    EXPECT_EQ(contexts->cycle_edges_widened, 1U);
    EXPECT_LE(contexts->visited_states, policy.query.maximum_visited_states);
    EXPECT_LT(contexts->contexts.size(), policy.maximum_contexts);
}

/// Verifies a closed, fully installed recursive call cycle converges to the no-consumer fixed point.
/// Unknown remains reserved for missing bodies, residual targets, incomplete CFGs, and exhausted query budgets.
TEST(GlobalDfgCallBoundary, MutualRecursionWithoutConsumersProvesNoInputUse) {
    constexpr std::uint64_t first_entry = 0x5300U;
    constexpr std::uint64_t second_entry = 0x5400U;
    auto first = function_input(
        "recursive_A", "ram", first_entry,
        {one_operation_instruction("recursive_A", "ram", first_entry,
                                   operation(PcodeOpcode::call, std::nullopt,
                                             {storage("const", second_entry)}),
                                   FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, second_entry},
                                            std::nullopt, true, false}),
         one_operation_instruction("recursive_A", "ram", first_entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}),
                                   return_flow())});
    auto second = function_input(
        "recursive_B", "ram", second_entry,
        {one_operation_instruction("recursive_B", "ram", second_entry,
                                   operation(PcodeOpcode::call, std::nullopt,
                                             {storage("const", first_entry)}),
                                   FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, first_entry},
                                            std::nullopt, true, false}),
         one_operation_instruction("recursive_B", "ram", second_entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    ASSERT_TRUE(service.build_function(first));
    ASSERT_TRUE(service.build_function(second));
    const auto summary = service.effective_may_read_input(first.function.key, storage("register", 0x10U));
    ASSERT_TRUE(summary);
    EXPECT_EQ(summary->state, GlobalDfgProofState::proven_no);
}

/// Verifies a recursive branch and an independent base-consumer branch combine into a May input-use summary.
/// B has no direct RCX read: its recursive edge returns to A, while its alternate edge reaches C, where RCX is consumed.
TEST(GlobalDfgCallBoundary, MutualRecursionPreservesBaseConsumerSummary) {
    constexpr std::uint64_t first_entry = 0x5350U;
    constexpr std::uint64_t second_entry = 0x5450U;
    constexpr std::uint64_t consumer_entry = 0x5550U;
    const auto rcx = storage("register", 0x08U, 8U);
    const auto sink = storage("unique", 0x40U, 8U);
    const auto condition = storage("register", 0x80U, 1U);
    const auto first = function_input(
        "recursive_consumer_A", "ram", first_entry,
        {one_operation_instruction("recursive_consumer_A", "ram", first_entry,
                                   operation(PcodeOpcode::call, std::nullopt, {storage("const", second_entry)}),
                                   FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, second_entry},
                                            std::nullopt, true, false}),
         one_operation_instruction("recursive_consumer_A", "ram", first_entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    const auto consumer = function_input(
        "recursive_consumer_C", "ram", consumer_entry,
        {one_operation_instruction("recursive_consumer_C", "ram", consumer_entry,
                                   operation(PcodeOpcode::copy, sink, {rcx})),
         one_operation_instruction("recursive_consumer_C", "ram", consumer_entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    const auto second = function_input(
        "recursive_consumer_B", "ram", second_entry,
        {one_operation_instruction("recursive_consumer_B", "ram", second_entry,
                                   operation(PcodeOpcode::cbranch, std::nullopt,
                                             {storage("const", second_entry + 3U), condition}),
                                   conditional_flow("ram", second_entry + 3U)),
         one_operation_instruction("recursive_consumer_B", "ram", second_entry + 1U,
                                   operation(PcodeOpcode::call, std::nullopt, {storage("const", first_entry)}),
                                   FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, first_entry},
                                            std::nullopt, true, false}),
         one_operation_instruction("recursive_consumer_B", "ram", second_entry + 2U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow()),
         one_operation_instruction("recursive_consumer_B", "ram", second_entry + 3U,
                                   operation(PcodeOpcode::call, std::nullopt,
                                             {storage("const", consumer_entry)}),
                                   FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, consumer_entry},
                                            std::nullopt, true, false}),
         one_operation_instruction("recursive_consumer_B", "ram", second_entry + 4U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    ASSERT_TRUE(service.build_function(first));
    ASSERT_TRUE(service.build_function(consumer));
    ASSERT_TRUE(service.build_function(second));
    const auto local_summary = service.local_may_read_input(second.function.key, rcx);
    ASSERT_TRUE(local_summary);
    EXPECT_EQ(local_summary->state, GlobalDfgProofState::proven_no);
    const auto summary = service.effective_may_read_input(first.function.key, rcx);
    ASSERT_TRUE(summary);
    EXPECT_EQ(summary->state, GlobalDfgProofState::may);

    // A single shared state budget cannot be reset independently at each recursive call boundary.
    GlobalDfgQueryPolicy bounded;
    bounded.maximum_visited_states = 1U;
    const auto exhausted = service.effective_may_read_input(first.function.key, rcx, bounded);
    ASSERT_TRUE(exhausted);
    EXPECT_EQ(exhausted->state, GlobalDfgProofState::unknown);
    EXPECT_EQ(exhausted->incomplete_reason, "visited_state_budget");
    EXPECT_EQ(exhausted->visited_states, 1U);
}

/// Verifies an input-use summary solves a large recursive SCC as one fixed point and retracts its only grounded use.
/// The default call-depth limit is intentionally much smaller than the ring; only the shared state budget bounds SCC discovery.
TEST(GlobalDfgCallBoundary, LargeMutualRecursionSolvesAndRetractsInputSummary) {
    constexpr std::size_t function_count = 2000U;
    constexpr std::size_t consumer_index = 1379U;
    constexpr std::uint64_t first_entry = 0x800000U;
    constexpr std::uint64_t entry_stride = 0x10U;
    const auto rcx = storage("register", 0x08U, 8U);
    const auto sink = storage("unique", 0x80U, 8U);
    std::vector<GlobalDfgFunctionInput> inputs;
    inputs.reserve(function_count);

    // Publish the entire target inventory in one batch so every call is known while each isolated graph is built.
    for (std::size_t function_index = 0U; function_index < function_count; ++function_index) {
        const auto entry = first_entry + function_index * entry_stride;
        const auto next_index = (function_index + 1U) % function_count;
        const auto next_entry = first_entry + next_index * entry_stride;
        const auto name = "large_recursive_scc_" + std::to_string(function_index);
        FlowInfo call_flow;
        call_flow.kind = FlowKind::call;
        call_flow.target = Address{AddressSpaceId{"ram"}, next_entry};
        call_flow.has_fallthrough = true;
        std::vector<Instruction> instructions;
        instructions.reserve(function_index == consumer_index ? 3U : 2U);
        if (function_index == consumer_index) {
            // This one local sink grounds the transitive May fact; removing it must let the SCC retract that fact.
            instructions.push_back(one_operation_instruction(
                name, "ram", entry,
                operation(PcodeOpcode::copy, sink, {rcx})));
        }
        instructions.push_back(one_operation_instruction(
            name, "ram", entry + (function_index == consumer_index ? 1U : 0U),
            operation(PcodeOpcode::call, std::nullopt, {storage("const", next_entry)}), call_flow));
        instructions.push_back(one_operation_instruction(
            name, "ram", entry + (function_index == consumer_index ? 2U : 1U),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}), return_flow()));
        inputs.push_back(function_input(name, "ram", entry, std::move(instructions)));
    }

    GlobalDataFlowService service;
    const auto published = service.build_functions(inputs);
    ASSERT_TRUE(published) << published.error().message;
    ASSERT_EQ(published->size(), function_count);

    telemetry::SpanCaptureScope spans;
    GlobalDfgQueryPolicy policy;
    policy.maximum_visited_states = function_count * 8U;
    EXPECT_LT(policy.maximum_call_depth, function_count);
    const auto grounded = service.effective_may_read_input(inputs.front().function.key, rcx, policy);
    ASSERT_TRUE(grounded);
    EXPECT_EQ(grounded->state, GlobalDfgProofState::may);
    EXPECT_TRUE(grounded->incomplete_reason.empty());
    EXPECT_GT(grounded->visited_states, function_count);
    EXPECT_LE(grounded->visited_states, policy.maximum_visited_states);

    // Replacing only the consumer graph changes its local evidence and target snapshot while retaining the SCC edges.
    const auto consumer_entry = first_entry + consumer_index * entry_stride;
    const auto next_index = (consumer_index + 1U) % function_count;
    const auto next_entry = first_entry + next_index * entry_stride;
    const auto consumer_name = "large_recursive_scc_" + std::to_string(consumer_index);
    FlowInfo consumer_call_flow;
    consumer_call_flow.kind = FlowKind::call;
    consumer_call_flow.target = Address{AddressSpaceId{"ram"}, next_entry};
    consumer_call_flow.has_fallthrough = true;
    const auto consumer_without_read = function_input(
        consumer_name, "ram", consumer_entry,
        {one_operation_instruction(consumer_name, "ram", consumer_entry,
                                   operation(PcodeOpcode::call, std::nullopt,
                                             {storage("const", next_entry)}), consumer_call_flow),
         one_operation_instruction(consumer_name, "ram", consumer_entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}), return_flow())});
    ASSERT_TRUE(service.build_function(consumer_without_read));

    const auto retracted = service.effective_may_read_input(inputs.front().function.key, rcx, policy);
    ASSERT_TRUE(retracted);
    EXPECT_EQ(retracted->state, GlobalDfgProofState::proven_no);
    EXPECT_TRUE(retracted->incomplete_reason.empty());
    EXPECT_LE(retracted->visited_states, policy.maximum_visited_states);

    std::vector<std::string> input_summary_outcomes;
    for (const auto& span : spans.spans()) {
        if (span.name != "global_dfg.query.effective_input_summary")
            continue;
        const auto proof = std::ranges::find(span.attributes, "recode.global_dfg.input_proof",
                                             &telemetry::Field::key);
        ASSERT_NE(proof, span.attributes.end());
        ASSERT_TRUE(std::holds_alternative<std::string>(proof->value));
        input_summary_outcomes.push_back(std::get<std::string>(proof->value));
    }
    ASSERT_EQ(input_summary_outcomes.size(), 2U);
    EXPECT_EQ(input_summary_outcomes[0U], "may");
    EXPECT_EQ(input_summary_outcomes[1U], "proven_no");

    // Replacing the consumer advances the target snapshot, so the immutable SCC index must be rebuilt once per view.
    std::vector<std::int64_t> indexed_function_counts;
    std::vector<std::int64_t> indexed_component_counts;
    for (const auto& span : spans.spans()) {
        if (span.name != "global_dfg.index_call_components")
            continue;
        const auto function_count_field = std::ranges::find(span.attributes, "recode.global_dfg.function_count",
                                                             &telemetry::Field::key);
        const auto component_count_field = std::ranges::find(span.attributes, "recode.global_dfg.call_component_count",
                                                              &telemetry::Field::key);
        ASSERT_NE(function_count_field, span.attributes.end());
        ASSERT_NE(component_count_field, span.attributes.end());
        ASSERT_TRUE(std::holds_alternative<std::int64_t>(function_count_field->value));
        ASSERT_TRUE(std::holds_alternative<std::int64_t>(component_count_field->value));
        indexed_function_counts.push_back(std::get<std::int64_t>(function_count_field->value));
        indexed_component_counts.push_back(std::get<std::int64_t>(component_count_field->value));
    }
    ASSERT_EQ(indexed_function_counts.size(), 2U);
    EXPECT_EQ(indexed_function_counts, (std::vector<std::int64_t>{2000, 2000}));
    EXPECT_EQ(indexed_component_counts, (std::vector<std::int64_t>{1, 1}));
}

/// Verifies SCC-aware solving preserves the explicit depth cutoff between distinct acyclic components.
/// The known five-function relay carries RCX to one leaf consumer; a shallow query must stay Unknown, while a
/// query whose budget covers every inter-component edge must prove the positive result.
TEST(GlobalDfgCallBoundary, AcyclicInputRelayRespectsCallDepthBudget) {
    constexpr std::size_t function_count = 5U;
    constexpr std::uint64_t first_entry = 0x840000U;
    constexpr std::uint64_t entry_stride = 0x10U;
    const auto rcx = storage("register", 0x08U, 8U);
    const auto sink = storage("unique", 0x90U, 8U);
    std::vector<GlobalDfgFunctionInput> inputs;
    inputs.reserve(function_count);

    // The batch makes every direct target known before the root summary is queried.
    for (std::size_t index = 0U; index < function_count; ++index) {
        const auto entry = first_entry + index * entry_stride;
        const auto name = "acyclic_summary_relay_" + std::to_string(index);
        std::vector<Instruction> instructions;
        if (index + 1U < function_count) {
            const auto target = entry + entry_stride;
            FlowInfo call_flow;
            call_flow.kind = FlowKind::call;
            call_flow.target = Address{AddressSpaceId{"ram"}, target};
            call_flow.has_fallthrough = true;
            instructions.push_back(one_operation_instruction(
                name, "ram", entry,
                operation(PcodeOpcode::call, std::nullopt, {storage("const", target)}), call_flow));
            instructions.push_back(one_operation_instruction(
                name, "ram", entry + 1U,
                operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}), return_flow()));
        } else {
            instructions.push_back(one_operation_instruction(
                name, "ram", entry, operation(PcodeOpcode::copy, sink, {rcx})));
            instructions.push_back(one_operation_instruction(
                name, "ram", entry + 1U,
                operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}), return_flow()));
        }
        inputs.push_back(function_input(name, "ram", entry, std::move(instructions)));
    }

    GlobalDataFlowService service;
    const auto published = service.build_functions(inputs);
    ASSERT_TRUE(published) << published.error().message;
    ASSERT_EQ(published->size(), function_count);

    GlobalDfgQueryPolicy shallow_policy;
    shallow_policy.maximum_call_depth = function_count - 2U;
    shallow_policy.maximum_visited_states = function_count * 8U;
    const auto bounded = service.effective_may_read_input(inputs.front().function.key, rcx, shallow_policy);
    ASSERT_TRUE(bounded);
    EXPECT_EQ(bounded->state, GlobalDfgProofState::unknown);
    EXPECT_EQ(bounded->incomplete_reason, "call_depth_budget");

    shallow_policy.maximum_call_depth = function_count - 1U;
    const auto complete = service.effective_may_read_input(inputs.front().function.key, rcx, shallow_policy);
    ASSERT_TRUE(complete);
    EXPECT_EQ(complete->state, GlobalDfgProofState::may);
    EXPECT_TRUE(complete->incomplete_reason.empty());
}

/// Verifies an unreachable decoded call cannot merge otherwise acyclic functions into one depth-free SCC.
/// C jumps over a dead call back to A before reading RCX; the root query's one-edge budget must stop at B.
TEST(GlobalDfgCallBoundary, UnreachableCallDoesNotCollapseAcyclicInputDepth) {
    constexpr std::uint64_t first_entry = 0x850000U;
    constexpr std::uint64_t second_entry = 0x850010U;
    constexpr std::uint64_t consumer_entry = 0x850020U;
    const auto rcx = storage("register", 0x08U, 8U);
    const auto sink = storage("unique", 0xa0U, 8U);

    const auto first = function_input(
        "unreachable_scc_A", "ram", first_entry,
        {one_operation_instruction(
             "unreachable_scc_A", "ram", first_entry,
             operation(PcodeOpcode::call, std::nullopt, {storage("const", second_entry)}),
             FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, second_entry}, std::nullopt, true, false}),
         one_operation_instruction("unreachable_scc_A", "ram", first_entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    const auto second = function_input(
        "unreachable_scc_B", "ram", second_entry,
        {one_operation_instruction(
             "unreachable_scc_B", "ram", second_entry,
             operation(PcodeOpcode::call, std::nullopt, {storage("const", consumer_entry)}),
             FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, consumer_entry}, std::nullopt, true, false}),
         one_operation_instruction("unreachable_scc_B", "ram", second_entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    const auto consumer = function_input(
        "unreachable_scc_C", "ram", consumer_entry,
        {one_operation_instruction("unreachable_scc_C", "ram", consumer_entry,
                                   operation(PcodeOpcode::branch, std::nullopt,
                                             {storage("const", consumer_entry + 2U)}),
                                   branch_flow("ram", consumer_entry + 2U)),
         one_operation_instruction(
             "unreachable_scc_C", "ram", consumer_entry + 1U,
             operation(PcodeOpcode::call, std::nullopt, {storage("const", first_entry)}),
             FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, first_entry}, std::nullopt, true, false}),
         one_operation_instruction("unreachable_scc_C", "ram", consumer_entry + 2U,
                                   operation(PcodeOpcode::copy, sink, {rcx})),
         one_operation_instruction("unreachable_scc_C", "ram", consumer_entry + 3U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});

    GlobalDataFlowService service;
    const std::array inputs{first, second, consumer};
    const auto published = service.build_functions(inputs);
    ASSERT_TRUE(published) << published.error().message;

    GlobalDfgQueryPolicy policy;
    policy.maximum_call_depth = 1U;
    policy.maximum_visited_states = 64U;
    const auto bounded = service.effective_may_read_input(first.function.key, rcx, policy);
    ASSERT_TRUE(bounded);
    EXPECT_EQ(bounded->state, GlobalDfgProofState::unknown);
    EXPECT_EQ(bounded->incomplete_reason, "call_depth_budget");
}

/// Verifies cyclic register-preservation summaries reach a fixed point and invalidate when one SCC member writes.
/// The first SCC is a pure preserving cycle; the second contains one RCX writer whose effect must reach its caller.
TEST(GlobalDfgCallBoundary, RecursiveStorageSummaryConvergesAndInvalidatesOnTargetChange) {
    constexpr std::uint64_t preserving_first_entry = 0x7200U;
    constexpr std::uint64_t preserving_second_entry = 0x7210U;
    constexpr std::uint64_t writing_first_entry = 0x7220U;
    constexpr std::uint64_t writing_second_entry = 0x7230U;
    constexpr std::uint64_t root_entry = 0x7240U;
    const auto rcx = storage("register", 0x08U, 8U);
    const auto rax = storage("register", 0U, 8U);

    /// Builds one recursive member with an explicit ABI preservation claim and an optional local clobber.
    /// @param name Stable function label used by Low P-code instruction identities.
    /// @param entry Function entry address separating this SCC member from its peer.
    /// @param target Entry address of the peer in the same recursive component.
    /// @param writes_register True when this member's local body overwrites RCX before its recursive call.
    /// @return Function snapshot with a normal call, return, and explicit preserved-register contract.
    const auto make_recursive_member = [&](std::string name, std::uint64_t entry, std::uint64_t target,
                                           bool writes_register) {
        FlowInfo call_flow;
        call_flow.kind = FlowKind::call;
        call_flow.target = Address{AddressSpaceId{"ram"}, target};
        call_flow.has_fallthrough = true;
        std::vector<Instruction> instructions;
        if (writes_register) {
            instructions.push_back(one_operation_instruction(
                name, "ram", entry,
                operation(PcodeOpcode::copy, rcx, {storage("const", 0x99U, 8U)})));
        }
        const auto call_address = entry + (writes_register ? 1U : 0U);
        instructions.push_back(one_operation_instruction(
            name, "ram", call_address,
            operation(PcodeOpcode::call, std::nullopt, {storage("const", target)}), call_flow));
        instructions.push_back(one_operation_instruction(
            name, "ram", call_address + 1U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}), return_flow()));
        auto input = function_input(name, "ram", entry, std::move(instructions));
        GlobalDfgMachineEffectProfile profile;
        profile.id = "recursive-preservation-profile";
        profile.return_address_size = 8U;
        profile.preserved_storage.push_back(rcx);
        profile.convention_is_established = true;
        input.effect_profile = std::move(profile);
        return input;
    };
    /// Builds one caller that seeds RCX, calls the selected SCC, and materializes the returned value in RAX.
    /// @param name Stable function label for the caller graph.
    /// @param target Entry address used as the initial exhaustive call target.
    /// @return Portable caller snapshot with a direct call and post-call RCX consumer.
    const auto make_root = [&](std::string name, std::uint64_t target) {
        return function_input(
            name, "ram", root_entry,
            {one_operation_instruction(name, "ram", root_entry,
                                       operation(PcodeOpcode::copy, rcx, {storage("const", 0x77U, 8U)})),
             one_operation_instruction(name, "ram", root_entry + 1U,
                                       operation(PcodeOpcode::call, std::nullopt,
                                                 {storage("const", target)}),
                                       FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, target},
                                                std::nullopt, true, false}),
             one_operation_instruction(name, "ram", root_entry + 2U,
                                       operation(PcodeOpcode::copy, rax, {rcx})),
             one_operation_instruction(name, "ram", root_entry + 3U,
                                       operation(PcodeOpcode::return_op, std::nullopt,
                                                 {storage("const", 0U)}), return_flow())});
    };

    const auto preserving_first = make_recursive_member("preserving_cycle_first", preserving_first_entry,
                                                        preserving_second_entry, false);
    const auto preserving_second = make_recursive_member("preserving_cycle_second", preserving_second_entry,
                                                         preserving_first_entry, false);
    const auto writing_first = make_recursive_member("writing_cycle_first", writing_first_entry,
                                                     writing_second_entry, false);
    const auto writing_second = make_recursive_member("writing_cycle_second", writing_second_entry,
                                                      writing_first_entry, true);
    const auto root_input = make_root("recursive_summary_root", preserving_first_entry);

    GlobalDataFlowService service;
    telemetry::SpanCaptureScope spans;
    ASSERT_TRUE(service.build_function(preserving_second));
    ASSERT_TRUE(service.build_function(preserving_first));
    ASSERT_TRUE(service.build_function(writing_second));
    ASSERT_TRUE(service.build_function(writing_first));
    const auto root_graph = service.build_function(root_input);
    ASSERT_TRUE(root_graph);
    ASSERT_FALSE((*root_graph)->call_boundaries.empty());
    const auto call_site = (*root_graph)->call_boundaries.front().id;
    const GlobalDfgLocation location{rcx, false, {}};

    const auto first_preserving = service.resolve_call_output(call_site, location);
    ASSERT_TRUE(first_preserving);
    EXPECT_FALSE(first_preserving->has_unresolved_remainder) << first_preserving->incomplete_reason;
    ASSERT_EQ(first_preserving->alternatives.size(), 1U);
    EXPECT_EQ(first_preserving->summary_cache_hits, 0U);
    const auto cached_preserving = service.resolve_call_output(call_site, location);
    ASSERT_TRUE(cached_preserving);
    EXPECT_FALSE(cached_preserving->has_unresolved_remainder) << cached_preserving->incomplete_reason;
    EXPECT_EQ(cached_preserving->summary_cache_hits, 1U);
    EXPECT_LT(cached_preserving->visited_states, first_preserving->visited_states)
        << "A completed SCC preservation fact should be reused from its revision-keyed cache";
    GlobalDfgQueryPolicy one_state;
    one_state.maximum_visited_states = 1U;
    const auto budgeted_preservation = service.resolve_call_output(call_site, location, one_state);
    ASSERT_TRUE(budgeted_preservation);
    EXPECT_TRUE(budgeted_preservation->has_unresolved_remainder);
    EXPECT_EQ(budgeted_preservation->incomplete_reason, "visited_state_budget");
    EXPECT_EQ(budgeted_preservation->visited_states, 1U);
    EXPECT_EQ(budgeted_preservation->summary_cache_hits, 1U);

    // Replacing the target overlay changes the reachable dependency signature; the old preserving fixed point must
    // not survive when the new SCC contains a real RCX write.
    ASSERT_TRUE(service.update_call_targets(call_site, {writing_first.function.key}, false));
    const auto after_target_change = service.resolve_call_output(call_site, location);
    ASSERT_TRUE(after_target_change);
    EXPECT_TRUE(after_target_change->has_unresolved_remainder);
    EXPECT_EQ(after_target_change->incomplete_reason, "call_depth_or_cycle");
    EXPECT_GT(after_target_change->summary_cache_hits, 0U)
        << "Nested members of the new SCC may reuse summaries even though its root dependency key changed";
    EXPECT_TRUE(std::ranges::any_of(after_target_change->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::unknown;
    }));
    const auto cached_clobber = service.resolve_call_output(call_site, location);
    ASSERT_TRUE(cached_clobber);
    EXPECT_TRUE(cached_clobber->has_unresolved_remainder);
    EXPECT_GT(cached_clobber->summary_cache_hits, after_target_change->summary_cache_hits)
        << "The repeated query should additionally reuse the completed root summary";
    std::vector<std::int64_t> observed_cache_hits;
    for (const auto& span : spans.spans()) {
        if (span.name != "global_dfg.query.resolve_call_output")
            continue;
        const auto hit = std::ranges::find(span.attributes, "recode.global_dfg.summary_cache_hits",
                                           &telemetry::Field::key);
        ASSERT_NE(hit, span.attributes.end());
        ASSERT_TRUE(std::holds_alternative<std::int64_t>(hit->value));
        observed_cache_hits.push_back(std::get<std::int64_t>(hit->value));
    }
    EXPECT_EQ(observed_cache_hits,
              (std::vector<std::int64_t>{0, 1, 1,
                                         static_cast<std::int64_t>(after_target_change->summary_cache_hits),
                                         static_cast<std::int64_t>(cached_clobber->summary_cache_hits)}));
}

/// Verifies stage-level telemetry and the graph-build span attributes emitted by a completed graph build.
TEST(GlobalDfgTelemetry, BuildEmitsStageSpansAndCounts) {
    telemetry::SpanCaptureScope spans;
    const auto function = function_input(
        "telemetry_fixture", "ram", 0x5000U,
        {one_operation_instruction("telemetry_fixture", "ram", 0x5000U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    const auto built = service.build_function(function);
    ASSERT_TRUE(built);

    const auto find_span = [&](std::string_view name) {
        return std::ranges::find(spans.spans(), name, &telemetry::CapturedSpanRecord::name);
    };
    EXPECT_NE(find_span("global_dfg.build_local_graph"), spans.spans().end());
    EXPECT_NE(find_span("global_dfg.build_cfg"), spans.spans().end());
    EXPECT_NE(find_span("global_dfg.build_sparse_ssa"), spans.spans().end());
    const auto service_span = find_span("global_dfg.service.build_function");
    ASSERT_NE(service_span, spans.spans().end());
    EXPECT_EQ(service_span->outcome, "ok");
    EXPECT_GT(service_span->duration_ms, 0.0);
}

/// Verifies a graph batch is atomically indexed and exposes bounded aggregate telemetry instead of per-function spans.
/// Input order places the caller before its callee, while span capture proves stage instrumentation does not scale
/// linearly with the batch's function count.
TEST(GlobalDfgBatchPublication, PublishesInInputOrderAndIndexesTargetsAtomically) {
    telemetry::SpanCaptureScope spans;
    constexpr std::uint64_t caller_entry = 0x5100U;
    constexpr std::uint64_t callee_entry = 0x5200U;
    auto caller = function_input(
        "batch_caller", "ram", caller_entry,
        {one_operation_instruction("batch_caller", "ram", caller_entry,
                                   operation(PcodeOpcode::call, std::nullopt,
                                             {storage("const", callee_entry)}),
                                   FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, callee_entry},
                                            std::nullopt, true, false}),
         one_operation_instruction("batch_caller", "ram", caller_entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}),
                                   return_flow())});
    auto callee = function_input(
        "batch_callee", "ram", callee_entry,
        {one_operation_instruction("batch_callee", "ram", callee_entry,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}),
                                   return_flow())});
    const std::array<GlobalDfgFunctionInput, 2U> inputs{caller, callee};
    GlobalDataFlowService service;

    const auto published = service.build_functions(inputs);
    ASSERT_TRUE(published) << published.error().message;
    ASSERT_EQ(published->size(), inputs.size());
    EXPECT_EQ((*published)[0U]->function, caller.function.key);
    EXPECT_EQ((*published)[1U]->function, callee.function.key);
    const auto call = std::ranges::find_if((*published)[0U]->call_boundaries, [](const auto& boundary) {
        return boundary.kind == GlobalDfgCallKind::direct;
    });
    ASSERT_NE(call, (*published)[0U]->call_boundaries.end());
    const auto targets = service.get_call_targets(call->id);
    ASSERT_TRUE(targets) << targets.error().message;
    EXPECT_FALSE(targets->residual_unknown);
    ASSERT_EQ(targets->functions.size(), 1U);
    EXPECT_EQ(targets->functions.front(), callee.function.key);

    const auto inventory = service.get_function_inventory_snapshot();
    EXPECT_EQ(inventory.functions.size(), 2U);
    const auto batch_span = std::ranges::find(spans.spans(), "global_dfg.service.build_functions",
                                              &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(batch_span, spans.spans().end());
    EXPECT_EQ(batch_span->outcome, "ok");
    const auto graph_count = std::ranges::find(batch_span->attributes, "recode.global_dfg.batch_graph_count",
                                               &telemetry::Field::key);
    ASSERT_NE(graph_count, batch_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(graph_count->value));
    EXPECT_EQ(std::get<std::int64_t>(graph_count->value), 2);
    const auto stage_telemetry = std::ranges::find(batch_span->attributes, "recode.global_dfg.batch_stage_telemetry",
                                                   &telemetry::Field::key);
    ASSERT_NE(stage_telemetry, batch_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::string>(stage_telemetry->value));
    EXPECT_EQ(std::get<std::string>(stage_telemetry->value), "aggregate_only");
    EXPECT_EQ(std::ranges::count_if(spans.spans(), [](const auto& captured) {
                  return captured.name == "global_dfg.build_local_graph" ||
                         captured.name == "global_dfg.build_cfg" ||
                         captured.name == "global_dfg.build_sparse_ssa";
              }),
              0U);
}

/// Verifies duplicate identities and empty batches do not partially mutate the installed graph inventory.
/// The failed call exercises validation after an earlier item was staged, while the empty call is a revision-preserving no-op.
TEST(GlobalDfgBatchPublication, RejectsDuplicatesWithoutPublicationAndAcceptsEmptyBatch) {
    telemetry::SpanCaptureScope spans;
    auto baseline = function_input(
        "batch_baseline", "ram", 0x5300U,
        {one_operation_instruction("batch_baseline", "ram", 0x5300U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    ASSERT_TRUE(service.build_function(baseline));
    const auto before = service.get_function_inventory_snapshot();

    const std::array<GlobalDfgFunctionInput, 2U> duplicates{baseline, baseline};
    const auto rejected = service.build_functions(duplicates);
    ASSERT_FALSE(rejected);
    EXPECT_EQ(rejected.error().code, DiagnosticCode::invalid_argument);
    const auto after_rejection = service.get_function_inventory_snapshot();
    EXPECT_EQ(after_rejection.functions.size(), before.functions.size());
    EXPECT_EQ(after_rejection.target_snapshot_version, before.target_snapshot_version);

    const std::span<const GlobalDfgFunctionInput> no_inputs;
    const auto empty = service.build_functions(no_inputs);
    ASSERT_TRUE(empty) << empty.error().message;
    EXPECT_TRUE(empty->empty());
    const auto after_empty = service.get_function_inventory_snapshot();
    EXPECT_EQ(after_empty.functions.size(), before.functions.size());
    EXPECT_EQ(after_empty.target_snapshot_version, before.target_snapshot_version);

    EXPECT_EQ(std::ranges::count_if(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
                  return span.name == "global_dfg.service.build_functions";
              }),
              2U);
    const auto empty_span = std::ranges::find_if(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "global_dfg.service.build_functions" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
                   return field.key == "recode.global_dfg.batch_result" &&
                          std::holds_alternative<std::string>(field.value) &&
                          std::get<std::string>(field.value) == "empty";
               });
    });
    ASSERT_NE(empty_span, spans.spans().end());
    EXPECT_EQ(empty_span->outcome, "ok");
    const auto empty_count = std::ranges::find(empty_span->attributes, "recode.global_dfg.batch_graph_count",
                                               &telemetry::Field::key);
    ASSERT_NE(empty_count, empty_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(empty_count->value));
    EXPECT_EQ(std::get<std::int64_t>(empty_count->value), 0);
}

/// Verifies repeated point queries reuse only the result cached for the same graph and target snapshot.
/// Captured hit/miss attributes let this test catch missing instrumentation and stale-snapshot cache behavior.
TEST(GlobalDfgTelemetry, PointResolutionReportsRevisionedCacheHit) {
    telemetry::SpanCaptureScope spans;
    const auto function = function_input(
        "query_cache_fixture", "ram", 0x5f00U,
        {one_operation_instruction("query_cache_fixture", "ram", 0x5f00U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    const auto graph = service.build_function(function);
    ASSERT_TRUE(graph);
    const GlobalDfgProgramPoint point{(*graph)->operations.front().id, GlobalDfgPointPosition::before};
    const GlobalDfgLocation location{storage("register", 0x08U), false, {}};

    ASSERT_TRUE(service.resolve_value_at(function.function.key, point, location));
    ASSERT_TRUE(service.resolve_value_at(function.function.key, point, location));

    std::vector<bool> cache_hits;
    for (const auto& span : spans.spans()) {
        if (span.name != "global_dfg.query.resolve_value_at")
            continue;
        const auto cache_attribute = std::ranges::find(span.attributes, "recode.global_dfg.query_cache_hit",
                                                       &telemetry::Field::key);
        ASSERT_NE(cache_attribute, span.attributes.end());
        ASSERT_TRUE(std::holds_alternative<bool>(cache_attribute->value));
        cache_hits.push_back(std::get<bool>(cache_attribute->value));
        EXPECT_NE(std::ranges::find(span.attributes, "recode.global_dfg.graph_version",
                                    &telemetry::Field::key),
                  span.attributes.end());
        EXPECT_NE(std::ranges::find(span.attributes, "recode.global_dfg.target_snapshot_version",
                                    &telemetry::Field::key),
                  span.attributes.end());
    }
    ASSERT_EQ(cache_hits.size(), 2U);
    EXPECT_FALSE(cache_hits.front());
    EXPECT_TRUE(cache_hits.back());
}

/// Verifies cache dependencies follow only the queried caller's transitive call closure.
/// Resolving that caller's target must invalidate its entry, while edits in a disconnected component keep it reusable.
TEST(GlobalDfgTelemetry, PointResolutionCacheTracksOnlyReachableTargetRevisions) {
    telemetry::SpanCaptureScope spans;
    constexpr std::uint64_t root_entry = 0x5f20U;
    constexpr std::uint64_t callee_entry = 0x5f30U;
    constexpr std::uint64_t unrelated_caller_entry = 0x5f40U;
    constexpr std::uint64_t unrelated_callee_entry = 0x5f50U;
    const auto rcx = storage("register", 0x08U, 8U);
    const auto root_target = storage("unique", 0x20U, 8U);
    const auto unrelated_target = storage("unique", 0x28U, 8U);
    FlowInfo root_flow;
    root_flow.kind = FlowKind::indirect_call;
    root_flow.indirect_target = root_target;
    FlowInfo unrelated_flow;
    unrelated_flow.kind = FlowKind::indirect_call;
    unrelated_flow.indirect_target = unrelated_target;
    auto root = function_input(
        "cache_dependency_root", "ram", root_entry,
        {one_operation_instruction("cache_dependency_root", "ram", root_entry,
                                   operation(PcodeOpcode::copy, rcx, {storage("const", 0x77U, 8U)})),
         one_operation_instruction("cache_dependency_root", "ram", root_entry + 1U,
                                   operation(PcodeOpcode::call_ind, std::nullopt, {root_target}), root_flow),
         one_operation_instruction("cache_dependency_root", "ram", root_entry + 2U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    auto callee = function_input(
        "cache_dependency_callee", "ram", callee_entry,
        {one_operation_instruction("cache_dependency_callee", "ram", callee_entry,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    auto unrelated_callee = function_input(
        "cache_unrelated_callee", "ram", unrelated_callee_entry,
        {one_operation_instruction("cache_unrelated_callee", "ram", unrelated_callee_entry,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    auto unrelated_caller = function_input(
        "cache_unrelated_caller", "ram", unrelated_caller_entry,
        {one_operation_instruction("cache_unrelated_caller", "ram", unrelated_caller_entry,
                                   operation(PcodeOpcode::call_ind, std::nullopt, {unrelated_target}),
                                   unrelated_flow),
         one_operation_instruction("cache_unrelated_caller", "ram", unrelated_caller_entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    const auto root_graph = service.build_function(root);
    ASSERT_TRUE(root_graph);
    const auto root_call = std::ranges::find_if((*root_graph)->call_boundaries, [](const auto& call) {
        return call.kind == GlobalDfgCallKind::indirect;
    });
    ASSERT_NE(root_call, (*root_graph)->call_boundaries.end());
    const GlobalDfgProgramPoint point{root_call->operation, GlobalDfgPointPosition::after,
                                      (*root_graph)->graph_version};
    const GlobalDfgLocation location{rcx, false, {}};
    ASSERT_TRUE(service.resolve_value_at(root.function.key, point, location));
    ASSERT_TRUE(service.resolve_value_at(root.function.key, point, location));

    ASSERT_TRUE(service.build_function(callee));
    ASSERT_TRUE(service.update_call_targets(root_call->id, {callee.function.key}, false));
    ASSERT_TRUE(service.resolve_value_at(root.function.key, point, location));
    ASSERT_TRUE(service.resolve_value_at(root.function.key, point, location));

    const auto unrelated_target_graph = service.build_function(unrelated_callee);
    ASSERT_TRUE(unrelated_target_graph);
    const auto unrelated_caller_graph = service.build_function(unrelated_caller);
    ASSERT_TRUE(unrelated_caller_graph);
    const auto unrelated_call = std::ranges::find_if((*unrelated_caller_graph)->call_boundaries,
                                                     [](const auto& call) {
                                                         return call.kind == GlobalDfgCallKind::indirect;
                                                     });
    ASSERT_NE(unrelated_call, (*unrelated_caller_graph)->call_boundaries.end());
    ASSERT_TRUE(service.update_call_targets(unrelated_call->id, {unrelated_callee.function.key}, false));
    ASSERT_TRUE(service.resolve_value_at(root.function.key, point, location));

    std::vector<bool> cache_hits;
    for (const auto& span : spans.spans()) {
        if (span.name != "global_dfg.query.resolve_value_at")
            continue;
        const auto hit = std::ranges::find(span.attributes, "recode.global_dfg.query_cache_hit",
                                           &telemetry::Field::key);
        ASSERT_NE(hit, span.attributes.end());
        ASSERT_TRUE(std::holds_alternative<bool>(hit->value));
        cache_hits.push_back(std::get<bool>(hit->value));
    }
    ASSERT_EQ(cache_hits.size(), 5U);
    EXPECT_FALSE(cache_hits[0]);
    EXPECT_TRUE(cache_hits[1]);
    EXPECT_FALSE(cache_hits[2]);
    EXPECT_TRUE(cache_hits[3]);
    EXPECT_TRUE(cache_hits[4]);
}

/// Verifies a failed public query carries the owning function, graph revision, and logical operation into spans/logs.
/// The failure is deliberate: a stale or unknown local node must produce a correlated diagnostic rather than look
/// like an empty successful answer to a standalone service consumer.
TEST(GlobalDfgTelemetry, FailedPointQueryEmitsCorrelatedIdentityAndDiagnostic) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope diagnostics;
    telemetry::ContextScope operation_context{
        telemetry::capture_context(OperationId{"global-dfg-query-failure-contract"})};
    const auto input = function_input(
        "telemetry_query_failure", "ram", 0x5f00U,
        {one_operation_instruction("telemetry_query_failure", "ram", 0x5f00U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    GlobalDataFlowService service;
    const auto graph = service.build_function(input);
    ASSERT_TRUE(graph);
    const auto failed = service.resolve_value_at(
        input.function.key,
        GlobalDfgProgramPoint{std::numeric_limits<GlobalDfgId>::max(), GlobalDfgPointPosition::before,
                              (*graph)->graph_version},
        GlobalDfgLocation{storage("register", 0x08U, 8U), false, {}});
    ASSERT_FALSE(failed);

    const auto query_span = std::ranges::find(spans.spans(), "global_dfg.query.resolve_value_at",
                                              &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(query_span, spans.spans().end());
    EXPECT_EQ(query_span->outcome, "error");
    const auto function_identity = std::ranges::find(query_span->attributes,
                                                     "recode.global_dfg.function_identity",
                                                     &telemetry::Field::key);
    ASSERT_NE(function_identity, query_span->attributes.end());
    EXPECT_TRUE(std::holds_alternative<std::string>(function_identity->value));
    EXPECT_FALSE(std::get<std::string>(function_identity->value).empty());
    const auto graph_revision = std::ranges::find(query_span->attributes, "recode.global_dfg.graph_version",
                                                  &telemetry::Field::key);
    ASSERT_NE(graph_revision, query_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(graph_revision->value));
    EXPECT_EQ(std::get<std::int64_t>(graph_revision->value),
              static_cast<std::int64_t>((*graph)->graph_version));
    const auto operation_id = std::ranges::find(query_span->attributes, "recode.global_dfg.operation_id",
                                                &telemetry::Field::key);
    ASSERT_NE(operation_id, query_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::string>(operation_id->value));
    EXPECT_EQ(std::get<std::string>(operation_id->value), "global-dfg-query-failure-contract");

    const auto query_log = std::ranges::find_if(diagnostics.logs(), [](const auto& record) {
        return record.component == "global_dfg" &&
               record.message == "Global DFG value query could not resolve its reference";
    });
    ASSERT_NE(query_log, diagnostics.logs().end());
    const auto logged_operation = std::ranges::find(query_log->fields, "recode.global_dfg.operation_id",
                                                    &telemetry::Field::key);
    ASSERT_NE(logged_operation, query_log->fields.end());
    ASSERT_TRUE(std::holds_alternative<std::string>(logged_operation->value));
    EXPECT_EQ(std::get<std::string>(logged_operation->value), "global-dfg-query-failure-contract");
}

/// Verifies unknown indirect targets stay conservative and late publication leaves canonical graph IDs unchanged.
TEST(GlobalDfgCallTargets, LateIndirectTargetUpdatePreservesLocalGraphIdentity) {
    constexpr std::uint64_t caller_entry = 0x6000U;
    constexpr std::uint64_t callee_entry = 0x7000U;
    const auto rax = storage("register", 0x00U);
    const auto rcx = storage("register", 0x08U);
    const auto target_temp = storage("unique", 0x20U);
    const auto memory_address = storage("unique", 0x28U);
    const auto memory_value = storage("unique", 0x30U, 4U);
    auto caller = function_input(
        "indirect_caller", "ram", caller_entry,
        {one_operation_instruction("indirect_caller", "ram", caller_entry,
                                   operation(PcodeOpcode::copy, target_temp, {storage("const", callee_entry)})),
         one_operation_instruction("indirect_caller", "ram", caller_entry + 1U,
                                   operation(PcodeOpcode::call_ind, std::nullopt, {target_temp}),
                                   FlowInfo{FlowKind::indirect_call, std::nullopt, target_temp, true, false}),
         one_operation_instruction("indirect_caller", "ram", caller_entry + 2U,
                                   operation(PcodeOpcode::copy, rax, {rcx})),
         one_operation_instruction("indirect_caller", "ram", caller_entry + 3U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}),
                                   return_flow())});
    auto callee = function_input(
        "indirect_callee", "ram", callee_entry,
        {one_operation_instruction("indirect_callee", "ram", callee_entry,
                                   operation(PcodeOpcode::int_add, memory_address,
                                             {rcx, storage("const", 4U)})),
         one_operation_instruction("indirect_callee", "ram", callee_entry + 1U,
                                   operation(PcodeOpcode::load, memory_value,
                                             {storage("const", 1U), memory_address},
                                             memory_space("ram"))),
         one_operation_instruction("indirect_callee", "ram", callee_entry + 2U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}),
                                   return_flow())});
    telemetry::SpanCaptureScope spans;
    GlobalDataFlowService service;
    const auto caller_graph = service.build_function(caller);
    ASSERT_TRUE(caller_graph);
    const auto callee_graph = service.build_function(callee);
    ASSERT_TRUE(callee_graph);
    const auto call = std::ranges::find_if((*caller_graph)->call_boundaries, [](const auto& boundary) {
        return boundary.kind == GlobalDfgCallKind::indirect;
    });
    ASSERT_NE(call, (*caller_graph)->call_boundaries.end());
    const auto original_ids = std::vector<GlobalDfgId>{(*caller_graph)->operations.front().id,
                                                       (*caller_graph)->operations.back().id};
    const auto revision = service.update_call_targets(call->id, {callee.function.key}, false);
    ASSERT_TRUE(revision);
    const auto update_span = std::ranges::find(spans.spans(), "global_dfg.service.update_call_targets",
                                               &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(update_span, spans.spans().end());
    const auto reverse_delta = std::ranges::find(update_span->attributes,
                                                "recode.global_dfg.reverse_call_link_delta",
                                                &telemetry::Field::key);
    ASSERT_NE(reverse_delta, update_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(reverse_delta->value));
    EXPECT_EQ(std::get<std::int64_t>(reverse_delta->value), 1);
    const auto after = service.get_local_graph(caller.function.key);
    ASSERT_TRUE(after);
    EXPECT_EQ(after->get(), caller_graph->get());
    EXPECT_EQ((*after)->operations.front().id, original_ids.front());
    EXPECT_EQ((*after)->operations.back().id, original_ids.back());

    const auto contexts = service.find_contexts_of_access(callee.function.key,
                                                          (*callee_graph)->memory_accesses.front().id);
    ASSERT_TRUE(contexts);
    ASSERT_EQ(contexts->contexts.size(), 1U);
    EXPECT_EQ(contexts->contexts.front().call_chain.front(), call->id);
    EXPECT_FALSE(contexts->contexts.front().object_binding_proven);
}

/// Verifies inventory metadata is pageable, leases validate the captured graph revisions, and mutations stale a cursor.
/// The test prevents whole-program clients from needing a vector of body handles just to discover function counts.
TEST(GlobalDfgInventory, PagesMetadataUnderOneRevisionAndRejectsStaleContinuation) {
    telemetry::SpanCaptureScope spans;
    GlobalDataFlowService service;
    constexpr std::uint64_t first_entry = 0xB00000U;
    constexpr std::size_t function_count = 5U;
    for (std::size_t index = 0; index < function_count; ++index) {
        const auto entry = first_entry + static_cast<std::uint64_t>(index) * 0x100U;
        auto input = function_input("inventory_page_" + std::to_string(index), "ram", entry,
                                    {one_operation_instruction(
                                        "inventory_page_" + std::to_string(index), "ram", entry,
                                        operation(PcodeOpcode::return_op, std::nullopt,
                                                  {storage("const", 0U)}),
                                        return_flow())});
        ASSERT_TRUE(service.build_function(input));
    }

    GlobalDfgFunctionInventoryPageRequest request;
    request.limit = 2U;
    std::vector<GlobalDfgFunctionInventoryEntry> entries;
    std::optional<GlobalDfgFunctionInventoryCursor> continuation;
    std::optional<std::uint64_t> captured_target_revision;
    std::optional<std::uint64_t> captured_machine_revision;
    for (std::size_t page_index = 0; page_index < 3U; ++page_index) {
        if (continuation)
            request.cursor = *continuation;
        const auto page = service.get_function_inventory_page(request);
        ASSERT_TRUE(page) << page.error().message;
        EXPECT_EQ(page->total_function_count, function_count);
        EXPECT_EQ(page->functions.size(), page_index < 2U ? 2U : 1U);
        if (!captured_target_revision) {
            captured_target_revision = page->target_snapshot_version;
            captured_machine_revision = page->machine_data_snapshot_version;
        } else {
            EXPECT_EQ(page->target_snapshot_version, *captured_target_revision);
            EXPECT_EQ(page->machine_data_snapshot_version, *captured_machine_revision);
        }
        entries.insert(entries.end(), page->functions.begin(), page->functions.end());
        continuation = page->next_cursor;
        EXPECT_EQ(continuation.has_value(), page_index < 2U);
    }
    ASSERT_EQ(entries.size(), function_count);
    EXPECT_TRUE(std::ranges::is_sorted(entries, {}, &GlobalDfgFunctionInventoryEntry::continuation_key));
    for (const auto& entry : entries) {
        EXPECT_GT(entry.graph_version, 0U);
        EXPECT_EQ(entry.operation_count, 1U);
        const auto graph = service.get_local_graph(entry.function, entry.graph_version);
        ASSERT_TRUE(graph) << graph.error().message;
        EXPECT_EQ((*graph)->values.size(), entry.value_count);
        EXPECT_EQ((*graph)->memory_accesses.size(), entry.memory_access_count);
    }

    request = GlobalDfgFunctionInventoryPageRequest{};
    request.limit = 2U;
    const auto first_page = service.get_function_inventory_page(request);
    ASSERT_TRUE(first_page);
    ASSERT_TRUE(first_page->next_cursor);
    const auto added_entry = first_entry + static_cast<std::uint64_t>(function_count) * 0x100U;
    auto added_input = function_input("inventory_page_added", "ram", added_entry,
                                      {one_operation_instruction(
                                          "inventory_page_added", "ram", added_entry,
                                          operation(PcodeOpcode::return_op, std::nullopt,
                                                    {storage("const", 0U)}),
                                          return_flow())});
    ASSERT_TRUE(service.build_function(added_input));
    const auto stale_page = service.get_function_inventory_page(
        GlobalDfgFunctionInventoryPageRequest{*first_page->next_cursor, 2U});
    ASSERT_FALSE(stale_page);
    EXPECT_EQ(stale_page.error().code, DiagnosticCode::conflict);

    const auto invalid_page = service.get_function_inventory_page(
        GlobalDfgFunctionInventoryPageRequest{{}, 0U});
    ASSERT_FALSE(invalid_page);
    EXPECT_EQ(invalid_page.error().code, DiagnosticCode::invalid_argument);
    GlobalDfgFunctionInventoryPageRequest malformed_cursor_request;
    malformed_cursor_request.limit = 1U;
    malformed_cursor_request.cursor.service_instance = 1U;
    const auto malformed_cursor = service.get_function_inventory_page(malformed_cursor_request);
    ASSERT_FALSE(malformed_cursor);
    EXPECT_EQ(malformed_cursor.error().code, DiagnosticCode::invalid_argument)
        << "A default, uninitialized cursor cannot smuggle a service identity into a later query.";
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "global_dfg.service.function_inventory_page" && span.outcome == "ok" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
                   return field.key == "recode.global_dfg.inventory_page_count" &&
                          std::holds_alternative<std::int64_t>(field.value) &&
                          std::get<std::int64_t>(field.value) == 2;
               });
    }));
}

/// Verifies a continuation is tied to its originating service even when another instance has identical revisions.
/// The same graph inventory can produce equal service-local counters, so the cursor must carry a separate ephemeral
/// service identity to avoid continuing through a different source repository by accident.
TEST(GlobalDfgInventory, RejectsForeignCursorWhenSourceRevisionsMatch) {
    telemetry::SpanCaptureScope spans;
    GlobalDataFlowService first_service;
    GlobalDataFlowService second_service;
    constexpr std::uint64_t first_entry = 0xB20000U;
    for (std::size_t index = 0U; index < 2U; ++index) {
        const auto entry = first_entry + static_cast<std::uint64_t>(index) * 0x100U;
        const auto name = "inventory_foreign_cursor_" + std::to_string(index);
        auto first_input = function_input(name, "ram", entry,
                                          {one_operation_instruction(
                                              name, "ram", entry,
                                              operation(PcodeOpcode::return_op, std::nullopt,
                                                        {storage("const", 0U)}),
                                              return_flow())});
        auto second_input = function_input(name, "ram", entry,
                                           {one_operation_instruction(
                                               name, "ram", entry,
                                               operation(PcodeOpcode::return_op, std::nullopt,
                                                         {storage("const", 0U)}),
                                               return_flow())});
        ASSERT_TRUE(first_service.build_function(first_input));
        ASSERT_TRUE(second_service.build_function(second_input));
    }

    GlobalDfgFunctionInventoryPageRequest request;
    request.limit = 1U;
    const auto first_page = first_service.get_function_inventory_page(request);
    const auto second_page = second_service.get_function_inventory_page(request);
    ASSERT_TRUE(first_page);
    ASSERT_TRUE(second_page);
    ASSERT_TRUE(first_page->next_cursor);
    ASSERT_TRUE(second_page->next_cursor);
    EXPECT_EQ(first_page->target_snapshot_version, second_page->target_snapshot_version);
    EXPECT_EQ(first_page->machine_data_snapshot_version, second_page->machine_data_snapshot_version);
    EXPECT_NE(first_page->service_instance, 0U);
    EXPECT_NE(first_page->service_instance, second_page->service_instance)
        << "The query environment can distinguish services even when their local revisions match.";

    const auto foreign_continuation = second_service.get_function_inventory_page(
        GlobalDfgFunctionInventoryPageRequest{*first_page->next_cursor, 1U});
    ASSERT_FALSE(foreign_continuation);
    EXPECT_EQ(foreign_continuation.error().code, DiagnosticCode::conflict);
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "global_dfg.service.function_inventory_page" && span.outcome == "error" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
                   return field.key == "recode.global_dfg.inventory_cursor_foreign_service" &&
                          std::get_if<bool>(&field.value) && *std::get_if<bool>(&field.value);
               });
    })) << "The rejection records a bounded outcome without exposing the process-local service nonce.";
}

/// Verifies compatibility snapshots stop before loading bodies when the inventory exceeds their configured graph cap.
/// Larger callers can still enumerate the same revision-pinned metadata through pages and acquire one body at a time.
TEST(GlobalDfgInventory, CompatibilitySnapshotHonorsGraphCountBudget) {
    telemetry::SpanCaptureScope spans;
    const auto store_root = std::filesystem::temp_directory_path() /
        ("recode-gdf-snapshot-count-budget-" + std::to_string(
            std::chrono::steady_clock::now().time_since_epoch().count()));
    auto backing_store = std::make_shared<FileGlobalDfgFunctionBodyStore>(store_root);
    auto blocking_store = std::make_shared<BlockingGlobalDfgFunctionBodyStore>(backing_store);
    GlobalDfgServiceOptions options;
    options.function_body_store = blocking_store;
    options.maximum_resident_graph_body_bytes = 0U;
    options.maximum_compatibility_snapshot_graphs = 2U;
    GlobalDataFlowService service{options};
    constexpr std::uint64_t base_entry = 0xB30000U;
    for (std::size_t index = 0U; index < 3U; ++index) {
        const auto entry = base_entry + static_cast<std::uint64_t>(index) * 0x10U;
        const auto name = "snapshot_count_budget_" + std::to_string(index);
        const auto input = function_input(
            name, "ram", entry,
            {one_operation_instruction(name, "ram", entry,
                                       operation(PcodeOpcode::return_op, std::nullopt,
                                                 {storage("const", 0U)}),
                                       return_flow())});
        const auto built = service.build_function(input);
        ASSERT_TRUE(built) << (built ? std::string{} : built.error().message);
    }
    ASSERT_EQ(blocking_store->read_attempt_count(), 0U);

    const auto snapshot = service.get_function_inventory_snapshot();
    EXPECT_FALSE(snapshot.complete);
    EXPECT_EQ(snapshot.incomplete_reason, "inventory_snapshot_graph_count_limit");
    EXPECT_TRUE(snapshot.functions.empty()) << "A limited compatibility result must not expose a misleading prefix.";
    EXPECT_EQ(blocking_store->read_attempt_count(), 0U)
        << "The catalog count is enough to reject before loading any graph body.";

    const auto inventory_span = std::ranges::find(
        spans.spans(), "global_dfg.service.function_inventory_snapshot", &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(inventory_span, spans.spans().end());
    const auto manifest_count = std::ranges::find(
        inventory_span->attributes, "recode.global_dfg.inventory_snapshot.manifest_function_count",
        &telemetry::Field::key);
    ASSERT_NE(manifest_count, inventory_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(manifest_count->value));
    EXPECT_EQ(std::get<std::int64_t>(manifest_count->value), 3);
    const auto maximum_count = std::ranges::find(
        inventory_span->attributes, "recode.global_dfg.inventory_snapshot.maximum_graph_count",
        &telemetry::Field::key);
    ASSERT_NE(maximum_count, inventory_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(maximum_count->value));
    EXPECT_EQ(std::get<std::int64_t>(maximum_count->value), 2);
    EXPECT_TRUE(std::ranges::any_of(inventory_span->attributes, [](const telemetry::Field& field) {
        return field.key == "recode.global_dfg.graph_body.external_pin_handle_count" &&
               std::get_if<std::int64_t>(&field.value) && *std::get_if<std::int64_t>(&field.value) == 0;
    }));

    std::error_code cleanup_error;
    std::filesystem::remove_all(store_root, cleanup_error);
    ASSERT_FALSE(cleanup_error) << cleanup_error.message();
}

/// Verifies a body-size limit discards an oversized compatibility snapshot instead of returning the loaded prefix.
/// The rejected body is loaded only to estimate its size and must never escape as an externally pinned handle.
TEST(GlobalDfgInventory, CompatibilitySnapshotHonorsEstimatedBodyByteBudget) {
    telemetry::SpanCaptureScope spans;
    const auto store_root = std::filesystem::temp_directory_path() /
        ("recode-gdf-snapshot-byte-budget-" + std::to_string(
            std::chrono::steady_clock::now().time_since_epoch().count()));
    auto backing_store = std::make_shared<FileGlobalDfgFunctionBodyStore>(store_root);
    auto blocking_store = std::make_shared<BlockingGlobalDfgFunctionBodyStore>(backing_store);
    GlobalDfgServiceOptions options;
    options.function_body_store = blocking_store;
    options.maximum_resident_graph_body_bytes = 0U;
    options.maximum_compatibility_snapshot_graphs = 2U;
    options.maximum_compatibility_snapshot_body_bytes = 1U;
    GlobalDataFlowService service{options};
    constexpr std::uint64_t entry = 0xB30100U;
    const auto input = function_input(
        "snapshot_byte_budget", "ram", entry,
        {one_operation_instruction("snapshot_byte_budget", "ram", entry,
                                   operation(PcodeOpcode::copy, storage("unique", 0x20U, 8U),
                                             {storage("register", 0x08U, 8U)})),
         one_operation_instruction("snapshot_byte_budget", "ram", entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}),
                                   return_flow())});
    {
        const auto built = service.build_function(input);
        ASSERT_TRUE(built) << (built ? std::string{} : built.error().message);
    }

    const auto snapshot = service.get_function_inventory_snapshot();
    EXPECT_FALSE(snapshot.complete);
    EXPECT_EQ(snapshot.incomplete_reason, "inventory_snapshot_body_byte_limit");
    EXPECT_TRUE(snapshot.functions.empty()) << "An oversized body must not escape as a partial snapshot.";
    EXPECT_EQ(blocking_store->read_attempt_count(), 0U)
        << "Published body-size estimates let the compatibility path reject before reading any body record.";
    const auto inventory_span = std::ranges::find(
        spans.spans(), "global_dfg.service.function_inventory_snapshot", &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(inventory_span, spans.spans().end());
    const auto attempted_body_bytes = std::ranges::find(
        inventory_span->attributes, "recode.global_dfg.inventory_snapshot.estimated_body_bytes",
        &telemetry::Field::key);
    ASSERT_NE(attempted_body_bytes, inventory_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(attempted_body_bytes->value));
    EXPECT_GT(std::get<std::int64_t>(attempted_body_bytes->value), 1)
        << "The span reports the attempted aggregate estimate that triggered the limit.";
    EXPECT_TRUE(std::ranges::any_of(inventory_span->attributes, [](const telemetry::Field& field) {
        return field.key == "recode.global_dfg.inventory_snapshot.maximum_body_bytes" &&
               std::get_if<std::int64_t>(&field.value) && *std::get_if<std::int64_t>(&field.value) == 1;
    }));
    EXPECT_TRUE(std::ranges::any_of(inventory_span->attributes, [](const telemetry::Field& field) {
        return field.key == "recode.global_dfg.graph_body.external_pin_handle_count" &&
               std::get_if<std::int64_t>(&field.value) && *std::get_if<std::int64_t>(&field.value) == 0;
    })) << "The rejected body may be loaded transiently but is never exported as a compatibility pin.";

    std::error_code cleanup_error;
    std::filesystem::remove_all(store_root, cleanup_error);
    ASSERT_FALSE(cleanup_error) << cleanup_error.message();
}

/// Verifies an explicit graph-body lease consumes one bounded slot until its move-only owner is destroyed.
/// The two bodies share one service budget so the assertions detect permit duplication, early release, or leakage.
TEST(GlobalDfgInventory, BoundedGraphLeasesReleaseOnMoveAndDestruction) {
    telemetry::SpanCaptureScope spans;
    GlobalDfgServiceOptions options;
    options.maximum_active_graph_leases = 1U;
    GlobalDataFlowService service{options};
    constexpr std::uint64_t first_entry = 0xB40000U;
    for (std::size_t index = 0U; index < 2U; ++index) {
        const auto entry = first_entry + static_cast<std::uint64_t>(index) * 0x100U;
        const auto name = "bounded_graph_lease_" + std::to_string(index);
        auto input = function_input(name, "ram", entry,
                                    {one_operation_instruction(
                                        name, "ram", entry,
                                        operation(PcodeOpcode::return_op, std::nullopt,
                                                  {storage("const", 0U)}),
                                        return_flow())});
        ASSERT_TRUE(service.build_function(input));
    }

    GlobalDfgFunctionInventoryPageRequest request;
    request.limit = 2U;
    const auto page = service.get_function_inventory_page(request);
    ASSERT_TRUE(page);
    ASSERT_EQ(page->functions.size(), 2U);

    const auto stale = service.lease_local_graph(page->functions[0].function,
                                                  page->functions[0].graph_version + 1U);
    ASSERT_FALSE(stale);
    EXPECT_EQ(stale.error().code, DiagnosticCode::invalid_argument);

    {
        auto first_result = service.lease_local_graph(page->functions[0].function,
                                                       page->functions[0].graph_version);
        ASSERT_TRUE(first_result) << first_result.error().message;
        EXPECT_EQ((**first_result).graph_version, page->functions[0].graph_version);

        // Moving transfers the same permit; it must not make room for another graph while the new owner lives.
        auto moved_lease = std::move(*first_result);
        EXPECT_FALSE(static_cast<bool>(*first_result));
        const auto over_budget = service.lease_local_graph(page->functions[1].function,
                                                            page->functions[1].graph_version);
        ASSERT_FALSE(over_budget);
        EXPECT_EQ(over_budget.error().code, DiagnosticCode::resource_unavailable);
        EXPECT_EQ(moved_lease->function, page->functions[0].function);
    }

    // Scope exit returns the permit even though the immutable body remains available in the service repository.
    const auto after_release = service.lease_local_graph(page->functions[1].function,
                                                          page->functions[1].graph_version);
    ASSERT_TRUE(after_release) << after_release.error().message;
    EXPECT_EQ((**after_release).function, page->functions[1].function);
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "global_dfg.service.lease_local_graph" && span.outcome == "error" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
                   return field.key == "recode.global_dfg.maximum_graph_lease_count" &&
                          std::get_if<std::int64_t>(&field.value) && *std::get_if<std::int64_t>(&field.value) == 1;
               });
    })) << "Lease-budget exhaustion must remain visible through a bounded result attribute.";

    GlobalDfgServiceOptions disabled_options;
    disabled_options.maximum_active_graph_leases = 0U;
    GlobalDataFlowService disabled_service{disabled_options};
    const auto disabled_input = function_input(
        "disabled_graph_lease", "ram", first_entry + 0x300U,
        {one_operation_instruction("disabled_graph_lease", "ram", first_entry + 0x300U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U)}),
                                   return_flow())});
    ASSERT_TRUE(disabled_service.build_function(disabled_input));
    const auto disabled = disabled_service.lease_local_graph(disabled_input.function.key);
    ASSERT_FALSE(disabled);
    EXPECT_EQ(disabled.error().code, DiagnosticCode::resource_unavailable);
}

/// Verifies a bulk caller can suppress one telemetry span per acquired graph without suppressing lease behavior.
TEST(GlobalDfgInventory, BulkGraphLeaseCanUseAggregateTelemetry) {
    telemetry::SpanCaptureScope spans;
    GlobalDataFlowService service;
    constexpr std::uint64_t entry = 0xB40300U;
    const auto input = function_input(
        "aggregate_graph_lease_telemetry", "ram", entry,
        {one_operation_instruction("aggregate_graph_lease_telemetry", "ram", entry,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    const auto built = service.build_function(input);
    ASSERT_TRUE(built) << (built ? std::string{} : built.error().message);
    const auto function = input.function.key;
    const auto graph_version = (*built)->graph_version;
    const auto lease_span_count = [&] {
        return std::ranges::count_if(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
            return span.name == "global_dfg.service.lease_local_graph";
        });
    };

    const auto before_aggregate_lease = lease_span_count();
    {
        const auto aggregate_lease = service.lease_local_graph(
            function, graph_version, GlobalDfgGraphLeasePolicy{.aggregate_telemetry = true});
        ASSERT_TRUE(aggregate_lease) << (aggregate_lease ? std::string{} : aggregate_lease.error().message);
        EXPECT_EQ((**aggregate_lease).function, function);
    }
    EXPECT_EQ(lease_span_count(), before_aggregate_lease)
        << "The bulk policy suppresses only the per-graph span; it still returns a bounded RAII lease.";

    {
        const auto detailed_lease = service.lease_local_graph(function, graph_version);
        ASSERT_TRUE(detailed_lease) << (detailed_lease ? std::string{} : detailed_lease.error().message);
        EXPECT_EQ((**detailed_lease).graph_version, graph_version);
    }
    EXPECT_EQ(lease_span_count(), before_aggregate_lease + 1)
        << "Standalone graph leases retain their detailed telemetry by default.";
}

/// Verifies a projection consumer can release the directory's cache ownership while its graph lease remains valid.
/// The build-returned handle is released first so the directory cache is the only prior strong body owner.
TEST(GlobalDfgInventory, ProjectionLeaseCanReleaseDirectoryCacheReference) {
    telemetry::SpanCaptureScope spans;
    GlobalDataFlowService service;
    constexpr std::uint64_t entry = 0xB40380U;
    const auto input = function_input(
        "projection_transient_graph_lease", "ram", entry,
        {one_operation_instruction("projection_transient_graph_lease", "ram", entry,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    std::uint64_t graph_version{};
    {
        const auto built = service.build_function(input);
        ASSERT_TRUE(built) << (built ? std::string{} : built.error().message);
        graph_version = (*built)->graph_version;
    }
    {
        const auto lease = service.lease_local_graph(
            input.function.key, graph_version,
            GlobalDfgGraphLeasePolicy{.release_cached_body_after_acquire = true});
        ASSERT_TRUE(lease) << (lease ? std::string{} : lease.error().message);
        EXPECT_EQ((*lease)->function, input.function.key);
        EXPECT_EQ((*lease)->graph_version, graph_version)
            << "Releasing the cache reference must leave the exact leased revision alive.";
    }

    const auto captured_spans = spans.spans();
    const auto lease_span = std::ranges::find(
        captured_spans, "global_dfg.service.lease_local_graph", &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(lease_span, captured_spans.end());
    const auto attribute = [&](std::string_view key) {
        return std::ranges::find(lease_span->attributes, key, &telemetry::Field::key);
    };
    const auto requested = attribute("recode.global_dfg.graph_body.release_cached_reference_requested");
    ASSERT_NE(requested, lease_span->attributes.end());
    ASSERT_NE(std::get_if<bool>(&requested->value), nullptr);
    EXPECT_TRUE(*std::get_if<bool>(&requested->value));
    const auto released = attribute("recode.global_dfg.graph_body.cached_reference_released");
    ASSERT_NE(released, lease_span->attributes.end());
    ASSERT_NE(std::get_if<bool>(&released->value), nullptr);
    EXPECT_TRUE(*std::get_if<bool>(&released->value));
    const auto resident_bytes = attribute("recode.global_dfg.graph_body.resident_bytes");
    ASSERT_NE(resident_bytes, lease_span->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&resident_bytes->value), nullptr);
    EXPECT_EQ(*std::get_if<std::int64_t>(&resident_bytes->value), 0)
        << "The LRU should no longer retain the leased body, even though the current lease is still valid.";
}

/// Verifies bulk body-store I/O is summarized while standalone body-store queries retain per-record spans.
TEST(GlobalDfgServiceBodyResidency, AggregateCallInputSuppressesNestedColdBodySpans) {
    const auto sequence = std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    const auto root = std::filesystem::temp_directory_path() /
        ("recode-gdf-aggregate-call-input-body-" + sequence);
    auto store = std::make_shared<FileGlobalDfgFunctionBodyStore>(root);
    GlobalDfgServiceOptions options;
    options.function_body_store = store;
    options.maximum_resident_graph_body_bytes = 0U;
    GlobalDataFlowService service{options};

    constexpr std::uint64_t callee_entry = 0xB40400U;
    constexpr std::uint64_t caller_entry = 0xB40500U;
    const std::string callee_name{"aggregate_call_input_callee"};
    const std::string caller_name{"aggregate_call_input_caller"};
    const FlowInfo call_flow{FlowKind::call, Address{AddressSpaceId{"ram"}, callee_entry},
                             std::nullopt, true, false};
    telemetry::SpanCaptureScope spans;
    std::string call_site;
    {
        const std::array<GlobalDfgFunctionInput, 2U> inputs{
            function_input(callee_name, "ram", callee_entry,
                           {one_operation_instruction(callee_name, "ram", callee_entry,
                                                      operation(PcodeOpcode::return_op, std::nullopt,
                                                                {storage("const", 0U)}),
                                                      return_flow())}),
            function_input(caller_name, "ram", caller_entry,
                           {one_operation_instruction(caller_name, "ram", caller_entry,
                                                      operation(PcodeOpcode::call, std::nullopt,
                                                                {storage("const", callee_entry, 8U)}),
                                                      call_flow),
                            one_operation_instruction(caller_name, "ram", caller_entry + 1U,
                                                      operation(PcodeOpcode::return_op, std::nullopt,
                                                                {storage("const", 0U)}),
                                                      return_flow())})};
        const auto batch = service.build_functions(inputs);
        ASSERT_TRUE(batch) << (batch ? std::string{} : batch.error().message);
        ASSERT_EQ(batch->size(), 2U);
        const auto boundary = std::ranges::find_if((*batch)[1U]->call_boundaries, [](const auto& candidate) {
            return candidate.kind == GlobalDfgCallKind::direct;
        });
        ASSERT_NE(boundary, (*batch)[1U]->call_boundaries.end());
        call_site = boundary->id;
    }

    const auto count_spans = [&](std::string_view name) {
        return std::ranges::count_if(spans.spans(), [&](const telemetry::CapturedSpanRecord& span) {
            return span.name == name;
        });
    };
    const auto count_body_reads = [&] {
        return count_spans("global_dfg.body_store.read");
    };

    EXPECT_EQ(count_spans("global_dfg.body_store.write"), 0)
        << "Bulk publication emits one build_functions span instead of one body-store write span per function.";
    EXPECT_EQ(count_spans("global_dfg.service.build_functions"), 1);

    GlobalDfgQueryPolicy aggregate_policy;
    aggregate_policy.aggregate_call_boundary_query_telemetry = true;
    const auto aggregate_result = service.resolve_call_input(
        call_site, GlobalDfgLocation{storage("register", 0x08U, 8U), false, {}}, aggregate_policy);
    ASSERT_TRUE(aggregate_result) << (aggregate_result ? std::string{} : aggregate_result.error().message);
    EXPECT_EQ(count_spans("global_dfg.query.resolve_call_input"), 0);
    EXPECT_EQ(count_spans("global_dfg.service.graph_body_reload"), 0);
    EXPECT_EQ(count_spans("global_dfg.service.reload_function_body"), 0)
        << "A bulk call query suppresses its own span and the nested storage/rebuild spans, while the operation "
           "still performs normal revision-checked body acquisition.";
    EXPECT_EQ(count_body_reads(), 0)
        << "A bulk query suppresses nested per-body I/O spans but still performs normal revision-checked reads.";

    const auto detailed_result = service.resolve_call_input(
        call_site, GlobalDfgLocation{storage("register", 0x08U, 8U), false, {}});
    ASSERT_TRUE(detailed_result) << (detailed_result ? std::string{} : detailed_result.error().message);
    EXPECT_EQ(count_spans("global_dfg.query.resolve_call_input"), 1);
    EXPECT_EQ(count_spans("global_dfg.service.graph_body_reload"), 1);
    EXPECT_EQ(count_spans("global_dfg.service.reload_function_body"), 1)
        << "Standalone call queries retain detailed cold-body telemetry by default.";
    EXPECT_EQ(count_body_reads(), 1);

    std::error_code cleanup_error;
    std::filesystem::remove_all(root, cleanup_error);
    ASSERT_FALSE(cleanup_error) << cleanup_error.message();
}

} // namespace recode::services::global_dfg::tests
