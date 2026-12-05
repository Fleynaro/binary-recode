// Module purpose: This module stores durable function dependencies and portable decompilation artifacts. Access paths
// are normalized into ordered segments so nested fields, pointer steps, and array indexes have no fixed depth limit.
module;

#include <zstd.h>
#include <nlohmann/json.hpp>

export module recode.runtime.decompilation_index.index;

import std;
import recode.core;
import recode.core.digest;
import recode.observability.telemetry;
import recode.runtime.storage.sqlite_connection;

namespace dependency_index_detail {

namespace core = recode::core;

/// Parses an unsigned SQLite text value without accepting a signed, partial, or overflowing representation.
/// @param text Decimal value returned by the runtime sidecar.
/// @param label Bounded field label used in a storage diagnostic.
/// @return Parsed value or a projection diagnostic for malformed persisted state.
[[nodiscard]] core::Result<std::uint64_t> parse_u64(std::string_view text, std::string_view label) {
    std::uint64_t value{};
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
    if (error != std::errc{} || end != text.data() + text.size())
        return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                 "Runtime dependency database contains an invalid " +
                                                     std::string(label)));
    return value;
}

/// Parses one signed decimal SQLite value without accepting a partial representation.
/// @param text Numeric text returned by the runtime sidecar.
/// @param label Field label used to identify malformed persisted state.
/// @return Parsed signed value or a projection diagnostic.
[[nodiscard]] core::Result<std::int64_t> parse_i64(std::string_view text, std::string_view label) {
    std::int64_t value{};
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
    if (error != std::errc{} || end != text.data() + text.size())
        return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                 "Runtime dependency database contains an invalid " +
                                                     std::string(label)));
    return value;
}

/// Serializes optional source-artifact metadata into a stable, bounded SQLite text value.
[[nodiscard]] core::Result<std::string> serialize_artifact_metadata(
    const std::optional<core::SourceFileArtifactMetadata>& metadata) {
    if (!metadata)
        return std::string{"{}"};
    const auto& value = *metadata;
    if (value.kind.empty() || value.kind.size() > 128U || value.owner_id.empty() || value.owner_id.size() > 4096U ||
        value.artifact_name.empty() || value.artifact_name.size() > 4096U || value.address_space.empty() ||
        value.address_space.size() > 4096U || value.range_begin_offset >= value.range_end_offset ||
        value.part_index == 0U || value.part_count < value.part_index || value.part_count > 16'384U)
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Source artifact metadata is outside its supported bounds"));
    const nlohmann::json json{{"kind", value.kind},
                              {"ownerId", value.owner_id},
                              {"artifactName", value.artifact_name},
                              {"addressSpace", value.address_space},
                              {"ownerStartOffset", value.owner_start_offset},
                              {"rangeBeginOffset", value.range_begin_offset},
                              {"rangeEndOffset", value.range_end_offset},
                              {"partIndex", value.part_index},
                              {"partCount", value.part_count}};
    return json.dump();
}

/// Parses and validates optional source-artifact metadata read from the generic source-file state row.
[[nodiscard]] core::Result<std::optional<core::SourceFileArtifactMetadata>>
parse_artifact_metadata(std::string_view text) {
    const auto json = nlohmann::json::parse(text, nullptr, false);
    if (json.is_discarded() || !json.is_object())
        return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                 "Runtime source-file artifact metadata is malformed"));
    if (json.empty())
        return std::optional<core::SourceFileArtifactMetadata>{};
    if (!json.contains("kind") || !json["kind"].is_string() || !json.contains("ownerId") ||
        !json["ownerId"].is_string() || !json.contains("artifactName") || !json["artifactName"].is_string() ||
        !json.contains("addressSpace") || !json["addressSpace"].is_string() ||
        !json.contains("ownerStartOffset") || !json["ownerStartOffset"].is_number_unsigned() ||
        !json.contains("rangeBeginOffset") || !json["rangeBeginOffset"].is_number_unsigned() ||
        !json.contains("rangeEndOffset") || !json["rangeEndOffset"].is_number_unsigned() ||
        !json.contains("partIndex") || !json["partIndex"].is_number_unsigned() ||
        !json.contains("partCount") || !json["partCount"].is_number_unsigned())
        return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                 "Runtime source-file artifact metadata has missing fields"));
    core::SourceFileArtifactMetadata result;
    result.kind = json["kind"].get<std::string>();
    result.owner_id = json["ownerId"].get<std::string>();
    result.artifact_name = json["artifactName"].get<std::string>();
    result.address_space = json["addressSpace"].get<std::string>();
    result.owner_start_offset = json["ownerStartOffset"].get<std::uint64_t>();
    result.range_begin_offset = json["rangeBeginOffset"].get<std::uint64_t>();
    result.range_end_offset = json["rangeEndOffset"].get<std::uint64_t>();
    const auto part_index = json["partIndex"].get<std::uint64_t>();
    const auto part_count = json["partCount"].get<std::uint64_t>();
    if (result.kind.empty() || result.kind.size() > 128U || result.owner_id.empty() || result.owner_id.size() > 4096U ||
        result.artifact_name.empty() || result.artifact_name.size() > 4096U || result.address_space.empty() ||
        result.address_space.size() > 4096U || result.range_begin_offset >= result.range_end_offset ||
        part_index == 0U || part_index > 16'384U || part_count < part_index || part_count > 16'384U)
        return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                 "Runtime source-file artifact metadata is outside its bounds"));
    result.part_index = static_cast<std::uint32_t>(part_index);
    result.part_count = static_cast<std::uint32_t>(part_count);
    return std::optional<core::SourceFileArtifactMetadata>{std::move(result)};
}

/// Converts a dependency entity discriminator to its stable SQLite spelling.
/// @param kind Strongly typed entity category carried by an index row.
/// @return Versioned storage spelling that remains stable across restarts.
[[nodiscard]] constexpr std::string_view entity_kind_name(std::uint8_t kind) noexcept {
    constexpr std::array names{"function", "global_symbol", "data_type", "structure_field", "enum_value",
                               "function_parameter", "function_return", "memory_region", "call_target", "other",
                               "namespace_id"};
    return kind < names.size() ? names[kind] : "other";
}

/// Converts an address-backed global ID into the memory-region spelling used by unresolved access edges.
/// @param entity_id Stable global identity such as `global.ram.0x140017AB4`.
/// @return Canonical `space:0xoffset` key, or no alias for non-address-backed or malformed identities.
[[nodiscard]] std::optional<std::string> memory_region_alias_for_global_symbol(std::string_view entity_id) {
    constexpr std::string_view prefix{"global."};
    if (!entity_id.starts_with(prefix))
        return std::nullopt;
    const auto address_marker = entity_id.rfind(".0x") != std::string_view::npos ? entity_id.rfind(".0x")
                                                                                : entity_id.rfind(".0X");
    if (address_marker == std::string_view::npos || address_marker <= prefix.size() ||
        address_marker + 3U >= entity_id.size())
        return std::nullopt;

    const auto address_digits = entity_id.substr(address_marker + 3U);
    std::uint64_t offset{};
    const auto [parsed_end, parse_error] = std::from_chars(address_digits.data(),
                                                           address_digits.data() + address_digits.size(), offset, 16);
    if (parse_error != std::errc{} || parsed_end != address_digits.data() + address_digits.size())
        return std::nullopt;

    std::array<char, 16U> formatted_offset{};
    const auto [formatted_end, format_error] =
        std::to_chars(formatted_offset.data(), formatted_offset.data() + formatted_offset.size(), offset, 16);
    if (format_error != std::errc{})
        return std::nullopt;
    const auto space_name = entity_id.substr(prefix.size(), address_marker - prefix.size());
    return std::string{space_name} + ":0x" + std::string{formatted_offset.data(), formatted_end};
}

/// Converts a dependency coverage discriminator to the stable SQLite spelling.
/// @param coverage Coverage state supplied by the extractor.
/// @return Persisted status that distinguishes certified rows from incomplete extraction.
[[nodiscard]] constexpr std::string_view coverage_name(std::uint8_t coverage) noexcept {
    constexpr std::array names{"complete", "partial", "unknown"};
    return coverage < names.size() ? names[coverage] : "unknown";
}

/// Converts an access path discriminator to its stable SQLite spelling.
/// @param kind Segment category within an ordered access expression.
/// @return Persisted segment name understood by later schema versions.
[[nodiscard]] constexpr std::string_view path_segment_name(std::uint8_t kind) noexcept {
    constexpr std::array names{"field", "pointer_dereference", "array_index"};
    return kind < names.size() ? names[kind] : "array_index";
}

/// Builds an unambiguous length-prefixed digest input from portable artifact components.
/// @param artifact Serialized generated artifact JSON.
/// @param cfg Serialized decoded CFG JSON.
/// @param dfg Serialized high-P-Code/DFG JSON.
/// @param inferred_prototype Serialized inferred prototype, or empty when absent.
/// @return Canonical bytes whose SHA-256 detects incomplete or accidental artifact corruption.
[[nodiscard]] std::string artifact_digest_material(std::string_view artifact, std::string_view cfg,
                                                   std::string_view dfg, std::string_view inferred_prototype) {
    std::string material{"recode-runtime-artifact-v1;"};
    for (const auto value : {artifact, cfg, dfg, inferred_prototype}) {
        material.append(std::to_string(value.size()));
        material.push_back(':');
        material.append(value);
        material.push_back(';');
    }
    return material;
}

inline constexpr std::string_view compressed_artifact_prefix{"\x1eRCDZ1:"};
inline constexpr std::size_t maximum_decoded_artifact_bytes = 512U * 1024U * 1024U;
inline constexpr std::array<char, 64U> base64_alphabet{
    'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I', 'J', 'K', 'L', 'M', 'N', 'O', 'P', 'Q', 'R', 'S', 'T', 'U', 'V',
    'W', 'X', 'Y', 'Z', 'a', 'b', 'c', 'd', 'e', 'f', 'g', 'h', 'i', 'j', 'k', 'l', 'm', 'n', 'o', 'p', 'q', 'r',
    's', 't', 'u', 'v', 'w', 'x', 'y', 'z', '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', '+', '/'};

/// Appends Base64 blocks directly to the final storage string using no proportional scratch allocation.
class Base64StreamEncoder final {
public:
    /// Starts appending encoded blocks to an already-prefixed wrapper.
    explicit Base64StreamEncoder(std::string& output, std::size_t raw_size) : output_(output), raw_size_(raw_size) {}

    /// Encodes bytes while preserving up to two trailing bytes between Zstandard output chunks.
    [[nodiscard]] bool append(std::string_view input) {
        std::size_t offset{};
        if (pending_size_ > 0U) {
            while (pending_size_ < 3U && offset < input.size())
                pending_[pending_size_++] = static_cast<unsigned char>(input[offset++]);
            if (pending_size_ == 3U) {
                if (!emit(pending_[0], pending_[1], pending_[2], 3U))
                    return false;
                pending_size_ = 0U;
            }
        }
        while (offset + 3U <= input.size()) {
            if (!emit(static_cast<unsigned char>(input[offset]), static_cast<unsigned char>(input[offset + 1U]),
                      static_cast<unsigned char>(input[offset + 2U]), 3U))
                return false;
            offset += 3U;
        }
        while (offset < input.size())
            pending_[pending_size_++] = static_cast<unsigned char>(input[offset++]);
        return true;
    }

    /// Encodes the final partial block with standard Base64 padding.
    [[nodiscard]] bool finish() {
        return pending_size_ == 0U || emit(pending_[0], pending_size_ > 1U ? pending_[1] : 0U, 0U, pending_size_);
    }

private:
    /// Emits one complete or final partial three-byte block unless it would exceed the raw storage size.
    [[nodiscard]] bool emit(unsigned char first, unsigned char second, unsigned char third, std::size_t count) {
        if (output_.size() + 4U >= raw_size_)
            return false;
        output_.push_back(base64_alphabet[first >> 2U]);
        output_.push_back(base64_alphabet[((first & 0x03U) << 4U) | (second >> 4U)]);
        output_.push_back(count > 1U ? base64_alphabet[((second & 0x0fU) << 2U) | (third >> 6U)] : '=');
        output_.push_back(count > 2U ? base64_alphabet[third & 0x3fU] : '=');
        return true;
    }

    std::string& output_;
    std::size_t raw_size_{};
    std::array<unsigned char, 3U> pending_{};
    std::size_t pending_size_{};
};

/// Replaces a field with a compressed frame only when the complete wrapper is smaller than the raw field.
/// The encoder has a fixed 64 KiB scratch buffer; output grows only with the retained compressed payload.
[[nodiscard]] core::Result<bool> compress_artifact_field(std::string& value) {
    constexpr std::size_t minimum_field_bytes = 4096U;
    constexpr int compression_level = 1;
    if (value.size() < minimum_field_bytes || value.size() <= compressed_artifact_prefix.size() + 12U)
        return false;

    std::string encoded{compressed_artifact_prefix};
    encoded.append(std::to_string(value.size()));
    encoded.push_back(':');
    Base64StreamEncoder base64{encoded, value.size()};
    std::array<char, 64U * 1024U> scratch{};
    const std::unique_ptr<ZSTD_CCtx, decltype(&ZSTD_freeCCtx)> context{ZSTD_createCCtx(), &ZSTD_freeCCtx};
    if (!context)
        return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                 "Unable to allocate a bounded Zstandard artifact context"));
    const auto configured = ZSTD_CCtx_setParameter(context.get(), ZSTD_c_compressionLevel, compression_level);
    if (ZSTD_isError(configured) != 0)
        return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                 "Unable to configure Zstandard artifact compression"));
    ZSTD_inBuffer input{value.data(), value.size(), 0U};
    std::size_t remaining{};
    bool end_requested{};
    do {
        ZSTD_outBuffer output{scratch.data(), scratch.size(), 0U};
        const auto directive = input.pos == input.size ? ZSTD_e_end : ZSTD_e_continue;
        end_requested = directive == ZSTD_e_end;
        remaining = ZSTD_compressStream2(context.get(), &output, &input, directive);
        if (ZSTD_isError(remaining) != 0)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "Zstandard could not compress a decompilation artifact"));
        if (!base64.append(std::string_view{scratch.data(), output.pos}))
            return false;
    } while (!end_requested || remaining != 0U);
    if (!base64.finish())
        return false;
    value.swap(encoded);
    return true;
}

[[nodiscard]] int base64_value(char value) noexcept {
    if (value >= 'A' && value <= 'Z')
        return value - 'A';
    if (value >= 'a' && value <= 'z')
        return value - 'a' + 26;
    if (value >= '0' && value <= '9')
        return value - '0' + 52;
    if (value == '+')
        return 62;
    if (value == '/')
        return 63;
    return -1;
}

/// Restores one legacy raw field or validates and decodes a versioned compressed wrapper.
/// @param stored Field from the durable artifact row.
/// @param decoded_limit Maximum expanded bytes the caller can consume from this field.
/// @return Decoded portable text, or a diagnostic for invalid or oversized data.
[[nodiscard]] core::Result<std::string> restore_artifact_field(
    std::string_view stored, std::size_t decoded_limit = maximum_decoded_artifact_bytes) {
    if (!stored.starts_with(compressed_artifact_prefix))
        return std::string{stored};
    const auto size_begin = compressed_artifact_prefix.size();
    const auto separator = stored.find(':', size_begin);
    if (separator == std::string_view::npos)
        return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                 "Compressed artifact wrapper has no payload separator"));
    std::size_t expected_size{};
    const auto [size_end, size_error] =
        std::from_chars(stored.data() + size_begin, stored.data() + separator, expected_size);
    if (size_error != std::errc{} || size_end != stored.data() + separator ||
        expected_size > decoded_limit)
        return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                 "Compressed artifact declares an invalid or excessive decoded size"));
    const auto payload = stored.substr(separator + 1U);
    if (payload.empty() || payload.size() % 4U != 0U)
        return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                 "Compressed artifact has malformed Base64 data (payload length " +
                                                     std::to_string(payload.size()) + ")"));

    std::string compressed;
    compressed.reserve(payload.size() / 4U * 3U);
    for (std::size_t offset = 0U; offset < payload.size(); offset += 4U) {
        const bool final_block = offset + 4U == payload.size();
        const auto first_value = base64_value(payload[offset]);
        const auto second_value = base64_value(payload[offset + 1U]);
        const auto third_value = payload[offset + 2U] == '=' ? -2 : base64_value(payload[offset + 2U]);
        const auto fourth_value = payload[offset + 3U] == '=' ? -2 : base64_value(payload[offset + 3U]);
        if (first_value < 0 || second_value < 0 || third_value == -1 || fourth_value == -1 ||
            (!final_block && (third_value < 0 || fourth_value < 0)) || (third_value == -2 && fourth_value != -2))
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "Compressed artifact has invalid Base64 characters or padding"));
        compressed.push_back(static_cast<char>((first_value << 2) | (second_value >> 4)));
        if (third_value >= 0)
            compressed.push_back(static_cast<char>(((second_value & 0x0f) << 4) | (third_value >> 2)));
        if (fourth_value >= 0)
            compressed.push_back(static_cast<char>(((third_value & 0x03) << 6) | fourth_value));
    }

    std::string plain(expected_size, '\0');
    const auto decoded = ZSTD_decompress(plain.data(), plain.size(), compressed.data(), compressed.size());
    if (ZSTD_isError(decoded) != 0 || decoded != expected_size)
        return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                 "Compressed artifact failed Zstandard validation"));
    return plain;
}

inline constexpr std::size_t maximum_source_map_entries{250'000U};
inline constexpr std::size_t maximum_source_map_payload_bytes{64U * 1024U * 1024U};
inline constexpr std::string_view source_map_payload_prefix{"RCSM1:"};

struct SourceMapEntryOffset final {
    std::size_t ordinal{};
    std::size_t payload_offset{};
    std::size_t payload_length{};
    std::string entity_id;
    std::string owner_id;
    std::uint8_t entity_kind{};
    std::uint8_t range_role{};
    std::uint32_t start_line{};
    std::uint32_t start_column{};
    std::uint32_t end_line{};
    std::uint32_t end_column{};
    bool has_edit_target{};
};

struct SerializedSourceMap final {
    std::string payload;
    std::vector<SourceMapEntryOffset> entry_offsets;
};

/// Appends one length-prefixed source-map field under the per-file encoded-byte budget.
[[nodiscard]] bool append_source_map_field(std::string& payload, std::string_view value) {
    constexpr std::size_t maximum_field_bytes{16U * 1024U * 1024U};
    if (value.size() > maximum_field_bytes || payload.size() > maximum_source_map_payload_bytes ||
        value.size() + 24U > maximum_source_map_payload_bytes - payload.size())
        return false;
    payload.append(std::to_string(value.size()));
    payload.push_back(':');
    payload.append(value);
    return true;
}

/// Encodes per-entry fields; file identity, path, and generation come from the indexed file row on read.
[[nodiscard]] core::Result<SerializedSourceMap> serialize_source_map(const core::SourceMaterializedFile& file) {
    if (file.source_map.size() > maximum_source_map_entries)
        return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "Generated source map exceeds the 250,000-entry storage limit"));
    SerializedSourceMap serialized;
    auto& payload = serialized.payload;
    payload = source_map_payload_prefix;
    serialized.entry_offsets.reserve(file.source_map.size());
    const auto append = [&](std::string_view value) { return append_source_map_field(payload, value); };
    if (!append(std::to_string(file.source_map.size())))
        return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "Generated source map exceeds its encoded-byte limit"));
    for (std::size_t ordinal{}; ordinal < file.source_map.size(); ++ordinal) {
        const auto& entry = file.source_map[ordinal];
        if ((!entry.file_id.empty() && entry.file_id != file.file_id) ||
            (!entry.relative_path.empty() && entry.relative_path != file.relative_path) ||
            (entry.file_generation != 0U && entry.file_generation != file.generation) ||
            static_cast<std::uint8_t>(entry.entity_kind) >
                static_cast<std::uint8_t>(core::SourceMaterializationEntityKind::name_space) ||
            static_cast<std::uint8_t>(entry.role) >
                static_cast<std::uint8_t>(core::SourceMaterializationRangeRole::instruction) ||
            static_cast<std::uint8_t>(entry.column_encoding) >
                static_cast<std::uint8_t>(core::SourceMaterializationColumnEncoding::utf16_code_unit) ||
            entry.end_line < entry.start_line ||
            (entry.end_line == entry.start_line && entry.end_column < entry.start_column))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Generated source map contains an invalid identity or range"));
        const auto optional_numeric = entry.numeric_value ? std::to_string(*entry.numeric_value) : std::string{};
        const auto optional_address = entry.address_offset ? std::to_string(*entry.address_offset) : std::string{};
        const std::array<std::string, 19U> fields{
            entry.entity_id, std::to_string(static_cast<std::uint8_t>(entry.entity_kind)),
            std::to_string(static_cast<std::uint8_t>(entry.role)), entry.owner_id, entry.related_entity_id,
            entry.referenced_type_id, entry.edit_target, entry.comment_value, entry.name, entry.namespace_path,
            entry.namespace_id.value(), optional_numeric, std::to_string(entry.start_line),
            std::to_string(entry.start_column), std::to_string(entry.end_line), std::to_string(entry.end_column),
            std::to_string(static_cast<std::uint8_t>(entry.column_encoding)), entry.address_space, optional_address};
        const auto payload_offset = payload.size();
        for (const auto& field : fields)
            if (!append(field))
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_unavailable,
                    "Generated source map exceeds its 64 MiB encoded working-set limit"));
        serialized.entry_offsets.push_back({ordinal, payload_offset, payload.size() - payload_offset, entry.entity_id,
                                             entry.owner_id, static_cast<std::uint8_t>(entry.entity_kind),
                                             static_cast<std::uint8_t>(entry.role),
                                             entry.start_line, entry.start_column, entry.end_line, entry.end_column,
                                             !entry.edit_target.empty()});
    }
    return serialized;
}

/// Reads one length-prefixed field without allocating another copy of the encoded payload.
[[nodiscard]] std::optional<std::string_view> read_source_map_field(std::string_view payload,
                                                                    std::size_t& offset) {
    if (offset >= payload.size())
        return std::nullopt;
    const auto separator = payload.find(':', offset);
    if (separator == std::string_view::npos)
        return std::nullopt;
    std::size_t length{};
    const auto [parsed_end, error] =
        std::from_chars(payload.data() + offset, payload.data() + separator, length);
    if (error != std::errc{} || parsed_end != payload.data() + separator ||
        length > payload.size() - separator - 1U)
        return std::nullopt;
    offset = separator + 1U;
    const auto field = payload.substr(offset, length);
    offset += length;
    return field;
}

/// Decodes one compressed or raw map and binds it to the exact committed file generation.
[[nodiscard]] core::Result<core::SourceMaterializationSourceMapSnapshot> deserialize_source_map(
    std::string_view stored, std::string_view file_id, std::string_view relative_path,
    std::uint64_t generation, std::uint64_t project_revision, std::string_view content_digest,
    std::size_t expected_entry_count) {
    if (expected_entry_count > maximum_source_map_entries)
        return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                 "Stored source map exceeds its entry-count limit"));
    auto restored = restore_artifact_field(stored, maximum_source_map_payload_bytes);
    if (!restored)
        return std::unexpected(restored.error());
    if (restored->size() > maximum_source_map_payload_bytes)
        return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                 "Stored source map exceeds its decoded-byte limit"));
    const auto payload = std::string_view{*restored};
    if (!payload.starts_with(source_map_payload_prefix))
        return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                 "Stored source map has an unsupported encoding"));
    std::size_t offset = source_map_payload_prefix.size();
    const auto count_field = read_source_map_field(payload, offset);
    if (!count_field)
        return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                 "Stored source map has no valid entry count"));
    const auto parsed_count = parse_u64(*count_field, "source-map entry count");
    if (!parsed_count || *parsed_count != expected_entry_count || *parsed_count > maximum_source_map_entries)
        return std::unexpected(parsed_count ? core::Error::make(
                                                  core::DiagnosticCode::projection_failure,
                                                  "Stored source-map entry count does not match its index row")
                                            : parsed_count.error());

    core::SourceMaterializationSourceMapSnapshot snapshot;
    snapshot.relative_path = relative_path;
    snapshot.file_generation = generation;
    snapshot.project_revision = project_revision;
    snapshot.content_digest = content_digest;
    snapshot.entries.reserve(expected_entry_count);
    const auto malformed = [&] {
        return core::Error::make(core::DiagnosticCode::projection_failure,
                                 "Stored source map contains a malformed or truncated entry at byte " +
                                     std::to_string(offset) + " of " + std::to_string(payload.size()));
    };
    const auto read_string = [&]() -> core::Result<std::string> {
        const auto value = read_source_map_field(payload, offset);
        if (!value)
            return std::unexpected(malformed());
        return std::string{*value};
    };
    const auto read_unsigned = [&](std::string_view label) -> core::Result<std::uint64_t> {
        const auto value = read_source_map_field(payload, offset);
        if (!value)
            return std::unexpected(malformed());
        return parse_u64(*value, label);
    };
    const auto read_u32 = [&](std::string_view label) -> core::Result<std::uint32_t> {
        const auto value = read_unsigned(label);
        if (!value || *value > std::numeric_limits<std::uint32_t>::max())
            return std::unexpected(value ? core::Error::make(core::DiagnosticCode::projection_failure,
                                                              "Stored source-map coordinate is out of range")
                                         : value.error());
        return static_cast<std::uint32_t>(*value);
    };
    for (std::size_t index{}; index < expected_entry_count; ++index) {
        std::array<std::string, 11U> strings;
        for (auto& value : strings) {
            auto field = read_string();
            if (!field)
                return std::unexpected(field.error());
            value = std::move(*field);
        }
        const auto kind = parse_u64(strings[1], "source-map entity kind");
        const auto role = parse_u64(strings[2], "source-map range role");
        if (!kind || !role || *kind > static_cast<std::uint8_t>(core::SourceMaterializationEntityKind::name_space) ||
            *role > static_cast<std::uint8_t>(core::SourceMaterializationRangeRole::instruction))
            return std::unexpected(!kind ? kind.error() : !role ? role.error() : malformed());
        const auto numeric_field = read_string();
        const auto start_line = read_u32("source-map start line");
        const auto start_column = read_u32("source-map start column");
        const auto end_line = read_u32("source-map end line");
        const auto end_column = read_u32("source-map end column");
        const auto encoding = read_unsigned("source-map column encoding");
        auto address_space = read_string();
        const auto address_offset_field = read_string();
        if (!numeric_field || !start_line || !start_column || !end_line || !end_column || !encoding ||
            !address_space || !address_offset_field ||
            *encoding > static_cast<std::uint8_t>(core::SourceMaterializationColumnEncoding::utf16_code_unit) ||
            *end_line < *start_line || (*end_line == *start_line && *end_column < *start_column))
            return std::unexpected(malformed());
        std::optional<std::int64_t> numeric_value;
        if (!numeric_field->empty()) {
            auto parsed = parse_i64(*numeric_field, "source-map numeric value");
            if (!parsed)
                return std::unexpected(parsed.error());
            numeric_value = *parsed;
        }
        std::optional<std::uint64_t> address_offset;
        if (!address_offset_field->empty()) {
            auto parsed = parse_u64(*address_offset_field, "source-map address offset");
            if (!parsed)
                return std::unexpected(parsed.error());
            address_offset = *parsed;
        }
        auto& entry = snapshot.entries.emplace_back();
        entry.file_id = file_id;
        entry.relative_path = relative_path;
        entry.entity_id = std::move(strings[0]);
        entry.entity_kind = static_cast<core::SourceMaterializationEntityKind>(*kind);
        entry.role = static_cast<core::SourceMaterializationRangeRole>(*role);
        entry.owner_id = std::move(strings[3]);
        entry.related_entity_id = std::move(strings[4]);
        entry.referenced_type_id = std::move(strings[5]);
        entry.edit_target = std::move(strings[6]);
        entry.comment_value = std::move(strings[7]);
        entry.name = std::move(strings[8]);
        entry.namespace_path = std::move(strings[9]);
        entry.namespace_id = core::NamespaceId{std::move(strings[10])};
        entry.numeric_value = numeric_value;
        entry.start_line = *start_line;
        entry.start_column = *start_column;
        entry.end_line = *end_line;
        entry.end_column = *end_column;
        entry.column_encoding = static_cast<core::SourceMaterializationColumnEncoding>(*encoding);
        entry.file_generation = generation;
        entry.address_space = std::move(*address_space);
        entry.address_offset = address_offset;
    }
    if (offset != payload.size())
        return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                 "Stored source map contains trailing encoded data"));
    return snapshot;
}

/// Owns a SQLite transaction and rolls it back unless artifact and index rows commit together.
class Transaction final {
public:
    /// Takes ownership of the connection whose immediate transaction has already begun.
    /// @param connection Open runtime sidecar connection with a live write transaction.
    explicit Transaction(std::shared_ptr<recode::runtime::storage::SqliteConnection> connection)
        : connection_(std::move(connection)) {}

    /// Transfers rollback ownership so returning a transaction guard cannot duplicate cleanup.
    /// @param other Guard whose open transaction and connection move to this object.
    Transaction(Transaction&& other) noexcept
        : connection_(std::move(other.connection_)), active_(std::exchange(other.active_, false)) {}

    /// Rolls back an uncommitted publication transaction.
    ~Transaction() {
        if (active_)
            static_cast<void>(connection_->execute("ROLLBACK;"));
    }

    /// Prevents duplicate transaction ownership.
    Transaction(const Transaction&) = delete;

    /// Prevents duplicate transaction ownership.
    Transaction& operator=(const Transaction&) = delete;

    /// Commits all rows in the current artifact/index replacement.
    /// @return Success or the SQLite commit diagnostic; a failed commit remains eligible for rollback.
    [[nodiscard]] core::Result<void> commit() {
        if (!active_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "Runtime dependency transaction is no longer active"));
        if (const auto committed = connection_->execute("COMMIT;"); !committed)
            return std::unexpected(committed.error());
        active_ = false;
        return {};
    }

private:
    /// Connection that remains locked by this transaction guard.
    std::shared_ptr<recode::runtime::storage::SqliteConnection> connection_;
    /// Whether destruction still owns rollback responsibility.
    bool active_{true};
};

} // namespace dependency_index_detail

export namespace recode::runtime::decompilation_index {

namespace core = recode::core;
namespace storage = recode::runtime::storage;
namespace telemetry = recode::observability::telemetry;

/// Identifies the semantic category for one stable project entity dependency key.
enum class DependencyEntityKind : std::uint8_t {
    function,           ///< A called or addressed function identity.
    global_symbol,      ///< A global symbol or pre-type raw-address identity.
    data_type,          ///< A structure, union, typedef, array, or other data type.
    structure_field,    ///< A stable field identity, independent of the containing object.
    enum_value,         ///< A stable enumerator identity.
    function_parameter, ///< A parameter identity scoped to a function signature.
    function_return,    ///< The return-type facet of a function prototype.
    memory_region,      ///< A mapped memory region affecting a function result.
    call_target,        ///< A resolved or unresolved call-target identity.
    other,              ///< An extension point for another supported dependency.
    namespace_id,       ///< A stable namespace identity used by a function's source or identity.
};

/// Identifies an ordered semantic step in a decompiler-derived access path.
enum class AccessPathSegmentKind : std::uint8_t {
    field,               ///< A stable aggregate field at this path depth.
    pointer_dereference, ///< A pointer traversal step with no independent field identity.
    array_index,         ///< An array traversal with a constant or dynamic index expression.
};

/// Records whether extraction proved all supported dependency classes for a decompiled function.
enum class DependencyCoverage : std::uint8_t {
    complete, ///< The extractor accounted for every supported semantic input to this artifact.
    partial,  ///< Some inputs were identified, but at least one relevant source was unresolved.
    unknown,  ///< The function has no trustworthy dependency extraction result.
};

/// Names one stable dependency used by a function, optionally narrowed to a semantic facet.
struct DependencyKey final {
    /// Stable entity category persisted in reverse lookup indexes.
    DependencyEntityKind entity_kind{DependencyEntityKind::other};
    /// Stable entity ID; display names and ephemeral addresses are not sufficient for typed entities.
    std::string entity_id;
    /// Optional facet such as read, write, type_use, call, address_use, or prototype.
    std::string facet;
};

/// Describes one pointer, field, or array step in the expression that produced an access site.
struct AccessPathSegment final {
    /// Kind of semantic traversal represented by this ordered path segment.
    AccessPathSegmentKind kind{AccessPathSegmentKind::field};
    /// Stable field identity for field segments; empty for pointer and array segments.
    std::string field_identity;
    /// Constant decimal index or bounded dynamic expression identity for array segments.
    std::string array_index;
    /// Resolved type identity immediately after this path segment, when known.
    std::string resolved_type_identity;
    /// Compares segment values so duplicate dependency edges may safely share one site.
    bool operator==(const AccessPathSegment&) const = default;
};

/// Preserves a full access expression independently from its root variable and resolved leaf type.
struct DependencyAccessSite final {
    /// Stable decompiler site identity, normally derived from instruction address and operation/markup ordinal.
    std::string site_identity;
    /// Root variable, global, or pointer identity before walking the ordered path.
    std::string root_identity;
    /// Every path segment in expression order; vector length has no fixed nesting limit.
    std::vector<AccessPathSegment> path;
    /// Resolved leaf type identity after all field, pointer, and array traversal, when known.
    std::string resolved_leaf_type_identity;
    /// Source/decompiler operation ordinal used to keep repeated accesses distinct and ordered.
    std::uint32_t source_ordinal{};
    /// Compares complete sites so one site can explain multiple dependency edges.
    bool operator==(const DependencyAccessSite&) const = default;
};

/// Connects one dependency key to the access site and behavioral relation that caused it.
struct FunctionDependency final {
    /// Stable entity key whose mutation may affect this function artifact.
    DependencyKey key;
    /// Relation such as read, write, call, address_use, parameter_type, or return_type.
    std::string relation;
    /// Optional access site; non-memory dependencies may leave this empty.
    std::optional<DependencyAccessSite> access_site;
};

/// Captures one function's dependency rows and extraction certainty for atomic index replacement.
struct FunctionDependencySnapshot final {
    /// Function identity whose prior dependency rows will be replaced.
    std::string function_identity;
    /// Input fingerprint shared with the artifact that produced these rows.
    std::string input_fingerprint;
    /// Project revision observed by the decompilation that produced the index.
    std::uint64_t project_revision{};
    /// Confidence marker that prevents empty results from being mistaken for complete coverage.
    DependencyCoverage coverage{DependencyCoverage::unknown};
    /// Dependency edges and their optional exact access sites.
    std::vector<FunctionDependency> dependencies;
};

/// Carries serializable graph/source outputs produced by one native decompilation.
struct FunctionArtifactEnvelope final {
    /// Function identity that owns the latest artifact.
    std::string function_identity;
    /// Stable fingerprint of binary, architecture, prototype, types, and decompiler inputs.
    std::string input_fingerprint;
    /// Project revision visible to the decompiler while it captured immutable inputs.
    std::uint64_t project_revision{};
    /// Versioned generated source/markup and metadata JSON.
    std::string artifact_json{"{}"};
    /// Versioned decoded CFG JSON used by graph readers.
    std::string cfg_json{"{}"};
    /// Versioned High-P-Code/DFG JSON used by graph readers.
    std::string dfg_json{"{}"};
    /// Inferred prototype JSON, empty when the function has an explicit prototype or none was inferred.
    std::string inferred_prototype_json;
    /// Durable queue task identity used to prevent an older running generation replacing a later successor.
    std::uint64_t task_id{};
    /// Execution identity for this invocation of the stable task; zero is reserved for non-queued imports/tests.
    std::uint64_t run_id{};
    /// Compact eligible HighSymbol varnodes used by resumable v1 artifact migration; empty means legacy input.
    std::string global_dependency_inputs_json;
    /// Number of native decompilation source lines saved with this generation.
    std::uint64_t source_line_count{};
};

/// Reports whether a decompilation artifact or its task finalization won the function generation fence.
enum class ArtifactPublicationStatus : std::uint8_t {
    published,  ///< The requested artifact/output task transition committed for the latest generation.
    superseded, ///< A newer durable task existed, so this task was terminalized without replacing current data.
};

/// Returns a bounded page of functions using one dependency entity and the index coverage state.
struct DependentFunctionPage final {
    /// Stable function identities matching the reverse-index query, ordered for keyset pagination.
    std::vector<std::string> function_identities;
    /// Next exclusive function identity cursor, absent when the page is exhausted.
    std::optional<std::string> next_cursor;
    /// Coverage state for all known function dependency extractions in the project.
    DependencyCoverage coverage{DependencyCoverage::unknown};
    /// Revision through which the dependency coverage marker is current.
    std::uint64_t indexed_revision{};
};

/// Aggregates dependency coverage without materializing per-function rows.
struct DependencyCoverageSummary final {
    /// Highest project revision for which the extractor/backfill claims coverage.
    std::uint64_t indexed_revision{};
    /// Function rows reported by the current project function enumeration.
    std::uint64_t total_functions{};
    /// Functions whose dependency extraction is certified complete.
    std::uint64_t complete_functions{};
    /// Functions with partial or unknown dependency extraction.
    std::uint64_t incomplete_functions{};
    /// Functions with a current native artifact, plus current no-code dispositions.
    std::uint64_t artifact_ready_functions{};
    /// True only when every current function has complete extraction through indexed_revision.
    bool complete{};
};

/// Captures the persistent keyset position and lease for one resumable project dependency backfill.
struct DependencyBackfillProgress final {
    /// Version of the dependency extractor that populated the current index generations.
    std::uint32_t extractor_version{2U};
    /// Projection revision whose stable function search the current cursor belongs to.
    std::uint64_t project_revision{};
    /// Last-modified timestamp from the prior newest-first function page, absent before the first page.
    std::optional<std::uint64_t> cursor_last_modified_at;
    /// Stable function ID paired with the timestamp to continue a deterministic keyset page.
    std::string cursor_function_identity;
    /// Number of non-external function identities materialized in the backfill registry.
    std::uint64_t total_functions{};
    /// Legacy admission counter retained in the sidecar schema for older project databases; new backfills do not cap work.
    std::uint64_t automatic_admission_count{};
    /// Whether at least one complete project enumeration has populated the durable registry.
    bool registry_initialized{};
    /// Whether enumeration has reached the end for the stored project revision.
    bool enumeration_complete{};
    /// Whether another live process currently owns the short backfill lease.
    bool lease_active{};
};

/// Reports one bounded cached-artifact migration page for the version-2 global-symbol dependency extractor.
struct CachedGlobalDependencyMigrationPage final {
    /// Cached function artifacts visited by this transaction.
    std::uint32_t artifact_count{};
    /// New reverse-dependency rows inserted from HighSymbol varnode provenance.
    std::uint64_t dependency_count{};
    /// Whether all cached artifacts have been visited and extractor version 2 is now active.
    bool complete{};
};

/// Holds one bounded keyset page of functions whose dependency snapshots are not yet complete.
struct UncoveredFunctionPage final {
    /// Stable function identities with pending, partial, or unknown dependency coverage.
    std::vector<std::string> function_identities;
    /// Last identity in this page when another keyset page may follow.
    std::optional<std::string> next_cursor;
};

/// Holds one bounded page of local functions that still need a current source artifact.
struct DecompilationFunction final {
    /// Stable function entity identity used by the task queue.
    std::string function_identity;
    /// Current registry fingerprint, kept separate from the stable task parameters.
    std::string input_fingerprint;
};

/// Reports the current function artifact denominator and unresolved count from the indexed registry.
struct DecompilationWorkSummary final {
    /// Local functions with a body eligible for native decompilation.
    std::uint64_t eligible_functions{};
    /// Functions that do not yet have a current native artifact or no-code disposition.
    std::uint64_t pending_functions{};
    /// Project revision for which the compact coverage totals were recorded.
    std::uint64_t indexed_revision{};
};

/// Holds one keyset page for the bounded all-functions coordinator.
struct DecompilationFunctionPage final {
    /// Functions in identity order, including their mutable input fingerprints.
    std::vector<DecompilationFunction> functions;
    /// Last identity in this page when another page may follow.
    std::optional<std::string> next_cursor;
};

/// Selects semantic entity uses or direct include relationships in the source-file reverse index.
enum class SourceFileDependencyKind : std::uint8_t {
    entity, ///< A generated file's bytes use one stable project entity.
    included_file, ///< A generated file directly includes the selected typed source-file identity.
};

/// Holds one bounded page of generated source files affected by one entity or include target.
struct DependentSourceFilePage final {
    /// Typed file identities ordered by owner kind and stable owner ID.
    std::vector<core::SourceFileIdentity> source_files;
    /// Exclusive compound cursor; absent when this reverse-index page is exhausted.
    std::optional<core::SourceFileIdentity> next_cursor;
    /// Number of source files whose current publisher has not committed a dependency snapshot.
    std::uint64_t pending_source_files{};
    /// Number of source files with partial or unknown dependency extraction.
    std::uint64_t incomplete_source_files{};
    /// Highest project revision represented by the file snapshot query.
    std::uint64_t indexed_revision{};
};

/// Holds one bounded keyset page of file identities whose publication was interrupted.
struct PendingSourceFilePage final {
    /// Typed file identities whose latest source generation remains pending.
    std::vector<core::SourceFileIdentity> source_files;
    /// Exclusive compound cursor; absent when the pending-file page is exhausted.
    std::optional<core::SourceFileIdentity> next_cursor;
};

/// One bounded keyset page of distinct source files staged by a source-refresh coordinator run.
struct SourceRefreshFilePage final {
    /// Typed physical file owners in the coordinator's durable, deduplicated worklist.
    std::vector<core::SourceFileIdentity> source_files;
    /// Exclusive typed identity cursor when another page remains.
    std::optional<core::SourceFileIdentity> next_cursor;
};

/// Describes the latest indexed output generation for one typed source-file owner.
struct SourceFileIndexRecord final {
    /// Typed owner identity whose state was read.
    core::SourceFileIdentity identity;
    /// Project-relative path of the last attempted or published source generation.
    std::string relative_path;
    /// Monotonic source generation used by per-file publication fencing.
    std::uint64_t generation{};
    /// Project revision used by the materializer for the latest source generation.
    std::uint64_t project_revision{};
    /// Digest of the bytes whose dependency snapshot was last committed.
    std::string content_digest;
    /// Semantic coverage state stored with the latest successful file snapshot.
    core::SourceDependencyCoverage dependency_coverage{core::SourceDependencyCoverage::unknown};
    /// Whether publication was interrupted before the dependency snapshot was committed.
    bool pending{};
    /// Optional generic metadata that describes the byte range or owner represented by this artifact.
    std::optional<core::SourceFileArtifactMetadata> artifact_metadata;
};

/// O(1) project-level publication health maintained by source-file state triggers.
struct SourceFileIndexSummary final {
    /// Number of file snapshots waiting for a successful publication commit.
    std::uint64_t pending_files{};
    /// Number of published snapshots with partial or unknown dependency coverage.
    std::uint64_t incomplete_files{};
};

/// Captures the previous file path and generation chosen before publishing one source file snapshot.
/// Existing rows are marked pending before replacing their materialized bytes; a first publication has no prior
/// dependency graph to invalidate and defers creating its state row until the final snapshot commit.
struct SourceFilePublicationPreparation final {
    /// Monotonic generation assigned to this writer.
    std::uint64_t generation{};
    /// Previously indexed project-relative path, if this file identity already had a state row.
    std::optional<std::string> previous_relative_path;
};

/// Captures the complete, exact source-call target set collected while a function's decompilation inputs were loaded.
struct DirectSourceCalleeSnapshot final {
    /// Whether target collection and indexed function resolution completed without a fallback condition.
    bool complete{};
    /// Current stable function identities, ordered by identity.
    std::vector<std::string> function_identities;
    /// Whether this copy came from the bounded process-local cache.
    bool cache_hit{};
};

/// Owns transactional artifact publication and indexed bidirectional function/entity dependency lookup.
class SqliteDependencyIndex final {
public:
    /// Opens or creates the runtime sidecar and applies the dependency/artifact schema component version.
    /// @param path Project-local runtime.sqlite sidecar path shared with durable task state.
    /// @param project_id Stable project namespace used to scope reverse and forward dependency rows.
    /// @return Shared durable index, or a diagnostic that does not modify events.log or projection.sqlite.
    [[nodiscard]] static core::Result<std::shared_ptr<SqliteDependencyIndex>>
    open(const std::filesystem::path& path, std::string project_id) {
        if (project_id.empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Dependency index requires a stable project identity"));
        std::error_code filesystem_error;
        const bool existing_file = std::filesystem::exists(path, filesystem_error);
        if (filesystem_error)
            return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                     "Unable to inspect the runtime dependency sidecar",
                                                     "Verify that the project directory and SQLite file are readable."));
        if (existing_file) {
            // Validate existing files through a read-only handle before WAL setup can modify another application's DB.
            auto probe = storage::SqliteConnection::open_readonly(path);
            if (!probe)
                return std::unexpected(probe.error());
            if (const auto identity = (*probe)->verify_runtime_sidecar_identity(); !identity)
                return std::unexpected(identity.error());
        }
        auto connection = storage::SqliteConnection::open(path);
        if (!connection)
            return std::unexpected(connection.error());
        if (const auto identity = (*connection)->ensure_runtime_sidecar_identity(); !identity)
            return std::unexpected(identity.error());
        std::shared_ptr<storage::SqliteConnection> source_read_connection;
        if (!(*connection)->is_in_memory()) {
            const auto reader = (*connection)->open_readonly_peer();
            if (reader) {
                source_read_connection = *reader;
            } else {
                telemetry::log(telemetry::Severity::warning, "decompilation_index",
                               "Unable to open the bounded source-index read connection; source reads will use the writer connection",
                               std::array{telemetry::Field{"recode.dependency_index.reader_open_error",
                                                           reader.error().message}});
            }
        }
        auto index = std::shared_ptr<SqliteDependencyIndex>(
            new SqliteDependencyIndex(std::move(*connection), std::move(project_id),
                                      std::move(source_read_connection)));
        if (const auto initialized = index->initialize_schema(); !initialized)
            return std::unexpected(initialized.error());
        return index;
    }

    /// Atomically replaces the current artifact, access paths, and function/entity edges.
    /// @param artifact Portable source/CFG/DFG payloads for one function generation.
    /// @param dependencies Dependency rows extracted from the same immutable decompilation result.
    /// @return Success after one SQLite transaction commits, or an error that preserves the prior generation.
    [[nodiscard]] core::Result<void> publish(FunctionArtifactEnvelope artifact,
                                             FunctionDependencySnapshot dependencies) {
        const auto result = publish_internal(std::move(artifact), std::move(dependencies), std::nullopt);
        if (!result)
            return std::unexpected(result.error());
        if (*result != ArtifactPublicationStatus::published)
            return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                     "A non-task artifact publication was unexpectedly superseded"));
        return {};
    }

    /// Publishes one artifact and completes or supersedes its running queue row in the same SQLite transaction.
    /// @param artifact Portable source/CFG/DFG payloads produced by the leased task.
    /// @param dependencies Dependency rows extracted from the same immutable decompilation result.
    /// @param lease_owner Owner token that must still hold the task's running lease.
    /// @return Published or superseded disposition, or an error that preserves prior artifact and queue state.
    [[nodiscard]] core::Result<ArtifactPublicationStatus>
    publish_and_complete(FunctionArtifactEnvelope artifact, FunctionDependencySnapshot dependencies,
                         std::string_view lease_owner) {
        if (lease_owner.empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Atomic artifact publication requires its queue lease owner"));
        return publish_internal(std::move(artifact), std::move(dependencies), lease_owner);
    }

    /// Records a stable no-code disposition and completes the leased task in the same SQLite transaction.
    /// @param task_id Claimed decompilation task whose exact function generation was checked.
    /// @param function_identity Stable imported or analyzed function identity owned by the task.
    /// @param task_input_fingerprint Fingerprint recorded by the queued request; empty is allowed for identity-scoped
    /// refreshes that intentionally resolve their input only after the project event commits.
    /// @param current_input_fingerprint Immutable function, memory, type, and decoder identity classified by the worker.
    /// @param project_revision Revision whose function body was checked against the decoded instruction length.
    /// @param lease_owner Owner token that must still hold the task's running lease.
    /// @param result_key Bounded terminal reason persisted in queue history for the no-code disposition.
    /// @return Published when the no-code result is current, superseded when a newer task exists, or a diagnostic.
    [[nodiscard]] core::Result<ArtifactPublicationStatus>
    complete_no_code_task(std::uint64_t task_id, std::uint64_t run_id, std::string_view function_identity,
                          std::string_view task_input_fingerprint, std::string_view current_input_fingerprint,
                          std::uint64_t project_revision, std::string_view lease_owner,
                          std::string_view result_key) {
        const auto maximum = static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max());
        if (task_id == 0U || task_id > maximum || run_id == 0U || run_id > maximum ||
            function_identity.empty() || current_input_fingerprint.empty() ||
            project_revision > maximum || lease_owner.empty() || result_key.empty() || result_key.size() > 512U)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "No-code task completion requires a valid task, function, input, revision, lease, and result key"));

        std::scoped_lock lock{mutex_};
        auto transaction = begin_transaction();
        if (!transaction)
            return std::unexpected(transaction.error());
        const auto task_id_text = std::to_string(task_id);
        const auto running = connection_->query_text_rows(
            "SELECT task_id FROM runtime_tasks WHERE task_id=? AND active_run_id=? "
            "AND queue_name='decompilation' "
            "AND task_kind='decompile_function' AND function_identity=? AND input_fingerprint=? "
            "AND status='running' AND lease_owner=?;",
            std::array<std::string, 5>{task_id_text, std::to_string(run_id), std::string(function_identity),
                                       std::string(task_input_fingerprint),
                                       std::string(lease_owner)});
        if (!running)
            return std::unexpected(running.error());
        if (running->size() != 1U)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::conflict, "No-code task no longer owns its durable queue lease"));

        const auto latest_run_id = latest_function_run_locked(function_identity);
        if (!latest_run_id)
            return std::unexpected(latest_run_id.error());
        const auto now = std::to_string(now_milliseconds());
        if (*latest_run_id > run_id ||
            (!task_input_fingerprint.empty() && task_input_fingerprint != current_input_fingerprint)) {
            const auto fenced = terminalize_stale_run_locked(task_id, run_id, lease_owner, now);
            if (!fenced)
                return std::unexpected(fenced.error());
            if (const auto committed = transaction->commit(); !committed)
                return std::unexpected(committed.error());
            return ArtifactPublicationStatus::superseded;
        }

        if (const auto removed = delete_function_rows(function_identity); !removed)
            return std::unexpected(removed.error());
        if (const auto deleted = connection_->execute_cached(
                "DELETE FROM function_artifacts WHERE function_identity=?;",
                std::array<std::string, 1>{std::string(function_identity)});
            !deleted)
            return std::unexpected(deleted.error());
        const auto terminal = connection_->execute_cached(
            "INSERT INTO dependency_backfill_functions(project_id,function_identity,input_fingerprint,status,"
            "last_seen_project_revision,updated_at_ms,artifact_fingerprint) VALUES(?,?,?,'no_code',?,?,'') "
            "ON CONFLICT(project_id,function_identity) DO UPDATE SET input_fingerprint=excluded.input_fingerprint,"
            "status='no_code',artifact_fingerprint='',last_seen_project_revision=excluded.last_seen_project_revision,"
            "updated_at_ms=excluded.updated_at_ms;",
            std::array<std::string, 5>{project_id_, std::string(function_identity),
                                       std::string(current_input_fingerprint), std::to_string(project_revision), now});
        if (!terminal)
            return std::unexpected(terminal.error());
        const auto completed = connection_->execute_cached(
            "UPDATE runtime_tasks SET status='completed',result_key=?,lease_owner=NULL,lease_expires_at_ms=NULL,"
            "active_run_id=0,pause_requested=0,completed_at_ms=?,updated_at_ms=?,last_error='' WHERE task_id=? "
            "AND status='running' AND current_run_id=? AND active_run_id=? AND lease_owner=?;",
            std::array<std::string, 7>{std::string(result_key), now, now, task_id_text, std::to_string(run_id),
                                       std::to_string(run_id), std::string(lease_owner)});
        if (!completed)
            return std::unexpected(completed.error());
        if (*completed != 1U)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::conflict, "No-code task lease changed before atomic completion"));
        const auto run_completed = connection_->execute_cached(
            "UPDATE runtime_task_runs SET status='completed',result_key=?,completed_at_ms=?,updated_at_ms=? "
            "WHERE run_id=? AND status='running';",
            std::array<std::string, 4>{std::string(result_key), now, now, std::to_string(run_id)});
        if (!run_completed)
            return std::unexpected(run_completed.error());
        if (const auto committed = transaction->commit(); !committed)
            return std::unexpected(committed.error());
        erase_direct_source_callee_snapshot_cache(function_identity);
        return ArtifactPublicationStatus::published;
    }

    /// Lists function identities whose current durable input generation has a terminal no-code disposition.
    /// The returned identities are sorted so source-tree inventory can filter them with bounded logarithmic lookups.
    /// @return Sorted no-code function identities, or a storage diagnostic.
    [[nodiscard]] core::Result<std::vector<std::string>> no_code_function_identities() const {
        std::scoped_lock lock{mutex_};
        const auto rows = connection_->query_text_rows(
            "SELECT function_identity FROM dependency_backfill_functions WHERE project_id=? AND status='no_code' "
            "ORDER BY function_identity ASC;",
            std::array<std::string, 1>{project_id_});
        if (!rows)
            return std::unexpected(rows.error());
        std::vector<std::string> identities;
        identities.reserve(rows->size());
        for (const auto& row : *rows) {
            if (row.size() != 1U || row.front().empty())
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::projection_failure, "No-code function query returned an invalid row"));
            identities.push_back(row.front());
        }
        return identities;
    }

    /// Reports whether this exact input generation has a durable terminal no-code result.
    /// @param function_identity Stable function identity selected by the pinned project query.
    /// @param input_fingerprint Current function, memory, type, and decoder input identity.
    /// @return True only for a no-code marker with the matching fingerprint, or a storage diagnostic.
    [[nodiscard]] core::Result<bool> has_no_code_result(std::string_view function_identity,
                                                        std::string_view input_fingerprint) const {
        if (function_identity.empty() || input_fingerprint.empty())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument, "No-code result lookup requires a function and input identity"));
        std::scoped_lock lock{mutex_};
        const auto rows = connection_->query_text_rows(
            "SELECT status FROM dependency_backfill_functions WHERE project_id=? AND function_identity=? "
            "AND input_fingerprint=?;",
            std::array<std::string, 3>{project_id_, std::string(function_identity), std::string(input_fingerprint)});
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->empty())
            return false;
        if (rows->size() != 1U || rows->front().size() != 1U)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure, "No-code result query returned an invalid row"));
        return rows->front().front() == "no_code";
    }

private:
    struct DirectSourceCalleeCacheEntry final {
        DirectSourceCalleeSnapshot snapshot;
        std::size_t estimated_bytes{};
        std::list<std::string>::iterator lru_position;
    };

    /// Replaces the bounded cache entry after its source dependency generation commits.
    void cache_direct_source_callee_snapshot(
        std::string_view function_identity,
        std::optional<DirectSourceCalleeSnapshot> snapshot) const {
        if (function_identity.empty())
            return;
        if (!snapshot) {
            erase_direct_source_callee_snapshot_cache(function_identity);
            return;
        }
        std::size_t estimated_bytes = sizeof(DirectSourceCalleeCacheEntry) + 256U + function_identity.size() * 2U +
                                     snapshot->function_identities.capacity() * sizeof(std::string);
        for (const auto& identity : snapshot->function_identities)
            estimated_bytes += identity.capacity();
        constexpr std::size_t maximum_estimated_bytes{16U * 1024U * 1024U};
        if (estimated_bytes > maximum_estimated_bytes) {
            erase_direct_source_callee_snapshot_cache(function_identity);
            return;
        }

        std::scoped_lock cache_lock{source_callee_cache_mutex_};
        if (const auto existing = source_callee_cache_.find(std::string{function_identity});
            existing != source_callee_cache_.end()) {
            source_callee_cache_bytes_ -= existing->second.estimated_bytes;
            source_callee_cache_lru_.erase(existing->second.lru_position);
            source_callee_cache_.erase(existing);
        }
        source_callee_cache_lru_.emplace_front(function_identity);
        auto key = source_callee_cache_lru_.front();
        snapshot->cache_hit = false;
        source_callee_cache_.emplace(std::move(key), DirectSourceCalleeCacheEntry{
                                                         std::move(*snapshot), estimated_bytes,
                                                         source_callee_cache_lru_.begin()});
        source_callee_cache_bytes_ += estimated_bytes;
        constexpr std::size_t maximum_cached_functions{512U};
        while (source_callee_cache_.size() > maximum_cached_functions ||
               source_callee_cache_bytes_ > maximum_estimated_bytes) {
            const auto oldest = std::prev(source_callee_cache_lru_.end());
            const auto found = source_callee_cache_.find(*oldest);
            if (found != source_callee_cache_.end()) {
                source_callee_cache_bytes_ -= found->second.estimated_bytes;
                source_callee_cache_.erase(found);
            }
            source_callee_cache_lru_.erase(oldest);
        }
    }

    /// Drops one potentially stale source-callee snapshot without touching the SQLite connection lock.
    void erase_direct_source_callee_snapshot_cache(std::string_view function_identity) const {
        std::scoped_lock cache_lock{source_callee_cache_mutex_};
        const auto found = source_callee_cache_.find(std::string{function_identity});
        if (found == source_callee_cache_.end())
            return;
        source_callee_cache_bytes_ -= found->second.estimated_bytes;
        source_callee_cache_lru_.erase(found->second.lru_position);
        source_callee_cache_.erase(found);
    }

    /// Returns and promotes one process-local callee snapshot, if present.
    [[nodiscard]] std::optional<DirectSourceCalleeSnapshot>
    cached_direct_source_callee_snapshot(std::string_view function_identity) const {
        std::scoped_lock cache_lock{source_callee_cache_mutex_};
        const auto found = source_callee_cache_.find(std::string{function_identity});
        if (found == source_callee_cache_.end())
            return std::nullopt;
        source_callee_cache_lru_.splice(source_callee_cache_lru_.begin(), source_callee_cache_lru_,
                                        found->second.lru_position);
        found->second.lru_position = source_callee_cache_lru_.begin();
        auto snapshot = found->second.snapshot;
        snapshot.cache_hit = true;
        return snapshot;
    }

    /// Extracts the exact source-callee snapshot marker and target IDs from one committed function generation.
    [[nodiscard]] static std::optional<DirectSourceCalleeSnapshot>
    direct_source_callee_snapshot_from_dependencies(const FunctionDependencySnapshot& dependencies) {
        DirectSourceCalleeSnapshot snapshot;
        bool marker_found{};
        for (const auto& dependency : dependencies.dependencies) {
            if (dependency.key.entity_kind == DependencyEntityKind::call_target &&
                dependency.key.entity_id == dependencies.function_identity &&
                dependency.key.facet == "source_callee_snapshot" &&
                (dependency.relation == "source_callee_snapshot_complete" ||
                 dependency.relation == "source_callee_snapshot_partial")) {
                marker_found = true;
                snapshot.complete = dependency.relation == "source_callee_snapshot_complete";
            } else if (dependency.key.entity_kind == DependencyEntityKind::function &&
                       dependency.key.facet == "source_callee_target" &&
                       dependency.relation == "direct_source_callee" && !dependency.key.entity_id.empty()) {
                snapshot.function_identities.push_back(dependency.key.entity_id);
            }
        }
        if (!marker_found)
            return std::nullopt;
        std::ranges::sort(snapshot.function_identities);
        snapshot.function_identities.erase(
            std::unique(snapshot.function_identities.begin(), snapshot.function_identities.end()),
            snapshot.function_identities.end());
        return snapshot;
    }

    /// Shares validation, generation fencing, graph replacement, and optional function-task completion in one transaction.
    /// @param artifact Portable source/CFG/DFG payloads for one function generation.
    /// @param dependencies Dependency rows extracted from the same immutable decompilation result.
    /// @param lease_owner When present, identifies the running queue row to fence and complete atomically.
    /// @return Published or superseded disposition after commit, or a diagnostic that leaves prior rows intact.
    [[nodiscard]] core::Result<ArtifactPublicationStatus>
    publish_internal(FunctionArtifactEnvelope artifact, FunctionDependencySnapshot dependencies,
                     std::optional<std::string_view> lease_owner) {
        if (artifact.function_identity.empty() || artifact.input_fingerprint.empty() ||
            artifact.function_identity != dependencies.function_identity ||
            artifact.input_fingerprint != dependencies.input_fingerprint ||
            artifact.project_revision != dependencies.project_revision ||
            artifact.project_revision > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()) ||
            artifact.task_id == 0U ||
            artifact.task_id > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()) ||
            (lease_owner && (artifact.run_id == 0U ||
                             artifact.run_id > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Artifact and dependency generations must identify the same function, input, and project revision"));
        if (const auto valid = validate_dependencies(dependencies); !valid)
            return std::unexpected(valid.error());

        if (artifact.global_dependency_inputs_json.empty())
            artifact.global_dependency_inputs_json = "[]";
        const auto raw_artifact_bytes = artifact.artifact_json.size() + artifact.cfg_json.size() + artifact.dfg_json.size() +
                                        artifact.inferred_prototype_json.size();
        const auto digest = core::sha256_digest_hex(dependency_index_detail::artifact_digest_material(
            artifact.artifact_json, artifact.cfg_json, artifact.dfg_json, artifact.inferred_prototype_json));
        const auto now = std::to_string(now_milliseconds());
        std::scoped_lock lock{mutex_};
        auto transaction = begin_transaction();
        if (!transaction)
            return std::unexpected(transaction.error());
        if (lease_owner) {
            const std::array<std::string, 3> current_task_values{
                std::to_string(artifact.task_id), artifact.function_identity, std::string(*lease_owner)};
            const auto current_task = connection_->query_text_rows(
                "SELECT current_run_id,active_run_id FROM runtime_tasks WHERE task_id=? AND queue_name='decompilation' "
                "AND task_kind='decompile_function' AND function_identity=? AND status='running' AND lease_owner=?;",
                current_task_values);
            if (!current_task)
                return std::unexpected(current_task.error());
            if (current_task->size() != 1U || current_task->front().size() != 2U)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::conflict, "Decompilation task no longer owns its durable queue lease",
                    "Allow the current lease owner or recovered successor to publish this function."));
            const auto current_run = dependency_index_detail::parse_u64(
                current_task->front()[0], "current decompilation run identity");
            const auto active_run = dependency_index_detail::parse_u64(
                current_task->front()[1], "active decompilation run identity");
            if (!current_run || !active_run)
                return std::unexpected(!current_run ? current_run.error() : active_run.error());
            const auto latest_run = latest_function_run_locked(artifact.function_identity);
            if (!latest_run)
                return std::unexpected(latest_run.error());
            if (*active_run != artifact.run_id || *current_run != artifact.run_id || *latest_run > artifact.run_id) {
                const auto fenced = terminalize_stale_run_locked(artifact.task_id, artifact.run_id, *lease_owner, now);
                if (!fenced)
                    return std::unexpected(fenced.error());
                if (const auto committed = transaction->commit(); !committed)
                    return std::unexpected(committed.error());
                telemetry::log(telemetry::Severity::info, "dependency_index",
                               "A stale decompilation run was prevented from publishing", std::array{
                                   telemetry::Field{"recode.function.id", artifact.function_identity},
                                   telemetry::Field{"recode.task.id", static_cast<std::int64_t>(artifact.task_id)},
                                   telemetry::Field{"recode.task.run_id", static_cast<std::int64_t>(artifact.run_id)}});
                return ArtifactPublicationStatus::superseded;
            }
        }
        const auto removed_function_maps = connection_->execute_cached(
            "DELETE FROM function_artifact_source_map_kinds WHERE function_identity=?;",
            std::array<std::string, 1>{artifact.function_identity});
        if (!removed_function_maps)
            return std::unexpected(removed_function_maps.error());
        const auto removed_function_map_entries = connection_->execute_cached(
            "DELETE FROM function_artifact_source_map_entries WHERE function_identity=?;",
            std::array<std::string, 1>{artifact.function_identity});
        if (!removed_function_map_entries)
            return std::unexpected(removed_function_map_entries.error());
        const auto compress_fields = [&]() -> core::Result<void> {
            for (auto* field : {&artifact.artifact_json, &artifact.cfg_json, &artifact.dfg_json,
                                &artifact.inferred_prototype_json}) {
                const auto compressed = dependency_index_detail::compress_artifact_field(*field);
                if (!compressed)
                    return std::unexpected(compressed.error());
            }
            return {};
        };
        if (raw_artifact_bytes >= 16U * 1024U * 1024U) {
            telemetry::Span span{"decompiler.artifact.storage", telemetry::current_operation_id(),
                                 telemetry::SpanKind::internal, "decompiler"};
            span.attribute("recode.function.id", artifact.function_identity);
            span.attribute("recode.decompiler.artifact.raw_bytes", static_cast<std::int64_t>(raw_artifact_bytes));
            const auto started_at = std::chrono::steady_clock::now();
            const auto compressed = compress_fields();
            const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now() - started_at);
            span.attribute("recode.decompiler.artifact.compression_ms", static_cast<std::int64_t>(elapsed.count()));
            if (!compressed) {
                span.result("failed");
                return std::unexpected(compressed.error());
            }
            const auto stored_bytes = artifact.artifact_json.size() + artifact.cfg_json.size() + artifact.dfg_json.size() +
                                      artifact.inferred_prototype_json.size();
            span.attribute("recode.decompiler.artifact.stored_bytes", static_cast<std::int64_t>(stored_bytes));
            span.attribute("recode.decompiler.artifact.codec", stored_bytes < raw_artifact_bytes ? "zstd-base64-v1"
                                                                                                  : "raw");
            span.result("stored");
        } else {
            const auto compressed = compress_fields();
            if (!compressed)
                return std::unexpected(compressed.error());
        }
        const std::array<std::string, 12> artifact_values{
            artifact.function_identity, artifact.input_fingerprint, std::to_string(artifact.project_revision),
            std::to_string(artifact.task_id), std::to_string(artifact.run_id), "1", artifact.artifact_json,
            artifact.cfg_json, artifact.dfg_json, artifact.inferred_prototype_json, digest,
            artifact.global_dependency_inputs_json};
        const auto saved = connection_->execute_cached(
            "INSERT INTO function_artifacts(function_identity,input_fingerprint,project_revision,source_task_id,"
            "source_task_run_id,schema_version,artifact_json,cfg_json,dfg_json,inferred_prototype_json,digest,"
            "global_dependency_inputs_json,updated_at_ms) VALUES(?,?,?,?,?,?,?,?,?,?,?,?,?) "
            "ON CONFLICT(function_identity) DO UPDATE SET "
            "input_fingerprint=excluded.input_fingerprint,project_revision=excluded.project_revision,"
            "source_task_id=excluded.source_task_id,source_task_run_id=excluded.source_task_run_id,"
            "schema_version=excluded.schema_version,"
            "artifact_json=excluded.artifact_json,cfg_json=excluded.cfg_json,dfg_json=excluded.dfg_json,"
            "inferred_prototype_json=excluded.inferred_prototype_json,digest=excluded.digest,"
            "global_dependency_inputs_json=excluded.global_dependency_inputs_json,"
            "updated_at_ms=excluded.updated_at_ms WHERE excluded.source_task_run_id>=function_artifacts.source_task_run_id;",
            std::array<std::string, 13>{artifact_values[0], artifact_values[1], artifact_values[2], artifact_values[3],
                                        artifact_values[4], artifact_values[5], artifact_values[6], artifact_values[7],
                                        artifact_values[8], artifact_values[9], artifact_values[10], artifact_values[11], now});
        if (!saved)
            return std::unexpected(saved.error());
        if (*saved == 0)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::conflict, "An older decompilation run cannot replace a newer artifact",
                "Let the queued successor finish; the previous artifact and dependency index remain current."));
        const auto saved_work_metric = connection_->execute_cached(
            "INSERT INTO function_artifact_work_metrics(project_id,function_identity,source_line_count,updated_at_ms) "
            "VALUES(?,?,?,?) ON CONFLICT(project_id,function_identity) DO UPDATE SET "
            "source_line_count=excluded.source_line_count,updated_at_ms=excluded.updated_at_ms;",
            std::array<std::string, 4>{project_id_, artifact.function_identity,
                                       std::to_string(artifact.source_line_count), now});
        if (!saved_work_metric)
            return std::unexpected(saved_work_metric.error());
        if (const auto removed = delete_function_rows(artifact.function_identity); !removed)
            return std::unexpected(removed.error());
        if (const auto indexed = insert_dependency_rows(dependencies); !indexed)
            return std::unexpected(indexed.error());
        const auto backfill_status = std::string(dependency_index_detail::coverage_name(
            static_cast<std::uint8_t>(dependencies.coverage)));
        const auto indexed_function = connection_->execute_cached(
            "INSERT INTO dependency_backfill_functions(project_id,function_identity,input_fingerprint,status,"
            "last_seen_project_revision,updated_at_ms,artifact_fingerprint) VALUES(?,?,?,?,?,?,?) "
            "ON CONFLICT(project_id,function_identity) DO UPDATE SET "
            "artifact_fingerprint=excluded.artifact_fingerprint,input_fingerprint=excluded.input_fingerprint,"
            "status=excluded.status,"
            "last_seen_project_revision=excluded.last_seen_project_revision,updated_at_ms=excluded.updated_at_ms;",
            std::array<std::string, 7>{project_id_, artifact.function_identity, artifact.input_fingerprint,
                                       backfill_status, std::to_string(artifact.project_revision), now,
                                       artifact.input_fingerprint});
        if (!indexed_function)
            return std::unexpected(indexed_function.error());
        if (lease_owner) {
            const auto now = std::to_string(now_milliseconds());
            const auto result_key = "artifact:" + artifact.function_identity + ":" + std::to_string(artifact.task_id);
            const auto completed = connection_->execute_cached(
                "UPDATE runtime_tasks SET input_fingerprint=?,requested_revision=?,status='completed',"
                "lease_owner=NULL,lease_expires_at_ms=NULL,active_run_id=0,pause_requested=0,"
                "completed_at_ms=?,updated_at_ms=?,result_key=? WHERE task_id=? AND status='running' "
                "AND current_run_id=? AND active_run_id=? AND lease_owner=?;",
                std::array<std::string, 9>{artifact.input_fingerprint, std::to_string(artifact.project_revision), now,
                                           now, result_key, std::to_string(artifact.task_id),
                                           std::to_string(artifact.run_id), std::to_string(artifact.run_id),
                                           std::string(*lease_owner)});
            if (!completed)
                return std::unexpected(completed.error());
            if (*completed != 1)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::conflict, "Decompilation queue lease changed before artifact completion"));
            const auto run_completed = connection_->execute_cached(
                "UPDATE runtime_task_runs SET status='completed',result_key=?,completed_at_ms=?,updated_at_ms=? "
                "WHERE run_id=? AND status='running';",
                std::array<std::string, 4>{result_key, now, now, std::to_string(artifact.run_id)});
            if (!run_completed)
                return std::unexpected(run_completed.error());
        }
        if (const auto committed = transaction->commit(); !committed)
            return std::unexpected(committed.error());
        cache_direct_source_callee_snapshot(
            artifact.function_identity, direct_source_callee_snapshot_from_dependencies(dependencies));
        telemetry::log(telemetry::Severity::info, "dependency_index",
                       "Decompilation artifact and dependencies published atomically",
                       std::array{telemetry::Field{"recode.function.id", artifact.function_identity},
                                  telemetry::Field{"recode.dependency.count",
                                                   static_cast<std::int64_t>(dependencies.dependencies.size())},
                                  telemetry::Field{"recode.dependency.coverage",
                                                   std::string(dependency_index_detail::coverage_name(
                                                       static_cast<std::uint8_t>(dependencies.coverage)))}});
        return ArtifactPublicationStatus::published;
    }

public:

    /// Stores a versioned RPC-ready function projection inside the durable artifact envelope.
    /// @param function_identity Stable function ID whose presentation cache is being updated.
    /// @param input_fingerprint Exact native input generation that the projection was built from.
    /// @param presentation_json JSON object containing the generated source/graph DTO projection.
    /// @return Success after a digest-preserving transaction, or a conflict if the generation is no longer current.
    [[nodiscard]] core::Result<void> cache_presentation_artifact(std::string_view function_identity,
                                                                  std::string_view input_fingerprint,
                                                                  std::string_view presentation_json) {
        if (function_identity.empty() || input_fingerprint.empty() || presentation_json.empty())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Durable presentation caching requires a function, input generation, and JSON object"));
        std::scoped_lock lock{mutex_};
        auto transaction = begin_transaction();
        if (!transaction)
            return std::unexpected(transaction.error());
        const auto rows = connection_->query_text_rows(
            "SELECT input_fingerprint,project_revision,source_task_id,source_task_run_id,schema_version,artifact_json,"
            "cfg_json,dfg_json,inferred_prototype_json,digest FROM function_artifacts WHERE function_identity=?;",
            std::array<std::string, 1>{std::string(function_identity)});
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->empty())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::conflict, "No durable native artifact exists for RPC presentation caching"));
        if (rows->front().size() != 10U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "Runtime artifact row has an invalid shape"));
        const auto& row = rows->front();
        if (row[0] != input_fingerprint || row[4] != "1")
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::conflict,
                "RPC presentation belongs to a different or unsupported durable artifact generation"));
        const auto source_run_id = dependency_index_detail::parse_u64(row[3], "artifact source run identity");
        if (!source_run_id)
            return std::unexpected(source_run_id.error());
        auto artifact_json = dependency_index_detail::restore_artifact_field(row[5]);
        auto cfg_json = dependency_index_detail::restore_artifact_field(row[6]);
        auto dfg_json = dependency_index_detail::restore_artifact_field(row[7]);
        auto inferred_prototype_json = dependency_index_detail::restore_artifact_field(row[8]);
        if (!artifact_json || !cfg_json || !dfg_json || !inferred_prototype_json)
            return std::unexpected(!artifact_json      ? artifact_json.error()
                                   : !cfg_json          ? cfg_json.error()
                                   : !dfg_json          ? dfg_json.error()
                                                        : inferred_prototype_json.error());
        const auto existing_digest = core::sha256_digest_hex(dependency_index_detail::artifact_digest_material(
            *artifact_json, *cfg_json, *dfg_json, *inferred_prototype_json));
        if (existing_digest != row[9])
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure,
                "Runtime artifact failed its digest check before RPC presentation update"));

        const auto presentation_kind = connection_->query_text_rows(
            "SELECT json_type(?);", std::array<std::string, 1>{std::string(presentation_json)});
        if (!presentation_kind || presentation_kind->size() != 1U || presentation_kind->front().size() != 1U ||
            presentation_kind->front().front() != "object")
            return std::unexpected(presentation_kind ? core::Error::make(
                                                           core::DiagnosticCode::invalid_argument,
                                                           "RPC presentation cache must be a valid JSON object")
                                                     : presentation_kind.error());

        const auto latest_run_id = latest_function_run_locked(function_identity);
        if (!latest_run_id)
            return std::unexpected(latest_run_id.error());
        if (*latest_run_id > *source_run_id)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::conflict,
                "A newer decompilation request invalidated RPC presentation caching"));

        const auto projected = connection_->query_text_rows(
            "SELECT json_set(?, '$.rpcArtifact', json(?));",
            std::array<std::string, 2>{*artifact_json, std::string(presentation_json)});
        if (!projected || projected->size() != 1U || projected->front().size() != 1U)
            return std::unexpected(projected ? core::Error::make(
                                                  core::DiagnosticCode::projection_failure,
                                                  "SQLite did not return the updated RPC presentation artifact")
                                             : projected.error());
        const auto& updated_artifact_json = projected->front().front();
        const auto cleared_map_kinds = connection_->execute_cached(
            "DELETE FROM function_artifact_source_map_kinds WHERE function_identity=?;",
            std::array<std::string, 1>{std::string(function_identity)});
        if (!cleared_map_kinds)
            return std::unexpected(cleared_map_kinds.error());
        const auto cleared_map_entries = connection_->execute_cached(
            "DELETE FROM function_artifact_source_map_entries WHERE function_identity=?;",
            std::array<std::string, 1>{std::string(function_identity)});
        if (!cleared_map_entries)
            return std::unexpected(cleared_map_entries.error());
        telemetry::Span map_persist_span{"dependency_index.function_source_map.persist",
                                         telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                         "decompilation_index"};
        map_persist_span.attribute("recode.function.id", function_identity);
        constexpr std::array map_paths{
            std::pair{core::SourceMaterializationFunctionMapKind::instruction, "$.instructionMappings"},
            std::pair{core::SourceMaterializationFunctionMapKind::instruction_coverage,
                      "$.instructionCoverageMappings"},
            std::pair{core::SourceMaterializationFunctionMapKind::high_pcode, "$.highPcodeSourceNodes"},
        };
        std::size_t total_map_entries{};
        for (const auto& [map_kind, json_path] : map_paths) {
            const auto array_metadata = connection_->query_text_rows(
                "SELECT json_type(?,?),json_array_length(?,?);",
                std::array<std::string, 4>{std::string(presentation_json), json_path,
                                           std::string(presentation_json), json_path});
            if (!array_metadata || array_metadata->size() != 1U || array_metadata->front().size() != 2U)
                return std::unexpected(array_metadata ? core::Error::make(
                                                            core::DiagnosticCode::projection_failure,
                                                            "Function source-map array metadata query was malformed")
                                                      : array_metadata.error());
            const auto& array_type = array_metadata->front()[0];
            std::uint64_t expected_count{};
            if (array_type == "array") {
                const auto parsed = dependency_index_detail::parse_u64(array_metadata->front()[1],
                                                                        "function source-map array size");
                if (!parsed)
                    return std::unexpected(parsed.error());
                expected_count = *parsed;
            } else if (!array_type.empty() && array_type != "null") {
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::invalid_argument,
                    "Function source-map presentation fields must be arrays when present"));
            }
            if (expected_count > dependency_index_detail::maximum_source_map_entries - total_map_entries)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_unavailable,
                    "Function artifact contains more than 250000 persisted source-map rows",
                    "Reduce or split the generated mapping payload before publishing this artifact."));
            const auto kind = std::to_string(static_cast<std::uint8_t>(map_kind));
            std::int64_t inserted_count{};
            if (expected_count != 0U) {
                const auto inserted = connection_->execute_cached(
                    "INSERT INTO function_artifact_source_map_entries(function_identity,map_kind,entry_ordinal,payload_json) "
                    "SELECT ?,?,CAST(json_each.key AS INTEGER),json_each.value FROM json_each(?,?);",
                    std::array<std::string, 4>{std::string(function_identity), kind, std::string(presentation_json),
                                               json_path});
                if (!inserted)
                    return std::unexpected(inserted.error());
                inserted_count = *inserted;
                if (inserted_count < 0 || static_cast<std::uint64_t>(inserted_count) != expected_count)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::projection_failure,
                        "Persisted function source-map row count does not match its presentation array"));
            }
            total_map_entries += static_cast<std::size_t>(expected_count);
            const auto stored_kind = connection_->execute_cached(
                "INSERT INTO function_artifact_source_map_kinds(function_identity,map_kind,entry_count) VALUES(?,?,?);",
                std::array<std::string, 3>{std::string(function_identity), kind,
                                           std::to_string(expected_count)});
            if (!stored_kind)
                return std::unexpected(stored_kind.error());
            map_persist_span.attribute("recode.source.map.kind." + kind + ".count",
                                       static_cast<std::int64_t>(expected_count));
        }
        map_persist_span.attribute("recode.source.map.total_entry_count",
                                   static_cast<std::int64_t>(total_map_entries));
        map_persist_span.result("function_source_maps_persisted");
        const auto digest = core::sha256_digest_hex(dependency_index_detail::artifact_digest_material(
            updated_artifact_json, *cfg_json, *dfg_json, *inferred_prototype_json));
        auto stored_artifact_json = updated_artifact_json;
        const auto compressed_artifact = dependency_index_detail::compress_artifact_field(stored_artifact_json);
        if (!compressed_artifact)
            return std::unexpected(compressed_artifact.error());
        const auto updated = connection_->execute_cached(
            "UPDATE function_artifacts SET artifact_json=?,digest=?,updated_at_ms=? "
            "WHERE function_identity=? AND input_fingerprint=? AND source_task_run_id=? AND schema_version=1;",
            std::array<std::string, 6>{std::move(stored_artifact_json), digest, std::to_string(now_milliseconds()),
                                       std::string(function_identity), std::string(input_fingerprint), row[3]});
        if (!updated)
            return std::unexpected(updated.error());
        if (*updated != 1)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::conflict, "Durable artifact generation changed during presentation caching"));
        return transaction->commit();
    }

    /// Reads one durable artifact only when its current input fingerprint matches the requested generation.
    /// @param function_identity Stable function ID to read.
    /// @param input_fingerprint Exact binary/type/prototype/decompiler input fingerprint required by the caller.
    /// @param prototype_revision Native ABI consumers only: allow the last completed result during a forced refresh
    ///        at this exact pinned revision. This cannot be used to publish a source or graph result.
    /// @return Matching complete artifact, an empty optional on a cache miss/stale generation, or a storage error.
    [[nodiscard]] core::Result<std::optional<FunctionArtifactEnvelope>>
    get_artifact(std::string_view function_identity, std::string_view input_fingerprint,
                 std::optional<std::uint64_t> prototype_revision = std::nullopt) const {
        if (function_identity.empty() || input_fingerprint.empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Artifact reads require a function and input fingerprint"));
        std::scoped_lock lock{mutex_};
        const auto rows = connection_->query_text_rows(
            "SELECT input_fingerprint,project_revision,source_task_id,source_task_run_id,schema_version,artifact_json,"
            "cfg_json,dfg_json,inferred_prototype_json,digest,global_dependency_inputs_json "
            "FROM function_artifacts WHERE function_identity=?;",
            std::array<std::string, 1>{std::string(function_identity)});
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->empty())
            return std::optional<FunctionArtifactEnvelope>{};
        if (rows->front().size() != 11U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "Runtime artifact row has an invalid shape"));
        const auto& row = rows->front();
        if (row[0] != input_fingerprint || row[4] != "1")
            return std::optional<FunctionArtifactEnvelope>{};
        const auto revision = dependency_index_detail::parse_u64(row[1], "artifact project revision");
        const auto task_id = dependency_index_detail::parse_u64(row[2], "artifact source task identity");
        const auto run_id = dependency_index_detail::parse_u64(row[3], "artifact source run identity");
        if (!revision || !task_id || !run_id)
            return std::unexpected(!revision ? revision.error() : !task_id ? task_id.error() : run_id.error());
        const auto latest_run_id = latest_function_run_locked(function_identity);
        if (!latest_run_id)
            return std::unexpected(latest_run_id.error());
        const bool superseded = *latest_run_id > *run_id;
        constexpr std::size_t abi_field_limit = 1U * 1024U * 1024U;
        if (superseded) {
            // Scheduling another execution does not erase exact same-revision ABI evidence. Only an active forced
            // rerun without a source overlay can borrow it. Ordinary source readers still see a cache miss.
            if (!prototype_revision || *revision != *prototype_revision)
                return std::optional<FunctionArtifactEnvelope>{};
            const auto refresh = connection_->query_text_rows(
                "SELECT 1 FROM runtime_task_runs r JOIN runtime_tasks t ON t.task_id=r.task_id "
                "AND t.current_run_id=r.run_id WHERE r.run_id=? AND r.requested_revision=? "
                "AND r.status IN ('pending','running','retry_wait') AND t.task_kind='decompile_function' "
                "AND CASE WHEN json_valid(t.payload_json) THEN "
                "json_type(t.payload_json,'$.forceNativeDecompilation')='true' AND "
                "json_type(t.payload_json,'$.sourceOverlayRevision') IS NULL ELSE 0 END;",
                std::array{std::to_string(*latest_run_id), std::to_string(*prototype_revision)});
            if (!refresh)
                return std::unexpected(refresh.error());
            if (refresh->empty())
                return std::optional<FunctionArtifactEnvelope>{};
            // Bound the *additional* inflation and hashing on top of the existing keyed row read. A large
            // result remains available from the normal path once its new generation completes.
            const auto exceeds_expansion_budget = [](std::string_view value) {
                if (value.size() > abi_field_limit)
                    return true;
                if (!value.starts_with(dependency_index_detail::compressed_artifact_prefix))
                    return false;
                value.remove_prefix(dependency_index_detail::compressed_artifact_prefix.size());
                std::size_t decoded_size{};
                const auto parsed = std::from_chars(value.data(), value.data() + value.size(), decoded_size);
                return parsed.ec == std::errc{} && decoded_size > abi_field_limit;
            };
            if (std::ranges::any_of(std::span{row}.subspan(5U, 4U), exceeds_expansion_budget))
                return std::optional<FunctionArtifactEnvelope>{};
        }
        const auto decoded_limit = superseded ? abi_field_limit
                                              : dependency_index_detail::maximum_decoded_artifact_bytes;
        auto artifact_json = dependency_index_detail::restore_artifact_field(row[5], decoded_limit);
        auto cfg_json = dependency_index_detail::restore_artifact_field(row[6], decoded_limit);
        auto dfg_json = dependency_index_detail::restore_artifact_field(row[7], decoded_limit);
        auto inferred_prototype_json = dependency_index_detail::restore_artifact_field(row[8], decoded_limit);
        if (!artifact_json || !cfg_json || !dfg_json || !inferred_prototype_json)
            return std::unexpected(!artifact_json      ? artifact_json.error()
                                   : !cfg_json          ? cfg_json.error()
                                   : !dfg_json          ? dfg_json.error()
                                                        : inferred_prototype_json.error());
        const auto expected_digest = core::sha256_digest_hex(dependency_index_detail::artifact_digest_material(
            *artifact_json, *cfg_json, *dfg_json, *inferred_prototype_json));
        if (expected_digest != row[9])
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure, "Runtime decompilation artifact failed its digest check",
                "Requeue this function for decompilation; the sidecar artifact cannot be trusted."));
        if (superseded)
            telemetry::log(telemetry::Severity::trace, "decompiler", "Reused exact native ABI during forced refresh",
                           std::array{telemetry::Field{"recode.decompiler.abi.same_revision_refresh", true}});
        return std::optional<FunctionArtifactEnvelope>{FunctionArtifactEnvelope{
            std::string(function_identity), row[0], *revision, std::move(*artifact_json), std::move(*cfg_json),
            std::move(*dfg_json), std::move(*inferred_prototype_json), *task_id, *run_id, row[10]}};
    }

    /// Returns a bounded keyset page using the reverse entity-to-function index.
    /// @param key Stable entity key whose dependents are requested.
    /// @param after_function_identity Exclusive cursor; an empty value begins at the first stable function identity.
    /// @param limit Maximum returned functions, bounded to keep mutation fan-out memory proportional to the page.
    /// @return Ordered matching function IDs and global coverage metadata, or a query/storage diagnostic.
    [[nodiscard]] core::Result<DependentFunctionPage>
    query_dependents(const DependencyKey& key, std::string_view after_function_identity,
                     std::uint32_t limit) const {
        if (key.entity_id.empty() || limit == 0U || limit > 500U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Dependency lookup requires an entity ID and limit 1..500"));
        std::scoped_lock lock{mutex_};
        const auto coverage = read_coverage_locked();
        if (!coverage)
            return std::unexpected(coverage.error());
        if (coverage->artifact_ready_functions > coverage->total_functions)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure,
                "Generated-source coverage exceeds the current function count"));
        const auto memory_region_alias = key.entity_kind == DependencyEntityKind::global_symbol
                                             ? dependency_index_detail::memory_region_alias_for_global_symbol(
                                                   key.entity_id)
                                             : std::nullopt;
        std::string sql =
            "SELECT DISTINCT function_identity FROM function_dependencies WHERE project_id=? AND "
            "((entity_kind=? AND entity_id=?)";
        std::vector<std::string> values{
            project_id_, std::string(dependency_index_detail::entity_kind_name(
                             static_cast<std::uint8_t>(key.entity_kind))),
            key.entity_id};
        if (memory_region_alias) {
            // Raw instruction references may retain the global's address but lack a resolved symbol identity.
            sql += " OR (entity_kind='memory_region' AND entity_id=?)";
            values.push_back(*memory_region_alias);
        }
        sql += ") ";
        if (!key.facet.empty()) {
            sql += "AND facet=? ";
            values.push_back(key.facet);
        }
        // Read one look-ahead row so an exactly full final page does not advertise a cursor to an empty page.
        sql += "AND function_identity>? ORDER BY function_identity ASC LIMIT ?;";
        values.emplace_back(after_function_identity);
        values.push_back(std::to_string(static_cast<std::uint64_t>(limit) + 1U));
        const auto rows = connection_->query_text_rows(sql, values);
        if (!rows)
            return std::unexpected(rows.error());
        DependentFunctionPage page;
        page.coverage = coverage->complete ? DependencyCoverage::complete :
                        coverage->incomplete_functions == 0U ? DependencyCoverage::partial :
                                                               DependencyCoverage::unknown;
        page.indexed_revision = coverage->indexed_revision;
        const auto returned_count = std::min<std::size_t>(rows->size(), limit);
        page.function_identities.reserve(returned_count);
        for (std::size_t index = 0U; index < returned_count; ++index) {
            const auto& row = (*rows)[index];
            if (row.size() != 1U)
                return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                         "Dependency reverse-index row has an invalid shape"));
            page.function_identities.push_back(row.front());
        }
        if (rows->size() > limit && !page.function_identities.empty())
            page.next_cursor = page.function_identities.back();
        return page;
    }

    /// Returns one set-oriented keyset page for a bounded set of semantic keys.
    /// A function matching several keys is returned once, avoiding one reverse-index query per mutation key.
    [[nodiscard]] core::Result<DependentFunctionPage>
    query_dependents(std::span<const DependencyKey> keys, std::string_view after_function_identity,
                     std::uint32_t limit) const {
        constexpr std::size_t maximum_keys{256U};
        if (keys.empty() || keys.size() > maximum_keys || after_function_identity.size() > 4096U ||
            limit == 0U || limit > 500U ||
            std::ranges::any_of(keys, [](const auto& key) {
                return key.entity_id.empty() || key.entity_id.size() > 4096U || key.facet.size() > 4096U ||
                       static_cast<std::uint8_t>(key.entity_kind) >
                           static_cast<std::uint8_t>(DependencyEntityKind::namespace_id);
            }))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Batched dependency lookup requires 1..256 valid keys and a limit of 1..500"));

        std::scoped_lock lock{mutex_};
        const auto coverage = read_coverage_locked();
        if (!coverage)
            return std::unexpected(coverage.error());
        if (coverage->artifact_ready_functions > coverage->total_functions)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure,
                "Generated-source coverage exceeds the current function count"));

        struct Lookup final {
            std::string kind;
            std::string id;
            std::string facet;
        };
        std::vector<Lookup> lookup_keys;
        lookup_keys.reserve(keys.size() * 2U);
        for (const auto& key : keys) {
            lookup_keys.push_back({std::string{dependency_index_detail::entity_kind_name(
                                       static_cast<std::uint8_t>(key.entity_kind))},
                                   key.entity_id, key.facet});
            if (key.entity_kind == DependencyEntityKind::global_symbol)
                if (const auto alias = dependency_index_detail::memory_region_alias_for_global_symbol(key.entity_id))
                    lookup_keys.push_back({"memory_region", *alias, key.facet});
        }

        std::string sql{"WITH requested(entity_kind,entity_id,facet) AS (VALUES"};
        std::vector<std::string> values;
        values.reserve(lookup_keys.size() * 3U + 3U);
        for (std::size_t index{}; index < lookup_keys.size(); ++index) {
            if (index != 0U)
                sql.push_back(',');
            sql += "(?,?,?)";
            values.push_back(lookup_keys[index].kind);
            values.push_back(lookup_keys[index].id);
            values.push_back(lookup_keys[index].facet);
        }
        sql += ") SELECT DISTINCT d.function_identity FROM function_dependencies AS d "
               "INDEXED BY function_dependencies_reverse JOIN requested AS r ON "
               "d.entity_kind=r.entity_kind AND d.entity_id=r.entity_id AND (r.facet='' OR d.facet=r.facet) "
               "WHERE d.project_id=? AND d.function_identity>? ORDER BY d.function_identity LIMIT ?;";
        values.push_back(project_id_);
        values.emplace_back(after_function_identity);
        values.push_back(std::to_string(static_cast<std::uint64_t>(limit) + 1U));
        const auto rows = connection_->query_text_rows(sql, values);
        if (!rows)
            return std::unexpected(rows.error());
        DependentFunctionPage page;
        page.coverage = coverage->complete ? DependencyCoverage::complete :
                        coverage->incomplete_functions == 0U ? DependencyCoverage::partial :
                                                               DependencyCoverage::unknown;
        page.indexed_revision = coverage->indexed_revision;
        const auto count = std::min<std::size_t>(rows->size(), limit);
        page.function_identities.reserve(count);
        for (std::size_t index{}; index < count; ++index) {
            if ((*rows)[index].size() != 1U || (*rows)[index].front().empty())
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::projection_failure,
                    "Batched dependency reverse-index row has an invalid shape"));
            page.function_identities.push_back((*rows)[index].front());
        }
        if (rows->size() > limit && !page.function_identities.empty())
            page.next_cursor = page.function_identities.back();
        return page;
    }

    /// Selects the next source generation and marks an existing row pending before its bytes are replaced.
    /// A new source file skips the pending write because no previously published edges can become stale.
    [[nodiscard]] core::Result<SourceFilePublicationPreparation>
    prepare_source_file_publication(const core::SourceFileIdentity& identity, std::string_view relative_path,
                                    std::uint64_t requested_generation, std::uint64_t project_revision) {
        if (identity.id.empty() || identity.id.size() > 4096U || relative_path.empty() ||
            relative_path.size() > 4096U || requested_generation >
                static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()) ||
            project_revision > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Source publication requires a valid identity, path, generation, and project revision"));

        telemetry::Span span{"dependency_index.source_file.pending_prepare", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "decompilation_index"};
        span.attribute("recode.source.file.identity_bytes", static_cast<std::int64_t>(identity.id.size()));
        const auto lock_started = std::chrono::steady_clock::now();
        std::scoped_lock lock{mutex_};
        const auto lock_acquired = std::chrono::steady_clock::now();
        span.attribute("recode.dependency_index.mutex_wait_us",
                       std::chrono::duration_cast<std::chrono::microseconds>(lock_acquired - lock_started).count());
        auto current = connection_->query_text_rows(
            "SELECT relative_path,generation,project_revision FROM source_file_state "
            "WHERE project_id=? AND source_id=?;",
            std::array<std::string, 2>{project_id_, identity.id});
        if (!current)
            return std::unexpected(current.error());

        SourceFilePublicationPreparation preparation{std::max<std::uint64_t>(1U, requested_generation),
                                                      std::nullopt};
        if (current->empty()) {
            // There are no prior edges or bytes for readers to invalidate. Deferring this first row until the
            // snapshot commit avoids a second serialized SQLite write for the common fresh-project materialization
            // path. The durable source task retries publication after a crash before that final commit.
            span.attribute("recode.dependency_index.source_file.had_previous_state", false);
            span.attribute("recode.dependency_index.source_file.pending_marker_written", false);
            span.attribute("recode.dependency_index.transaction_us", std::int64_t{0});
            span.result("first_publication_no_pending_marker");
            return preparation;
        }

        // Existing rows retain the two-phase protocol: readers stop trusting the previous file snapshot before
        // the filesystem replacement, and the final indexed snapshot publishes the new dependencies atomically.
        auto transaction = begin_transaction();
        if (!transaction)
            return std::unexpected(transaction.error());
        const auto transaction_started = std::chrono::steady_clock::now();
        current = connection_->query_text_rows(
            "SELECT relative_path,generation,project_revision FROM source_file_state "
            "WHERE project_id=? AND source_id=?;",
            std::array<std::string, 2>{project_id_, identity.id});
        if (!current)
            return std::unexpected(current.error());
        if (!current->empty()) {
            if (current->size() != 1U || current->front().size() != 3U)
                return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                         "Source publication state returned a malformed row"));
            const auto old_generation = dependency_index_detail::parse_u64(current->front()[1], "source generation");
            const auto old_revision = dependency_index_detail::parse_u64(current->front()[2], "source revision");
            if (!old_generation || !old_revision)
                return std::unexpected(!old_generation ? old_generation.error() : old_revision.error());
            if (*old_revision > project_revision)
                return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                         "A newer source-file revision is already indexed (indexed=" +
                                                             std::to_string(*old_revision) + ", requested=" +
                                                             std::to_string(project_revision) + ")"));
            if (*old_generation >= preparation.generation) {
                if (*old_generation == static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))
                    return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                             "Source-file generation counter is exhausted"));
                preparation.generation = *old_generation + 1U;
            }
            preparation.previous_relative_path = current->front()[0];
        }

        const auto written = connection_->execute_cached(
            "INSERT INTO source_file_state(project_id,source_id,relative_path,generation,project_revision,"
            "content_digest,dependency_coverage,publication_state,updated_at_ms) VALUES(?,?,?,?,?,'','unknown','pending',?) "
            "ON CONFLICT(project_id,source_id) DO UPDATE SET generation=excluded.generation,"
            "project_revision=excluded.project_revision,publication_state='pending',"
            "updated_at_ms=excluded.updated_at_ms WHERE source_file_state.generation<=excluded.generation AND "
            "source_file_state.project_revision<=excluded.project_revision;",
            std::array<std::string, 6>{project_id_, identity.id, std::string(relative_path),
                                       std::to_string(preparation.generation),
                                       std::to_string(project_revision),
                                       std::to_string(now_milliseconds())});
        if (!written)
            return std::unexpected(written.error());
        if (*written != 1)
            return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                     "A newer source-file generation won publication preparation"));
        if (const auto committed = transaction->commit(); !committed)
            return std::unexpected(committed.error());
        span.attribute("recode.dependency_index.source_file.generation",
                       static_cast<std::int64_t>(preparation.generation));
        span.attribute("recode.dependency_index.source_file.had_previous_state", preparation.previous_relative_path.has_value());
        span.attribute("recode.dependency_index.source_file.pending_marker_written", true);
        span.attribute("recode.dependency_index.transaction_us",
                       std::chrono::duration_cast<std::chrono::microseconds>(
                           std::chrono::steady_clock::now() - transaction_started)
                           .count());
        span.result("pending");
        return preparation;
    }

    /// Marks one physical source generation pending before its filesystem bytes are replaced.
    /// Existing dependency edges remain queryable until the matching source snapshot commits.
    /// @param identity Stable identity of the physical generated file.
    /// @param relative_path Current project-relative path captured with the file layout.
    /// @param generation Monotonic source generation used to reject stale writers.
    /// @param project_revision Project projection revision that supplied the file members.
    /// @return Success, or a conflict when this generation is older than the durable file state.
    [[nodiscard]] core::Result<void> mark_source_file_pending(const core::SourceFileIdentity& identity,
                                                               std::string_view relative_path,
                                                               std::uint64_t generation,
                                                               std::uint64_t project_revision) {
        if (identity.id.empty() || identity.id.size() > 4096U || relative_path.empty() ||
            relative_path.size() > 4096U || generation > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()) ||
            project_revision > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Pending source publication requires a valid identity, path, and generation"));
        std::scoped_lock lock{mutex_};
        auto transaction = begin_transaction();
        if (!transaction)
            return std::unexpected(transaction.error());
        const auto current = connection_->query_text_rows(
            "SELECT generation,project_revision FROM source_file_state WHERE project_id=? AND source_id=?;",
            std::array<std::string, 2>{project_id_, identity.id});
        if (!current)
            return std::unexpected(current.error());
        if (!current->empty()) {
            const auto old_generation = dependency_index_detail::parse_u64(current->front()[0], "source generation");
            const auto old_revision = dependency_index_detail::parse_u64(current->front()[1], "source revision");
            if (!old_generation || !old_revision)
                return std::unexpected(!old_generation ? old_generation.error() : old_revision.error());
            if (*old_generation > generation || *old_revision > project_revision)
                return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                         "A newer source-file generation is already indexed"));
        }
        const auto written = connection_->execute_cached(
            "INSERT INTO source_file_state(project_id,source_id,relative_path,generation,project_revision,"
            "content_digest,dependency_coverage,publication_state,updated_at_ms) VALUES(?,?,?,?,?,'','unknown','pending',?) "
            "ON CONFLICT(project_id,source_id) DO UPDATE SET generation=excluded.generation,"
            "project_revision=excluded.project_revision,publication_state='pending',"
            "updated_at_ms=excluded.updated_at_ms WHERE source_file_state.generation<=excluded.generation AND "
            "source_file_state.project_revision<=excluded.project_revision;",
            std::array<std::string, 6>{project_id_, identity.id, std::string(relative_path),
                                      std::to_string(generation),
                                      std::to_string(project_revision), std::to_string(now_milliseconds())});
        if (!written)
            return std::unexpected(written.error());
        return transaction->commit();
    }

    /// Commits one materialized file's complete semantic and direct-include snapshot.
    /// The content digest is not used to skip edge replacement: typed owner/path changes may leave bytes unchanged.
    /// @param file Exact output bytes, identity, coverage, semantic dependencies, and include identities that won.
    /// @return Success after the state row and both reverse-index edge families commit together.
    [[nodiscard]] core::Result<void> publish_source_file_snapshot(
        const core::SourceMaterializedFile& file,
        std::optional<std::uint64_t> committed_generation = std::nullopt) {
        const auto& identity = file.source_identity;
        const auto generation = committed_generation.value_or(file.generation);
        if (identity.id.empty() || identity.id.size() > 4096U || file.relative_path.empty() ||
            file.relative_path.size() > 4096U || generation == 0U ||
            generation > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()) ||
            file.project_revision > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()) ||
            file.content_digest.empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Source-file index snapshot is missing identity, path, generation, or digest"));
        const auto artifact_metadata_json = dependency_index_detail::serialize_artifact_metadata(file.artifact_metadata);
        if (!artifact_metadata_json)
            return std::unexpected(artifact_metadata_json.error());
        const auto artifact_owner_id = file.artifact_metadata ? file.artifact_metadata->owner_id : std::string{};
        const auto artifact_part_index = file.artifact_metadata ? file.artifact_metadata->part_index : 0U;
        std::optional<dependency_index_detail::SerializedSourceMap> stored_source_map;
        if (!file.source_map.empty()) {
            auto encoded_map = dependency_index_detail::serialize_source_map(file);
            if (!encoded_map)
                return std::unexpected(encoded_map.error());
            stored_source_map = std::move(*encoded_map);
        }
        telemetry::Span span{"dependency_index.source_file.snapshot_commit", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "decompilation_index"};
        span.attribute("recode.source.file.identity_bytes", static_cast<std::int64_t>(identity.id.size()));
        span.attribute("recode.source.file.dependency_count", static_cast<std::int64_t>(file.dependencies.size()));
        span.attribute("recode.source.file.include_count",
                       static_cast<std::int64_t>(file.included_source_files.size()));
        span.attribute("recode.source.file.source_map_entry_count",
                       static_cast<std::int64_t>(file.source_map.size()));
        span.attribute("recode.source.file.source_map_stored_bytes",
                       static_cast<std::int64_t>(stored_source_map ? stored_source_map->payload.size() : 0U));
        if (file.function_linkages.size() > 9000U)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "Generated source file exceeds the 9,000-function linker-metadata budget"));
        if (file.global_linkages.size() > 1000U)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "Generated source file exceeds the 1,000-global linker-metadata budget"));
        for (const auto& linkage : file.function_linkages)
            if (linkage.function_id.empty() || linkage.function_id.size() > 4096U ||
                linkage.qualified_name.size() > 4096U || linkage.link_name.size() > 4096U ||
                linkage.diagnostic.size() > 4096U)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::invalid_argument,
                    "Generated function linker metadata exceeds its identity or text budget"));
        for (const auto& linkage : file.global_linkages)
            if (linkage.global_id.empty() || linkage.global_id.size() > 4096U ||
                linkage.qualified_name.size() > 4096U || linkage.link_name.size() > 4096U ||
                linkage.diagnostic.size() > 4096U)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::invalid_argument,
                    "Generated global linker metadata exceeds its identity or text budget"));
        const auto lock_started = std::chrono::steady_clock::now();
        std::scoped_lock lock{mutex_};
        const auto lock_acquired = std::chrono::steady_clock::now();
        span.attribute("recode.dependency_index.mutex_wait_us",
                       std::chrono::duration_cast<std::chrono::microseconds>(lock_acquired - lock_started).count());
        auto transaction = begin_transaction();
        if (!transaction)
            return std::unexpected(transaction.error());
        const auto transaction_started = std::chrono::steady_clock::now();
        const auto current = connection_->query_text_rows(
            "SELECT generation,project_revision FROM source_file_state WHERE project_id=? AND source_id=?;",
            std::array<std::string, 2>{project_id_, identity.id});
        if (!current)
            return std::unexpected(current.error());
        if (!current->empty()) {
            const auto old_generation = dependency_index_detail::parse_u64(current->front()[0], "source generation");
            const auto old_revision = dependency_index_detail::parse_u64(current->front()[1], "source revision");
            if (!old_generation || !old_revision)
                return std::unexpected(!old_generation ? old_generation.error() : old_revision.error());
            if (*old_generation > generation || *old_revision > file.project_revision)
                return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                         "A stale source-file snapshot cannot replace a newer generation"));
        }
        std::vector<core::SourceFileIdentity> included_files;
        included_files.reserve(file.included_source_files.size());
        for (const auto& included : file.included_source_files) {
            if (included.id.empty() || included.id.size() > 4096U)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Included source-file identity exceeds its stable-key bounds"));
            if (included != identity)
                included_files.push_back(included);
        }
        std::ranges::sort(included_files, [](const auto& left, const auto& right) {
            return left.id < right.id;
        });
        included_files.erase(std::unique(included_files.begin(), included_files.end()), included_files.end());

        // Large generated headers often change rendered names or paths while retaining the same semantic and
        // include edges. Compare only a bounded per-file snapshot and keep unchanged edges in place instead of
        // deleting and reinserting thousands of SQLite rows. Typical function files stay on the direct-write path.
        constexpr std::size_t minimum_edge_snapshot_reuse_count{256U};
        constexpr std::size_t maximum_edge_snapshot_reuse_count{20'000U};
        constexpr std::size_t maximum_edge_snapshot_reuse_bytes{4U * 1024U * 1024U};
        const bool edge_snapshot_size_is_bounded =
            file.dependencies.size() <= maximum_edge_snapshot_reuse_count &&
            included_files.size() <= maximum_edge_snapshot_reuse_count - file.dependencies.size();
        const auto expected_edge_count = edge_snapshot_size_is_bounded
                                             ? file.dependencies.size() + included_files.size()
                                             : maximum_edge_snapshot_reuse_count + 1U;
        bool edge_snapshot_reused{};
        if (!current->empty() && edge_snapshot_size_is_bounded &&
            expected_edge_count < minimum_edge_snapshot_reuse_count) {
            // Most function files have only a handful of dependency edges. Comparing these small indexed rows is
            // cheaper than deleting and reinserting them during a source refresh, and the LIMIT keeps even a
            // mismatched existing snapshot bounded. Larger edge sets keep the count/byte precheck below.
            struct SmallEdgeKeyView final {
                std::array<std::string_view, 5> columns;
            };
            std::vector<SmallEdgeKeyView> expected_edges;
            expected_edges.reserve(expected_edge_count);
            for (const auto& dependency : file.dependencies) {
                if (dependency.entity_id.empty() || dependency.entity_id.size() > 4096U ||
                    dependency.facet.size() > 4096U ||
                    static_cast<std::uint8_t>(dependency.entity_kind) >
                        static_cast<std::uint8_t>(core::SourceDependencyEntityKind::namespace_id))
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::invalid_argument,
                        "Source-file semantic dependency exceeds its stable-key bounds"));
                expected_edges.push_back({{"entity", dependency_index_detail::entity_kind_name(
                                                       static_cast<std::uint8_t>(dependency.entity_kind)),
                                          dependency.entity_id, dependency.facet, {}}});
            }
            for (const auto& included : included_files)
                expected_edges.push_back({{"included_file", {}, {}, {}, included.id}});
            std::ranges::sort(expected_edges, {}, &SmallEdgeKeyView::columns);
            expected_edges.erase(std::unique(expected_edges.begin(), expected_edges.end(),
                                             [](const auto& left, const auto& right) {
                                                 return left.columns == right.columns;
                                             }),
                                 expected_edges.end());
            std::size_t small_edge_bytes{};
            for (const auto& edge : expected_edges)
                for (const auto value : edge.columns)
                    small_edge_bytes += value.size();

            telemetry::Span compare_span{"dependency_index.source_file.edge_snapshot_compare",
                                         telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                         "decompilation_index"};
            compare_span.attribute("recode.source.file.edge_count", static_cast<std::int64_t>(expected_edges.size()));
            const auto edge_parameters = std::array<std::string, 3>{
                project_id_, identity.id, std::to_string(minimum_edge_snapshot_reuse_count + 1U)};
            const auto existing_edges = connection_->query_text_rows(
                "SELECT edge_kind,entity_kind,entity_id,facet,target_source_id "
                "FROM source_file_dependencies INDEXED BY source_file_dependencies_forward "
                "WHERE project_id=? AND source_id=? "
                "ORDER BY edge_kind,entity_kind,entity_id,facet,target_source_id LIMIT ?;",
                edge_parameters);
            if (!existing_edges)
                return std::unexpected(existing_edges.error());
            if (existing_edges->size() == expected_edges.size()) {
                edge_snapshot_reused = true;
                for (std::size_t row_index{}; row_index < expected_edges.size(); ++row_index) {
                    const auto& actual = (*existing_edges)[row_index];
                    const auto& expected = expected_edges[row_index].columns;
                    if (actual.size() != expected.size() ||
                        !std::ranges::equal(actual, expected, [](const auto& left, std::string_view right) {
                            return left == right;
                        })) {
                        edge_snapshot_reused = false;
                        break;
                    }
                }
            }
            compare_span.attribute("recode.dependency_index.source_file.edges_reused", edge_snapshot_reused);
            compare_span.attribute("recode.dependency_index.source_file.edge_bytes_checked",
                                   static_cast<std::int64_t>(small_edge_bytes));
            compare_span.result(edge_snapshot_reused ? "unchanged" : "changed");
        }
        if (!current->empty() && expected_edge_count >= minimum_edge_snapshot_reuse_count &&
            expected_edge_count <= maximum_edge_snapshot_reuse_count) {
            struct EdgeKeyView final {
                std::array<std::string_view, 5> columns;
            };
            std::vector<EdgeKeyView> expected_edges;
            expected_edges.reserve(expected_edge_count);
            for (const auto& dependency : file.dependencies) {
                if (dependency.entity_id.empty() || dependency.entity_id.size() > 4096U ||
                    dependency.facet.size() > 4096U ||
                    static_cast<std::uint8_t>(dependency.entity_kind) >
                        static_cast<std::uint8_t>(core::SourceDependencyEntityKind::namespace_id))
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::invalid_argument,
                        "Source-file semantic dependency exceeds its stable-key bounds"));
                expected_edges.push_back({{"entity", dependency_index_detail::entity_kind_name(
                                                       static_cast<std::uint8_t>(dependency.entity_kind)),
                                          dependency.entity_id, dependency.facet, {}}});
            }
            for (const auto& included : included_files)
                expected_edges.push_back({{"included_file", {}, {}, {}, included.id}});
            std::ranges::sort(expected_edges, {}, &EdgeKeyView::columns);
            expected_edges.erase(std::unique(expected_edges.begin(), expected_edges.end(), [](const auto& left,
                                                                                              const auto& right) {
                                      return left.columns == right.columns;
                                  }),
                                  expected_edges.end());

            telemetry::Span compare_span{"dependency_index.source_file.edge_snapshot_compare",
                                         telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                         "decompilation_index"};
            compare_span.attribute("recode.source.file.edge_count", static_cast<std::int64_t>(expected_edges.size()));
            std::size_t expected_value_bytes{};
            bool expected_values_are_bounded{true};
            for (const auto& expected : expected_edges) {
                if (!expected_values_are_bounded)
                    break;
                for (const auto value : expected.columns) {
                    if (value.size() > maximum_edge_snapshot_reuse_bytes - expected_value_bytes) {
                        expected_values_are_bounded = false;
                        break;
                    }
                    expected_value_bytes += value.size();
                }
            }
            if (expected_values_are_bounded) {
                const auto edge_parameters = std::array<std::string, 2>{project_id_, identity.id};
                const auto existing_edge_stats = connection_->query_text_rows(
                    "SELECT COUNT(*),COALESCE(SUM(length(CAST(edge_kind AS BLOB)) + "
                    "length(CAST(entity_kind AS BLOB)) + length(CAST(entity_id AS BLOB)) + "
                    "length(CAST(facet AS BLOB)) + length(CAST(target_source_id AS BLOB))),0) "
                    "FROM source_file_dependencies INDEXED BY source_file_dependencies_forward "
                    "WHERE project_id=? AND source_id=?;",
                    edge_parameters);
                if (!existing_edge_stats)
                    return std::unexpected(existing_edge_stats.error());
                if (existing_edge_stats->size() != 1U || existing_edge_stats->front().size() != 2U)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::projection_failure,
                        "Source-file edge-count query returned a malformed row"));
                const auto existing_edge_count =
                    dependency_index_detail::parse_u64(existing_edge_stats->front()[0], "source-file edge count");
                const auto existing_value_bytes =
                    dependency_index_detail::parse_u64(existing_edge_stats->front()[1], "source-file edge bytes");
                if (!existing_edge_count || !existing_value_bytes)
                    return std::unexpected(!existing_edge_count ? existing_edge_count.error()
                                                                 : existing_value_bytes.error());
                if (*existing_edge_count == expected_edges.size() &&
                    *existing_value_bytes == expected_value_bytes) {
                    const auto existing_edges = connection_->query_text_rows(
                        "SELECT edge_kind,entity_kind,entity_id,facet,target_source_id "
                        "FROM source_file_dependencies INDEXED BY source_file_dependencies_forward "
                        "WHERE project_id=? AND source_id=? "
                        "ORDER BY edge_kind,entity_kind,entity_id,facet,target_source_id;",
                        edge_parameters);
                    if (!existing_edges)
                        return std::unexpected(existing_edges.error());
                    if (existing_edges->size() == expected_edges.size()) {
                        edge_snapshot_reused = true;
                        for (std::size_t row_index{}; row_index < expected_edges.size(); ++row_index) {
                            const auto& actual = (*existing_edges)[row_index];
                            const auto& expected = expected_edges[row_index].columns;
                            if (actual.size() != expected.size() ||
                                !std::ranges::equal(actual, expected, [](const auto& left, std::string_view right) {
                                    return left == right;
                                })) {
                                edge_snapshot_reused = false;
                                break;
                            }
                        }
                    }
                }
            }
            compare_span.attribute("recode.dependency_index.source_file.edges_reused", edge_snapshot_reused);
            compare_span.attribute("recode.dependency_index.source_file.edge_bytes_checked",
                                   static_cast<std::int64_t>(expected_values_are_bounded ? expected_value_bytes : 0U));
            compare_span.result(edge_snapshot_reused ? "unchanged" : "changed");
        }

        if (!edge_snapshot_reused) {
            if (const auto removed = connection_->execute_cached(
                    "DELETE FROM source_file_dependencies WHERE project_id=? AND source_id=?;",
                    std::array<std::string, 2>{project_id_, identity.id}); !removed)
                return std::unexpected(removed.error());
        }
        // Keep each statement below SQLite's traditional 999-variable limit: an entity edge binds five values.
        // Filling 995 slots cuts statement count for large headers while keeping the transient bind set per batch
        // bounded to fewer than one thousand values; include edges bind only three values.
        constexpr std::size_t maximum_edge_rows_per_insert{999U / 5U};
        std::size_t semantic_insert_batches{};
        std::size_t include_insert_batches{};
        for (std::size_t offset{}; !edge_snapshot_reused && offset < file.dependencies.size();
             offset += maximum_edge_rows_per_insert) {
            const auto count = std::min(maximum_edge_rows_per_insert, file.dependencies.size() - offset);
            std::string sql{
                "INSERT OR IGNORE INTO source_file_dependencies(project_id,source_id,edge_kind,entity_kind,"
                "entity_id,facet,target_source_id) VALUES "};
            std::vector<std::string> values;
            values.reserve(count * 5U);
            for (std::size_t index{}; index < count; ++index) {
                const auto& dependency = file.dependencies[offset + index];
                if (dependency.entity_id.empty() || dependency.entity_id.size() > 4096U || dependency.facet.size() > 4096U)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::invalid_argument,
                        "Source-file semantic dependency exceeds its stable-key bounds"));
                if (index != 0U)
                    sql.push_back(',');
                sql += "(?,?,'entity',?,?,?,'')";
                values.push_back(project_id_);
                values.push_back(identity.id);
                values.emplace_back(dependency_index_detail::entity_kind_name(
                    static_cast<std::uint8_t>(dependency.entity_kind)));
                values.push_back(dependency.entity_id);
                values.push_back(dependency.facet);
            }
            if (const auto inserted = connection_->execute_cached(sql, values); !inserted)
                return std::unexpected(inserted.error());
            ++semantic_insert_batches;
        }
        for (std::size_t offset{}; !edge_snapshot_reused && offset < included_files.size();
             offset += maximum_edge_rows_per_insert) {
            const auto count = std::min(maximum_edge_rows_per_insert, included_files.size() - offset);
            std::string sql{
                "INSERT OR IGNORE INTO source_file_dependencies(project_id,source_id,edge_kind,entity_kind,"
                "entity_id,facet,target_source_id) VALUES "};
            std::vector<std::string> values;
            values.reserve(count * 3U);
            for (std::size_t index{}; index < count; ++index) {
                const auto& included = included_files[offset + index];
                if (index != 0U)
                    sql.push_back(',');
                sql += "(?,?,'included_file','','','',?)";
                values.push_back(project_id_);
                values.push_back(identity.id);
                values.push_back(included.id);
            }
            if (const auto inserted = connection_->execute_cached(sql, values); !inserted)
                return std::unexpected(inserted.error());
            ++include_insert_batches;
        }
        const auto state = connection_->execute_cached(
            "INSERT INTO source_file_state(project_id,source_id,relative_path,generation,project_revision,"
            "content_digest,dependency_coverage,publication_state,updated_at_ms,artifact_metadata_json,"
            "artifact_owner_id,artifact_part_index) "
            "VALUES(?,?,?,?,?,?,?, 'current',?,?,?,?) "
            "ON CONFLICT(project_id,source_id) DO UPDATE SET relative_path=excluded.relative_path,"
            "generation=excluded.generation,project_revision=excluded.project_revision,content_digest=excluded.content_digest,"
            "dependency_coverage=excluded.dependency_coverage,publication_state='current',updated_at_ms=excluded.updated_at_ms,"
            "artifact_metadata_json=excluded.artifact_metadata_json,artifact_owner_id=excluded.artifact_owner_id,"
            "artifact_part_index=excluded.artifact_part_index "
            "WHERE source_file_state.generation<=excluded.generation AND "
            "source_file_state.project_revision<=excluded.project_revision;",
            std::array<std::string, 11>{project_id_, identity.id, file.relative_path,
                                      std::to_string(generation), std::to_string(file.project_revision),
                                      file.content_digest, std::string{source_coverage_name(file.dependency_coverage)},
                                      std::to_string(now_milliseconds()), *artifact_metadata_json, artifact_owner_id,
                                      std::to_string(artifact_part_index)});
        if (!state)
            return std::unexpected(state.error());
        if (const auto removed = connection_->execute_cached(
                "DELETE FROM source_file_maps WHERE project_id=? AND source_id=?;",
                std::array<std::string, 2>{project_id_, identity.id}); !removed)
            return std::unexpected(removed.error());
        if (stored_source_map) {
            const auto saved_map = connection_->execute_cached(
                "INSERT INTO source_file_maps(project_id,source_id,generation,entry_count,payload) VALUES(?,?,?,?,?);",
                std::array<std::string, 5>{project_id_, identity.id, std::to_string(generation),
                                           std::to_string(file.source_map.size()), stored_source_map->payload});
            if (!saved_map)
                return std::unexpected(saved_map.error());
            constexpr std::size_t maximum_map_offset_rows_per_insert{999U / 15U};
            for (std::size_t offset{}; offset < stored_source_map->entry_offsets.size();
                 offset += maximum_map_offset_rows_per_insert) {
                const auto count = std::min(maximum_map_offset_rows_per_insert,
                                            stored_source_map->entry_offsets.size() - offset);
                std::string sql{
                    "INSERT INTO source_file_map_entry_offsets(project_id,source_id,generation,entry_ordinal,"
                    "payload_offset,payload_length,entity_kind,range_role,entity_id,owner_id,start_line,start_column,end_line,end_column,"
                    "has_edit_target) VALUES "};
                std::vector<std::string> values;
                    values.reserve(count * 15U);
                for (std::size_t index{}; index < count; ++index) {
                    const auto& entry = stored_source_map->entry_offsets[offset + index];
                    if (index != 0U)
                        sql.push_back(',');
                    sql += "(?,?,?,?,?,?,?,?,?,?,?,?,?,?,?)";
                    values.push_back(project_id_);
                    values.push_back(identity.id);
                    values.push_back(std::to_string(generation));
                    values.push_back(std::to_string(entry.ordinal));
                    values.push_back(std::to_string(entry.payload_offset));
                    values.push_back(std::to_string(entry.payload_length));
                    values.push_back(std::to_string(entry.entity_kind));
                    values.push_back(std::to_string(entry.range_role));
                    values.push_back(entry.entity_id);
                    values.push_back(entry.owner_id);
                    values.push_back(std::to_string(entry.start_line));
                    values.push_back(std::to_string(entry.start_column));
                    values.push_back(std::to_string(entry.end_line));
                    values.push_back(std::to_string(entry.end_column));
                    values.push_back(entry.has_edit_target ? "1" : "0");
                }
                if (const auto saved_offsets = connection_->execute_cached(sql, values); !saved_offsets)
                    return std::unexpected(saved_offsets.error());
            }
        }
        if (const auto cleared = connection_->execute_cached(
                "DELETE FROM source_file_function_linkages WHERE project_id=? AND source_id=?;",
                std::array<std::string, 2>{project_id_, identity.id}); !cleared)
            return std::unexpected(cleared.error());
        constexpr std::size_t maximum_linkage_rows_per_insert{999U / 8U};
        for (std::size_t offset{}; offset < file.function_linkages.size(); offset += maximum_linkage_rows_per_insert) {
            const auto count = std::min(maximum_linkage_rows_per_insert, file.function_linkages.size() - offset);
            std::string sql{
                "INSERT INTO source_file_function_linkages(project_id,source_id,generation,function_id,qualified_name,"
                "link_name,c_linkage,diagnostic) VALUES "};
            std::vector<std::string> values;
            values.reserve(count * 8U);
            for (std::size_t index{}; index < count; ++index) {
                const auto& linkage = file.function_linkages[offset + index];
                if (index != 0U)
                    sql.push_back(',');
                sql += "(?,?,?,?,?,?,?,?)";
                values.push_back(project_id_);
                values.push_back(identity.id);
                values.push_back(std::to_string(generation));
                values.push_back(linkage.function_id);
                values.push_back(linkage.qualified_name);
                values.push_back(linkage.link_name);
                values.push_back(linkage.c_linkage ? "1" : "0");
                values.push_back(linkage.diagnostic);
            }
            if (const auto inserted = connection_->execute_cached(sql, values); !inserted)
                return std::unexpected(inserted.error());
        }
        if (const auto cleared = connection_->execute_cached(
                "DELETE FROM source_file_global_linkages WHERE project_id=? AND source_id=?;",
                std::array<std::string, 2>{project_id_, identity.id}); !cleared)
            return std::unexpected(cleared.error());
        constexpr std::size_t maximum_global_linkage_rows_per_insert{999U / 7U};
        for (std::size_t offset{}; offset < file.global_linkages.size();
             offset += maximum_global_linkage_rows_per_insert) {
            const auto count = std::min(maximum_global_linkage_rows_per_insert,
                                        file.global_linkages.size() - offset);
            std::string sql{
                "INSERT INTO source_file_global_linkages(project_id,source_id,generation,global_id,qualified_name,"
                "link_name,diagnostic) VALUES "};
            std::vector<std::string> values;
            values.reserve(count * 7U);
            for (std::size_t index{}; index < count; ++index) {
                const auto& linkage = file.global_linkages[offset + index];
                if (index != 0U)
                    sql.push_back(',');
                sql += "(?,?,?,?,?,?,?)";
                values.push_back(project_id_);
                values.push_back(identity.id);
                // The filesystem/index coordinator may advance the committed generation beyond the renderer's
                // requested generation. Linkage rows must be fenced to the state row committed by this transaction.
                values.push_back(std::to_string(generation));
                values.push_back(linkage.global_id);
                values.push_back(linkage.qualified_name);
                values.push_back(linkage.link_name);
                values.push_back(linkage.diagnostic);
            }
            if (const auto inserted = connection_->execute_cached(sql, values); !inserted)
                return std::unexpected(inserted.error());
        }
        if (const auto committed = transaction->commit(); !committed)
            return std::unexpected(committed.error());
        span.attribute("recode.dependency_index.source_file.semantic_insert_batches",
                       static_cast<std::int64_t>(semantic_insert_batches));
        span.attribute("recode.dependency_index.source_file.include_insert_batches",
                       static_cast<std::int64_t>(include_insert_batches));
        span.attribute("recode.dependency_index.source_file.edges_reused", edge_snapshot_reused);
        span.attribute("recode.dependency_index.transaction_us",
                       std::chrono::duration_cast<std::chrono::microseconds>(
                           std::chrono::steady_clock::now() - transaction_started)
                           .count());
        span.result("committed");
        return {};
    }

    /// Removes only one file's indexed generation and outgoing semantic/include edges.
    /// @param identity Physical file identity that was removed or replaced by a current layout.
    /// @return Success after dependent-file summary counters and outgoing edges update transactionally.
    [[nodiscard]] core::Result<void> remove_source_file(const core::SourceFileIdentity& identity) {
        if (identity.id.empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Removing a source-file index row requires a stable identity"));
        std::scoped_lock lock{mutex_};
        auto transaction = begin_transaction();
        if (!transaction)
            return std::unexpected(transaction.error());
        for (const auto table : {"source_file_dependencies", "source_file_function_linkages",
                                 "source_file_global_linkages", "source_file_maps", "source_file_state"}) {
            const auto result = connection_->execute_cached(
                std::string("DELETE FROM ") + table + " WHERE project_id=? AND source_id=?;",
                std::array<std::string, 2>{project_id_, identity.id});
            if (!result)
                return std::unexpected(result.error());
        }
        return transaction->commit();
    }

    /// Returns files that use one entity or directly include one typed target, with bounded keyset paging.
    /// @param kind Entity-use or direct-include edge selector.
    /// @param entity Entity key required for semantic-use lookups; ignored for include lookups.
    /// @param included_file Typed target required for direct-include lookups; ignored for entity lookups.
    /// @param after Exclusive physical file identity cursor; an empty identity starts at the first indexed result.
    /// @param limit Maximum returned file identities, bounded at 500.
    /// @return Reverse-index page plus O(1) trigger-maintained pending/incomplete coverage counters.
    [[nodiscard]] core::Result<DependentSourceFilePage>
    query_dependent_source_files(SourceFileDependencyKind kind, const DependencyKey& entity,
                                 const core::SourceFileIdentity& included_file,
                                 const core::SourceFileIdentity& after, std::uint32_t limit) const {
        if (limit == 0U || limit > 500U ||
            (kind == SourceFileDependencyKind::entity && entity.entity_id.empty()) ||
            (kind == SourceFileDependencyKind::included_file && included_file.id.empty()))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Source-file reverse lookup requires a key and limit 1..500"));
        std::scoped_lock lock{mutex_};
        auto page = query_source_file_page_locked(kind, entity, included_file, after, limit);
        if (!page)
            return std::unexpected(page.error());
        return page;
    }

    /// Returns direct includers for a bounded set of changed files using one reverse-index query.
    /// @param included_files Sorted distinct include targets captured by one source-layout mutation.
    /// @param after Exclusive file cursor shared across every target in the set.
    /// @param limit Maximum returned file identities, bounded at 500.
    /// @return A deduplicated dependent-file page plus O(1) pending/incomplete coverage counters.
    [[nodiscard]] core::Result<DependentSourceFilePage>
    query_dependent_source_files(std::span<const core::SourceFileIdentity> included_files,
                                 const core::SourceFileIdentity& after, std::uint32_t limit) const {
        constexpr std::size_t maximum_include_targets{256U};
        if (included_files.empty() || included_files.size() > maximum_include_targets || limit == 0U || limit > 500U ||
            std::ranges::any_of(included_files, [](const auto& identity) {
                return identity.id.empty() || identity.id.size() > 4096U;
            }) ||
            !std::ranges::is_sorted(included_files) ||
            std::ranges::adjacent_find(included_files) != included_files.end())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Source-file include reverse lookup requires 1..256 sorted distinct file IDs and a limit 1..500"));
        std::scoped_lock lock{mutex_};
        auto page = query_source_file_page_locked(included_files, after, limit);
        if (!page)
            return std::unexpected(page.error());
        return page;
    }

    /// Returns semantic source-file dependents for a bounded set of keys in one indexed SQL query.
    /// Matching files are distinct even when they use multiple keys from the same mutation batch.
    [[nodiscard]] core::Result<DependentSourceFilePage>
    query_dependent_source_files(std::span<const DependencyKey> entities,
                                 const core::SourceFileIdentity& after, std::uint32_t limit) const {
        constexpr std::size_t maximum_keys{256U};
        if (entities.empty() || entities.size() > maximum_keys || limit == 0U || limit > 500U ||
            std::ranges::any_of(entities, [](const auto& key) {
                return key.entity_id.empty() || key.entity_id.size() > 4096U || key.facet.size() > 4096U ||
                       static_cast<std::uint8_t>(key.entity_kind) >
                           static_cast<std::uint8_t>(DependencyEntityKind::namespace_id);
            }) ||
            (!after.id.empty() && after.id.size() > 4096U))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Batched source-file reverse lookup requires 1..256 valid keys and a limit of 1..500"));
        std::scoped_lock lock{mutex_};
        auto page = query_source_file_page_locked(entities, after, limit);
        if (!page)
            return std::unexpected(page.error());
        return page;
    }

    /// Adds generic file identities to one coordinator run's deduplicated source-refresh worklist.
    /// Repeated discoveries through semantic, include, and function-owner paths produce one durable row.
    [[nodiscard]] core::Result<void>
    stage_source_refresh_files(std::uint64_t task_id, std::uint64_t run_id,
                               std::span<const core::SourceFileIdentity> source_files) {
        constexpr auto maximum_sqlite_integer = static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max());
        constexpr std::size_t maximum_staged_source_files{1'000U};
        // Four bind parameters per row stay below SQLite builds with the historical 999-variable cap.
        constexpr std::size_t maximum_files_per_insert{200U};
        if (task_id == 0U || run_id == 0U || task_id > maximum_sqlite_integer || run_id > maximum_sqlite_integer ||
            source_files.size() > maximum_staged_source_files ||
            std::ranges::any_of(source_files, [](const auto& identity) {
                return identity.id.empty() || identity.id.size() > 4096U;
            }))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Source-refresh file staging requires a valid run and at most 1,000 identities"));
        if (source_files.empty())
            return {};

        std::scoped_lock lock{mutex_};
        auto transaction = begin_transaction();
        if (!transaction)
            return std::unexpected(transaction.error());
        for (std::size_t begin{}; begin < source_files.size(); begin += maximum_files_per_insert) {
            const auto count = std::min(maximum_files_per_insert, source_files.size() - begin);
            std::string sql{"INSERT OR IGNORE INTO source_refresh_worklist(project_id,task_id,run_id,item_kind,function_identity,"
                            "source_id) VALUES"};
            std::vector<std::string> values;
            values.reserve(count * 4U);
            for (std::size_t offset{}; offset < count; ++offset) {
                if (offset != 0U)
                    sql += ",";
                sql += "(?,?,?,'source_file','',?)";
                values.push_back(project_id_);
                values.push_back(std::to_string(task_id));
                values.push_back(std::to_string(run_id));
                values.push_back(source_files[begin + offset].id);
            }
            sql += ";";
            if (const auto inserted = connection_->execute_cached(sql, values); !inserted)
                return std::unexpected(inserted.error());
        }
        return transaction->commit();
    }

    /// Reads at most 1,000 distinct staged files after a file-ID cursor.
    [[nodiscard]] core::Result<SourceRefreshFilePage>
    query_source_refresh_files(std::uint64_t task_id, std::uint64_t run_id,
                               const core::SourceFileIdentity& after, std::uint32_t limit) const {
        constexpr auto maximum_sqlite_integer = static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max());
        if (task_id == 0U || run_id == 0U || task_id > maximum_sqlite_integer || run_id > maximum_sqlite_integer ||
            limit == 0U || limit > 1'000U ||
            (!after.id.empty() && after.id.size() > 4096U))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Source-refresh file page requires a valid run and limit 1..1000"));
        std::scoped_lock lock{mutex_};
        std::string sql = "SELECT source_id FROM source_refresh_worklist WHERE project_id=? "
                          "AND task_id=? AND run_id=? AND item_kind='source_file' ";
        std::vector<std::string> values{project_id_, std::to_string(task_id), std::to_string(run_id)};
        if (!after.id.empty()) {
            sql += "AND source_id>? ";
            values.push_back(after.id);
        }
        sql += "ORDER BY source_id LIMIT ?;";
        values.push_back(std::to_string(static_cast<std::uint64_t>(limit) + 1U));
        const auto rows = connection_->query_text_rows(sql, values);
        if (!rows)
            return std::unexpected(rows.error());
        SourceRefreshFilePage page;
        const auto count = std::min<std::size_t>(rows->size(), limit);
        page.source_files.reserve(count);
        for (std::size_t index{}; index < count; ++index) {
            const auto identity = parse_source_file_identity((*rows)[index]);
            if (!identity)
                return std::unexpected(identity.error());
            page.source_files.push_back(*identity);
        }
        if (rows->size() > limit && !page.source_files.empty())
            page.next_cursor = page.source_files.back();
        return page;
    }

    /// Adds stable function identities to one coordinator run's deduplicated decompilation worklist.
    [[nodiscard]] core::Result<void>
    stage_source_refresh_functions(std::uint64_t task_id, std::uint64_t run_id,
                                   std::span<const std::string> functions) {
        constexpr auto maximum_sqlite_integer = static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max());
        if (task_id == 0U || run_id == 0U || task_id > maximum_sqlite_integer || run_id > maximum_sqlite_integer ||
            functions.size() > 500U ||
            std::ranges::any_of(functions, [](const auto& identity) { return identity.empty() || identity.size() > 4096U; }))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Source-refresh function staging requires a valid run and at most 500 identities"));
        if (functions.empty())
            return {};
        std::scoped_lock lock{mutex_};
        auto transaction = begin_transaction();
        if (!transaction)
            return std::unexpected(transaction.error());
        std::string sql{"INSERT OR IGNORE INTO source_refresh_worklist(project_id,task_id,run_id,item_kind,function_identity,"
                        "source_id) VALUES"};
        std::vector<std::string> values;
        values.reserve(functions.size() * 3U);
        for (std::size_t index{}; index < functions.size(); ++index) {
            if (index != 0U)
                sql += ",";
            sql += "(?,?,?,'function',?,'')";
            values.push_back(project_id_);
            values.push_back(std::to_string(task_id));
            values.push_back(std::to_string(run_id));
            values.push_back(functions[index]);
        }
        sql += ";";
        const auto inserted = connection_->execute_cached(sql, values);
        if (!inserted)
            return std::unexpected(inserted.error());
        return transaction->commit();
    }

    /// Reads at most 500 distinct function identities after the supplied stable cursor.
    [[nodiscard]] core::Result<std::pair<std::vector<std::string>, bool>>
    query_source_refresh_functions(std::uint64_t task_id, std::uint64_t run_id, std::string_view after,
                                  std::uint32_t limit) const {
        constexpr auto maximum_sqlite_integer = static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max());
        if (task_id == 0U || run_id == 0U || task_id > maximum_sqlite_integer || run_id > maximum_sqlite_integer ||
            after.size() > 4096U || limit == 0U || limit > 500U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Source-refresh function page requires a valid run and limit 1..500"));
        std::scoped_lock lock{mutex_};
        const auto rows = connection_->query_text_rows(
            "SELECT function_identity FROM source_refresh_worklist WHERE project_id=? AND task_id=? AND run_id=? "
            "AND item_kind='function' AND function_identity>? ORDER BY function_identity LIMIT ?;",
            std::array<std::string, 5>{project_id_, std::to_string(task_id), std::to_string(run_id), std::string(after),
                                       std::to_string(static_cast<std::uint64_t>(limit) + 1U)});
        if (!rows)
            return std::unexpected(rows.error());
        const auto count = std::min<std::size_t>(rows->size(), limit);
        std::vector<std::string> identities;
        identities.reserve(count);
        for (std::size_t index{}; index < count; ++index) {
            if ((*rows)[index].size() != 1U || (*rows)[index].front().empty())
                return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                         "Source-refresh function worklist returned an invalid row"));
            identities.push_back((*rows)[index].front());
        }
        return std::pair{std::move(identities), rows->size() > limit};
    }

    /// Removes one completed or superseded coordinator run's temporary file set.
    [[nodiscard]] core::Result<void> clear_source_refresh_files(std::uint64_t task_id, std::uint64_t run_id) {
        constexpr auto maximum_sqlite_integer = static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max());
        if (task_id == 0U || run_id == 0U || task_id > maximum_sqlite_integer || run_id > maximum_sqlite_integer)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Clearing source-refresh work requires a valid task run"));
        std::scoped_lock lock{mutex_};
        const auto removed = connection_->execute_cached(
            "DELETE FROM source_refresh_worklist WHERE project_id=? AND task_id=? AND run_id=?;",
            std::array<std::string, 3>{project_id_, std::to_string(task_id), std::to_string(run_id)});
        if (!removed)
            return std::unexpected(removed.error());
        return {};
    }

    /// Returns one bounded keyset page of file rows left pending by an interrupted publisher.
    [[nodiscard]] core::Result<PendingSourceFilePage>
    query_pending_source_files(const core::SourceFileIdentity& after, std::uint32_t limit) const {
        if (limit == 0U || limit > 500U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Pending-file recovery page size must be between 1 and 500"));
        std::scoped_lock lock{mutex_};
        std::string sql = "SELECT source_id FROM source_file_state WHERE project_id=? "
                          "AND publication_state='pending' ";
        std::vector<std::string> values{project_id_};
        if (!after.id.empty()) {
            sql += "AND source_id>? ";
            values.push_back(after.id);
        }
        sql += "ORDER BY source_id LIMIT ?;";
        values.push_back(std::to_string(static_cast<std::uint64_t>(limit) + 1U));
        const auto rows = connection_->query_text_rows(sql, values);
        if (!rows)
            return std::unexpected(rows.error());
        PendingSourceFilePage page;
        const auto count = std::min<std::size_t>(rows->size(), limit);
        page.source_files.reserve(count);
        for (std::size_t index{}; index < count; ++index) {
            const auto identity = parse_source_file_identity((*rows)[index]);
            if (!identity)
                return std::unexpected(identity.error());
            page.source_files.push_back(*identity);
        }
        if (rows->size() > limit && !page.source_files.empty())
            page.next_cursor = page.source_files.back();
        return page;
    }

    /// Resolves one source-file index row so obsolete regeneration can remove its prior generated path.
    [[nodiscard]] core::Result<std::optional<SourceFileIndexRecord>>
    source_file_record(const core::SourceFileIdentity& identity) const {
        if (identity.id.empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Source-file state lookup requires a stable identity"));
        std::unique_lock<std::mutex> writer_connection_lock{mutex_, std::defer_lock};
        if (!source_read_connection_)
            writer_connection_lock.lock();
        const auto& query_connection = source_read_connection_ ? source_read_connection_ : connection_;
        const auto rows = query_connection->query_text_rows(
            "SELECT relative_path,generation,project_revision,content_digest,dependency_coverage,publication_state,"
            "artifact_metadata_json "
            "FROM source_file_state WHERE project_id=? AND source_id=?;",
            std::array<std::string, 2>{project_id_, identity.id});
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->empty())
            return std::optional<SourceFileIndexRecord>{};
        if (rows->size() != 1U || rows->front().size() != 7U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "Source-file state lookup returned a malformed row"));
        const auto generation = dependency_index_detail::parse_u64(rows->front()[1], "source generation");
        const auto revision = dependency_index_detail::parse_u64(rows->front()[2], "source revision");
        const auto coverage = parse_source_coverage(rows->front()[4]);
        const auto metadata = dependency_index_detail::parse_artifact_metadata(rows->front()[6]);
        if (!generation || !revision || !coverage || !metadata)
            return std::unexpected(!generation ? generation.error() : !revision ? revision.error() :
                                   !coverage ? coverage.error() : metadata.error());
        return std::optional<SourceFileIndexRecord>{SourceFileIndexRecord{
            identity, rows->front()[0], *generation, *revision, rows->front()[3], *coverage,
            rows->front()[5] == "pending", *metadata}};
    }

    /// Returns linker identities from the exact currently published source-file generation.
    /// @param identity Stable generated-file identity.
    /// @return At most 9,000 typed identities selected through the source-file primary key.
    [[nodiscard]] core::Result<std::vector<core::SourceMaterializationFunctionLinkage>>
    source_file_function_linkages(const core::SourceFileIdentity& identity) const {
        if (identity.id.empty() || identity.id.size() > 4096U)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Function-linkage lookup requires a stable generated-file identity"));
        telemetry::Span span{"dependency_index.source_file.function_linkages_lookup",
                             telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "decompilation_index"};
        const auto lock_started = std::chrono::steady_clock::now();
        std::unique_lock<std::mutex> writer_connection_lock{mutex_, std::defer_lock};
        if (!source_read_connection_)
            writer_connection_lock.lock();
        const auto lock_acquired = std::chrono::steady_clock::now();
        span.attribute("recode.dependency_index.mutex_wait_us",
                       source_read_connection_ ? std::int64_t{0} :
                                                std::chrono::duration_cast<std::chrono::microseconds>(
                                                    lock_acquired - lock_started)
                                                    .count());
        span.attribute("recode.dependency_index.source_file.read_connection", source_read_connection_ != nullptr);
        const auto query_started = lock_acquired;
        const auto& query_connection = source_read_connection_ ? source_read_connection_ : connection_;
        const auto rows = query_connection->query_text_rows(
            "SELECT l.function_id,l.qualified_name,l.link_name,l.c_linkage,l.diagnostic "
            "FROM source_file_function_linkages AS l JOIN source_file_state AS s "
            "ON s.project_id=l.project_id AND s.source_id=l.source_id AND s.generation=l.generation "
            "WHERE l.project_id=? AND l.source_id=? AND s.publication_state='current' "
            "ORDER BY l.function_id LIMIT 9001;",
            std::array<std::string, 2>{project_id_, identity.id});
        span.attribute("recode.dependency_index.query_elapsed_us",
                       std::chrono::duration_cast<std::chrono::microseconds>(
                           std::chrono::steady_clock::now() - query_started)
                           .count());
        if (!rows) {
            span.fail(rows.error(), "query_failed");
            return std::unexpected(rows.error());
        }
        if (rows->size() > 9000U)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "Published function linker metadata exceeds the 9,000-entry lookup budget"));
        std::vector<core::SourceMaterializationFunctionLinkage> result;
        result.reserve(rows->size());
        for (const auto& row : *rows) {
            if (row.size() != 5U || (row[3] != "0" && row[3] != "1"))
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::projection_failure,
                    "Published function linker metadata contains a malformed row"));
            result.push_back({row[0], row[1], row[2], row[3] == "1", row[4]});
        }
        span.attribute("recode.source.function_linkage.count", static_cast<std::int64_t>(result.size()));
        span.result("current_generation_loaded");
        return result;
    }

    /// Loads the typed source map committed with the current publication generation of one physical file.
    [[nodiscard]] core::Result<std::optional<core::SourceMaterializationSourceMapSnapshot>>
    source_file_source_map(const core::SourceFileIdentity& identity) const {
        if (identity.id.empty() || identity.id.size() > 4096U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Source-map lookup requires a valid source-file identity"));
        std::scoped_lock lock{mutex_};
        const auto rows = connection_->query_text_rows(
            "SELECT s.relative_path,s.generation,s.project_revision,s.content_digest,m.entry_count,m.payload "
            "FROM source_file_state AS s JOIN source_file_maps AS m ON m.project_id=s.project_id "
            "AND m.source_id=s.source_id AND m.generation=s.generation "
            "WHERE s.project_id=? AND s.source_id=? AND s.publication_state='current';",
            std::array<std::string, 2>{project_id_, identity.id});
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->empty())
            return std::optional<core::SourceMaterializationSourceMapSnapshot>{};
        if (rows->size() != 1U || rows->front().size() != 6U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "Source-map snapshot query returned a malformed row"));
        const auto generation = dependency_index_detail::parse_u64(rows->front()[1], "source-map generation");
        const auto revision = dependency_index_detail::parse_u64(rows->front()[2], "source-map project revision");
        const auto count = dependency_index_detail::parse_u64(rows->front()[4], "source-map entry count");
        if (!generation || !revision || !count || *count > dependency_index_detail::maximum_source_map_entries)
            return std::unexpected(!generation ? generation.error() : !revision ? revision.error()
                                      : !count ? count.error()
                                               : core::Error::make(core::DiagnosticCode::projection_failure,
                                                                   "Source-map snapshot exceeds its entry-count limit"));
        auto snapshot = dependency_index_detail::deserialize_source_map(
            rows->front()[5], identity.id, rows->front()[0], *generation, *revision, rows->front()[3],
            static_cast<std::size_t>(*count));
        if (!snapshot)
            return std::unexpected(snapshot.error());
        return std::optional<core::SourceMaterializationSourceMapSnapshot>{std::move(*snapshot)};
    }

    /// Reads one indexed ordinal page of typed mappings, decoding at most `limit` entries.
    [[nodiscard]] core::Result<std::optional<core::SourceMaterializationSourceMapPage>>
    source_file_source_map_page(const core::SourceFileIdentity& identity,
                                std::span<const core::SourceMaterializationSourceMapEntity> entity_filter,
                                std::optional<std::uint64_t> after_ordinal, std::size_t limit) const {
        constexpr auto maximum_page_size = core::contracts::maximum_source_materialization_map_page_size;
        if (identity.id.empty() || identity.id.size() > 4096U || limit == 0U || limit > maximum_page_size ||
            entity_filter.size() > core::contracts::maximum_source_materialization_map_filter_size ||
            (after_ordinal && *after_ordinal >= dependency_index_detail::maximum_source_map_entries))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Source-map page requires a valid file identity, cursor, and a page size from 1 to 256"));
        telemetry::Span span{"dependency_index.source_map.page", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "decompilation_index"};
        span.attribute("recode.source.map.page.limit", static_cast<std::int64_t>(limit));
        span.attribute("recode.source.map.page.filter_count", static_cast<std::int64_t>(entity_filter.size()));
        if (after_ordinal)
            span.attribute("recode.source.map.page.after_ordinal", static_cast<std::int64_t>(*after_ordinal));
        std::scoped_lock lock{mutex_};
        const auto metadata = connection_->query_text_rows(
            "SELECT s.relative_path,s.generation,s.project_revision,s.content_digest,m.entry_count "
            "FROM source_file_state AS s JOIN source_file_maps AS m ON m.project_id=s.project_id "
            "AND m.source_id=s.source_id AND m.generation=s.generation "
            "WHERE s.project_id=? AND s.source_id=? AND s.publication_state='current';",
            std::array<std::string, 2>{project_id_, identity.id});
        if (!metadata)
            return std::unexpected(metadata.error());
        if (metadata->empty()) {
            span.result("no_current_map");
            return std::optional<core::SourceMaterializationSourceMapPage>{};
        }
        if (metadata->size() != 1U || metadata->front().size() != 5U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "Source-map page metadata query returned a malformed row"));
        const auto generation = dependency_index_detail::parse_u64(metadata->front()[1], "source-map generation");
        const auto revision = dependency_index_detail::parse_u64(metadata->front()[2], "source-map project revision");
        const auto entry_count = dependency_index_detail::parse_u64(metadata->front()[4], "source-map entry count");
        if (!generation || !revision || !entry_count || *generation == 0U ||
            *entry_count > dependency_index_detail::maximum_source_map_entries)
            return std::unexpected(!generation ? generation.error() : !revision ? revision.error()
                                      : !entry_count ? entry_count.error()
                                                     : core::Error::make(core::DiagnosticCode::projection_failure,
                                                                         "Source-map page metadata is out of range"));
        core::SourceMaterializationSourceMapPage page;
        page.relative_path = metadata->front()[0];
        page.file_generation = *generation;
        page.project_revision = *revision;
        page.content_digest = metadata->front()[3];
        page.total_entries = *entry_count;
        page.entries.reserve(limit);
        std::string page_sql{
            "SELECT o.entry_ordinal,substr(CAST(m.payload AS BLOB),o.payload_offset+1,o.payload_length) "
            "FROM source_file_map_entry_offsets AS o "
            "JOIN source_file_maps AS m ON m.project_id=o.project_id AND m.source_id=o.source_id "
            "AND m.generation=o.generation "
            "WHERE o.project_id=? AND o.source_id=? AND o.generation=? AND o.entry_ordinal>? "};
        std::vector<std::string> page_parameters{project_id_, identity.id, std::to_string(*generation),
                                                 after_ordinal ? std::to_string(*after_ordinal) : std::string{"-1"}};
        if (!entity_filter.empty()) {
            const bool owner_index = std::ranges::all_of(entity_filter, [](const auto& entity) {
                return !entity.owner_id.empty();
            });
            page_sql.replace(page_sql.find("FROM source_file_map_entry_offsets AS o"),
                             std::string_view{"FROM source_file_map_entry_offsets AS o"}.size(),
                             owner_index
                                 ? "FROM source_file_map_entry_offsets AS o INDEXED BY source_file_map_entry_by_owner"
                                 : "FROM source_file_map_entry_offsets AS o INDEXED BY source_file_map_entry_by_identity");
            page_sql += "AND (";
            for (std::size_t index{}; index < entity_filter.size(); ++index) {
                const auto& entity = entity_filter[index];
                if ((entity.entity_id.empty() && entity.owner_id.empty()) || entity.entity_id.size() > 4096U ||
                    entity.owner_id.size() > 4096U ||
                    static_cast<std::uint8_t>(entity.entity_kind) >
                        static_cast<std::uint8_t>(core::SourceMaterializationEntityKind::name_space))
                    return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                             "Source-map entity filter contains an invalid identity"));
                if (index != 0U)
                    page_sql += " OR ";
                if (entity.entity_id.empty()) {
                    page_sql += "(o.entity_kind=? AND o.owner_id=?)";
                    page_parameters.push_back(std::to_string(static_cast<std::uint8_t>(entity.entity_kind)));
                    page_parameters.push_back(entity.owner_id);
                    continue;
                }
                page_sql += entity.owner_id.empty() ? "(o.entity_kind=? AND o.entity_id=?)"
                                                    : "(o.entity_kind=? AND o.entity_id=? AND o.owner_id=?)";
                page_parameters.push_back(std::to_string(static_cast<std::uint8_t>(entity.entity_kind)));
                page_parameters.push_back(entity.entity_id);
                if (!entity.owner_id.empty())
                    page_parameters.push_back(entity.owner_id);
            }
            page_sql += ") ";
        }
        page_sql += "ORDER BY o.entry_ordinal ASC LIMIT ?;";
        page_parameters.push_back(std::to_string(limit + 1U));
        const auto rows = connection_->query_text_rows(page_sql, page_parameters);
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->size() > limit) {
            const auto& continuation_row = rows->at(limit - 1U);
            if (continuation_row.size() != 2U)
                return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                         "Source-map continuation row is malformed"));
            const auto continuation = dependency_index_detail::parse_u64(continuation_row[0],
                                                                          "source-map continuation ordinal");
            if (!continuation)
                return std::unexpected(continuation.error());
            page.next_cursor = *continuation;
        }
        const auto decoded_count = std::min(limit, rows->size());
        for (std::size_t index{}; index < decoded_count; ++index) {
            const auto& row = rows->at(index);
            if (row.size() != 2U)
                return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                         "Source-map page row returned malformed columns"));
            const auto ordinal = dependency_index_detail::parse_u64(row[0], "source-map entry ordinal");
            if (!ordinal || *ordinal >= *entry_count)
                return std::unexpected(ordinal ? core::Error::make(core::DiagnosticCode::projection_failure,
                                                                    "Source-map page ordinal exceeds its map")
                                               : ordinal.error());
            std::string single_entry{dependency_index_detail::source_map_payload_prefix};
            single_entry.append("1:1");
            single_entry.append(row[1]);
            auto decoded = dependency_index_detail::deserialize_source_map(
                single_entry, identity.id, page.relative_path, page.file_generation, page.project_revision,
                page.content_digest, 1U);
            if (!decoded)
                return std::unexpected(decoded.error());
            if (decoded->entries.size() != 1U)
                return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                         "Source-map page entry could not be decoded"));
            page.entries.push_back(std::move(decoded->entries.front()));
        }
        span.attribute("recode.source.map.page.total_entries", static_cast<std::int64_t>(*entry_count));
        span.attribute("recode.source.map.page.returned_entries", static_cast<std::int64_t>(page.entries.size()));
        span.attribute("recode.source.map.page.generation", static_cast<std::int64_t>(page.file_generation));
        span.result(page.next_cursor ? "page_has_more" : "page_complete");
        return std::optional<core::SourceMaterializationSourceMapPage>{std::move(page)};
    }

    /// Reads one indexed page from a function artifact's normalized semantic source-map rows.
    [[nodiscard]] core::Result<std::optional<core::SourceMaterializationFunctionMapPage>>
    source_function_map_page(std::string_view function_identity,
                             core::SourceMaterializationFunctionMapKind map_kind,
                             std::optional<std::uint64_t> after_ordinal, std::size_t limit) const {
        if (function_identity.empty() || function_identity.size() > 512U || limit == 0U || limit > 256U ||
            static_cast<std::uint8_t>(map_kind) >
                static_cast<std::uint8_t>(core::SourceMaterializationFunctionMapKind::high_pcode) ||
            (after_ordinal && *after_ordinal >= dependency_index_detail::maximum_source_map_entries))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Function source-map page identity or limit is invalid"));
        const auto kind = std::to_string(static_cast<std::uint8_t>(map_kind));
        telemetry::Span span{"dependency_index.function_source_map.page", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "decompilation_index"};
        span.attribute("recode.function.id", function_identity);
        span.attribute("recode.source.map.kind", kind);
        span.attribute("recode.source.map.page.limit", static_cast<std::int64_t>(limit));
        if (after_ordinal)
            span.attribute("recode.source.map.page.after_ordinal", static_cast<std::int64_t>(*after_ordinal));
        std::scoped_lock lock{mutex_};
        const auto metadata = connection_->query_text_rows(
            "SELECT a.input_fingerprint,a.source_task_run_id,COALESCE(m.entry_count,0),"
            "CASE WHEN m.map_kind IS NULL THEN 0 ELSE 1 END "
            "FROM function_artifacts AS a LEFT JOIN function_artifact_source_map_kinds AS m "
            "ON m.function_identity=a.function_identity AND m.map_kind=? WHERE a.function_identity=? "
            "AND a.schema_version=1;",
            std::array<std::string, 2>{kind, std::string(function_identity)});
        if (!metadata)
            return std::unexpected(metadata.error());
        if (metadata->empty()) {
            span.result("no_current_artifact");
            return std::optional<core::SourceMaterializationFunctionMapPage>{};
        }
        if (metadata->size() != 1U || metadata->front().size() != 4U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "Function source-map metadata query returned a malformed row"));
        if (metadata->front()[3] != "1") {
            span.result("no_cached_function_source_map");
            return std::optional<core::SourceMaterializationFunctionMapPage>{};
        }
        const auto run_id = dependency_index_detail::parse_u64(metadata->front()[1], "source-map artifact run ID");
        const auto total = dependency_index_detail::parse_u64(metadata->front()[2], "function source-map entry count");
        if (!run_id || !total || *total > dependency_index_detail::maximum_source_map_entries)
            return std::unexpected(!run_id ? run_id.error()
                                   : !total   ? total.error()
                                              : core::Error::make(core::DiagnosticCode::projection_failure,
                                                                  "Function source-map entry count exceeds its limit"));
        const auto latest_run = latest_function_run_locked(function_identity);
        if (!latest_run)
            return std::unexpected(latest_run.error());
        if (*latest_run > *run_id) {
            span.result("artifact_superseded");
            return std::optional<core::SourceMaterializationFunctionMapPage>{};
        }
        if (after_ordinal && *after_ordinal >= *total)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Function source-map cursor exceeds the current map"));
        const auto rows = connection_->query_text_rows(
            "SELECT entry_ordinal,payload_json FROM function_artifact_source_map_entries "
            "WHERE function_identity=? AND map_kind=? AND entry_ordinal>? "
            "ORDER BY entry_ordinal ASC LIMIT ?;",
            std::array<std::string, 4>{std::string(function_identity), kind,
                                       after_ordinal ? std::to_string(*after_ordinal) : std::string{"-1"},
                                       std::to_string(limit + 1U)});
        if (!rows)
            return std::unexpected(rows.error());
        core::SourceMaterializationFunctionMapPage page;
        page.function_identity = std::string(function_identity);
        page.input_fingerprint = metadata->front()[0];
        page.source_task_run_id = *run_id;
        page.map_kind = map_kind;
        page.total_entries = *total;
        page.entries_json.reserve(std::min(limit, rows->size()));
        if (rows->size() > limit) {
            const auto ordinal = dependency_index_detail::parse_u64(rows->at(limit - 1U)[0],
                                                                     "function source-map continuation ordinal");
            if (!ordinal)
                return std::unexpected(ordinal.error());
            page.next_cursor = *ordinal;
        }
        std::uint64_t expected_ordinal = after_ordinal ? *after_ordinal + 1U : 0U;
        for (std::size_t index{}; index < std::min(limit, rows->size()); ++index) {
            const auto& row = rows->at(index);
            if (row.size() != 2U)
                return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                         "Function source-map page returned malformed columns"));
            const auto ordinal = dependency_index_detail::parse_u64(row[0], "function source-map row ordinal");
            if (!ordinal || *ordinal != expected_ordinal++ || row[1].empty())
                return std::unexpected(ordinal ? core::Error::make(
                                                    core::DiagnosticCode::projection_failure,
                                                    "Function source-map page contains a missing or malformed row")
                                               : ordinal.error());
            page.entries_json.push_back(row[1]);
        }
        span.attribute("recode.source.map.page.total_entries", static_cast<std::int64_t>(page.total_entries));
        span.attribute("recode.source.map.page.returned_entries", static_cast<std::int64_t>(page.entries_json.size()));
        span.attribute("recode.source.map.page.source_task_run_id", static_cast<std::int64_t>(page.source_task_run_id));
        span.result(page.next_cursor ? "page_has_more" : "page_complete");
        return std::optional<core::SourceMaterializationFunctionMapPage>{std::move(page)};
    }

    /// Reads at most 64 indexed ranges that contain one cursor, without loading the complete map payload.
    [[nodiscard]] core::Result<std::optional<core::SourceMaterializationSourceMapSnapshot>>
    source_file_source_map_candidates(const core::SourceFileIdentity& identity, std::uint32_t line,
                                      std::uint32_t column) const {
        constexpr std::size_t maximum_candidates{64U};
        if (identity.id.empty() || identity.id.size() > 4096U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Source-map lookup requires a valid source-file identity"));
        telemetry::Span span{"dependency_index.source_map.cursor_candidates", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "decompilation_index"};
        span.attribute("recode.source.map.cursor.line", static_cast<std::int64_t>(line));
        span.attribute("recode.source.map.cursor.column", static_cast<std::int64_t>(column));
        std::scoped_lock lock{mutex_};
        const auto metadata = connection_->query_text_rows(
            "SELECT s.relative_path,s.generation,s.project_revision,s.content_digest,m.entry_count "
            "FROM source_file_state AS s JOIN source_file_maps AS m ON m.project_id=s.project_id "
            "AND m.source_id=s.source_id AND m.generation=s.generation "
            "WHERE s.project_id=? AND s.source_id=? AND s.publication_state='current';",
            std::array<std::string, 2>{project_id_, identity.id});
        if (!metadata)
            return std::unexpected(metadata.error());
        if (metadata->empty()) {
            span.result("no_current_map");
            return std::optional<core::SourceMaterializationSourceMapSnapshot>{};
        }
        if (metadata->size() != 1U || metadata->front().size() != 5U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "Source-map cursor metadata query returned a malformed row"));
        const auto generation = dependency_index_detail::parse_u64(metadata->front()[1], "source-map generation");
        const auto revision = dependency_index_detail::parse_u64(metadata->front()[2], "source-map project revision");
        const auto entry_count = dependency_index_detail::parse_u64(metadata->front()[4], "source-map entry count");
        if (!generation || !revision || !entry_count || *generation == 0U ||
            *entry_count > dependency_index_detail::maximum_source_map_entries)
            return std::unexpected(!generation ? generation.error() : !revision ? revision.error()
                                      : !entry_count ? entry_count.error()
                                                     : core::Error::make(core::DiagnosticCode::projection_failure,
                                                                         "Source-map cursor metadata is out of range"));

        core::SourceMaterializationSourceMapSnapshot snapshot;
        snapshot.relative_path = metadata->front()[0];
        snapshot.file_generation = *generation;
        snapshot.project_revision = *revision;
        snapshot.content_digest = metadata->front()[3];
        snapshot.entries.reserve(maximum_candidates);
        if (*entry_count == 0U) {
            span.attribute("recode.source.map.entry_count", std::int64_t{0});
            span.attribute("recode.source.map.candidate_count", std::int64_t{0});
            span.result("empty_map");
            return std::optional<core::SourceMaterializationSourceMapSnapshot>{std::move(snapshot)};
        }

        const auto candidates = connection_->query_text_rows(
            "SELECT substr(CAST(m.payload AS BLOB),o.payload_offset+1,o.payload_length) "
            "FROM source_file_map_entry_offsets AS o INDEXED BY source_file_map_cursor_by_start "
            "JOIN source_file_maps AS m ON m.project_id=o.project_id AND m.source_id=o.source_id "
            "AND m.generation=o.generation "
            "WHERE o.project_id=? AND o.source_id=? AND o.generation=? AND o.start_line<=? AND o.end_line>=? "
            "AND (o.start_line<? OR o.start_column<=?) AND (o.end_line>? OR o.end_column>?) "
            "ORDER BY (o.end_line-o.start_line) ASC,"
            "CASE WHEN o.end_line=o.start_line THEN (o.end_column-o.start_column) ELSE 4294967295 END ASC,"
            "o.has_edit_target DESC,o.entry_ordinal ASC LIMIT 64;",
            std::array<std::string, 9>{project_id_, identity.id, std::to_string(*generation), std::to_string(line),
                                      std::to_string(line), std::to_string(line), std::to_string(column),
                                      std::to_string(line), std::to_string(column)});
        if (!candidates)
            return std::unexpected(candidates.error());
        for (const auto& row : *candidates) {
            if (row.size() != 1U)
                return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                         "Source-map cursor candidate query returned a malformed row"));
            std::string single_entry{dependency_index_detail::source_map_payload_prefix};
            single_entry.append("1:1");
            single_entry.append(row.front());
            auto decoded = dependency_index_detail::deserialize_source_map(
                single_entry, identity.id, snapshot.relative_path, snapshot.file_generation,
                snapshot.project_revision, snapshot.content_digest, 1U);
            if (!decoded)
                return std::unexpected(decoded.error());
            if (decoded->entries.size() != 1U)
                return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                         "Source-map cursor candidate could not be decoded"));
            snapshot.entries.push_back(std::move(decoded->entries.front()));
        }
        span.attribute("recode.source.map.entry_count", static_cast<std::int64_t>(*entry_count));
        span.attribute("recode.source.map.candidate_count", static_cast<std::int64_t>(snapshot.entries.size()));
        span.attribute("recode.source.map.candidate_limit", static_cast<std::int64_t>(maximum_candidates));
        span.result(snapshot.entries.empty() ? "cursor_miss" : "indexed_candidates_loaded");
        return std::optional<core::SourceMaterializationSourceMapSnapshot>{std::move(snapshot)};
    }

    /// Reads only function-definition body ranges intersecting bounded lines through a predecessor index seek.
    [[nodiscard]] core::Result<std::optional<core::SourceMaterializationSourceMapSnapshot>>
    source_file_source_map_entries_for_lines(const core::SourceFileIdentity& identity,
                                             std::span<const std::uint32_t> lines, std::size_t limit) const {
        constexpr auto maximum_lines = core::contracts::maximum_source_materialization_mapping_line_filter_size;
        constexpr auto maximum_limit = core::contracts::maximum_source_materialization_line_function_candidates;
        if (identity.id.empty() || identity.id.size() > 4096U || lines.empty() || lines.size() > maximum_lines ||
            limit == 0U || limit > maximum_limit || !std::ranges::is_sorted(lines) ||
            std::ranges::adjacent_find(lines) != lines.end())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Source-map line lookup requires sorted unique lines and a candidate limit from 1 to 512"));
        telemetry::Span span{"dependency_index.source_map.line_candidates", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "decompilation_index"};
        span.attribute("recode.source.map.line_filter_count", static_cast<std::int64_t>(lines.size()));
        span.attribute("recode.source.map.line_index_seek_count", static_cast<std::int64_t>(lines.size()));
        span.attribute("recode.source.map.line_candidate_limit", static_cast<std::int64_t>(limit));
        std::scoped_lock lock{mutex_};
        const auto metadata = connection_->query_text_rows(
            "SELECT s.relative_path,s.generation,s.project_revision,s.content_digest,m.entry_count "
            "FROM source_file_state AS s JOIN source_file_maps AS m ON m.project_id=s.project_id "
            "AND m.source_id=s.source_id AND m.generation=s.generation "
            "WHERE s.project_id=? AND s.source_id=? AND s.publication_state='current';",
            std::array<std::string, 2>{project_id_, identity.id});
        if (!metadata)
            return std::unexpected(metadata.error());
        if (metadata->empty()) {
            span.result("no_current_map");
            return std::optional<core::SourceMaterializationSourceMapSnapshot>{};
        }
        if (metadata->size() != 1U || metadata->front().size() != 5U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "Source-map line metadata query returned a malformed row"));
        const auto generation = dependency_index_detail::parse_u64(metadata->front()[1], "source-map generation");
        const auto revision = dependency_index_detail::parse_u64(metadata->front()[2], "source-map project revision");
        const auto entry_count = dependency_index_detail::parse_u64(metadata->front()[4], "source-map entry count");
        if (!generation || !revision || !entry_count || *generation == 0U ||
            *entry_count > dependency_index_detail::maximum_source_map_entries)
            return std::unexpected(!generation ? generation.error() : !revision ? revision.error()
                                      : !entry_count ? entry_count.error()
                                                     : core::Error::make(core::DiagnosticCode::projection_failure,
                                                                         "Source-map line metadata is out of range"));

        std::string candidates_sql{"WITH requested_lines(line) AS (VALUES "};
        std::vector<std::string> parameters;
        parameters.reserve(lines.size() + 4U);
        for (std::size_t index{}; index < lines.size(); ++index) {
            if (index != 0U)
                candidates_sql.push_back(',');
            candidates_sql += "(?)";
            parameters.push_back(std::to_string(lines[index]));
        }
        candidates_sql +=
            "),matching_entries(entry_ordinal,payload) AS ("
            "SELECT DISTINCT o.entry_ordinal,substr(CAST(m.payload AS BLOB),o.payload_offset+1,o.payload_length) "
            "FROM requested_lines AS r "
            "CROSS JOIN source_file_map_entry_offsets AS o INDEXED BY source_file_map_line_owner_by_start "
            "CROSS JOIN source_file_maps AS m "
            "WHERE m.project_id=o.project_id AND m.source_id=o.source_id AND m.generation=o.generation "
            "AND o.project_id=? AND o.source_id=? AND o.generation=? AND o.entity_kind=0 AND o.range_role=1 "
            "AND o.start_line=(SELECT p.start_line FROM source_file_map_entry_offsets AS p "
            "INDEXED BY source_file_map_line_owner_by_start WHERE p.project_id=o.project_id "
            "AND p.source_id=o.source_id AND p.generation=o.generation AND p.entity_kind=0 AND p.range_role=1 "
            "AND p.start_line<=r.line ORDER BY p.start_line DESC,p.entry_ordinal DESC LIMIT 1) "
            "AND o.end_line>r.line) "
            "SELECT payload FROM matching_entries ORDER BY entry_ordinal LIMIT ?;";
        parameters.push_back(project_id_);
        parameters.push_back(identity.id);
        parameters.push_back(std::to_string(*generation));
        parameters.push_back(std::to_string(limit + 1U));
        const auto rows = connection_->query_text_rows(candidates_sql, parameters);
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->size() > limit)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Source-map line selection exceeds its candidate limit"));

        core::SourceMaterializationSourceMapSnapshot snapshot;
        snapshot.relative_path = metadata->front()[0];
        snapshot.file_generation = *generation;
        snapshot.project_revision = *revision;
        snapshot.content_digest = metadata->front()[3];
        snapshot.entries.reserve(rows->size());
        for (const auto& row : *rows) {
            if (row.size() != 1U)
                return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                         "Source-map line candidate query returned a malformed row"));
            std::string single_entry{dependency_index_detail::source_map_payload_prefix};
            single_entry.append("1:1");
            single_entry.append(row.front());
            auto decoded = dependency_index_detail::deserialize_source_map(
                single_entry, identity.id, snapshot.relative_path, snapshot.file_generation,
                snapshot.project_revision, snapshot.content_digest, 1U);
            if (!decoded)
                return std::unexpected(decoded.error());
            if (decoded->entries.size() != 1U)
                return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                         "Source-map line candidate could not be decoded"));
            snapshot.entries.push_back(std::move(decoded->entries.front()));
        }
        span.attribute("recode.source.map.line_candidate_count", static_cast<std::int64_t>(snapshot.entries.size()));
        span.attribute("recode.source.map.line_map_generation", static_cast<std::int64_t>(snapshot.file_generation));
        span.result(snapshot.entries.empty() ? "line_miss" : "indexed_candidates_loaded");
        return std::optional<core::SourceMaterializationSourceMapSnapshot>{std::move(snapshot)};
    }

    /// Resolves current linker identities for a bounded function-ID batch using the dedicated function index.
    [[nodiscard]] core::Result<std::vector<core::SourceMaterializationFunctionLinkage>>
    source_function_linkages(std::span<const std::string> function_ids) const {
        constexpr std::size_t maximum_linkage_identity_batch{500U};
        if (function_ids.size() > maximum_linkage_identity_batch ||
            std::ranges::any_of(function_ids, [](const auto& id) { return id.empty() || id.size() > 4096U; }) ||
            !std::ranges::is_sorted(function_ids) ||
            std::ranges::adjacent_find(function_ids) != function_ids.end())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Function-linkage lookup requires at most 500 sorted, distinct stable identities"));
        if (function_ids.empty())
            return std::vector<core::SourceMaterializationFunctionLinkage>{};

        std::string sql{"WITH requested(function_id) AS (VALUES "};
        std::vector<std::string> values;
        values.reserve(function_ids.size() + 1U);
        for (std::size_t index{}; index < function_ids.size(); ++index) {
            if (index != 0U)
                sql.push_back(',');
            sql += "(?)";
            values.push_back(function_ids[index]);
        }
        sql += ") SELECT l.function_id,l.qualified_name,l.link_name,l.c_linkage,l.diagnostic "
               "FROM requested AS r JOIN source_file_function_linkages AS l ON l.function_id=r.function_id "
               "JOIN source_file_state AS s ON s.project_id=l.project_id AND s.source_id=l.source_id "
               "AND s.generation=l.generation WHERE l.project_id=? AND s.publication_state='current' "
               "ORDER BY l.function_id,l.source_id LIMIT 501;";
        values.push_back(project_id_);
        telemetry::Span span{"dependency_index.source.function_linkages_batch_lookup",
                             telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "decompilation_index"};
        span.attribute("recode.source.function_linkage.requested_count",
                       static_cast<std::int64_t>(function_ids.size()));
        const auto lock_started = std::chrono::steady_clock::now();
        std::unique_lock<std::mutex> writer_connection_lock{mutex_, std::defer_lock};
        if (!source_read_connection_)
            writer_connection_lock.lock();
        const auto lock_acquired = std::chrono::steady_clock::now();
        span.attribute("recode.dependency_index.mutex_wait_us",
                       source_read_connection_ ? std::int64_t{0} :
                                                std::chrono::duration_cast<std::chrono::microseconds>(
                                                    lock_acquired - lock_started)
                                                    .count());
        span.attribute("recode.dependency_index.source_file.read_connection", source_read_connection_ != nullptr);
        const auto& query_connection = source_read_connection_ ? source_read_connection_ : connection_;
        const auto rows = query_connection->query_text_rows(sql, values);
        if (!rows) {
            span.fail(rows.error(), "query_failed");
            return std::unexpected(rows.error());
        }
        if (rows->size() > maximum_linkage_identity_batch)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "Function-linkage batch exceeds the 500-row lookup budget"));
        std::vector<core::SourceMaterializationFunctionLinkage> result;
        result.reserve(std::min(rows->size(), function_ids.size()));
        for (const auto& row : *rows) {
            if (row.size() != 5U || (row[3] != "0" && row[3] != "1"))
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::projection_failure,
                    "Function-linkage batch returned a malformed row"));
            if (!result.empty() && result.back().function_id == row[0])
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::conflict,
                    "A function has multiple current generated linker identities"));
            result.push_back({row[0], row[1], row[2], row[3] == "1", row[4]});
        }
        span.attribute("recode.source.function_linkage.returned_count", static_cast<std::int64_t>(result.size()));
        span.result("current_linker_identities_loaded");
        return result;
    }

    /// Returns exact emitted global linker identities for one current generated-file generation.
    [[nodiscard]] core::Result<std::vector<core::SourceMaterializationGlobalLinkage>>
    source_file_global_linkages(const core::SourceFileIdentity& identity) const {
        if (identity.id.empty() || identity.id.size() > 4096U)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Global-linkage lookup requires a stable generated-file identity"));
        telemetry::Span span{"dependency_index.source_file.global_linkages_lookup",
                             telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "decompilation_index"};
        const auto lock_started = std::chrono::steady_clock::now();
        std::unique_lock<std::mutex> writer_connection_lock{mutex_, std::defer_lock};
        if (!source_read_connection_)
            writer_connection_lock.lock();
        const auto lock_acquired = std::chrono::steady_clock::now();
        span.attribute("recode.dependency_index.mutex_wait_us",
                       source_read_connection_ ? std::int64_t{0} :
                                                std::chrono::duration_cast<std::chrono::microseconds>(
                                                    lock_acquired - lock_started)
                                                    .count());
        span.attribute("recode.dependency_index.source_file.read_connection", source_read_connection_ != nullptr);
        const auto& query_connection = source_read_connection_ ? source_read_connection_ : connection_;
        const auto rows = query_connection->query_text_rows(
            "SELECT l.global_id,l.qualified_name,l.link_name,l.diagnostic "
            "FROM source_file_global_linkages AS l JOIN source_file_state AS s "
            "ON s.project_id=l.project_id AND s.source_id=l.source_id AND s.generation=l.generation "
            "WHERE l.project_id=? AND l.source_id=? AND s.publication_state='current' "
            "ORDER BY l.global_id LIMIT 1001;",
            std::array<std::string, 2>{project_id_, identity.id});
        if (!rows) {
            span.fail(rows.error(), "query_failed");
            return std::unexpected(rows.error());
        }
        if (rows->size() > 1000U)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "Published global linker metadata exceeds the 1,000-entry lookup budget"));
        std::vector<core::SourceMaterializationGlobalLinkage> result;
        result.reserve(rows->size());
        for (const auto& row : *rows) {
            if (row.size() != 4U)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::projection_failure,
                    "Published global linker metadata contains a malformed row"));
            result.push_back({row[0], row[1], row[2], row[3]});
        }
        span.attribute("recode.source.global_linkage.count", static_cast<std::int64_t>(result.size()));
        span.result("current_generation_loaded");
        return result;
    }

    /// Resolves linker identities for at most 500 sorted stable global IDs through the dedicated reverse index.
    [[nodiscard]] core::Result<std::vector<core::SourceMaterializationGlobalLinkage>>
    source_global_linkages(std::span<const std::string> global_ids) const {
        constexpr std::size_t maximum_linkage_identity_batch{500U};
        if (global_ids.size() > maximum_linkage_identity_batch ||
            std::ranges::any_of(global_ids, [](const auto& id) { return id.empty() || id.size() > 4096U; }) ||
            !std::ranges::is_sorted(global_ids) || std::ranges::adjacent_find(global_ids) != global_ids.end())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Global-linkage lookup requires at most 500 sorted, distinct stable identities"));
        if (global_ids.empty())
            return std::vector<core::SourceMaterializationGlobalLinkage>{};
        std::string sql{"WITH requested(global_id) AS (VALUES "};
        std::vector<std::string> values;
        values.reserve(global_ids.size() + 1U);
        for (std::size_t index{}; index < global_ids.size(); ++index) {
            if (index != 0U)
                sql.push_back(',');
            sql += "(?)";
            values.push_back(global_ids[index]);
        }
        sql += ") SELECT l.global_id,l.qualified_name,l.link_name,l.diagnostic "
               "FROM requested AS r JOIN source_file_global_linkages AS l ON l.global_id=r.global_id "
               "JOIN source_file_state AS s ON s.project_id=l.project_id AND s.source_id=l.source_id "
               "AND s.generation=l.generation WHERE l.project_id=? AND s.publication_state='current' "
               "ORDER BY l.global_id,l.source_id LIMIT 501;";
        values.push_back(project_id_);
        telemetry::Span span{"dependency_index.source.global_linkages_batch_lookup",
                             telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "decompilation_index"};
        span.attribute("recode.source.global_linkage.requested_count", static_cast<std::int64_t>(global_ids.size()));
        const auto lock_started = std::chrono::steady_clock::now();
        std::unique_lock<std::mutex> writer_connection_lock{mutex_, std::defer_lock};
        if (!source_read_connection_)
            writer_connection_lock.lock();
        const auto lock_acquired = std::chrono::steady_clock::now();
        span.attribute("recode.dependency_index.mutex_wait_us",
                       source_read_connection_ ? std::int64_t{0} :
                                                std::chrono::duration_cast<std::chrono::microseconds>(
                                                    lock_acquired - lock_started)
                                                    .count());
        span.attribute("recode.dependency_index.source_file.read_connection", source_read_connection_ != nullptr);
        const auto query_started = lock_acquired;
        const auto& query_connection = source_read_connection_ ? source_read_connection_ : connection_;
        const auto rows = query_connection->query_text_rows(sql, values);
        span.attribute("recode.dependency_index.query_elapsed_us",
                       std::chrono::duration_cast<std::chrono::microseconds>(
                           std::chrono::steady_clock::now() - query_started)
                           .count());
        if (!rows) {
            span.fail(rows.error(), "query_failed");
            return std::unexpected(rows.error());
        }
        if (rows->size() > maximum_linkage_identity_batch)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "Global-linkage batch exceeds the 500-row lookup budget"));
        std::vector<core::SourceMaterializationGlobalLinkage> result;
        result.reserve(std::min(rows->size(), global_ids.size()));
        for (const auto& row : *rows) {
            if (row.size() != 4U)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::projection_failure,
                    "Global-linkage batch returned a malformed row"));
            if (!result.empty() && result.back().global_id == row[0])
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::conflict,
                    "A global has multiple current generated linker identities"));
            result.push_back({row[0], row[1], row[2], row[3]});
        }
        span.attribute("recode.source.global_linkage.returned_count", static_cast<std::int64_t>(result.size()));
        span.result("current_linker_identities_loaded");
        return result;
    }

    /// Returns the highest source project revision already published by this project.
    /// A new backend process uses this indexed watermark to keep source revisions monotonic after restart.
    [[nodiscard]] core::Result<std::uint64_t> latest_source_file_project_revision() const {
        std::scoped_lock lock{mutex_};
        const auto rows = connection_->query_text_rows(
            "SELECT project_revision FROM source_file_state WHERE project_id=? "
            "ORDER BY project_revision DESC LIMIT 1;",
            std::array<std::string, 1>{project_id_});
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->empty())
            return 0U;
        if (rows->size() != 1U || rows->front().size() != 1U)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure,
                "Source-file revision watermark returned a malformed row"));
        return dependency_index_detail::parse_u64(rows->front().front(), "source-file project revision");
    }

    /// Returns the highest per-file generation already published by this project through an indexed maximum read.
    [[nodiscard]] core::Result<std::uint64_t> latest_source_file_generation() const {
        std::scoped_lock lock{mutex_};
        const auto rows = connection_->query_text_rows(
            "SELECT generation FROM source_file_state WHERE project_id=? "
            "ORDER BY generation DESC LIMIT 1;",
            std::array<std::string, 1>{project_id_});
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->empty())
            return 0U;
        if (rows->size() != 1U || rows->front().size() != 1U)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure,
                "Source-file generation watermark returned a malformed row"));
        return dependency_index_detail::parse_u64(rows->front().front(), "source-file generation");
    }

    /// Reads trigger-maintained source publication health through the project primary key.
    [[nodiscard]] core::Result<SourceFileIndexSummary> source_file_index_summary() const {
        std::scoped_lock lock{mutex_};
        const auto rows = connection_->query_text_rows(
            "SELECT pending_files,incomplete_files FROM source_file_index_summary WHERE project_id=?;",
            std::array<std::string, 1>{project_id_});
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->size() != 1U || rows->front().size() != 2U)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure,
                "Source-file index summary row is missing or malformed"));
        const auto pending = dependency_index_detail::parse_u64(rows->front()[0], "pending source-file count");
        const auto incomplete = dependency_index_detail::parse_u64(rows->front()[1], "incomplete source-file count");
        if (!pending || !incomplete)
            return std::unexpected(!pending ? pending.error() : incomplete.error());
        return SourceFileIndexSummary{*pending, *incomplete};
    }

    /// Resolves one bounded set of source-file paths without issuing one SQLite query per returned identity.
    /// @param identities Stable source-file identities from one indexed reverse-dependency page.
    /// @return Existing source-file snapshots in stable typed-identity order.
    [[nodiscard]] core::Result<std::vector<SourceFileIndexRecord>>
    source_file_records(std::span<const core::SourceFileIdentity> identities) const {
        constexpr std::size_t maximum_source_file_record_batch_size{500U};
        if (identities.size() > maximum_source_file_record_batch_size ||
            std::ranges::any_of(identities, [](const auto& identity) {
                return identity.id.empty() || identity.id.size() > 4096U;
            }) || std::set<core::SourceFileIdentity>(identities.begin(), identities.end()).size() != identities.size())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Source-file snapshot batch requires at most 500 distinct valid identities"));
        if (identities.empty())
            return std::vector<SourceFileIndexRecord>{};

        std::string sql{"WITH requested(source_id) AS (VALUES "};
        std::vector<std::string> values;
        values.reserve(identities.size() + 1U);
        for (std::size_t index{}; index < identities.size(); ++index) {
            if (index != 0U)
                sql.push_back(',');
            sql += "(?)";
            values.push_back(identities[index].id);
        }
        sql += ") SELECT s.source_id,s.relative_path,s.generation,s.project_revision,s.content_digest,"
               "s.dependency_coverage,s.publication_state,s.artifact_metadata_json FROM source_file_state AS s JOIN requested AS r ON "
               "r.source_id=s.source_id WHERE s.project_id=? ORDER BY s.source_id;";
        values.push_back(project_id_);
        std::unique_lock<std::mutex> writer_connection_lock{mutex_, std::defer_lock};
        if (!source_read_connection_)
            writer_connection_lock.lock();
        const auto& query_connection = source_read_connection_ ? source_read_connection_ : connection_;
        const auto rows = query_connection->query_text_rows(sql, values);
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->size() != identities.size())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure,
                "A dependent source-file identity has no persisted path snapshot"));

        std::vector<SourceFileIndexRecord> records;
        records.reserve(rows->size());
        for (const auto& row : *rows) {
            if (row.size() != 8U)
                return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                         "Source-file snapshot batch returned a malformed row"));
            const auto generation = dependency_index_detail::parse_u64(row[2], "source generation");
            const auto revision = dependency_index_detail::parse_u64(row[3], "source revision");
            const auto coverage = parse_source_coverage(row[5]);
            const auto metadata = dependency_index_detail::parse_artifact_metadata(row[7]);
            if (!generation || !revision || !coverage || !metadata)
                return std::unexpected(!generation ? generation.error() : !revision ? revision.error() :
                                       !coverage ? coverage.error() : metadata.error());
            records.push_back(SourceFileIndexRecord{core::SourceFileIdentity{row[0]}, row[1], *generation, *revision,
                                                    row[4], *coverage, row[6] == "pending", *metadata});
        }
        return records;
    }

    /// Resolves a bounded set of source-file records while omitting identities that have never been published.
    /// This supports source-tree currentness checks where a current layout may not yet have a durable file snapshot.
    [[nodiscard]] core::Result<std::vector<SourceFileIndexRecord>>
    source_file_records_if_present(std::span<const core::SourceFileIdentity> identities) const {
        constexpr std::size_t maximum_source_file_record_batch_size{500U};
        if (identities.size() > maximum_source_file_record_batch_size ||
            std::ranges::any_of(identities, [](const auto& identity) {
                return identity.id.empty() || identity.id.size() > 4096U;
            }) || std::set<core::SourceFileIdentity>(identities.begin(), identities.end()).size() != identities.size())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Optional source-file snapshot batch requires at most 500 distinct valid identities"));
        if (identities.empty())
            return std::vector<SourceFileIndexRecord>{};

        std::string sql{"WITH requested(source_id) AS (VALUES "};
        std::vector<std::string> values;
        values.reserve(identities.size() + 1U);
        for (std::size_t index{}; index < identities.size(); ++index) {
            if (index != 0U)
                sql.push_back(',');
            sql += "(?)";
            values.push_back(identities[index].id);
        }
        sql += ") SELECT s.source_id,s.relative_path,s.generation,s.project_revision,s.content_digest,"
               "s.dependency_coverage,s.publication_state,s.artifact_metadata_json FROM source_file_state AS s JOIN requested AS r ON "
               "r.source_id=s.source_id WHERE s.project_id=? ORDER BY s.source_id;";
        values.push_back(project_id_);
        std::scoped_lock lock{mutex_};
        const auto rows = connection_->query_text_rows(sql, values);
        if (!rows)
            return std::unexpected(rows.error());

        std::vector<SourceFileIndexRecord> records;
        records.reserve(rows->size());
        for (const auto& row : *rows) {
            if (row.size() != 8U)
                return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                         "Optional source-file snapshot batch returned a malformed row"));
            const auto generation = dependency_index_detail::parse_u64(row[2], "source generation");
            const auto revision = dependency_index_detail::parse_u64(row[3], "source revision");
            const auto coverage = parse_source_coverage(row[5]);
            const auto metadata = dependency_index_detail::parse_artifact_metadata(row[7]);
            if (!generation || !revision || !coverage || !metadata)
                return std::unexpected(!generation ? generation.error() : !revision ? revision.error() :
                                       !coverage ? coverage.error() : metadata.error());
            records.push_back(SourceFileIndexRecord{core::SourceFileIdentity{row[0]}, row[1], *generation, *revision,
                                                    row[4], *coverage, row[6] == "pending", *metadata});
        }
        return records;
    }

    /// Loads the bounded stale MASM part records for one artifact owner through its generic source-file index.
    /// The owner/part index is selective and indexed; results are capped by the MASM section-part safety limit.
    [[nodiscard]] core::Result<std::vector<SourceFileIndexRecord>>
    source_file_records_for_artifact_owner_after_part(std::string_view owner_id, std::uint32_t part_index) const {
        constexpr std::size_t maximum_section_parts{16'384U};
        if (owner_id.empty() || owner_id.size() > 4096U || part_index > maximum_section_parts)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Artifact-owner lookup requires a valid owner and part index"));
        std::scoped_lock lock{mutex_};
        const auto rows = connection_->query_text_rows(
            "SELECT source_id,relative_path,generation,project_revision,content_digest,dependency_coverage,"
            "publication_state,artifact_metadata_json FROM source_file_state "
            "WHERE project_id=? AND artifact_owner_id<>'' AND artifact_owner_id=? AND artifact_part_index>? "
            "ORDER BY artifact_part_index,source_id LIMIT ?;",
            std::array<std::string, 4>{project_id_, std::string{owner_id}, std::to_string(part_index),
                                       std::to_string(maximum_section_parts + 1U)});
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->size() > maximum_section_parts)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Artifact owner exceeds the indexed MASM part limit"));
        std::vector<SourceFileIndexRecord> records;
        records.reserve(rows->size());
        for (const auto& row : *rows) {
            if (row.size() != 8U)
                return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                         "Artifact-owner source-file row has an invalid shape"));
            const auto generation = dependency_index_detail::parse_u64(row[2], "source generation");
            const auto revision = dependency_index_detail::parse_u64(row[3], "source revision");
            const auto coverage = parse_source_coverage(row[5]);
            const auto metadata = dependency_index_detail::parse_artifact_metadata(row[7]);
            if (!generation || !revision || !coverage || !metadata)
                return std::unexpected(!generation ? generation.error() : !revision ? revision.error() :
                                       !coverage ? coverage.error() : metadata.error());
            records.push_back(SourceFileIndexRecord{core::SourceFileIdentity{row[0]}, row[1], *generation, *revision,
                                                    row[4], *coverage, row[6] == "pending", *metadata});
        }
        return records;
    }

    /// Removes a bounded set of source-file rows and their semantic/indexed children in one SQLite transaction.
    [[nodiscard]] core::Result<void> remove_source_files(std::span<const core::SourceFileIdentity> identities) {
        constexpr std::size_t maximum_batch_size{500U};
        if (identities.empty() || identities.size() > maximum_batch_size ||
            std::ranges::any_of(identities, [](const auto& identity) {
                return identity.id.empty() || identity.id.size() > 4096U;
            }) || std::set<core::SourceFileIdentity>(identities.begin(), identities.end()).size() != identities.size())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Source-file removal requires 1 to 500 distinct identities"));
        std::scoped_lock lock{mutex_};
        auto transaction = begin_transaction();
        if (!transaction)
            return std::unexpected(transaction.error());
        std::string placeholders;
        placeholders.reserve(identities.size() * 2U);
        std::vector<std::string> values{project_id_};
        values.reserve(identities.size() + 1U);
        for (const auto& identity : identities) {
            if (!placeholders.empty())
                placeholders.push_back(',');
            placeholders.push_back('?');
            values.push_back(identity.id);
        }
        for (const auto table : {"source_file_dependencies", "source_file_function_linkages",
                                 "source_file_global_linkages", "source_file_maps", "source_file_state"}) {
            const auto removed = connection_->execute_cached(
                std::string{"DELETE FROM "} + table + " WHERE project_id=? AND source_id IN (" + placeholders + ");",
                values);
            if (!removed)
                return std::unexpected(removed.error());
        }
        return transaction->commit();
    }

    /// Resolves every source-file record currently indexed at one exact project-relative path.
    /// @param relative_path Normalized project-relative path entered for an include lookup.
    /// @return At most 256 stable file identities in path-index order; an empty vector means no current owner.
    [[nodiscard]] core::Result<std::vector<core::SourceFileIdentity>>
    source_file_identities_by_path(std::string_view relative_path) const {
        constexpr std::size_t maximum_owners_per_path{256U};
        if (relative_path.empty() || relative_path.size() > 4096U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Source-file path lookup requires a path of 1..4096 bytes"));
        std::scoped_lock lock{mutex_};
        const auto rows = connection_->query_text_rows(
            "SELECT source_id FROM source_file_state WHERE project_id=? AND relative_path=? "
            "ORDER BY source_id LIMIT ?;",
            std::array<std::string, 3>{project_id_, std::string{relative_path},
                                       std::to_string(maximum_owners_per_path + 1U)});
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->size() > maximum_owners_per_path)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure,
                "Too many typed source owners share one indexed relative path"));
        std::vector<core::SourceFileIdentity> identities;
        identities.reserve(rows->size());
        for (const auto& row : *rows) {
            const auto identity = parse_source_file_identity(row);
            if (!identity)
                return std::unexpected(identity.error());
            identities.push_back(*identity);
        }
        return identities;
    }

    /// Loads source-file snapshots for a bounded set of exact output paths in one indexed SQLite query.
    /// @param relative_paths Distinct normalized project-relative paths selected by the caller.
    /// @return Matching source snapshots ordered by path and stable identity, capped at 500 rows.
    [[nodiscard]] core::Result<std::vector<SourceFileIndexRecord>>
    source_file_records_by_paths(std::span<const std::string> relative_paths) const {
        constexpr std::size_t maximum_path_count{128U};
        constexpr std::size_t maximum_result_count{500U};
        if (relative_paths.size() > maximum_path_count ||
            std::ranges::any_of(relative_paths, [](const auto& path) {
                return path.empty() || path.size() > 4096U;
            }) || std::set<std::string>(relative_paths.begin(), relative_paths.end()).size() != relative_paths.size())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Source-file path batch requires at most 128 distinct paths of 1..4096 bytes"));
        if (relative_paths.empty())
            return std::vector<SourceFileIndexRecord>{};

        std::string sql{"WITH requested(relative_path) AS (VALUES "};
        std::vector<std::string> values;
        values.reserve(relative_paths.size() + 2U);
        for (std::size_t index{}; index < relative_paths.size(); ++index) {
            if (index != 0U)
                sql.push_back(',');
            sql += "(?)";
            values.push_back(relative_paths[index]);
        }
        sql += ") SELECT s.source_id,s.relative_path,s.generation,s.project_revision,s.content_digest,"
               "s.dependency_coverage,s.publication_state,s.artifact_metadata_json FROM source_file_state AS s "
               "JOIN requested AS r ON r.relative_path=s.relative_path WHERE s.project_id=? "
               "ORDER BY s.relative_path,s.source_id LIMIT ?;";
        values.push_back(project_id_);
        values.push_back(std::to_string(maximum_result_count + 1U));
        std::scoped_lock lock{mutex_};
        const auto rows = connection_->query_text_rows(sql, values);
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->size() > maximum_result_count)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "Selected output paths resolve to more than 500 source-file records"));

        std::vector<SourceFileIndexRecord> records;
        records.reserve(rows->size());
        for (const auto& row : *rows) {
            if (row.size() != 8U)
                return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                         "Source-file path lookup returned a malformed row"));
            const auto generation = dependency_index_detail::parse_u64(row[2], "source generation");
            const auto revision = dependency_index_detail::parse_u64(row[3], "source revision");
            const auto coverage = parse_source_coverage(row[5]);
            const auto metadata = dependency_index_detail::parse_artifact_metadata(row[7]);
            if (!generation || !revision || !coverage || !metadata)
                return std::unexpected(!generation ? generation.error() : !revision ? revision.error() :
                                       !coverage ? coverage.error() : metadata.error());
            records.push_back(SourceFileIndexRecord{core::SourceFileIdentity{row[0]}, row[1], *generation, *revision,
                                                    row[4], *coverage, row[6] == "pending", *metadata});
        }
        return records;
    }

    /// Loads durable function dependency snapshots for one bounded function batch without per-function queries.
    /// @param function_identities Stable identities already selected for one generated physical file.
    /// @return One coverage/dependency snapshot per found function, ordered by stable identity.
    [[nodiscard]] core::Result<std::vector<core::SourceFunctionDependencySnapshot>>
    query_source_function_dependencies(std::span<const std::string> function_identities) const {
        if (function_identities.size() > 500U ||
            std::ranges::any_of(function_identities, [](const auto& identity) { return identity.empty(); }))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Function source-dependency batch is limited to 500 stable IDs"));
        if (function_identities.empty())
            return std::vector<core::SourceFunctionDependencySnapshot>{};
        std::scoped_lock lock{mutex_};
        std::vector<std::string> values{project_id_};
        std::string placeholders;
        placeholders.reserve(function_identities.size() * 2U);
        for (const auto& identity : function_identities) {
            if (!placeholders.empty())
                placeholders.push_back(',');
            placeholders.push_back('?');
            values.push_back(identity);
        }
        const auto coverage_rows = connection_->query_text_rows(
            "SELECT function_identity,coverage FROM dependency_coverage WHERE project_id=? AND function_identity IN (" +
                placeholders + ") ORDER BY function_identity;",
            values);
        if (!coverage_rows)
            return std::unexpected(coverage_rows.error());
        std::map<std::string, core::SourceFunctionDependencySnapshot, std::less<>> snapshots;
        for (const auto& row : *coverage_rows) {
            if (row.size() != 2U)
                return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                         "Function source dependency coverage row is malformed"));
            const auto coverage = parse_source_coverage(row[1]);
            if (!coverage)
                return std::unexpected(coverage.error());
            snapshots.emplace(row[0], core::SourceFunctionDependencySnapshot{row[0], *coverage, {}});
        }
        const auto dependency_rows = connection_->query_text_rows(
            "SELECT function_identity,entity_kind,entity_id,facet FROM function_dependencies WHERE project_id=? "
            "AND function_identity IN (" + placeholders + ") ORDER BY function_identity,entity_kind,entity_id,facet;",
            values);
        if (!dependency_rows)
            return std::unexpected(dependency_rows.error());
        for (const auto& row : *dependency_rows) {
            if (row.size() != 4U)
                return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                         "Function source dependency row is malformed"));
            const auto kind = parse_entity_kind(row[1]);
            if (!kind)
                return std::unexpected(kind.error());
            const auto found = snapshots.find(row[0]);
            if (found != snapshots.end())
                found->second.dependencies.push_back({*kind, row[2], row[3]});
        }
        std::vector<core::SourceFunctionDependencySnapshot> result;
        result.reserve(snapshots.size());
        for (auto& [identity, snapshot] : snapshots) {
            static_cast<void>(identity);
            result.push_back(std::move(snapshot));
        }
        return result;
    }

    /// Reads distinct direct function call targets from one function's forward dependency index.
    /// @param function_identity Stable identity of the single function being materialized.
    /// @return Function identities referenced by call edges, bounded to 4096 targets and ordered by identity.
    [[nodiscard]] core::Result<std::vector<std::string>>
    query_direct_function_callees(std::string_view function_identity) const {
        constexpr std::size_t maximum_callees{4096U};
        if (function_identity.empty() || function_identity.size() > 4096U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Direct callee lookup requires one valid function identity"));
        std::scoped_lock lock{mutex_};
        const std::array<std::string, 3U> values{project_id_, std::string{function_identity},
                                                 "function"};
        const auto rows = connection_->query_text_rows(
            "SELECT DISTINCT entity_id FROM function_dependencies WHERE project_id=? AND function_identity=? AND "
            "entity_kind=? AND (relation='call' OR facet='call') ORDER BY entity_id LIMIT 4097;",
            values);
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->size() > maximum_callees)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "The selected function has more direct call targets than one synchronous source edit can resolve",
                "Reduce the call fan-out or use a smaller function before creating an editable runtime patch."));
        std::vector<std::string> result;
        result.reserve(rows->size());
        for (const auto& row : *rows) {
            if (row.size() != 1U || row.front().empty())
                return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                         "Direct callee index returned a malformed row"));
            result.push_back(row.front());
        }
        return result;
    }

    /// Reads the source-specific callee snapshot captured from flow targets and native P-Code during decompilation.
    /// A missing marker means the row predates this snapshot format and callers must use their bounded fallback.
    [[nodiscard]] core::Result<std::optional<DirectSourceCalleeSnapshot>>
    query_direct_source_callee_snapshot(std::string_view function_identity) const {
        constexpr std::size_t maximum_callees{32'768U};
        if (function_identity.empty() || function_identity.size() > 4096U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Direct source-callee lookup requires one valid function identity"));
        telemetry::Span span{"dependency_index.source_callee_snapshot", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "decompilation_index"};
        span.attribute("recode.function.id", function_identity);
        if (auto cached = cached_direct_source_callee_snapshot(function_identity)) {
            span.attribute("recode.dependency_index.source_callee.cache_hit", true);
            span.attribute("recode.dependency_index.source_callee.identity_count",
                           static_cast<std::int64_t>(cached->function_identities.size()));
            span.result(cached->complete ? "cache_hit_complete" : "cache_hit_partial");
            return std::optional<DirectSourceCalleeSnapshot>{std::move(*cached)};
        }
        span.attribute("recode.dependency_index.source_callee.cache_hit", false);
        const auto mutex_wait_started = std::chrono::steady_clock::now();
        std::scoped_lock lock{mutex_};
        const auto mutex_acquired = std::chrono::steady_clock::now();
        span.attribute("recode.dependency_index.mutex_wait_us",
                       std::chrono::duration_cast<std::chrono::microseconds>(mutex_acquired - mutex_wait_started)
                           .count());
        const auto query_started = std::chrono::steady_clock::now();
        const auto rows = connection_->query_text_rows(
            "SELECT entity_kind,entity_id,facet,relation FROM function_dependencies "
            "WHERE project_id=? AND function_identity=? AND ((entity_kind='call_target' AND entity_id=? "
            "AND facet='source_callee_snapshot' AND relation IN ('source_callee_snapshot_complete',"
            "'source_callee_snapshot_partial')) OR (entity_kind='function' AND facet='source_callee_target' "
            "AND relation='direct_source_callee')) ORDER BY entity_kind,entity_id LIMIT ?;",
            std::array<std::string, 4>{project_id_, std::string{function_identity}, std::string{function_identity},
                                       std::to_string(maximum_callees + 2U)});
        span.attribute("recode.dependency_index.source_callee.query_us",
                       std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() -
                                                                            query_started)
                           .count());
        if (!rows) {
            span.fail(rows.error(), "query_source_callee_snapshot");
            return std::unexpected(rows.error());
        }
        span.attribute("recode.dependency_index.source_callee.row_count", static_cast<std::int64_t>(rows->size()));
        if (rows->empty()) {
            span.result("snapshot_missing");
            return std::optional<DirectSourceCalleeSnapshot>{};
        }
        if (rows->size() > maximum_callees + 1U) {
            span.result("snapshot_over_limit");
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "The selected function has more source callees than one synchronous source edit can resolve"));
        }

        DirectSourceCalleeSnapshot snapshot;
        bool marker_found{};
        for (const auto& row : *rows) {
            if (row.size() != 4U)
                return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                         "Direct source-callee index returned a malformed row"));
            if (row[0] == "call_target" && row[1] == function_identity && row[2] == "source_callee_snapshot") {
                if (marker_found)
                    return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                             "Direct source-callee index returned duplicate snapshot markers"));
                marker_found = true;
                snapshot.complete = row[3] == "source_callee_snapshot_complete";
            } else if (row[0] == "function" && row[2] == "source_callee_target" &&
                       row[3] == "direct_source_callee") {
                if (row[1].empty())
                    return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                             "Direct source-callee index returned an empty function identity"));
                snapshot.function_identities.push_back(row[1]);
            }
        }
        if (!marker_found) {
            span.result("snapshot_marker_missing");
            return std::optional<DirectSourceCalleeSnapshot>{};
        }
        if (snapshot.function_identities.size() > maximum_callees) {
            span.result("snapshot_over_limit");
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "The selected function has more source callees than one synchronous source edit can resolve"));
        }
        span.attribute("recode.dependency_index.source_callee.identity_count",
                       static_cast<std::int64_t>(snapshot.function_identities.size()));
        span.result(snapshot.complete ? "snapshot_complete" : "snapshot_partial");
        return std::optional<DirectSourceCalleeSnapshot>{std::move(snapshot)};
    }

    /// Updates project-wide backfill coverage after a bounded enumeration or full index reconciliation.
    /// @param project_revision Highest project revision whose function set and dependency results were observed.
    /// @param total_functions Current function count in the project projection.
    /// @param complete_functions Count with complete extraction through project_revision.
    /// @return Success or a sidecar transaction/validation error.
    [[nodiscard]] core::Result<void> set_coverage(std::uint64_t project_revision, std::uint64_t total_functions,
                                                   std::uint64_t complete_functions) {
        constexpr auto maximum = static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max());
        if (project_revision > maximum || total_functions > maximum || complete_functions > total_functions)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Dependency coverage values exceed their supported range"));
        const auto status = total_functions == 0U ? "unknown" :
                            complete_functions == total_functions ? "complete" :
                            complete_functions == 0U ? "unknown" :
                                                       "partial";
        std::scoped_lock lock{mutex_};
        const auto stored = connection_->execute_cached(
            "INSERT INTO dependency_project_coverage(singleton,indexed_revision,total_functions,complete_functions,"
            "status,updated_at_ms,artifact_ready_functions) VALUES(1,?,?,?,?,?,0) ON CONFLICT(singleton) DO UPDATE SET "
            "indexed_revision=excluded.indexed_revision,total_functions=excluded.total_functions,"
            "complete_functions=excluded.complete_functions,status=excluded.status,"
            "updated_at_ms=excluded.updated_at_ms,artifact_ready_functions=0;",
            std::array<std::string, 5>{std::to_string(project_revision), std::to_string(total_functions),
                                       std::to_string(complete_functions), status,
                                       std::to_string(now_milliseconds())});
        if (!stored)
            return std::unexpected(stored.error());
        return {};
    }

    /// Advances dependency watermarks across a revision that cannot change the function registry or inputs.
    /// The caller must classify every event; function snapshots, instruction/memory inputs, and imports must not use this path.
    /// @param previous_revision The exact revision currently indexed before the safe non-function event batch.
    /// @param current_revision The new project revision after the safe non-function event batch.
    /// @return True when both watermarks advanced, false when the index was already stale or uninitialized.
    [[nodiscard]] core::Result<bool> advance_non_function_revision(std::uint64_t previous_revision,
                                                                   std::uint64_t current_revision) {
        constexpr auto maximum = static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max());
        if (previous_revision > maximum || current_revision > maximum || current_revision < previous_revision)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Non-function project revision range is invalid"));
        if (current_revision == previous_revision)
            return true;
        std::scoped_lock lock{mutex_};
        auto transaction = begin_transaction();
        if (!transaction)
            return std::unexpected(transaction.error());
        const auto state_rows = connection_->query_text_rows(
            "SELECT project_revision FROM dependency_backfill_state WHERE project_id=?;",
            std::array<std::string, 1>{project_id_});
        if (!state_rows)
            return std::unexpected(state_rows.error());
        const auto coverage_rows = connection_->query_text_rows(
            "SELECT indexed_revision FROM dependency_project_coverage WHERE singleton=1;");
        if (!coverage_rows)
            return std::unexpected(coverage_rows.error());
        if (state_rows->size() != 1U || state_rows->front().size() != 1U ||
            coverage_rows->size() != 1U || coverage_rows->front().size() != 1U)
            return false;
        const auto state_revision = dependency_index_detail::parse_u64(
            state_rows->front().front(), "non-function backfill revision");
        const auto coverage_revision = dependency_index_detail::parse_u64(
            coverage_rows->front().front(), "non-function coverage revision");
        if (!state_revision || !coverage_revision)
            return std::unexpected(!state_revision ? state_revision.error() : coverage_revision.error());
        if (*state_revision != previous_revision || *coverage_revision != previous_revision)
            return false;

        const auto now = std::to_string(now_milliseconds());
        const auto state_advanced = connection_->execute_cached(
            "UPDATE dependency_backfill_state SET project_revision=?,updated_at_ms=? "
            "WHERE project_id=? AND project_revision=?;",
            std::array<std::string, 4>{std::to_string(current_revision), now, project_id_,
                                       std::to_string(previous_revision)});
        if (!state_advanced)
            return std::unexpected(state_advanced.error());
        if (*state_advanced != 1)
            return false;
        const auto coverage_advanced = connection_->execute_cached(
            "UPDATE dependency_project_coverage SET indexed_revision=?,updated_at_ms=? "
            "WHERE singleton=1 AND indexed_revision=?;",
            std::array<std::string, 3>{std::to_string(current_revision), now,
                                       std::to_string(previous_revision)});
        if (!coverage_advanced)
            return std::unexpected(coverage_advanced.error());
        if (*coverage_advanced != 1)
            return false;
        if (const auto committed = transaction->commit(); !committed)
            return std::unexpected(committed.error());
        return true;
    }

    /// Claims or resumes the versioned keyset backfill after safely expiring an abandoned process lease.
    /// @param owner Unique live runtime session identity for this backfill worker.
    /// @param project_revision Pinned project revision whose function set will be enumerated.
    /// @param extractor_version Dependency extraction contract version required by current artifacts.
    /// @param lease_duration Maximum time another process may wait before recovering an abandoned worker.
    /// @return True when this owner holds the work lease; false when the scan is complete or another owner is live.
    [[nodiscard]] core::Result<bool> claim_backfill(std::string_view owner, std::uint64_t project_revision,
                                                     std::uint32_t extractor_version,
                                                     std::chrono::milliseconds lease_duration =
                                                         std::chrono::minutes{5}) {
        constexpr auto maximum = static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max());
        if (owner.empty() || extractor_version == 0U || project_revision > maximum ||
            lease_duration <= std::chrono::milliseconds::zero())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Dependency backfill lease requires valid owner and version data"));
        std::scoped_lock lock{mutex_};
        auto transaction = begin_transaction();
        if (!transaction)
            return std::unexpected(transaction.error());
        const auto rows = connection_->query_text_rows(
            "SELECT extractor_version,project_revision,cursor_last_modified_at,cursor_function_identity,total_functions,"
            "enumeration_complete,lease_owner,lease_expires_at_ms FROM dependency_backfill_state WHERE project_id=?;",
            std::array<std::string, 1>{project_id_});
        if (!rows)
            return std::unexpected(rows.error());
        const auto now = now_milliseconds();
        if (rows->empty()) {
            const auto created = connection_->execute_cached(
                "INSERT INTO dependency_backfill_state(project_id,extractor_version,project_revision,"
                "cursor_last_modified_at,cursor_function_identity,total_functions,enumeration_complete,lease_owner,"
                "lease_expires_at_ms,updated_at_ms) VALUES(?,?,?,NULL,'',0,0,?,?,?);",
                std::array<std::string, 6>{project_id_, std::to_string(extractor_version),
                                           std::to_string(project_revision), std::string(owner),
                                           std::to_string(now + lease_duration.count()), std::to_string(now)});
            if (!created)
                return std::unexpected(created.error());
            if (const auto committed = transaction->commit(); !committed)
                return std::unexpected(committed.error());
            return true;
        }
        if (rows->front().size() != 8U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "Dependency backfill state row has an invalid shape"));
        const auto stored_version = dependency_index_detail::parse_u64(rows->front()[0], "backfill extractor version");
        const auto stored_revision = dependency_index_detail::parse_u64(rows->front()[1], "backfill project revision");
        const auto total = dependency_index_detail::parse_u64(rows->front()[4], "backfill function count");
        const auto completed = dependency_index_detail::parse_u64(rows->front()[5], "backfill completion flag");
        const auto lease_expiry = dependency_index_detail::parse_i64(rows->front()[7], "backfill lease expiry");
        if (!stored_version || !stored_revision || !total || !completed || !lease_expiry || *completed > 1U ||
            *stored_version > std::numeric_limits<std::uint32_t>::max())
            return std::unexpected(!stored_version ? stored_version.error()
                                   : !stored_revision ? stored_revision.error()
                                   : !total          ? total.error()
                                   : !completed      ? completed.error()
                                   : !lease_expiry   ? lease_expiry.error()
                                                     : core::Error::make(
                                                           core::DiagnosticCode::projection_failure,
                                                           "Dependency backfill state values are malformed"));
        const bool extractor_changed = *stored_version != extractor_version;
        const bool reset = extractor_changed || *stored_revision != project_revision;
        if (reset) {
            // A semantic extractor change invalidates every edge set; a project revision change only restarts
            // enumeration so unchanged functions remain reusable and fingerprint changes stay selective.
            if (extractor_changed) {
                const auto invalidated = connection_->execute_cached(
                    "UPDATE dependency_backfill_functions SET status='pending',updated_at_ms=? WHERE project_id=? "
                    "AND status<>'removed';",
                    std::array<std::string, 2>{std::to_string(now), project_id_});
                if (!invalidated)
                    return std::unexpected(invalidated.error());
            }
            // Coverage describes a fully enumerated registry. Clear the previous revision's denominator in the
            // same transaction as the scan reset so artifact publications cannot advance a stale ready count.
            const auto reset_coverage = connection_->execute_cached(
                "UPDATE dependency_project_coverage SET indexed_revision=?,total_functions=0,complete_functions=0,"
                "status='unknown',updated_at_ms=?,artifact_ready_functions=0 WHERE singleton=1;",
                std::array<std::string, 2>{std::to_string(project_revision), std::to_string(now)});
            if (!reset_coverage)
                return std::unexpected(reset_coverage.error());
            const auto reset_state = connection_->execute_cached(
                "UPDATE dependency_backfill_state SET extractor_version=?,project_revision=?,"
                "cursor_last_modified_at=NULL,cursor_function_identity='',total_functions=0,enumeration_complete=0,"
                "lease_owner=?,lease_expires_at_ms=?,updated_at_ms=? WHERE project_id=?;",
                std::array<std::string, 6>{std::to_string(extractor_version), std::to_string(project_revision),
                                           std::string(owner), std::to_string(now + lease_duration.count()),
                                           std::to_string(now), project_id_});
            if (!reset_state)
                return std::unexpected(reset_state.error());
            if (const auto committed = transaction->commit(); !committed)
                return std::unexpected(committed.error());
            return true;
        }
        if (*completed == 1U) {
            if (const auto committed = transaction->commit(); !committed)
                return std::unexpected(committed.error());
            return false;
        }
        if (*lease_expiry > now && rows->front()[6] != owner) {
            if (const auto committed = transaction->commit(); !committed)
                return std::unexpected(committed.error());
            return false;
        }
        const auto renewed = connection_->execute_cached(
            "UPDATE dependency_backfill_state SET lease_owner=?,lease_expires_at_ms=?,updated_at_ms=? "
            "WHERE project_id=? AND enumeration_complete=0;",
            std::array<std::string, 4>{std::string(owner), std::to_string(now + lease_duration.count()),
                                       std::to_string(now), project_id_});
        if (!renewed)
            return std::unexpected(renewed.error());
        if (*renewed != 1U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                     "Dependency backfill lease changed during claim"));
        if (const auto committed = transaction->commit(); !committed)
            return std::unexpected(committed.error());
        return true;
    }

    /// Reads the persistent revision, extractor, cursor, function count, completion, and current lease state.
    /// @return One progress snapshot or an empty state before backfill has ever started.
    [[nodiscard]] core::Result<std::optional<DependencyBackfillProgress>> backfill_progress() const {
        std::scoped_lock lock{mutex_};
        const auto rows = connection_->query_text_rows(
            "SELECT extractor_version,project_revision,cursor_last_modified_at,cursor_function_identity,total_functions,"
            "automatic_admission_count,enumeration_complete,registry_initialized,lease_expires_at_ms "
            "FROM dependency_backfill_state WHERE project_id=?;",
            std::array<std::string, 1>{project_id_});
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->empty())
            return std::optional<DependencyBackfillProgress>{};
        if (rows->front().size() != 9U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "Dependency backfill progress row has an invalid shape"));
        const auto version = dependency_index_detail::parse_u64(rows->front()[0], "backfill extractor version");
        const auto revision = dependency_index_detail::parse_u64(rows->front()[1], "backfill project revision");
        const auto total = dependency_index_detail::parse_u64(rows->front()[4], "backfill function count");
        const auto admitted = dependency_index_detail::parse_u64(rows->front()[5], "backfill automatic admission count");
        const auto complete = dependency_index_detail::parse_u64(rows->front()[6], "backfill completion flag");
        const auto initialized = dependency_index_detail::parse_u64(rows->front()[7], "backfill registry flag");
        const auto expiry = dependency_index_detail::parse_i64(rows->front()[8], "backfill lease expiry");
        if (!version || !revision || !total || !admitted || !complete || !initialized || !expiry || *complete > 1U ||
            *initialized > 1U ||
            *version > std::numeric_limits<std::uint32_t>::max())
            return std::unexpected(!version ? version.error()
                                   : !revision ? revision.error()
                                   : !total    ? total.error()
                                   : !admitted ? admitted.error()
                                   : !complete ? complete.error()
                                   : !initialized ? initialized.error()
                                   : !expiry   ? expiry.error()
                                               : core::Error::make(
                                                     core::DiagnosticCode::projection_failure,
                                                     "Dependency backfill progress fields are malformed"));
        DependencyBackfillProgress progress;
        progress.extractor_version = static_cast<std::uint32_t>(*version);
        progress.project_revision = *revision;
        if (!rows->front()[2].empty()) {
            const auto cursor = dependency_index_detail::parse_u64(rows->front()[2], "backfill timestamp cursor");
            if (!cursor)
                return std::unexpected(cursor.error());
            progress.cursor_last_modified_at = *cursor;
        }
        progress.cursor_function_identity = rows->front()[3];
        progress.total_functions = *total;
        progress.automatic_admission_count = *admitted;
        progress.registry_initialized = *initialized == 1U;
        progress.enumeration_complete = *complete == 1U;
        progress.lease_active = *expiry > now_milliseconds();
        return std::optional<DependencyBackfillProgress>{std::move(progress)};
    }

    /// Adds version-2 global HighSymbol edges from cached native artifacts without running native decompilation.
    /// The cursor and each small insert transaction are durable, so a project restart resumes at the next artifact.
    /// @param limit Maximum artifact rows visited in this page; bounded to keep SQLite write-lock time short.
    /// @return Page counts and completion state, or an error that leaves the prior cursor/version intact.
    [[nodiscard]] core::Result<CachedGlobalDependencyMigrationPage>
    migrate_cached_global_dependencies_page(std::uint32_t limit = 64U) {
        if (limit == 0U || limit > 256U)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Cached global-dependency migration page must contain between 1 and 256 artifacts"));
        std::scoped_lock lock{mutex_};
        auto transaction = begin_transaction();
        if (!transaction)
            return std::unexpected(transaction.error());
        const auto backfill = connection_->query_text_rows(
            "SELECT extractor_version FROM dependency_backfill_state WHERE project_id=?;",
            std::array<std::string, 1>{project_id_});
        if (!backfill)
            return std::unexpected(backfill.error());
        if (backfill->empty()) {
            if (const auto committed = transaction->commit(); !committed)
                return std::unexpected(committed.error());
            return CachedGlobalDependencyMigrationPage{0U, 0U, true};
        }
        if (backfill->front().size() != 1U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "Cached dependency migration found malformed backfill state"));
        const auto version = dependency_index_detail::parse_u64(backfill->front().front(),
                                                                 "cached migration extractor version");
        if (!version)
            return std::unexpected(version.error());
        if (*version >= 2U) {
            if (const auto committed = transaction->commit(); !committed)
                return std::unexpected(committed.error());
            return CachedGlobalDependencyMigrationPage{0U, 0U, true};
        }
        if (*version != 1U)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::unsupported,
                "Cached global-dependency migration supports only extractor version 1 to version 2"));

        const auto now = std::to_string(now_milliseconds());
        const auto initialized = connection_->execute_cached(
            "INSERT OR IGNORE INTO dependency_global_symbol_migration(project_id,cursor_function_identity,complete,"
            "updated_at_ms) VALUES(?,'',0,?);",
            std::array<std::string, 2>{project_id_, now});
        if (!initialized)
            return std::unexpected(initialized.error());
        const auto progress = connection_->query_text_rows(
            "SELECT cursor_function_identity,complete FROM dependency_global_symbol_migration WHERE project_id=?;",
            std::array<std::string, 1>{project_id_});
        if (!progress)
            return std::unexpected(progress.error());
        if (progress->size() != 1U || progress->front().size() != 2U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "Cached global-dependency migration cursor is unavailable"));
        const auto complete = dependency_index_detail::parse_u64(progress->front()[1],
                                                                 "cached migration completion flag");
        if (!complete || *complete > 1U)
            return std::unexpected(complete ? core::Error::make(
                                                 core::DiagnosticCode::projection_failure,
                                                 "Cached migration completion flag is malformed")
                                           : complete.error());
        if (*complete == 1U) {
            const auto activated = connection_->execute_cached(
                "UPDATE dependency_backfill_state SET extractor_version=2,updated_at_ms=? WHERE project_id=? "
                "AND extractor_version=1;",
                std::array<std::string, 2>{now, project_id_});
            if (!activated)
                return std::unexpected(activated.error());
            if (const auto committed = transaction->commit(); !committed)
                return std::unexpected(committed.error());
            return CachedGlobalDependencyMigrationPage{0U, 0U, true};
        }

        const auto artifact_page = connection_->query_text_rows(
            "SELECT function_identity FROM function_artifacts WHERE function_identity>? "
            "ORDER BY function_identity ASC LIMIT ?;",
            std::array<std::string, 2>{progress->front()[0], std::to_string(static_cast<std::uint64_t>(limit) + 1U)});
        if (!artifact_page)
            return std::unexpected(artifact_page.error());
        if (artifact_page->empty()) {
            const auto marked = connection_->execute_cached(
                "UPDATE dependency_global_symbol_migration SET complete=1,updated_at_ms=? WHERE project_id=?;",
                std::array<std::string, 2>{now, project_id_});
            if (!marked)
                return std::unexpected(marked.error());
            const auto activated = connection_->execute_cached(
                "UPDATE dependency_backfill_state SET extractor_version=2,updated_at_ms=? WHERE project_id=? "
                "AND extractor_version=1;",
                std::array<std::string, 2>{now, project_id_});
            if (!activated)
                return std::unexpected(activated.error());
            if (const auto committed = transaction->commit(); !committed)
                return std::unexpected(committed.error());
            return CachedGlobalDependencyMigrationPage{0U, 0U, true};
        }

        const auto artifact_count = std::min<std::size_t>(artifact_page->size(), limit);
        const auto& cursor = artifact_page->at(artifact_count - 1U).front();
        if (cursor.empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "Cached artifact migration returned an empty function identity"));
        const auto insert_edges = connection_->execute_cached(
            "WITH artifact_page AS ("
            "SELECT a.function_identity,a.input_fingerprint,a.global_dependency_inputs_json,a.artifact_json "
            "FROM function_artifacts a "
            "JOIN dependency_backfill_functions f ON f.project_id=? AND f.function_identity=a.function_identity "
            "AND f.input_fingerprint=a.input_fingerprint AND f.status<>'removed' "
            "WHERE a.function_identity>? AND a.function_identity<=? ORDER BY a.function_identity ASC), "
            "global_uses AS ("
            "SELECT p.function_identity,p.input_fingerprint,"
            "'global.'||json_extract(v.value,'$.space')||'.0x'||"
            "printf('%X',CAST(json_extract(v.value,'$.offset') AS INTEGER)) AS entity_id,"
            "MIN(CAST(json_extract(v.value,'$.createIndex') AS INTEGER)) AS create_index "
            "FROM artifact_page p JOIN json_each(CASE WHEN p.global_dependency_inputs_json<>'' "
            "THEN p.global_dependency_inputs_json ELSE "
            "COALESCE(json_extract(p.artifact_json,'$.rpcBuildInput.varnodes'),'[]') END) v "
            "WHERE json_extract(v.value,'$.space')='ram' "
            "AND COALESCE(json_extract(v.value,'$.name'),'')<>'' "
            "AND json_type(v.value,'$.createIndex')='integer' "
            "AND CAST(json_extract(v.value,'$.offset') AS INTEGER)>=0 "
            "GROUP BY p.function_identity,p.input_fingerprint,json_extract(v.value,'$.space'),"
            "CAST(json_extract(v.value,'$.offset') AS INTEGER)) "
            "INSERT OR IGNORE INTO function_dependencies(project_id,function_identity,input_fingerprint,entity_kind,"
            "entity_id,facet,relation,site_identity) "
            "SELECT ?,function_identity,input_fingerprint,'global_symbol',entity_id,'','high_symbol_global',"
            "function_identity||':high-symbol-global:'||create_index FROM global_uses;",
            std::array<std::string, 4>{project_id_, progress->front()[0], cursor, project_id_});
        if (!insert_edges)
            return std::unexpected(insert_edges.error());
        const auto insert_sites = connection_->execute_cached(
            "WITH artifact_page AS ("
            "SELECT a.function_identity,a.input_fingerprint,a.global_dependency_inputs_json,a.artifact_json "
            "FROM function_artifacts a "
            "JOIN dependency_backfill_functions f ON f.project_id=? AND f.function_identity=a.function_identity "
            "AND f.input_fingerprint=a.input_fingerprint AND f.status<>'removed' "
            "WHERE a.function_identity>? AND a.function_identity<=? ORDER BY a.function_identity ASC), "
            "global_uses AS ("
            "SELECT p.function_identity,p.input_fingerprint,"
            "'global.'||json_extract(v.value,'$.space')||'.0x'||"
            "printf('%X',CAST(json_extract(v.value,'$.offset') AS INTEGER)) AS entity_id,"
            "MIN(CAST(json_extract(v.value,'$.createIndex') AS INTEGER)) AS create_index "
            "FROM artifact_page p JOIN json_each(CASE WHEN p.global_dependency_inputs_json<>'' "
            "THEN p.global_dependency_inputs_json ELSE "
            "COALESCE(json_extract(p.artifact_json,'$.rpcBuildInput.varnodes'),'[]') END) v "
            "WHERE json_extract(v.value,'$.space')='ram' "
            "AND COALESCE(json_extract(v.value,'$.name'),'')<>'' "
            "AND json_type(v.value,'$.createIndex')='integer' "
            "AND CAST(json_extract(v.value,'$.offset') AS INTEGER)>=0 "
            "GROUP BY p.function_identity,p.input_fingerprint,json_extract(v.value,'$.space'),"
            "CAST(json_extract(v.value,'$.offset') AS INTEGER)) "
            "INSERT OR IGNORE INTO dependency_access_sites(project_id,function_identity,site_identity,root_identity,"
            "resolved_leaf_type_identity,source_ordinal) "
            "SELECT ?,function_identity,function_identity||':high-symbol-global:'||create_index,entity_id,'',create_index "
            "FROM global_uses;",
            std::array<std::string, 4>{project_id_, progress->front()[0], cursor, project_id_});
        if (!insert_sites)
            return std::unexpected(insert_sites.error());
        const bool has_more = artifact_page->size() > artifact_count;
        const auto updated = connection_->execute_cached(
            "UPDATE dependency_global_symbol_migration SET cursor_function_identity=?,complete=?,updated_at_ms=? "
            "WHERE project_id=? AND complete=0;",
            std::array<std::string, 4>{cursor, has_more ? "0" : "1", now, project_id_});
        if (!updated)
            return std::unexpected(updated.error());
        if (*updated != 1)
            return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                     "Cached global-dependency migration cursor changed concurrently"));
        if (!has_more) {
            const auto activated = connection_->execute_cached(
                "UPDATE dependency_backfill_state SET extractor_version=2,updated_at_ms=? WHERE project_id=? "
                "AND extractor_version=1;",
                std::array<std::string, 2>{now, project_id_});
            if (!activated)
                return std::unexpected(activated.error());
        }
        if (const auto committed = transaction->commit(); !committed)
            return std::unexpected(committed.error());
        return CachedGlobalDependencyMigrationPage{static_cast<std::uint32_t>(artifact_count),
                                                    static_cast<std::uint64_t>(*insert_edges), !has_more};
    }

    /// Stages one bounded set of stable function identities before queue insertion and cursor advancement.
    /// @param owner Current process that holds the project backfill lease.
    /// @param functions Function ID/fingerprint pairs returned by the pinned keyset page; external functions are omitted.
    /// @return Identities whose current dependency rows are pending or incomplete, or a storage diagnostic.
    [[nodiscard]] core::Result<std::vector<std::string>> stage_backfill_functions(
        std::string_view owner, std::span<const std::pair<std::string, std::string>> functions) {
        if (owner.empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Staging dependency backfill requires its active lease owner"));
        std::scoped_lock lock{mutex_};
        auto transaction = begin_transaction();
        if (!transaction)
            return std::unexpected(transaction.error());
        const auto lease = connection_->query_text_rows(
            "SELECT project_revision FROM dependency_backfill_state WHERE project_id=? AND lease_owner=? AND "
            "lease_expires_at_ms>? AND enumeration_complete=0;",
            std::array<std::string, 3>{project_id_, std::string(owner), std::to_string(now_milliseconds())});
        if (!lease)
            return std::unexpected(lease.error());
        if (lease->size() != 1U || lease->front().size() != 1U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                     "Dependency backfill lease expired before page staging"));
        const auto project_revision = dependency_index_detail::parse_u64(lease->front().front(),
                                                                         "backfill staging revision");
        if (!project_revision)
            return std::unexpected(project_revision.error());
        const auto now = std::to_string(now_milliseconds());
        std::vector<std::string> unresolved;
        unresolved.reserve(functions.size());
        for (const auto& [function_identity, input_fingerprint] : functions) {
            if (function_identity.empty() || input_fingerprint.empty())
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::invalid_argument,
                    "Backfill rows require stable function and input identities"));
            const auto staged = connection_->execute_cached(
                "INSERT INTO dependency_backfill_functions(project_id,function_identity,input_fingerprint,status,"
                "last_seen_project_revision,updated_at_ms,artifact_fingerprint) VALUES(?,?,?,'pending',?,?,'') "
                "ON CONFLICT(project_id,function_identity) DO UPDATE SET "
                "status=CASE WHEN dependency_backfill_functions.input_fingerprint<>excluded.input_fingerprint OR "
                "dependency_backfill_functions.status='removed' THEN 'pending' ELSE dependency_backfill_functions.status "
                "END,artifact_fingerprint=CASE WHEN dependency_backfill_functions.input_fingerprint<>excluded.input_fingerprint "
                "OR dependency_backfill_functions.status='removed' THEN '' ELSE "
                "dependency_backfill_functions.artifact_fingerprint END,input_fingerprint=excluded.input_fingerprint,last_seen_project_revision="
                "excluded.last_seen_project_revision,updated_at_ms=excluded.updated_at_ms;",
                std::array<std::string, 5>{project_id_, function_identity, input_fingerprint,
                                           std::to_string(*project_revision), now});
            if (!staged)
                return std::unexpected(staged.error());
            const auto status = connection_->query_text_rows(
                "SELECT status FROM dependency_backfill_functions WHERE project_id=? AND function_identity=?;",
                std::array<std::string, 2>{project_id_, function_identity});
            if (!status)
                return std::unexpected(status.error());
            if (status->size() != 1U || status->front().size() != 1U)
                return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                         "Staged dependency function status is unavailable"));
            if (status->front().front() != "complete" && status->front().front() != "no_code")
                unresolved.push_back(function_identity);
        }
        if (const auto committed = transaction->commit(); !committed)
            return std::unexpected(committed.error());
        for (const auto& function_identity : unresolved)
            erase_direct_source_callee_snapshot_cache(function_identity);
        return unresolved;
    }

    /// Advances the durable keyset only after every function in the corresponding queue page was enqueued.
    /// @param owner Current backfill lease owner.
    /// @param last_modified_at Timestamp from the last function search row, absent only for an empty first page.
    /// @param function_identity Stable entity ID paired with the timestamp cursor.
    /// @param enumeration_complete Whether the pinned search returned the final page for this revision.
    /// @param admitted_function_count New local function identities considered against the automatic cap on this page.
    /// @return Success or a conflict/storage diagnostic that leaves the prior cursor intact.
    [[nodiscard]] core::Result<void> advance_backfill(std::string_view owner,
                                                      std::optional<std::uint64_t> last_modified_at,
                                                      std::string_view function_identity,
                                                      bool enumeration_complete,
                                                      std::uint64_t admitted_function_count = 0U) {
        constexpr auto sqlite_maximum = static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max());
        if (owner.empty() || (last_modified_at.has_value() != !function_identity.empty()) ||
            (last_modified_at && *last_modified_at > sqlite_maximum) || admitted_function_count > sqlite_maximum)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Dependency backfill cursor has an invalid keyset shape"));
        std::scoped_lock lock{mutex_};
        auto transaction = begin_transaction();
        if (!transaction)
            return std::unexpected(transaction.error());
        const auto now = now_milliseconds();
        if (enumeration_complete) {
            if (const auto removed = connection_->execute_cached(
                    "UPDATE dependency_backfill_functions SET status='removed',updated_at_ms=? WHERE project_id=? "
                    "AND status<>'removed' AND last_seen_project_revision<(SELECT project_revision FROM "
                    "dependency_backfill_state WHERE project_id=?);",
                    std::array<std::string, 3>{std::to_string(now), project_id_, project_id_});
                !removed)
                return std::unexpected(removed.error());
            for (const auto table : {"dependency_path_segments", "dependency_access_sites", "function_dependencies",
                                     "dependency_coverage"}) {
                const auto pruned = connection_->execute_cached(
                    "DELETE FROM " + std::string(table) + " WHERE project_id=? AND function_identity IN "
                    "(SELECT function_identity FROM dependency_backfill_functions WHERE project_id=? AND "
                    "status='removed' AND last_seen_project_revision<(SELECT project_revision FROM "
                    "dependency_backfill_state WHERE project_id=?));",
                    std::array<std::string, 3>{project_id_, project_id_, project_id_});
                if (!pruned)
                    return std::unexpected(pruned.error());
            }
            // Artifact rows use the database's single-project namespace and therefore have no project_id column.
            const auto pruned_artifacts = connection_->execute_cached(
                "DELETE FROM function_artifacts WHERE function_identity IN (SELECT function_identity FROM "
                "dependency_backfill_functions WHERE project_id=? AND status='removed' AND "
                "last_seen_project_revision<(SELECT project_revision FROM dependency_backfill_state WHERE project_id=?));",
                std::array<std::string, 2>{project_id_, project_id_});
            if (!pruned_artifacts)
                return std::unexpected(pruned_artifacts.error());
        }
        const auto advanced = connection_->execute_cached(
            "UPDATE dependency_backfill_state SET cursor_last_modified_at=NULLIF(?,''),cursor_function_identity=?,"
            "total_functions=(SELECT count(*) FROM dependency_backfill_functions WHERE project_id=? AND status<>'removed'),"
            "automatic_admission_count=automatic_admission_count+CAST(? AS INTEGER),"
            "enumeration_complete=CAST(? AS INTEGER),registry_initialized=CASE WHEN CAST(? AS INTEGER)=1 THEN 1 "
            "ELSE registry_initialized END,lease_owner=CASE WHEN CAST(? AS INTEGER)=1 THEN '' ELSE lease_owner END,"
            "lease_expires_at_ms=CASE WHEN CAST(? AS INTEGER)=1 THEN 0 ELSE CAST(? AS INTEGER) END,"
            "updated_at_ms=CAST(? AS INTEGER) "
            "WHERE project_id=? AND lease_owner=? AND lease_expires_at_ms>CAST(? AS INTEGER) AND enumeration_complete=0;",
            std::array<std::string, 13>{last_modified_at ? std::to_string(*last_modified_at) : std::string{},
                                        std::string(function_identity), project_id_,
                                        std::to_string(admitted_function_count),
                                        enumeration_complete ? "1" : "0", enumeration_complete ? "1" : "0",
                                        enumeration_complete ? "1" : "0", enumeration_complete ? "1" : "0",
                                        std::to_string(now + 5 * 60 * 1000), std::to_string(now), project_id_,
                                        std::string(owner), std::to_string(now)});
        if (!advanced)
            return std::unexpected(advanced.error());
        if (*advanced != 1U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                     "Dependency backfill lease expired before cursor advancement"));
        if (const auto committed = transaction->commit(); !committed)
            return std::unexpected(committed.error());
        return {};
    }

    /// Marks a bounded set of mutation-affected functions unresolved before their gated jobs can run.
    /// @param function_identities Stable function identities whose previous dependency generation is now stale.
    /// @return Success or a storage error; pending rows remain conservative if event append later fails.
    [[nodiscard]] core::Result<void> mark_functions_pending(std::span<const std::string> function_identities) {
        if (function_identities.empty())
            return {};
        std::scoped_lock lock{mutex_};
        auto transaction = begin_transaction();
        if (!transaction)
            return std::unexpected(transaction.error());
        const auto now = std::to_string(now_milliseconds());
        for (const auto& function_identity : function_identities) {
            if (function_identity.empty())
                continue;
            const auto pending = connection_->execute_cached(
                "INSERT INTO dependency_backfill_functions(project_id,function_identity,input_fingerprint,status,"
                "updated_at_ms,artifact_fingerprint) VALUES(?,?,'','pending',?,'') "
                "ON CONFLICT(project_id,function_identity) DO UPDATE SET status='pending',artifact_fingerprint='',"
                "updated_at_ms=excluded.updated_at_ms;",
                std::array<std::string, 3>{project_id_, function_identity, now});
            if (!pending)
                return std::unexpected(pending.error());
        }
        if (const auto committed = transaction->commit(); !committed)
            return committed;
        for (const auto& function_identity : function_identities)
            erase_direct_source_callee_snapshot_cache(function_identity);
        return {};
    }

    /// Marks a removed function outside the backfill denominator without retaining stale reverse dependencies.
    /// @param function_identity Stable function ID absent from the current pinned project model.
    /// @return Success or a storage diagnostic.
    [[nodiscard]] core::Result<void> mark_function_removed(std::string_view function_identity) {
        if (function_identity.empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Removed-function tracking requires a stable identity"));
        std::scoped_lock lock{mutex_};
        auto transaction = begin_transaction();
        if (!transaction)
            return std::unexpected(transaction.error());
        if (const auto deleted = delete_function_rows(function_identity); !deleted)
            return std::unexpected(deleted.error());
        const auto marked = connection_->execute_cached(
            "INSERT INTO dependency_backfill_functions(project_id,function_identity,input_fingerprint,status,"
            "updated_at_ms,artifact_fingerprint) VALUES(?,?,'','removed',?,'') "
            "ON CONFLICT(project_id,function_identity) DO UPDATE SET status='removed',artifact_fingerprint='',"
            "updated_at_ms=excluded.updated_at_ms;",
            std::array<std::string, 3>{project_id_, std::string(function_identity),
                                       std::to_string(now_milliseconds())});
        if (!marked)
            return std::unexpected(marked.error());
        if (const auto committed = transaction->commit(); !committed)
            return committed;
        erase_direct_source_callee_snapshot_cache(function_identity);
        return {};
    }

    /// Lists bounded pending, partial, and unknown function rows for conservative mutation fan-out.
    /// @param after_function_identity Exclusive stable cursor from the previous page.
    /// @param limit Maximum unresolved identities returned, from one through 500.
    /// @return Ordered unresolved identities and an optional continuation cursor.
    [[nodiscard]] core::Result<UncoveredFunctionPage>
    uncovered_function_page(std::string_view after_function_identity, std::uint32_t limit) const {
        if (limit == 0U || limit > 500U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Uncovered function page limit must be from 1 through 500"));
        std::scoped_lock lock{mutex_};
        const auto rows = connection_->query_text_rows(
            "SELECT function_identity FROM dependency_backfill_functions WHERE project_id=? AND status<>'complete' "
            "AND status<>'no_code' AND status<>'removed' AND function_identity>? "
            "ORDER BY function_identity ASC LIMIT ?;",
            std::array<std::string, 3>{project_id_, std::string(after_function_identity), std::to_string(limit)});
        if (!rows)
            return std::unexpected(rows.error());
        UncoveredFunctionPage page;
        page.function_identities.reserve(rows->size());
        for (const auto& row : *rows) {
            if (row.size() != 1U)
                return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                         "Uncovered dependency function row has an invalid shape"));
            page.function_identities.push_back(row.front());
        }
        if (rows->size() == limit && !rows->empty())
            page.next_cursor = rows->back().front();
        return page;
    }

    /// Returns the compact work totals maintained by the dependency coverage watermark.
    /// This reads one singleton row and does not scan the project-sized function registry.
    [[nodiscard]] core::Result<DecompilationWorkSummary> decompilation_work_summary() const {
        std::scoped_lock lock{mutex_};
        const auto coverage = read_coverage_locked();
        if (!coverage)
            return std::unexpected(coverage.error());
        const auto pending_artifacts = coverage->total_functions - coverage->artifact_ready_functions;
        return DecompilationWorkSummary{coverage->total_functions, pending_artifacts,
                                        coverage->indexed_revision};
    }

    /// Reads a bounded identity-keyset page from the durable function registry.
    /// @param after_function_identity Exclusive identity cursor from the prior page.
    /// @param limit Requested batch size, bounded to 2,000.
    /// @param include_completed Include already-current functions for an explicit full restart.
    [[nodiscard]] core::Result<DecompilationFunctionPage>
    decompilation_function_page(std::string_view after_function_identity, std::uint32_t limit,
                                bool include_completed = false,
                                std::string_view through_function_identity = {}) const {
        if (limit == 0U || limit > 2'000U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Decompilation page limit must be from 1 through 2,000"));
        std::scoped_lock lock{mutex_};
        const std::array<std::string, 5> all_values{
            project_id_, std::string(after_function_identity), std::string(through_function_identity),
            std::string(through_function_identity), std::to_string(limit)};
        const std::array<std::string, 5> pending_values{
            project_id_, std::string(after_function_identity), std::string(through_function_identity),
            std::string(through_function_identity), std::to_string(limit)};
        const auto rows = include_completed
                              ? connection_->query_text_rows(
                                    "SELECT function_identity,input_fingerprint FROM dependency_backfill_functions "
                                    "WHERE project_id=? AND status NOT IN ('no_code','removed') "
                                    "AND function_identity>? AND (?='' OR function_identity<=?) "
                                    "ORDER BY function_identity ASC LIMIT ?;",
                                    all_values)
                              : connection_->query_text_rows(
                                    "SELECT function_identity,input_fingerprint FROM dependency_backfill_functions "
                                    "WHERE project_id=? AND status NOT IN ('no_code','removed') "
                                    "AND (artifact_fingerprint='' OR artifact_fingerprint<>input_fingerprint) "
                                    "AND function_identity>? AND (?='' OR function_identity<=?) "
                                    "ORDER BY function_identity ASC LIMIT ?;",
                                    pending_values);
        if (!rows)
            return std::unexpected(rows.error());
        DecompilationFunctionPage page;
        page.functions.reserve(rows->size());
        for (const auto& row : *rows) {
            if (row.size() != 2U || row[0].empty())
                return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                         "Decompilation function page returned a malformed row"));
            page.functions.push_back(DecompilationFunction{row[0], row[1]});
        }
        if (rows->size() == limit && !rows->empty() && through_function_identity.empty())
            page.next_cursor = rows->back()[0];
        return page;
    }

    /// Reads prior decompilation source-line estimates for one bounded task page by primary-key lookup.
    /// Missing entries identify functions with no recorded completed source output and use the caller's fallback.
    [[nodiscard]] core::Result<std::unordered_map<std::string, std::uint64_t>>
    decompilation_source_line_counts(std::span<const std::string> function_identities) const {
        constexpr std::size_t maximum_function_count{2'000U};
        if (function_identities.size() > maximum_function_count)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Decompilation estimate lookup exceeds its bounded page size"));
        std::unordered_map<std::string, std::uint64_t> estimates;
        if (function_identities.empty())
            return estimates;
        std::string placeholders;
        placeholders.reserve(function_identities.size() * 2U);
        std::vector<std::string> values;
        values.reserve(function_identities.size() + 1U);
        values.push_back(project_id_);
        for (const auto& identity : function_identities) {
            if (identity.empty())
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Decompilation estimate lookup contains an empty function ID"));
            if (!placeholders.empty())
                placeholders.push_back(',');
            placeholders.push_back('?');
            values.push_back(identity);
        }
        std::scoped_lock lock{mutex_};
        const auto rows = connection_->query_text_rows(
            "SELECT function_identity,source_line_count FROM function_artifact_work_metrics WHERE project_id=? "
            "AND function_identity IN (" + placeholders + ") ORDER BY function_identity;",
            values);
        if (!rows)
            return std::unexpected(rows.error());
        estimates.reserve(rows->size());
        for (const auto& row : *rows) {
            if (row.size() != 2U || row[0].empty())
                return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                         "Decompilation work-estimate query returned a malformed row"));
            const auto line_count = dependency_index_detail::parse_u64(row[1], "decompilation source line count");
            if (!line_count)
                return std::unexpected(line_count.error());
            estimates.emplace(row[0], *line_count);
        }
        return estimates;
    }

    /// Recomputes the coverage aggregate from the staged function registry after the queue reaches quiescence.
    /// @param project_revision Current recovered project revision after all relevant durable jobs have published.
    /// @return Updated project coverage, or storage/backfill progress diagnostics.
    [[nodiscard]] core::Result<void> reconcile_coverage(std::uint64_t project_revision) {
        telemetry::Span span{"dependency_index.coverage.reconcile", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "dependency_index"};
        span.attribute("recode.project.id", project_id_);
        span.attribute("recode.project.revision", static_cast<std::int64_t>(project_revision));
        const auto progress = backfill_progress();
        if (!progress)
            return std::unexpected(progress.error());
        if (!progress->has_value() || !progress->value().enumeration_complete ||
            progress->value().project_revision != project_revision) {
            const auto reset = set_coverage(project_revision, 0U, 0U);
            if (reset)
                span.result("backfill_incomplete");
            else
                span.fail(reset.error(), "reset_incomplete_coverage");
            return reset;
        }
        std::scoped_lock lock{mutex_};
        const auto counts = connection_->query_text_rows(
            "SELECT count(*),sum(CASE WHEN status IN ('complete','no_code') THEN 1 ELSE 0 END),"
            "sum(CASE WHEN status='no_code' OR (artifact_fingerprint<>'' AND artifact_fingerprint=input_fingerprint) "
            "THEN 1 ELSE 0 END) FROM "
            "dependency_backfill_functions WHERE project_id=? AND status<>'removed';",
            std::array<std::string, 1>{project_id_});
        if (!counts)
            return std::unexpected(counts.error());
        if (counts->size() != 1U || counts->front().size() != 3U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "Backfill coverage aggregate returned an invalid row"));
        const auto total = dependency_index_detail::parse_u64(counts->front()[0], "backfill total functions");
        const auto complete = dependency_index_detail::parse_u64(counts->front()[1], "backfill complete functions");
        const auto artifact_ready = dependency_index_detail::parse_u64(counts->front()[2], "artifact-ready functions");
        if (!total || !complete || !artifact_ready)
            return std::unexpected(!total ? total.error() : !complete ? complete.error() : artifact_ready.error());
        constexpr auto maximum = static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max());
        if (project_revision > maximum || *artifact_ready > *total)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Coverage revision or artifact-ready count exceeds its supported range"));
        const auto status = *total == *complete ? "complete" : *complete == 0U ? "unknown" : "partial";
        const auto stored = connection_->execute_cached(
            "INSERT INTO dependency_project_coverage(singleton,indexed_revision,total_functions,complete_functions,"
            "status,updated_at_ms,artifact_ready_functions) VALUES(1,?,?,?,?,?,?) ON CONFLICT(singleton) DO UPDATE SET "
            "indexed_revision=excluded.indexed_revision,total_functions=excluded.total_functions,"
            "complete_functions=excluded.complete_functions,status=excluded.status,"
            "updated_at_ms=excluded.updated_at_ms,artifact_ready_functions=excluded.artifact_ready_functions;",
            std::array<std::string, 6>{std::to_string(project_revision), std::to_string(*total),
                                       std::to_string(*complete), status, std::to_string(now_milliseconds()),
                                       std::to_string(*artifact_ready)});
        if (!stored)
            return std::unexpected(stored.error());
        span.attribute("recode.dependency_coverage.total_functions", static_cast<std::int64_t>(*total));
        span.attribute("recode.dependency_coverage.complete_functions", static_cast<std::int64_t>(*complete));
        span.attribute("recode.dependency_coverage.artifact_ready_functions",
                       static_cast<std::int64_t>(*artifact_ready));
        span.result("reconciled");
        return {};
    }

    /// Releases a backfill lease after a bounded scan error so another live session can recover immediately.
    /// @param owner Current process identity that owns the project backfill lease.
    /// @return Success when the lease was cleared, or a storage diagnostic.
    [[nodiscard]] core::Result<void> release_backfill(std::string_view owner) {
        if (owner.empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Releasing dependency backfill requires its lease owner"));
        std::scoped_lock lock{mutex_};
        const auto released = connection_->execute_cached(
            "UPDATE dependency_backfill_state SET lease_owner='',lease_expires_at_ms=0,updated_at_ms=? "
            "WHERE project_id=? AND lease_owner=? AND enumeration_complete=0;",
            std::array<std::string, 3>{std::to_string(now_milliseconds()), project_id_, std::string(owner)});
        if (!released)
            return std::unexpected(released.error());
        return {};
    }

    /// Reads the compact project-wide coverage watermark and function totals.
    /// @return Coverage summary, with an unknown zero summary before backfill has run.
    [[nodiscard]] core::Result<DependencyCoverageSummary> coverage() const {
        std::scoped_lock lock{mutex_};
        return read_coverage_locked();
    }

    /// Reconstructs every normalized access path stored for one function in source order.
    /// @param function_identity Stable function ID whose access sites should be inspected.
    /// @return Ordered access sites, including every nested field and array/pointer segment.
    [[nodiscard]] core::Result<std::vector<DependencyAccessSite>>
    access_sites(std::string_view function_identity) const {
        if (function_identity.empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Access-site reads require a function identity"));
        std::scoped_lock lock{mutex_};
        const auto rows = connection_->query_text_rows(
            "SELECT site_identity,root_identity,resolved_leaf_type_identity,source_ordinal "
            "FROM dependency_access_sites WHERE project_id=? AND function_identity=? "
            "ORDER BY source_ordinal,site_identity;",
            std::array<std::string, 2>{project_id_, std::string(function_identity)});
        if (!rows)
            return std::unexpected(rows.error());
        std::vector<DependencyAccessSite> result;
        result.reserve(rows->size());
        for (const auto& row : *rows) {
            if (row.size() != 4U)
                return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                         "Dependency access-site row has an invalid shape"));
            const auto ordinal = dependency_index_detail::parse_u64(row[3], "access-site ordinal");
            if (!ordinal || *ordinal > std::numeric_limits<std::uint32_t>::max())
                return std::unexpected(ordinal ? core::Error::make(core::DiagnosticCode::projection_failure,
                                                                   "Access-site ordinal exceeds its supported range")
                                               : ordinal.error());
            DependencyAccessSite site{row[0], row[1], {}, row[2], static_cast<std::uint32_t>(*ordinal)};
            const auto segments = connection_->query_text_rows(
                "SELECT ordinal,segment_kind,field_identity,array_index,resolved_type_identity "
                "FROM dependency_path_segments WHERE project_id=? AND function_identity=? AND site_identity=? "
                "ORDER BY ordinal ASC;",
                std::array<std::string, 3>{project_id_, std::string(function_identity), site.site_identity});
            if (!segments)
                return std::unexpected(segments.error());
            for (std::size_t expected_ordinal = 0; expected_ordinal < segments->size(); ++expected_ordinal) {
                const auto& segment = (*segments)[expected_ordinal];
                if (segment.size() != 5U || segment[0] != std::to_string(expected_ordinal))
                    return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                             "Dependency access path contains a missing segment"));
                AccessPathSegmentKind kind;
                if (segment[1] == "field")
                    kind = AccessPathSegmentKind::field;
                else if (segment[1] == "pointer_dereference")
                    kind = AccessPathSegmentKind::pointer_dereference;
                else if (segment[1] == "array_index")
                    kind = AccessPathSegmentKind::array_index;
                else
                    return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                             "Dependency path contains an unsupported segment kind"));
                site.path.push_back(AccessPathSegment{kind, segment[2], segment[3], segment[4]});
            }
            result.push_back(std::move(site));
        }
        return result;
    }

private:
    /// Parses one persisted stable source-file ID.
    [[nodiscard]] static core::Result<core::SourceFileIdentity>
    parse_source_file_identity(const std::vector<std::string>& row) {
        if (row.size() != 1U || row.front().empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "Source-file identity row has an invalid shape"));
        return core::SourceFileIdentity{row.front()};
    }

    /// Parses one persisted entity-kind spelling into the shared source dependency category.
    [[nodiscard]] static core::Result<core::SourceDependencyEntityKind> parse_entity_kind(std::string_view value) {
        for (std::uint8_t kind{}; kind <= static_cast<std::uint8_t>(DependencyEntityKind::namespace_id); ++kind)
            if (value == dependency_index_detail::entity_kind_name(kind))
                return static_cast<core::SourceDependencyEntityKind>(kind);
        return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                 "Runtime source index contains an unsupported entity kind"));
    }

    /// Parses one persisted coverage spelling while preserving incomplete versus unavailable facts.
    [[nodiscard]] static core::Result<core::SourceDependencyCoverage> parse_source_coverage(std::string_view value) {
        for (std::uint8_t coverage{}; coverage <= static_cast<std::uint8_t>(core::SourceDependencyCoverage::unknown);
             ++coverage)
            if (value == dependency_index_detail::coverage_name(coverage))
                return static_cast<core::SourceDependencyCoverage>(coverage);
        return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                 "Runtime source index contains an unsupported coverage value"));
    }

    /// Maps source dependency certainty to its stable persisted spelling.
    [[nodiscard]] static constexpr std::string_view source_coverage_name(core::SourceDependencyCoverage coverage) {
        return dependency_index_detail::coverage_name(static_cast<std::uint8_t>(coverage));
    }

    /// Executes one semantic or direct-include reverse page while the caller owns the index mutex.
    [[nodiscard]] core::Result<DependentSourceFilePage>
    query_source_file_page_locked(std::span<const core::SourceFileIdentity> included_files,
                                  const core::SourceFileIdentity& after, std::uint32_t limit) const {
        std::string sql{"WITH "};
        std::vector<std::string> values;
        values.reserve(included_files.size() * (after.id.empty() ? 4U : 6U) + 1U);
        for (std::size_t index{}; index < included_files.size(); ++index) {
            if (index != 0U)
                sql.push_back(',');
            sql += "include_target_" + std::to_string(index) + " AS (SELECT d.source_id "
                   "FROM source_file_dependencies AS d INDEXED BY source_file_dependencies_include_reverse "
                   "WHERE d.project_id=? AND d.edge_kind='included_file' "
                   "AND d.target_source_id=? ";
            values.push_back(project_id_);
            values.push_back(included_files[index].id);
            if (!after.id.empty()) {
                sql += "AND d.source_id>? ";
                values.push_back(after.id);
            }
            sql += "ORDER BY d.source_id LIMIT ? )";
            values.push_back(std::to_string(static_cast<std::uint64_t>(limit) + 1U));
        }
        sql += ",candidate_files(source_id) AS (";
        for (std::size_t index{}; index < included_files.size(); ++index) {
            if (index != 0U)
                sql += " UNION ALL ";
            sql += "SELECT source_id FROM include_target_" + std::to_string(index);
        }
        sql += ") SELECT source_id FROM candidate_files "
               "GROUP BY source_id ORDER BY source_id LIMIT ?;";
        values.push_back(std::to_string(static_cast<std::uint64_t>(limit) + 1U));
        const auto rows = connection_->query_text_rows(sql, values);
        if (!rows)
            return std::unexpected(rows.error());
        const auto summary = connection_->query_text_rows(
            "SELECT pending_files,incomplete_files FROM source_file_index_summary WHERE project_id=?;",
            std::array<std::string, 1>{project_id_});
        if (!summary)
            return std::unexpected(summary.error());
        if (summary->size() != 1U || summary->front().size() != 2U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "Source-file index summary row is missing or malformed"));
        const auto pending = dependency_index_detail::parse_u64(summary->front()[0], "pending source-file count");
        const auto incomplete = dependency_index_detail::parse_u64(summary->front()[1], "incomplete source-file count");
        if (!pending || !incomplete)
            return std::unexpected(!pending ? pending.error() : incomplete.error());
        DependentSourceFilePage page;
        page.pending_source_files = *pending;
        page.incomplete_source_files = *incomplete;
        const auto count = std::min<std::size_t>(rows->size(), limit);
        page.source_files.reserve(count);
        for (std::size_t index{}; index < count; ++index) {
            const auto identity = parse_source_file_identity((*rows)[index]);
            if (!identity)
                return std::unexpected(identity.error());
            page.source_files.push_back(*identity);
        }
        if (rows->size() > limit && !page.source_files.empty())
            page.next_cursor = page.source_files.back();
        return page;
    }

    /// Executes one set-oriented semantic reverse page while the caller owns the index mutex.
    [[nodiscard]] core::Result<DependentSourceFilePage>
    query_source_file_page_locked(std::span<const DependencyKey> entities,
                                  const core::SourceFileIdentity& after, std::uint32_t limit) const {
        struct Lookup final {
            std::string kind;
            std::string id;
            std::string facet;
        };
        std::vector<Lookup> lookup_keys;
        lookup_keys.reserve(entities.size() * 2U);
        for (const auto& entity : entities) {
            lookup_keys.push_back({std::string{dependency_index_detail::entity_kind_name(
                                       static_cast<std::uint8_t>(entity.entity_kind))},
                                   entity.entity_id, entity.facet});
            if (entity.entity_kind == DependencyEntityKind::global_symbol)
                if (const auto alias = dependency_index_detail::memory_region_alias_for_global_symbol(entity.entity_id))
                    lookup_keys.push_back({"memory_region", *alias, entity.facet});
        }

        std::string sql{"WITH requested(entity_kind,entity_id,facet) AS (VALUES"};
        std::vector<std::string> values;
        values.reserve(lookup_keys.size() * 3U + 5U);
        for (std::size_t index{}; index < lookup_keys.size(); ++index) {
            if (index != 0U)
                sql.push_back(',');
            sql += "(?,?,?)";
            values.push_back(lookup_keys[index].kind);
            values.push_back(lookup_keys[index].id);
            values.push_back(lookup_keys[index].facet);
        }
        sql += ") SELECT d.source_id FROM source_file_dependencies AS d "
               "INDEXED BY source_file_dependencies_entity_reverse JOIN requested AS r ON "
               "d.entity_kind=r.entity_kind AND d.entity_id=r.entity_id AND (r.facet='' OR d.facet=r.facet) "
               "WHERE d.project_id=? AND d.edge_kind='entity' ";
        values.push_back(project_id_);
        if (!after.id.empty()) {
            sql += "AND d.source_id>? ";
            values.push_back(after.id);
        }
        sql += "GROUP BY d.source_id ORDER BY d.source_id LIMIT ?;";
        values.push_back(std::to_string(static_cast<std::uint64_t>(limit) + 1U));
        const auto rows = connection_->query_text_rows(sql, values);
        if (!rows)
            return std::unexpected(rows.error());
        const auto summary = connection_->query_text_rows(
            "SELECT pending_files,incomplete_files FROM source_file_index_summary WHERE project_id=?;",
            std::array<std::string, 1>{project_id_});
        if (!summary)
            return std::unexpected(summary.error());
        if (summary->size() != 1U || summary->front().size() != 2U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "Source-file index summary row is missing or malformed"));
        const auto pending = dependency_index_detail::parse_u64(summary->front()[0], "pending source-file count");
        const auto incomplete = dependency_index_detail::parse_u64(summary->front()[1], "incomplete source-file count");
        if (!pending || !incomplete)
            return std::unexpected(!pending ? pending.error() : incomplete.error());
        DependentSourceFilePage page;
        page.pending_source_files = *pending;
        page.incomplete_source_files = *incomplete;
        const auto count = std::min<std::size_t>(rows->size(), limit);
        page.source_files.reserve(count);
        for (std::size_t index{}; index < count; ++index) {
            const auto identity = parse_source_file_identity((*rows)[index]);
            if (!identity)
                return std::unexpected(identity.error());
            page.source_files.push_back(*identity);
        }
        if (rows->size() > limit && !page.source_files.empty())
            page.next_cursor = page.source_files.back();
        return page;
    }

    /// Executes one semantic or single-target direct-include reverse page while the caller owns the index mutex.
    [[nodiscard]] core::Result<DependentSourceFilePage>
    query_source_file_page_locked(SourceFileDependencyKind kind, const DependencyKey& entity,
                                  const core::SourceFileIdentity& included_file,
                                  const core::SourceFileIdentity& after, std::uint32_t limit) const {
        const auto memory_region_alias = kind == SourceFileDependencyKind::entity &&
                                                 entity.entity_kind == DependencyEntityKind::global_symbol
                                             ? dependency_index_detail::memory_region_alias_for_global_symbol(
                                                   entity.entity_id)
                                             : std::nullopt;
        const bool use_file_ordered_entity_index = kind == SourceFileDependencyKind::entity && entity.facet.empty();
        std::string sql;
        std::vector<std::string> values;
        if (kind == SourceFileDependencyKind::included_file) {
            sql = "SELECT d.source_id FROM source_file_dependencies AS d "
                  "INDEXED BY source_file_dependencies_include_reverse "
                  "WHERE d.project_id=? AND ";
            values.push_back(project_id_);
            sql += "d.edge_kind='included_file' AND d.target_source_id=? ";
            values.push_back(included_file.id);
            if (!after.id.empty()) {
                sql += "AND d.source_id>? ";
                values.push_back(after.id);
            }
        } else if (memory_region_alias) {
            const auto append_alias_candidate_page = [&](std::string_view entity_kind, std::string_view entity_id) {
                sql += "SELECT * FROM (SELECT d.source_id FROM source_file_dependencies AS d INDEXED BY ";
                sql += use_file_ordered_entity_index ? "source_file_dependencies_entity_reverse_page "
                                                     : "source_file_dependencies_entity_reverse ";
                sql += "WHERE d.project_id=? AND d.edge_kind='entity' AND d.entity_kind=? AND d.entity_id=? ";
                values.push_back(project_id_);
                values.emplace_back(entity_kind);
                values.emplace_back(entity_id);
                if (!entity.facet.empty()) {
                    sql += "AND d.facet=? ";
                    values.push_back(entity.facet);
                }
                if (!after.id.empty()) {
                    sql += "AND d.source_id>? ";
                    values.push_back(after.id);
                }
                sql += "GROUP BY d.source_id ORDER BY d.source_id LIMIT ?) ";
                values.push_back(std::to_string(static_cast<std::uint64_t>(limit) + 1U));
            };
            sql = "SELECT source_id FROM (";
            append_alias_candidate_page(dependency_index_detail::entity_kind_name(
                                           static_cast<std::uint8_t>(entity.entity_kind)),
                                       entity.entity_id);
            sql += "UNION ALL ";
            append_alias_candidate_page("memory_region", *memory_region_alias);
            sql += ") ";
        } else {
            sql = "SELECT d.source_id FROM source_file_dependencies AS d INDEXED BY ";
            sql += use_file_ordered_entity_index ? "source_file_dependencies_entity_reverse_page "
                                                 : "source_file_dependencies_entity_reverse ";
            sql += "WHERE d.project_id=? AND ";
            values.push_back(project_id_);
            sql += "d.edge_kind='entity' AND ((d.entity_kind=? AND d.entity_id=?)";
            values.emplace_back(dependency_index_detail::entity_kind_name(
                static_cast<std::uint8_t>(entity.entity_kind)));
            values.push_back(entity.entity_id);
            sql += ") ";
            if (!entity.facet.empty()) {
                sql += "AND d.facet=? ";
                values.push_back(entity.facet);
            }
        }
        if (!memory_region_alias && kind != SourceFileDependencyKind::included_file && !after.id.empty()) {
            sql += "AND d.source_id>? ";
            values.push_back(after.id);
        }
        if (memory_region_alias)
            sql += "GROUP BY source_id ORDER BY source_id LIMIT ?;";
        else
            sql += "GROUP BY d.source_id ORDER BY d.source_id LIMIT ?;";
        values.push_back(std::to_string(static_cast<std::uint64_t>(limit) + 1U));
        const auto rows = connection_->query_text_rows(sql, values);
        if (!rows)
            return std::unexpected(rows.error());
        const auto summary = connection_->query_text_rows(
            "SELECT pending_files,incomplete_files FROM source_file_index_summary WHERE project_id=?;",
            std::array<std::string, 1>{project_id_});
        if (!summary)
            return std::unexpected(summary.error());
        if (summary->size() != 1U || summary->front().size() != 2U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "Source-file index summary row is missing or malformed"));
        const auto pending = dependency_index_detail::parse_u64(summary->front()[0], "pending source-file count");
        const auto incomplete = dependency_index_detail::parse_u64(summary->front()[1], "incomplete source-file count");
        if (!pending || !incomplete)
            return std::unexpected(!pending ? pending.error() : incomplete.error());
        DependentSourceFilePage page;
        page.pending_source_files = *pending;
        page.incomplete_source_files = *incomplete;
        const auto count = std::min<std::size_t>(rows->size(), limit);
        page.source_files.reserve(count);
        for (std::size_t index{}; index < count; ++index) {
            const auto identity = parse_source_file_identity((*rows)[index]);
            if (!identity)
                return std::unexpected(identity.error());
            page.source_files.push_back(*identity);
        }
        if (rows->size() > limit && !page.source_files.empty())
            page.next_cursor = page.source_files.back();
        return page;
    }

    /// Takes ownership of the runtime sidecar connection and stable project namespace.
    /// @param connection Open SQLite runtime database with WAL/FULL durability.
    /// @param project_id Project identity used in reverse dependency edges.
    explicit SqliteDependencyIndex(std::shared_ptr<storage::SqliteConnection> connection, std::string project_id,
                                   std::shared_ptr<storage::SqliteConnection> source_read_connection)
        : connection_(std::move(connection)), source_read_connection_(std::move(source_read_connection)),
          project_id_(std::move(project_id)) {}

    /// Applies the dependency/artifact schema without touching other independently versioned components.
    /// @return Success or a schema/version diagnostic that leaves existing rows intact.
    [[nodiscard]] core::Result<void> initialize_schema() {
        constexpr std::uint64_t current_schema_version{20U};
        const auto existing_tables = connection_->query_text_rows(
            "SELECT name FROM sqlite_master WHERE type='table' AND name IN "
            "('function_artifacts','source_file_state','source_file_dependencies','dependency_backfill_functions',"
            "'dependency_backfill_state','source_refresh_worklist') ORDER BY name;");
        if (!existing_tables)
            return std::unexpected(existing_tables.error());
        const auto version_table = connection_->query_text_rows(
            "SELECT name FROM sqlite_master WHERE type='table' AND name='runtime_schema_versions';");
        if (!version_table)
            return std::unexpected(version_table.error());
        if (!version_table->empty()) {
            const auto version = connection_->query_text_rows(
                "SELECT version FROM runtime_schema_versions WHERE component='dependency_index';");
            if (!version)
                return std::unexpected(version.error());
            if (version->size() > 1U || (!version->empty() && version->front().size() != 1U))
                return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                         "Dependency schema version is malformed"));
            if (!version->empty()) {
                const auto stored = dependency_index_detail::parse_u64(version->front().front(),
                                                                        "dependency schema version");
                if (!stored)
                    return std::unexpected(stored.error());
                if (*stored != current_schema_version)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::projection_failure,
                        "This development project uses a different dependency schema and must be recreated"));
            } else if (!existing_tables->empty()) {
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::projection_failure,
                    "This development project has an unversioned dependency schema and must be recreated"));
            }
        } else if (!existing_tables->empty()) {
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure,
                "This development project has an unversioned dependency schema and must be recreated"));
        }
        if (const auto schema = connection_->execute(
                "CREATE TABLE IF NOT EXISTS runtime_schema_versions(component TEXT PRIMARY KEY,version INTEGER NOT NULL);"
                "CREATE TABLE IF NOT EXISTS function_artifacts(function_identity TEXT PRIMARY KEY,input_fingerprint TEXT "
                "NOT NULL,project_revision INTEGER NOT NULL,source_task_id INTEGER NOT NULL,"
                "source_task_run_id INTEGER NOT NULL DEFAULT 0,schema_version INTEGER NOT NULL,"
                "artifact_json TEXT NOT NULL,cfg_json TEXT NOT NULL,dfg_json TEXT NOT NULL,inferred_prototype_json TEXT "
                "NOT NULL,digest TEXT NOT NULL,global_dependency_inputs_json TEXT NOT NULL DEFAULT '',"
                "updated_at_ms INTEGER NOT NULL);"
                "CREATE TABLE IF NOT EXISTS function_artifact_source_map_kinds(function_identity TEXT NOT NULL,"
                "map_kind INTEGER NOT NULL CHECK(map_kind BETWEEN 0 AND 2),entry_count INTEGER NOT NULL "
                "CHECK(entry_count BETWEEN 0 AND 250000),PRIMARY KEY(function_identity,map_kind));"
                "CREATE TABLE IF NOT EXISTS function_artifact_source_map_entries(function_identity TEXT NOT NULL,"
                "map_kind INTEGER NOT NULL CHECK(map_kind BETWEEN 0 AND 2),entry_ordinal INTEGER NOT NULL "
                "CHECK(entry_ordinal>=0),payload_json TEXT NOT NULL CHECK(length(payload_json)>0),"
                "PRIMARY KEY(function_identity,map_kind,entry_ordinal));"
                "CREATE TRIGGER IF NOT EXISTS function_artifact_source_map_delete AFTER DELETE ON function_artifacts BEGIN "
                "DELETE FROM function_artifact_source_map_kinds WHERE function_identity=OLD.function_identity;"
                "DELETE FROM function_artifact_source_map_entries WHERE function_identity=OLD.function_identity;END;"
                "CREATE TABLE IF NOT EXISTS function_artifact_work_metrics(project_id TEXT NOT NULL,function_identity TEXT "
                "NOT NULL,source_line_count INTEGER NOT NULL CHECK(source_line_count>=0),updated_at_ms INTEGER NOT NULL,"
                "PRIMARY KEY(project_id,function_identity));"
                "CREATE TABLE IF NOT EXISTS dependency_coverage(project_id TEXT NOT NULL,function_identity TEXT NOT NULL,"
                "input_fingerprint TEXT NOT NULL,project_revision INTEGER NOT NULL,coverage TEXT NOT NULL CHECK(coverage IN "
                "('complete','partial','unknown')),PRIMARY KEY(project_id,function_identity));"
                "CREATE TABLE IF NOT EXISTS function_dependencies(project_id TEXT NOT NULL,function_identity TEXT NOT NULL,"
                "input_fingerprint TEXT NOT NULL,entity_kind TEXT NOT NULL,entity_id TEXT NOT NULL,facet TEXT NOT NULL,"
                "relation TEXT NOT NULL,site_identity TEXT NOT NULL DEFAULT '',PRIMARY KEY(project_id,function_identity,"
                "entity_kind,entity_id,facet,relation,site_identity));"
                "CREATE TABLE IF NOT EXISTS source_file_state(project_id TEXT NOT NULL,"
                "source_id TEXT NOT NULL,relative_path TEXT NOT NULL,generation INTEGER NOT NULL,project_revision INTEGER NOT NULL,"
                "content_digest TEXT NOT NULL,dependency_coverage TEXT NOT NULL CHECK(dependency_coverage IN "
                "('complete','partial','unknown')),publication_state TEXT NOT NULL CHECK(publication_state IN "
                "('pending','current')),updated_at_ms INTEGER NOT NULL,artifact_metadata_json TEXT NOT NULL DEFAULT '{}',"
                "artifact_owner_id TEXT NOT NULL DEFAULT '',artifact_part_index INTEGER NOT NULL DEFAULT 0 "
                "CHECK(artifact_part_index>=0),"
                "PRIMARY KEY(project_id,source_id));"
                "CREATE TABLE IF NOT EXISTS source_file_maps(project_id TEXT NOT NULL,source_id TEXT NOT NULL,"
                "generation INTEGER NOT NULL,entry_count INTEGER NOT NULL CHECK(entry_count BETWEEN 1 AND 250000),"
                "payload TEXT NOT NULL,PRIMARY KEY(project_id,source_id,generation),"
                "FOREIGN KEY(project_id,source_id) REFERENCES source_file_state(project_id,source_id) ON DELETE CASCADE);"
                "CREATE TABLE IF NOT EXISTS source_file_map_entry_offsets(project_id TEXT NOT NULL,source_id TEXT NOT NULL,"
                "generation INTEGER NOT NULL,entry_ordinal INTEGER NOT NULL CHECK(entry_ordinal>=0),"
                "payload_offset INTEGER NOT NULL CHECK(payload_offset>=0),payload_length INTEGER NOT NULL CHECK(payload_length>0),"
                "entity_kind INTEGER NOT NULL CHECK(entity_kind BETWEEN 0 AND 8),"
                "range_role INTEGER NOT NULL DEFAULT 0 CHECK(range_role BETWEEN 0 AND 7),"
                "entity_id TEXT NOT NULL,owner_id TEXT NOT NULL,"
                "start_line INTEGER NOT NULL CHECK(start_line>=0),start_column INTEGER NOT NULL CHECK(start_column>=0),"
                "end_line INTEGER NOT NULL CHECK(end_line>=start_line),end_column INTEGER NOT NULL CHECK(end_column>=0),"
                "has_edit_target INTEGER NOT NULL CHECK(has_edit_target IN (0,1)),"
                "PRIMARY KEY(project_id,source_id,generation,entry_ordinal),"
                "FOREIGN KEY(project_id,source_id,generation) REFERENCES source_file_maps(project_id,source_id,generation) "
                "ON DELETE CASCADE);"
                "CREATE INDEX IF NOT EXISTS source_file_map_cursor_by_start ON source_file_map_entry_offsets("
                "project_id,source_id,generation,start_line,start_column,end_line,end_column,has_edit_target,entry_ordinal);"
                "CREATE INDEX IF NOT EXISTS source_file_map_cursor_by_end ON source_file_map_entry_offsets("
                "project_id,source_id,generation,end_line,end_column,start_line,start_column,has_edit_target,entry_ordinal);"
                "CREATE INDEX IF NOT EXISTS source_file_map_entry_by_identity ON source_file_map_entry_offsets("
                "project_id,source_id,generation,entity_kind,entity_id,entry_ordinal);"
                "CREATE INDEX IF NOT EXISTS source_file_map_entry_by_owner ON source_file_map_entry_offsets("
                "project_id,source_id,generation,owner_id,entity_kind,entry_ordinal);"
                "CREATE INDEX IF NOT EXISTS source_file_map_line_owner_by_start ON source_file_map_entry_offsets("
                "project_id,source_id,generation,start_line,entry_ordinal) WHERE entity_kind=0 AND range_role=1;"
                "CREATE TABLE IF NOT EXISTS source_file_function_linkages(project_id TEXT NOT NULL,source_id TEXT NOT NULL,"
                "generation INTEGER NOT NULL,function_id TEXT NOT NULL,qualified_name TEXT NOT NULL,link_name TEXT NOT NULL,"
                "c_linkage INTEGER NOT NULL CHECK(c_linkage IN (0,1)),diagnostic TEXT NOT NULL,"
                "PRIMARY KEY(project_id,source_id,function_id));"
                "CREATE INDEX IF NOT EXISTS source_file_function_linkages_generation ON source_file_function_linkages("
                "project_id,source_id,generation,function_id);"
                "CREATE INDEX IF NOT EXISTS source_file_function_linkages_by_function ON source_file_function_linkages("
                "project_id,function_id,source_id,generation);"
                "CREATE TABLE IF NOT EXISTS source_file_global_linkages(project_id TEXT NOT NULL,source_id TEXT NOT NULL,"
                "generation INTEGER NOT NULL,global_id TEXT NOT NULL,qualified_name TEXT NOT NULL,link_name TEXT NOT NULL,"
                "diagnostic TEXT NOT NULL,PRIMARY KEY(project_id,source_id,global_id));"
                "CREATE INDEX IF NOT EXISTS source_file_global_linkages_generation ON source_file_global_linkages("
                "project_id,source_id,generation,global_id);"
                "CREATE INDEX IF NOT EXISTS source_file_global_linkages_by_global ON source_file_global_linkages("
                "project_id,global_id,source_id,generation);"
                "CREATE INDEX IF NOT EXISTS source_file_state_recovery ON source_file_state(project_id,publication_state,"
                "source_id);"
                "CREATE INDEX IF NOT EXISTS source_file_state_path_lookup ON source_file_state(project_id,relative_path,"
                "source_id);"
                "CREATE INDEX IF NOT EXISTS source_file_state_project_revision ON source_file_state(project_id,"
                "project_revision DESC);"
                "CREATE INDEX IF NOT EXISTS source_file_state_generation ON source_file_state(project_id,generation DESC);"
                "CREATE TABLE IF NOT EXISTS source_file_dependencies(project_id TEXT NOT NULL,source_id TEXT NOT NULL,"
                "edge_kind TEXT NOT NULL CHECK(edge_kind IN ('entity','included_file')),"
                "entity_kind TEXT NOT NULL,entity_id TEXT NOT NULL,facet TEXT NOT NULL,"
                "target_source_id TEXT NOT NULL,PRIMARY KEY(project_id,source_id,edge_kind,entity_kind,"
                "entity_id,facet,target_source_id));"
                "CREATE INDEX IF NOT EXISTS source_file_dependencies_entity_reverse ON source_file_dependencies(project_id,"
                "edge_kind,entity_kind,entity_id,facet,source_id);"
                "CREATE INDEX IF NOT EXISTS source_file_dependencies_entity_reverse_page ON source_file_dependencies(project_id,"
                "entity_kind,entity_id,source_id,facet) WHERE edge_kind='entity';"
                "CREATE INDEX IF NOT EXISTS source_file_dependencies_include_reverse ON source_file_dependencies(project_id,"
                "edge_kind,target_source_id,source_id);"
                "CREATE INDEX IF NOT EXISTS source_file_dependencies_forward ON source_file_dependencies(project_id,"
                "source_id,edge_kind,entity_kind,entity_id,facet,target_source_id);"
                "CREATE TABLE IF NOT EXISTS source_file_index_summary(project_id TEXT PRIMARY KEY,pending_files INTEGER NOT NULL "
                "DEFAULT 0 CHECK(pending_files>=0),incomplete_files INTEGER NOT NULL DEFAULT 0 "
                "CHECK(incomplete_files>=0));"
                "CREATE INDEX IF NOT EXISTS function_dependencies_reverse ON function_dependencies(project_id,entity_kind,"
                "entity_id,facet,function_identity);"
                "CREATE INDEX IF NOT EXISTS function_dependencies_forward ON function_dependencies(project_id,"
                "function_identity,entity_kind,entity_id);"
                "CREATE TABLE IF NOT EXISTS dependency_access_sites(project_id TEXT NOT NULL,function_identity TEXT NOT NULL,"
                "site_identity TEXT NOT NULL,root_identity TEXT NOT NULL,resolved_leaf_type_identity TEXT NOT NULL,"
                "source_ordinal INTEGER NOT NULL,PRIMARY KEY(project_id,function_identity,site_identity));"
                "CREATE TABLE IF NOT EXISTS dependency_path_segments(project_id TEXT NOT NULL,function_identity TEXT NOT NULL,"
                "site_identity TEXT NOT NULL,ordinal INTEGER NOT NULL,segment_kind TEXT NOT NULL,field_identity TEXT NOT NULL,"
                "array_index TEXT NOT NULL,resolved_type_identity TEXT NOT NULL,PRIMARY KEY(project_id,function_identity,"
                "site_identity,ordinal),FOREIGN KEY(project_id,function_identity,site_identity) REFERENCES "
                "dependency_access_sites(project_id,function_identity,site_identity) ON DELETE CASCADE);"
                "CREATE INDEX IF NOT EXISTS dependency_path_fields ON dependency_path_segments(project_id,field_identity,"
                "function_identity,site_identity);"
                "CREATE TABLE IF NOT EXISTS dependency_project_coverage(singleton INTEGER PRIMARY KEY CHECK(singleton=1),"
                "indexed_revision INTEGER NOT NULL,total_functions INTEGER NOT NULL,complete_functions INTEGER NOT NULL,"
                "status TEXT NOT NULL CHECK(status IN ('complete','partial','unknown')),updated_at_ms INTEGER NOT NULL,"
                "artifact_ready_functions INTEGER NOT NULL DEFAULT 0 CHECK(artifact_ready_functions>=0));"
                "CREATE TABLE IF NOT EXISTS dependency_backfill_functions(project_id TEXT NOT NULL,function_identity TEXT "
                "NOT NULL,input_fingerprint TEXT NOT NULL,status TEXT NOT NULL CHECK(status IN "
                "('pending','complete','partial','unknown','removed','no_code')),updated_at_ms INTEGER NOT NULL,"
                "last_seen_project_revision INTEGER NOT NULL DEFAULT 0,"
                "artifact_fingerprint TEXT NOT NULL DEFAULT '',"
                "PRIMARY KEY(project_id,function_identity));"
                "CREATE INDEX IF NOT EXISTS dependency_backfill_uncovered ON dependency_backfill_functions(project_id,"
                "status,function_identity);"
                "CREATE TABLE IF NOT EXISTS dependency_backfill_state(project_id TEXT PRIMARY KEY,extractor_version "
                "INTEGER NOT NULL,project_revision INTEGER NOT NULL,cursor_last_modified_at INTEGER,"
                "cursor_function_identity TEXT NOT NULL,total_functions INTEGER NOT NULL,"
                "automatic_admission_count INTEGER NOT NULL DEFAULT 0 CHECK(automatic_admission_count>=0),"
                "enumeration_complete INTEGER "
                "NOT NULL CHECK(enumeration_complete IN (0,1)),registry_initialized INTEGER NOT NULL DEFAULT 0 "
                "CHECK(registry_initialized IN (0,1)),lease_owner TEXT NOT NULL,lease_expires_at_ms INTEGER "
                "NOT NULL,updated_at_ms INTEGER NOT NULL);"
                "CREATE TABLE IF NOT EXISTS dependency_global_symbol_migration(project_id TEXT PRIMARY KEY,"
                "cursor_function_identity TEXT NOT NULL,complete INTEGER NOT NULL CHECK(complete IN (0,1)),"
                "updated_at_ms INTEGER NOT NULL);"
                "CREATE TABLE IF NOT EXISTS source_refresh_worklist(project_id TEXT NOT NULL,task_id INTEGER NOT NULL,"
                "run_id INTEGER NOT NULL,item_kind TEXT NOT NULL CHECK(item_kind IN ('function','source_file')) ,"
                "function_identity TEXT NOT NULL DEFAULT '',source_id TEXT NOT NULL DEFAULT '',"
                "PRIMARY KEY(project_id,task_id,run_id,item_kind,function_identity,source_id));"
                "CREATE INDEX IF NOT EXISTS source_refresh_worklist_page ON source_refresh_worklist(project_id,task_id,run_id,"
                "item_kind,source_id,function_identity);");
            !schema)
            return std::unexpected(schema.error());
        const auto recorded = connection_->execute_cached(
            "INSERT INTO runtime_schema_versions(component,version) VALUES('dependency_index',20) "
            "ON CONFLICT(component) DO NOTHING;");
        if (!recorded)
            return std::unexpected(recorded.error());
        if (const auto coverage = ensure_source_coverage_support(); !coverage)
            return std::unexpected(coverage.error());
        return ensure_source_index_support();
    }

    /// Creates trigger-maintained source impact totals without scanning persisted file rows.
    [[nodiscard]] core::Result<void> ensure_source_index_support() {
        auto transaction = begin_transaction();
        if (!transaction)
            return std::unexpected(transaction.error());
        if (const auto summary = connection_->execute_cached(
                "INSERT OR IGNORE INTO source_file_index_summary(project_id,pending_files,incomplete_files) VALUES(?,0,0);",
                std::array<std::string, 1>{project_id_}); !summary)
            return std::unexpected(summary.error());
        if (const auto support = connection_->execute(
                "CREATE TRIGGER IF NOT EXISTS source_file_index_summary_insert AFTER INSERT ON source_file_state BEGIN "
                "UPDATE source_file_index_summary SET pending_files=pending_files+CASE WHEN NEW.publication_state='pending' "
                "THEN 1 ELSE 0 END,incomplete_files=incomplete_files+CASE WHEN NEW.dependency_coverage<>'complete' "
                "THEN 1 ELSE 0 END WHERE project_id=NEW.project_id; END;"
                "CREATE TRIGGER IF NOT EXISTS source_file_index_summary_update AFTER UPDATE ON source_file_state BEGIN "
                "UPDATE source_file_index_summary SET pending_files=MAX(0,pending_files+"
                "CASE WHEN NEW.publication_state='pending' THEN 1 ELSE 0 END-"
                "CASE WHEN OLD.publication_state='pending' THEN 1 ELSE 0 END),incomplete_files=MAX(0,incomplete_files+"
                "CASE WHEN NEW.dependency_coverage<>'complete' THEN 1 ELSE 0 END-"
                "CASE WHEN OLD.dependency_coverage<>'complete' THEN 1 ELSE 0 END) WHERE project_id=NEW.project_id; END;"
                "CREATE TRIGGER IF NOT EXISTS source_file_index_summary_delete AFTER DELETE ON source_file_state BEGIN "
                "UPDATE source_file_index_summary SET pending_files=MAX(0,pending_files-"
                "CASE WHEN OLD.publication_state='pending' THEN 1 ELSE 0 END),incomplete_files=MAX(0,incomplete_files-"
                "CASE WHEN OLD.dependency_coverage<>'complete' THEN 1 ELSE 0 END) WHERE project_id=OLD.project_id; END;");
            !support)
            return std::unexpected(support.error());
        const auto summary_version = connection_->query_text_rows(
            "SELECT version FROM runtime_schema_versions WHERE component='source_file_index_summary';");
        if (!summary_version)
            return std::unexpected(summary_version.error());
        if (summary_version->size() > 1U ||
            (!summary_version->empty() && summary_version->front().size() != 1U))
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "Source-file index summary version is malformed"));
        if (summary_version->empty()) {
            const auto existing_files = connection_->query_text_rows(
                "SELECT source_id FROM source_file_state WHERE project_id=? LIMIT 1;",
                std::array<std::string, 1>{project_id_});
            if (!existing_files)
                return std::unexpected(existing_files.error());
            if (!existing_files->empty())
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::projection_failure,
                    "Source-file index summary is missing for a populated project; recreate this development project"));
            if (const auto recorded = connection_->execute_cached(
                "INSERT INTO runtime_schema_versions(component,version) VALUES('source_file_index_summary',3); ");
                !recorded)
                return std::unexpected(recorded.error());
        } else {
            const auto stored = dependency_index_detail::parse_u64(summary_version->front().front(),
                                                                    "source-file index summary version");
            if (!stored || *stored != 3U)
                return std::unexpected(stored ? core::Error::make(
                                                   core::DiagnosticCode::projection_failure,
                                                   "Runtime source-file index schema is not supported; recreate this development project")
                                             : stored.error());
        }
        if (const auto indexed = connection_->execute(
                "CREATE INDEX IF NOT EXISTS source_file_state_artifact_owner_parts ON source_file_state(project_id,"
                "artifact_owner_id,artifact_part_index,source_id) WHERE artifact_owner_id<>'';");
            !indexed)
            return std::unexpected(indexed.error());
        if (const auto committed = transaction->commit(); !committed)
            return std::unexpected(committed.error());
        return {};
    }

    /// Installs narrow indexes and trigger-maintained artifact coverage without scanning current project rows.
    [[nodiscard]] core::Result<void> ensure_source_coverage_support() {
        if (const auto support = connection_->execute(
                "DROP TRIGGER IF EXISTS dependency_source_coverage_insert;"
                "DROP TRIGGER IF EXISTS dependency_source_coverage_update;"
                "DROP TRIGGER IF EXISTS dependency_source_coverage_delete;"
                "DROP TRIGGER IF EXISTS dependency_backfill_total_insert;"
                "DROP TRIGGER IF EXISTS dependency_backfill_total_update;"
                "DROP TRIGGER IF EXISTS dependency_backfill_total_delete;"
                "DROP TRIGGER IF EXISTS dependency_project_coverage_function_insert;"
                "DROP TRIGGER IF EXISTS dependency_project_coverage_function_update;"
                "DROP TRIGGER IF EXISTS dependency_project_coverage_function_delete;"
                "DROP TRIGGER IF EXISTS dependency_artifact_coverage_insert;"
                "DROP TRIGGER IF EXISTS dependency_artifact_coverage_update;"
                "DROP TRIGGER IF EXISTS dependency_artifact_coverage_delete;"
                "CREATE TRIGGER IF NOT EXISTS dependency_backfill_total_v2_insert "
                "AFTER INSERT ON dependency_backfill_functions WHEN NEW.status<>'removed' BEGIN "
                "UPDATE dependency_backfill_state SET total_functions=total_functions+1 "
                "WHERE project_id=NEW.project_id AND enumeration_complete=1; "
                "UPDATE dependency_project_coverage SET total_functions=total_functions+1,"
                "complete_functions=complete_functions+CASE WHEN NEW.status IN ('complete','no_code') THEN 1 ELSE 0 END,"
                "status=CASE WHEN total_functions+1=complete_functions+"
                "CASE WHEN NEW.status IN ('complete','no_code') THEN 1 ELSE 0 END THEN 'complete' "
                "WHEN complete_functions+CASE WHEN NEW.status IN ('complete','no_code') THEN 1 ELSE 0 END=0 "
                "THEN 'unknown' ELSE 'partial' END,updated_at_ms=NEW.updated_at_ms WHERE singleton=1 "
                "AND indexed_revision=(SELECT project_revision FROM dependency_backfill_state WHERE "
                "project_id=NEW.project_id AND enumeration_complete=1) "
                "AND total_functions+1=(SELECT total_functions FROM dependency_backfill_state WHERE "
                "project_id=NEW.project_id AND enumeration_complete=1); END;"
                "CREATE TRIGGER IF NOT EXISTS dependency_backfill_total_v2_update "
                "AFTER UPDATE OF status ON dependency_backfill_functions BEGIN "
                "UPDATE dependency_backfill_state SET total_functions=MAX(0,total_functions+"
                "CASE WHEN NEW.status<>'removed' THEN 1 ELSE 0 END-"
                "CASE WHEN OLD.status<>'removed' THEN 1 ELSE 0 END) "
                "WHERE project_id=NEW.project_id AND enumeration_complete=1; "
                "UPDATE dependency_project_coverage SET total_functions=MAX(0,total_functions+"
                "CASE WHEN NEW.status<>'removed' THEN 1 ELSE 0 END-CASE WHEN OLD.status<>'removed' THEN 1 ELSE 0 END),"
                "complete_functions=MAX(0,complete_functions+"
                "CASE WHEN NEW.status IN ('complete','no_code') THEN 1 ELSE 0 END-"
                "CASE WHEN OLD.status IN ('complete','no_code') THEN 1 ELSE 0 END),"
                "status=CASE WHEN total_functions+CASE WHEN NEW.status<>'removed' THEN 1 ELSE 0 END-"
                "CASE WHEN OLD.status<>'removed' THEN 1 ELSE 0 END>0 AND total_functions+"
                "CASE WHEN NEW.status<>'removed' THEN 1 ELSE 0 END-CASE WHEN OLD.status<>'removed' THEN 1 ELSE 0 END="
                "complete_functions+CASE WHEN NEW.status IN ('complete','no_code') THEN 1 ELSE 0 END-"
                "CASE WHEN OLD.status IN ('complete','no_code') THEN 1 ELSE 0 END THEN 'complete' "
                "WHEN complete_functions+CASE WHEN NEW.status IN ('complete','no_code') THEN 1 ELSE 0 END-"
                "CASE WHEN OLD.status IN ('complete','no_code') THEN 1 ELSE 0 END=0 THEN 'unknown' ELSE 'partial' END,"
                "updated_at_ms=NEW.updated_at_ms WHERE singleton=1 "
                "AND indexed_revision=(SELECT project_revision FROM dependency_backfill_state WHERE "
                "project_id=NEW.project_id AND enumeration_complete=1) "
                "AND total_functions+CASE WHEN NEW.status<>'removed' THEN 1 ELSE 0 END-"
                "CASE WHEN OLD.status<>'removed' THEN 1 ELSE 0 END=(SELECT total_functions FROM "
                "dependency_backfill_state WHERE project_id=NEW.project_id AND enumeration_complete=1); END;"
                "CREATE TRIGGER IF NOT EXISTS dependency_backfill_total_v2_delete "
                "AFTER DELETE ON dependency_backfill_functions WHEN OLD.status<>'removed' BEGIN "
                "UPDATE dependency_backfill_state SET total_functions=MAX(0,total_functions-1) "
                "WHERE project_id=OLD.project_id AND enumeration_complete=1; "
                "UPDATE dependency_project_coverage SET total_functions=MAX(0,total_functions-1),"
                "complete_functions=MAX(0,complete_functions-CASE WHEN OLD.status IN ('complete','no_code') THEN 1 ELSE 0 END),"
                "status=CASE WHEN total_functions-1>0 AND total_functions-1="
                "complete_functions-CASE WHEN OLD.status IN ('complete','no_code') THEN 1 ELSE 0 END THEN 'complete' "
                "WHEN complete_functions-CASE WHEN OLD.status IN ('complete','no_code') THEN 1 ELSE 0 END=0 "
                "THEN 'unknown' ELSE 'partial' END,updated_at_ms=OLD.updated_at_ms WHERE singleton=1 "
                "AND indexed_revision=(SELECT project_revision FROM dependency_backfill_state WHERE "
                "project_id=OLD.project_id AND enumeration_complete=1) AND total_functions-1="
                "(SELECT total_functions FROM dependency_backfill_state WHERE project_id=OLD.project_id "
                "AND enumeration_complete=1); END;"
                "DROP INDEX IF EXISTS dependency_backfill_source_pending;"
                "DROP INDEX IF EXISTS dependency_backfill_source_ready;"
                "CREATE INDEX IF NOT EXISTS dependency_backfill_artifact_pending "
                "ON dependency_backfill_functions(project_id,function_identity,input_fingerprint) "
                "WHERE status NOT IN ('no_code','removed') AND "
                "(artifact_fingerprint='' OR artifact_fingerprint<>input_fingerprint);"
                "CREATE INDEX IF NOT EXISTS dependency_backfill_artifact_ready "
                "ON dependency_backfill_functions(project_id,function_identity) "
                "WHERE status='no_code' OR (artifact_fingerprint<>'' AND artifact_fingerprint=input_fingerprint);"
                "CREATE TRIGGER IF NOT EXISTS dependency_artifact_coverage_v2_insert "
                "AFTER INSERT ON dependency_backfill_functions BEGIN "
                "UPDATE dependency_project_coverage SET artifact_ready_functions=artifact_ready_functions+CASE "
                "WHEN NEW.status<>'removed' AND (NEW.status='no_code' OR "
                "(NEW.artifact_fingerprint<>'' AND NEW.artifact_fingerprint=NEW.input_fingerprint)) THEN 1 ELSE 0 END "
                "WHERE singleton=1 AND ((NOT EXISTS(SELECT 1 FROM dependency_backfill_state "
                "WHERE project_id=NEW.project_id) AND total_functions>0) OR (indexed_revision=(SELECT project_revision FROM "
                "dependency_backfill_state WHERE project_id=NEW.project_id AND enumeration_complete=1) "
                "AND total_functions=(SELECT total_functions FROM dependency_backfill_state WHERE "
                "project_id=NEW.project_id AND enumeration_complete=1))); END;"
                "CREATE TRIGGER IF NOT EXISTS dependency_artifact_coverage_v2_update "
                "AFTER UPDATE ON dependency_backfill_functions BEGIN "
                "UPDATE dependency_project_coverage SET artifact_ready_functions=MAX(0,artifact_ready_functions+"
                "CASE WHEN NEW.status<>'removed' AND (NEW.status='no_code' OR "
                "(NEW.artifact_fingerprint<>'' AND NEW.artifact_fingerprint=NEW.input_fingerprint)) THEN 1 ELSE 0 END-"
                "CASE WHEN OLD.status<>'removed' AND (OLD.status='no_code' OR "
                "(OLD.artifact_fingerprint<>'' AND OLD.artifact_fingerprint=OLD.input_fingerprint)) THEN 1 ELSE 0 END) "
                "WHERE singleton=1 AND ((NOT EXISTS(SELECT 1 FROM dependency_backfill_state "
                "WHERE project_id=NEW.project_id) AND total_functions>0) OR (indexed_revision=(SELECT project_revision FROM "
                "dependency_backfill_state WHERE project_id=NEW.project_id AND enumeration_complete=1) "
                "AND total_functions=(SELECT total_functions FROM dependency_backfill_state WHERE "
                "project_id=NEW.project_id AND enumeration_complete=1))); END;"
                "CREATE TRIGGER IF NOT EXISTS dependency_artifact_coverage_v2_delete "
                "AFTER DELETE ON dependency_backfill_functions BEGIN "
                "UPDATE dependency_project_coverage SET artifact_ready_functions=MAX(0,artifact_ready_functions-CASE "
                "WHEN OLD.status<>'removed' AND (OLD.status='no_code' OR "
                "(OLD.artifact_fingerprint<>'' AND OLD.artifact_fingerprint=OLD.input_fingerprint)) THEN 1 ELSE 0 END) "
                "WHERE singleton=1 AND ((NOT EXISTS(SELECT 1 FROM dependency_backfill_state "
                "WHERE project_id=OLD.project_id) AND total_functions>0) OR (indexed_revision=(SELECT project_revision FROM "
                "dependency_backfill_state WHERE project_id=OLD.project_id AND enumeration_complete=1) "
                "AND total_functions=(SELECT total_functions FROM dependency_backfill_state WHERE "
                "project_id=OLD.project_id AND enumeration_complete=1))); END;"); !support)
            return std::unexpected(support.error());
        return {};
    }

    /// Begins one serialized SQLite writer transaction for artifact and dependency replacement.
    /// @return Transaction guard or a sidecar begin error.
    [[nodiscard]] core::Result<dependency_index_detail::Transaction> begin_transaction() {
        if (const auto begun = connection_->execute("BEGIN IMMEDIATE;"); !begun)
            return std::unexpected(begun.error());
        return dependency_index_detail::Transaction{connection_};
    }

    /// Reads the newest execution generation for one function through the task-run identity index.
    [[nodiscard]] core::Result<std::uint64_t> latest_function_run_locked(std::string_view function_identity) const {
        const auto rows = connection_->query_text_rows(
            "SELECT COALESCE(MAX(run_id),0) FROM runtime_task_runs WHERE function_identity=?;",
            std::array<std::string, 1>{std::string(function_identity)});
        if (!rows || rows->size() != 1U || rows->front().size() != 1U)
            return std::unexpected(rows ? core::Error::make(core::DiagnosticCode::projection_failure,
                                                             "Latest function run query returned an invalid row")
                                        : rows.error());
        return dependency_index_detail::parse_u64(rows->front().front(), "latest function run identity");
    }

    /// Closes one stale lease without overwriting a newer run already queued on the same stable task row.
    [[nodiscard]] core::Result<void> terminalize_stale_run_locked(std::uint64_t task_id, std::uint64_t run_id,
                                                                  std::string_view lease_owner,
                                                                  std::string_view now) {
        const auto task = connection_->execute_cached(
            "UPDATE runtime_tasks SET status=CASE WHEN current_run_id=? THEN 'superseded' ELSE 'pending' END,"
            "active_run_id=0,lease_owner=NULL,lease_expires_at_ms=NULL,retry_at_ms=NULL,completed_at_ms=?,"
            "updated_at_ms=?,result_key='superseded',pause_requested=0 WHERE task_id=? AND status='running' "
            "AND active_run_id=? AND lease_owner=?;",
            std::array<std::string, 6>{std::to_string(run_id), std::string(now), std::string(now),
                                       std::to_string(task_id), std::to_string(run_id), std::string(lease_owner)});
        if (!task)
            return std::unexpected(task.error());
        if (*task != 1U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                     "Stale decompilation run lost its active lease"));
        const auto run = connection_->execute_cached(
            "UPDATE runtime_task_runs SET status='superseded',result_key='superseded',completed_at_ms=?,"
            "updated_at_ms=? WHERE run_id=? AND status IN ('pending','running','retry_wait','paused');",
            std::array<std::string, 3>{std::string(now), std::string(now), std::to_string(run_id)});
        if (!run)
            return std::unexpected(run.error());
        return {};
    }

    /// Validates stable identities and ensures every access path is stored in complete expression order.
    /// @param snapshot Candidate dependency set to publish with its artifact.
    /// @return Success when the snapshot can be represented without ambiguous or dangling access sites.
    [[nodiscard]] static core::Result<void> validate_dependencies(const FunctionDependencySnapshot& snapshot) {
        if (snapshot.function_identity.empty() || snapshot.input_fingerprint.empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Dependency snapshots require function and input identities"));
        if (snapshot.project_revision > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Dependency revision exceeds SQLite's supported range"));
        std::unordered_map<std::string, DependencyAccessSite> sites;
        for (const auto& dependency : snapshot.dependencies) {
            if (dependency.key.entity_id.empty() || dependency.relation.empty())
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Dependency edges require a stable entity and relation"));
            if (!dependency.access_site)
                continue;
            const auto& site = *dependency.access_site;
            if (site.site_identity.empty())
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Access-site identities must be nonempty"));
            if (const auto [iterator, inserted] = sites.emplace(site.site_identity, site);
                !inserted && iterator->second != site)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::invalid_argument,
                    "A shared access-site identity cannot describe different ordered field paths"));
            for (const auto& segment : site.path) {
                if (segment.kind == AccessPathSegmentKind::field && segment.field_identity.empty())
                    return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                             "Every field path segment requires its stable field ID"));
                if (segment.kind != AccessPathSegmentKind::field && !segment.field_identity.empty())
                    return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                             "Only field path segments may carry a field identity"));
            }
        }
        return {};
    }

    /// Removes the prior access paths, dependency edges, and coverage marker for one function in the active transaction.
    /// @param function_identity Function whose old generation is being superseded.
    /// @return Success or the first SQLite deletion error.
    [[nodiscard]] core::Result<void> delete_function_rows(std::string_view function_identity) {
        const auto function = std::string(function_identity);
        for (const auto table : {"dependency_path_segments", "dependency_access_sites", "function_dependencies",
                                 "dependency_coverage"}) {
            const auto deleted = connection_->execute_cached(
                "DELETE FROM " + std::string(table) + " WHERE project_id=? AND function_identity=?;",
                std::array<std::string, 2>{project_id_, function});
            if (!deleted)
                return std::unexpected(deleted.error());
        }
        return {};
    }

    /// Inserts edges and normalized ordered path segments for a new complete or explicitly incomplete snapshot.
    /// @param snapshot Validated function dependency set belonging to the artifact being published.
    /// @return Success or an insertion error that causes the caller's transaction to roll back.
    [[nodiscard]] core::Result<void> insert_dependency_rows(const FunctionDependencySnapshot& snapshot) {
        const auto coverage = connection_->execute_cached(
            "INSERT INTO dependency_coverage(project_id,function_identity,input_fingerprint,project_revision,coverage) "
            "VALUES(?,?,?,?,?);",
            std::array<std::string, 5>{project_id_, snapshot.function_identity, snapshot.input_fingerprint,
                                       std::to_string(snapshot.project_revision),
                                       std::string(dependency_index_detail::coverage_name(
                                           static_cast<std::uint8_t>(snapshot.coverage)))});
        if (!coverage)
            return std::unexpected(coverage.error());
        for (const auto& dependency : snapshot.dependencies) {
            const auto& site = dependency.access_site;
            const std::string site_identity = site ? site->site_identity : std::string{};
            const auto edge = connection_->execute_cached(
                "INSERT OR IGNORE INTO function_dependencies(project_id,function_identity,input_fingerprint,entity_kind,"
                "entity_id,facet,relation,site_identity) VALUES(?,?,?,?,?,?,?,?);",
                std::array<std::string, 8>{
                    project_id_, snapshot.function_identity, snapshot.input_fingerprint,
                    std::string(dependency_index_detail::entity_kind_name(
                        static_cast<std::uint8_t>(dependency.key.entity_kind))),
                    dependency.key.entity_id, dependency.key.facet, dependency.relation, site_identity});
            if (!edge)
                return std::unexpected(edge.error());
            if (!site)
                continue;
            const auto site_row = connection_->execute_cached(
                "INSERT OR IGNORE INTO dependency_access_sites(project_id,function_identity,site_identity,root_identity,"
                "resolved_leaf_type_identity,source_ordinal) VALUES(?,?,?,?,?,?);",
                std::array<std::string, 6>{project_id_, snapshot.function_identity, site->site_identity,
                                           site->root_identity, site->resolved_leaf_type_identity,
                                           std::to_string(site->source_ordinal)});
            if (!site_row)
                return std::unexpected(site_row.error());
            for (std::size_t ordinal = 0; ordinal < site->path.size(); ++ordinal) {
                const auto& segment = site->path[ordinal];
                const auto stored = connection_->execute_cached(
                    "INSERT OR IGNORE INTO dependency_path_segments(project_id,function_identity,site_identity,ordinal,"
                    "segment_kind,field_identity,array_index,resolved_type_identity) VALUES(?,?,?,?,?,?,?,?);",
                    std::array<std::string, 8>{
                        project_id_, snapshot.function_identity, site->site_identity, std::to_string(ordinal),
                        std::string(dependency_index_detail::path_segment_name(
                            static_cast<std::uint8_t>(segment.kind))),
                        segment.field_identity, segment.array_index, segment.resolved_type_identity});
                if (!stored)
                    return std::unexpected(stored.error());
            }
        }
        return {};
    }

    /// Reads the singleton coverage row and checks that the complete count does not exceed the function total.
    /// @return Compact coverage totals, or a storage/shape diagnostic.
    [[nodiscard]] core::Result<DependencyCoverageSummary> read_coverage_locked() const {
        const auto rows = connection_->query_text_rows(
            "SELECT indexed_revision,total_functions,complete_functions,status,artifact_ready_functions "
            "FROM dependency_project_coverage "
            "WHERE singleton=1;");
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->empty())
            return DependencyCoverageSummary{};
        if (rows->front().size() != 5U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "Dependency coverage row has an invalid shape"));
        const auto revision = dependency_index_detail::parse_u64(rows->front()[0], "coverage revision");
        const auto total = dependency_index_detail::parse_u64(rows->front()[1], "total function count");
        const auto complete = dependency_index_detail::parse_u64(rows->front()[2], "complete function count");
        const auto artifact_ready = dependency_index_detail::parse_u64(rows->front()[4], "artifact-ready function count");
        if (!revision || !total || !complete || !artifact_ready)
            return std::unexpected(!revision ? revision.error() : !total ? total.error()
                                                : !complete ? complete.error() : artifact_ready.error());
        if (*complete > *total || *artifact_ready > *total) {
            const auto error = core::Error::make(core::DiagnosticCode::projection_failure,
                                                 "Dependency or artifact coverage exceeds the current "
                                                 "function count (total=" + std::to_string(*total) +
                                                 ", complete=" + std::to_string(*complete) +
                                                 ", artifact_ready=" + std::to_string(*artifact_ready) + ")");
            telemetry::Span span{"dependency_index.coverage.invariant_violation", telemetry::current_operation_id(),
                                 telemetry::SpanKind::internal, "dependency_index"};
            span.attribute("recode.project.id", project_id_);
            span.attribute("recode.dependency_coverage.total_functions", static_cast<std::int64_t>(*total));
            span.attribute("recode.dependency_coverage.complete_functions", static_cast<std::int64_t>(*complete));
            span.attribute("recode.dependency_coverage.artifact_ready_functions",
                           static_cast<std::int64_t>(*artifact_ready));
            span.fail(error, "validate_coverage_counters");
            telemetry::log(telemetry::Severity::error, "dependency_index",
                           "Dependency coverage counters exceed their registered function total",
                           std::array{telemetry::Field{"recode.project.id", project_id_},
                                      telemetry::Field{"recode.dependency_coverage.total_functions",
                                                       static_cast<std::int64_t>(*total)},
                                      telemetry::Field{"recode.dependency_coverage.complete_functions",
                                                       static_cast<std::int64_t>(*complete)},
                                      telemetry::Field{"recode.dependency_coverage.artifact_ready_functions",
                                                       static_cast<std::int64_t>(*artifact_ready)}});
            return std::unexpected(error);
        }
        return DependencyCoverageSummary{*revision, *total, *complete, *total - *complete, *artifact_ready,
                                         rows->front()[3] == "complete" && *total == *complete};
    }

    /// Returns a nonnegative Unix-millisecond timestamp for artifact update metadata.
    /// @return Current wall-clock milliseconds since the Unix epoch, or zero for a pre-epoch clock.
    [[nodiscard]] static std::int64_t now_milliseconds() noexcept {
        const auto elapsed = std::chrono::system_clock::now().time_since_epoch();
        return std::max<std::int64_t>(0, std::chrono::duration_cast<std::chrono::milliseconds>(elapsed).count());
    }

    /// Serializes multi-statement publication and reads on the shared SQLite connection.
    mutable std::mutex mutex_;
    /// Protects the bounded recent-callee cache independently from SQLite reads and publications.
    mutable std::mutex source_callee_cache_mutex_;
    /// Recent exact source-callee snapshots; capped at 512 functions and an estimated 16 MiB.
    mutable std::unordered_map<std::string, DirectSourceCalleeCacheEntry> source_callee_cache_;
    /// Least-recently-used order for the bounded source-callee snapshot cache.
    mutable std::list<std::string> source_callee_cache_lru_;
    /// Estimated retained cache bytes used for deterministic eviction.
    mutable std::size_t source_callee_cache_bytes_{};
    /// SQLite connection for artifact envelopes and dependency relationships.
    std::shared_ptr<storage::SqliteConnection> connection_;
    /// One file-backed, mmap-disabled reader for bounded source-file/linkage lookups that must not wait behind writes.
    /// Its SQLite page cache is capped at 512 KiB; shared-memory projects use the writer connection to avoid
    /// pinning the memory access gate and blocking the projection's write transactions.
    std::shared_ptr<storage::SqliteConnection> source_read_connection_;
    /// Project namespace used to scope reverse and forward edge indexes in the sidecar.
    std::string project_id_;
};

} // namespace recode::runtime::decompilation_index
