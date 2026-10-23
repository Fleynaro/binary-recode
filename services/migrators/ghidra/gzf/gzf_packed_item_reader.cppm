// Module purpose: This module ports Ghidra's packed-item decompression boundary into native code and validates the
// resulting LocalBufferFile header. It separates hostile ZIP/container handling from later Ghidra table decoding.
module;

#include <zlib.h>

export module recode.services.migrators.ghidra.gzf.packed_item_reader;

import std;
import recode.core.diagnostics;
import recode.services.migrators.ghidra.gzf.archive_reader;

export namespace recode::services::migrators::ghidra::gzf {

namespace core = recode::core;

/// Summarizes the native Ghidra buffer file after one packed Program item has been safely expanded.
struct GzfBufferFileMetadata final {
    /// Random file identifier embedded in Ghidra's LocalBufferFile header.
    std::uint64_t file_id{};
    /// Fixed physical size of each buffer block, including the five-byte block prefix.
    std::uint32_t block_size{};
    /// Number of user buffers physically present after the reserved header block.
    std::uint64_t buffer_count{};
    /// Number of integer-valued parameters stored in the file header.
    std::uint32_t parameter_count{};
    /// Exact byte length of the verified expanded `.gbf` database image.
    std::uint64_t file_size_bytes{};
};

/// Holds the initial DBHandle parameters that identify the master-table root in a Ghidra database.
struct GzfDatabaseParameters final {
    /// Buffer ID of the MasterTable B-tree root, or -1 only for an empty database.
    std::int32_t master_table_root_buffer_id{-1};
    /// High 32 bits of the stable database identifier when the stored parameter version provides it.
    std::uint32_t database_id_high{};
    /// Low 32 bits of the stable database identifier when the stored parameter version provides it.
    std::uint32_t database_id_low{};
};

/// Expands Ghidra's one-entry packed item without starting the Ghidra runtime.
/// The implementation follows ItemDeserializer and LocalBufferFile's version-one framing while treating every size
/// and offset in the source as untrusted. It does not yet interpret DBHandle tables or ProgramDB manager records.
class GzfPackedItemReader final {
public:
    /// Extracts and validates the packed `FOLDER_ITEM` database as a native `.gbf` image.
    /// @param source Ghidra `.gzf` file that has already passed the provider-neutral format selection path.
    /// @param destination New file path owned by the caller; an existing path is rejected and never overwritten.
    /// @param report Optional bounded callback receiving expanded and expected byte totals during inflation.
    /// @return Verified buffer-file metadata or a malformed-container, unsupported-version, or I/O diagnostic.
    [[nodiscard]] static core::Result<GzfBufferFileMetadata>
    extract_database_file(const std::filesystem::path& source, const std::filesystem::path& destination,
                          const std::function<void(std::uint64_t, std::uint64_t)>& report = {}) {
        const auto packed_item = GzfArchiveReader::inspect(source);
        if (!packed_item)
            return std::unexpected(packed_item.error());
        std::error_code path_error;
        if (std::filesystem::exists(destination, path_error) || path_error)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "The GZF database output path already exists or cannot be inspected",
                "Choose a new temporary output path and retry the extraction."));

        std::ifstream input(source, std::ios::binary);
        if (!input)
            return std::unexpected(io_error("Unable to reopen the GZF source for native decompression"));
        const auto zip = inspect_zip_entry(input, *packed_item);
        if (!zip)
            return std::unexpected(zip.error());

        std::ofstream output(destination, std::ios::binary | std::ios::out);
        if (!output)
            return std::unexpected(io_error("Unable to create the temporary GZF database output"));
        const auto expanded = inflate_entry(input, output, *zip, packed_item->uncompressed_size_bytes, report);
        output.close();
        if (!expanded || !output) {
            std::error_code cleanup_error;
            std::filesystem::remove(destination, cleanup_error);
            if (expanded)
                return std::unexpected(io_error("The temporary GZF database could not be flushed to disk"));
            return std::unexpected(expanded.error());
        }
        auto metadata = inspect_buffer_file_impl(destination);
        if (!metadata) {
            std::error_code cleanup_error;
            std::filesystem::remove(destination, cleanup_error);
            return std::unexpected(metadata.error());
        }
        return metadata;
    }

    /// Reads DBHandle's reserved parameter buffer without mutating or upgrading the source image.
    /// @param path Expanded, version-one Ghidra `.gbf` image that passed buffer-file validation.
    /// @return Master-table root and optional database identity, or a corrupt parameter-buffer diagnostic.
    [[nodiscard]] static core::Result<GzfDatabaseParameters>
    read_database_parameters(const std::filesystem::path& path) {
        const auto file = inspect_buffer_file_impl(path);
        if (!file)
            return std::unexpected(file.error());
        constexpr std::uint8_t chained_buffer_data_node{9U};
        constexpr std::uint64_t minimum_parameter_data_bytes{5U};
        constexpr std::size_t buffer_prefix_bytes{5U};
        constexpr std::uint64_t parameter_buffer_index{0U};
        std::ifstream input(path, std::ios::binary);
        if (!input)
            return std::unexpected(io_error("Unable to open the GZF DBHandle parameter buffer"));
        std::array<unsigned char, buffer_prefix_bytes> prefix{};
        const auto parameter_block_offset = static_cast<std::uint64_t>(file->block_size);
        if (!read_at_file(input, parameter_block_offset, prefix))
            return std::unexpected(io_error("Unable to read the GZF DBHandle parameter-buffer prefix"));
        const auto prefix_id = std::bit_cast<std::int32_t>(
            static_cast<std::uint32_t>(big_endian(std::span{prefix}.subspan(1U, 4U))));
        if ((prefix[0] & 0x01U) != 0U || prefix_id != static_cast<std::int32_t>(parameter_buffer_index))
            return std::unexpected(invalid_database("The GZF database is missing its reserved DBHandle buffer zero"));

        std::array<unsigned char, 18U> parameters{};
        const auto data_offset = parameter_block_offset + buffer_prefix_bytes;
        if (!read_at_file(input, data_offset, parameters))
            return std::unexpected(io_error("Unable to read the GZF DBHandle parameters"));
        const auto node_type = parameters[0];
        const auto declared_data_bytes = big_endian(std::span{parameters}.subspan(1U, 4U));
        const auto version = parameters[5];
        if (node_type != chained_buffer_data_node || version != 1U ||
            declared_data_bytes < minimum_parameter_data_bytes ||
            declared_data_bytes > file->block_size - buffer_prefix_bytes - 1U ||
            (declared_data_bytes - 1U) % 4U != 0U)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::unsupported,
                "The GZF DBHandle parameter buffer uses an unsupported node or parameter format",
                "Open the source in a compatible Ghidra release and export a supported Program archive."));
        const auto parameter_count = static_cast<std::size_t>((declared_data_bytes - 1U) / 4U);
        if (parameter_count == 0U)
            return std::unexpected(invalid_database("The GZF DBHandle parameter buffer has no MasterTable root"));
        const auto master_root = std::bit_cast<std::int32_t>(
            static_cast<std::uint32_t>(big_endian(std::span{parameters}.subspan(6U, 4U))));
        if (master_root < -1 || (master_root >= 0 && static_cast<std::uint64_t>(master_root) >= file->buffer_count))
            return std::unexpected(invalid_database("The GZF MasterTable root buffer ID is outside the buffer file"));
        GzfDatabaseParameters result{master_root, 0U, 0U};
        if (parameter_count >= 3U) {
            result.database_id_high = static_cast<std::uint32_t>(big_endian(std::span{parameters}.subspan(10U, 4U)));
            result.database_id_low = static_cast<std::uint32_t>(big_endian(std::span{parameters}.subspan(14U, 4U)));
        }
        return result;
    }

    /// Exposes verified LocalBufferFile metadata to the native database-table reader.
    /// @param path Expanded Ghidra database image whose header and free-buffer chain are revalidated.
    /// @return Safe fixed-block layout for bounded table and B-tree buffer reads.
    [[nodiscard]] static core::Result<GzfBufferFileMetadata>
    inspect_buffer_file(const std::filesystem::path& path) {
        return inspect_buffer_file_impl(path);
    }

private:
    /// Holds checked ZIP local-header fields needed for bounded raw-DEFLATE decoding and trailing descriptor checks.
    struct ZipEntry final {
        /// Absolute byte offset of the first compressed payload byte in the GZF source.
        std::uint64_t data_offset{};
        /// Maximum compressed bytes available before the source ends or the descriptor begins.
        std::uint64_t compressed_limit{};
        /// Original source boundary used to verify that one streamed item consumes the entire archive.
        std::uint64_t source_size{};
        /// CRC value recorded in a non-streamed local ZIP header.
        std::uint32_t header_crc32{};
        /// Compressed length recorded in a non-streamed local ZIP header.
        std::uint32_t header_compressed_size{};
        /// Expanded length recorded in a non-streamed local ZIP header.
        std::uint32_t header_uncompressed_size{};
        /// True when Java ZipOutputStream deferred CRC and sizes to a data descriptor.
        bool has_data_descriptor{};
    };

    /// Builds a concise I/O diagnostic for temporary native extraction failures.
    /// @param message English explanation that excludes archive payload data and user secrets.
    /// @return Structured I/O error with the GZF extraction remediation path.
    [[nodiscard]] static core::Error io_error(std::string message) {
        return core::Error::make(core::DiagnosticCode::io_failure, std::move(message),
                                 "Check source and temporary-directory access, then retry the migration.");
    }

    /// Decodes one little-endian unsigned integer from a checked ZIP record span.
    /// @param bytes Source bytes with the least significant byte first.
    /// @return Decoded value, or zero when the span is not large enough for the requested width.
    [[nodiscard]] static std::uint64_t little_endian(std::span<const unsigned char> bytes) noexcept {
        std::uint64_t value{};
        for (std::size_t index = 0; index < bytes.size(); ++index)
            value |= static_cast<std::uint64_t>(bytes[index]) << (index * 8U);
        return value;
    }

    /// Decodes a big-endian Ghidra buffer-file integer without widening before the shift sequence.
    /// @param bytes Source bytes with the most significant byte first.
    /// @return Decoded unsigned value preserving all supplied bits.
    [[nodiscard]] static std::uint64_t big_endian(std::span<const unsigned char> bytes) noexcept {
        std::uint64_t value{};
        for (const auto byte : bytes)
            value = (value << 8U) | byte;
        return value;
    }

    /// Reads one exact byte range at a source-relative offset without trusting ZIP record offsets.
    /// @param input Open GZF input stream used for the entire packed-item operation.
    /// @param offset Absolute source-file byte offset for the first requested byte.
    /// @param destination Writable view sized to the exact range being read.
    /// @return True only if the complete range was read from the file.
    [[nodiscard]] static bool read_at(std::ifstream& input, std::uint64_t offset,
                                      std::span<unsigned char> destination) {
        if (offset > static_cast<std::uint64_t>(std::numeric_limits<std::streamoff>::max()) ||
            destination.size() > static_cast<std::size_t>(std::numeric_limits<std::streamsize>::max()))
            return false;
        input.clear();
        input.seekg(static_cast<std::streamoff>(offset), std::ios::beg);
        if (!input)
            return false;
        input.read(reinterpret_cast<char*>(destination.data()), static_cast<std::streamsize>(destination.size()));
        return input.gcount() == static_cast<std::streamsize>(destination.size());
    }

    /// Produces a format error for ZIP or LocalBufferFile structures that Ghidra itself would reject.
    /// @param message Specific malformed or unsupported structure encountered while parsing the source.
    /// @return Structured invalid-input error with a recovery hint.
    [[nodiscard]] static core::Error invalid_database(std::string message) {
        return core::Error::make(core::DiagnosticCode::invalid_argument, std::move(message),
                                 "Reopen the source in Ghidra and create a fresh packed Program archive.");
    }

    /// Validates the streaming ZIP local header emitted by Ghidra ItemSerializer.
    /// @param input Open GZF file positioned independently of any previous reads.
    /// @param packed_item Validated ObjectStream metadata and ZIP start offset.
    /// @return Safe compressed-data bound and local metadata, or a ZIP-integrity error.
    [[nodiscard]] static core::Result<ZipEntry> inspect_zip_entry(
        std::ifstream& input, const GzfPackedItemMetadata& packed_item) {
        constexpr std::uint32_t local_signature{0x04034B50U};
        constexpr std::size_t local_record_size{30U};

        if (packed_item.source_size_bytes < packed_item.zip_offset)
            return std::unexpected(invalid_database("The GZF ZIP offset exceeds the source file length"));
        std::array<unsigned char, local_record_size> local_header{};
        if (!read_at(input, packed_item.zip_offset, local_header) ||
            little_endian(std::span{local_header}.first(4U)) != local_signature)
            return std::unexpected(invalid_database("The GZF ZIP local-file header is malformed"));
        const auto flags = little_endian(std::span{local_header}.subspan(6U, 2U));
        const auto method = little_endian(std::span{local_header}.subspan(8U, 2U));
        const auto crc = little_endian(std::span{local_header}.subspan(14U, 4U));
        const auto compressed_size = little_endian(std::span{local_header}.subspan(18U, 4U));
        const auto uncompressed_size = little_endian(std::span{local_header}.subspan(22U, 4U));
        const auto name_length = little_endian(std::span{local_header}.subspan(26U, 2U));
        const auto extra_length = little_endian(std::span{local_header}.subspan(28U, 2U));
        const bool has_descriptor = (flags & 0x0008U) != 0U;
        if (method != 8U || (flags & 0x0001U) != 0U || (flags & 0x0040U) != 0U)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::unsupported,
                "The GZF ZIP entry uses encryption or a compression method other than DEFLATE",
                "Recreate the archive with Ghidra's packed-item writer."));
        const auto zip_length = packed_item.source_size_bytes - packed_item.zip_offset;
        if (zip_length < local_record_size || name_length == 0U ||
            name_length > zip_length - local_record_size ||
            extra_length > zip_length - local_record_size - name_length)
            return std::unexpected(invalid_database("The GZF ZIP local-header fields exceed the source bounds"));
        std::vector<unsigned char> name(static_cast<std::size_t>(name_length));
        if (!read_at(input, packed_item.zip_offset + local_record_size, name) ||
            std::string_view{reinterpret_cast<const char*>(name.data()), name.size()} != "FOLDER_ITEM")
            return std::unexpected(invalid_database("The GZF ZIP entry is not named `FOLDER_ITEM`"));
        if (uncompressed_size != 0U && uncompressed_size != packed_item.uncompressed_size_bytes)
            return std::unexpected(invalid_database("The GZF ZIP length disagrees with the ObjectStream header"));
        if (!has_descriptor && (compressed_size == 0U || uncompressed_size != packed_item.uncompressed_size_bytes))
            return std::unexpected(invalid_database("The GZF ZIP header omits its item size or data descriptor"));
        if (!has_descriptor && packed_item.zip_offset + local_record_size + name_length + extra_length +
                                   compressed_size != packed_item.source_size_bytes)
            return std::unexpected(invalid_database("The GZF ZIP item leaves unexpected trailing archive bytes"));
        const auto data_offset = packed_item.zip_offset + local_record_size + name_length + extra_length;
        if (data_offset >= packed_item.source_size_bytes)
            return std::unexpected(invalid_database("The GZF ZIP item has no compressed payload"));
        const auto compressed_limit = has_descriptor
                                          ? packed_item.source_size_bytes - data_offset
                                          : static_cast<std::uint64_t>(compressed_size);
        return ZipEntry{data_offset, compressed_limit, packed_item.source_size_bytes,
                        static_cast<std::uint32_t>(crc), static_cast<std::uint32_t>(compressed_size),
                        static_cast<std::uint32_t>(uncompressed_size), has_descriptor};
    }

    /// Streams raw DEFLATE output, then verifies the Ghidra ZIP data descriptor or fixed local-header checksum.
    /// @param input GZF source stream containing the checked compressed range.
    /// @param output New temporary `.gbf` stream to receive decompressed bytes.
    /// @param entry Checked local-header bounds and optional deferred data-descriptor metadata.
    /// @param expected_size ItemDeserializer-declared expansion size used as a hard output ceiling.
    /// @param report Optional callback receiving expanded and expected byte totals at coarse intervals.
    /// @return Success after exact size, descriptor, and checksum agreement, or an I/O or integrity error.
    [[nodiscard]] static core::Result<void> inflate_entry(std::ifstream& input, std::ofstream& output,
                                                          const ZipEntry& entry, std::uint64_t expected_size,
                                                          const std::function<void(std::uint64_t, std::uint64_t)>& report) {
        constexpr std::size_t buffer_size{64U * 1024U};
        constexpr std::uint64_t progress_step_bytes{16U * 1024U * 1024U};
        std::array<unsigned char, buffer_size> compressed{};
        std::array<unsigned char, buffer_size> expanded{};
        z_stream stream{};
        if (inflateInit2(&stream, -MAX_WBITS) != Z_OK)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "Unable to initialize the native GZF DEFLATE decoder"));
        const auto finish = [&stream](int code) {
            inflateEnd(&stream);
            return code;
        };
        std::uint64_t compressed_remaining = entry.compressed_limit;
        std::uint64_t compressed_read_total{};
        std::uint64_t expanded_total{};
        std::uint64_t next_progress_bytes{progress_step_bytes};
        uLong checksum = crc32(0L, Z_NULL, 0);
        int inflate_result = Z_OK;
        if (report)
            report(0U, expected_size);
        do {
            if (stream.avail_in == 0U && compressed_remaining > 0U) {
                const auto chunk = static_cast<std::size_t>(std::min<std::uint64_t>(compressed.size(),
                                                                                  compressed_remaining));
                input.read(reinterpret_cast<char*>(compressed.data()), static_cast<std::streamsize>(chunk));
                if (input.gcount() != static_cast<std::streamsize>(chunk)) {
                    finish(inflate_result);
                    return std::unexpected(io_error("The GZF compressed payload ended before its declared size"));
                }
                stream.next_in = compressed.data();
                stream.avail_in = static_cast<uInt>(chunk);
                compressed_remaining -= chunk;
                compressed_read_total += chunk;
            }
            stream.next_out = expanded.data();
            stream.avail_out = static_cast<uInt>(expanded.size());
            inflate_result = inflate(&stream, compressed_remaining == 0U ? Z_FINISH : Z_NO_FLUSH);
            const auto produced = expanded.size() - stream.avail_out;
            if (produced > 0U) {
                if (produced > expected_size - std::min(expected_size, expanded_total)) {
                    finish(inflate_result);
                    return std::unexpected(invalid_database("GZF decompression exceeded its declared database size"));
                }
                output.write(reinterpret_cast<const char*>(expanded.data()), static_cast<std::streamsize>(produced));
                if (!output) {
                    finish(inflate_result);
                    return std::unexpected(io_error("The temporary GZF database could not be written"));
                }
                checksum = crc32(checksum, expanded.data(), static_cast<uInt>(produced));
                expanded_total += produced;
                if (report && expanded_total >= next_progress_bytes) {
                    report(expanded_total, expected_size);
                    next_progress_bytes = expanded_total > std::numeric_limits<std::uint64_t>::max() -
                                                          progress_step_bytes
                                              ? std::numeric_limits<std::uint64_t>::max()
                                              : expanded_total + progress_step_bytes;
                }
            }
            if (inflate_result != Z_OK && inflate_result != Z_STREAM_END && inflate_result != Z_BUF_ERROR) {
                finish(inflate_result);
                return std::unexpected(invalid_database("The GZF ZIP payload is not a valid raw DEFLATE stream"));
            }
            if (inflate_result == Z_BUF_ERROR && compressed_remaining == 0U && stream.avail_in == 0U) {
                finish(inflate_result);
                return std::unexpected(invalid_database("The GZF DEFLATE stream ended before its final block"));
            }
        } while (inflate_result != Z_STREAM_END);
        if (report)
            report(expanded_total, expected_size);
        const auto compressed_consumed = compressed_read_total - stream.avail_in;
        const auto remaining_input = static_cast<std::uint64_t>(stream.avail_in) + compressed_remaining;
        finish(inflate_result);
        if (expanded_total != expected_size)
            return std::unexpected(invalid_database(
                "The GZF DEFLATE output length does not match the packed-item metadata"));
        if (entry.has_data_descriptor) {
            constexpr std::uint32_t descriptor_signature{0x08074B50U};
            const auto descriptor_offset = entry.data_offset + compressed_consumed;
            std::array<unsigned char, 16U> descriptor{};
            if (!read_at(input, descriptor_offset, std::span{descriptor}.first(4U)))
                return std::unexpected(invalid_database("The GZF ZIP data descriptor is truncated"));
            const bool has_signature = little_endian(std::span{descriptor}.first(4U)) == descriptor_signature;
            const auto descriptor_size = has_signature ? 16U : 12U;
            if (!read_at(input, descriptor_offset, std::span{descriptor}.first(descriptor_size)))
                return std::unexpected(invalid_database("The GZF ZIP data descriptor is truncated"));
            const auto value_offset = has_signature ? 4U : 0U;
            const auto descriptor_crc = little_endian(std::span{descriptor}.subspan(value_offset, 4U));
            const auto descriptor_compressed = little_endian(std::span{descriptor}.subspan(value_offset + 4U, 4U));
            const auto descriptor_uncompressed = little_endian(std::span{descriptor}.subspan(value_offset + 8U, 4U));
            if (descriptor_offset + descriptor_size != entry.source_size ||
                descriptor_crc != static_cast<std::uint32_t>(checksum) ||
                descriptor_compressed != compressed_consumed || descriptor_uncompressed != expanded_total ||
                (entry.header_crc32 != 0U && entry.header_crc32 != descriptor_crc) ||
                (entry.header_compressed_size != 0U && entry.header_compressed_size != descriptor_compressed) ||
                (entry.header_uncompressed_size != 0U && entry.header_uncompressed_size != descriptor_uncompressed))
                return std::unexpected(invalid_database(
                    "The GZF ZIP data descriptor disagrees with the decompressed item or archive boundary"));
        } else if (remaining_input != 0U || entry.data_offset + compressed_consumed != entry.source_size ||
                   compressed_consumed != entry.header_compressed_size ||
                   expanded_total != entry.header_uncompressed_size ||
                   static_cast<std::uint32_t>(checksum) != entry.header_crc32) {
            return std::unexpected(invalid_database(
                "The GZF DEFLATE byte count or ZIP CRC does not match the local-item header"));
        }
        return {};
    }

    /// Validates Ghidra LocalBufferFile version one and follows its bounded free-buffer chain.
    /// @param path Expanded database image produced by the checked ZIP inflater.
    /// @return Verified physical buffer-file summary or a corrupt/unsupported `.gbf` diagnostic.
    [[nodiscard]] static core::Result<GzfBufferFileMetadata>
    inspect_buffer_file_impl(const std::filesystem::path& path) {
        constexpr std::uint64_t buffer_magic{0x2F30312C34292C2AULL};
        constexpr std::size_t fixed_header_size{32U};
        constexpr std::size_t buffer_prefix_size{5U};
        constexpr std::uint32_t minimum_block_size{128U};
        constexpr std::uint32_t maximum_block_size{16U * 1024U * 1024U};
        std::error_code filesystem_error;
        const auto file_size = std::filesystem::file_size(path, filesystem_error);
        if (filesystem_error || file_size < fixed_header_size)
            return std::unexpected(io_error("The expanded GZF database image is missing or truncated"));
        std::ifstream input(path, std::ios::binary);
        if (!input)
            return std::unexpected(io_error("Unable to inspect the expanded GZF database image"));
        std::array<unsigned char, fixed_header_size> header{};
        input.read(reinterpret_cast<char*>(header.data()), static_cast<std::streamsize>(header.size()));
        if (input.gcount() != static_cast<std::streamsize>(header.size()) ||
            big_endian(std::span{header}.first(8U)) != buffer_magic)
            return std::unexpected(invalid_database("The GZF payload is not a supported Ghidra buffer file"));
        const auto file_id = big_endian(std::span{header}.subspan(8U, 8U));
        const auto format_version = big_endian(std::span{header}.subspan(16U, 4U));
        const auto block_size = big_endian(std::span{header}.subspan(20U, 4U));
        const auto first_free = std::bit_cast<std::int32_t>(
            static_cast<std::uint32_t>(big_endian(std::span{header}.subspan(24U, 4U))));
        const auto parameter_count = big_endian(std::span{header}.subspan(28U, 4U));
        if (format_version != 1U || block_size < minimum_block_size || block_size > maximum_block_size ||
            block_size <= buffer_prefix_size || file_size % block_size != 0U)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::unsupported,
                "The GZF buffer file uses an unsupported version or inconsistent block layout",
                "Open the source in a compatible Ghidra release and export a version-one packed Program."));
        const auto buffer_count = file_size / block_size - 1U;
        if (first_free < -1 || (first_free >= 0 && static_cast<std::uint64_t>(first_free) >= buffer_count) ||
            parameter_count > (block_size - fixed_header_size) / 8U)
            return std::unexpected(invalid_database("The GZF buffer-file header contains an invalid free-list or parameter count"));

        std::uint64_t header_cursor = fixed_header_size;
        for (std::uint32_t index = 0; index < parameter_count; ++index) {
            if (header_cursor + 4U > block_size - buffer_prefix_size)
                return std::unexpected(invalid_database("The GZF buffer-file parameters exceed their header block"));
            std::array<unsigned char, 4U> length_bytes{};
            if (!read_at_file(input, header_cursor, length_bytes))
                return std::unexpected(io_error("Unable to read a GZF buffer-file parameter length"));
            const auto name_length = static_cast<std::uint32_t>(big_endian(length_bytes));
            header_cursor += 4U;
            if (name_length == 0U || name_length > block_size - buffer_prefix_size - header_cursor - 4U)
                return std::unexpected(invalid_database("The GZF buffer-file parameter name exceeds its header block"));
            header_cursor += name_length + 4U;
        }

        std::set<std::uint32_t> free_buffers;
        auto free_index = first_free;
        while (free_index >= 0) {
            const auto current = static_cast<std::uint32_t>(free_index);
            if (static_cast<std::uint64_t>(current) >= buffer_count || !free_buffers.insert(current).second)
                return std::unexpected(invalid_database("The GZF buffer-file free list contains an invalid link or cycle"));
            std::array<unsigned char, buffer_prefix_size> prefix{};
            if (!read_at_file(input, (static_cast<std::uint64_t>(current) + 1U) * block_size, prefix))
                return std::unexpected(io_error("Unable to read a GZF free-buffer prefix"));
            if ((prefix[0] & 0x01U) == 0U)
                return std::unexpected(invalid_database("The GZF buffer-file free list points to a live buffer"));
            free_index = std::bit_cast<std::int32_t>(static_cast<std::uint32_t>(
                big_endian(std::span{prefix}.subspan(1U, 4U))));
        }
        return GzfBufferFileMetadata{file_id, static_cast<std::uint32_t>(block_size), buffer_count,
                                     static_cast<std::uint32_t>(parameter_count), file_size};
    }

    /// Reads one exact byte range from the expanded buffer-file stream.
    /// @param input Open `.gbf` file stream positioned independently of previous reads.
    /// @param offset Absolute byte offset within the file header or a buffer prefix.
    /// @param destination Writable span that receives the complete range.
    /// @return True only if all requested bytes were read.
    [[nodiscard]] static bool read_at_file(std::ifstream& input, std::uint64_t offset,
                                           std::span<unsigned char> destination) {
        if (offset > static_cast<std::uint64_t>(std::numeric_limits<std::streamoff>::max()))
            return false;
        input.clear();
        input.seekg(static_cast<std::streamoff>(offset), std::ios::beg);
        if (!input)
            return false;
        input.read(reinterpret_cast<char*>(destination.data()), static_cast<std::streamsize>(destination.size()));
        return input.gcount() == static_cast<std::streamsize>(destination.size());
    }
};

} // namespace recode::services::migrators::ghidra::gzf
