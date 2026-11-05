// Module purpose: Verifies compact instruction-scope invariants, deterministic wire encoding, repair behavior, and
// decoder parity against the existing ListingStateChanged oracle using a real PE image.
module;

#include <gtest/gtest.h>

export module recode.runtime.tests.instruction_chunk;

import std;
import recode.core;
import recode.runtime.storage.listing.instruction_chunk;
import recode.runtime.storage.listing.instruction_chunk_directory;
import recode.runtime.storage.objects.identity;
import recode.runtime.storage.objects.store;
import pe_loader;
import sleigh_runtime;

namespace recode::runtime::tests {
namespace {

namespace core = recode::core;
namespace listing = recode::runtime::storage::listing;
namespace objects = recode::runtime::storage::objects;

/// Builds one stable x64-style chunk identity for isolated serializer scenarios.
/// @param scope_start Aligned 16 KiB start selected for the test address range.
/// @param candidate Candidate identity used when records omit an alternative label.
/// @return Header bound to fixed synthetic source and decoder fingerprints.
[[nodiscard]] listing::InstructionChunkHeader chunk_header(std::uint64_t scope_start = 0x100000000ULL,
                                                           std::string candidate = "primary",
                                                           std::string input_digest = std::string(64U, 'a'),
                                                           std::string decoder_fingerprint =
                                                               "sleigh-decoder-config-sha256-v1-" + std::string(64U, 'b')) {
    return listing::InstructionChunkHeader{core::AddressSpaceId{"ram"}, "module.main", scope_start,
                                           scope_start + listing::instruction_chunk_scope_size - 1U,
                                           "sleigh", std::move(candidate), std::move(input_digest),
                                           std::move(decoder_fingerprint)};
}

/// Builds one ordinary candidate boundary with regenerable decoder text omitted.
/// @param address Full address offset inside the selected scope.
/// @param length Exact encoded length, including values beyond one byte.
/// @param provenance Producer or user origin retained by the sparse chunk record.
/// @return Candidate record with no optional overrides.
[[nodiscard]] listing::InstructionChunkRecord chunk_record(std::uint64_t address, std::uint32_t length = 1U,
                                                           std::string provenance = "sleigh") {
    listing::InstructionChunkRecord result;
    result.address_offset = address;
    result.length = length;
    result.provenance = std::move(provenance);
    return result;
}

/// Pins both the compiled SLA bytes and the ReCode adapter contract used to reconstruct legacy listing values.
/// @param decoder Loaded x86-64 Sleigh runtime whose compiled specification is part of the dependency identity.
/// @return Versioned decoder token with the specification SHA-256 as its validated suffix.
[[nodiscard]] std::string instruction_chunk_decoder_fingerprint(const sleigh_runtime::Decoder& decoder) {
    return "recode-pe-map-v1-recode-sleigh-adapter-v1-sla-sha256-" + decoder.specification_fingerprint();
}

/// Reads a little-endian 32-bit header field from a test-produced canonical chunk.
/// @param bytes Serialized chunk whose prefix is being inspected.
/// @param offset Fixed byte position of the requested field.
/// @return Decoded value used to locate the record data for malformed-offset coverage.
[[nodiscard]] std::uint32_t read_u32(const std::vector<std::byte>& bytes, std::size_t offset) {
    std::uint32_t value{};
    for (std::size_t index{}; index < sizeof(value); ++index)
        value |= static_cast<std::uint32_t>(std::to_integer<std::uint8_t>(bytes[offset + index])) << (index * 8U);
    return value;
}

/// Rewrites the complete chunk checksum after one deliberate structural mutation.
/// @param bytes Serialized chunk with an in-bounds field changed by the current test.
/// @post Recomputes the trailer so parsing exercises field validation instead of failing checksum validation first.
void resign_chunk(std::vector<std::byte>& bytes) {
    const auto digest = core::sha256_digest_hex(std::span<const std::uint8_t>{
        reinterpret_cast<const std::uint8_t*>(bytes.data()), bytes.size() - 64U});
    for (std::size_t index{}; index < digest.size(); ++index)
        bytes[bytes.size() - digest.size() + index] = static_cast<std::byte>(static_cast<unsigned char>(digest[index]));
}

/// Finds the first encoded record after the fixed header, identity strings, dictionary, and context intervals.
/// @param bytes Complete serialized single-record fixture.
/// @return Byte offset of its first delta-varint, used to construct an authenticated malformed address.
[[nodiscard]] std::size_t first_record_offset(const std::vector<std::byte>& bytes) {
    constexpr std::size_t fixed_header_bytes{56U};
    auto offset = fixed_header_bytes;
    for (std::size_t index{}; index < 6U; ++index) {
        const auto text_length = static_cast<std::size_t>(
            std::to_integer<std::uint8_t>(bytes[offset]) |
            (static_cast<std::uint16_t>(std::to_integer<std::uint8_t>(bytes[offset + 1U])) << 8U));
        offset += sizeof(std::uint16_t) + text_length;
    }
    const auto dictionary_count = read_u32(bytes, 44U);
    const auto context_count = read_u32(bytes, 40U);
    for (std::uint32_t index{}; index < dictionary_count; ++index) {
        const auto text_length = static_cast<std::size_t>(
            std::to_integer<std::uint8_t>(bytes[offset]) |
            (static_cast<std::uint16_t>(std::to_integer<std::uint8_t>(bytes[offset + 1U])) << 8U));
        offset += sizeof(std::uint16_t) + text_length;
    }
    for (std::uint32_t index{}; index < context_count; ++index) {
        const auto value_count = static_cast<std::uint16_t>(std::to_integer<std::uint8_t>(bytes[offset + 20U])) |
                                 (static_cast<std::uint16_t>(std::to_integer<std::uint8_t>(bytes[offset + 21U])) << 8U);
        offset += 22U + static_cast<std::size_t>(value_count) * 12U;
    }
    return offset;
}

/// Encodes an unsigned value in the minimal LEB128 form for exact test corruption of the first address delta.
/// @param value Numeric delta to encode into the test-owned byte vector.
/// @return Canonical little-endian base-128 bytes.
[[nodiscard]] std::vector<std::byte> test_varuint(std::uint64_t value) {
    std::vector<std::byte> result;
    do {
        auto byte = static_cast<std::uint8_t>(value & 0x7fU);
        value >>= 7U;
        if (value != 0U)
            byte |= 0x80U;
        result.push_back(static_cast<std::byte>(byte));
    } while (value != 0U);
    return result;
}

/// Builds one strongly typed object reference for logical directory replacement scenarios.
/// @param digest Unique canonical object content digest.
/// @param length Complete serialized chunk length stored inside the object pack.
/// @return Reference in the directory's fixed instruction-chunk namespace and schema.
[[nodiscard]] objects::ObjectReference scope_object(char digest, std::uint64_t length = 128U) {
    return objects::ObjectReference{objects::ObjectId{std::string(64U, digest)}, "instruction-chunk", 2U, length};
}

/// Verifies empty, singleton, and maximum-capacity scopes round-trip without changing full-width addresses.
TEST(InstructionChunkTest, SupportsZeroOneAndMaximumScopeRecordCount) {
    auto empty = listing::InstructionChunk::create(chunk_header(), {}, {});
    ASSERT_TRUE(empty);
    const auto empty_bytes = empty->serialize();
    ASSERT_TRUE(empty_bytes);
    const auto empty_roundtrip = listing::InstructionChunk::deserialize(*empty_bytes);
    ASSERT_TRUE(empty_roundtrip);
    EXPECT_TRUE(empty_roundtrip->records().empty());

    auto one = listing::InstructionChunk::create(chunk_header(), {}, {chunk_record(0x100000007ULL)});
    ASSERT_TRUE(one);
    const auto one_bytes = one->serialize();
    ASSERT_TRUE(one_bytes);
    const auto one_roundtrip = listing::InstructionChunk::deserialize(*one_bytes);
    ASSERT_TRUE(one_roundtrip);
    ASSERT_EQ(one_roundtrip->records().size(), 1U);
    EXPECT_EQ(one_roundtrip->records().front().address_offset, 0x100000007ULL);

    std::vector<listing::InstructionChunkRecord> many_records;
    many_records.reserve(listing::instruction_chunk_maximum_record_count);
    constexpr std::uint64_t scope_start{0x200000000ULL};
    for (std::uint64_t index{}; index < listing::instruction_chunk_maximum_record_count; ++index)
        many_records.push_back(chunk_record(scope_start + index));
    auto many = listing::InstructionChunk::create(chunk_header(scope_start), {}, std::move(many_records));
    ASSERT_TRUE(many);
    const auto many_bytes = many->serialize();
    ASSERT_TRUE(many_bytes);
    const auto many_roundtrip = listing::InstructionChunk::deserialize(*many_bytes);
    ASSERT_TRUE(many_roundtrip);
    ASSERT_EQ(many_roundtrip->records().size(), listing::instruction_chunk_maximum_record_count);
    EXPECT_EQ(many_roundtrip->lookup_exact(scope_start + listing::instruction_chunk_maximum_record_count - 1U).size(),
              1U);
}

/// Checks sparse masks, processor context, unique starts, overlap lookups, and scope crossing.
TEST(InstructionChunkTest, PreservesContextMasksAndBoundaryCrossingLengths) {
    const auto header = chunk_header();
    std::vector<listing::InstructionChunkContextInterval> contexts{
        {header.scope_start, header.scope_start + 20U, header.candidate_identity,
         core::ProcessorContext{{{"thumb", 1U}, {"mode", 1U}}}},
    };
    auto first = chunk_record(header.scope_start + 9U, 300U, "analysis:decoder-a");
    first.context_interval_index = 0U;
    first.candidate_identity = header.candidate_identity;
    first.instruction_mask_override.assign(first.length, 0xffU);
    first.instruction_mask_override[17U] = 0x7fU;
    first.extensions.emplace_back(std::to_underlying(listing::InstructionChunkExtensionKind::flow_override),
                                  std::vector<std::byte>{std::byte{0x11}, std::byte{0x02}});
    first.required_extension_tags.push_back(
        std::to_underlying(listing::InstructionChunkExtensionKind::flow_override));
    auto crossing = chunk_record(header.scope_end_inclusive, 300U, "user-boundary");
    crossing.flags = std::to_underlying(listing::InstructionChunkRecordFlag::user_defined);

    auto chunk = listing::InstructionChunk::create(header, std::move(contexts),
                                                   {std::move(crossing), std::move(first)});
    ASSERT_TRUE(chunk);
    ASSERT_EQ(chunk->contexts().size(), 1U);
    EXPECT_EQ(chunk->contexts().front().candidate_identity, header.candidate_identity);
    const auto at_start = chunk->lookup_exact(header.scope_start + 9U);
    ASSERT_EQ(at_start.size(), 1U);
    EXPECT_EQ(at_start[0].candidate_identity, header.candidate_identity);
    EXPECT_EQ(chunk->iterate_range(header.scope_start + 9U, header.scope_start + 9U).size(), 1U);
    EXPECT_EQ(chunk->lookup_overlaps(header.scope_start + 10U, header.scope_start + 11U).size(), 1U);
    ASSERT_EQ(chunk->lookup_exact(header.scope_end_inclusive).size(), 1U);

    const auto bytes = chunk->serialize();
    ASSERT_TRUE(bytes);
    const auto reopened = listing::InstructionChunk::deserialize(*bytes);
    ASSERT_TRUE(reopened);
    ASSERT_EQ(reopened->lookup_exact(header.scope_start + 9U).size(), 1U);
    EXPECT_EQ(reopened->lookup_exact(header.scope_start + 9U)[0].instruction_mask_override.size(), 300U);
    EXPECT_EQ(reopened->lookup_exact(header.scope_start + 9U)[0].extensions.front().first,
              std::to_underlying(listing::InstructionChunkExtensionKind::flow_override));
    EXPECT_EQ(reopened->records().back().address_offset, header.scope_end_inclusive);
    EXPECT_GT(reopened->records().back().address_offset + reopened->records().back().length - 1U,
              header.scope_end_inclusive);
}

/// Rejects a second interpretation beginning at an instruction address.
TEST(InstructionChunkTest, RejectsMultipleInstructionsAtOneAddress) {
    const auto header = chunk_header();
    auto first = chunk_record(header.scope_start + 8U, 5U);
    auto second = chunk_record(header.scope_start + 8U, 2U);
    const auto chunk = listing::InstructionChunk::create(header, {}, {std::move(first), std::move(second)});
    ASSERT_FALSE(chunk);
    EXPECT_EQ(chunk.error().code, core::DiagnosticCode::invalid_argument);
    EXPECT_NE(chunk.error().message.find("more than one instruction"), std::string::npos);
}

/// Rejects the legacy wire fields that used to describe alternative instruction decodes.
TEST(InstructionChunkTest, RejectsAlternativeDecodeMetadata) {
    const auto header = chunk_header();
    auto record = chunk_record(header.scope_start + 8U);
    record.candidate_identity = "alternate-decode";
    const auto chunk = listing::InstructionChunk::create(header, {}, {std::move(record)});
    ASSERT_FALSE(chunk);
    EXPECT_EQ(chunk.error().code, core::DiagnosticCode::invalid_argument);
}

/// Rejects an older or externally produced wire chunk that encodes two instructions at one address.
TEST(InstructionChunkTest, DeserializerRejectsMultipleInstructionsAtOneAddress) {
    const auto header = chunk_header();
    auto chunk = listing::InstructionChunk::create(
        header, {}, {chunk_record(header.scope_start + 8U), chunk_record(header.scope_start + 9U)});
    ASSERT_TRUE(chunk);
    auto bytes = chunk->serialize();
    ASSERT_TRUE(bytes);

    // These minimal records each encode a one-byte delta/length, two-byte flags, and six one-byte fields.
    const auto second_address_delta = first_record_offset(*bytes) + 10U;
    ASSERT_LT(second_address_delta, bytes->size() - 64U);
    (*bytes)[second_address_delta] = std::byte{0U};
    resign_chunk(*bytes);

    const auto reopened = listing::InstructionChunk::deserialize(*bytes);
    ASSERT_FALSE(reopened);
    EXPECT_EQ(reopened.error().code, core::DiagnosticCode::event_corrupt);
    EXPECT_NE(reopened.error().message.find("uniquely ordered by address"), std::string::npos);
}

/// Rejects overlapping processor-context intervals instead of allowing competing decode contexts at one address.
TEST(InstructionChunkTest, RejectsOverlappingInstructionContexts) {
    const auto header = chunk_header();
    std::vector<listing::InstructionChunkContextInterval> contexts{
        {header.scope_start, header.scope_start + 100U, {}, {}},
        {header.scope_start + 10U, header.scope_start + 20U, {}, {}},
        {header.scope_start + 110U, header.scope_start + 120U, {}, {}},
    };
    const auto chunk = listing::InstructionChunk::create(header, std::move(contexts), {});
    ASSERT_FALSE(chunk);
    EXPECT_EQ(chunk.error().code, core::DiagnosticCode::invalid_argument);
}

/// Confirms deterministic bytes do not depend on candidate arrival order or context value ordering.
TEST(InstructionChunkTest, SerializesBitForBitDeterministically) {
    const auto header = chunk_header();
    auto context_a = listing::InstructionChunkContextInterval{
        header.scope_start, header.scope_start + 20U, "primary", core::ProcessorContext{{{"mode", 1U}, {"wide", 1U}}}};
    auto context_b = listing::InstructionChunkContextInterval{
        header.scope_start + 21U, header.scope_start + 40U, "primary", core::ProcessorContext{{{"wide", 0U}, {"mode", 2U}}}};
    auto low = chunk_record(header.scope_start + 1U, 2U, "analyzer-a");
    low.context_interval_index = 0U;
    low.candidate_identity = "primary";
    auto high = chunk_record(header.scope_start + 30U, 3U, "analyzer-b");
    high.context_interval_index = 1U;
    high.candidate_identity = "primary";
    auto first = listing::InstructionChunk::create(header, {context_a, context_b}, {low, high});
    auto low_reversed = low;
    low_reversed.context_interval_index = 1U;
    auto high_reversed = high;
    high_reversed.context_interval_index = 0U;
    auto second = listing::InstructionChunk::create(header, {context_b, context_a},
                                                    {high_reversed, low_reversed});
    ASSERT_TRUE(first);
    ASSERT_TRUE(second);
    const auto first_bytes = first->serialize();
    const auto second_bytes = second->serialize();
    ASSERT_TRUE(first_bytes);
    ASSERT_TRUE(second_bytes);
    EXPECT_EQ(*first_bytes, *second_bytes);
}

/// Rejects unsupported version negotiation and an authenticated start offset outside the chunk's address scope.
TEST(InstructionChunkTest, RejectsUnsupportedVersionsAndMalformedOffsets) {
    const auto header = chunk_header();
    auto chunk = listing::InstructionChunk::create(header, {}, {chunk_record(header.scope_end_inclusive)});
    ASSERT_TRUE(chunk);
    const auto serialized = chunk->serialize();
    ASSERT_TRUE(serialized);

    auto unsupported_version = *serialized;
    // Version two is current; version three ensures the test actually exercises future-version rejection.
    unsupported_version[8U] = std::byte{3U};
    resign_chunk(unsupported_version);
    const auto unsupported = listing::InstructionChunk::deserialize(unsupported_version);
    ASSERT_FALSE(unsupported);
    EXPECT_EQ(unsupported.error().code, core::DiagnosticCode::unsupported);

    auto malformed_offset = *serialized;
    const auto record_offset = first_record_offset(malformed_offset);
    const auto outside_scope = test_varuint(listing::instruction_chunk_scope_size);
    ASSERT_EQ(outside_scope.size(), 3U);
    std::ranges::copy(outside_scope, malformed_offset.begin() + static_cast<std::ptrdiff_t>(record_offset));
    resign_chunk(malformed_offset);
    const auto rejected = listing::InstructionChunk::deserialize(malformed_offset);
    ASSERT_FALSE(rejected);
    EXPECT_EQ(rejected.error().code, core::DiagnosticCode::event_corrupt);
}

/// Verifies scoped replacement and partial repair retain unrelated immutable object references.
TEST(InstructionChunkTest, ReplacesAndRepairsOnlyRequestedScopes) {
    const listing::InstructionChunkDirectoryIdentity identity{
        core::AddressSpaceId{"ram"}, "module.main", "sleigh", "primary", std::string(64U, 'a'),
        "sleigh-decoder-config-sha256-v1-" + std::string(64U, 'b')};
    constexpr std::uint64_t base{0x300000000ULL};
    auto directory = listing::InstructionChunkDirectory::create(
        identity, {{base + 2U * listing::instruction_chunk_scope_size, scope_object('c')},
                   {base, scope_object('a')},
                   {base + listing::instruction_chunk_scope_size, scope_object('b')}});
    ASSERT_TRUE(directory);
    ASSERT_EQ(directory->scopes().size(), 3U);
    EXPECT_EQ(directory->find_scope(base + 17U)->object.object_id.value(), std::string(64U, 'a'));

    const auto replacement = directory->replace_scope(
        {base + listing::instruction_chunk_scope_size, scope_object('d', 256U)});
    ASSERT_TRUE(replacement);
    EXPECT_EQ(replacement->find_scope(base + listing::instruction_chunk_scope_size)->object.object_id.value(),
              std::string(64U, 'd'));
    EXPECT_EQ(directory->find_scope(base + listing::instruction_chunk_scope_size)->object.object_id.value(),
              std::string(64U, 'b'));

    const std::array repairs{
        listing::InstructionChunkScopeRepair{base, std::nullopt},
        listing::InstructionChunkScopeRepair{base + 2U * listing::instruction_chunk_scope_size, scope_object('e')},
    };
    const auto repaired = replacement->repair_scopes(repairs);
    ASSERT_TRUE(repaired);
    ASSERT_EQ(repaired->scopes().size(), 2U);
    EXPECT_EQ(repaired->find_scope(base), nullptr);
    EXPECT_EQ(repaired->find_scope(base + 2U * listing::instruction_chunk_scope_size)->object.object_id.value(),
              std::string(64U, 'e'));
    EXPECT_EQ(repaired->find_scope(base + listing::instruction_chunk_scope_size)->object.object_id.value(),
              std::string(64U, 'd'));
    const auto overlapping = repaired->scopes_for_overlap(
        base + 2U * listing::instruction_chunk_scope_size, base + 2U * listing::instruction_chunk_scope_size + 4U);
    EXPECT_EQ(overlapping.size(), 2U);
}

/// Compares a real executable's old listing event payload with facts re-decoded using a serialized chunk boundary.
TEST(InstructionChunkTest, ReDecodesRealPeSliceToTheLegacyListingOracle) {
    const std::filesystem::path executable_path{RECODE_INSTRUCTION_CHUNK_SELF_PATH};
    const auto loaded = pe::PeLoader::load_file(executable_path);
    ASSERT_TRUE(loaded) << loaded.error().message;
    sleigh_runtime::Decoder decoder{sleigh_runtime::resolve_sla_path("x86-64.sla")};
    const auto input_digest = core::sha256_digest_hex(loaded->file_bytes());
    const auto decoder_fingerprint = instruction_chunk_decoder_fingerprint(decoder);
    std::optional<core::DecodedInstruction> decoded;
    std::uint64_t decoded_address{};
    std::uint64_t executable_end{};
    for (const auto& region : loaded->memory_regions()) {
        if (!region.executable || region.size < 2U)
            continue;
        executable_end = region.start + region.size - 1U;
        const auto probe_limit = std::min<std::uint64_t>(region.size, 8192U);
        for (std::uint64_t delta{}; delta < probe_limit; ++delta) {
            const auto available = std::min<std::uint64_t>(16U, region.size - delta);
            if (available != 16U)
                continue;
            const auto input = loaded->read_memory(region.start + delta, available);
            ASSERT_TRUE(input) << input.error().message;
            const auto candidate = decoder.decode(
                region.start + delta, std::span<const std::uint8_t>{*input}, sleigh_runtime::ProcessorContext{});
            if (!candidate || candidate->length == 0U || candidate->length > available)
                continue;
            decoded = *candidate;
            decoded_address = region.start + delta;
            break;
        }
        if (decoded)
            break;
    }
    ASSERT_TRUE(decoded) << "The real PE executable region did not yield a valid x86-64 decode in its first 8 KiB";

    auto old_listing = core::materialize_decoded_instruction(*decoded,
                                                              core::Address{core::AddressSpaceId{"ram"}, decoded_address});
    const auto old_event = core::events::listing_state_changed(core::ProjectId{"chunk-parity"}, old_listing,
                                                                core::CorrelationId{"chunk-parity"});
    const auto scope_start = decoded_address - decoded_address % listing::instruction_chunk_scope_size;
    auto record = chunk_record(decoded_address, static_cast<std::uint32_t>(decoded->length), "sleigh");
    if (!decoded->instruction_mask.empty() &&
        !std::ranges::all_of(decoded->instruction_mask, [](std::uint8_t value) { return value == 0xffU; }))
        record.instruction_mask_override = decoded->instruction_mask;
    auto chunk = listing::InstructionChunk::create(
        chunk_header(scope_start, "real-pe", input_digest, decoder_fingerprint), {}, {std::move(record)});
    ASSERT_TRUE(chunk);
    const auto bytes = chunk->serialize();
    ASSERT_TRUE(bytes);
    const auto reopened = listing::InstructionChunk::deserialize(*bytes);
    ASSERT_TRUE(reopened);
    ASSERT_EQ(reopened->lookup_exact(decoded_address).size(), 1U);
    const auto& boundary = reopened->lookup_exact(decoded_address).front();
    ASSERT_LE(boundary.address_offset, executable_end);
    ASSERT_LE(boundary.length, executable_end - boundary.address_offset + 1U);
    const auto restored_input = loaded->read_memory(boundary.address_offset, 16U);
    ASSERT_TRUE(restored_input) << restored_input.error().message;
    const auto restored_decode = decoder.decode(boundary.address_offset, std::span<const std::uint8_t>{*restored_input},
                                                 sleigh_runtime::ProcessorContext{});
    ASSERT_TRUE(restored_decode) << restored_decode.error().message;
    ASSERT_EQ(restored_decode->length, boundary.length);
    auto replayed_listing = core::materialize_decoded_instruction(
        *restored_decode, core::Address{core::AddressSpaceId{"ram"}, boundary.address_offset});
    const auto replayed_event = core::events::listing_state_changed(core::ProjectId{"chunk-parity"}, replayed_listing,
                                                                     core::CorrelationId{"chunk-parity"});
    EXPECT_EQ(replayed_event.payload, old_event.payload);
    EXPECT_EQ(replayed_event.source_service, old_event.source_service);
}

} // namespace
} // namespace recode::runtime::tests
