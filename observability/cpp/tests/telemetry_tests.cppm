// Module purpose: This module verifies operation identity, W3C context extraction, and nested span restoration owned
// by the shared observability facade; worker queue restoration remains covered by runtime integration tests.
module;

#include <gtest/gtest.h>

export module recode.observability.tests.telemetry;

import recode.core.identifiers;
import recode.observability.telemetry;
import std;

namespace recode::observability::tests {
namespace {

namespace telemetry = recode::observability::telemetry;

/// Verifies generated logical operation IDs stay strongly typed and unique for independent operations.
TEST(ObservabilityTelemetryTest, OperationIdentityIsStrongAndUniquelyGenerated) {
    static_assert(!std::is_same_v<core::OperationId, core::CorrelationId>);
    const auto first = telemetry::make_operation_id();
    const auto second = telemetry::make_operation_id();
    EXPECT_TRUE(first.value().starts_with("op_"));
    EXPECT_NE(first, second);
}

/// Verifies hot paths can create an explicit no-op span without attaching a context or changing the operation ID.
TEST(ObservabilityTelemetryTest, DisabledSpanDoesNotAttachToTheCurrentContext) {
    const core::OperationId operation_id{"op_noop_span_parent"};
    telemetry::ContextScope operation_scope{telemetry::create_root_context(operation_id)};
    const auto previous_operation_id = telemetry::current_operation_id();
    telemetry::Span span{"test.disabled_span", {}, telemetry::SpanKind::client, "test", nullptr, false};
    EXPECT_FALSE(span.valid());
    EXPECT_EQ(telemetry::current_operation_id(), previous_operation_id);
}

/// Verifies focused SQLite query-span capture is scoped and restores the process-wide setting afterwards.
TEST(ObservabilityTelemetryTest, SqliteQuerySpanCaptureScopeEnablesOnlyItsLifetime) {
    const bool process_setting = telemetry::sqlite_query_spans_enabled();
    {
        telemetry::SqliteQuerySpanCaptureScope scoped_capture;
        EXPECT_TRUE(telemetry::sqlite_query_spans_enabled());
    }
    EXPECT_EQ(telemetry::sqlite_query_spans_enabled(), process_setting);
}

/// Verifies W3C extraction preserves a valid parent and independent operation identity while rejecting malformed input.
TEST(ObservabilityTelemetryTest, ExtractsW3CParentAndRejectsMalformedTraceContext) {
    const core::OperationId operation_id{"op_test_operation"};
    const auto extracted = telemetry::extract_context("00-4bf92f3577b34da6a3ce929d0e0e4736-00f067aa0ba902b7-01",
                                                      "vendor=value", operation_id);
    ASSERT_TRUE(extracted.valid());
    EXPECT_EQ(extracted.trace_id(), "4bf92f3577b34da6a3ce929d0e0e4736");
    EXPECT_EQ(extracted.operation_id(), operation_id);

    const auto invalid = telemetry::extract_context("not-a-traceparent", "", operation_id);
    EXPECT_FALSE(invalid.valid());
    EXPECT_EQ(invalid.operation_id(), operation_id);
}

/// Verifies a durable task can start a new trace root, serialize it, and restore child spans after an asynchronous delay.
TEST(ObservabilityTelemetryTest, PersistsAndRestoresIndependentTaskTraceContext) {
    telemetry::initialize("observability-task-context-test");
    const core::OperationId bulk_operation_id{"op_bulk_enqueue_context"};
    const core::OperationId task_operation_id{"op_independent_task_context"};
    telemetry::Span bulk_span{"test.task.bulk_enqueue", bulk_operation_id, telemetry::SpanKind::internal, "test"};
    ASSERT_TRUE(bulk_span.valid());
    const auto bulk_trace_id = bulk_span.trace_id();

    const auto root = telemetry::create_root_context(task_operation_id);
    std::string traceparent;
    std::string task_trace_id;
    {
        telemetry::Span enqueued{"test.task.enqueued", task_operation_id, telemetry::SpanKind::internal, "test", &root};
        ASSERT_TRUE(enqueued.valid());
        task_trace_id = enqueued.trace_id();
        traceparent = telemetry::capture_context(task_operation_id).traceparent();
        enqueued.end();
        EXPECT_FALSE(enqueued.valid());
        EXPECT_EQ(telemetry::current_operation_id(), bulk_operation_id);
    }
    ASSERT_EQ(traceparent.size(), 55U);
    EXPECT_TRUE(traceparent.starts_with("00-"));
    EXPECT_NE(task_trace_id, bulk_trace_id);

    const auto restored = telemetry::extract_context(traceparent, "", task_operation_id);
    ASSERT_TRUE(restored.valid());
    EXPECT_EQ(restored.trace_id(), task_trace_id);
    {
        telemetry::ContextScope restored_scope{restored};
        telemetry::Span execution{"test.task.execution", task_operation_id, telemetry::SpanKind::internal, "test"};
        ASSERT_TRUE(execution.valid());
        EXPECT_EQ(execution.trace_id(), task_trace_id);
        EXPECT_EQ(telemetry::current_operation_id(), task_operation_id);
    }
}

/// Verifies nested spans and explicit context restoration return to their parent before sibling spans start.
TEST(ObservabilityTelemetryTest, NestedSpanAndContextScopesRestoreTheirParentContext) {
    telemetry::initialize("observability-test");
    const core::OperationId operation_id{"op_nested_scope_restoration"};
    telemetry::Span parent{"test.nested_scope.parent", operation_id, telemetry::SpanKind::internal, "test"};
    ASSERT_TRUE(parent.valid());
    const auto parent_trace_id = parent.trace_id();

    {
        telemetry::Span child{"test.nested_scope.child"};
        ASSERT_TRUE(child.valid());
        EXPECT_EQ(child.trace_id(), parent_trace_id);
        EXPECT_EQ(telemetry::current_operation_id(), operation_id);
    }

    {
        const auto captured_context = telemetry::capture_context(operation_id);
        ASSERT_TRUE(captured_context.valid());
        telemetry::ContextScope restored_context{captured_context};
        telemetry::Span child{"test.nested_scope.restored_child"};
        ASSERT_TRUE(child.valid());
        EXPECT_EQ(child.trace_id(), parent_trace_id);
        EXPECT_EQ(telemetry::current_operation_id(), operation_id);
    }

    telemetry::Span sibling{"test.nested_scope.sibling"};
    ASSERT_TRUE(sibling.valid());
    EXPECT_EQ(sibling.trace_id(), parent_trace_id);
    EXPECT_EQ(telemetry::current_operation_id(), operation_id);
}

/// Verifies a multi-name capture retains selected parent and child spans while filtering unrelated volume.
TEST(ObservabilityTelemetryTest, SpanCaptureScopeFiltersAnExactNameSet) {
    telemetry::initialize("observability-span-filter-test");
    telemetry::SpanCaptureScope captured{std::initializer_list<std::string_view>{"test.capture.parent",
                                                                                   "test.capture.child"}};
    {
        telemetry::Span parent{"test.capture.parent"};
        ASSERT_TRUE(parent.valid());
        {
            telemetry::Span child{"test.capture.child"};
            ASSERT_TRUE(child.valid());
        }
        telemetry::Span ignored{"test.capture.ignored"};
        ASSERT_TRUE(ignored.valid());
    }

    ASSERT_EQ(captured.spans().size(), 2U);
    EXPECT_EQ(captured.spans()[0].name, "test.capture.child");
    EXPECT_EQ(captured.spans()[1].name, "test.capture.parent");
    EXPECT_EQ(captured.truncated_span_count(), 0U);
}

/// Verifies a named test capture can enable one otherwise-default-off high-volume detail span.
TEST(ObservabilityTelemetryTest, DetailedSpanGateHonorsExactCaptureAndTraceFallback) {
    telemetry::initialize("observability-detailed-span-gate-test");
    if (!telemetry::enabled(telemetry::Severity::error, "test"))
        GTEST_SKIP() << "Backend telemetry is disabled in this process";

    const bool trace_fallback = telemetry::enabled(telemetry::Severity::trace, "test");
    {
        telemetry::SpanCaptureScope captured{"test.capture.selected_detail"};
        EXPECT_TRUE(telemetry::detailed_span_enabled("test.capture.selected_detail", "test"));
        EXPECT_EQ(telemetry::detailed_span_enabled("test.capture.other_detail", "test"), trace_fallback);
    }
    EXPECT_EQ(telemetry::detailed_span_enabled("test.capture.selected_detail", "test"), trace_fallback);
}

} // namespace
} // namespace recode::observability::tests
