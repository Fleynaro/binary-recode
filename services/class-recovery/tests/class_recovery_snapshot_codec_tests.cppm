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

/// Builds one legal Low P-code function with enough independent semantic rows to cross codec poll intervals.
/// The chain is a compact machine-backed stressor: each COPY creates a distinct occurrence and value, allowing the
/// test to cancel during actual validation and serialization without hand-constructing invalid model handles.
/// @return Function input whose 640 COPY operations use stable unique-space temporaries and end in a return register.
[[nodiscard]] GlobalDfgFunctionInput large_snapshot_codec_fixture() {
    using recode::services::global_dfg::tests::function_input;
    using recode::services::global_dfg::tests::instruction;
    using recode::services::global_dfg::tests::operation;
    using recode::services::global_dfg::tests::return_flow;
    using recode::services::global_dfg::tests::storage;

    constexpr std::uint64_t entry{0x8c0000U};
    constexpr std::size_t operation_count{640U};
    const std::string function_name{"snapshot_codec_cancellation_fixture"};
    std::vector<recode::core::PcodeOp> operations;
    operations.reserve(operation_count + 1U);
    auto previous = storage("register", 0x08U, 8U);
    for (std::size_t index = 0U; index < operation_count; ++index) {
        const auto destination = storage("unique", entry + 0x100U + index * 8U, 8U);
        operations.push_back(operation(PcodeOpcode::copy, destination, {previous}));
        previous = destination;
    }
    operations.push_back(operation(PcodeOpcode::copy, storage("register", 0U, 8U), {previous}));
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
    EXPECT_EQ(string_attribute(*decoded_cancel_span, "recode.error.stage"), "json_parse");
    const auto parser_events = integer_attribute(*decoded_cancel_span,
                                                  "class_recovery.snapshot_codec.parser_events");
    ASSERT_TRUE(parser_events);
    EXPECT_GE(*parser_events, 256);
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
