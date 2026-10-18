// Module purpose: This module verifies event round-trip, deterministic encoding, and replay compatibility. The checks
// protect the shared core contracts that runtime persistence and analysis depend on.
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

/// Verifies a stable snapshot key changes with prototype payload but remains repeatable across request correlations.
TEST(CoreEventTest, FunctionStateEventIdempotencyTracksSerializedPrototype) {
    FunctionSnapshot function;
    function.key = FunctionKey{EntityId{"function-prototype-idempotency"}, Address{AddressSpaceId{"ram"}, 0x1440}};
    function.name = "decode_value";

    const auto without_signature =
        events::function_state_changed(ProjectId{"codec-project"}, function, CorrelationId{"profile-one"});
    FunctionSignature signature;
    signature.return_type = DataTypeId{"type.uint32"};
    signature.source = "imported";
    function.signature = signature;
    const auto with_signature =
        events::function_state_changed(ProjectId{"codec-project"}, function, CorrelationId{"profile-two"});
    const auto retried_signature =
        events::function_state_changed(ProjectId{"codec-project"}, function, CorrelationId{"profile-three"});

    EXPECT_NE(with_signature.payload, without_signature.payload);
    EXPECT_NE(with_signature.idempotency_key, without_signature.idempotency_key);
    EXPECT_EQ(with_signature.idempotency_key, retried_signature.idempotency_key);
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
                          "input value",
                          "parameter.value"});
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
    EXPECT_EQ(fields.at("signature.parameter.0.id"), "parameter.value");
    EXPECT_EQ(fields.at("signature.parameter.0.storage_count"), "2");
    EXPECT_EQ(fields.at("signature.parameter.0.storage.1.space"), "stack");
}

/// Verifies function events retain basic-block boundaries and edge ownership so CFGs survive projection replay.
TEST(CoreEventTest, FunctionStateEventPreservesBasicBlockGraph) {
    const AddressSpaceId ram{"ram"};
    FunctionSnapshot function;
    function.key = FunctionKey{EntityId{"function-cfg"}, Address{ram, 0x1400}};
    function.name = "conditional_flow";
    function.instruction_starts = {0x1400, 0x1402, 0x1404};
    function.body.add(AddressRange{Address{ram, 0x1400}, Address{ram, 0x1404}});

    BasicBlock entry;
    entry.id = EntityId{"function-cfg.block.0"};
    entry.kind = BasicBlockKind::entry;
    entry.ranges.add(AddressRange{Address{ram, 0x1400}, Address{ram, 0x1403}});
    entry.instruction_starts = {0x1400, 0x1402};
    entry.successors = {EntityId{"function-cfg.block.1"}};

    BasicBlock exit;
    exit.id = EntityId{"function-cfg.block.1"};
    exit.kind = BasicBlockKind::exit;
    exit.ranges.add(AddressRange{Address{ram, 0x1404}, Address{ram, 0x1404}});
    exit.instruction_starts = {0x1404};
    exit.predecessors = {EntityId{"function-cfg.block.0"}};
    function.blocks = {entry, exit};

    const auto event =
        events::function_state_changed(ProjectId{"codec-project"}, function, CorrelationId{"codec-correlation"});
    const auto fields = events::decode_fields(event.payload);
    EXPECT_EQ(event.schema_version, events::function_event_schema_version);
    EXPECT_TRUE(events::has_supported_function_event_fields_v2(fields));
    EXPECT_FALSE(fields.contains("instruction_start_count"));
    EXPECT_FALSE(fields.contains("block.0.instruction_count"));
    EXPECT_EQ(fields.at("block_count"), "2");
    EXPECT_EQ(fields.at("block.0.id"), "function-cfg.block.0");
    EXPECT_EQ(fields.at("block.0.kind"), std::to_string(static_cast<unsigned>(BasicBlockKind::entry)));
    EXPECT_EQ(fields.at("block.0.range_count"), "1");
    EXPECT_EQ(fields.at("block.0.range.0.start"), "5120");
    EXPECT_EQ(fields.at("block.0.range.0.end"), "5123");
    EXPECT_EQ(fields.at("block.0.successor_count"), "1");
    EXPECT_EQ(fields.at("block.0.successor.0"), "function-cfg.block.1");
    EXPECT_EQ(fields.at("block.1.predecessor.0"), "function-cfg.block.0");

    // Listing-derived address vectors must not create different durable revisions when the ranges and CFG are unchanged.
    auto derived_membership_only = function;
    derived_membership_only.instruction_starts.clear();
    derived_membership_only.blocks[0].instruction_starts = {0x1401, 0x1403};
    derived_membership_only.blocks[1].instruction_starts.clear();
    const auto derived_membership_event = events::function_state_changed(
        ProjectId{"codec-project"}, derived_membership_only, CorrelationId{"codec-correlation"});
    EXPECT_EQ(derived_membership_event.payload, event.payload);
    EXPECT_EQ(derived_membership_event.idempotency_key, event.idempotency_key);

    auto changed = function;
    changed.blocks[0].successors.clear();
    const auto changed_event =
        events::function_state_changed(ProjectId{"codec-project"}, changed, CorrelationId{"codec-correlation"});
    EXPECT_NE(event.idempotency_key, changed_event.idempotency_key);

    auto unsupported = fields;
    unsupported.emplace("function.extra", "1");
    EXPECT_FALSE(events::has_supported_function_event_fields_v2(unsupported));
}

} // namespace
} // namespace recode::core::tests
