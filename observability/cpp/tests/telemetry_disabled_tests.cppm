// Module purpose: This module verifies a dotenv-configured startup opt-out keeps providers, spans, logs, propagated
// contexts, and required-error capture inactive in an isolated process.
module;

#include <gtest/gtest.h>

export module recode.observability.tests.telemetry_disabled;

import recode.core.identifiers;
import recode.observability.telemetry;
import std;

namespace recode::observability::tests {
namespace {

namespace telemetry = recode::observability::telemetry;

/// Confirms the executable-adjacent dotenv switch suppresses telemetry before provider initialization.
TEST(ObservabilityDisabledTelemetryTest, DotEnvSwitchSkipsProvidersAndInstrumentationWork) {
    const auto environment_file = std::filesystem::temp_directory_path() /
                                  ("recode-disabled-telemetry-" +
                                   std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) +
                                   ".env");
    {
        std::ofstream output{environment_file, std::ios::binary};
        ASSERT_TRUE(output.good());
        output << "RECODE_DISABLE_TELEMETRY=1\n";
        ASSERT_TRUE(output.good());
    }
    telemetry::initialize("observability-disabled-test", environment_file);
    std::error_code remove_error;
    std::filesystem::remove(environment_file, remove_error);
    ASSERT_FALSE(remove_error);

    EXPECT_FALSE(telemetry::enabled(telemetry::Severity::error, "test"));
    EXPECT_TRUE(telemetry::current_operation_id().empty());

    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope diagnostics;
    telemetry::RequiredErrorCaptureScope errors;
    telemetry::Span span{"telemetry.disabled.test", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                         "test"};
    EXPECT_FALSE(span.valid());

    telemetry::log(telemetry::Severity::error, "test", "ordinary telemetry log");
    telemetry::log_required(telemetry::Severity::error, "test", "required telemetry diagnostic");
    const auto context = telemetry::capture_context();
    EXPECT_FALSE(context.valid());
    const core::OperationId root_operation_id{"op_disabled_test"};
    const auto root_context = telemetry::create_root_context(root_operation_id);
    EXPECT_FALSE(root_context.valid());
    EXPECT_EQ(root_context.operation_id(), root_operation_id);
    {
        telemetry::ContextScope root_scope{root_context};
        EXPECT_EQ(telemetry::current_operation_id(), root_operation_id);
        EXPECT_EQ(telemetry::capture_context().operation_id(), root_operation_id);
        {
            telemetry::Span child_span{"telemetry.disabled.child", core::OperationId{"op_disabled_child"},
                                       telemetry::SpanKind::internal, "test"};
            EXPECT_FALSE(child_span.valid());
            EXPECT_EQ(telemetry::current_operation_id(), core::OperationId{"op_disabled_child"});
            child_span.end();
            EXPECT_EQ(telemetry::current_operation_id(), root_operation_id);
        }
    }
    EXPECT_TRUE(telemetry::current_operation_id().empty());
    EXPECT_FALSE(errors.observed());
    EXPECT_TRUE(diagnostics.logs().empty());
    EXPECT_TRUE(diagnostics.span_events().empty());
    EXPECT_TRUE(spans.spans().empty());

    telemetry::shutdown();
}

} // namespace
} // namespace recode::observability::tests
