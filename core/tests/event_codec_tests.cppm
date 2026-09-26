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

/// Verifies durable function events retain every editable signature flag and split ABI storage piece.
TEST(CoreEventTest, FunctionStateEventPreservesCompletePrototype) {
    FunctionSnapshot function;
    function.key = FunctionKey{EntityId{"function-prototype"}, Address{AddressSpaceId{"ram"}, 0x1400}};
    function.name = "decode_value";
    FunctionSignature signature;
    signature.comment = "Function documentation";
    signature.return_type = DataTypeId{"type.uint64"};
    signature.return_storage = {StorageLocation{"register", 0x10, 4}, StorageLocation{"register", 0x18, 4}};
    signature.calling_convention = CallingConvention{"stdcall", "windows-x64"};
    signature.variadic = true;
    signature.no_return = false;
    signature.inline_hint = true;
    signature.this_call = true;
    signature.source = "user";
    signature.parameters.push_back(
        FunctionParameter{"value",
                          DataTypeId{"type.uint32"},
                          {StorageLocation{"register", 0x08, 4}, StorageLocation{"stack", 0x20, 4}},
                          0,
                          true,
                          "input value"});
    function.signature = signature;

    const auto fields = events::decode_fields(
        events::function_state_changed(ProjectId{"codec-project"}, function, CorrelationId{"codec-correlation"})
            .payload);
    EXPECT_EQ(fields.at("signature.compiler_spec_id"), "windows-x64");
    EXPECT_EQ(fields.at("signature.comment"), "Function documentation");
    EXPECT_EQ(fields.at("signature.inline"), "1");
    EXPECT_EQ(fields.at("signature.this_call"), "1");
    EXPECT_EQ(fields.at("signature.return_storage_count"), "2");
    EXPECT_EQ(fields.at("signature.return_storage.1.space"), "register");
    EXPECT_EQ(fields.at("signature.parameter.0.indirect"), "1");
    EXPECT_EQ(fields.at("signature.parameter.0.comment"), "input value");
    EXPECT_EQ(fields.at("signature.parameter.0.storage_count"), "2");
    EXPECT_EQ(fields.at("signature.parameter.0.storage.1.space"), "stack");
}

} // namespace
} // namespace recode::core::tests
