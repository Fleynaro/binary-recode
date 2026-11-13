// Module purpose: Keep the throwing-cancellation callback regression in a small C++ module so MSVC can compile it
// independently of the large snapshot codec batching and publication fixtures.
module;

#include <gtest/gtest.h>

export module recode.service.class_recovery.snapshot_codec_exception_tests;

import std;
import recode.core.contracts.global_dfg;
import recode.core.diagnostics;
import recode.service.class_recovery;
import recode.service.global_dfg;

namespace recode::services::class_recovery::snapshot_codec_exception_tests {

using recode::core::DiagnosticCode;

/// Ensures callback exceptions become sanitized Result diagnostics for both encode and decode.
/// Callback failures indicate caller misuse, not cancellation, and must not escape the public codec boundary.
TEST(ClassRecoverySnapshotCodec, MapsThrowingCancellationCallbacksToSanitizedDiagnostics) {
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto model = semantic_service->build(*global_dfg, "snapshot-codec-callback-failure-v1");
    ASSERT_TRUE(model) << model.error().message;

    const std::function<bool()> throwing_probe = []() -> bool {
        throw std::runtime_error{"sensitive callback detail must not escape"};
    };
    const auto encode_failure = semantic_service->encode_snapshot(**model, throwing_probe);
    ASSERT_FALSE(encode_failure);
    EXPECT_EQ(encode_failure.error().code, DiagnosticCode::invalid_argument);
    EXPECT_EQ(encode_failure.error().message, "Semantic snapshot cancellation callback failed");
    EXPECT_EQ(encode_failure.error().message.find("sensitive"), std::string::npos);

    const auto valid_snapshot = semantic_service->encode_snapshot(**model);
    ASSERT_TRUE(valid_snapshot) << valid_snapshot.error().message;
    const auto decode_failure = semantic_service->decode_snapshot(*valid_snapshot, throwing_probe);
    ASSERT_FALSE(decode_failure);
    EXPECT_EQ(decode_failure.error().code, DiagnosticCode::invalid_argument);
    EXPECT_EQ(decode_failure.error().message, "Semantic snapshot cancellation callback failed");
    EXPECT_EQ(decode_failure.error().message.find("sensitive"), std::string::npos);
}

} // namespace recode::services::class_recovery::snapshot_codec_exception_tests
