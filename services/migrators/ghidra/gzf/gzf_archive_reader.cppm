// Module purpose: This module validates the outer Ghidra packed-item container before any heavyweight Ghidra runtime
// starts. It understands only the stable ObjectStream and ZIP envelope; semantic database decoding stays with Ghidra.
export module recode.services.migrators.ghidra.gzf.archive_reader;

import std;
import recode.core.diagnostics;

export namespace recode::services::migrators::ghidra::gzf {

namespace core = recode::core;

/// Carries the validated packed-item metadata needed to decide whether Ghidra can open the source.
struct GzfPackedItemMetadata final {
    /// Original Ghidra domain-file name stored in the Java packed-item header.
    std::string item_name;
    /// Ghidra domain content type; GZF program archives must identify `Program`.
    std::string content_type;
    /// Packed-store file type retained for diagnostics and compatibility checks.
    std::int32_t file_type{};
    /// Declared uncompressed buffer-file size from the packed-item header.
    std::uint64_t uncompressed_size_bytes{};
    /// Byte offset of the first ZIP local-file header inside the packed item.
    std::uint64_t zip_offset{};
    /// Physical size of the packed source file.
    std::uint64_t source_size_bytes{};
};

/// Applies format, structure, and resource-bound checks to one untrusted Ghidra `.gzf` packed item.
class GzfArchiveReader final {
public:
    /// Maximum ObjectStream header accepted before the packed ZIP entry.
    static constexpr std::size_t maximum_header_bytes{64U * 1024U};
    /// Maximum declared database stream size that the Ghidra subprocess may expand.
    static constexpr std::uint64_t maximum_uncompressed_bytes{16ULL * 1024ULL * 1024ULL * 1024ULL};
    /// Maximum declared expansion ratio, allowing the supplied highly sparse database while bounding amplification.
    static constexpr std::uint64_t maximum_expansion_ratio{8192U};

    /// Inspects one path and rejects missing, wrong-kind, malformed, unsupported, or over-limit GZF inputs.
    /// @param source User-selected path that must be one Ghidra packed Program file.
    /// @return Validated packed-item metadata, or a diagnostic with a practical remediation hint.
    [[nodiscard]] static core::Result<GzfPackedItemMetadata> inspect(const std::filesystem::path& source) {
        std::error_code filesystem_error;
        if (!std::filesystem::is_regular_file(source, filesystem_error) || filesystem_error)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "The selected Ghidra GZF source is not a readable regular file",
                "Choose a `.gzf` packed Program file rather than a project folder or executable."));

        auto extension = source.extension().string();
        std::ranges::transform(extension, extension.begin(), [](unsigned char value) {
            return static_cast<char>(std::tolower(value));
        });
        if (extension != ".gzf")
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "The selected file does not use the Ghidra `.gzf` extension",
                "Select a Ghidra packed Program database with the `.gzf` suffix."));

        const auto source_size = std::filesystem::file_size(source, filesystem_error);
        if (filesystem_error || source_size < 64U)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::io_failure,
                "The selected GZF file is unreadable or truncated",
                "Verify that the archive finished copying and can be read from disk."));

        std::ifstream input(source, std::ios::binary);
        if (!input)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::io_failure,
                "Unable to open the selected GZF file",
                "Check the file path and read permissions, then try again."));

        std::array<unsigned char, 4U> object_stream_header{};
        if (!read_exact(input, object_stream_header) ||
            object_stream_header != std::array<unsigned char, 4U>{0xACU, 0xEDU, 0x00U, 0x05U})
            return std::unexpected(invalid_container("The file does not contain a Java ObjectStream header"));

        auto primitive_data = read_primitive_blocks(input);
        if (!primitive_data)
            return std::unexpected(primitive_data.error());
        const auto fields = parse_header_fields(*primitive_data);
        if (!fields)
            return std::unexpected(fields.error());
        if (fields->content_type != "Program")
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::unsupported,
                "This Ghidra packed item is not a Program database",
                "Choose a `.gzf` Program archive; standalone data-type archives need a separate migrator."));
        if (fields->payload_size == 0U || fields->payload_size > maximum_uncompressed_bytes)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::unsupported,
                "The GZF database declares an unsupported uncompressed size",
                "Use a packed Program database no larger than 16 GiB or split the source project."));

        const auto zip_offset = static_cast<std::uint64_t>(input.tellg());
        const auto entry = validate_first_zip_entry(input, zip_offset, source_size);
        if (!entry)
            return std::unexpected(entry.error());
        const auto compressed_region_bytes = source_size - zip_offset - entry->payload_offset_from_zip;
        if (compressed_region_bytes == 0U ||
            fields->payload_size / compressed_region_bytes > maximum_expansion_ratio)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::unsupported,
                "The GZF database exceeds the safe packed-item expansion ratio",
                "Verify the archive with Ghidra and use a non-truncated project export."));

        return GzfPackedItemMetadata{fields->item_name, fields->content_type, fields->file_type,
                                     fields->payload_size, zip_offset, source_size};
    }

private:
    /// Holds parsed primitive fields from the Java ObjectStream's block-data section.
    struct HeaderFields final {
        /// Original domain-file name serialized by Ghidra.
        std::string item_name;
        /// Domain content type used by `GzfLoader` to select `ProgramContentHandler`.
        std::string content_type;
        /// Original packed-store file-type discriminator.
        std::int32_t file_type{};
        /// Expected uncompressed database buffer-file length.
        std::uint64_t payload_size{};
    };

    /// Describes the first local ZIP entry after the Java header.
    struct ZipEntryPrefix final {
        /// Bytes occupied by the local header, entry name, and extra fields before compressed data.
        std::uint64_t payload_offset_from_zip{};
    };

    /// Constructs a consistent malformed-container diagnostic for user-selected source validation.
    /// @param message Short reason the packed-item structure failed validation.
    /// @return A structured error that recommends reopening or re-exporting the source in Ghidra.
    [[nodiscard]] static core::Error invalid_container(std::string message) {
        return core::Error::make(core::DiagnosticCode::invalid_argument, std::move(message),
                                 "Choose a valid Ghidra `.gzf` Program archive and try again.");
    }

    /// Reads a fixed-size byte range without accepting a truncated header.
    /// @param input Binary stream positioned at the first requested byte.
    /// @param destination Buffer that receives exactly its full capacity in bytes.
    /// @return True only when every requested byte was read.
    template <std::size_t Size>
    [[nodiscard]] static bool read_exact(std::istream& input, std::array<unsigned char, Size>& destination) {
        input.read(reinterpret_cast<char*>(destination.data()), static_cast<std::streamsize>(destination.size()));
        return input.gcount() == static_cast<std::streamsize>(destination.size());
    }

    /// Decodes a big-endian unsigned integer from one checked byte span.
    /// @param bytes Source bytes with the most significant byte first.
    /// @return The decoded integer, preserving all supplied bits.
    [[nodiscard]] static std::uint64_t big_endian(std::span<const unsigned char> bytes) noexcept {
        std::uint64_t value{};
        for (const auto byte : bytes)
            value = (value << 8U) | byte;
        return value;
    }

    /// Converts a Unicode scalar into UTF-8 for names encoded with Java's modified UTF-8 framing.
    /// @param code_point Decoded Unicode scalar value, including supplementary characters after surrogate pairing.
    /// @param output Destination string that owns the resulting UTF-8 bytes.
    static void append_utf8(std::uint32_t code_point, std::string& output) {
        if (code_point <= 0x7FU) {
            output.push_back(static_cast<char>(code_point));
        } else if (code_point <= 0x7FFU) {
            output.push_back(static_cast<char>(0xC0U | (code_point >> 6U)));
            output.push_back(static_cast<char>(0x80U | (code_point & 0x3FU)));
        } else if (code_point <= 0xFFFFU) {
            output.push_back(static_cast<char>(0xE0U | (code_point >> 12U)));
            output.push_back(static_cast<char>(0x80U | ((code_point >> 6U) & 0x3FU)));
            output.push_back(static_cast<char>(0x80U | (code_point & 0x3FU)));
        } else {
            output.push_back(static_cast<char>(0xF0U | (code_point >> 18U)));
            output.push_back(static_cast<char>(0x80U | ((code_point >> 12U) & 0x3FU)));
            output.push_back(static_cast<char>(0x80U | ((code_point >> 6U) & 0x3FU)));
            output.push_back(static_cast<char>(0x80U | (code_point & 0x3FU)));
        }
    }

    /// Decodes one Java `DataOutput.writeUTF` value from the primitive header block.
    /// @param bytes Complete collected ObjectStream block-data bytes.
    /// @param cursor In/out offset; advances past the two-byte length and encoded text on success.
    /// @return Decoded UTF-8 text, or a malformed-header diagnostic for invalid modified UTF-8.
    [[nodiscard]] static core::Result<std::string> read_modified_utf8(std::span<const unsigned char> bytes,
                                                                      std::size_t& cursor) {
        if (cursor + 2U > bytes.size())
            return std::unexpected(invalid_container("The packed-item header ends inside a UTF field length"));
        const auto length = static_cast<std::size_t>(big_endian(bytes.subspan(cursor, 2U)));
        cursor += 2U;
        if (length > bytes.size() - cursor)
            return std::unexpected(invalid_container("The packed-item header ends inside a UTF field"));
        const auto end = cursor + length;
        std::vector<std::uint16_t> code_units;
        code_units.reserve(length);
        while (cursor < end) {
            const auto first = bytes[cursor++];
            if (first >= 0x01U && first <= 0x7FU) {
                code_units.push_back(first);
                continue;
            }
            if ((first & 0xE0U) == 0xC0U) {
                if (cursor >= end)
                    return std::unexpected(invalid_container("The packed-item header contains invalid modified UTF-8"));
                const auto second = bytes[cursor++];
                if ((second & 0xC0U) != 0x80U)
                    return std::unexpected(invalid_container("The packed-item header contains invalid modified UTF-8"));
                const auto value = static_cast<std::uint16_t>(((first & 0x1FU) << 6U) | (second & 0x3FU));
                if (value == 0U && first == 0xC0U && second == 0x80U) {
                    code_units.push_back(0U);
                } else if (value >= 0x80U) {
                    code_units.push_back(value);
                } else {
                    return std::unexpected(invalid_container("The packed-item header contains overlong modified UTF-8"));
                }
                continue;
            }
            if ((first & 0xF0U) == 0xE0U) {
                if (end - cursor < 2U)
                    return std::unexpected(invalid_container("The packed-item header contains invalid modified UTF-8"));
                const auto second = bytes[cursor++];
                const auto third = bytes[cursor++];
                if ((second & 0xC0U) != 0x80U || (third & 0xC0U) != 0x80U)
                    return std::unexpected(invalid_container("The packed-item header contains invalid modified UTF-8"));
                const auto value = static_cast<std::uint16_t>(((first & 0x0FU) << 12U) |
                                                              ((second & 0x3FU) << 6U) | (third & 0x3FU));
                if (value < 0x800U)
                    return std::unexpected(invalid_container("The packed-item header contains overlong modified UTF-8"));
                code_units.push_back(value);
                continue;
            }
            return std::unexpected(invalid_container("The packed-item header contains invalid modified UTF-8"));
        }

        std::string output;
        output.reserve(length);
        for (std::size_t index = 0; index < code_units.size(); ++index) {
            const auto current = code_units[index];
            if (current >= 0xD800U && current <= 0xDBFFU) {
                if (index + 1U >= code_units.size() || code_units[index + 1U] < 0xDC00U ||
                    code_units[index + 1U] > 0xDFFFU)
                    return std::unexpected(invalid_container("The packed-item header contains an unpaired UTF surrogate"));
                const auto low = code_units[++index];
                const auto scalar = 0x10000U + ((static_cast<std::uint32_t>(current) - 0xD800U) << 10U) +
                                    (static_cast<std::uint32_t>(low) - 0xDC00U);
                append_utf8(scalar, output);
            } else if (current >= 0xDC00U && current <= 0xDFFFU) {
                return std::unexpected(invalid_container("The packed-item header contains an unpaired UTF surrogate"));
            } else {
                append_utf8(current, output);
            }
        }
        return output;
    }

    /// Collects ObjectStream primitive blocks until the first ZIP marker without allocating from archive lengths.
    /// @param input Stream positioned immediately after the Java ObjectStream version bytes.
    /// @return Bounded primitive header bytes, or a malformed-container diagnostic.
    [[nodiscard]] static core::Result<std::vector<unsigned char>> read_primitive_blocks(std::istream& input) {
        std::vector<unsigned char> bytes;
        while (bytes.size() < maximum_header_bytes) {
            const auto token = input.get();
            if (token == std::char_traits<char>::eof())
                return std::unexpected(invalid_container("The packed-item header is truncated before its ZIP entry"));
            const auto marker = static_cast<unsigned char>(token);
            if (marker == 0x50U) {
                input.putback(static_cast<char>(marker));
                break;
            }
            std::uint64_t length{};
            if (marker == 0x77U) {
                const auto one_byte_length = input.get();
                if (one_byte_length == std::char_traits<char>::eof())
                    return std::unexpected(invalid_container("The ObjectStream block-data header is truncated"));
                length = static_cast<unsigned char>(one_byte_length);
            } else if (marker == 0x7AU) {
                std::array<unsigned char, 4U> encoded_length{};
                if (!read_exact(input, encoded_length))
                    return std::unexpected(invalid_container("The ObjectStream long block-data header is truncated"));
                length = big_endian(encoded_length);
            } else {
                return std::unexpected(invalid_container("The GZF file contains unsupported ObjectStream framing"));
            }
            if (length == 0U || length > maximum_header_bytes - bytes.size())
                return std::unexpected(invalid_container("The GZF ObjectStream header exceeds its safe size limit"));
            const auto previous_size = bytes.size();
            bytes.resize(previous_size + static_cast<std::size_t>(length));
            input.read(reinterpret_cast<char*>(bytes.data() + previous_size), static_cast<std::streamsize>(length));
            if (input.gcount() != static_cast<std::streamsize>(length))
                return std::unexpected(invalid_container("The GZF ObjectStream block data is truncated"));
        }
        if (bytes.empty())
            return std::unexpected(invalid_container("The GZF ObjectStream contains no packed-item metadata"));
        return bytes;
    }

    /// Parses and checks the fixed big-endian Ghidra packed-item fields from ObjectStream block data.
    /// @param bytes Collected primitive block-data bytes from the ObjectStream.
    /// @return Packed-item metadata or an explicit invalid-header diagnostic.
    [[nodiscard]] static core::Result<HeaderFields> parse_header_fields(std::span<const unsigned char> bytes) {
        constexpr std::uint64_t packed_item_magic{0x2E30212634E92C20ULL};
        if (bytes.size() < 12U || big_endian(bytes.first(8U)) != packed_item_magic)
            return std::unexpected(invalid_container("The GZF packed-item magic value is invalid"));
        const auto format_version = big_endian(bytes.subspan(8U, 4U));
        if (format_version != 1U)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::unsupported,
                "This GZF packed-item version is not supported",
                "Open the file in a compatible Ghidra release and export a supported `.gzf` archive."));

        std::size_t cursor{12U};
        auto item_name = read_modified_utf8(bytes, cursor);
        if (!item_name)
            return std::unexpected(item_name.error());
        auto content_type = read_modified_utf8(bytes, cursor);
        if (!content_type)
            return std::unexpected(content_type.error());
        if (cursor + 12U != bytes.size())
            return std::unexpected(invalid_container("The GZF packed-item header has unexpected fields or trailing data"));
        const auto file_type = static_cast<std::int32_t>(big_endian(bytes.subspan(cursor, 4U)));
        cursor += 4U;
        const auto payload_size = big_endian(bytes.subspan(cursor, 8U));
        if (item_name->empty() || content_type->empty())
            return std::unexpected(invalid_container("The GZF packed-item name or content type is empty"));
        return HeaderFields{std::move(*item_name), std::move(*content_type), file_type, payload_size};
    }

    /// Validates the first ZIP local header and the exact database entry name required by `ItemDeserializer`.
    /// @param input Stream positioned at the ZIP signature.
    /// @param zip_offset Absolute byte offset of that signature in the packed file.
    /// @param source_size Total physical source length used to bound all header reads.
    /// @return Prefix size before compressed entry data, or a structured malformed-container diagnostic.
    [[nodiscard]] static core::Result<ZipEntryPrefix> validate_first_zip_entry(std::istream& input,
                                                                               std::uint64_t zip_offset,
                                                                               std::uint64_t source_size) {
        std::array<unsigned char, 30U> local_header{};
        if (!read_exact(input, local_header) || local_header[0] != 0x50U || local_header[1] != 0x4BU ||
            local_header[2] != 0x03U || local_header[3] != 0x04U)
            return std::unexpected(invalid_container("The packed-item ZIP local-file header is missing"));
        const auto compression_method = static_cast<std::uint16_t>(local_header[8U] | (local_header[9U] << 8U));
        const auto filename_length = static_cast<std::uint16_t>(local_header[26U] | (local_header[27U] << 8U));
        const auto extra_length = static_cast<std::uint16_t>(local_header[28U] | (local_header[29U] << 8U));
        if (compression_method != 8U || filename_length == 0U)
            return std::unexpected(invalid_container("The packed-item ZIP entry must use DEFLATED compression"));
        const auto prefix_length = 30ULL + filename_length + extra_length;
        if (zip_offset > source_size || prefix_length > source_size - zip_offset ||
            zip_offset + prefix_length >= source_size)
            return std::unexpected(invalid_container("The packed-item ZIP entry is truncated before its payload"));

        std::string name(filename_length, '\0');
        input.read(name.data(), static_cast<std::streamsize>(name.size()));
        if (input.gcount() != static_cast<std::streamsize>(name.size()) || name != "FOLDER_ITEM")
            return std::unexpected(invalid_container("The packed-item ZIP entry is not named `FOLDER_ITEM`"));
        return ZipEntryPrefix{prefix_length};
    }
};

} // namespace recode::services::migrators::ghidra::gzf
