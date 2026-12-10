// Module purpose: These tests exercise cancellation boundaries in the durable Program Semantic Model codec using
// machine-backed semantic tables. They pin deterministic bytes, verify that large encode/decode passes stop within
// bounded row or parser intervals, and require typed telemetry outcomes without exposing serialized payloads.
module;

#include <gtest/gtest.h>

export module recode.service.class_recovery.snapshot_codec_tests;

import std;
import recode.core.address;
import recode.core.address_space;
import recode.core.contracts.class_recovery;
import recode.core.contracts.global_dfg;
import recode.core.diagnostics;
import recode.core.pcode_opcode;
import recode.core.storage_location;
import recode.observability.telemetry;
import recode.service.class_recovery;
import recode.service.class_recovery.service_call_test_helpers;
import recode.service.class_recovery.snapshot_codec;
import recode.service.class_recovery.snapshot_store;
import recode.service.global_dfg;
import global_dfg.test_support;

namespace recode::services::class_recovery::snapshot_codec_tests {

using recode::core::Address;
using recode::core::AddressSpaceId;
using recode::core::DiagnosticCode;
using recode::core::PcodeOpcode;
using recode::core::StorageLocation;
using recode::core::contracts::GlobalDfgFunctionInput;
using recode::core::contracts::ProgramSemanticModel;
namespace telemetry = recode::observability::telemetry;

/// Owns a unique filesystem root so the compact-codec durability check cannot reuse another test generation.
class ScopedCompactSnapshotDirectory final {
public:
    /// Creates a task-specific temporary repository path without creating files before the store publishes bytes.
    /// @param suffix Short scenario label used only to make a failed local run inspectable.
    explicit ScopedCompactSnapshotDirectory(std::string_view suffix)
        : path_(std::filesystem::temp_directory_path() /
                ("recode-psm-compact-snapshot-" + std::string{suffix} + "-" +
                 std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()))) {}

    /// Removes only the unique root created for this fixture after every store object has left scope.
    ~ScopedCompactSnapshotDirectory() {
        std::error_code ignored_error;
        std::filesystem::remove_all(path_, ignored_error);
    }

    /// Returns the private path passed to the store under test.
    /// @return Stable owned repository path.
    [[nodiscard]] const std::filesystem::path& path() const noexcept { return path_; }

private:
    /// Unique repository root whose lifetime matches the test fixture.
    std::filesystem::path path_;
};

/// Builds one legal Low P-code function with enough independent semantic rows to exercise both codec batch limits.
/// Independent copies are a compact machine-backed stressor: each COPY creates a distinct occurrence and value,
/// while keeping the Low P-code dependency depth shallow so this test measures codec batching rather than recursive
/// graph-builder behavior. The resulting model remains valid because every output has a unique-space identity.
/// @param operation_count Positive number of independent COPY operations to create in the function body.
/// @return Function input with the requested number of independent COPY operations and one returned value.
/// @pre operation_count is greater than zero so the return register has a defined fixture source.
[[nodiscard]] GlobalDfgFunctionInput large_snapshot_codec_fixture(std::size_t operation_count = 10000U) {
    using recode::services::global_dfg::tests::function_input;
    using recode::services::global_dfg::tests::instruction;
    using recode::services::global_dfg::tests::operation;
    using recode::services::global_dfg::tests::return_flow;
    using recode::services::global_dfg::tests::storage;

    constexpr std::uint64_t entry{0x8c0000U};
    const std::string function_name{"snapshot_codec_cancellation_fixture"};
    std::vector<recode::core::PcodeOp> operations;
    operations.reserve(operation_count + 1U);
    const auto input = storage("register", 0x08U, 8U);
    StorageLocation last_output = input;
    for (std::size_t index = 0U; index < operation_count; ++index) {
        const auto destination = storage("unique", entry + 0x100U + index * 8U, 8U);
        operations.push_back(operation(PcodeOpcode::copy, destination, {input}));
        last_output = destination;
    }
    operations.push_back(operation(PcodeOpcode::copy, storage("register", 0U, 8U), {last_output}));
    return function_input(function_name, "ram", entry,
                          {instruction(function_name, Address{AddressSpaceId{"ram"}, entry},
                                       std::move(operations), return_flow())});
}

/// Returns one captured string-valued span attribute when its key is present and correctly typed.
/// @param span Completed lifecycle span captured from the synchronous test operation.
/// @param key Exact bounded attribute name expected from the codec contract.
/// @return Attribute string view, or no value when the key is absent or has another scalar type.
[[nodiscard]] std::optional<std::string_view> string_attribute(
    const telemetry::CapturedSpanRecord& span, std::string_view key) {
    const auto attribute = std::ranges::find(span.attributes, key, &telemetry::Field::key);
    if (attribute == span.attributes.end())
        return std::nullopt;
    const auto* value = std::get_if<std::string>(&attribute->value);
    return value ? std::optional<std::string_view>{*value} : std::nullopt;
}

/// Returns one captured signed counter attribute when its key is present and correctly typed.
/// @param span Completed lifecycle span captured from the synchronous test operation.
/// @param key Exact bounded counter attribute name expected from the codec contract.
/// @return Counter value, or no value when the key is absent or has another scalar type.
[[nodiscard]] std::optional<std::int64_t> integer_attribute(
    const telemetry::CapturedSpanRecord& span, std::string_view key) {
    const auto attribute = std::ranges::find(span.attributes, key, &telemetry::Field::key);
    if (attribute == span.attributes.end())
        return std::nullopt;
    const auto* value = std::get_if<std::int64_t>(&attribute->value);
    return value ? std::optional<std::int64_t>{*value} : std::nullopt;
}

/// Verifies cancellation while validating large tables and parsing a large snapshot, while preserving canonical bytes.
/// Both cancellation callbacks become active only after bounded work has begun, so these assertions protect the
/// service contract against accidental all-or-nothing serialization and uninterruptible JSON DOM construction.
TEST(ClassRecoverySnapshotCodec, CancelsAtBoundedValidationAndParserIntervalsWithoutChangingCanonicalBytes) {
    telemetry::SpanCaptureScope spans;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto graph = global_dfg->build_function(large_snapshot_codec_fixture());
    ASSERT_TRUE(graph) << graph.error().message;
    const auto model = semantic_service->build(*global_dfg, "snapshot-codec-cancellation-program-v1");
    ASSERT_TRUE(model) << model.error().message;
    ASSERT_NE(*model, nullptr);
    ASSERT_GT((*model)->occurrences.size(), 512U)
        << "The fixture must exceed a single bounded codec row interval.";

    const auto encoded = semantic_service->encode_snapshot(**model);
    ASSERT_TRUE(encoded) << encoded.error().message;
    const auto repeated_encoding = semantic_service->encode_snapshot(**model);
    ASSERT_TRUE(repeated_encoding) << repeated_encoding.error().message;
    EXPECT_EQ(*repeated_encoding, *encoded)
        << "Cooperative cancellation instrumentation must not perturb canonical schema bytes.";

    std::size_t encode_probe_calls{};
    const auto cancelled_encode = semantic_service->encode_snapshot(**model, [&] {
        return ++encode_probe_calls >= 7U;
    });
    ASSERT_FALSE(cancelled_encode);
    EXPECT_EQ(cancelled_encode.error().code, DiagnosticCode::cancelled);
    EXPECT_GE(encode_probe_calls, 7U);

    const auto restored = semantic_service->decode_snapshot(*encoded);
    ASSERT_TRUE(restored) << restored.error().message;
    EXPECT_EQ((*restored)->model_id, (*model)->model_id);
    const auto service_decode_spans = spans.spans();
    const auto service_decode_span = std::ranges::find_if(service_decode_spans, [](const auto& span) {
        return span.name == "class_recovery.decode_snapshot" && span.outcome == "ok";
    });
    ASSERT_NE(service_decode_span, service_decode_spans.end());
    const auto copy_performed = std::ranges::find(
        service_decode_span->attributes, "class_recovery.decode.model_copy_performed", &telemetry::Field::key);
    ASSERT_NE(copy_performed, service_decode_span->attributes.end());
    ASSERT_NE(std::get_if<bool>(&copy_performed->value), nullptr);
    EXPECT_FALSE(std::get<bool>(copy_performed->value))
        << "Snapshot reload must transfer the decoded model into reindexing rather than cloning all canonical rows.";
    const auto model_owners = std::ranges::find(
        service_decode_span->attributes, "class_recovery.decode.model_owners_before_reindex",
        &telemetry::Field::key);
    ASSERT_NE(model_owners, service_decode_span->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&model_owners->value), nullptr);
    EXPECT_EQ(std::get<std::int64_t>(model_owners->value), 1)
        << "The decoder's unique mutable owner should be moved into query-index rebuild and spill.";
    const auto transfer_strategy = std::ranges::find(
        service_decode_span->attributes, "class_recovery.decode.model_transfer_strategy", &telemetry::Field::key);
    ASSERT_NE(transfer_strategy, service_decode_span->attributes.end());
    ASSERT_NE(std::get_if<std::string>(&transfer_strategy->value), nullptr);
    EXPECT_EQ(std::get<std::string>(transfer_strategy->value), "move_decoded_model");
    const auto round_tripped = semantic_service->encode_snapshot(**restored);
    ASSERT_TRUE(round_tripped) << round_tripped.error().message;
    EXPECT_EQ(*round_tripped, *encoded)
        << "Streaming row batches must preserve every typed table and the canonical serialized form.";

    std::size_t decode_probe_calls{};
    const auto cancelled_decode = semantic_service->decode_snapshot(*encoded, [&] {
        return ++decode_probe_calls >= 3U;
    });
    ASSERT_FALSE(cancelled_decode);
    EXPECT_EQ(cancelled_decode.error().code, DiagnosticCode::cancelled);
    EXPECT_EQ(decode_probe_calls, 3U)
        << "The third probe should stop JSON parsing at the first 256-event checkpoint.";

    const auto captured = spans.spans();
    const auto encoded_cancel_span = std::ranges::find_if(captured, [](const auto& span) {
        return span.name == "class_recovery.snapshot_codec.encode" && span.outcome == "error";
    });
    ASSERT_NE(encoded_cancel_span, captured.end());
    EXPECT_EQ(string_attribute(*encoded_cancel_span, "recode.error.stage"), "model_validation");
    const auto encoded_rows = integer_attribute(*encoded_cancel_span,
                                               "class_recovery.snapshot_codec.rows_visited");
    ASSERT_TRUE(encoded_rows);
    EXPECT_GE(*encoded_rows, 256);
    const auto encoded_cancel_probes = integer_attribute(
        *encoded_cancel_span, "class_recovery.snapshot_codec.cancellation_probe_calls");
    ASSERT_TRUE(encoded_cancel_probes);
    EXPECT_GE(*encoded_cancel_probes, 7);

    const auto decoded_cancel_span = std::ranges::find_if(captured, [](const auto& span) {
        return span.name == "class_recovery.snapshot_codec.decode" && span.outcome == "error";
    });
    ASSERT_NE(decoded_cancel_span, captured.end());
    EXPECT_EQ(string_attribute(*decoded_cancel_span, "recode.error.stage"), "json_header_scan");
    const auto parser_events = integer_attribute(*decoded_cancel_span,
                                                  "class_recovery.snapshot_codec.parser_events");
    ASSERT_TRUE(parser_events);
    EXPECT_GE(*parser_events, 256);
    const auto decoded_success_span = std::ranges::find_if(captured, [](const auto& span) {
        return span.name == "class_recovery.snapshot_codec.decode" && span.outcome == "ok";
    });
    ASSERT_NE(decoded_success_span, captured.end());
    const auto decode_tables = integer_attribute(
        *decoded_success_span, "class_recovery.snapshot_codec.streaming_decode_tables");
    ASSERT_TRUE(decode_tables);
    EXPECT_GE(*decode_tables, 20);
    const auto decode_rows = integer_attribute(
        *decoded_success_span, "class_recovery.snapshot_codec.streaming_decode_rows");
    ASSERT_TRUE(decode_rows);
    EXPECT_GE(*decode_rows, static_cast<std::int64_t>((*model)->occurrences.size()));
    const auto decode_batches = integer_attribute(
        *decoded_success_span, "class_recovery.snapshot_codec.streaming_decode_batches");
    ASSERT_TRUE(decode_batches);
    EXPECT_GT(*decode_batches, 0);
    const auto split_tables = integer_attribute(
        *decoded_success_span, "class_recovery.snapshot_codec.streaming_decode_split_tables");
    ASSERT_TRUE(split_tables);
    EXPECT_GT(*split_tables, 0)
        << "The fixture's large operation/value tables must cross the bounded row-count batch boundary.";
    const auto largest_decode_row = integer_attribute(
        *decoded_success_span, "class_recovery.snapshot_codec.largest_decode_row_estimate_bytes");
    ASSERT_TRUE(largest_decode_row);
    EXPECT_GT(*largest_decode_row, 96)
        << "The row estimate must include flat object keys and scalar values, not just nested payloads.";
    const auto largest_decode_batch = integer_attribute(
        *decoded_success_span, "class_recovery.snapshot_codec.largest_decode_batch_estimate_bytes");
    ASSERT_TRUE(largest_decode_batch);
    EXPECT_LE(*largest_decode_batch, 4 * 1024 * 1024);
    const auto encoded_success_span = std::ranges::find_if(captured, [](const auto& span) {
        return span.name == "class_recovery.snapshot_codec.encode" && span.outcome == "ok";
    });
    ASSERT_NE(encoded_success_span, captured.end());
    const auto streamed_tables = integer_attribute(
        *encoded_success_span, "class_recovery.snapshot_codec.streamed_tables");
    ASSERT_TRUE(streamed_tables);
    EXPECT_GE(*streamed_tables, 20)
        << "The encoder should report its top-level model tables without recording table names as attributes.";
    const auto streamed_rows = integer_attribute(
        *encoded_success_span, "class_recovery.snapshot_codec.streamed_rows");
    ASSERT_TRUE(streamed_rows);
    EXPECT_GE(*streamed_rows, static_cast<std::int64_t>((*model)->occurrences.size()));
    const auto largest_table = integer_attribute(
        *encoded_success_span, "class_recovery.snapshot_codec.largest_table_payload_bytes");
    ASSERT_TRUE(largest_table);
    EXPECT_GT(*largest_table, 0);
    EXPECT_LT(*largest_table, static_cast<std::int64_t>(encoded->size()));
    EXPECT_TRUE(std::ranges::any_of(captured, [](const auto& span) {
        return span.name == "class_recovery.encode_snapshot" && span.outcome == "error" &&
               string_attribute(span, "recode.error.code") == "cancelled";
    })) << "The public service lifecycle span must carry the typed cancellation outcome.";
}

/// Exercises the soft batch target, hard estimated row limit, and maximum JSON nesting before a model is published.
/// Oversized row members are unknown schema extensions, so the valid medium case also verifies forward compatibility.
TEST(ClassRecoverySnapshotCodec, EnforcesSingleRowAndNestingBudgetsWithoutBreakingRoundTrips) {
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto graph = global_dfg->build_function(large_snapshot_codec_fixture(1U));
    ASSERT_TRUE(graph) << graph.error().message;
    const auto model = semantic_service->build(*global_dfg, "snapshot-codec-row-budget-program-v1");
    ASSERT_TRUE(model) << model.error().message;
    ASSERT_NE(*model, nullptr);

    const auto encoded = semantic_service->encode_snapshot(**model);
    ASSERT_TRUE(encoded) << encoded.error().message;
    constexpr std::string_view function_table_marker{"\"functions\":["};
    const auto function_table = encoded->find(function_table_marker);
    ASSERT_NE(function_table, std::string::npos);
    const auto function_row = encoded->find('{', function_table + function_table_marker.size());
    ASSERT_NE(function_row, std::string::npos)
        << "The fixture must contain one machine-backed function row to exercise row-local staging.";
    const auto row_extension_insertion = function_row + 1U;
    const auto add_padding_extension = [row_extension_insertion](std::string snapshot, std::size_t payload_bytes) {
        std::string member;
        member.reserve(payload_bytes + 32U);
        member.append("\"codec_padding\":\"");
        member.append(payload_bytes, 'x');
        member.append("\",");
        snapshot.insert(row_extension_insertion, member);
        return snapshot;
    };

    constexpr std::size_t medium_padding_bytes{3U * 1024U * 1024U};
    const auto medium_snapshot = add_padding_extension(*encoded, medium_padding_bytes);
    telemetry::SpanCaptureScope spans;
    const auto medium_decode = semantic_service->decode_snapshot(medium_snapshot);
    ASSERT_TRUE(medium_decode) << medium_decode.error().message;
    EXPECT_EQ((*medium_decode)->model_id, (*model)->model_id);
    const auto decode_spans = spans.spans();
    const auto decode_span = std::ranges::find_if(decode_spans, [](const auto& span) {
        return span.name == "class_recovery.snapshot_codec.decode" && span.outcome == "ok";
    });
    ASSERT_NE(decode_span, decode_spans.end());
    const auto largest_row = integer_attribute(
        *decode_span, "class_recovery.snapshot_codec.largest_decode_row_estimate_bytes");
    ASSERT_TRUE(largest_row);
    const auto largest_batch = integer_attribute(
        *decode_span, "class_recovery.snapshot_codec.largest_decode_batch_estimate_bytes");
    ASSERT_TRUE(largest_batch);
    const auto batch_budget = integer_attribute(
        *decode_span, "class_recovery.snapshot_codec.decode_batch_estimate_budget_bytes");
    ASSERT_TRUE(batch_budget);
    EXPECT_GT(*largest_row, *batch_budget)
        << "Flat unknown row members must count toward the estimate even when the typed decoder ignores them.";
    EXPECT_GT(*largest_batch, *batch_budget)
        << "One row above the batch target is accepted alone instead of being misreported as an exact multi-row batch.";
    EXPECT_LE(*largest_row, 64 * 1024 * 1024);

    const auto canonical_round_trip = semantic_service->encode_snapshot(**medium_decode);
    ASSERT_TRUE(canonical_round_trip) << canonical_round_trip.error().message;
    EXPECT_EQ(*canonical_round_trip, *encoded)
        << "Unknown row extensions are discarded while known semantic rows retain canonical bytes.";

    constexpr std::size_t rejected_padding_bytes{33U * 1024U * 1024U};
    const auto oversized_row_snapshot = add_padding_extension(*encoded, rejected_padding_bytes);
    const auto oversized_row_decode = semantic_service->decode_snapshot(oversized_row_snapshot);
    ASSERT_FALSE(oversized_row_decode);
    EXPECT_EQ(oversized_row_decode.error().code, DiagnosticCode::resource_unavailable);
    EXPECT_NE(oversized_row_decode.error().message.find("row"), std::string::npos);

    constexpr std::size_t excessive_nesting{600U};
    std::string nested_extension;
    nested_extension.reserve(excessive_nesting * 2U + 1U);
    nested_extension.append(excessive_nesting, '[');
    nested_extension.push_back('0');
    nested_extension.append(excessive_nesting, ']');
    std::string deeply_nested_snapshot = *encoded;
    deeply_nested_snapshot.insert(row_extension_insertion, "\"codec_depth\":" + nested_extension + ",");
    const auto deep_decode = semantic_service->decode_snapshot(deeply_nested_snapshot);
    ASSERT_FALSE(deep_decode);
    EXPECT_EQ(deep_decode.error().code, DiagnosticCode::resource_unavailable);
    EXPECT_NE(deep_decode.error().message.find("nesting depth"), std::string::npos);
}

/// Verifies the service's whole-build publication path from Low P-code to a fresh-store decoded generation.
/// This protects the contract that callers can retain a compact locator and bounded metadata after model tables,
/// source graph bodies, and the temporary encoded buffer leave the publication operation.
TEST(ClassRecoverySnapshotPublication, BuildsAndPublishesCompactGenerationEndToEnd) {
    telemetry::SpanCaptureScope spans;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto graph = global_dfg->build_function(large_snapshot_codec_fixture(24U));
    ASSERT_TRUE(graph) << graph.error().message;

    ScopedCompactSnapshotDirectory repository{"build-and-publish"};
    recode::services::class_recovery::FileSemanticSnapshotStore publisher{repository.path()};
    const auto publication = recode::services::class_recovery::tests::build_and_publish_semantic_snapshot_for_test(
        *semantic_service, *global_dfg, "snapshot-publication-whole-build-v1", publisher);
    ASSERT_TRUE(publication) << publication.error().message;
    EXPECT_FALSE(publication->model_id.empty());
    EXPECT_FALSE(publication->locator.empty());
    EXPECT_GT(publication->encoded_byte_count, 0U);
    EXPECT_EQ(publication->function_count, 1U);
    EXPECT_GT(publication->occurrence_count, 0U);

    // A new store instance demonstrates that the locator resolves committed bytes without publisher state.
    recode::services::class_recovery::FileSemanticSnapshotStore reloader{repository.path()};
    const auto durable_bytes = reloader.load_snapshot(publication->locator);
    ASSERT_TRUE(durable_bytes) << durable_bytes.error().message;
    EXPECT_EQ(durable_bytes->size(), publication->encoded_byte_count);
    const auto restored = semantic_service->decode_snapshot(*durable_bytes);
    ASSERT_TRUE(restored) << restored.error().message;
    EXPECT_EQ((*restored)->model_id, publication->model_id);
    EXPECT_EQ((*restored)->functions.size(), publication->function_count);
    EXPECT_EQ((*restored)->occurrences.size(), publication->occurrence_count);
    EXPECT_EQ((*restored)->complete, publication->complete);

    const auto captured = spans.spans();
    EXPECT_TRUE(std::ranges::any_of(captured, [](const auto& span) {
        return span.name == "class_recovery.build_and_publish_snapshot" && span.outcome == "ok";
    })) << "The combined build-to-store boundary should report its own successful outcome.";
    EXPECT_TRUE(std::ranges::any_of(captured, [](const auto& span) {
        return span.name == "class_recovery.snapshot_store.publish_stream" && span.outcome == "ok";
    }));
    EXPECT_TRUE(std::ranges::any_of(captured, [](const auto& span) {
        return span.name == "class_recovery.snapshot_codec.encode_compact_stream" && span.outcome == "ok";
    }));
    EXPECT_TRUE(std::ranges::any_of(captured, [](const auto& span) {
        return span.name == "class_recovery.snapshot_store.load" && span.outcome == "ok";
    }));
}

/// Verifies a failed prepublication observer cannot leave a visible PSM snapshot generation.
/// Runtime uses this observer for its staged SQLite query index, which must not make the semantic snapshot visible
/// when task cancellation or resource admission interrupts index materialization.
TEST(ClassRecoverySnapshotPublication, CancelledPrepublicationObserverDoesNotPublishSnapshot) {
    telemetry::SpanCaptureScope spans;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto graph = global_dfg->build_function(large_snapshot_codec_fixture(24U));
    ASSERT_TRUE(graph) << graph.error().message;

    ScopedCompactSnapshotDirectory repository{"cancelled-prepublication-observer"};
    recode::services::class_recovery::FileSemanticSnapshotStore publisher{repository.path()};
    std::size_t observer_calls{};
    const auto stopped = semantic_service->build_and_publish_snapshot(
        *global_dfg, "snapshot-publication-cancelled-observer-v1", publisher, {}, {},
        [&](const ProgramSemanticModel&) -> recode::core::Result<void> {
            ++observer_calls;
            return std::unexpected(recode::core::Error::make(
                DiagnosticCode::cancelled, "The staged PSM query-index observer reached its resource limit"));
        });

    ASSERT_FALSE(stopped);
    EXPECT_EQ(stopped.error().code, DiagnosticCode::cancelled);
    EXPECT_EQ(observer_calls, 1U);
    const auto visible = publisher.snapshot_generation_page({}, 1U);
    ASSERT_TRUE(visible) << visible.error().message;
    EXPECT_TRUE(visible->entries.empty())
        << "An interrupted prepublication query-index stage must not expose a PSM snapshot generation.";

    const auto captured = spans.spans();
    EXPECT_TRUE(std::ranges::any_of(captured, [](const auto& span) {
        return span.name == "class_recovery.publication.before_snapshot_observer" && span.outcome != "completed";
    }));
    EXPECT_FALSE(std::ranges::any_of(captured, [](const auto& span) {
        return span.name == "class_recovery.snapshot_store.publish_stream" && span.outcome == "ok";
    })) << "The snapshot writer must not run after a prepublication observer cancels.";
}

} // namespace recode::services::class_recovery::snapshot_codec_tests
