// Module purpose: Finds embedded media signatures in initialized PE memory, checks candidates with bounded
// format-specific parsers, and records ranges that the shared listing can accept. The analyzer owns parser and length
// rules, including documented format limitations, while leaving data ownership, bookmarks, and reanalysis to
// AnalysisContext.

export module analyzer_embedded_media;

import analyzer;
import recode.observability.telemetry;
import std;

/// Owns the Embedded Media analyzer declaration and implementation.
export namespace recode::analyzer {
class EmbeddedMediaAnalyzer final : public Analyzer {
public:
    /// Applies PngResource's maximum accepted chunk-size limit.
    /// @param length Unsigned chunk payload length decoded from the big-endian PNG header.
    /// @return True when the length does not exceed Ghidra's 10 MiB limit.
    [[nodiscard]] static bool is_png_chunk_length_supported(std::uint32_t length) noexcept;

    /// Matches the minimum byte signatures registered by Ghidra's media searcher.
    /// @param bytes Candidate bytes beginning at a possible media signature.
    /// @return True when at least one original fixed or masked search pattern matches.
    [[nodiscard]] static bool matches_media_search_signature(std::span<const std::uint8_t> bytes) noexcept;

    /// Converts the raw PE-language AIFF size field to Ghidra's positive dynamic total length.
    /// @param raw_size Unsigned bit pattern read little-endian from the AIFF FORM size field.
    /// @return The signed-int-compatible FORM size plus its eight-byte header, or no value if Ghidra rejects it.
    [[nodiscard]] static std::optional<std::uint32_t> checked_aiff_total_length(std::uint32_t raw_size) noexcept;

    /// Computes the WAVE dynamic length from a candidate beginning at a WAVE signature.
    /// @param bytes Candidate bytes, including the complete WAVE search signature and size field.
    /// @return The positive signed-int-compatible RIFF length plus its eight-byte header, if it fits the span.
    [[nodiscard]] static std::optional<std::uint32_t> wave_dynamic_length(std::span<const std::uint8_t> bytes);

    /// Computes the AIFF dynamic length from a candidate beginning at an AIFF/AIFC signature.
    /// @param bytes Candidate bytes, including the complete FORM header and declared payload.
    /// @return The valid dynamic length, or no value when the field or its backing span is invalid.
    [[nodiscard]] static std::optional<std::uint32_t> aiff_dynamic_length(std::span<const std::uint8_t> bytes);

    /// Returns the EmbeddedMediaAnalyzer name and block-analysis priority.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override;

    /// Searches loaded initialized memory for media candidates accepted by the local format parsers.
    void analyze(AnalysisContext&, std::span<const AnalysisEvent>, CancellationToken&) override;
};
} // namespace recode::analyzer

namespace recode::analyzer {
namespace telemetry = recode::observability::telemetry;
namespace {

/// Describes one media datatype match before it is applied to the listing model.
struct MediaMatch {
    std::string type;
    std::string name;
    std::uint32_t size{};
};

/// Reads a little-endian unsigned integer from a media payload.
[[nodiscard]] std::optional<std::uint32_t> read_le32(std::span<const std::uint8_t> bytes, std::size_t offset) {
    if (offset > bytes.size() || bytes.size() - offset < 4U) {
        return std::nullopt;
    }
    return static_cast<std::uint32_t>(bytes[offset]) | (static_cast<std::uint32_t>(bytes[offset + 1U]) << 8U) |
           (static_cast<std::uint32_t>(bytes[offset + 2U]) << 16U) |
           (static_cast<std::uint32_t>(bytes[offset + 3U]) << 24U);
}

/// Reads a big-endian unsigned integer from a media payload.
[[nodiscard]] std::optional<std::uint32_t> read_be32(std::span<const std::uint8_t> bytes, std::size_t offset) {
    if (offset > bytes.size() || bytes.size() - offset < 4U) {
        return std::nullopt;
    }
    return (static_cast<std::uint32_t>(bytes[offset]) << 24U) |
           (static_cast<std::uint32_t>(bytes[offset + 1U]) << 16U) |
           (static_cast<std::uint32_t>(bytes[offset + 2U]) << 8U) | static_cast<std::uint32_t>(bytes[offset + 3U]);
}

/// Calculates the PNG CRC used by PngResource when validating chunks.
[[nodiscard]] std::uint32_t crc32(std::span<const std::uint8_t> bytes) {
    std::uint32_t value = 0xffffffffU;
    for (const std::uint8_t byte : bytes) {
        value ^= byte;
        for (int bit = 0; bit < 8; ++bit) {
            value = (value >> 1U) ^ (0xedb88320U & static_cast<std::uint32_t>(-(value & 1U)));
        }
    }
    return ~value;
}

/// Validates a GIF resource and returns its dynamic data length.
[[nodiscard]] std::optional<std::uint32_t> gif_length(std::span<const std::uint8_t> bytes) {
    if (bytes.size() < 13U || std::memcmp(bytes.data(), "GIF", 3U) != 0 || bytes[3] != '8' ||
        (bytes[4] != '7' && bytes[4] != '9') || bytes[5] != 'a') {
        return std::nullopt;
    }
    std::size_t cursor = 13U;
    const std::uint8_t screen_flags = bytes[10];
    if ((screen_flags & 0x80U) != 0U) {
        const std::size_t entries = std::size_t{1} << ((screen_flags & 0x07U) + 1U);
        if (entries > (bytes.size() - cursor) / 3U) {
            return std::nullopt;
        }
        cursor += entries * 3U;
    }
    while (cursor < bytes.size()) {
        const std::uint8_t introducer = bytes[cursor++];
        if (introducer == 0x3bU) {
            return static_cast<std::uint32_t>(cursor);
        }
        if (introducer == 0x21U) {
            if (cursor >= bytes.size()) {
                return std::nullopt;
            }
            ++cursor;
            while (true) {
                if (cursor >= bytes.size()) {
                    return std::nullopt;
                }
                const std::size_t block_size = bytes[cursor++];
                if (block_size == 0U) {
                    break;
                }
                if (block_size > bytes.size() - cursor) {
                    return std::nullopt;
                }
                cursor += block_size;
            }
            continue;
        }
        if (introducer != 0x2cU || bytes.size() - cursor < 9U) {
            return std::nullopt;
        }
        const std::uint8_t image_flags = bytes[cursor + 8U];
        cursor += 9U;
        if ((image_flags & 0x80U) != 0U) {
            const std::size_t entries = std::size_t{1} << ((image_flags & 0x07U) + 1U);
            if (entries > (bytes.size() - cursor) / 3U) {
                return std::nullopt;
            }
            cursor += entries * 3U;
        }
        if (cursor >= bytes.size()) {
            return std::nullopt;
        }
        ++cursor;
        while (true) {
            if (cursor >= bytes.size()) {
                return std::nullopt;
            }
            const std::size_t block_size = bytes[cursor++];
            if (block_size == 0U) {
                break;
            }
            if (block_size > bytes.size() - cursor) {
                return std::nullopt;
            }
            cursor += block_size;
        }
    }
    return std::nullopt;
}

/// Validates PNG chunks, including their bounded lengths and CRC values.
[[nodiscard]] std::optional<std::uint32_t> png_length(std::span<const std::uint8_t> bytes) {
    constexpr std::array<std::uint8_t, 8> magic{0x89U, 0x50U, 0x4eU, 0x47U, 0x0dU, 0x0aU, 0x1aU, 0x0aU};
    if (bytes.size() < magic.size() || !std::equal(magic.begin(), magic.end(), bytes.begin())) {
        return std::nullopt;
    }
    std::size_t cursor = magic.size();
    while (cursor < bytes.size()) {
        const auto length = read_be32(bytes, cursor);
        if (!length || !EmbeddedMediaAnalyzer::is_png_chunk_length_supported(*length) || bytes.size() - cursor < 12U ||
            *length > bytes.size() - cursor - 12U) {
            return std::nullopt;
        }
        const std::size_t chunk_end = cursor + 12U + *length;
        if (chunk_end > bytes.size()) {
            return std::nullopt;
        }
        const auto stored_crc = read_be32(bytes, cursor + 8U + *length);
        if (!stored_crc) {
            return std::nullopt;
        }
        const auto crc_input = bytes.subspan(cursor + 4U, 4U + *length);
        if (crc32(crc_input) != *stored_crc) {
            return std::nullopt;
        }
        const bool end = bytes[cursor + 4U] == 'I' && bytes[cursor + 5U] == 'E' && bytes[cursor + 6U] == 'N' &&
                         bytes[cursor + 7U] == 'D';
        cursor = chunk_end;
        if (end) {
            return static_cast<std::uint32_t>(cursor);
        }
    }
    return std::nullopt;
}

/// Returns the JPEG marker-derived extent while retaining the documented gap from ImageIO decoding.
/// @param bytes Candidate suffix beginning at a JFIF search match.
/// @return Bytes through the first EOI after SOS, or no value if that marker sequence is absent.
[[nodiscard]] std::optional<std::uint32_t> jpeg_length(std::span<const std::uint8_t> bytes) {
    // The analyzer's masked JFIF search does not constrain bytes 2..5; ImageIO validates the stream later.
    if (bytes.size() < 11U || bytes[0] != 0xffU || bytes[1] != 0xd8U || bytes[6] != 'J' || bytes[7] != 'F' ||
        bytes[8] != 'I' || bytes[9] != 'F' || bytes[10] != 0U) {
        return std::nullopt;
    }
    bool scan_seen = false;
    for (std::size_t index = 2U; index + 1U < bytes.size(); ++index) {
        if (bytes[index] != 0xffU) {
            continue;
        }
        const auto marker = bytes[index + 1U];
        scan_seen = scan_seen || marker == 0xdaU;
        if (marker == 0xd9U && scan_seen) {
            return static_cast<std::uint32_t>(index + 2U);
        }
    }
    return std::nullopt;
}

/// Applies WAVE's signed little-endian Java-int size calculation and validates the available range.
/// @param bytes Candidate suffix beginning at the WAVE signature.
/// @return Positive dynamic length if the Java int result fits the span; otherwise no value.
[[nodiscard]] std::optional<std::uint32_t> wave_length(std::span<const std::uint8_t> bytes) {
    if (bytes.size() < 15U || std::memcmp(bytes.data(), "RIFF", 4U) != 0 ||
        std::memcmp(bytes.data() + 8U, "WAVEfmt", 7U) != 0) {
        return std::nullopt;
    }
    const auto raw_payload = read_le32(bytes, 4U);
    if (!raw_payload) {
        return std::nullopt;
    }
    const auto payload = std::bit_cast<std::int32_t>(*raw_payload);
    const auto total = static_cast<std::int64_t>(payload) + 8;
    // CodeManager rejects a non-positive dynamic length; widening first prevents Java-int wraparound.
    if (total <= 0 || total > std::numeric_limits<std::int32_t>::max() ||
        static_cast<std::uint64_t>(total) > bytes.size()) {
        return std::nullopt;
    }
    return static_cast<std::uint32_t>(total);
}

/// Computes the dynamic length using Ghidra's track-count scan and bounded chunk traversal.
[[nodiscard]] std::optional<std::uint32_t> midi_length(std::span<const std::uint8_t> bytes) {
    if (bytes.size() < 18U || std::memcmp(bytes.data(), "MThd", 4U) != 0 ||
        std::memcmp(bytes.data() + 14U, "MTrk", 4U) != 0) {
        // The analyzer's original 18-byte search pattern requires the first track chunk immediately after MThd.
        return std::nullopt;
    }
    const auto header_length = read_be32(bytes, 4U);
    if (!header_length || *header_length != 6U || bytes.size() < 8U + *header_length) {
        return std::nullopt;
    }
    std::size_t remaining_tracks = (static_cast<std::size_t>(bytes[10]) << 8U) | bytes[11];
    std::size_t cursor = 14U;
    std::size_t computed_length = 14U;
    while (remaining_tracks != 0U) {
        if (bytes.size() - cursor < 8U) {
            return std::nullopt;
        }
        const bool is_track = std::memcmp(bytes.data() + cursor, "MTrk", 4U) == 0;
        const auto length = read_be32(bytes, cursor + 4U);
        if (!length || *length > bytes.size() - cursor - 8U) {
            return std::nullopt;
        }
        const std::size_t chunk_size = 8U + static_cast<std::size_t>(*length);
        if (chunk_size > std::numeric_limits<std::uint32_t>::max() - computed_length) {
            return std::nullopt;
        }
        computed_length += chunk_size;
        cursor += chunk_size;
        // MIDIDataType advances across any bounded chunk, but only MTrk
        // chunks satisfy the header's declared track count.
        if (is_track) {
            --remaining_tracks;
        }
    }
    return static_cast<std::uint32_t>(computed_length);
}

/// Validates an AU header whose offsets and lengths are big-endian.
[[nodiscard]] std::optional<std::uint32_t> au_length(std::span<const std::uint8_t> bytes) {
    if (bytes.size() < 12U || std::memcmp(bytes.data(), ".snd", 4U) != 0) {
        return std::nullopt;
    }
    const auto offset = read_be32(bytes, 4U);
    const auto length = read_be32(bytes, 8U);
    if (!offset || !length || *offset > std::numeric_limits<std::uint32_t>::max() - *length ||
        static_cast<std::uint64_t>(*offset) + *length > bytes.size()) {
        return std::nullopt;
    }
    return *offset + *length;
}

/// Validates an AIFF/AIFC FORM header using the active PE language's field byte order.
/// @param bytes Candidate suffix beginning at an AIFF/AIFC signature.
/// @return Signed-int-compatible positive total length if it fits the span; otherwise no value.
[[nodiscard]] std::optional<std::uint32_t> aiff_length(std::span<const std::uint8_t> bytes) {
    if (bytes.size() < 12U || std::memcmp(bytes.data(), "FORM", 4U) != 0 ||
        (std::memcmp(bytes.data() + 8U, "AIFF", 4U) != 0 && std::memcmp(bytes.data() + 8U, "AIFC", 4U) != 0)) {
        return std::nullopt;
    }
    // Ghidra's AIFFDataType reads a signed language-endian int; this PE port's language is little-endian.
    const auto raw_length = read_le32(bytes, 4U);
    if (!raw_length) {
        return std::nullopt;
    }
    const auto total = EmbeddedMediaAnalyzer::checked_aiff_total_length(*raw_length);
    if (!total || *total > bytes.size()) {
        return std::nullopt;
    }
    return total;
}

/// Quickly rejects byte positions that cannot begin any supported media container.
/// @param bytes Candidate suffix beginning at the current mapped address.
/// @return True when at least one Ghidra search pattern's exact minimum signature matches.
[[nodiscard]] bool media_search_signature_matches(std::span<const std::uint8_t> bytes) noexcept {
    constexpr std::array<std::uint8_t, 8> png_signature{0x89U, 0x50U, 0x4eU, 0x47U, 0x0dU, 0x0aU, 0x1aU, 0x0aU};
    if (bytes.size() >= 6U &&
        (std::memcmp(bytes.data(), "GIF87a", 6U) == 0 || std::memcmp(bytes.data(), "GIF89a", 6U) == 0)) {
        return true;
    }
    if (bytes.size() >= png_signature.size() && std::equal(png_signature.begin(), png_signature.end(), bytes.begin())) {
        return true;
    }
    // Ghidra masks JPEG bytes 2..5; only SOI and the fixed JFIF marker bytes participate in this search.
    if (bytes.size() >= 11U && bytes[0] == 0xffU && bytes[1] == 0xd8U && bytes[6] == 'J' && bytes[7] == 'F' &&
        bytes[8] == 'I' && bytes[9] == 'F' && bytes[10] == 0U) {
        return true;
    }
    // WAVE's registered signature is fifteen bytes; the following byte belongs to dynamic-length data.
    if (bytes.size() >= 15U && std::memcmp(bytes.data(), "RIFF", 4U) == 0 &&
        std::memcmp(bytes.data() + 8U, "WAVEfmt", 7U) == 0) {
        return true;
    }
    if (bytes.size() >= 18U && std::memcmp(bytes.data(), "MThd", 4U) == 0 &&
        std::memcmp(bytes.data() + 14U, "MTrk", 4U) == 0) {
        return true;
    }
    // AU search matches its four-byte magic; the datatype reads its length fields separately.
    if (bytes.size() >= 4U && std::memcmp(bytes.data(), ".snd", 4U) == 0) {
        return true;
    }
    return bytes.size() >= 12U && std::memcmp(bytes.data(), "FORM", 4U) == 0 &&
           (std::memcmp(bytes.data() + 8U, "AIFF", 4U) == 0 || std::memcmp(bytes.data() + 8U, "AIFC", 4U) == 0);
}

/// Returns every native media parser result at one mapped address; JPEG results are not ImageIO-equivalent.
[[nodiscard]] std::vector<MediaMatch> identify_media(std::span<const std::uint8_t> bytes) {
    std::vector<MediaMatch> matches;
    const auto add = [&](std::string type, std::string name, std::optional<std::uint32_t> length) {
        if (length && *length != 0U) {
            matches.push_back(MediaMatch{std::move(type), std::move(name), *length});
        }
    };
    if (bytes.size() >= 6U && std::memcmp(bytes.data(), "GIF87a", 6U) == 0) {
        add("GIF-Image", "GIF 87", gif_length(bytes));
    } else if (bytes.size() >= 6U && std::memcmp(bytes.data(), "GIF89a", 6U) == 0) {
        add("GIF-Image", "GIF 89", gif_length(bytes));
    }
    add("PNG-Image", "PNG", png_length(bytes));
    add("JPEG-Image", "JPEG", jpeg_length(bytes));
    add("WAVE-Sound", "WAVE", wave_length(bytes));
    add("MIDI-Score", "MIDI", midi_length(bytes));
    add("AU-Sound", "AU", au_length(bytes));
    add("AIFF-Sound", "AIFF", aiff_length(bytes));
    return matches;
}

/// Reports whether the native listing already owns an address as code or data.
[[nodiscard]] bool is_defined(const AnalysisContext& context, Address address) {
    for (const auto& [start, record] : context.instructions()) {
        if (address >= start && address < start + record.instruction.length) {
            return true;
        }
    }
    for (const auto& [start, data] : context.data()) {
        if (address >= start && address < start + data.size) {
            return true;
        }
    }
    return false;
}

} // namespace

bool EmbeddedMediaAnalyzer::is_png_chunk_length_supported(std::uint32_t length) noexcept {
    // PngResource rejects oversized lengths before allocating the chunk payload buffer.
    constexpr std::uint32_t maximum_chunk_size = 10U * 1024U * 1024U;
    return length <= maximum_chunk_size;
}

/// Provides the exact registered search predicate to analyzer code and bounded unit tests.
/// @param bytes Candidate bytes beginning at a possible media signature.
/// @return True when a registered fixed or masked signature matches.
bool EmbeddedMediaAnalyzer::matches_media_search_signature(std::span<const std::uint8_t> bytes) noexcept {
    return media_search_signature_matches(bytes);
}

/// Converts a Java-language signed AIFF field into the total length without overflowing signed arithmetic.
/// @param raw_size Unsigned bit pattern from the little-endian AIFF FORM field.
/// @return Total size when Java's positive int range permits it; otherwise no value.
std::optional<std::uint32_t> EmbeddedMediaAnalyzer::checked_aiff_total_length(std::uint32_t raw_size) noexcept {
    const auto signed_size = std::bit_cast<std::int32_t>(raw_size);
    // AIFFDataType rejects signed non-positive sizes; CodeManager rejects a wrapped/non-positive int length.
    if (signed_size <= 0 || signed_size > std::numeric_limits<std::int32_t>::max() - 8) {
        return std::nullopt;
    }
    return static_cast<std::uint32_t>(signed_size + 8);
}

/// Exposes the pure WAVE length rule to focused parser tests and analyzer-side callers.
/// @param bytes Candidate suffix beginning at a WAVE signature.
/// @return Dynamic data length when the signed field and backing span are valid.
std::optional<std::uint32_t> EmbeddedMediaAnalyzer::wave_dynamic_length(std::span<const std::uint8_t> bytes) {
    return wave_length(bytes);
}

/// Exposes the pure AIFF length rule to focused parser tests and analyzer-side callers.
/// @param bytes Candidate suffix beginning at an AIFF/AIFC signature.
/// @return Dynamic data length when the signed field and backing span are valid.
std::optional<std::uint32_t> EmbeddedMediaAnalyzer::aiff_dynamic_length(std::span<const std::uint8_t> bytes) {
    return aiff_length(bytes);
}

/// Returns the Embedded Media analyzer priority and memory-event contract.
AnalyzerDescriptor EmbeddedMediaAnalyzer::descriptor() const {
    return {"Embedded Media", 200, {EventKind::memory_added}, {}};
}

/// Scans each initialized PE region once and applies locally accepted media candidates without copying each suffix.
/// @param context Mutable analysis listing that owns mapped memory and receives accepted media records.
/// @param events Events that triggered this pass; ignored because detection scans every initialized region.
/// @param cancellation Cooperative stop token checked during each region scan.
/// @sideeffect Adds validated media data and optional analysis bookmarks to context.
/// @invariant Candidate spans begin at the same offset in the copied region as their preferred virtual addresses.
void EmbeddedMediaAnalyzer::analyze(AnalysisContext& context, std::span<const AnalysisEvent>,
                                    CancellationToken& cancellation) {
    // Ported from Ghidra:
    // Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/EmbeddedMediaAnalyzer.java
    // Relevant methods: added(), addByteSearchPattern(), and the media Dynamic datatype contracts in
    // Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/.
    telemetry::Span span{"analyzer.embedded_media", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "analyzer"};
    span.attribute("recode.analyzer.enabled", context.options().embedded_media);
    span.attribute("recode.analyzer.memory_region_count",
                   static_cast<std::int64_t>(context.image().memory_regions().size()));
    std::size_t eligible_regions{};
    std::size_t initialized_bytes{};
    std::size_t visited_addresses{};
    std::size_t read_calls{};
    std::size_t bytes_copied{};
    std::size_t read_failures{};
    std::size_t already_defined_addresses{};
    std::size_t recognizer_attempts{};
    std::size_t candidate_signatures{};
    std::size_t malformed_or_truncated_matches{};
    std::size_t out_of_region_matches{};
    std::size_t duplicate_records{};
    std::size_t media_added{};
    std::size_t bookmarks_added{};
    std::map<std::string, std::size_t> candidates_by_family;
    bool cancelled = false;
    if (!context.options().embedded_media) {
        span.result("disabled");
        return;
    }
    for (const auto& region : context.image().memory_regions()) {
        if (cancellation.is_cancelled()) {
            cancelled = true;
            break;
        }
        if (!region.initialized || region.size == 0U) {
            continue;
        }
        ++eligible_regions;
        initialized_bytes += static_cast<std::size_t>(std::min<std::uint64_t>(
            region.size, std::numeric_limits<std::size_t>::max() - initialized_bytes));
        // read_memory returns an owned copy; doing this once avoids allocating and copying the entire remaining
        // section at every byte offset while preserving the parser's original suffix-bounded view.
        ++read_calls;
        const auto region_bytes = context.image().read_memory(region.start, region.size);
        if (!region_bytes) {
            ++read_failures;
            continue;
        }
        bytes_copied += region_bytes->size();
        const std::span<const std::uint8_t> bytes{*region_bytes};
        for (std::size_t offset = 0; offset < bytes.size(); ++offset) {
            if (cancellation.is_cancelled()) {
                cancelled = true;
                break;
            }
            ++visited_addresses;
            const auto candidate_bytes = bytes.subspan(offset);
            // Format parsers only need to run at exact signatures; this keeps the byte scan linear in region size.
            if (!EmbeddedMediaAnalyzer::matches_media_search_signature(candidate_bytes)) {
                continue;
            }
            ++recognizer_attempts;
            const Address address = region.start + static_cast<std::uint64_t>(offset);
            if (is_defined(context, address)) {
                ++already_defined_addresses;
                continue;
            }
            const auto matches = identify_media(candidate_bytes);
            for (const auto& match : matches) {
                ++candidate_signatures;
                ++candidates_by_family[match.name];
                if (match.size > candidate_bytes.size()) {
                    ++malformed_or_truncated_matches;
                    continue;
                }
                if (context.image().find_memory_region(address, match.size) == std::nullopt) {
                    ++out_of_region_matches;
                    continue;
                }
                if (!context.add_embedded_media(EmbeddedMediaRecord{address, match.size, match.type, true})) {
                    ++duplicate_records;
                    continue;
                }
                ++media_added;
                if (context.options().create_analysis_bookmarks) {
                    bookmarks_added += context.add_bookmark(
                                           Bookmark{address, "Embedded Media", "Found " + match.name + " Embedded Media"})
                                           ? 1U
                                           : 0U;
                }
                break;
            }
        }
        if (cancelled)
            break;
    }
    span.attribute("recode.analyzer.eligible_region_count", static_cast<std::int64_t>(eligible_regions));
    span.attribute("recode.analyzer.initialized_bytes", static_cast<std::int64_t>(initialized_bytes));
    span.attribute("recode.analyzer.visited_addresses", static_cast<std::int64_t>(visited_addresses));
    span.attribute("recode.analyzer.read_calls", static_cast<std::int64_t>(read_calls));
    span.attribute("recode.analyzer.bytes_copied", static_cast<std::int64_t>(bytes_copied));
    span.attribute("recode.analyzer.read_failures", static_cast<std::int64_t>(read_failures));
    span.attribute("recode.analyzer.already_defined_addresses", static_cast<std::int64_t>(already_defined_addresses));
    span.attribute("recode.analyzer.recognizer_attempts", static_cast<std::int64_t>(recognizer_attempts));
    span.attribute("recode.analyzer.candidate_signatures", static_cast<std::int64_t>(candidate_signatures));
    span.attribute("recode.analyzer.malformed_or_truncated_matches",
                   static_cast<std::int64_t>(malformed_or_truncated_matches));
    span.attribute("recode.analyzer.out_of_region_matches", static_cast<std::int64_t>(out_of_region_matches));
    span.attribute("recode.analyzer.duplicate_records", static_cast<std::int64_t>(duplicate_records));
    span.attribute("recode.analyzer.media_added", static_cast<std::int64_t>(media_added));
    span.attribute("recode.analyzer.bookmarks_added", static_cast<std::int64_t>(bookmarks_added));
    span.attribute("recode.analyzer.cancelled", cancelled);
    for (const auto& [family, count] : candidates_by_family) {
        const auto family_attribute = "recode.analyzer.candidate_family." + family;
        span.attribute(family_attribute, static_cast<std::int64_t>(count));
    }
    const auto outcome = cancelled ? "cancelled" : media_added != 0U ? "media_added" : "no_match";
    span.result(outcome);
    telemetry::log(cancelled || read_failures != 0U ? telemetry::Severity::warning
                                                    : media_added != 0U ? telemetry::Severity::info
                                                                        : telemetry::Severity::debug,
                   "analyzer", "Embedded media scan completed",
                   std::array{telemetry::Field{"recode.analyzer.result", std::string{outcome}},
                              telemetry::Field{"recode.analyzer.visited_addresses",
                                               static_cast<std::int64_t>(visited_addresses)},
                              telemetry::Field{"recode.analyzer.bytes_copied",
                                               static_cast<std::int64_t>(bytes_copied)},
                              telemetry::Field{"recode.analyzer.media_added", static_cast<std::int64_t>(media_added)},
                              telemetry::Field{"recode.analyzer.read_failures",
                                               static_cast<std::int64_t>(read_failures)}});
}

} // namespace recode::analyzer
