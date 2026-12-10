// Module purpose: This module streams large domain objects into immutable, checksummed, content-addressed packs.
// It owns format validation, bounded independent segment compression, atomic publication, range reads, and full
// integrity verification while leaving retained event payload objects under RetainedBlobStore unchanged.
module;

#include <lz4.h>
#include <openssl/evp.h>
#include <zlib.h>
#include <zstd.h>

export module recode.runtime.storage.objects.store;

import std;
import recode.core;
import recode.observability.telemetry;
import recode.runtime.storage.cache_budget;
import recode.runtime.storage.objects.identity;
import recode.runtime.storage.format_versions;

export namespace recode::runtime::storage::objects {

namespace core = recode::core;
namespace cache = recode::runtime::storage;
namespace telemetry = recode::observability::telemetry;
namespace format_versions = recode::runtime::storage::format_versions;

/// Selects the independently decodable codec recorded in each immutable object pack.
enum class ObjectCodec : std::uint8_t {
    raw = 0U,       ///< Stores each canonical plaintext segment without compression.
    lz4_block = 1U, ///< Stores each segment as a bounded LZ4 block with size metadata in the pack index.
    zstd_frame = 2U,///< Stores each segment as an independently decodable Zstandard frame.
};

/// Names deterministic failures during staging and publication of one immutable object.
enum class ObjectStoreFaultPoint : std::uint8_t {
    after_temp_created,       ///< The staging file exists but no object segment has been written.
    after_segment_written,    ///< A complete encoded segment and its in-memory index entry are staged.
    no_space_during_segment_write, ///< Simulates ENOSPC while a segment is appended to the staging pack.
    after_index_written,      ///< All segment bytes and the index have been appended to the staging file.
    after_temp_flush,         ///< The final header has been written and the staging stream has been flushed.
    after_integrity_verified, ///< The completed staging file passed full CRC and SHA-256 verification.
    before_atomic_rename,     ///< Validation succeeded and the final content-addressed name is not yet visible.
    after_atomic_rename,      ///< The immutable name is visible; an injected failure leaves a safe orphan.
};

/// Test callback that injects one deterministic failure at an object publication boundary.
using ObjectStoreFaultInjector = std::function<bool(ObjectStoreFaultPoint)>;

/// Holds the physical lookup key and verified logical size without incorporating an artifact's semantic identity.
struct ObjectReference final {
    /// Content SHA-256 identity of the canonical uncompressed bytes.
    ObjectId object_id;
    /// Validated, bounded namespace that separates format families without changing content identity.
    std::string object_namespace;
    /// Positive namespace schema version carried in the object header.
    std::uint32_t schema_version{};
    /// Verified canonical plaintext length in bytes; zero is valid for a general-purpose object.
    std::uint64_t byte_length{};
};

/// Configures bounded writer and reader resources while keeping the raw codec as the safe compatibility baseline.
struct ObjectStoreOptions final {
    /// Codec selected for newly written objects; existing objects always use the codec recorded in their header.
    ObjectCodec codec{ObjectCodec::raw};
    /// Maximum plaintext bytes per independently compressed segment; values are validated against supported codecs.
    std::uint32_t segment_size_bytes{1024U * 1024U};
    /// Maximum accepted canonical object length, limiting both writes and untrusted decompression metadata.
    std::uint64_t maximum_object_bytes{4ULL * 1024ULL * 1024ULL * 1024ULL};
    /// Maximum contiguous result materialized by one range request; callers page larger reads.
    std::uint64_t maximum_read_range_bytes{64ULL * 1024ULL * 1024ULL};
    /// Zstandard level for new frames; ignored by raw and LZ4 codecs.
    int zstd_compression_level{3};
};

/// Describes a verified object file without loading its complete uncompressed contents.
struct ObjectMetadata final {
    /// Content address and namespace/version identity matched against the verified file header.
    ObjectReference reference;
    /// Codec identifier selected when this immutable pack was first published.
    ObjectCodec codec{ObjectCodec::raw};
    /// Maximum plaintext length of any independent segment in this object.
    std::uint32_t segment_size_bytes{};
    /// Number of independently checksummed segments in the object; zero is valid for an empty object.
    std::uint64_t segment_count{};
    /// Full on-disk pack size, including the header, segment index, and checksums.
    std::uint64_t stored_byte_length{};
};

/// Reports the immutable object reference and whether this call published bytes or reused a verified object.
struct ObjectWriteResult final {
    /// Identity and namespace contract callers may store beside a separate `ArtifactId` or scope identity.
    ObjectReference reference;
    /// Codec actually stored; a deduplicated object retains the codec chosen by its original publication.
    ObjectCodec codec{ObjectCodec::raw};
    /// Number of independently checksummed segments in the published or reused pack.
    std::uint64_t segment_count{};
    /// Current immutable file size, including pack metadata.
    std::uint64_t stored_byte_length{};
    /// True when identical namespace/version/content was already published and verified.
    bool reused_existing{};
};

/// Bounds configurable object format components before file offsets or allocations are derived from them.
inline constexpr std::uint32_t minimum_object_segment_bytes{4U * 1024U};
/// Maximum per-segment plaintext buffer so codec calls remain bounded and fit their signed-size APIs.
inline constexpr std::uint32_t maximum_object_segment_bytes{16U * 1024U * 1024U};
/// Maximum namespace bytes accepted by the versioned object header and filesystem path layout.
inline constexpr std::size_t maximum_object_namespace_bytes{64U};
/// Maximum index entries accepted from an object file, bounding index allocation to 32 MiB.
inline constexpr std::uint64_t maximum_object_segment_count{1ULL << 20U};
/// Caps one materialized range independently of a caller's total object-size allowance.
inline constexpr std::uint64_t maximum_object_read_range_bytes{256ULL * 1024ULL * 1024ULL};

namespace detail {

/// Presents an immutable byte view as a synchronous input stream without copying the complete object.
class SpanInputBuffer final : public std::streambuf {
public:
    explicit SpanInputBuffer(std::span<const std::uint8_t> bytes) {
        auto* begin = reinterpret_cast<char*>(const_cast<std::uint8_t*>(bytes.data()));
        setg(begin, begin, begin + bytes.size());
    }
};

/// Holds one segment's explicit offsets and integrity metadata; no raw C++ structure is serialized to disk.
struct SegmentIndexEntry final {
    /// Offset of the canonical plaintext segment inside the complete object.
    std::uint64_t plain_offset{};
    /// Offset of the encoded segment inside the immutable pack file.
    std::uint64_t file_offset{};
    /// Exact encoded segment byte count, bounded by the selected codec's compression limit.
    std::uint32_t encoded_length{};
    /// Exact decoded segment byte count, bounded by the pack's configured segment size.
    std::uint32_t plain_length{};
    /// CRC-32 of the canonical plaintext segment for fast local corruption detection.
    std::uint32_t plain_crc32{};
};

/// Holds the parsed fixed metadata after the header checksum and all declared bounds have been checked.
struct ParsedHeader final {
    /// Namespace and schema version associated with the object's domain format.
    ObjectReference reference;
    /// Compression algorithm and its stable pack-level codec revision.
    ObjectCodec codec{ObjectCodec::raw};
    /// Codec format revision; each current codec uses revision one.
    std::uint8_t codec_version{};
    /// Maximum uncompressed segment size declared by the writer.
    std::uint32_t segment_size_bytes{};
    /// Number of index entries expected at the end of the pack.
    std::uint64_t segment_count{};
    /// Byte offset where the serialized segment index begins.
    std::uint64_t index_offset{};
    /// Exact serialized header length, including the final header CRC.
    std::uint32_t header_size_bytes{};
};

/// Owns parsed metadata and a bounded index for one already structurally validated object file.
struct ParsedObjectFile final {
    /// Header values that matched the caller's object reference and the active storage limits.
    ParsedHeader header;
    /// Segment positions loaded only after validating their CRC and monotonic ranges.
    std::vector<SegmentIndexEntry> segments;
    /// Physical size confirmed against the index footer and end-of-file boundary.
    std::uint64_t stored_byte_length{};
};

/// Appends a fixed-width unsigned integer in the format's explicit little-endian byte order.
/// @tparam Integer Unsigned integer type whose width is part of the object format.
/// @param output Byte vector receiving the serialized value.
/// @param value Value to serialize without relying on host endianness or structure layout.
template <typename Integer>
void append_little_endian(std::vector<std::byte>& output, Integer value) {
    static_assert(std::is_unsigned_v<Integer>);
    for (std::size_t index = 0U; index < sizeof(Integer); ++index)
        output.push_back(static_cast<std::byte>((value >> (index * 8U)) & static_cast<Integer>(0xffU)));
}

/// Reads a fixed-width unsigned integer from a bounded byte span in little-endian order.
/// @tparam Integer Unsigned integer type whose width is part of the object format.
/// @param input Complete bounded byte span containing the serialized value.
/// @param offset In/out cursor advanced only after a complete integer is available.
/// @param value Destination for the decoded integer.
/// @return True when all bytes were available and the cursor advanced successfully.
template <typename Integer>
[[nodiscard]] bool read_little_endian(std::span<const std::byte> input, std::size_t& offset, Integer& value) {
    static_assert(std::is_unsigned_v<Integer>);
    if (offset > input.size() || sizeof(Integer) > input.size() - offset)
        return false;
    value = 0U;
    for (std::size_t index = 0U; index < sizeof(Integer); ++index)
        value |= static_cast<Integer>(std::to_integer<unsigned char>(input[offset + index])) << (index * 8U);
    offset += sizeof(Integer);
    return true;
}

/// Writes a complete byte span and reports short writes instead of publishing a partial pack.
/// @param output Open binary stream receiving bytes.
/// @param bytes Exact bytes to write.
/// @return Success or an I/O diagnostic when the stream accepted only a prefix.
[[nodiscard]] core::Result<void> write_exact(std::ostream& output, std::span<const std::byte> bytes) {
    if (!bytes.empty())
        output.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    if (!output)
        return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                 "Unable to write an immutable object pack segment"));
    return {};
}

/// Reads a complete byte span and reports truncation before any decoded metadata is trusted.
/// @param input Open binary stream supplying bytes.
/// @param bytes Destination span whose capacity is a previously validated bounded length.
/// @return Success or a corruption diagnostic when the file ended before the requested bytes.
[[nodiscard]] core::Result<void> read_exact(std::istream& input, std::span<std::byte> bytes) {
    if (bytes.empty())
        return {};
    input.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    if (input.gcount() != static_cast<std::streamsize>(bytes.size()))
        return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "An immutable object pack is truncated"));
    return {};
}

/// Computes zlib CRC-32 over one already bounded byte span.
/// @param bytes Canonical header, index, or plaintext segment bytes.
/// @return Stable unsigned CRC-32 value for the exact supplied bytes.
[[nodiscard]] std::uint32_t crc32_bytes(std::span<const std::byte> bytes) noexcept {
    const auto checksum = crc32(0L, reinterpret_cast<const Bytef*>(bytes.data()), static_cast<uInt>(bytes.size()));
    return static_cast<std::uint32_t>(checksum);
}

/// Converts a raw SHA-256 digest to the portable lowercase hex spelling used by object IDs.
/// @param digest Exact 32-byte SHA-256 result.
/// @return Canonical 64-character lowercase hexadecimal content identity.
[[nodiscard]] std::string digest_hex(std::span<const unsigned char, 32U> digest) {
    constexpr std::string_view digits{"0123456789abcdef"};
    std::string result;
    result.reserve(64U);
    for (const auto value : digest) {
        result.push_back(digits[(value >> 4U) & 0x0fU]);
        result.push_back(digits[value & 0x0fU]);
    }
    return result;
}

/// Parses one canonical lowercase hexadecimal ObjectId into the 32 bytes stored in its pack header.
/// @param object_id Strongly typed SHA-256 identity to validate and decode.
/// @return Exact digest bytes, or an invalid-argument diagnostic for a malformed identity.
[[nodiscard]] core::Result<std::array<unsigned char, 32U>> digest_bytes(const ObjectId& object_id) {
    const auto& text = object_id.value();
    if (text.size() != 64U || !std::ranges::all_of(text, [](char character) {
            return (character >= '0' && character <= '9') || (character >= 'a' && character <= 'f');
        }))
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "ObjectId must contain 64 lowercase SHA-256 hexadecimal digits"));
    const auto nibble = [](char character) -> unsigned char {
        return static_cast<unsigned char>(character <= '9' ? character - '0' : character - 'a' + 10);
    };
    std::array<unsigned char, 32U> digest{};
    for (std::size_t index = 0U; index < digest.size(); ++index)
        digest[index] = static_cast<unsigned char>((nibble(text[index * 2U]) << 4U) | nibble(text[index * 2U + 1U]));
    return digest;
}

/// Validates the namespace vocabulary before it is serialized or used as a filesystem path component.
/// @param value Namespace supplied by a domain-object caller.
/// @return True when the namespace is bounded and contains only stable lowercase path-safe characters.
[[nodiscard]] bool valid_namespace(std::string_view value) noexcept {
    return !value.empty() && value.size() <= maximum_object_namespace_bytes && value != "." && value != ".." &&
           std::ranges::all_of(value, [](char character) {
               return (character >= 'a' && character <= 'z') || (character >= '0' && character <= '9') ||
                      character == '-' || character == '_' || character == '.';
           });
}

/// Returns a bounded telemetry spelling for a codec value without exposing object identity or storage paths.
/// @param codec Codec selected by a store option or read from a validated object header.
/// @return Stable low-cardinality codec name, or `unknown` for an invalid enum value.
[[nodiscard]] std::string_view codec_name(ObjectCodec codec) noexcept {
    switch (codec) {
        case ObjectCodec::raw:
            return "raw";
        case ObjectCodec::lz4_block:
            return "lz4_block";
        case ObjectCodec::zstd_frame:
            return "zstd_frame";
    }
    return "unknown";
}

/// Maps a serialized codec discriminator to the implemented stable algorithm enumeration.
/// @param value One byte read from a checksum-verified pack header.
/// @return Supported codec, or unsupported-format diagnostic for unknown algorithms.
[[nodiscard]] core::Result<ObjectCodec> parse_codec(std::uint8_t value) {
    switch (value) {
        case static_cast<std::uint8_t>(ObjectCodec::raw):
            return ObjectCodec::raw;
        case static_cast<std::uint8_t>(ObjectCodec::lz4_block):
            return ObjectCodec::lz4_block;
        case static_cast<std::uint8_t>(ObjectCodec::zstd_frame):
            return ObjectCodec::zstd_frame;
        default:
            return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                     "The object pack uses an unsupported compression codec"));
    }
}

/// Creates an incremental SHA-256 context for streaming canonical object bytes.
/// @return Initialized OpenSSL digest context or a sanitized cryptographic-provider diagnostic.
[[nodiscard]] core::Result<std::unique_ptr<EVP_MD_CTX, decltype(&EVP_MD_CTX_free)>>
create_sha256_context() {
    std::unique_ptr<EVP_MD_CTX, decltype(&EVP_MD_CTX_free)> context{EVP_MD_CTX_new(), EVP_MD_CTX_free};
    if (!context || EVP_DigestInit_ex(context.get(), EVP_sha256(), nullptr) != 1)
        return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                 "Unable to initialize SHA-256 for an immutable object"));
    return std::move(context);
}

/// Adds one bounded canonical plaintext segment to the object identity digest.
/// @param context Active SHA-256 context created by `create_sha256_context`.
/// @param bytes Exact uncompressed segment bytes, including any zero values.
/// @return Success or a sanitized cryptographic-provider diagnostic.
[[nodiscard]] core::Result<void> update_sha256(EVP_MD_CTX* context, std::span<const std::byte> bytes) {
    if (EVP_DigestUpdate(context, bytes.data(), bytes.size()) != 1)
        return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                 "Unable to update SHA-256 for an immutable object"));
    return {};
}

/// Finalizes a streamed object digest into its strongly typed content address.
/// @param context Active SHA-256 context containing every canonical plaintext segment in order.
/// @return ObjectId or a sanitized cryptographic-provider diagnostic.
[[nodiscard]] core::Result<ObjectId> finish_sha256(EVP_MD_CTX* context) {
    std::array<unsigned char, 32U> digest{};
    unsigned int digest_size{};
    if (EVP_DigestFinal_ex(context, digest.data(), &digest_size) != 1 || digest_size != digest.size())
        return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                 "Unable to finalize SHA-256 for an immutable object"));
    return ObjectId{digest_hex(digest)};
}

/// Returns the maximum encoded block size supported by one selected codec for a bounded plaintext segment.
/// @param codec Validated compression algorithm from the object store options.
/// @param plain_size Maximum segment plaintext length.
/// @return A safe encoded-byte upper bound, or an unsupported/invalid configuration diagnostic.
[[nodiscard]] core::Result<std::size_t> maximum_encoded_size(ObjectCodec codec, std::uint32_t plain_size) {
    switch (codec) {
        case ObjectCodec::raw:
            return static_cast<std::size_t>(plain_size);
        case ObjectCodec::lz4_block: {
            if (plain_size > static_cast<std::uint32_t>(LZ4_MAX_INPUT_SIZE))
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "An object segment exceeds the LZ4 block size limit"));
            const auto bound = LZ4_compressBound(static_cast<int>(plain_size));
            if (bound <= 0)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "LZ4 could not calculate the object segment bound"));
            return static_cast<std::size_t>(bound);
        }
        case ObjectCodec::zstd_frame:
            return ZSTD_compressBound(plain_size);
    }
    return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                             "The object pack codec is not supported"));
}

/// Compresses one bounded segment without changing the canonical bytes used for ObjectId and CRC computation.
/// @param codec Codec selected for the containing immutable pack.
/// @param plain Exact plaintext segment no larger than the configured segment bound.
/// @param zstd_level Validated Zstandard level; ignored by other codecs.
/// @return Encoded bytes, or a bounded codec diagnostic if compression fails.
[[nodiscard]] core::Result<std::vector<std::byte>> compress_segment(ObjectCodec codec,
                                                                    std::span<const std::byte> plain,
                                                                    int zstd_level) {
    const auto capacity = maximum_encoded_size(codec, static_cast<std::uint32_t>(plain.size()));
    if (!capacity)
        return std::unexpected(capacity.error());
    std::vector<std::byte> encoded(*capacity);
    if (codec == ObjectCodec::raw) {
        std::ranges::copy(plain, encoded.begin());
        encoded.resize(plain.size());
        return encoded;
    }
    if (codec == ObjectCodec::lz4_block) {
        const auto written = LZ4_compress_default(reinterpret_cast<const char*>(plain.data()),
                                                  reinterpret_cast<char*>(encoded.data()),
                                                  static_cast<int>(plain.size()), static_cast<int>(encoded.size()));
        if (written <= 0)
            return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                     "LZ4 could not compress an object segment"));
        encoded.resize(static_cast<std::size_t>(written));
        return encoded;
    }
    const auto written = ZSTD_compress(encoded.data(), encoded.size(), plain.data(), plain.size(), zstd_level);
    if (ZSTD_isError(written) != 0)
        return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                 "Zstandard could not compress an object segment"));
    encoded.resize(written);
    return encoded;
}

/// Decompresses one indexed segment into the caller-specified bounded plaintext capacity.
/// @param codec Codec parsed from the object header.
/// @param encoded Exact stored segment bytes whose size came from a validated index entry.
/// @param expected_plain_size Maximum and exact decoded segment size from the checked index.
/// @return Exactly the expected plaintext bytes, or an integrity error when decompression expands beyond its bound.
[[nodiscard]] core::Result<std::vector<std::byte>> decompress_segment(ObjectCodec codec,
                                                                      std::span<const std::byte> encoded,
                                                                      std::uint32_t expected_plain_size) {
    std::vector<std::byte> plain(expected_plain_size);
    if (codec == ObjectCodec::raw) {
        if (encoded.size() != plain.size())
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "A raw object segment has inconsistent encoded and plain sizes"));
        std::ranges::copy(encoded, plain.begin());
        return plain;
    }
    if (codec == ObjectCodec::lz4_block) {
        if (encoded.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()) ||
            plain.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()))
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "An LZ4 object segment exceeds its bounded decoder size"));
        const auto written = LZ4_decompress_safe(reinterpret_cast<const char*>(encoded.data()),
                                                 reinterpret_cast<char*>(plain.data()),
                                                 static_cast<int>(encoded.size()), static_cast<int>(plain.size()));
        if (written < 0 || static_cast<std::size_t>(written) != plain.size())
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "An LZ4 object segment is corrupt or expands beyond its declared bound"));
        return plain;
    }
    const auto written = ZSTD_decompress(plain.data(), plain.size(), encoded.data(), encoded.size());
    if (ZSTD_isError(written) != 0 || written != plain.size())
        return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "A Zstandard object segment is corrupt or expands beyond its declared bound"));
    return plain;
}

} // namespace detail

/// Provides immutable streaming object publication, bounded range access, and integrity verification.
/// The content digest identifies bytes only; callers retain any `core::ArtifactId`, producer, or scope separately.
class ObjectStore final {
public:
    /// Opens or creates the versioned namespace root used by object packs.
    /// @param root Project-local directory for immutable domain objects, separate from retained `event-blobs/`.
    /// @param options Writer codec and bounded segment/object/range limits.
    /// @param fault_injector Optional deterministic failure hook used by storage tests.
    /// @return Shared store owner, or a diagnostic if limits or the storage root are invalid.
    [[nodiscard]] static core::Result<std::shared_ptr<ObjectStore>>
    open(std::filesystem::path root, ObjectStoreOptions options = {}, ObjectStoreFaultInjector fault_injector = {}) {
        if (root.empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "An immutable object-store directory is required"));
        if (options.codec != ObjectCodec::raw && options.codec != ObjectCodec::lz4_block &&
            options.codec != ObjectCodec::zstd_frame)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "The selected immutable-object codec is not supported"));
        if (options.segment_size_bytes < minimum_object_segment_bytes ||
            options.segment_size_bytes > maximum_object_segment_bytes)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Object segment size must be between 4096 bytes and 16777216 bytes"));
        if (options.maximum_object_bytes == 0U || options.maximum_read_range_bytes == 0U ||
            options.maximum_read_range_bytes > maximum_object_read_range_bytes ||
            options.maximum_object_bytes >
                maximum_object_segment_count * static_cast<std::uint64_t>(options.segment_size_bytes))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Object size must fit the bounded segment index and one materialized range cannot exceed 256 MiB"));
        if (options.codec == ObjectCodec::zstd_frame &&
            (options.zstd_compression_level < ZSTD_minCLevel() ||
             options.zstd_compression_level > ZSTD_maxCLevel()))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Zstandard compression level is outside the library-supported range"));
        std::error_code error;
        std::filesystem::create_directories(root, error);
        if (error)
            return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                     "Unable to create the immutable object-store directory",
                                                     "Check project storage permissions and available disk space."));
        return std::shared_ptr<ObjectStore>(
            new ObjectStore(std::move(root), options, std::move(fault_injector)));
    }

    /// Streams canonical plaintext into bounded independently encoded segments and atomically publishes its content address.
    /// @param object_namespace Validated lower-case namespace identifying the domain format.
    /// @param schema_version Positive version of the namespace-specific object payload schema.
    /// @param input Binary source stream; it may be non-seekable and is never retained as a full object in memory.
    /// @return Immutable object identity, actual codec/size metadata, or a staging/integrity/publication diagnostic.
    [[nodiscard]] core::Result<ObjectWriteResult> write_stream(std::string_view object_namespace,
                                                               std::uint32_t schema_version,
                                                               std::istream& input) {
        telemetry::Span span{"storage.object_store.write_stream", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "storage"};
        const auto set_stage = [&span](std::string_view stage) {
            span.attribute("recode.storage.object.failure_stage", stage);
        };
        set_stage("validate_request");
        if (!detail::valid_namespace(object_namespace) || schema_version == 0U) {
            auto error = core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Object namespace must be a bounded lower-case path-safe name and schema version must be positive");
            return std::unexpected(fail(span, "write_stream", "validate_request", std::move(error)));
        }
        span.attribute("recode.storage.object.namespace", object_namespace);
        span.attribute("recode.storage.object.codec", detail::codec_name(options_.codec));
        if (options_.codec == ObjectCodec::zstd_frame)
            span.attribute("recode.storage.object.zstd_compression_level",
                           static_cast<std::int64_t>(options_.zstd_compression_level));

        const auto staging_directory = create_staging_directory();
        if (!staging_directory)
            return std::unexpected(fail(span, "write_stream", "create_staging_directory", staging_directory.error()));
        const auto temporary = *staging_directory / "object.tmp";
        auto write_result = write_staging_file(object_namespace, schema_version, input, temporary, span);
        std::error_code cleanup_error;
        std::filesystem::remove_all(*staging_directory, cleanup_error);
        if (cleanup_error)
            telemetry::log(telemetry::Severity::warning, "storage", "Object staging cleanup did not complete",
                           std::array{telemetry::Field{"recode.storage.object.cleanup_system_error_code",
                                                       static_cast<std::int64_t>(cleanup_error.value())}});
        if (!write_result)
            return std::unexpected(write_result.error());
        span.attribute("recode.storage.object.byte_length",
                       bounded_metric(write_result->reference.byte_length));
        span.attribute("recode.storage.object.segment_count", bounded_metric(write_result->segment_count));
        span.attribute("recode.storage.object.stored_byte_length",
                       bounded_metric(write_result->stored_byte_length));
        span.attribute("recode.storage.object.reused_existing", write_result->reused_existing);
        span.result(write_result->reused_existing ? "reused" : "published");
        telemetry::log(telemetry::Severity::debug, "storage", "Immutable object publication completed",
                       std::array{telemetry::Field{"recode.storage.object.namespace",
                                                   write_result->reference.object_namespace},
                                  telemetry::Field{"recode.storage.object.codec",
                                                   std::string{detail::codec_name(write_result->codec)}},
                                  telemetry::Field{"recode.storage.object.byte_length",
                                                   bounded_metric(write_result->reference.byte_length)},
                                  telemetry::Field{"recode.storage.object.segment_count",
                                                   bounded_metric(write_result->segment_count)},
                                  telemetry::Field{"recode.storage.object.reused_existing",
                                                   write_result->reused_existing}});
        return write_result;
    }

    /// Writes one immutable object directly from a borrowed byte range without a second full-size buffer.
    /// @param object_namespace Validated lower-case namespace identifying the domain format.
    /// @param schema_version Positive version of the namespace-specific object payload schema.
    /// @param bytes Canonical immutable bytes whose lifetime covers this synchronous call.
    /// @return Immutable object identity and storage metadata, or the same bounded write diagnostic as write_stream.
    [[nodiscard]] core::Result<ObjectWriteResult> write_bytes(std::string_view object_namespace,
                                                              std::uint32_t schema_version,
                                                              std::span<const std::uint8_t> bytes) {
        detail::SpanInputBuffer buffer{bytes};
        std::istream input{&buffer};
        return write_stream(object_namespace, schema_version, input);
    }

    /// Reads a bounded plaintext range after validating each touched segment's CRC before returning it.
    /// @param reference Namespace, schema, content identity, and expected full-object length to validate.
    /// @param offset Zero-based byte offset in the canonical uncompressed object.
    /// @param length Requested contiguous byte count, bounded by `maximum_read_range_bytes`.
    /// @return Exact requested plaintext bytes or a missing, corrupt, incompatible, or out-of-range diagnostic.
    [[nodiscard]] core::Result<std::string> read_range(const ObjectReference& reference, std::uint64_t offset,
                                                       std::uint64_t length) const {
        telemetry::Span span{"storage.object_store.read_range", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.storage.object.namespace", reference.object_namespace);
        span.attribute("recode.storage.object.range_length", bounded_metric(length));
        const auto fail_read = [&](std::string_view stage, core::Error error) {
            return std::unexpected(fail(span, "read_range", stage, std::move(error)));
        };
        if (const auto valid = validate_reference(reference); !valid)
            return fail_read("validate_reference", valid.error());
        if (length > options_.maximum_read_range_bytes || offset > reference.byte_length ||
            length > reference.byte_length - offset)
            return fail_read("validate_range", core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Object range exceeds the verified object length or configured read bound"));
        const auto path = object_path(reference);
        if (const auto cached = try_read_cached_object(reference, path, offset, length, span))
            return std::move(*cached);
        bool parsed_metadata_cache_hit{};
        std::error_code write_time_error;
        std::filesystem::file_time_type file_write_time;
        std::shared_ptr<const detail::ParsedObjectFile> parsed;
        if (const auto cached = try_read_cached_parsed_file(reference, path)) {
            parsed_metadata_cache_hit = true;
            parsed = cached->parsed;
            file_write_time = cached->file_write_time;
        } else {
            const auto loaded = parse_file(path, reference);
            if (!loaded)
                return fail_read("read_index", loaded.error());
            parsed = std::make_shared<const detail::ParsedObjectFile>(std::move(*loaded));
            file_write_time = std::filesystem::last_write_time(path, write_time_error);
            if (!write_time_error)
                remember_parsed_file(reference, parsed, parsed->stored_byte_length, file_write_time);
        }
        span.attribute("recode.storage.object.metadata_cache.hit", parsed_metadata_cache_hit);
        std::string output(static_cast<std::size_t>(length), '\0');
        if (length == 0U) {
            span.result("verified_empty_range");
            return output;
        }
        const bool verify_complete_identity = offset == 0U && length == reference.byte_length;
        std::unique_ptr<EVP_MD_CTX, decltype(&EVP_MD_CTX_free)> digest{nullptr, EVP_MD_CTX_free};
        if (verify_complete_identity) {
            auto initialized = detail::create_sha256_context();
            if (!initialized)
                return fail_read("initialize_identity", initialized.error());
            digest = std::move(*initialized);
        }
        const auto range_end = offset + length;
        std::uint64_t segment_cache_hit_count{};
        std::uint64_t segment_cache_miss_count{};
        std::ifstream input;
        bool input_opened{};
        auto entry = std::ranges::lower_bound(parsed->segments, offset, {}, [](const detail::SegmentIndexEntry& item) {
            return item.plain_offset + item.plain_length;
        });
        for (std::size_t segment_index = static_cast<std::size_t>(entry - parsed->segments.begin());
             entry != parsed->segments.end() && entry->plain_offset < range_end; ++entry, ++segment_index) {
            std::optional<std::vector<std::byte>> owned_plain_segment;
            std::shared_ptr<const VerifiedObjectSegmentCacheEntry> cached_segment;
            if (!verify_complete_identity && !write_time_error)
                cached_segment = try_read_cached_segment(reference, segment_index, parsed->stored_byte_length,
                                                         file_write_time);
            if (cached_segment) {
                ++segment_cache_hit_count;
            } else {
                ++segment_cache_miss_count;
                if (!input_opened) {
                    input.open(path, std::ios::binary);
                    if (!input)
                        return fail_read("open_object", missing_object_error());
                    input_opened = true;
                }
                auto plain_segment = read_plain_segment(input, parsed->header, *entry);
                if (!plain_segment)
                    return fail_read("verify_segment", plain_segment.error());
                owned_plain_segment.emplace(std::move(*plain_segment));
                if (!verify_complete_identity && !write_time_error)
                    remember_verified_segment(reference, segment_index, parsed->stored_byte_length, file_write_time,
                                              *owned_plain_segment);
            }
            const auto plain_segment_bytes = cached_segment
                                                ? std::span<const std::byte>{
                                                      reinterpret_cast<const std::byte*>(cached_segment->bytes.data()),
                                                      cached_segment->bytes.size()}
                                                : std::span<const std::byte>{*owned_plain_segment};
            if (verify_complete_identity) {
                if (const auto updated = detail::update_sha256(digest.get(), plain_segment_bytes); !updated)
                    return fail_read("update_identity", updated.error());
            }
            const auto copy_begin = std::max(offset, entry->plain_offset) - entry->plain_offset;
            const auto copy_end = std::min(range_end, entry->plain_offset + entry->plain_length) - entry->plain_offset;
            const auto destination_offset = std::max(offset, entry->plain_offset) - offset;
            const auto copy_length = copy_end - copy_begin;
            std::ranges::copy(plain_segment_bytes.subspan(static_cast<std::size_t>(copy_begin),
                                                          static_cast<std::size_t>(copy_length)),
                              reinterpret_cast<std::byte*>(output.data()) + destination_offset);
        }
        if (verify_complete_identity) {
            const auto observed_id = detail::finish_sha256(digest.get());
            if (!observed_id)
                return fail_read("finish_identity", observed_id.error());
            if (*observed_id != reference.object_id)
                return fail_read("verify_identity", core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "An immutable object failed its full SHA-256 identity check"));
            span.attribute("recode.storage.object.full_identity_verified", true);
            remember_verified_object(reference, path, output);
        }
        span.attribute("recode.storage.object.codec", detail::codec_name(parsed->header.codec));
        span.attribute("recode.storage.object.segment_count", bounded_metric(parsed->header.segment_count));
        span.attribute("recode.storage.object.segment_cache.hit_count", bounded_metric(segment_cache_hit_count));
        span.attribute("recode.storage.object.segment_cache.miss_count", bounded_metric(segment_cache_miss_count));
        span.result("range_verified");
        return output;
    }

    /// Verifies every segment checksum, the declared total length, and the full canonical SHA-256 ObjectId.
    /// @param reference Namespace, schema, digest, and expected uncompressed length to validate.
    /// @return Complete verified metadata or an integrity/incompatibility diagnostic.
    [[nodiscard]] core::Result<ObjectMetadata> verify(const ObjectReference& reference) const {
        telemetry::Span span{"storage.object_store.verify", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.storage.object.namespace", reference.object_namespace);
        if (const auto valid = validate_reference(reference); !valid)
            return std::unexpected(fail(span, "verify", "validate_reference", valid.error()));
        const auto verified = verify_file(object_path(reference), reference);
        if (!verified)
            return std::unexpected(fail(span, "verify", "verify_full_object", verified.error()));
        span.attribute("recode.storage.object.codec", detail::codec_name(verified->metadata.codec));
        span.attribute("recode.storage.object.byte_length", bounded_metric(reference.byte_length));
        span.attribute("recode.storage.object.segment_count", bounded_metric(verified->metadata.segment_count));
        span.attribute("recode.storage.object.stored_byte_length",
                       bounded_metric(verified->metadata.stored_byte_length));
        span.result("verified");
        return verified->metadata;
    }

    /// Removes one analysis-owned immutable object after its owner has proved it is unreachable and unpinned.
    ///
    /// ObjectStore intentionally does not decide reachability: generation catalogs own that policy. Callers must
    /// hold their generation/reader exclusion barrier and recheck that no published, staged, or pinned product refers
    /// to this object. Each content-addressed object is one physical `.objpack` file, so removing it cannot damage a
    /// neighboring object's segments. Other namespaces, including project input and event data, are never accepted.
    /// @param reference Exact namespace, schema, digest, and plaintext length recorded by the durable owner.
    /// @return `true` when one physical pack was removed, `false` when it was already absent.
    /// @errors Returns invalid_argument for malformed or non-analysis references and io_failure on filesystem errors.
    /// @sideeffects Invalidates this store's bounded read caches for the removed object.
    [[nodiscard]] core::Result<bool> erase_reclaimed_analysis_object(const ObjectReference& reference) {
        telemetry::Span span{"storage.object_store.erase_reclaimed_analysis_object",
                             telemetry::current_operation_id(), telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.storage.object.namespace", reference.object_namespace);
        const bool supported_namespace = reference.object_namespace == "global-dfg-function-body" ||
                                         reference.object_namespace == "global-dfg-graph-page";
        if (!supported_namespace) {
            auto error = core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Only Global DFG body and graph-page objects can be reclaimed through analysis GC");
            return std::unexpected(fail(span, "erase_reclaimed_analysis_object", "validate_namespace",
                                        std::move(error)));
        }
        if (const auto valid = validate_reference(reference); !valid)
            return std::unexpected(fail(span, "erase_reclaimed_analysis_object", "validate_reference",
                                        valid.error()));

        // Serialize reclamation with content-addressed publication. The owning analysis catalog separately excludes
        // active writers and readers before calling this low-level physical deletion primitive.
        const std::scoped_lock publication_lock{publication_mutex_};
        const auto path = object_path(reference);
        std::error_code file_size_error;
        const auto file_size = std::filesystem::file_size(path, file_size_error);
        if (file_size_error && file_size_error != std::errc::no_such_file_or_directory)
            return std::unexpected(fail(
                span, "erase_reclaimed_analysis_object", "inspect_pack",
                core::Error::make(core::DiagnosticCode::io_failure,
                                  "Unable to inspect a reclaimed Global DFG object")));

        std::error_code remove_error;
        const bool removed = std::filesystem::remove(path, remove_error);
        if (remove_error)
            return std::unexpected(fail(
                span, "erase_reclaimed_analysis_object", "remove_pack",
                core::Error::make(core::DiagnosticCode::io_failure,
                                  "Unable to remove an unreachable Global DFG object",
                                  "Retry bounded analysis garbage collection after checking project storage permissions.")));

        invalidate_object_caches(reference);
        span.attribute("recode.storage.object.pack_removed", removed);
        if (removed && !file_size_error)
            span.attribute("recode.storage.object.reclaimed_bytes", bounded_metric(file_size));
        span.result(removed ? "reclaimed" : "already_absent");
        telemetry::log(telemetry::Severity::info, "storage", "Reclaimed unreachable Global DFG object",
                       std::array{telemetry::Field{"recode.storage.object.namespace", reference.object_namespace},
                                  telemetry::Field{"recode.storage.object.pack_removed", removed},
                                  telemetry::Field{"recode.storage.object.reclaimed_bytes",
                                                   removed && !file_size_error ? bounded_metric(file_size) : 0}});
        return removed;
    }

    /// Checks existence and structural metadata without decompressing every payload segment.
    /// @param reference Namespace, schema, content digest, and declared length used for lookup.
    /// @return False only when the immutable object is absent; malformed or incompatible existing files return errors.
    [[nodiscard]] core::Result<bool> exists(const ObjectReference& reference) const {
        telemetry::Span span{"storage.object_store.exists", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.storage.object.namespace", reference.object_namespace);
        if (const auto valid = validate_reference(reference); !valid)
            return std::unexpected(fail(span, "exists", "validate_reference", valid.error()));
        const auto path = object_path(reference);
        std::error_code error;
        const bool found = std::filesystem::exists(path, error);
        if (error)
            return std::unexpected(fail(span, "exists", "inspect_path", core::Error::make(
                core::DiagnosticCode::io_failure, "Unable to inspect an immutable object address")));
        if (!found) {
            span.result("missing");
            return false;
        }
        const auto parsed = parse_file(path, reference);
        if (!parsed)
            return std::unexpected(fail(span, "exists", "validate_header", parsed.error()));
        span.attribute("recode.storage.object.codec", detail::codec_name(parsed->header.codec));
        span.result("present");
        return true;
    }

private:
    /// Pins one complete plaintext object whose whole-content digest was verified before cache admission.
    struct VerifiedObjectCacheEntry final {
        /// Immutable canonical bytes shared by callers while copying requested ranges.
        std::string bytes;
        /// Physical pack length checked before a cached range is reused.
        std::uintmax_t file_size{};
        /// Physical pack write time checked with the length to reject stale cache entries after external changes.
        std::filesystem::file_time_type file_write_time;
        /// Shared listing-cache reservation held through LRU retention and any active reader pin.
        cache::CacheBudgetLease budget;
    };

    /// Associates a shared immutable object with its position in the local LRU.
    struct VerifiedObjectCacheSlot final {
        /// Entry retained by the cache or by an in-flight reader after eviction.
        std::shared_ptr<const VerifiedObjectCacheEntry> entry;
        /// Iterator promoted on a hit and erased on eviction.
        std::list<std::string>::iterator lru_position;
    };

    /// Pins one independently CRC-verified plaintext segment used by repeated partial reads of a large object.
    struct VerifiedObjectSegmentCacheEntry final {
        /// Immutable canonical segment bytes shared while readers copy their requested subranges.
        std::string bytes;
        /// Physical pack length checked before any cached segment is reused.
        std::uintmax_t file_size{};
        /// Pack modification time checked together with its length to invalidate stale segment bytes.
        std::filesystem::file_time_type file_write_time;
        /// Shared listing-cache reservation held through LRU retention and any active reader pin.
        cache::CacheBudgetLease budget;
    };

    /// Associates a verified object segment with its position in the bounded local LRU.
    struct VerifiedObjectSegmentCacheSlot final {
        /// Segment pinned by the cache or an in-flight range reader after eviction.
        std::shared_ptr<const VerifiedObjectSegmentCacheEntry> entry;
        /// Iterator promoted on a hit and removed during least-recent eviction.
        std::list<std::string>::iterator lru_position;
    };

    /// Holds a structurally validated immutable-pack header and segment index under a bounded LRU budget.
    struct ParsedObjectFileCacheEntry final {
        /// Shared validated offsets; active reads keep them alive after an LRU eviction.
        std::shared_ptr<const detail::ParsedObjectFile> parsed;
        /// Physical pack length used to reject stale metadata after an external replacement.
        std::uintmax_t file_size{};
        /// Modification time sampled with the file length before metadata admission.
        std::filesystem::file_time_type file_write_time;
        /// Shared cache reservation released after both the cache and any active reader drop this entry.
        cache::CacheBudgetLease budget;
        /// Accounted bytes retained for this entry, including an estimate for bounded map/list overhead.
        std::uint64_t retained_bytes{};
    };

    /// Associates validated immutable-pack metadata with its LRU position.
    struct ParsedObjectFileCacheSlot final {
        /// Parsed metadata pinned by the cache or by an in-flight range read.
        std::shared_ptr<const ParsedObjectFileCacheEntry> entry;
        /// Iterator promoted on a hit and removed on eviction.
        std::list<std::string>::iterator lru_position;
    };

    /// Holds verified metadata returned by a full integrity scan so public and staging writers share one contract.
    struct VerifiedFile final {
        /// Parsed object properties backed by valid segment CRCs and the matching whole-object SHA-256 digest.
        ObjectMetadata metadata;
    };

    /// Creates an object store with already validated configuration and its optional test fault observer.
    /// @param root Directory containing namespace/version shards and immutable object pack files.
    /// @param options Validated codec and resource limits used by reads and writes.
    /// @param fault_injector Deterministic test-only publication observer.
    ObjectStore(std::filesystem::path root, ObjectStoreOptions options, ObjectStoreFaultInjector fault_injector)
        : root_(std::move(root)), options_(options), fault_injector_(std::move(fault_injector)) {}

    /// Reads a slice from a cached full object only while its physical pack still matches the verified stamp.
    /// @param reference Expected namespace, schema, digest, and plaintext size.
    /// @param path Content-addressed pack path whose physical identity is rechecked before reuse.
    /// @param offset Zero-based plaintext offset, already validated by `read_range`.
    /// @param length Requested slice length, already bounded by the configured range limit.
    /// @param span Active read span that records verified cache hits.
    /// @return Cached bytes on a hit, including an empty slice, or no value when disk validation must run.
    [[nodiscard]] std::optional<std::string> try_read_cached_object(const ObjectReference& reference,
                                                                     const std::filesystem::path& path,
                                                                     std::uint64_t offset, std::uint64_t length,
                                                                     telemetry::Span& span) const {
        const auto key = verified_object_cache_key(reference);
        std::shared_ptr<const VerifiedObjectCacheEntry> entry;
        {
            std::scoped_lock lock{verified_object_cache_mutex_};
            const auto found = verified_object_cache_.find(key);
            if (found == verified_object_cache_.end())
                return std::nullopt;
            entry = found->second.entry;
        }
        std::error_code error;
        const auto physical_size = std::filesystem::file_size(path, error);
        if (error)
            return std::nullopt;
        const auto write_time = std::filesystem::last_write_time(path, error);
        if (error)
            return std::nullopt;
        {
            std::scoped_lock lock{verified_object_cache_mutex_};
            const auto found = verified_object_cache_.find(key);
            if (found == verified_object_cache_.end() || found->second.entry != entry)
                return std::nullopt;
            if (entry->file_size != physical_size || entry->file_write_time != write_time) {
                verified_object_cache_bytes_ -= entry->bytes.size();
                verified_object_cache_lru_.erase(found->second.lru_position);
                verified_object_cache_.erase(found);
                return std::nullopt;
            }
            verified_object_cache_lru_.splice(verified_object_cache_lru_.begin(), verified_object_cache_lru_,
                                               found->second.lru_position);
        }
        if (offset > entry->bytes.size() || length > entry->bytes.size() - offset)
            return std::nullopt;
        const auto* first = entry->bytes.data() + static_cast<std::size_t>(offset);
        span.attribute("recode.storage.object.cache.hit", true);
        span.attribute("recode.storage.object.full_identity_verified", true);
        span.attribute("recode.storage.object.codec", "verified_cache");
        span.result("verified_cache_hit");
        return std::string{first, static_cast<std::size_t>(length)};
    }

    /// Returns a parsed header/index while the immutable pack's physical stamp still matches.
    /// @param reference Content-addressed namespace, schema, and plaintext identity.
    /// @param path Existing pack path used only to validate a retained entry's stamp.
    /// @return A pinned metadata cache entry, or no value when absent, stale, or unreadable.
    [[nodiscard]] std::shared_ptr<const ParsedObjectFileCacheEntry>
    try_read_cached_parsed_file(const ObjectReference& reference, const std::filesystem::path& path) const {
        const auto key = verified_object_cache_key(reference);
        std::shared_ptr<const ParsedObjectFileCacheEntry> entry;
        {
            std::scoped_lock lock{parsed_object_file_cache_mutex_};
            const auto found = parsed_object_file_cache_.find(key);
            if (found == parsed_object_file_cache_.end())
                return {};
            entry = found->second.entry;
        }
        std::error_code error;
        const auto physical_size = std::filesystem::file_size(path, error);
        if (error)
            return {};
        const auto write_time = std::filesystem::last_write_time(path, error);
        if (error)
            return {};
        {
            std::scoped_lock lock{parsed_object_file_cache_mutex_};
            const auto found = parsed_object_file_cache_.find(key);
            if (found == parsed_object_file_cache_.end() || found->second.entry != entry)
                return {};
            if (entry->file_size != physical_size || entry->file_write_time != write_time) {
                parsed_object_file_cache_bytes_ -= entry->retained_bytes;
                parsed_object_file_cache_lru_.erase(found->second.lru_position);
                parsed_object_file_cache_.erase(found);
                return {};
            }
            parsed_object_file_cache_lru_.splice(parsed_object_file_cache_lru_.begin(),
                                                 parsed_object_file_cache_lru_, found->second.lru_position);
        }
        return entry;
    }

    /// Admits one parsed pack index under an 8 MiB per-store LRU and the shared runtime cache budget.
    /// @param reference Content-addressed namespace, schema, and plaintext identity.
    /// @param parsed Structurally checked header and segment offsets to retain.
    /// @param file_size Physical pack length checked by the parser.
    /// @param file_write_time Physical modification time sampled after parsing.
    void remember_parsed_file(const ObjectReference& reference,
                              std::shared_ptr<const detail::ParsedObjectFile> parsed, std::uintmax_t file_size,
                              std::filesystem::file_time_type file_write_time) const {
        constexpr std::uint64_t maximum_cached_metadata_bytes{8ULL * 1024ULL * 1024ULL};
        constexpr std::uint64_t maximum_individual_metadata_bytes{1024ULL * 1024ULL};
        constexpr std::size_t maximum_metadata_entries{4096U};
        const auto segments_bytes = parsed->segments.capacity() * sizeof(detail::SegmentIndexEntry);
        const auto estimated = static_cast<std::uint64_t>(sizeof(detail::ParsedObjectFile) + segments_bytes +
                                                          reference.object_namespace.size() +
                                                          reference.object_id.value().size() + 192U);
        if (estimated > maximum_individual_metadata_bytes)
            return;
        auto budget = cache::shared_runtime_cache_budget()->try_reserve(
            cache::CacheCategory::listing_chunks, cache::CacheFootprint{estimated, 0U, 0U},
            cache::CacheAccessPattern::sequential_scan);
        if (!budget)
            return;
        auto entry = std::make_shared<ParsedObjectFileCacheEntry>(ParsedObjectFileCacheEntry{
            std::move(parsed), file_size, file_write_time, std::move(*budget), estimated});
        const auto key = verified_object_cache_key(reference);
        std::scoped_lock lock{parsed_object_file_cache_mutex_};
        if (parsed_object_file_cache_.contains(key))
            return;
        while (!parsed_object_file_cache_lru_.empty() &&
               (parsed_object_file_cache_.size() >= maximum_metadata_entries ||
                parsed_object_file_cache_bytes_ > maximum_cached_metadata_bytes - entry->retained_bytes)) {
            const auto evicted_key = parsed_object_file_cache_lru_.back();
            const auto evicted = parsed_object_file_cache_.find(evicted_key);
            if (evicted != parsed_object_file_cache_.end()) {
                parsed_object_file_cache_bytes_ -= evicted->second.entry->retained_bytes;
                parsed_object_file_cache_.erase(evicted);
            }
            parsed_object_file_cache_lru_.pop_back();
        }
        parsed_object_file_cache_lru_.push_front(key);
        parsed_object_file_cache_bytes_ += entry->retained_bytes;
        parsed_object_file_cache_.emplace(
            key, ParsedObjectFileCacheSlot{std::move(entry), parsed_object_file_cache_lru_.begin()});
    }

    /// Returns a previously CRC-verified segment while its object pack retains the recorded physical stamp.
    /// @param reference Expected namespace, schema, digest, and uncompressed object length.
    /// @param segment_index Zero-based independently encoded segment index from the validated pack table.
    /// @param file_size Current physical pack length confirmed by `parse_file`.
    /// @param file_write_time Current modification time sampled by this range read.
    /// @return Shared immutable segment bytes on a stamp match, otherwise no value.
    [[nodiscard]] std::shared_ptr<const VerifiedObjectSegmentCacheEntry>
    try_read_cached_segment(const ObjectReference& reference, std::size_t segment_index, std::uint64_t file_size,
                            std::filesystem::file_time_type file_write_time) const {
        const auto key = verified_object_cache_key(reference) + ":segment:" + std::to_string(segment_index);
        std::scoped_lock lock{verified_object_segment_cache_mutex_};
        const auto found = verified_object_segment_cache_.find(key);
        if (found == verified_object_segment_cache_.end())
            return {};
        const auto& entry = found->second.entry;
        if (entry->file_size != file_size || entry->file_write_time != file_write_time) {
            verified_object_segment_cache_bytes_ -= entry->bytes.size();
            verified_object_segment_cache_lru_.erase(found->second.lru_position);
            verified_object_segment_cache_.erase(found);
            return {};
        }
        verified_object_segment_cache_lru_.splice(verified_object_segment_cache_lru_.begin(),
                                                  verified_object_segment_cache_lru_, found->second.lru_position);
        return entry;
    }

    /// Retains one freshly CRC-verified pack segment if both the local cap and process cache budget allow it.
    /// @param reference Content-addressed namespace and schema identity of the verified segment.
    /// @param segment_index Zero-based independently encoded segment index.
    /// @param file_size Physical pack length checked by the current read.
    /// @param file_write_time Physical modification time checked by the current read.
    /// @param bytes Canonical segment bytes whose CRC passed in `read_plain_segment`.
    /// @sideeffect Evicts least-recent local entries as needed; denied admissions leave the read successful.
    void remember_verified_segment(const ObjectReference& reference, std::size_t segment_index,
                                   std::uint64_t file_size, std::filesystem::file_time_type file_write_time,
                                   std::span<const std::byte> bytes) const {
        constexpr std::uint64_t maximum_cached_verified_segment_bytes{16ULL * 1024ULL * 1024ULL};
        constexpr std::size_t maximum_individual_cached_segment_bytes{2U * 1024U * 1024U};
        if (bytes.empty() || bytes.size() > maximum_individual_cached_segment_bytes)
            return;
        auto budget = cache::shared_runtime_cache_budget()->try_reserve(
            cache::CacheCategory::listing_chunks,
            cache::CacheFootprint{static_cast<std::uint64_t>(bytes.size()), 0U, 0U},
            cache::CacheAccessPattern::sequential_scan);
        if (!budget)
            return;
        std::string owned_bytes(bytes.size(), '\0');
        std::ranges::transform(bytes, owned_bytes.begin(), [](std::byte value) {
            return static_cast<char>(std::to_integer<unsigned char>(value));
        });
        auto entry = std::make_shared<VerifiedObjectSegmentCacheEntry>(VerifiedObjectSegmentCacheEntry{
            std::move(owned_bytes), file_size, file_write_time, std::move(*budget)});
        const auto key = verified_object_cache_key(reference) + ":segment:" + std::to_string(segment_index);
        std::scoped_lock lock{verified_object_segment_cache_mutex_};
        if (verified_object_segment_cache_.contains(key))
            return;
        while (!verified_object_segment_cache_lru_.empty() &&
               verified_object_segment_cache_bytes_ > maximum_cached_verified_segment_bytes - entry->bytes.size()) {
            const auto evicted_key = verified_object_segment_cache_lru_.back();
            const auto evicted = verified_object_segment_cache_.find(evicted_key);
            if (evicted != verified_object_segment_cache_.end()) {
                verified_object_segment_cache_bytes_ -= evicted->second.entry->bytes.size();
                verified_object_segment_cache_.erase(evicted);
            }
            verified_object_segment_cache_lru_.pop_back();
        }
        verified_object_segment_cache_lru_.push_front(key);
        verified_object_segment_cache_bytes_ += entry->bytes.size();
        verified_object_segment_cache_.emplace(
            key, VerifiedObjectSegmentCacheSlot{std::move(entry), verified_object_segment_cache_lru_.begin()});
    }

    /// Retains one fully verified object when local and process-wide budgets both admit the immutable bytes.
    /// @param reference Content-addressed namespace and schema identity of the verified bytes.
    /// @param path Pack path whose current size and write time invalidate the entry if external changes occur.
    /// @param bytes Complete canonical plaintext returned by the successful full-range read.
    /// @sideeffect May evict least-recent local entries; a denied cache admission leaves the read successful.
    void remember_verified_object(const ObjectReference& reference, const std::filesystem::path& path,
                                  const std::string& bytes) const {
        constexpr std::uint64_t maximum_cached_verified_object_bytes{32ULL * 1024ULL * 1024ULL};
        if (bytes.empty() || bytes.size() > maximum_cached_verified_object_bytes)
            return;
        std::error_code error;
        const auto physical_size = std::filesystem::file_size(path, error);
        if (error)
            return;
        const auto write_time = std::filesystem::last_write_time(path, error);
        if (error)
            return;

        const auto key = verified_object_cache_key(reference);
        const auto shared_budget = cache::shared_runtime_cache_budget();
        auto budget = shared_budget->try_reserve(
            cache::CacheCategory::listing_chunks,
            cache::CacheFootprint{static_cast<std::uint64_t>(bytes.size()), 0U, 0U},
            cache::CacheAccessPattern::sequential_scan);
        if (!budget)
            return;
        auto entry = std::make_shared<VerifiedObjectCacheEntry>(
            VerifiedObjectCacheEntry{bytes, physical_size, write_time, std::move(*budget)});

        std::scoped_lock lock{verified_object_cache_mutex_};
        if (verified_object_cache_.contains(key))
            return;
        while (!verified_object_cache_lru_.empty() &&
               verified_object_cache_bytes_ > maximum_cached_verified_object_bytes - entry->bytes.size()) {
            const auto evicted_key = verified_object_cache_lru_.back();
            const auto evicted = verified_object_cache_.find(evicted_key);
            if (evicted != verified_object_cache_.end()) {
                verified_object_cache_bytes_ -= evicted->second.entry->bytes.size();
                verified_object_cache_.erase(evicted);
            }
            verified_object_cache_lru_.pop_back();
        }
        verified_object_cache_lru_.push_front(key);
        verified_object_cache_bytes_ += entry->bytes.size();
        verified_object_cache_.emplace(
            key, VerifiedObjectCacheSlot{std::move(entry), verified_object_cache_lru_.begin()});
    }

    /// Builds a bounded key from every content-addressed namespace identity used on disk.
    /// @param reference Validated immutable object identity.
    /// @return Process-local key that cannot alias a different namespace or schema.
    [[nodiscard]] static std::string verified_object_cache_key(const ObjectReference& reference) {
        return reference.object_namespace + ":v" + std::to_string(reference.schema_version) + ":" +
               reference.object_id.value();
    }

    /// Drops all cache entries for one content identity before the owning GC publishes its deletion result.
    ///
    /// The cache capacities are independently bounded, so clearing these small directories is constant with respect
    /// to the project corpus. Active reads retain their own shared entry handles until those reads return.
    void invalidate_object_caches(const ObjectReference& reference) const {
        const auto key = verified_object_cache_key(reference);
        {
            std::scoped_lock lock{verified_object_cache_mutex_};
            const auto found = verified_object_cache_.find(key);
            if (found != verified_object_cache_.end()) {
                verified_object_cache_bytes_ -= found->second.entry->bytes.size();
                verified_object_cache_lru_.erase(found->second.lru_position);
                verified_object_cache_.erase(found);
            }
        }
        {
            std::scoped_lock lock{parsed_object_file_cache_mutex_};
            const auto found = parsed_object_file_cache_.find(key);
            if (found != parsed_object_file_cache_.end()) {
                parsed_object_file_cache_bytes_ -= found->second.entry->retained_bytes;
                parsed_object_file_cache_lru_.erase(found->second.lru_position);
                parsed_object_file_cache_.erase(found);
            }
        }
        {
            std::scoped_lock lock{verified_object_segment_cache_mutex_};
            const auto prefix = key + ":segment:";
            for (auto entry = verified_object_segment_cache_.begin(); entry != verified_object_segment_cache_.end();) {
                if (!entry->first.starts_with(prefix)) {
                    ++entry;
                    continue;
                }
                verified_object_segment_cache_bytes_ -= entry->second.entry->bytes.size();
                verified_object_segment_cache_lru_.erase(entry->second.lru_position);
                entry = verified_object_segment_cache_.erase(entry);
            }
        }
    }

    /// Creates one indexed staging-file directory beneath the destination filesystem for atomic publication.
    /// @return Unique directory path or a sanitized storage error; the returned directory is removed after the write.
    [[nodiscard]] core::Result<std::filesystem::path> create_staging_directory() const {
        const auto staging_root = root_ / ".staging";
        std::error_code error;
        std::filesystem::create_directories(staging_root, error);
        if (error)
            return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                     "Unable to prepare the immutable object staging directory"));
        static std::atomic_uint64_t sequence{};
        const auto tick = std::chrono::steady_clock::now().time_since_epoch().count();
        for (std::size_t attempt = 0U; attempt < 64U; ++attempt) {
            const auto suffix = std::to_string(tick) + "-" +
                                std::to_string(sequence.fetch_add(1U, std::memory_order_relaxed));
            const auto candidate = staging_root / ("stage-" + suffix);
            error.clear();
            if (std::filesystem::create_directory(candidate, error))
                return candidate;
            if (error && error != std::errc::file_exists)
                return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                         "Unable to create a unique immutable object staging directory"));
        }
        return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "Unable to allocate a unique immutable object staging directory"));
    }

    /// Streams, compresses, checksums, and stages one object before publishing its immutable digest name.
    /// @param object_namespace Validated path-safe domain format namespace.
    /// @param schema_version Positive namespace payload schema version.
    /// @param input Source stream consumed from its current position until EOF.
    /// @param temporary Destination-filesystem staging path owned by the outer write operation.
    /// @param span Active write span receiving bounded stage and result metrics.
    /// @return Actual object publication metadata or the first source, codec, file, integrity, or rename error.
    [[nodiscard]] core::Result<ObjectWriteResult> write_staging_file(std::string_view object_namespace,
                                                                     std::uint32_t schema_version,
                                                                     std::istream& input,
                                                                     const std::filesystem::path& temporary,
                                                                     telemetry::Span& span) {
        const auto fail_write = [&](std::string_view stage, core::Error error) {
            return std::unexpected(fail(span, "write_stream", stage, std::move(error)));
        };
        std::fstream output(temporary, std::ios::binary | std::ios::in | std::ios::out | std::ios::trunc);
        if (!output)
            return fail_write("open_staging_file", core::Error::make(
                core::DiagnosticCode::io_failure, "Unable to create an immutable object staging file",
                "Check project storage permissions and available disk space."));
        if (should_inject(ObjectStoreFaultPoint::after_temp_created))
            return fail_write("after_temp_created", injected_failure("temporary file creation"));

        const ObjectReference placeholder{ObjectId{std::string(64U, '0')}, std::string{object_namespace},
                                          schema_version, 0U};
        const auto placeholder_header = encode_header(placeholder, options_.codec, options_.segment_size_bytes, 0U, 0U);
        if (const auto written = detail::write_exact(output, placeholder_header); !written)
            return fail_write("write_header_reservation", written.error());

        auto digest = detail::create_sha256_context();
        if (!digest)
            return fail_write("initialize_digest", digest.error());
        std::vector<detail::SegmentIndexEntry> segments;
        segments.reserve(16U);
        std::vector<std::byte> plain(options_.segment_size_bytes);
        std::uint64_t plain_length{};
        for (;;) {
            input.read(reinterpret_cast<char*>(plain.data()), static_cast<std::streamsize>(plain.size()));
            const auto count = input.gcount();
            if (count < 0 || input.bad())
                return fail_write("read_source", core::Error::make(
                    core::DiagnosticCode::io_failure, "Unable to read the immutable object source stream"));
            if (count > 0) {
                const auto segment_length = static_cast<std::size_t>(count);
                if (segment_length > options_.maximum_object_bytes - plain_length)
                    return fail_write("enforce_object_limit", core::Error::make(
                        core::DiagnosticCode::resource_unavailable,
                        "The immutable object exceeds the configured uncompressed size limit"));
                if (segments.size() >= maximum_object_segment_count)
                    return fail_write("enforce_segment_limit", core::Error::make(
                        core::DiagnosticCode::resource_unavailable,
                        "The immutable object exceeds the configured segment-index limit"));
                const auto plain_segment = std::span{plain}.first(segment_length);
                if (const auto updated = detail::update_sha256(digest->get(), plain_segment); !updated)
                    return fail_write("update_digest", updated.error());
                const auto encoded = detail::compress_segment(options_.codec, plain_segment,
                                                              options_.zstd_compression_level);
                if (!encoded)
                    return fail_write("compress_segment", encoded.error());
                const auto file_position = output.tellp();
                if (file_position < 0 || encoded->size() > std::numeric_limits<std::uint32_t>::max())
                    return fail_write("write_segment", core::Error::make(
                        core::DiagnosticCode::resource_unavailable,
                        "An encoded immutable object segment exceeds the supported file offset or length"));
                const auto file_offset = static_cast<std::uint64_t>(file_position);
                if (should_inject(ObjectStoreFaultPoint::no_space_during_segment_write))
                    return fail_write("write_segment", core::Error::make(
                        core::DiagnosticCode::io_failure,
                        "No space left on device while writing an immutable object segment",
                        "Free project-storage space and retry the same content-addressed write."));
                if (const auto written = detail::write_exact(output, *encoded); !written)
                    return fail_write("write_segment", written.error());
                segments.push_back(detail::SegmentIndexEntry{
                    plain_length, file_offset, static_cast<std::uint32_t>(encoded->size()),
                    static_cast<std::uint32_t>(segment_length), detail::crc32_bytes(plain_segment)});
                plain_length += static_cast<std::uint64_t>(segment_length);
                if (should_inject(ObjectStoreFaultPoint::after_segment_written))
                    return fail_write("after_segment_written", injected_failure("object segment write"));
            }
            if (input.eof())
                break;
            if (input.fail())
                return fail_write("read_source", core::Error::make(
                    core::DiagnosticCode::io_failure, "The immutable object source stream failed before EOF"));
        }
        const auto object_id = detail::finish_sha256(digest->get());
        if (!object_id)
            return fail_write("finalize_digest", object_id.error());
        const ObjectReference reference{*object_id, std::string{object_namespace}, schema_version, plain_length};

        const auto index_position = output.tellp();
        if (index_position < 0)
            return fail_write("locate_index", core::Error::make(
                core::DiagnosticCode::io_failure, "Unable to locate the immutable object segment index"));
        const auto index_offset = static_cast<std::uint64_t>(index_position);
        std::vector<std::byte> serialized_index;
        if (segments.size() > std::numeric_limits<std::size_t>::max() / 32U)
            return fail_write("bound_index", core::Error::make(
                core::DiagnosticCode::resource_unavailable, "The immutable object index exceeds the supported size"));
        serialized_index.reserve(segments.size() * 32U);
        for (const auto& segment : segments) {
            detail::append_little_endian(serialized_index, segment.plain_offset);
            detail::append_little_endian(serialized_index, segment.file_offset);
            detail::append_little_endian(serialized_index, segment.encoded_length);
            detail::append_little_endian(serialized_index, segment.plain_length);
            detail::append_little_endian(serialized_index, segment.plain_crc32);
            detail::append_little_endian(serialized_index, std::uint32_t{});
        }
        if (const auto written = detail::write_exact(output, serialized_index); !written)
            return fail_write("write_index", written.error());
        std::vector<std::byte> index_checksum;
        detail::append_little_endian(index_checksum, detail::crc32_bytes(serialized_index));
        if (const auto written = detail::write_exact(output, index_checksum); !written)
            return fail_write("write_index_checksum", written.error());
        if (should_inject(ObjectStoreFaultPoint::after_index_written))
            return fail_write("after_index_written", injected_failure("object index write"));

        const auto header = encode_header(reference, options_.codec, options_.segment_size_bytes,
                                          static_cast<std::uint64_t>(segments.size()), index_offset);
        output.seekp(0, std::ios::beg);
        if (!output || !detail::write_exact(output, header))
            return fail_write("finalize_header", core::Error::make(
                core::DiagnosticCode::io_failure, "Unable to finalize the immutable object header"));
        output.flush();
        if (!output)
            return fail_write("flush_staging_file", core::Error::make(
                core::DiagnosticCode::io_failure, "Unable to flush the immutable object staging file"));
        output.close();
        if (output.fail())
            return fail_write("close_staging_file", core::Error::make(
                core::DiagnosticCode::io_failure, "Unable to close the immutable object staging file"));
        if (should_inject(ObjectStoreFaultPoint::after_temp_flush))
            return fail_write("after_temp_flush", injected_failure("object staging flush"));

        auto observed = verify_file(temporary, reference);
        if (!observed)
            return fail_write("verify_staging_file", observed.error());
        if (should_inject(ObjectStoreFaultPoint::after_integrity_verified))
            return fail_write("after_integrity_verified", injected_failure("object integrity verification"));
        if (should_inject(ObjectStoreFaultPoint::before_atomic_rename))
            return fail_write("before_atomic_rename", injected_failure("atomic object publication"));

        const auto destination = object_path(reference);
        std::error_code directory_error;
        std::filesystem::create_directories(destination.parent_path(), directory_error);
        if (directory_error)
            return fail_write("create_object_shard", core::Error::make(
                core::DiagnosticCode::io_failure, "Unable to prepare the immutable object shard directory",
                "Check project storage permissions and available disk space."));
        bool reused_existing{};
        {
            // The short process-wide critical section protects same-digest publication across separate store owners.
            const std::scoped_lock publication_lock{publication_mutex_};
            std::error_code exists_error;
            reused_existing = std::filesystem::exists(destination, exists_error);
            if (exists_error)
                return fail_write("inspect_object_address", core::Error::make(
                    core::DiagnosticCode::io_failure, "Unable to inspect the immutable object address"));
            if (!reused_existing) {
                std::error_code rename_error;
                std::filesystem::rename(temporary, destination, rename_error);
                if (rename_error) {
                    std::error_code concurrent_error;
                    reused_existing = std::filesystem::exists(destination, concurrent_error);
                    if (concurrent_error || !reused_existing)
                        return fail_write("atomic_rename", core::Error::make(
                            core::DiagnosticCode::io_failure, "Unable to atomically publish the immutable object",
                            "Check project storage permissions and whether another writer is publishing the same object."));
                }
            }
        }
        if (should_inject(ObjectStoreFaultPoint::after_atomic_rename) && !reused_existing)
            return fail_write("after_atomic_rename", injected_failure("post-rename acknowledgement"));
        if (reused_existing) {
            // Existing content-addressed files must still be checked before a caller can publish a reference to them.
            const auto published = verify_file(destination, reference);
            if (!published)
                return fail_write("verify_published_object", published.error());
            return ObjectWriteResult{published->metadata.reference, published->metadata.codec,
                                     published->metadata.segment_count, published->metadata.stored_byte_length, true};
        }
        // The staging pack has just passed full checksums and SHA-256 verification. Atomic rename preserves those
        // exact bytes, so decompressing and hashing the newly published pack a second time is redundant.
        return ObjectWriteResult{observed->metadata.reference, observed->metadata.codec,
                                 observed->metadata.segment_count, observed->metadata.stored_byte_length, false};
    }

    /// Serializes a version-one pack header with an explicit byte order and CRC over all preceding header bytes.
    /// @param reference Content identity and domain namespace/version to encode.
    /// @param codec Selected segment algorithm whose discriminator is stable in the format.
    /// @param segment_size_bytes Maximum plaintext segment size.
    /// @param segment_count Number of segment index entries.
    /// @param index_offset File offset of the serialized index following all encoded segments.
    /// @return Complete versioned header bytes including its header checksum.
    [[nodiscard]] static std::vector<std::byte> encode_header(const ObjectReference& reference, ObjectCodec codec,
                                                              std::uint32_t segment_size_bytes,
                                                              std::uint64_t segment_count,
                                                              std::uint64_t index_offset) {
        const auto header_size = static_cast<std::uint32_t>(88U + reference.object_namespace.size());
        std::vector<std::byte> header;
        header.reserve(header_size);
        for (const auto character : format_versions::object_pack_magic)
            header.push_back(static_cast<std::byte>(character));
        detail::append_little_endian(header, format_versions::object_pack_major);
        detail::append_little_endian(header, format_versions::object_pack_minor);
        detail::append_little_endian(header, header_size);
        detail::append_little_endian(header, static_cast<std::uint16_t>(reference.object_namespace.size()));
        header.push_back(static_cast<std::byte>(codec));
        header.push_back(static_cast<std::byte>(format_versions::object_codec_revision));
        detail::append_little_endian(header, reference.schema_version);
        detail::append_little_endian(header, segment_size_bytes);
        detail::append_little_endian(header, reference.byte_length);
        detail::append_little_endian(header, segment_count);
        detail::append_little_endian(header, index_offset);
        for (const auto character : reference.object_namespace)
            header.push_back(static_cast<std::byte>(character));
        const auto digest = detail::digest_bytes(reference.object_id);
        if (digest)
            for (const auto value : *digest)
                header.push_back(static_cast<std::byte>(value));
        const auto checksum = detail::crc32_bytes(header);
        detail::append_little_endian(header, checksum);
        return header;
    }

    /// Parses and validates the bounded header and segment index before reading any encoded payload bytes.
    /// @param path Existing immutable or staged object file.
    /// @param expected Caller reference whose namespace, schema, digest, and length must match the header.
    /// @return Structurally validated header/index or a corruption, compatibility, or I/O diagnostic.
    [[nodiscard]] core::Result<detail::ParsedObjectFile> parse_file(const std::filesystem::path& path,
                                                                    const ObjectReference& expected) const {
        if (const auto valid = validate_reference(expected); !valid)
            return std::unexpected(valid.error());
        std::error_code size_error;
        const auto file_size = std::filesystem::file_size(path, size_error);
        if (size_error || file_size < 92U)
            return std::unexpected(missing_object_error());
        std::ifstream input(path, std::ios::binary);
        if (!input)
            return std::unexpected(missing_object_error());
        std::vector<std::byte> prefix(18U);
        if (const auto read = detail::read_exact(input, prefix); !read)
            return std::unexpected(read.error());
        for (std::size_t index = 0U; index < format_versions::object_pack_magic.size(); ++index) {
            if (std::to_integer<char>(prefix[index]) != format_versions::object_pack_magic[index])
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "The file is not a supported immutable object pack"));
        }
        std::size_t offset{8U};
        std::uint16_t format_major{};
        std::uint16_t format_minor{};
        std::uint32_t header_size{};
        std::uint16_t namespace_size{};
        if (!detail::read_little_endian(prefix, offset, format_major) ||
            !detail::read_little_endian(prefix, offset, format_minor) ||
            !detail::read_little_endian(prefix, offset, header_size) ||
            !detail::read_little_endian(prefix, offset, namespace_size))
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "The immutable object header is truncated"));
        if (format_major != format_versions::object_pack_major ||
            format_minor != format_versions::object_pack_minor)
            return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                     "The immutable object pack version is not supported",
                                                     "Recreate the project from its primary inputs with the current runtime."));
        if (namespace_size == 0U || namespace_size > maximum_object_namespace_bytes ||
            header_size != 88U + namespace_size || header_size > 88U + maximum_object_namespace_bytes ||
            header_size > file_size)
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "The immutable object header has an invalid declared size"));
        std::vector<std::byte> header(header_size);
        std::ranges::copy(prefix, header.begin());
        if (const auto read = detail::read_exact(
                input, std::span{header}.subspan(prefix.size())); !read)
            return std::unexpected(read.error());
        std::size_t cursor = header.size() - sizeof(std::uint32_t);
        std::uint32_t stored_header_crc{};
        if (!detail::read_little_endian(std::span<const std::byte>{header}, cursor, stored_header_crc) ||
            detail::crc32_bytes(std::span<const std::byte>{header}.first(header.size() - sizeof(std::uint32_t))) !=
                stored_header_crc)
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "The immutable object header checksum is invalid"));

        cursor = 18U;
        std::uint8_t codec_value{};
        std::uint8_t codec_version{};
        std::uint32_t schema_version{};
        std::uint32_t segment_size{};
        std::uint64_t plain_length{};
        std::uint64_t segment_count{};
        std::uint64_t index_offset{};
        if (cursor + 2U > header.size() - 4U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "The immutable object header is truncated"));
        codec_value = std::to_integer<std::uint8_t>(header[cursor++]);
        codec_version = std::to_integer<std::uint8_t>(header[cursor++]);
        if (!detail::read_little_endian(std::span<const std::byte>{header}, cursor, schema_version) ||
            !detail::read_little_endian(std::span<const std::byte>{header}, cursor, segment_size) ||
            !detail::read_little_endian(std::span<const std::byte>{header}, cursor, plain_length) ||
            !detail::read_little_endian(std::span<const std::byte>{header}, cursor, segment_count) ||
            !detail::read_little_endian(std::span<const std::byte>{header}, cursor, index_offset))
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "The immutable object header is truncated"));
        std::string object_namespace;
        object_namespace.resize(namespace_size);
        for (std::size_t index = 0U; index < namespace_size; ++index)
            object_namespace[index] = std::to_integer<char>(header[cursor++]);
        std::array<unsigned char, 32U> digest{};
        for (auto& value : digest)
            value = std::to_integer<unsigned char>(header[cursor++]);
        const auto codec = detail::parse_codec(codec_value);
        if (!codec)
            return std::unexpected(codec.error());
        if (codec_version != format_versions::object_codec_revision)
            return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                     "The immutable object codec version is not supported",
                                                     "Recreate the project from its primary inputs with the current runtime."));
        if (!detail::valid_namespace(object_namespace) || schema_version == 0U ||
            segment_size < minimum_object_segment_bytes || segment_size > maximum_object_segment_bytes ||
            plain_length > options_.maximum_object_bytes || segment_count > maximum_object_segment_count)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "The immutable object declares unsupported resource bounds"));
        const auto expected_count = plain_length == 0U ? 0U : (plain_length - 1U) / segment_size + 1U;
        if (segment_count != expected_count || detail::digest_hex(digest) != expected.object_id.value() ||
            object_namespace != expected.object_namespace || schema_version != expected.schema_version ||
            plain_length != expected.byte_length)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_mismatch,
                                                     "The immutable object header does not match its reference"));
        if (index_offset < header_size || index_offset > file_size ||
            index_offset > std::numeric_limits<std::uint64_t>::max() - 4U ||
            segment_count > (std::numeric_limits<std::uint64_t>::max() - index_offset - 4U) / 32U ||
            index_offset + segment_count * 32U + 4U != file_size)
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "The immutable object index has an invalid file boundary"));
        const auto codec_bound = detail::maximum_encoded_size(*codec, segment_size);
        if (!codec_bound)
            return std::unexpected(codec_bound.error());
        const auto index_byte_count = static_cast<std::size_t>(segment_count) * 32U;
        std::vector<std::byte> index_bytes(index_byte_count);
        input.clear();
        input.seekg(static_cast<std::streamoff>(index_offset), std::ios::beg);
        if (!input)
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Unable to seek to the immutable object segment index"));
        if (const auto read = detail::read_exact(input, index_bytes); !read)
            return std::unexpected(read.error());
        std::array<std::byte, 4U> index_crc_bytes{};
        if (const auto read = detail::read_exact(input, index_crc_bytes); !read)
            return std::unexpected(read.error());
        std::size_t crc_cursor{};
        std::uint32_t stored_index_crc{};
        if (!detail::read_little_endian(std::span<const std::byte>{index_crc_bytes}, crc_cursor, stored_index_crc) ||
            detail::crc32_bytes(index_bytes) != stored_index_crc)
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "The immutable object index checksum is invalid"));
        detail::ParsedObjectFile parsed;
        parsed.header = detail::ParsedHeader{
            .reference = ObjectReference{expected.object_id, std::move(object_namespace), schema_version, plain_length},
            .codec = *codec,
            .codec_version = codec_version,
            .segment_size_bytes = segment_size,
            .segment_count = segment_count,
            .index_offset = index_offset,
            .header_size_bytes = header_size};
        parsed.stored_byte_length = file_size;
        parsed.segments.reserve(static_cast<std::size_t>(segment_count));
        std::size_t index_cursor{};
        std::uint64_t expected_plain_offset{};
        std::uint64_t expected_file_offset{header_size};
        for (std::uint64_t index = 0U; index < segment_count; ++index) {
            detail::SegmentIndexEntry entry;
            std::uint32_t reserved{};
            if (!detail::read_little_endian(std::span<const std::byte>{index_bytes}, index_cursor, entry.plain_offset) ||
                !detail::read_little_endian(std::span<const std::byte>{index_bytes}, index_cursor, entry.file_offset) ||
                !detail::read_little_endian(std::span<const std::byte>{index_bytes}, index_cursor, entry.encoded_length) ||
                !detail::read_little_endian(std::span<const std::byte>{index_bytes}, index_cursor, entry.plain_length) ||
                !detail::read_little_endian(std::span<const std::byte>{index_bytes}, index_cursor, entry.plain_crc32) ||
                !detail::read_little_endian(std::span<const std::byte>{index_bytes}, index_cursor, reserved))
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "The immutable object index is truncated"));
            const auto expected_plain_size = static_cast<std::uint32_t>(std::min<std::uint64_t>(
                segment_size, plain_length - expected_plain_offset));
            if (reserved != 0U || entry.plain_offset != expected_plain_offset ||
                entry.file_offset != expected_file_offset || entry.plain_length == 0U ||
                entry.plain_length != expected_plain_size || entry.encoded_length == 0U ||
                entry.encoded_length > *codec_bound || entry.encoded_length > index_offset - expected_file_offset)
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "The immutable object segment index has invalid bounds"));
            expected_plain_offset += entry.plain_length;
            expected_file_offset += entry.encoded_length;
            parsed.segments.push_back(entry);
        }
        if (expected_plain_offset != plain_length || expected_file_offset != index_offset)
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "The immutable object segment index does not cover its payload"));
        return parsed;
    }

    /// Reads and CRC-checks one encoded segment using its already validated offset and output bound.
    /// @param input Open binary object file positioned independently by this method.
    /// @param header Validated format and codec metadata.
    /// @param entry Checked index entry naming the encoded and decoded segment sizes.
    /// @return Canonical plaintext segment or an I/O, decompression, or checksum diagnostic.
    [[nodiscard]] static core::Result<std::vector<std::byte>>
    read_plain_segment(std::ifstream& input, const detail::ParsedHeader& header,
                       const detail::SegmentIndexEntry& entry) {
        std::vector<std::byte> encoded(entry.encoded_length);
        input.clear();
        input.seekg(static_cast<std::streamoff>(entry.file_offset), std::ios::beg);
        if (!input)
            return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                     "Unable to seek to an immutable object segment"));
        if (const auto read = detail::read_exact(input, encoded); !read)
            return std::unexpected(read.error());
        auto plain = detail::decompress_segment(header.codec, encoded, entry.plain_length);
        if (!plain)
            return std::unexpected(plain.error());
        if (detail::crc32_bytes(*plain) != entry.plain_crc32)
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "An immutable object segment failed its CRC-32 check"));
        return plain;
    }

    /// Verifies all segment checksums and the complete plaintext digest without materializing the object at once.
    /// @param path Staged or published object pack to verify.
    /// @param reference Expected object identity, namespace, schema, and length.
    /// @return Verified metadata and physical size, or a structural, checksum, digest, or I/O diagnostic.
    [[nodiscard]] core::Result<VerifiedFile> verify_file(const std::filesystem::path& path,
                                                        const ObjectReference& reference) const {
        const auto parsed = parse_file(path, reference);
        if (!parsed)
            return std::unexpected(parsed.error());
        std::ifstream input(path, std::ios::binary);
        if (!input)
            return std::unexpected(missing_object_error());
        auto digest = detail::create_sha256_context();
        if (!digest)
            return std::unexpected(digest.error());
        for (const auto& entry : parsed->segments) {
            const auto plain = read_plain_segment(input, parsed->header, entry);
            if (!plain)
                return std::unexpected(plain.error());
            if (const auto updated = detail::update_sha256(digest->get(), *plain); !updated)
                return std::unexpected(updated.error());
        }
        const auto observed_id = detail::finish_sha256(digest->get());
        if (!observed_id)
            return std::unexpected(observed_id.error());
        if (*observed_id != reference.object_id)
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "An immutable object failed its full SHA-256 identity check"));
        const ObjectMetadata metadata{parsed->header.reference, parsed->header.codec,
                                      parsed->header.segment_size_bytes, parsed->header.segment_count,
                                      parsed->stored_byte_length};
        return VerifiedFile{metadata};
    }

    /// Converts a caller reference into a namespace/version/digest path only after validating every path component.
    /// @param reference Content identity and domain format namespace/version used by the durable object index.
    /// @return Safe project-local immutable object path.
    [[nodiscard]] std::filesystem::path object_path(const ObjectReference& reference) const {
        const auto digest = reference.object_id.value();
        return root_ / reference.object_namespace / ("v" + std::to_string(reference.schema_version)) /
               digest.substr(0U, 2U) / digest.substr(2U, 2U) / (digest + ".objpack");
    }

    /// Validates caller metadata and ensures a referenced object cannot escape the configured decode bounds.
    /// @param reference Untrusted manifest/event reference to one immutable object.
    /// @return Success or a precise malformed identity, namespace, version, or size diagnostic.
    [[nodiscard]] core::Result<void> validate_reference(const ObjectReference& reference) const {
        if (!detail::valid_namespace(reference.object_namespace) || reference.schema_version == 0U ||
            reference.byte_length > options_.maximum_object_bytes || !detail::digest_bytes(reference.object_id))
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "An immutable object reference is malformed or exceeds its size limit"));
        return {};
    }

    /// Checks whether an optional deterministic test callback requests failure at a publication boundary.
    /// @param point Named storage boundary reached by the writer.
    /// @return True when a test requests the operation to fail at this point.
    [[nodiscard]] bool should_inject(ObjectStoreFaultPoint point) const noexcept {
        if (!fault_injector_)
            return false;
        try {
            return fault_injector_(point);
        } catch (...) {
            return true;
        }
    }

    /// Creates an actionable I/O error for one deliberately injected write interruption.
    /// @param boundary Bounded human-readable stage at which the test interrupted publication.
    /// @return Storage diagnostic stating that an unpublished temporary or post-rename orphan is safe.
    [[nodiscard]] static core::Error injected_failure(std::string_view boundary) {
        return core::Error::make(core::DiagnosticCode::io_failure,
                                 "Injected immutable object failure at " + std::string{boundary},
                                 "Retry the same content; a published but unreferenced immutable object is safe to retain.");
    }

    /// Creates the standard missing/corrupt-object diagnostic without exposing a physical path.
    /// @return Error asking the caller to restore the required object rather than treating it as a cache miss.
    [[nodiscard]] static core::Error missing_object_error() {
        return core::Error::make(core::DiagnosticCode::event_corrupt,
                                 "A referenced immutable object is missing or unreadable",
                                 "Restore the object from a verified project backup before replay or analysis.");
    }

    /// Adds bounded operation/stage context to one storage diagnostic and emits a correlated error record.
    /// @param span Active object-store operation span.
    /// @param operation Bounded operation name: write_stream, read_range, verify, or exists.
    /// @param stage Bounded validation or I/O boundary that failed.
    /// @param error Sanitized diagnostic returned to the caller.
    /// @return The same diagnostic after span and log correlation fields are attached.
    [[nodiscard]] static core::Error fail(telemetry::Span& span, std::string_view operation,
                                          std::string_view stage, core::Error error) {
        span.attribute("recode.storage.object.operation", operation);
        span.attribute("recode.storage.object.failure_stage", stage);
        span.fail(error, stage);
        telemetry::log(telemetry::Severity::error, "storage", "Immutable object operation failed",
                       std::array{telemetry::Field{"recode.storage.object.operation", std::string{operation}},
                                  telemetry::Field{"recode.storage.object.failure_stage", std::string{stage}},
                                  telemetry::Field{"recode.error.code",
                                                   std::string{core::diagnostic_code_name(error.code)}},
                                  telemetry::Field{"recode.error.message", error.message},
                                  telemetry::Field{"recode.error.remediation", error.remediation}});
        return error;
    }

    /// Clamps unsigned sizes to OpenTelemetry's signed integer attribute range.
    /// @param value Unsigned object length, segment count, or range size.
    /// @return Exact value when representable, otherwise the largest signed 64-bit value.
    [[nodiscard]] static std::int64_t bounded_metric(std::uint64_t value) noexcept {
        return static_cast<std::int64_t>(std::min(
            value, static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())));
    }

    /// Project-local root containing immutable namespaces, staging files, and content-addressed packs.
    std::filesystem::path root_;
    /// Bounded codec and object/range limits used before any storage allocation or decompression.
    ObjectStoreOptions options_;
    /// Optional deterministic fault observer used only by object publication tests.
    ObjectStoreFaultInjector fault_injector_;
    /// Protects the byte-capped verified-object LRU shared by concurrent listing and decompiler readers.
    mutable std::mutex verified_object_cache_mutex_;
    /// Verified plaintext entries retained under the process-shared listing cache budget.
    mutable std::unordered_map<std::string, VerifiedObjectCacheSlot> verified_object_cache_;
    /// Least-recently-used order; entries held by active readers survive map eviction through shared ownership.
    mutable std::list<std::string> verified_object_cache_lru_;
    /// Local cap of cached verified bytes, independent of the project's function count.
    mutable std::uint64_t verified_object_cache_bytes_{};
    /// Synchronizes partial-segment cache entries shared by concurrent instruction-memory readers.
    mutable std::mutex verified_object_segment_cache_mutex_;
    /// Independently verified segments retained under a 16 MiB per-store LRU.
    mutable std::unordered_map<std::string, VerifiedObjectSegmentCacheSlot> verified_object_segment_cache_;
    /// Least-recently used order for `verified_object_segment_cache_`.
    mutable std::list<std::string> verified_object_segment_cache_lru_;
    /// Resident bytes retained in the bounded partial-segment LRU.
    mutable std::uint64_t verified_object_segment_cache_bytes_{};
    /// Synchronizes parsed headers and indexes reused by repeated short reads of one immutable object.
    mutable std::mutex parsed_object_file_cache_mutex_;
    /// Parsed pack metadata retained under an 8 MiB/4,096-entry shared-budget-accounted LRU.
    mutable std::unordered_map<std::string, ParsedObjectFileCacheSlot> parsed_object_file_cache_;
    /// Least-recently used order for `parsed_object_file_cache_`.
    mutable std::list<std::string> parsed_object_file_cache_lru_;
    /// Accounted resident bytes in the parsed object metadata cache.
    mutable std::uint64_t parsed_object_file_cache_bytes_{};
    /// Serializes only the final same-process check-and-rename window across independent store instances.
    inline static std::mutex publication_mutex_;
};

} // namespace recode::runtime::storage::objects
