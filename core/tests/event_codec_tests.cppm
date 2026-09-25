module;

#include <gtest/gtest.h>

export module recode.core.tests.events;

import recode.core;
import std;

namespace recode::core::tests {
namespace {

/// Verifies event envelope payload fields remain stable for persistence/replay codecs.
TEST(CoreEventTest, EnvelopePayloadLengthAndChecksumAreDeterministic) {
    const auto draft = events::project_created(ProjectId{"codec-project"}, CorrelationId{"codec-correlation"});
    EXPECT_EQ(events::checksum(draft.payload), events::checksum(draft.payload));
    EXPECT_FALSE(draft.payload.empty());
    EXPECT_EQ(events::decode_fields(draft.payload).at("project"), "codec-project");
}

/// Verifies a standalone no-return analysis fact survives function-event encoding without a full signature.
TEST(CoreEventTest, FunctionStateEventPreservesNoReturnFact) {
    FunctionSnapshot function;
    function.key = FunctionKey{EntityId{"function-engine-abort"}, Address{AddressSpaceId{"ram"}, 0x1320}};
    function.name = "engine_abort";
    function.no_return = true;

    const auto event =
        events::function_state_changed(ProjectId{"codec-project"}, function, CorrelationId{"codec-correlation"});
    EXPECT_EQ(events::decode_fields(event.payload).at("no_return"), "1");

    auto returning_function = function;
    returning_function.no_return = false;
    const auto returning_event = events::function_state_changed(ProjectId{"codec-project"}, returning_function,
                                                                CorrelationId{"codec-correlation"});
    EXPECT_NE(event.idempotency_key, returning_event.idempotency_key);
}

} // namespace
} // namespace recode::core::tests
