// Module purpose: This module verifies the portable invocation snapshot invariants consumed by the TTD service and
// standalone SDK. The checks protect schema, identity, object-graph, call-order, and memory-root constraints before
// snapshots are serialized or replayed.
module;

#include <gtest/gtest.h>

export module recode.core.tests.function_test_snapshots;

import recode.core;
import std;

namespace recode::core::tests {
namespace {

/// Builds a minimal normal-return snapshot so each test can isolate one invariant.
/// @return A structurally valid scalar invocation with stable module/RVA and trace-position identity.
[[nodiscard]] FunctionTestSnapshot make_valid_function_test_snapshot() {
    return FunctionTestSnapshot{
        .trace_identity = "fixture-trace-1",
        .target = SnapshotFunctionIdentity{.module = "game.exe", .relative_entry = 0x1200U},
        .architecture = "x86:LE:64:default",
        .pointer_width = 64U,
        .calling_convention = "windows-x64",
        .prototype_fingerprint = "prototype-v1",
        .thread_identity = 1U,
        .entry_position = SnapshotPosition{.sequence = 2U, .step = 10U},
        .completion_position = SnapshotPosition{.sequence = 2U, .step = 40U},
        .expected_return = SnapshotValue{.kind = SnapshotValueKind::scalar, .type_fingerprint = "u32", .bytes = {75U}},
    };
}

/// Verifies a complete portable normal-return snapshot passes the shared structural validator.
TEST(FunctionTestSnapshotTest, AcceptsStableInvocationIdentityAndReturnValue) {
    const auto snapshot = make_valid_function_test_snapshot();
    const auto result = validate_function_test_snapshot(snapshot);
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(snapshot.target.module, "game.exe");
    EXPECT_EQ(snapshot.target.relative_entry, 0x1200U);
    EXPECT_EQ(snapshot.expected_return->bytes, (std::vector<std::uint8_t>{75U}));
}

/// Verifies incompatible schema versions fail before a reader can misinterpret required fields.
TEST(FunctionTestSnapshotTest, RejectsUnknownSchemaMajorVersion) {
    auto snapshot = make_valid_function_test_snapshot();
    snapshot.schema_major = 2U;
    const auto result = validate_function_test_snapshot(snapshot);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().code, DiagnosticCode::unsupported);
}

/// Verifies object identifiers preserve aliases while invalid allocations and dangling edges are rejected.
TEST(FunctionTestSnapshotTest, ValidatesObjectIdentityAndPointerEdges) {
    auto snapshot = make_valid_function_test_snapshot();
    snapshot.objects = {
        SnapshotObject{.object_id = 4U, .byte_size = 16U, .alignment = 8U},
        SnapshotObject{.object_id = 5U, .byte_size = 8U, .alignment = 4U},
    };
    snapshot.pointer_edges = {
        SnapshotPointerEdge{.source_object_id = 4U,
                            .source_offset = 0U,
                            .target = SnapshotObjectReference{.object_id = 5U, .offset = 4U}},
    };
    ASSERT_TRUE(validate_function_test_snapshot(snapshot).has_value());

    snapshot.pointer_edges.front().target = SnapshotObjectReference{.object_id = 99U, .offset = 0U};
    const auto dangling = validate_function_test_snapshot(snapshot);
    ASSERT_FALSE(dangling.has_value());
    EXPECT_EQ(dangling.error().code, DiagnosticCode::invalid_argument);
}

/// Verifies the schema rejects duplicate or misaligned allocations before arena construction.
TEST(FunctionTestSnapshotTest, RejectsDuplicateObjectIdsAndInvalidAlignment) {
    auto snapshot = make_valid_function_test_snapshot();
    snapshot.objects = {
        SnapshotObject{.object_id = 2U, .byte_size = 8U, .alignment = 4U},
        SnapshotObject{.object_id = 2U, .byte_size = 8U, .alignment = 3U},
    };
    const auto result = validate_function_test_snapshot(snapshot);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().code, DiagnosticCode::invalid_argument);
}

/// Verifies mock calls retain a unique deterministic order and stable module identity.
TEST(FunctionTestSnapshotTest, RejectsDuplicateOrOutOfOrderMockCalls) {
    auto snapshot = make_valid_function_test_snapshot();
    const SnapshotFunctionIdentity callee{.module = "game.exe", .relative_entry = 0x500U};
    snapshot.mock_calls = {
        SnapshotMockCall{.callee = callee, .call_ordinal = 1U},
        SnapshotMockCall{.callee = callee, .call_ordinal = 0U},
    };
    const auto result = validate_function_test_snapshot(snapshot);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().code, DiagnosticCode::invalid_argument);
}

/// Verifies memory snapshots reject process-specific global roots and empty byte ranges.
TEST(FunctionTestSnapshotTest, RequiresStableGlobalRootsAndObservedBytes) {
    auto snapshot = make_valid_function_test_snapshot();
    snapshot.inputs = {
        SnapshotMemoryValue{.path =
                                SnapshotMemoryPath{.root = SnapshotMemoryRoot{.kind = SnapshotRootKind::module_global}},
                            .bytes = {1U}},
    };
    const auto missing_module = validate_function_test_snapshot(snapshot);
    ASSERT_FALSE(missing_module.has_value());

    snapshot.inputs.front().path.root.module = "game.exe";
    ASSERT_TRUE(validate_function_test_snapshot(snapshot).has_value());
    snapshot.inputs.front().bytes.clear();
    const auto empty_range = validate_function_test_snapshot(snapshot);
    ASSERT_FALSE(empty_range.has_value());
    EXPECT_EQ(empty_range.error().code, DiagnosticCode::invalid_argument);
}

/// Verifies an array path cannot be allocated without a safe byte stride for index normalization.
TEST(FunctionTestSnapshotTest, RequiresArrayPathElementSize) {
    auto snapshot = make_valid_function_test_snapshot();
    snapshot.objects = {SnapshotObject{.object_id = 1U, .byte_size = 16U, .alignment = 4U}};
    snapshot.arguments = {
        SnapshotValue{.kind = SnapshotValueKind::object_pointer,
                      .type_fingerprint = "int*",
                      .object = SnapshotObjectReference{.object_id = 1U}},
    };
    snapshot.inputs = {SnapshotMemoryValue{
        .path =
            SnapshotMemoryPath{
                .root = SnapshotMemoryRoot{.kind = SnapshotRootKind::function_argument, .argument_index = 0U},
                .steps = {SnapshotPathStep{.kind = SnapshotPathStepKind::array_index, .index = 2U}},
            },
        .bytes = {1U},
    }};

    const auto missing_stride = validate_function_test_snapshot(snapshot);
    ASSERT_FALSE(missing_stride.has_value());
    EXPECT_EQ(missing_stride.error().code, DiagnosticCode::invalid_argument);

    snapshot.inputs.front().path.steps.front().element_size = 4U;
    EXPECT_TRUE(validate_function_test_snapshot(snapshot).has_value());
}

/// Verifies an exception record cannot claim supported replay without a concrete type identity.
TEST(FunctionTestSnapshotTest, RequiresSupportedExceptionType) {
    auto snapshot = make_valid_function_test_snapshot();
    snapshot.completion = SnapshotCompletionKind::supported_exception;
    const auto result = validate_function_test_snapshot(snapshot);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().code, DiagnosticCode::invalid_argument);
}

/// Verifies an unsupported trace condition cannot be mislabeled as a hermetic executable test.
TEST(FunctionTestSnapshotTest, RequiresDiagnosticsForNonHermeticInvocations) {
    auto snapshot = make_valid_function_test_snapshot();
    snapshot.completion = SnapshotCompletionKind::unsupported_termination;
    const auto mislabeled = validate_function_test_snapshot(snapshot);
    ASSERT_FALSE(mislabeled.has_value());

    snapshot.hermetic = false;
    snapshot.diagnostics.push_back(SnapshotDiagnostic{
        .code = SnapshotDiagnosticCode::incomplete_interval,
        .message = "The trace ended before this invocation returned.",
        .remediation = "Capture a trace that includes the complete function call.",
    });
    EXPECT_TRUE(validate_function_test_snapshot(snapshot).has_value());
}

} // namespace
} // namespace recode::core::tests
