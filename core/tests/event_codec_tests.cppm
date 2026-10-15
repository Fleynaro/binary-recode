// Module purpose: This module verifies event round-trip, deterministic encoding, and replay compatibility. The checks
// protect the shared core contracts that runtime persistence and analysis depend on.
module;

#include <gtest/gtest.h>

export module recode.core.tests.events;

import recode.core;
import std;

namespace recode::core::tests {
namespace {

/// Encodes the persisted binary framing used by older hypothesis events after the current writer rejects retired kinds.
/// @param record Canonical immutable record captured in an existing project log.
/// @return The version-1 length-prefixed event payload accepted by historical replay.
[[nodiscard]] std::string encode_historical_hypothesis_event(const HypothesisRecord& record) {
    std::vector<std::string> components{std::string{events::hypothesis_recorded_event_type}, record.id.value(),
                                        record.identity.kind, record.identity.subject.value(),
                                        record.identity.payload_key, record.identity.scope.value(),
                                        std::to_string(record.identity.required_references.size())};
    for (const auto& reference : record.identity.required_references)
        components.push_back(reference.value());

    std::string payload;
    /// Mirrors the persisted little-endian frame length without calling the writer that now rejects retired kinds.
    /// @param value Component count or byte length recorded in this test-only historical event fixture.
    const auto append_u64 = [&payload](std::uint64_t value) {
        for (std::uint32_t shift = 0U; shift < 64U; shift += 8U)
            payload.push_back(static_cast<char>((value >> shift) & 0xffU));
    };
    append_u64(components.size());
    for (const auto& component : components) {
        append_u64(component.size());
        payload.append(component);
    }
    return payload;
}

/// Verifies event envelope payload fields remain stable for persistence/replay codecs.
TEST(CoreEventTest, EnvelopePayloadLengthAndChecksumAreDeterministic) {
    const auto draft = events::project_created(ProjectId{"codec-project"}, CorrelationId{"codec-correlation"});
    EXPECT_EQ(events::checksum(draft.payload), events::checksum(draft.payload));
    EXPECT_FALSE(draft.payload.empty());
    EXPECT_EQ(events::decode_fields(draft.payload).at("project"), "codec-project");
}

/// Verifies current writers reject removed or graph-backed rows while old version-1 bytes remain replayable.
TEST(CoreEventTest, RemovedHypothesisWorkflowsAreReadOnlyHistoricalData) {
    const auto retired = HypothesisRecord::create(HypothesisIdentity{
        std::string{retired_high_control_flow_graph_kind}, SubjectRef{"legacy:cfg"}, "old-graph-bytes", {}, {}});
    const auto rejected_write = events::hypothesis_recorded(
        ProjectId{"codec-project"}, retired, CorrelationId{"codec-correlation"});
    ASSERT_FALSE(rejected_write);
    EXPECT_EQ(rejected_write.error().code, DiagnosticCode::unsupported);

    const auto replayed = events::decode_hypothesis_event_payload(
        events::hypothesis_recorded_event_type, events::hypothesis_event_schema_version,
        encode_historical_hypothesis_event(retired));
    ASSERT_TRUE(replayed);
    const auto* restored = std::get_if<HypothesisRecord>(&*replayed);
    ASSERT_NE(restored, nullptr);
    EXPECT_EQ(restored->id, retired.id);
    EXPECT_EQ(restored->canonical_key, retired.canonical_key);
    EXPECT_EQ(restored->identity, retired.identity);

    const auto retired_field = HypothesisRecord::create(HypothesisIdentity{
        std::string{retired_struct_field_kind}, SubjectRef{"legacy:type"},
        R"({"byteOffset":"16","conditionContext":"","fieldType":null,"guardExpression":null,"guardPrecision":"exact","storageWidthBytes":8,"typeSubject":"legacy:type","version":1})",
        ScopeRef{"resource:legacy"}, {}});
    const auto rejected_field_write = events::hypothesis_recorded(
        ProjectId{"codec-project"}, retired_field, CorrelationId{"codec-correlation"});
    ASSERT_FALSE(rejected_field_write);
    EXPECT_EQ(rejected_field_write.error().code, DiagnosticCode::unsupported);
    const auto replayed_field = events::decode_hypothesis_event_payload(
        events::hypothesis_recorded_event_type, events::hypothesis_event_schema_version,
        encode_historical_hypothesis_event(retired_field));
    ASSERT_TRUE(replayed_field);
    const auto* restored_field = std::get_if<HypothesisRecord>(&*replayed_field);
    ASSERT_NE(restored_field, nullptr);
    EXPECT_EQ(restored_field->canonical_key, retired_field.canonical_key);

    // The aggregate workflow depends on the retired field kind, so its old rows also remain opaque history only.
    const auto retired_aggregate = HypothesisRecord::create(HypothesisIdentity{
        std::string{retired_type_aggregate_kind}, SubjectRef{"legacy:type"}, "legacy aggregate payload",
        ScopeRef{"resource:legacy"}, {retired_field.id}});
    const auto rejected_aggregate_write = events::hypothesis_recorded(
        ProjectId{"codec-project"}, retired_aggregate, CorrelationId{"codec-correlation"});
    ASSERT_FALSE(rejected_aggregate_write);
    EXPECT_EQ(rejected_aggregate_write.error().code, DiagnosticCode::unsupported);
    const auto replayed_aggregate = events::decode_hypothesis_event_payload(
        events::hypothesis_recorded_event_type, events::hypothesis_event_schema_version,
        encode_historical_hypothesis_event(retired_aggregate));
    ASSERT_TRUE(replayed_aggregate);
    const auto* restored_aggregate = std::get_if<HypothesisRecord>(&*replayed_aggregate);
    ASSERT_NE(restored_aggregate, nullptr);
    EXPECT_EQ(restored_aggregate->canonical_key, retired_aggregate.canonical_key);

    const auto graph_backed_target = HypothesisRecord::create(
        HypothesisIdentity{"CallTargetHypothesis.v1", SubjectRef{"legacy:call"}, "legacy-call-target", {}, {}});
    const auto rejected_target_write = events::hypothesis_recorded(
        ProjectId{"codec-project"}, graph_backed_target, CorrelationId{"codec-correlation"});
    ASSERT_FALSE(rejected_target_write);
    EXPECT_EQ(rejected_target_write.error().code, DiagnosticCode::unsupported);
}

/// Verifies authority cuts use typed semantic-kind keys and cannot name an empty resource or unknown category.
TEST(CoreEventTest, SemanticAuthorityEventUsesStableKindAndResourceFields) {
    const auto event = events::semantic_authority_changed(ProjectId{"authority-project"}, "artifact-sha256",
                                                          contracts::SemanticKind::function_body,
                                                          CorrelationId{"authority-cut"}, "user", "cut-body-v1");
    ASSERT_TRUE(event);
    EXPECT_EQ(event->event_type, events::semantic_authority_changed_event_type);
    EXPECT_EQ(event->aggregate_id, "semantic-authority:artifact-sha256:function_body");
    EXPECT_EQ(events::decode_fields(event->payload),
              (std::map<std::string, std::string>{
                  {"resource", "artifact-sha256"}, {"kind", "function_body"}, {"authority", "hypothesis"}}));
    EXPECT_EQ(event->idempotency_key, "cut-body-v1");
    EXPECT_FALSE(events::semantic_authority_changed(
        ProjectId{"authority-project"}, "", contracts::SemanticKind::function_body, CorrelationId{"authority-cut"}));
    EXPECT_FALSE(events::semantic_authority_changed(ProjectId{"authority-project"}, "artifact-sha256",
                                                    static_cast<contracts::SemanticKind>(255U),
                                                    CorrelationId{"authority-cut"}));
}

/// Verifies exact immutable records and one-shot support operations survive the bounded binary event codec.
TEST(CoreEventTest, HypothesisEventsRoundTripRecordsAndSupportLifecycle) {
    const auto owner = HypothesisRecord::create(
        HypothesisIdentity{"FunctionHypothesis:v1", SubjectRef{"function:owner"}, "body", ScopeRef{"main"}, {}});
    const auto proposition = HypothesisRecord::create(HypothesisIdentity{"ObservationHypothesis.v1",
                                                                         SubjectRef{"type:Player/field:+0x20"},
                                                                         std::string{"a\0;b=\n", 6},
                                                                         ScopeRef{"main"},
                                                                         {owner.id}});
    const auto recorded =
        events::hypothesis_recorded(ProjectId{"codec-project"}, proposition, CorrelationId{"codec-correlation"});
    ASSERT_TRUE(recorded);
    EXPECT_EQ(recorded->event_type, events::hypothesis_recorded_event_type);
    EXPECT_EQ(recorded->schema_version, events::hypothesis_event_schema_version);
    const auto decoded_proposition =
        events::decode_hypothesis_event_payload(recorded->event_type, recorded->schema_version, recorded->payload);
    ASSERT_TRUE(decoded_proposition);
    const auto* restored_proposition = std::get_if<HypothesisRecord>(&*decoded_proposition);
    ASSERT_NE(restored_proposition, nullptr);
    EXPECT_EQ(restored_proposition->id, proposition.id);
    EXPECT_EQ(restored_proposition->canonical_key, proposition.canonical_key);
    EXPECT_EQ(restored_proposition->identity, proposition.identity);

    const auto recipe = DerivationRecord::create(proposition.id, std::string{"decoder=rule;version\0one", 24U},
                                                 {owner.id}, ScopeRef{"main"});
    const auto recipe_event =
        events::derivation_recorded(ProjectId{"codec-project"}, recipe, CorrelationId{"codec-correlation"});
    ASSERT_TRUE(recipe_event);
    const auto decoded_recipe = events::decode_hypothesis_event_payload(
        recipe_event->event_type, recipe_event->schema_version, recipe_event->payload);
    ASSERT_TRUE(decoded_recipe);
    const auto* restored_recipe = std::get_if<DerivationRecord>(&*decoded_recipe);
    ASSERT_NE(restored_recipe, nullptr);
    EXPECT_EQ(restored_recipe->id, recipe.id);
    EXPECT_EQ(restored_recipe->conclusion, recipe.conclusion);
    EXPECT_EQ(restored_recipe->recipe_key, recipe.recipe_key);
    EXPECT_EQ(restored_recipe->scope, recipe.scope);
    EXPECT_EQ(restored_recipe->premises, recipe.premises);

    const SupportActivationId activation_id{"decoder-run-1"};
    const auto activation = events::support_activated(ProjectId{"codec-project"}, recipe.id, activation_id,
                                                      CorrelationId{"codec-correlation"});
    ASSERT_TRUE(activation);
    const auto decoded_activation = events::decode_hypothesis_event_payload(
        activation->event_type, activation->schema_version, activation->payload);
    ASSERT_TRUE(decoded_activation);
    ASSERT_TRUE(std::holds_alternative<events::HypothesisSupportActivation>(*decoded_activation));
    EXPECT_EQ(std::get<events::HypothesisSupportActivation>(*decoded_activation),
              (events::HypothesisSupportActivation{recipe.id, activation_id}));

    const auto withdrawal =
        events::support_withdrawn(ProjectId{"codec-project"}, activation_id, CorrelationId{"codec-correlation"});
    ASSERT_TRUE(withdrawal);
    const auto decoded_withdrawal = events::decode_hypothesis_event_payload(
        withdrawal->event_type, withdrawal->schema_version, withdrawal->payload);
    ASSERT_TRUE(decoded_withdrawal);
    ASSERT_TRUE(std::holds_alternative<events::HypothesisSupportWithdrawal>(*decoded_withdrawal));
    EXPECT_EQ(std::get<events::HypothesisSupportWithdrawal>(*decoded_withdrawal).activation_id, activation_id);
    EXPECT_EQ(proposition.identity.payload_key, (std::string{"a\0;b=\n", 6}));
}

/// Verifies completed producer sets encode as a canonical, idempotent replacement contract rather than loose support
/// events; duplicate derivations are rejected because a producer owns one live assertion per output recipe.
TEST(CoreEventTest, ProducerPublicationSetRoundTripsCanonicalOutputAndRejectsDuplicates) {
    const events::HypothesisProducerPublicationSet publication{
        "native-dfg",
        "semantic-v2+build-a",
        ScopeRef{"resource-a:function:0x1000"},
        "readset-sha256-v1-abc",
        {{DerivationId{"recipe-b"}, SupportActivationId{"native-dfg:b:1"}},
         {DerivationId{"recipe-a"}, SupportActivationId{"native-dfg:a:1"}}}};
    const auto draft = events::producer_publication_set_recorded(ProjectId{"producer-project"}, publication,
                                                                 CorrelationId{"producer-run"});
    ASSERT_TRUE(draft) << (draft ? "" : draft.error().message);
    EXPECT_EQ(draft->event_type, events::producer_publication_set_recorded_event_type);
    EXPECT_EQ(draft->aggregate_kind, "hypothesis-producer-publication");

    const auto decoded =
        events::decode_hypothesis_event_payload(draft->event_type, draft->schema_version, draft->payload);
    ASSERT_TRUE(decoded) << (decoded ? "" : decoded.error().message);
    const auto* restored = std::get_if<events::HypothesisProducerPublicationSet>(&*decoded);
    ASSERT_NE(restored, nullptr);
    EXPECT_EQ(restored->producer_id, publication.producer_id);
    EXPECT_EQ(restored->producer_version, publication.producer_version);
    EXPECT_EQ(restored->scope, publication.scope);
    EXPECT_EQ(restored->read_set_fingerprint, publication.read_set_fingerprint);
    ASSERT_EQ(restored->activations.size(), 2U);
    EXPECT_EQ(restored->activations[0].derivation_id, DerivationId{"recipe-a"});
    EXPECT_EQ(restored->activations[1].derivation_id, DerivationId{"recipe-b"});
    const auto repeated =
        events::producer_publication_set_recorded(ProjectId{"producer-project"}, *restored, CorrelationId{"retry"});
    ASSERT_TRUE(repeated) << (repeated ? "" : repeated.error().message);
    EXPECT_EQ(draft->idempotency_key, repeated->idempotency_key);

    auto duplicate = publication;
    duplicate.activations.push_back(duplicate.activations.front());
    EXPECT_FALSE(events::producer_publication_set_recorded(ProjectId{"producer-project"}, duplicate,
                                                           CorrelationId{"producer-run"}));
    duplicate = publication;
    duplicate.activations[1].activation_id = duplicate.activations[0].activation_id;
    EXPECT_FALSE(events::producer_publication_set_recorded(ProjectId{"producer-project"}, duplicate,
                                                           CorrelationId{"producer-run"}));
}

/// Verifies the retired aggregate workflow rejects new event writes while old canonical records remain replayable.
TEST(CoreEventTest, RetiredTypeAggregateRecordsRemainReadableHistoricalData) {
    const SubjectRef root{"type-root:event-layout"};
    const ScopeRef scope{"resource:event-layout"};
    const auto field = create_struct_field_hypothesis_record(
        StructFieldHypothesisPayload{root, 0x10U, 4U, std::nullopt}, scope);
    ASSERT_TRUE(field);
    const std::array fields{*field};
    const auto aggregate = create_partial_type_aggregate_hypothesis_record({root, fields, scope});
    ASSERT_TRUE(aggregate);

    const auto event =
        events::hypothesis_recorded(ProjectId{"aggregate-project"}, *aggregate, CorrelationId{"aggregate-correlation"});
    ASSERT_FALSE(event);
    EXPECT_EQ(event.error().code, DiagnosticCode::unsupported);
    const auto decoded = events::decode_hypothesis_event_payload(
        events::hypothesis_recorded_event_type, events::hypothesis_event_schema_version,
        encode_historical_hypothesis_event(*aggregate));
    ASSERT_TRUE(decoded);
    const auto* restored = std::get_if<HypothesisRecord>(&*decoded);
    ASSERT_NE(restored, nullptr);
    EXPECT_EQ(restored->id, aggregate->id);
    EXPECT_TRUE(std::ranges::equal(restored->identity.required_references, std::array{field->id}));
}

/// Verifies invalid typed body candidates are rejected while still in the draft factory, before an event can be
/// appended and later make project replay fail.
TEST(CoreEventTest, HypothesisEventFactoryRejectsMismatchedFunctionBodySubject) {
    const Address entry{AddressSpaceId{"ram"}, 0x4000U};
    const FunctionBodyHypothesisPayload body{entry, {{0x4000U, 0x4002U}}, {0x4000U}, {{0x4000U, {0x90U, 0xc3U}}}};
    const auto encoded_body = encode_function_body_hypothesis_payload(body);
    ASSERT_TRUE(encoded_body) << (encoded_body ? "" : encoded_body.error().message);
    const auto mismatched = HypothesisRecord::create(
        HypothesisIdentity{"FunctionBodyHypothesis.v1",
                           function_body_subject("codec-artifact", Address{entry.space, 0x4001U}),
                           *encoded_body,
                           ScopeRef{"resource:codec-artifact"},
                           {}});

    const auto event =
        events::hypothesis_recorded(ProjectId{"codec-project"}, mismatched, CorrelationId{"codec-correlation"});
    ASSERT_FALSE(event);
    EXPECT_EQ(event.error().code, DiagnosticCode::event_corrupt);
}

/// Verifies a durable function-selection preference cannot name a different candidate than its mandatory owner.
TEST(CoreEventTest, HypothesisEventFactoryRejectsMismatchedFunctionSelectionOwner) {
    const Address entry{AddressSpaceId{"ram"}, 0x5000U};
    const auto mismatched =
        HypothesisRecord::create(HypothesisIdentity{"FunctionSelectionPreference.v1",
                                                    function_selection_subject("codec-artifact", entry),
                                                    "hypothesis-candidate-a",
                                                    ScopeRef{"resource:codec-artifact"},
                                                    {HypothesisId{"hypothesis-candidate-b"}}});

    const auto event =
        events::hypothesis_recorded(ProjectId{"codec-project"}, mismatched, CorrelationId{"codec-correlation"});
    ASSERT_FALSE(event);
    EXPECT_EQ(event.error().code, DiagnosticCode::event_corrupt);
}


/// Verifies schema, frame, envelope, and content-ID corruption fail before runtime projection can publish a record.
TEST(CoreEventTest, HypothesisEventDecoderRejectsMalformedAndMismatchedPayloads) {
    const auto record = HypothesisRecord::create(
        HypothesisIdentity{"FunctionHypothesis:v1", SubjectRef{"function:codec"}, "body", {}, {}});
    const auto event =
        events::hypothesis_recorded(ProjectId{"codec-project"}, record, CorrelationId{"codec-correlation"});
    ASSERT_TRUE(event);

    auto truncated = event->payload;
    truncated.pop_back();
    const auto rejected_truncated =
        events::decode_hypothesis_event_payload(event->event_type, event->schema_version, truncated);
    ASSERT_FALSE(rejected_truncated);
    EXPECT_EQ(rejected_truncated.error().code, DiagnosticCode::event_corrupt);

    const auto rejected_version = events::decode_hypothesis_event_payload(event->event_type, 99, event->payload);
    ASSERT_FALSE(rejected_version);
    EXPECT_EQ(rejected_version.error().code, DiagnosticCode::event_corrupt);

    const auto rejected_type = events::decode_hypothesis_event_payload(events::derivation_recorded_event_type,
                                                                       event->schema_version, event->payload);
    ASSERT_FALSE(rejected_type);
    EXPECT_EQ(rejected_type.error().code, DiagnosticCode::event_corrupt);

    auto corrupt_identity = event->payload;
    const auto identity_byte = sizeof(std::uint64_t) * 3U + events::hypothesis_recorded_event_type.size();
    corrupt_identity[identity_byte] = corrupt_identity[identity_byte] == 'a' ? 'b' : 'a';
    const auto rejected_identity =
        events::decode_hypothesis_event_payload(event->event_type, event->schema_version, corrupt_identity);
    ASSERT_FALSE(rejected_identity);
    EXPECT_EQ(rejected_identity.error().code, DiagnosticCode::event_corrupt);

    auto trailing = event->payload;
    trailing.push_back('x');
    const auto rejected_trailing =
        events::decode_hypothesis_event_payload(event->event_type, event->schema_version, trailing);
    ASSERT_FALSE(rejected_trailing);
    EXPECT_EQ(rejected_trailing.error().code, DiagnosticCode::event_corrupt);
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

/// Verifies a metadata-only event retains name/prototype fields while refusing to carry body or CFG state.
TEST(CoreEventTest, FunctionMetadataEventOmitsHypothesisOwnedBodyAndGraph) {
    const AddressSpaceId ram{"ram"};
    FunctionSnapshot function;
    function.key = FunctionKey{EntityId{"metadata-only-function"}, Address{ram, 0x1400}};
    function.name = "metadata_only_name";
    function.body.add(AddressRange{function.key.entry, Address{ram, 0x141f}});
    function.instruction_starts = {0x1400, 0x1404};
    BasicBlock block;
    block.id = EntityId{"metadata-only-function.block.0"};
    block.instruction_starts = function.instruction_starts;
    function.blocks.push_back(block);
    FunctionSignature signature;
    signature.return_type = DataTypeId{"type.uint32"};
    function.signature = signature;

    const auto event = events::function_metadata_changed(ProjectId{"codec-project"}, function,
                                                         CorrelationId{"codec-correlation"}, "test", "metadata-1");
    const auto fields = events::decode_fields(event.payload);
    EXPECT_EQ(event.event_type, "FunctionMetadataStateChanged");
    EXPECT_EQ(event.aggregate_kind, "function-metadata");
    EXPECT_EQ(fields.at("name"), "metadata_only_name");
    EXPECT_EQ(fields.at("has_signature"), "1");
    EXPECT_EQ(fields.at("signature.return_type"), "type.uint32");
    EXPECT_EQ(fields.at("end"), "0");
    EXPECT_EQ(fields.at("instruction_start_count"), "0");
    EXPECT_EQ(fields.at("block_count"), "0");
    EXPECT_FALSE(fields.contains("instruction_start.0"));
    EXPECT_FALSE(fields.contains("block.0.id"));
    EXPECT_EQ(event.idempotency_key, "function-metadata:metadata-1");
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
    EXPECT_EQ(fields.at("instruction_start_count"), "3");
    EXPECT_EQ(fields.at("instruction_start.2"), "5124");
    EXPECT_EQ(fields.at("block_count"), "2");
    EXPECT_EQ(fields.at("block.0.id"), "function-cfg.block.0");
    EXPECT_EQ(fields.at("block.0.kind"), std::to_string(static_cast<unsigned>(BasicBlockKind::entry)));
    EXPECT_EQ(fields.at("block.0.range_count"), "1");
    EXPECT_EQ(fields.at("block.0.range.0.start"), "5120");
    EXPECT_EQ(fields.at("block.0.range.0.end"), "5123");
    EXPECT_EQ(fields.at("block.0.instruction_count"), "2");
    EXPECT_EQ(fields.at("block.0.instruction.1"), "5122");
    EXPECT_EQ(fields.at("block.0.successor_count"), "1");
    EXPECT_EQ(fields.at("block.0.successor.0"), "function-cfg.block.1");
    EXPECT_EQ(fields.at("block.1.predecessor.0"), "function-cfg.block.0");

    auto changed = function;
    changed.blocks[0].successors.clear();
    const auto changed_event =
        events::function_state_changed(ProjectId{"codec-project"}, changed, CorrelationId{"codec-correlation"});
    EXPECT_NE(event.idempotency_key, changed_event.idempotency_key);
}

} // namespace
} // namespace recode::core::tests
