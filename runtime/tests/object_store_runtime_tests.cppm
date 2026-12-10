// Module purpose: Exercises immutable object-pack publication, bounded codecs, range integrity, recovery limits, and
// concurrency while retaining a direct compatibility check for the legacy event-blob format.
module;

#include <gtest/gtest.h>

export module recode.runtime.tests.object_store;

import std;
import recode.core;
import recode.observability.telemetry;
import recode.runtime.storage.objects.identity;
import recode.runtime.storage.objects.store;
import recode.runtime.storage.retained_blob_store;
import recode.runtime.tests;

namespace recode::runtime::tests {
namespace {

namespace objects = recode::runtime::storage::objects;
namespace storage = recode::runtime::storage;
namespace core = recode::core;
namespace telemetry = recode::observability::telemetry;

/// Resolves the deterministic immutable-pack path used by corruption tests without adding a mutable store API.
/// @param root Root passed to `ObjectStore::open`.
/// @param reference Verified content, namespace, and schema address returned by a successful write.
/// @return Namespace/version/shard path containing the immutable pack file.
[[nodiscard]] std::filesystem::path test_object_path(const std::filesystem::path& root,
                                                     const objects::ObjectReference& reference) {
    const auto digest = reference.object_id.value();
    return root / reference.object_namespace / ("v" + std::to_string(reference.schema_version)) /
           digest.substr(0U, 2U) / digest.substr(2U, 2U) / (digest + ".objpack");
}

/// Creates a deterministic byte pattern by absolute offset so large source fixtures can be streamed in fixed buffers.
/// @param offset Absolute byte position in the generated object.
/// @return Stable binary value that varies across each segment and includes all byte values.
[[nodiscard]] char object_pattern_byte(std::uint64_t offset) noexcept {
    auto value = offset + 0x9e3779b97f4a7c15ULL;
    value ^= value >> 30U;
    value *= 0xbf58476d1ce4e5b9ULL;
    value ^= value >> 27U;
    value *= 0x94d049bb133111ebULL;
    value ^= value >> 31U;
    return static_cast<char>(value & 0xffU);
}

/// Returns an assertion label for one tested codec without exposing implementation-only format helpers.
/// @param codec Codec value being exercised by the round-trip case.
/// @return Stable test trace label.
[[nodiscard]] std::string_view test_codec_name(objects::ObjectCodec codec) noexcept {
    switch (codec) {
        case objects::ObjectCodec::raw:
            return "raw";
        case objects::ObjectCodec::lz4_block:
            return "lz4";
        case objects::ObjectCodec::zstd_frame:
            return "zstd";
    }
    return "unknown";
}

/// Verifies raw, LZ4, and Zstandard packs preserve the same canonical content identity and bounded range bytes.
TEST(RuntimeInfrastructureTest, ImmutableObjectStoreRoundTripsEveryCodecAndDeduplicatesContent) {
    std::string payload{"namespace=listing.v1"};
    payload.push_back('\0');
    payload.append("instruction=mov rax,[rip+0x1234]");
    constexpr std::array codecs{objects::ObjectCodec::raw, objects::ObjectCodec::lz4_block,
                                objects::ObjectCodec::zstd_frame};
    for (const auto codec : codecs) {
        SCOPED_TRACE(test_codec_name(codec));
        const auto root = temporary_project_path("object-codec-" + std::string{test_codec_name(codec)});
        objects::ObjectStoreOptions options;
        options.codec = codec;
        options.segment_size_bytes = objects::minimum_object_segment_bytes;
        auto opened = objects::ObjectStore::open(root, options);
        ASSERT_TRUE(opened);
        std::istringstream first_input{payload, std::ios::binary};
        const auto first = (*opened)->write_stream("listing", 1U, first_input);
        ASSERT_TRUE(first);
        EXPECT_EQ(first->reference.object_id.value(), core::sha256_digest_hex(payload));
        EXPECT_EQ(first->reference.byte_length, payload.size());
        EXPECT_EQ(first->codec, codec);
        EXPECT_FALSE(first->reused_existing);
        const auto verified = (*opened)->verify(first->reference);
        ASSERT_TRUE(verified);
        EXPECT_EQ(verified->codec, codec);
        EXPECT_EQ(verified->stored_byte_length, first->stored_byte_length);
        const auto range = (*opened)->read_range(first->reference, 8U, 18U);
        ASSERT_TRUE(range);
        EXPECT_EQ(*range, payload.substr(8U, 18U));

        std::istringstream duplicate_input{payload, std::ios::binary};
        const auto duplicate = (*opened)->write_stream("listing", 1U, duplicate_input);
        ASSERT_TRUE(duplicate);
        EXPECT_TRUE(duplicate->reused_existing);
        EXPECT_EQ(duplicate->reference.object_id, first->reference.object_id);
        EXPECT_EQ(duplicate->stored_byte_length, first->stored_byte_length);
        std::error_code cleanup_error;
        std::filesystem::remove_all(root, cleanup_error);
    }
}

/// Verifies a configured low-compression object write exposes its effective bounded Zstandard level to telemetry.
TEST(RuntimeInfrastructureTest, ImmutableObjectStoreReportsConfiguredZstandardLevel) {
    const auto root = temporary_project_path("object-zstd-level-telemetry");
    objects::ObjectStoreOptions options;
    options.codec = objects::ObjectCodec::zstd_frame;
    options.zstd_compression_level = 1;
    auto opened = objects::ObjectStore::open(root, options);
    ASSERT_TRUE(opened);

    telemetry::SpanCaptureScope captured_spans;
    std::istringstream input{"bounded zstd telemetry test", std::ios::binary};
    const auto written = (*opened)->write_stream("migration", 1U, input);
    ASSERT_TRUE(written);

    const auto write_span = std::ranges::find_if(captured_spans.spans(), [](const auto& span) {
        return span.name == "storage.object_store.write_stream";
    });
    ASSERT_NE(write_span, captured_spans.spans().end());
    const auto compression_level = std::ranges::find_if(write_span->attributes, [](const auto& attribute) {
        return attribute.key == "recode.storage.object.zstd_compression_level";
    });
    ASSERT_NE(compression_level, write_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(compression_level->value));
    EXPECT_EQ(std::get<std::int64_t>(compression_level->value), 1);

    std::error_code cleanup_error;
    std::filesystem::remove_all(root, cleanup_error);
    EXPECT_FALSE(cleanup_error);
}

/// Verifies the pack reader rejects a superseded major format immediately with primary-input recreation guidance.
TEST(RuntimeInfrastructureTest, ImmutableObjectStoreRejectsUnsupportedPackVersion) {
    const auto root = temporary_project_path("object-unsupported-pack-version");
    auto opened = objects::ObjectStore::open(root);
    ASSERT_TRUE(opened);
    const std::string payload{"active object payload"};
    std::istringstream source{payload, std::ios::binary};
    const auto written = (*opened)->write_stream("test", 1U, source);
    ASSERT_TRUE(written);
    const auto digest = written->reference.object_id.value();
    const auto pack_path = root / "test" / "v1" / digest.substr(0U, 2U) / digest.substr(2U, 2U) /
                           (digest + ".objpack");
    {
        std::fstream pack{pack_path, std::ios::binary | std::ios::in | std::ios::out};
        ASSERT_TRUE(pack);
        // The major version begins immediately after the eight-byte REOBJPK1 magic and uses little-endian encoding.
        pack.seekp(8, std::ios::beg);
        pack.put(static_cast<char>(2U));
        pack.put(static_cast<char>(0U));
        pack.close();
        ASSERT_TRUE(pack);
    }

    const auto rejected = (*opened)->verify(written->reference);
    ASSERT_FALSE(rejected);
    EXPECT_EQ(rejected.error().code, core::DiagnosticCode::unsupported);
    EXPECT_NE(rejected.error().remediation.find("primary inputs"), std::string::npos);
    std::error_code error;
    std::filesystem::remove_all(root, error);
    EXPECT_FALSE(error);
}

/// Confirms missing references are reported distinctly from present objects and that a valid empty object is supported.
TEST(RuntimeInfrastructureTest, ImmutableObjectStoreDistinguishesMissingAndEmptyObjects) {
    const auto root = temporary_project_path("object-missing-empty");
    const auto opened = objects::ObjectStore::open(root);
    ASSERT_TRUE(opened);
    const objects::ObjectReference missing{objects::ObjectId{std::string(64U, 'a')}, "artifact", 1U, 7U};
    const auto absent = (*opened)->exists(missing);
    ASSERT_TRUE(absent);
    EXPECT_FALSE(*absent);
    EXPECT_FALSE((*opened)->verify(missing));

    std::istringstream empty_input{std::string{}, std::ios::binary};
    const auto empty = (*opened)->write_stream("artifact", 1U, empty_input);
    ASSERT_TRUE(empty);
    EXPECT_EQ(empty->reference.object_id.value(), core::sha256_digest_hex(std::string_view{}));
    EXPECT_EQ(empty->reference.byte_length, 0U);
    EXPECT_EQ(empty->segment_count, 0U);
    const auto zero_range = (*opened)->read_range(empty->reference, 0U, 0U);
    ASSERT_TRUE(zero_range);
    EXPECT_TRUE(zero_range->empty());
    const auto present = (*opened)->exists(empty->reference);
    ASSERT_TRUE(present);
    EXPECT_TRUE(*present);
}

/// Confirms the catalog collector has a safe low-level operation for one exact DFG pack and that stale
/// parsed/verified cache entries are not allowed to make a physically deleted object appear readable afterward.
TEST(RuntimeInfrastructureTest, ImmutableObjectStoreReclaimsOnlyAnalysisOwnedPacksAndInvalidatesCaches) {
    const auto root = temporary_project_path("object-analysis-gc");
    auto opened = objects::ObjectStore::open(root);
    ASSERT_TRUE(opened);
    const std::string payload{"durable low-pcode graph body"};
    std::istringstream input{payload, std::ios::binary};
    const auto written = (*opened)->write_stream("global-dfg-function-body", 1U, input);
    ASSERT_TRUE(written);

    const auto cached = (*opened)->read_range(written->reference, 0U, payload.size());
    ASSERT_TRUE(cached);
    EXPECT_EQ(*cached, payload);
    ASSERT_TRUE(std::filesystem::exists(test_object_path(root, written->reference)));

    std::vector<telemetry::CapturedSpanRecord> spans;
    core::Result<bool> erased = false;
    {
        telemetry::SpanCaptureScope capture;
        erased = (*opened)->erase_reclaimed_analysis_object(written->reference);
        spans = capture.spans();
    }
    ASSERT_TRUE(erased) << (erased ? "" : erased.error().message);
    EXPECT_TRUE(*erased);
    EXPECT_FALSE(std::filesystem::exists(test_object_path(root, written->reference)));
    const auto absent = (*opened)->exists(written->reference);
    ASSERT_TRUE(absent);
    EXPECT_FALSE(*absent);
    const auto unreadable = (*opened)->read_range(written->reference, 0U, payload.size());
    ASSERT_FALSE(unreadable);
    EXPECT_FALSE(unreadable.error().message.empty());

    const auto removal_span = std::ranges::find_if(spans, [](const auto& span) {
        return span.name == "storage.object_store.erase_reclaimed_analysis_object";
    });
    ASSERT_NE(removal_span, spans.end());
    EXPECT_TRUE(std::ranges::any_of(removal_span->attributes, [](const auto& attribute) {
        return attribute.key == "recode.storage.object.pack_removed" &&
               std::holds_alternative<bool>(attribute.value) && std::get<bool>(attribute.value);
    }));

    const auto repeated = (*opened)->erase_reclaimed_analysis_object(written->reference);
    ASSERT_TRUE(repeated);
    EXPECT_FALSE(*repeated);
    const objects::ObjectReference project_input{written->reference.object_id, "project-memory", 1U,
                                                 written->reference.byte_length};
    const auto protected_namespace = (*opened)->erase_reclaimed_analysis_object(project_input);
    ASSERT_FALSE(protected_namespace);
    EXPECT_EQ(protected_namespace.error().code, core::DiagnosticCode::invalid_argument);

    std::istringstream page_input{"bounded viewer page", std::ios::binary};
    const auto page = (*opened)->write_stream("global-dfg-graph-page", 1U, page_input);
    ASSERT_TRUE(page);
    const auto page_removed = (*opened)->erase_reclaimed_analysis_object(page->reference);
    ASSERT_TRUE(page_removed);
    EXPECT_TRUE(*page_removed);
    EXPECT_FALSE(std::filesystem::exists(test_object_path(root, page->reference)));

    std::error_code cleanup_error;
    std::filesystem::remove_all(root, cleanup_error);
    EXPECT_FALSE(cleanup_error);
}

/// Forces a partial multi-segment write to fail and ensures the address is never published from the staging prefix.
TEST(RuntimeInfrastructureTest, ImmutableObjectStoreRemovesPartiallyWrittenObjectBeforePublication) {
    const auto root = temporary_project_path("object-partial-write");
    bool armed = true;
    objects::ObjectStoreOptions options;
    options.segment_size_bytes = objects::minimum_object_segment_bytes;
    auto opened = objects::ObjectStore::open(root, options, [&](objects::ObjectStoreFaultPoint point) {
        if (armed && point == objects::ObjectStoreFaultPoint::after_segment_written) {
            armed = false;
            return true;
        }
        return false;
    });
    ASSERT_TRUE(opened);
    const std::string payload(objects::minimum_object_segment_bytes * 2U, 'P');
    std::istringstream input{payload, std::ios::binary};
    const auto failed = (*opened)->write_stream("listing", 1U, input);
    ASSERT_FALSE(failed);
    EXPECT_EQ(failed.error().code, core::DiagnosticCode::io_failure);
    EXPECT_FALSE(armed);
    const objects::ObjectReference expected{objects::ObjectId{core::sha256_digest_hex(payload)}, "listing", 1U,
                                            payload.size()};
    const auto absent = (*opened)->exists(expected);
    ASSERT_TRUE(absent);
    EXPECT_FALSE(*absent);
    std::error_code cleanup_error;
    const auto stage = root / ".staging";
    if (std::filesystem::exists(stage, cleanup_error))
        EXPECT_EQ(std::filesystem::directory_iterator(stage), std::filesystem::directory_iterator{});
}

/// Streams an eight-megabyte source through fixed buffers and reads a range crossing an independent segment boundary.
TEST(RuntimeInfrastructureTest, ImmutableObjectStoreStreamsLargeObjectsAndServesCrossSegmentRanges) {
    const auto root = temporary_project_path("object-streamed-large");
    const auto source_path = root / "source.bin";
    std::error_code directory_error;
    std::filesystem::create_directories(root, directory_error);
    ASSERT_FALSE(directory_error);
    constexpr std::uint64_t object_size{8ULL * 1024ULL * 1024ULL};
    constexpr std::size_t source_buffer_size{64U * 1024U};
    std::vector<char> source_buffer(source_buffer_size);
    {
        std::ofstream source(source_path, std::ios::binary | std::ios::trunc);
        ASSERT_TRUE(source);
        for (std::uint64_t offset = 0U; offset < object_size; offset += source_buffer_size) {
            for (std::size_t index = 0U; index < source_buffer.size(); ++index)
                source_buffer[index] = object_pattern_byte(offset + index);
            source.write(source_buffer.data(), static_cast<std::streamsize>(source_buffer.size()));
            ASSERT_TRUE(source);
        }
    }
    objects::ObjectStoreOptions options;
    options.segment_size_bytes = source_buffer_size;
    auto opened = objects::ObjectStore::open(root / "objects", options);
    ASSERT_TRUE(opened);
    std::ifstream source(source_path, std::ios::binary);
    ASSERT_TRUE(source);
    const auto written = (*opened)->write_stream("binary", 3U, source);
    ASSERT_TRUE(written);
    EXPECT_EQ(written->reference.byte_length, object_size);
    EXPECT_EQ(written->segment_count, object_size / source_buffer_size);
    ASSERT_TRUE((*opened)->verify(written->reference));

    constexpr std::uint64_t range_offset{source_buffer_size - 19U};
    constexpr std::uint64_t range_length{47U};
    const auto range = (*opened)->read_range(written->reference, range_offset, range_length);
    ASSERT_TRUE(range);
    ASSERT_EQ(range->size(), range_length);
    for (std::uint64_t index = 0U; index < range_length; ++index)
        EXPECT_EQ((*range)[static_cast<std::size_t>(index)], object_pattern_byte(range_offset + index));
    const auto full_range = (*opened)->read_range(written->reference, 0U, object_size);
    ASSERT_TRUE(full_range);
    EXPECT_EQ(full_range->size(), object_size);
    std::error_code cleanup_error;
    std::filesystem::remove_all(root, cleanup_error);
}

/// Reuses independently CRC-verified pack segments across repeated small reads without retaining the full object.
TEST(RuntimeInfrastructureTest, ImmutableObjectStoreCachesVerifiedSegmentsForPartialReads) {
    const auto root = temporary_project_path("object-verified-segment-cache");
    objects::ObjectStoreOptions options;
    options.codec = objects::ObjectCodec::zstd_frame;
    options.segment_size_bytes = 64U * 1024U;
    auto opened = objects::ObjectStore::open(root, options);
    ASSERT_TRUE(opened);
    constexpr std::uint64_t object_size{2ULL * 1024ULL * 1024ULL};
    std::string payload(static_cast<std::size_t>(object_size), '\0');
    for (std::uint64_t offset{}; offset < object_size; ++offset)
        payload[static_cast<std::size_t>(offset)] = object_pattern_byte(offset);
    std::istringstream input{payload, std::ios::binary};
    const auto written = (*opened)->write_stream("project-memory", 1U, input);
    ASSERT_TRUE(written);
    ASSERT_EQ(written->segment_count, 32U);

    const auto read_and_capture = [&](std::uint64_t offset, std::uint64_t length) {
        telemetry::SpanCaptureScope captured_spans{"storage.object_store.read_range"};
        const auto bytes = (*opened)->read_range(written->reference, offset, length);
        EXPECT_TRUE(bytes);
        const auto found = std::ranges::find_if(captured_spans.spans(), [](const auto& span) {
            return span.name == "storage.object_store.read_range";
        });
        EXPECT_NE(found, captured_spans.spans().end());
        if (!bytes || found == captured_spans.spans().end())
            return std::pair{std::string{}, std::int64_t{-1}};
        const auto hit_count = std::ranges::find_if(found->attributes, [](const auto& attribute) {
            return attribute.key == "recode.storage.object.segment_cache.hit_count";
        });
        EXPECT_NE(hit_count, found->attributes.end());
        if (hit_count == found->attributes.end() || !std::holds_alternative<std::int64_t>(hit_count->value))
            return std::pair{*bytes, std::int64_t{-1}};
        return std::pair{*bytes, std::get<std::int64_t>(hit_count->value)};
    };

    constexpr std::uint64_t range_offset{3ULL * 64ULL * 1024ULL + 29ULL};
    const auto first = read_and_capture(range_offset, 16U);
    EXPECT_EQ(first.first, payload.substr(static_cast<std::size_t>(range_offset), 16U));
    EXPECT_EQ(first.second, 0);
    const auto second = read_and_capture(range_offset + 8U, 16U);
    EXPECT_EQ(second.first, payload.substr(static_cast<std::size_t>(range_offset + 8U), 16U));
    EXPECT_EQ(second.second, 1);

    std::error_code cleanup_error;
    std::filesystem::remove_all(root, cleanup_error);
    EXPECT_FALSE(cleanup_error);
}

/// Reuses only complete digest-verified objects while charging retained plaintext to the shared listing cache.
TEST(RuntimeInfrastructureTest, ImmutableObjectStoreCachesVerifiedFullReadsWithinTheSharedBudget) {
    const auto root = temporary_project_path("object-verified-read-cache");
    objects::ObjectStoreOptions options;
    options.segment_size_bytes = objects::minimum_object_segment_bytes;
    auto opened = objects::ObjectStore::open(root, options);
    ASSERT_TRUE(opened);
    const std::string payload(objects::minimum_object_segment_bytes, 'V');
    std::istringstream input{payload, std::ios::binary};
    const auto written = (*opened)->write_stream("listing", 1U, input);
    ASSERT_TRUE(written);

    const auto budget = storage::shared_runtime_cache_budget();
    const auto listing_category = static_cast<std::size_t>(storage::CacheCategory::listing_chunks);
    const auto before = budget->snapshot().by_category[listing_category].resident_bytes;
    const auto first = (*opened)->read_range(written->reference, 0U, written->reference.byte_length);
    ASSERT_TRUE(first);
    EXPECT_EQ(*first, payload);
    const auto after_admission = budget->snapshot().by_category[listing_category].resident_bytes;
    ASSERT_GE(after_admission, before);
    EXPECT_GE(after_admission - before, payload.size());

    const auto second = (*opened)->read_range(written->reference, 5U, 37U);
    ASSERT_TRUE(second);
    EXPECT_EQ(*second, payload.substr(5U, 37U));
    EXPECT_EQ(budget->snapshot().by_category[listing_category].resident_bytes, after_admission)
        << "A cached range must share the existing verified-object lease instead of admitting another copy";

    const auto path = test_object_path(root, written->reference);
    std::error_code time_error;
    const auto original_write_time = std::filesystem::last_write_time(path, time_error);
    ASSERT_FALSE(time_error);
    {
        std::fstream object(path, std::ios::binary | std::ios::in | std::ios::out);
        ASSERT_TRUE(object);
        object.seekg(static_cast<std::streamoff>(88U + written->reference.object_namespace.size()));
        char value{};
        object.read(&value, 1U);
        ASSERT_EQ(object.gcount(), 1);
        value = static_cast<char>(value ^ 0x01);
        object.seekp(static_cast<std::streamoff>(88U + written->reference.object_namespace.size()));
        object.write(&value, 1U);
        ASSERT_TRUE(object);
    }
    std::filesystem::last_write_time(path, original_write_time + std::chrono::seconds{2}, time_error);
    ASSERT_FALSE(time_error);
    const auto corrupted = (*opened)->read_range(written->reference, 0U, written->reference.byte_length);
    EXPECT_FALSE(corrupted) << "A changed immutable pack must invalidate cached bytes and recheck its segment CRC";
    std::error_code cleanup_error;
    std::filesystem::remove_all(root, cleanup_error);
    EXPECT_FALSE(cleanup_error);
}

/// Corrupts one raw segment and verifies CRC checking catches damage before returning that range to a caller.
TEST(RuntimeInfrastructureTest, ImmutableObjectStoreRejectsWrongSegmentChecksum) {
    const auto root = temporary_project_path("object-wrong-crc");
    auto opened = objects::ObjectStore::open(root);
    ASSERT_TRUE(opened);
    const std::string payload("object-content\0with-binary", 27U);
    std::istringstream input{payload, std::ios::binary};
    const auto written = (*opened)->write_stream("artifact", 2U, input);
    ASSERT_TRUE(written);
    const auto path = test_object_path(root, written->reference);
    {
        std::fstream file(path, std::ios::binary | std::ios::in | std::ios::out);
        ASSERT_TRUE(file);
        file.seekg(static_cast<std::streamoff>(88U + written->reference.object_namespace.size()));
        char value{};
        file.read(&value, 1);
        ASSERT_EQ(file.gcount(), 1);
        value = static_cast<char>(value ^ 0x01);
        file.seekp(static_cast<std::streamoff>(88U + written->reference.object_namespace.size()));
        file.write(&value, 1);
        ASSERT_TRUE(file);
    }
    const auto still_present = (*opened)->exists(written->reference);
    ASSERT_TRUE(still_present);
    EXPECT_TRUE(*still_present);
    EXPECT_FALSE((*opened)->read_range(written->reference, 0U, written->reference.byte_length));
    EXPECT_FALSE((*opened)->verify(written->reference));
}

/// Checks schema and decode-length mismatches before the bounded decoder allocates compressed output buffers.
TEST(RuntimeInfrastructureTest, ImmutableObjectStoreRejectsSchemaMismatchAndOversizedCompressedObjects) {
    const auto root = temporary_project_path("object-bounds");
    objects::ObjectStoreOptions writer_options;
    writer_options.codec = objects::ObjectCodec::zstd_frame;
    writer_options.segment_size_bytes = 64U * 1024U;
    writer_options.maximum_object_bytes = 2U * 1024U * 1024U;
    auto writer = objects::ObjectStore::open(root, writer_options);
    ASSERT_TRUE(writer);
    const std::string repetitive(1024U * 1024U, '\0');
    std::istringstream input{repetitive, std::ios::binary};
    const auto written = (*writer)->write_stream("binary", 4U, input);
    ASSERT_TRUE(written);
    EXPECT_LT(written->stored_byte_length, repetitive.size());

    auto wrong_schema = written->reference;
    ++wrong_schema.schema_version;
    // Copy the valid old-version pack to the requested version path so validation reaches the header compatibility check.
    const auto incompatible_path = test_object_path(root, wrong_schema);
    std::error_code directory_error;
    std::filesystem::create_directories(incompatible_path.parent_path(), directory_error);
    ASSERT_FALSE(directory_error);
    std::error_code copy_error;
    std::filesystem::copy_file(test_object_path(root, written->reference), incompatible_path, copy_error);
    ASSERT_FALSE(copy_error);
    const auto schema_result = (*writer)->verify(wrong_schema);
    ASSERT_FALSE(schema_result);
    EXPECT_EQ(schema_result.error().code, core::DiagnosticCode::resource_mismatch);

    objects::ObjectStoreOptions limited_options = writer_options;
    limited_options.maximum_object_bytes = 64U * 1024U;
    auto limited = objects::ObjectStore::open(root, limited_options);
    ASSERT_TRUE(limited);
    const auto oversized = (*limited)->verify(written->reference);
    ASSERT_FALSE(oversized);
    EXPECT_EQ(oversized.error().code, core::DiagnosticCode::event_corrupt);
    auto forged = written->reference;
    forged.byte_length = std::numeric_limits<std::uint64_t>::max();
    EXPECT_FALSE((*limited)->verify(forged));
}

/// Races separate store owners publishing one digest and verifies exactly one complete immutable pack remains.
TEST(RuntimeInfrastructureTest, ImmutableObjectStoreConcurrentSameDigestPublicationIsIdempotent) {
    const auto root = temporary_project_path("object-concurrent-publication");
    auto first_store = objects::ObjectStore::open(root);
    auto second_store = objects::ObjectStore::open(root);
    ASSERT_TRUE(first_store);
    ASSERT_TRUE(second_store);
    const std::string payload(2U * 1024U * 1024U, 'C');
    // Each asynchronous writer owns an independent input stream and ObjectStore handle, like separate project services.
    const auto write = [&payload](const std::shared_ptr<objects::ObjectStore>& store) {
        std::istringstream source{payload, std::ios::binary};
        return store->write_stream("analysis", 5U, source);
    };
    auto first_future = std::async(std::launch::async, write, *first_store);
    auto second_future = std::async(std::launch::async, write, *second_store);
    const auto first = first_future.get();
    const auto second = second_future.get();
    ASSERT_TRUE(first);
    ASSERT_TRUE(second);
    EXPECT_EQ(first->reference.object_id, second->reference.object_id);
    EXPECT_NE(first->reused_existing, second->reused_existing);
    ASSERT_TRUE((*first_store)->verify(first->reference));
}

/// Confirms T05 leaves the legacy event-blob filename and raw payload reader intact for existing projects.
TEST(RuntimeInfrastructureTest, GeneralObjectStoreDoesNotChangeLegacyEventBlobReads) {
    const auto root = temporary_project_path("legacy-event-blob-compatibility");
    const auto legacy = storage::RetainedBlobStore::open(root / "event-blobs");
    ASSERT_TRUE(legacy);
    const std::string payload("legacy\0event-payload", 20U);
    const auto reference = (*legacy)->put(payload);
    ASSERT_TRUE(reference);
    const auto read_back = (*legacy)->read(*reference);
    ASSERT_TRUE(read_back);
    EXPECT_EQ(*read_back, payload);
    const auto old_path = (*legacy)->blob_path(*reference);
    ASSERT_TRUE(std::filesystem::exists(old_path));
    std::ifstream file(old_path, std::ios::binary);
    ASSERT_TRUE(file);
    EXPECT_EQ(file.peek(), 'l');
}

} // namespace
} // namespace recode::runtime::tests
