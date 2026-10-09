// Module purpose: This module verifies the backend's deterministic schema-v1 writer independently of TTDReplay. The
// tests protect the persisted field names, normalized identity representation, and stable repeated serialization
// consumed by generated SDK test executables.
module;

#include <gtest/gtest.h>

export module recode.service.debugger.win_ttd.analysis.tests.snapshot_json;

import recode.core;
import recode.service.debugger.win_ttd.analysis.trace_test_snapshot_json;
import std;

namespace recode::services::debugger::win_ttd::analysis::tests {
namespace {

namespace core = recode::core;

/// Builds a compact hermetic record used to verify the versioned JSON contract.
[[nodiscard]] core::FunctionTestSnapshot make_serializable_snapshot() {
    return core::FunctionTestSnapshot{
        .trace_identity = "fixture-run",
        .target = core::SnapshotFunctionIdentity{.module = "fixture.exe", .relative_entry = 0x1234U},
        .architecture = "x86:LE:64:default",
        .pointer_width = 64U,
        .calling_convention = "windows-x64",
        .prototype_fingerprint = "signature-01",
        .thread_identity = 3U,
        .entry_position = core::SnapshotPosition{.sequence = 5U, .step = 10U},
        .completion_position = core::SnapshotPosition{.sequence = 5U, .step = 30U},
        .expected_return =
            core::SnapshotValue{.kind = core::SnapshotValueKind::scalar, .type_fingerprint = "u32", .bytes = {75U}},
    };
}

/// Verifies repeated serialization produces byte-for-byte deterministic JSON and a final newline.
TEST(TraceTestSnapshotJsonTest, SerializationIsDeterministicAndReadable) {
    const auto snapshot = make_serializable_snapshot();
    const auto first = serialize_function_test_snapshot(snapshot);
    const auto second = serialize_function_test_snapshot(snapshot);

    ASSERT_TRUE(first.has_value()) << first.error().message;
    ASSERT_TRUE(second.has_value()) << second.error().message;
    EXPECT_EQ(*first, *second);
    EXPECT_EQ(first->back(), '\n');
    EXPECT_NE(first->find("\"schemaVersion\""), std::string::npos);
    EXPECT_NE(first->find("\"prototypeFingerprint\""), std::string::npos);
    EXPECT_NE(first->find("\"expectedReturn\""), std::string::npos);
}

/// Verifies pointer aliases and callsite addresses serialize with diagnostic-only field names.
TEST(TraceTestSnapshotJsonTest, PreservesObjectIdentityWithoutMakingCallsiteAReplayKey) {
    auto snapshot = make_serializable_snapshot();
    snapshot.objects = {core::SnapshotObject{.object_id = 7U, .byte_size = 8U, .alignment = 8U}};
    snapshot.mock_calls = {
        core::SnapshotMockCall{
            .callee = core::SnapshotFunctionIdentity{.module = "fixture.exe", .relative_entry = 0x500U},
            .call_ordinal = 0U,
            .diagnostic_callsite_address = 0x7ff700001234U,
            .arguments = {core::SnapshotValue{.kind = core::SnapshotValueKind::object_pointer,
                                              .type_fingerprint = "player*",
                                              .object = core::SnapshotObjectReference{.object_id = 7U}}},
            .argument_verification = {true},
        },
    };
    const auto encoded = serialize_function_test_snapshot(snapshot);
    ASSERT_TRUE(encoded.has_value()) << encoded.error().message;
    EXPECT_NE(encoded->find("\"objectId\": 7"), std::string::npos);
    EXPECT_NE(encoded->find("\"diagnosticCallsiteAddress\""), std::string::npos);
    EXPECT_NE(encoded->find("\"relativeEntry\": 1280"), std::string::npos);
}

} // namespace
} // namespace recode::services::debugger::win_ttd::analysis::tests
