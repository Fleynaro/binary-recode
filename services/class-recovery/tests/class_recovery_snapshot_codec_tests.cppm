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
import recode.runtime.telemetry;
import recode.service.class_recovery;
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
namespace telemetry = recode::runtime::telemetry;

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

/// Rejects duplicate schema properties, incorrect field types, and truncated input before partial rows can escape.
/// @post Each malformed input returns a typed invalid-argument result and no partially reconstructed model.
TEST(ClassRecoverySnapshotCodec, RejectsDuplicatePropertiesWrongTypesAndTruncatedDocuments) {
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto model = semantic_service->build(*global_dfg, "snapshot-codec-malformed-input-v1");
    ASSERT_TRUE(model) << model.error().message;
    const auto encoded = semantic_service->encode_snapshot(**model);
    ASSERT_TRUE(encoded) << encoded.error().message;

    auto duplicate_property = *encoded;
    ASSERT_FALSE(duplicate_property.empty());
    duplicate_property.insert(1U, "\"model_id\":\"shadow\",");
    const auto duplicate_result = semantic_service->decode_snapshot(duplicate_property);
    ASSERT_FALSE(duplicate_result);
    EXPECT_EQ(duplicate_result.error().code, DiagnosticCode::invalid_argument);

    auto wrong_table_type = *encoded;
    const auto empty_function_table = wrong_table_type.find("\"functions\":[]");
    ASSERT_NE(empty_function_table, std::string::npos)
        << "The empty-program fixture should encode a recognized empty function table.";
    wrong_table_type.replace(empty_function_table, std::string_view{"\"functions\":[]"}.size(),
                             "\"functions\":false");
    const auto wrong_type_result = semantic_service->decode_snapshot(wrong_table_type);
    ASSERT_FALSE(wrong_type_result);
    EXPECT_EQ(wrong_type_result.error().code, DiagnosticCode::invalid_argument);

    auto truncated = *encoded;
    ASSERT_FALSE(truncated.empty());
    truncated.pop_back();
    const auto truncated_result = semantic_service->decode_snapshot(truncated);
    ASSERT_FALSE(truncated_result);
    EXPECT_EQ(truncated_result.error().code, DiagnosticCode::invalid_argument);
}

/// Rejects exceptions thrown by codec cancellation callbacks without leaking exception payloads into diagnostics.
/// Callback failures are contract misuse, not cancellation, and must not escape the Result-based service API.
TEST(ClassRecoverySnapshotCodec, MapsThrowingCancellationCallbacksToSanitizedDiagnostics) {
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto model = semantic_service->build(*global_dfg, "snapshot-codec-callback-failure-v1");
    ASSERT_TRUE(model) << model.error().message;

    const auto encode_failure = semantic_service->encode_snapshot(**model, []() -> bool {
        throw std::runtime_error{"sensitive callback detail must not escape"};
    });
    ASSERT_FALSE(encode_failure);
    EXPECT_EQ(encode_failure.error().code, DiagnosticCode::invalid_argument);
    EXPECT_EQ(encode_failure.error().message, "Semantic snapshot cancellation callback failed");
    EXPECT_EQ(encode_failure.error().message.find("sensitive"), std::string::npos);

    const auto valid_snapshot = semantic_service->encode_snapshot(**model);
    ASSERT_TRUE(valid_snapshot) << valid_snapshot.error().message;
    const auto decode_failure = semantic_service->decode_snapshot(*valid_snapshot, []() -> bool {
        throw std::runtime_error{"sensitive callback detail must not escape"};
    });
    ASSERT_FALSE(decode_failure);
    EXPECT_EQ(decode_failure.error().code, DiagnosticCode::invalid_argument);
    EXPECT_EQ(decode_failure.error().message, "Semantic snapshot cancellation callback failed");
    EXPECT_EQ(decode_failure.error().message.find("sensitive"), std::string::npos);
}

} // namespace recode::services::class_recovery::snapshot_codec_tests
