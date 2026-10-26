// Module purpose: This module verifies immutable domain-value invariants and address-aware analysis behavior. The
// checks protect the shared core contracts that runtime persistence and analysis depend on.
module;

#include <gtest/gtest.h>

export module recode.core.tests.domain;

import recode.core;
import std;

namespace recode::core::tests {
namespace {

/// Converts canonical identity bytes into lowercase hexadecimal for source-controlled codec vectors.
/// @param bytes Canonical serialized bytes whose exact representation is being checked.
/// @return Two lowercase hexadecimal digits per byte, independent of terminal encoding.
[[nodiscard]] std::string to_hex(std::string_view bytes) {
    constexpr std::string_view digits = "0123456789abcdef";
    std::string result;
    result.reserve(bytes.size() * 2U);
    for (const unsigned char byte : bytes) {
        result.push_back(digits[byte >> 4U]);
        result.push_back(digits[byte & 0x0fU]);
    }
    return result;
}

/// Verifies that address arithmetic preserves space identity and rejects overflow.
TEST(CoreDomainTest, AddressArithmeticIsCheckedAndSpaceAware) {
    const Address address{AddressSpaceId{"ram"}, 0x1000};
    const auto next = address.add(0x20);
    ASSERT_TRUE(next.has_value());
    EXPECT_EQ(next->space.name(), "ram");
    EXPECT_EQ(next->offset, 0x1020U);
    const Address maximum{AddressSpaceId{"ram"}, std::numeric_limits<std::uint64_t>::max()};
    const Address register_address{AddressSpaceId{"register"}, 0x1000};
    EXPECT_FALSE(maximum.add(1));
    EXPECT_NE(address, register_address);
}

/// Verifies that overlapping and adjacent ranges are normalized while other spaces remain distinct.
TEST(CoreDomainTest, AddressRangeSetNormalizesInclusiveRanges) {
    AddressRangeSet ranges;
    ranges.add(AddressRange{Address{AddressSpaceId{"ram"}, 10}, Address{AddressSpaceId{"ram"}, 20}});
    ranges.add(AddressRange{Address{AddressSpaceId{"ram"}, 21}, Address{AddressSpaceId{"ram"}, 30}});
    ranges.add(AddressRange{Address{AddressSpaceId{"register"}, 0}, Address{AddressSpaceId{"register"}, 4}});
    ASSERT_EQ(ranges.ranges().size(), 2U);
    EXPECT_TRUE(ranges.contains(Address{AddressSpaceId{"ram"}, 25}));
    EXPECT_FALSE(ranges.contains(Address{AddressSpaceId{"ram"}, 31}));
    EXPECT_TRUE(ranges.contains(Address{AddressSpaceId{"register"}, 4}));
}

/// Verifies conditional leaders, target/fallthrough edges, and legacy body-range recovery without stored starts.
TEST(CoreDomainTest, BasicBlockBuilderSplitsConditionalBranchAndPreservesReachability) {
    const AddressSpaceId ram{"ram"};
    FunctionSnapshot function;
    function.key = FunctionKey{EntityId{"function-conditional"}, Address{ram, 0x1000}};
    function.instruction_starts = {0x1000, 0x1002, 0x1004, 0x1006};
    function.body.add(AddressRange{Address{ram, 0x1000}, Address{ram, 0x1006}});

    // Creates compact deterministic decoded rows while keeping the conditional target explicit.
    const auto make_instruction = [&](std::uint64_t address, FlowKind kind, std::optional<std::uint64_t> target,
                                      std::size_t length) {
        Instruction instruction;
        instruction.key.address = Address{ram, address};
        instruction.length = length;
        instruction.flow.kind = kind;
        instruction.flow.target = target ? std::optional<Address>{Address{ram, *target}} : std::nullopt;
        instruction.flow.has_fallthrough = kind != FlowKind::return_op;
        instruction.flow.terminal = kind == FlowKind::return_op;
        return instruction;
    };
    const std::vector<Instruction> instructions{
        make_instruction(0x1000, FlowKind::none, std::nullopt, 2),
        make_instruction(0x1002, FlowKind::conditional_branch, 0x1006, 2),
        make_instruction(0x1004, FlowKind::none, std::nullopt, 2),
        make_instruction(0x1006, FlowKind::return_op, std::nullopt, 1),
    };

    const auto blocks = build_basic_blocks(function, instructions);
    ASSERT_EQ(blocks.size(), 3U);
    EXPECT_EQ(blocks[0].instruction_starts, (std::vector<std::uint64_t>{0x1000, 0x1002}));
    EXPECT_EQ(blocks[1].instruction_starts, (std::vector<std::uint64_t>{0x1004}));
    EXPECT_EQ(blocks[2].instruction_starts, (std::vector<std::uint64_t>{0x1006}));
    EXPECT_EQ(blocks[0].successors, (std::vector<EntityId>{blocks[2].id, blocks[1].id}));
    EXPECT_EQ(blocks[1].successors, (std::vector<EntityId>{blocks[2].id}));
    EXPECT_EQ(blocks[2].predecessors, (std::vector<EntityId>{blocks[0].id, blocks[1].id}));

    // Old function events have body ranges but no instruction-start list, so replay recovery must find the same
    // leaders.
    auto legacy_snapshot = function;
    legacy_snapshot.instruction_starts.clear();
    const auto recovered_blocks = build_basic_blocks(legacy_snapshot, instructions);
    ASSERT_EQ(recovered_blocks.size(), 3U);
    EXPECT_EQ(recovered_blocks[0].instruction_starts, blocks[0].instruction_starts);
    EXPECT_EQ(recovered_blocks[1].instruction_starts, blocks[1].instruction_starts);
    EXPECT_EQ(recovered_blocks[2].instruction_starts, blocks[2].instruction_starts);
    EXPECT_EQ(recovered_blocks[0].successors, blocks[0].successors);
}

/// Verifies that formatted addresses accepted by diagnostics also parse back into the same domain value.
TEST(CoreDomainTest, AddressFactoryParsesFormattedHexOffsets) {
    AddressFactory factory{
        {AddressSpaceDescriptor{AddressSpaceId{"ram"}, AddressSpaceKind::ram, 64, 1, 8, false, false, true}}};
    const Address original{AddressSpaceId{"ram"}, 0x140001000};
    const auto parsed = factory.parse(format_address(original));
    ASSERT_TRUE(parsed.has_value());
    EXPECT_EQ(*parsed, original);
}

/// Verifies canonical hypothesis and derivation IDs ignore unordered sets while retaining semantic alternatives and
/// scope.
TEST(HypothesisIdentity, CanonicalIdsDeduplicateEquivalentProposals) {
    const HypothesisId owner_a{"owner-a"};
    const HypothesisId owner_b{"owner-b"};
    const auto first = HypothesisRecord::create(HypothesisIdentity{
        "FunctionHypothesis", SubjectRef{"entry:0x1000"}, "body-A", ScopeRef{"main"}, {owner_a, owner_b}});
    const auto reordered = HypothesisRecord::create(HypothesisIdentity{
        "FunctionHypothesis", SubjectRef{"entry:0x1000"}, "body-A", ScopeRef{"main"}, {owner_b, owner_a, owner_a}});
    const auto alternative = HypothesisRecord::create(HypothesisIdentity{
        "FunctionHypothesis", SubjectRef{"entry:0x1000"}, "body-B", ScopeRef{"main"}, {owner_a, owner_b}});
    const auto first_recipe = DerivationRecord::create(first.id, "decoder-v1", {owner_a, owner_b});
    const auto reordered_recipe = DerivationRecord::create(first.id, "decoder-v1", {owner_b, owner_a});
    const auto scoped_recipe = DerivationRecord::create(first.id, "decoder-v1", {owner_a, owner_b}, ScopeRef{"main"});

    EXPECT_EQ(first.id, reordered.id);
    EXPECT_NE(first.id, alternative.id);
    EXPECT_EQ(first_recipe.id, reordered_recipe.id);
    EXPECT_NE(first_recipe.id, scoped_recipe.id);
    EXPECT_TRUE(first.id.value().starts_with("hyp-sha256-v1-"));
    EXPECT_EQ(first.canonical_key, canonical_hypothesis_key(first.identity));
    EXPECT_EQ(first.id.value(), "hyp-sha256-v1-80fab0eac18dd5080205184dcfd82997");
    EXPECT_EQ(to_hex(first.canonical_key), "1d000000000000007265636f64652e6879706f7468657369732e6964656e746974792e7631"
                                           "120000000000000046756e6374696f6e4879706f746865736973"
                                           "0c00000000000000656e7472793a307831303030"
                                           "0600000000000000626f64792d41"
                                           "04000000000000006d61696e"
                                           "010000000000000032"
                                           "07000000000000006f776e65722d61"
                                           "07000000000000006f776e65722d62");
    EXPECT_EQ(first_recipe.id.value(), "drv-sha256-v1-1751d6b3604e6dd6cd90b0141531be57");
}

/// Verifies the configured digest provider against standard vectors that exercise empty and non-empty messages.
TEST(HypothesisIdentity, Sha256DigestMatchesKnownVectors) {
    EXPECT_EQ(hypothesis_digest_hex(""), "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    EXPECT_EQ(hypothesis_digest_hex("abc"), "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    // Binary PE bytes use the span overload directly so large images do not need an intermediate string copy.
    const std::array<std::uint8_t, 3U> binary_abc{'a', 'b', 'c'};
    EXPECT_EQ(hypothesis_digest_hex(binary_abc),
              "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
}

/// Verifies chunked hashing is byte-for-byte equivalent to hashing one complete durable snapshot buffer.
TEST(HypothesisIdentity, IncrementalSha256MatchesOneShotAcrossTextAndBinaryChunks) {
    const std::string first{"semantic\0facts", 14U};
    const std::array<std::uint8_t, 5U> middle{0x00U, 0x7fU, 0x80U, 0xfeU, 0xffU};
    const std::string last{"\nend", 4U};
    std::string complete = first;
    complete.append(reinterpret_cast<const char*>(middle.data()), middle.size());
    complete += last;

    HypothesisDigestBuilder builder;
    builder.update(first);
    builder.update(middle);
    builder.update(std::string_view{});
    builder.update(last);
    EXPECT_EQ(builder.finish(), hypothesis_digest_hex(complete));
    EXPECT_THROW(static_cast<void>(builder.finish()), std::logic_error);
    EXPECT_THROW(builder.update("late"), std::logic_error);

    HypothesisDigestBuilder transfer_source;
    transfer_source.update("prefix");
    HypothesisDigestBuilder transfer_target{std::move(transfer_source)};
    EXPECT_THROW(static_cast<void>(transfer_source.finish()), std::logic_error);
    transfer_target.update("suffix");

    HypothesisDigestBuilder assigned_target;
    assigned_target.update("discarded state");
    assigned_target = std::move(transfer_target);
    EXPECT_EQ(assigned_target.finish(), hypothesis_digest_hex("prefixsuffix"));
}

/// Verifies that the shared decoder snapshot preserves native p-code metadata while using canonical storage values.
TEST(CoreDomainTest, DecodedInstructionRetainsSharedPcodeFacts) {
    const StorageLocation register_value{"register", 8, 8};
    const StorageLocation immediate{"const", 5, 8};
    DecodedInstruction instruction;
    instruction.address = 0x401000;
    instruction.length = 3;
    instruction.bytes = {0x48, 0x89, 0xc8};
    instruction.operands.push_back(DecodedOperand{"rax", OperandKind::register_value, 8, {0xff}, {}});
    instruction.pcode.push_back(PcodeOp{PcodeOpcode::copy, register_value, {immediate}, AddressSpaceId{"ram"}, 4, 0});

    ASSERT_EQ(instruction.pcode.size(), 1U);
    EXPECT_EQ(instruction.pcode.front().output, register_value);
    EXPECT_EQ(instruction.pcode.front().inputs.front(), immediate);
    EXPECT_EQ(instruction.pcode.front().memory_space->name(), "ram");
    EXPECT_EQ(instruction.pcode.front().sequence_index, 4U);
    EXPECT_EQ(instruction.pcode.front().source_operand, 0U);
}

/// Verifies that event payload fields escape separators and round-trip deterministically.
TEST(CoreDomainTest, EventFieldsRoundTripEscapedValues) {
    const auto encoded = events::encode_fields({{"name", "a;b=c"}, {"space", "ram"}});
    const auto decoded = events::decode_fields(encoded);
    ASSERT_EQ(decoded.size(), 2U);
    EXPECT_EQ(decoded.at("name"), "a;b=c");
    EXPECT_EQ(decoded.at("space"), "ram");
    EXPECT_EQ(events::checksum("abc"), events::checksum("abc"));
    EXPECT_NE(events::checksum("abc"), events::checksum("abd"));
}

/// Verifies canonical function subjects distinguish resource, address-space, entry, and body-versus-name identity.
TEST(HypothesisSubjects, FunctionCandidateSubjectsAreCollisionSafe) {
    const Address first_entry{AddressSpaceId{"ram"}, 2U};
    const Address second_entry{AddressSpaceId{"ram:1:ram"}, 2U};
    const auto first_body = function_body_subject("artifact:ram:1", first_entry);
    const auto same_body = function_body_subject("artifact:ram:1", first_entry);
    const auto colliding_delimiters = function_body_subject("artifact", second_entry);
    const auto first_name = function_name_subject("artifact:ram:1", first_entry);
    const auto first_selection = function_selection_subject("artifact:ram:1", first_entry);

    EXPECT_EQ(first_body, same_body);
    EXPECT_NE(first_body, colliding_delimiters);
    EXPECT_NE(first_body, first_name);
    EXPECT_NE(first_body, first_selection);
    EXPECT_NE(first_name, first_selection);

    const auto decoded = decode_function_body_subject(first_body);
    ASSERT_TRUE(decoded) << (decoded ? "" : decoded.error().message);
    EXPECT_EQ(decoded->resource_identity, "artifact:ram:1");
    EXPECT_EQ(decoded->entry, first_entry);
    const auto decoded_name = decode_function_name_subject(first_name);
    ASSERT_TRUE(decoded_name) << (decoded_name ? "" : decoded_name.error().message);
    EXPECT_EQ(decoded_name->resource_identity, "artifact:ram:1");
    EXPECT_EQ(decoded_name->entry, first_entry);
    const auto decoded_selection = decode_function_selection_subject(first_selection);
    ASSERT_TRUE(decoded_selection) << (decoded_selection ? "" : decoded_selection.error().message);
    EXPECT_EQ(decoded_selection->resource_identity, "artifact:ram:1");
    EXPECT_EQ(decoded_selection->entry, first_entry);
    const SubjectRef malformed_subject{first_body.value() + "x"};
    const auto rejected_subject = decode_function_body_subject(malformed_subject);
    EXPECT_FALSE(rejected_subject.has_value());
}

/// Verifies that the typed function-body codec preserves half-open ranges and exact binary instruction evidence.
TEST(FunctionBodyHypothesisPayload, RoundTripsAndRejectsInconsistentDecodeEvidence) {
    const FunctionBodyHypothesisPayload body{
        Address{AddressSpaceId{"ram"}, 0x1000U},
        {{0x1000U, 0x1004U}, {0x1010U, 0x1013U}},
        {0x1000U, 0x1010U},
        {{0x1000U, {0x48U, 0x89U, 0x00U, 0xc0U}}, {0x1010U, {0xc3U, 0x00U, 0x90U}}}};

    const auto encoded = encode_function_body_hypothesis_payload(body);
    ASSERT_TRUE(encoded) << (encoded ? "" : encoded.error().message);
    const auto decoded = decode_function_body_hypothesis_payload(*encoded);
    ASSERT_TRUE(decoded) << (decoded ? "" : decoded.error().message);
    EXPECT_EQ(*decoded, body);

    auto inconsistent = body;
    inconsistent.instruction_evidence.front().start += 1U;
    EXPECT_FALSE(encode_function_body_hypothesis_payload(inconsistent));

    // Each decoder observation owns disjoint machine bytes; overlapping evidence would make address lookup
    // ambiguous and could not be reproduced as a faithful instruction stream.
    auto overlapping_instructions = body;
    overlapping_instructions.instruction_starts[1] = 0x1002U;
    overlapping_instructions.instruction_evidence[1] = {0x1002U, {0x90U}};
    EXPECT_FALSE(encode_function_body_hypothesis_payload(overlapping_instructions));

    auto missing_entry = body;
    missing_entry.body_ranges.front() = {0x1001U, 0x1004U};
    EXPECT_FALSE(encode_function_body_hypothesis_payload(missing_entry));

    const auto truncated =
        decode_function_body_hypothesis_payload(std::string_view{*encoded}.substr(0, encoded->size() - 1U));
    EXPECT_FALSE(truncated);
    auto trailing = *encoded;
    trailing.push_back('\0');
    EXPECT_FALSE(decode_function_body_hypothesis_payload(trailing));
}

} // namespace
} // namespace recode::core::tests
