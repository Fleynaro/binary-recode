// Module purpose: These tests preserve the independent call-target record contract while graph-owned producers are
// unavailable. They verify canonical identity, owner references, and direct/indirect payload validation without
// depending on the removed persisted graph-hypothesis codecs.
module;

#include <gtest/gtest.h>

export module recode.core.tests.call_target;

import recode.core;
import std;

namespace recode::core::tests {

/// Creates one complete direct target payload that can be checked without native graph state.
/// @return A valid direct constant target with three stable mandatory owners.
[[nodiscard]] CallTargetHypothesisPayload make_direct_call_target_payload() {
    return CallTargetHypothesisPayload{HypothesisId{"caller-body"},
                                       HypothesisId{"caller-data-flow"},
                                       Address{AddressSpaceId{"ram"}, 0x1000U},
                                       1U,
                                       17U,
                                       3U,
                                       CallTargetKind::direct,
                                       Address{AddressSpaceId{"ram"}, 0x2000U},
                                       HypothesisId{"target-body"},
                                       {StorageLocation{"const", 0x2000U, 8U}},
                                       std::string{direct_call_target_rule_version}};
}

/// Verifies direct target records preserve their canonical payload and exact sorted owner set.
TEST(CallTargetHypothesis, DirectRecordRoundTripsCanonicalEvidenceAndOwners) {
    const auto payload = make_direct_call_target_payload();
    const auto record = create_call_target_hypothesis_record(payload, ScopeRef{"resource:call-target"});
    ASSERT_TRUE(record);
    EXPECT_EQ(record->identity.kind, call_target_hypothesis_kind);
    EXPECT_EQ(record->identity.required_references, call_target_required_references(payload));
    EXPECT_EQ(record->identity.subject,
              call_target_subject(payload.caller_body_id, payload.call_site, payload.raw_call_observation_index,
                                  payload.high_operation_id, payload.high_target_value_id));

    const auto encoded = encode_call_target_hypothesis_payload(payload);
    ASSERT_TRUE(encoded);
    const auto decoded = decode_call_target_hypothesis_payload(*encoded);
    ASSERT_TRUE(decoded);
    EXPECT_EQ(*decoded, payload);
}

/// Verifies invalid direct storage, unsupported rules, and incomplete owners cannot become target records.
TEST(CallTargetHypothesis, RejectsInvalidDirectEvidenceAndIncompletePayloads) {
    auto payload = make_direct_call_target_payload();
    payload.matched_target_storage_pieces.front().offset += 1U;
    EXPECT_FALSE(encode_call_target_hypothesis_payload(payload));

    payload = make_direct_call_target_payload();
    payload.rule_version = "unsupported-call-target-rule";
    EXPECT_FALSE(create_call_target_hypothesis_record(payload, ScopeRef{"resource:call-target"}));

    payload = make_direct_call_target_payload();
    payload.caller_data_flow_id = HypothesisId{};
    EXPECT_FALSE(create_call_target_hypothesis_record(payload, ScopeRef{"resource:call-target"}));
}

/// Verifies a bounded indirect constant target remains representable without claiming direct storage evidence.
TEST(CallTargetHypothesis, IndirectConstantRecordUsesItsSeparateRule) {
    auto payload = make_direct_call_target_payload();
    payload.call_kind = CallTargetKind::indirect;
    payload.matched_target_storage_pieces.clear();
    payload.rule_version = std::string{indirect_call_target_constant_rule_version};
    const auto encoded = encode_call_target_hypothesis_payload(payload);
    ASSERT_TRUE(encoded);
    const auto decoded = decode_call_target_hypothesis_payload(*encoded);
    ASSERT_TRUE(decoded);
    EXPECT_EQ(decoded->call_kind, CallTargetKind::indirect);
    EXPECT_EQ(decoded->rule_version, indirect_call_target_constant_rule_version);
    EXPECT_TRUE(decoded->matched_target_storage_pieces.empty());
}

} // namespace recode::core::tests
