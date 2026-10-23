// Module purpose: This module ports Ghidra's ChainedBuffer read path for FileBytes and layered memory overlays.
// It follows LocalBufferFile node IDs, sparse index entries, bounded block payloads, and the source XOR mask so the
// GZF migrator can recover initialized bytes and Ghidra's indirect DBRecord payloads without opening or mutating a database.
export module recode.services.migrators.ghidra.gzf.chained_buffer_reader;

import std;
import recode.core.diagnostics;
import recode.services.migrators.ghidra.gzf.packed_item_reader;

export namespace recode::services::migrators::ghidra::gzf {

namespace core = recode::core;

/// Reads one Ghidra DBBuffer chain from a validated LocalBufferFile, including sparse source-backed overlays.
///
/// One chain is bounded by Ghidra's signed 32-bit buffer size. BufferSubMemoryBlock and indirect DBRecord rows each
/// reference a single chain, while FileBytes records may contain several chain IDs that callers combine in order.
class GzfChainedBufferReader final {
public:
    /// Reads a prefix of the DBBuffer chain referenced by a Ghidra BufferSubMemoryBlock record.
    /// @param database_path Expanded `.gbf` database file.
    /// @param buffer_id First ChainedBuffer node ID stored in the Sub Memory Blocks row.
    /// @param logical_size Sub-block length to read from the beginning of the logical DBBuffer.
    /// @return The requested prefix of logical DBBuffer bytes or a corrupt, unsupported, or I/O diagnostic.
    [[nodiscard]] static core::Result<std::vector<std::uint8_t>> read_database_buffer(
        const std::filesystem::path& database_path, std::int32_t buffer_id, std::size_t logical_size) {
        const auto metadata = GzfPackedItemReader::inspect_buffer_file(database_path);
        if (!metadata)
            return std::unexpected(metadata.error());
        std::ifstream input{database_path, std::ios::binary};
        if (!input)
            return std::unexpected(io_error("Unable to open the GZF database for BufferSubMemoryBlock bytes"));
        // Ghidra DBBuffer wraps a ChainedBuffer, so a sub-block may span many physical LocalBufferFile pages.
        auto payload = read(input, *metadata, buffer_id);
        if (!payload)
            return std::unexpected(payload.error());
        if (logical_size == 0U || logical_size > payload->size())
            return std::unexpected(invalid_database(
                "A GZF BufferSubMemoryBlock length exceeds its logical DBBuffer chain"));
        payload->resize(logical_size);
        return payload;
    }

    /// Reads one complete Data node or indexed ChainedBuffer into logical source bytes.
    /// @param database_path Expanded `.gbf` file produced by GzfPackedItemReader.
    /// @param first_buffer_id First chained/index node ID stored by File Bytes or an indirect B-tree record.
    /// @param fallback Logical bytes supplied by an original FileBytes chain for sparse layered entries.
    /// @return Decoded chain contents or a corrupt, unsupported, or I/O diagnostic.
    [[nodiscard]] static core::Result<std::vector<std::uint8_t>> read(
        const std::filesystem::path& database_path, std::int32_t first_buffer_id,
        std::span<const std::uint8_t> fallback = {}) {
        const auto metadata = GzfPackedItemReader::inspect_buffer_file(database_path);
        if (!metadata)
            return std::unexpected(metadata.error());
        std::ifstream input{database_path, std::ios::binary};
        if (!input)
            return std::unexpected(io_error("Unable to open the GZF database for ChainedBuffer traversal"));
        return read(input, *metadata, first_buffer_id, fallback);
    }

    /// Reads one chained record using an already validated database stream, preserving the caller's open-file lifetime.
    /// @param input Open read-only LocalBufferFile stream; this function seeks it and leaves it at the last read range.
    /// @param metadata Validated fixed-block layout for the same file as `input`.
    /// @param first_buffer_id First chained/index node ID stored in a Ghidra record leaf.
    /// @param fallback Optional same-length bytes for unallocated layered data pages.
    /// @return Decoded chain contents or a corrupt, unsupported, or I/O diagnostic.
    [[nodiscard]] static core::Result<std::vector<std::uint8_t>> read(
        std::ifstream& input, const GzfBufferFileMetadata& metadata, std::int32_t first_buffer_id,
        std::span<const std::uint8_t> fallback = {}) {
        const auto first = read_physical_buffer(input, metadata, first_buffer_id);
        if (!first)
            return std::unexpected(first.error());
        if (first->size() < 5U || ((*first)[0] != data_node_type && (*first)[0] != index_node_type))
            return std::unexpected(invalid_database("A GZF chained buffer begins with an invalid node type"));

        const auto encoded_length = read_u32(std::span{*first}.subspan(1U, 4U));
        const auto size = static_cast<std::size_t>(encoded_length & size_mask);
        const bool obfuscated = (encoded_length & xor_flag) != 0U;
        if (size == 0U || size > maximum_buffer_size)
            return std::unexpected(invalid_database("A GZF chained buffer declares an invalid data length"));
        if (!fallback.empty() && fallback.size() != size)
            return std::unexpected(invalid_database("A layered GZF File Bytes chain disagrees with its source length"));

        const bool indexed = (*first)[0] == index_node_type;
        const std::size_t data_offset = indexed ? indexed_data_offset : unindexed_data_offset;
        const std::size_t data_space = metadata.block_size - buffer_file_prefix_size - data_offset;
        if (size > data_space && !indexed)
            return std::unexpected(invalid_database("A single GZF File Bytes data node is shorter than its declared size"));

        std::vector<std::int32_t> data_buffer_ids;
        if (indexed) {
            const auto indexes_per_buffer = (metadata.block_size - buffer_file_prefix_size - index_entries_offset) / 4U;
            const auto data_buffer_count = (size + data_space - 1U) / data_space;
            const auto index_buffer_count = (data_buffer_count + indexes_per_buffer - 1U) / indexes_per_buffer;
            std::set<std::int32_t> visited_index_ids;
            auto index_id = first_buffer_id;
            data_buffer_ids.reserve(data_buffer_count);
            for (std::size_t page{}; page < index_buffer_count; ++page) {
                if (index_id < 0 || !visited_index_ids.insert(index_id).second)
                    return std::unexpected(invalid_database("A GZF ChainedBuffer index contains an invalid ID or cycle"));
                const auto node = page == 0U ? first : read_physical_buffer(input, metadata, index_id);
                if (!node)
                    return std::unexpected(node.error());
                if (node->size() < index_entries_offset || (*node)[0] != index_node_type)
                    return std::unexpected(invalid_database("A GZF ChainedBuffer index page has an invalid header"));
                const auto next_id = read_i32(std::span{*node}.subspan(index_next_id_offset, 4U));
                const auto entries = std::min(indexes_per_buffer, data_buffer_count - data_buffer_ids.size());
                if (entries > (node->size() - index_entries_offset) / 4U)
                    return std::unexpected(invalid_database("A GZF ChainedBuffer index page exceeds its entry area"));
                for (std::size_t entry{}; entry < entries; ++entry) {
                    const auto offset = index_entries_offset + entry * 4U;
                    data_buffer_ids.push_back(read_i32(std::span{*node}.subspan(offset, 4U)));
                }
                // Ghidra links index pages in order and uses -1 only after the last page.
                if (page + 1U < index_buffer_count && next_id == -1)
                    return std::unexpected(invalid_database("A GZF ChainedBuffer index page is missing its successor"));
                if (next_id < -1)
                    return std::unexpected(invalid_database("A GZF ChainedBuffer index page has an invalid successor ID"));
                if (page + 1U == index_buffer_count && next_id >= 0)
                    return std::unexpected(invalid_database("A GZF ChainedBuffer index has an unexpected extra page"));
                index_id = next_id;
            }
        } else {
            data_buffer_ids.push_back(first_buffer_id);
        }

        std::vector<std::uint8_t> output(size);
        std::size_t output_offset{};
        for (std::size_t buffer_index{}; buffer_index < data_buffer_ids.size(); ++buffer_index) {
            const auto buffer_size = std::min(data_space, size - output_offset);
            const auto data_buffer_id = data_buffer_ids[buffer_index];
            if (data_buffer_id < 0) {
                if (data_buffer_id != -1)
                    return std::unexpected(invalid_database("A GZF ChainedBuffer contains a negative data-node ID"));
                // Ghidra's layered buffers read unallocated slots from their paired original chain; originals use zeroes.
                if (!fallback.empty())
                    std::copy_n(fallback.begin() + static_cast<std::ptrdiff_t>(output_offset), buffer_size,
                                output.begin() + static_cast<std::ptrdiff_t>(output_offset));
                output_offset += buffer_size;
                continue;
            }
            const auto data_node = read_physical_buffer(input, metadata, data_buffer_id);
            if (!data_node)
                return std::unexpected(data_node.error());
            if (data_node->size() < 1U || (*data_node)[0] != data_node_type ||
                data_node->size() - data_offset < buffer_size)
                return std::unexpected(invalid_database("A GZF ChainedBuffer data node is shorter than its indexed range"));
            std::copy_n(data_node->begin() + static_cast<std::ptrdiff_t>(data_offset), buffer_size,
                        output.begin() + static_cast<std::ptrdiff_t>(output_offset));
            if (obfuscated) {
                for (std::size_t byte{}; byte < buffer_size; ++byte)
                    output[output_offset + byte] ^= xor_mask[byte % xor_mask.size()];
            }
            output_offset += buffer_size;
        }
        if (output_offset != size)
            return std::unexpected(invalid_database("A GZF ChainedBuffer did not cover its declared logical size"));
        return output;
    }

private:
    /// Reads one physical buffer after validating its LocalBufferFile prefix and ID.
    /// @param path Expanded database file.
    /// @param metadata Validated physical block layout.
    /// @param id Nonnegative DBBuffer ID whose live data is requested.
    /// @return Node bytes excluding the five-byte LocalBufferFile prefix.
    [[nodiscard]] static core::Result<std::vector<std::uint8_t>> read_physical_buffer(
        const std::filesystem::path& path, const GzfBufferFileMetadata& metadata, std::int32_t id) {
        std::ifstream input{path, std::ios::binary};
        if (!input)
            return std::unexpected(io_error("Unable to open the GZF database for ChainedBuffer traversal"));
        return read_physical_buffer(input, metadata, id);
    }

    /// Reads a physical buffer from a shared LocalBufferFile stream after validating its prefix and ID.
    /// @param input Caller-owned read-only database stream repositioned by this operation.
    /// @param metadata Validated fixed-block layout of the same file.
    /// @param id Nonnegative DBBuffer ID whose live data is requested.
    /// @return Node bytes excluding the five-byte LocalBufferFile prefix.
    [[nodiscard]] static core::Result<std::vector<std::uint8_t>> read_physical_buffer(
        std::ifstream& input, const GzfBufferFileMetadata& metadata, std::int32_t id) {
        if (id < 0 || static_cast<std::uint64_t>(id) >= metadata.buffer_count)
            return std::unexpected(invalid_database("A GZF ChainedBuffer references a buffer outside the file"));
        const auto offset = (static_cast<std::uint64_t>(id) + 1U) * metadata.block_size;
        std::array<std::uint8_t, buffer_file_prefix_size> prefix{};
        if (!read_at(input, offset, prefix))
            return std::unexpected(io_error("Unable to read a GZF ChainedBuffer prefix"));
        if ((prefix[0] & 1U) != 0U || read_i32(std::span{prefix}.subspan(1U, 4U)) != id)
            return std::unexpected(invalid_database("A GZF ChainedBuffer prefix is free or has a mismatched ID"));
        std::vector<std::uint8_t> node(metadata.block_size - prefix.size());
        if (!read_at(input, offset + prefix.size(), node))
            return std::unexpected(io_error("Unable to read a GZF ChainedBuffer node"));
        return node;
    }

    /// Reads an exact physical file range without accepting a short read as valid source content.
    /// @param input File stream independently positioned by this helper.
    /// @param offset Absolute byte offset in the LocalBufferFile.
    /// @param destination Writable range receiving the requested bytes.
    /// @return True only when every destination byte was read.
    [[nodiscard]] static bool read_at(std::ifstream& input, std::uint64_t offset,
                                      std::span<std::uint8_t> destination) {
        if (offset > static_cast<std::uint64_t>(std::numeric_limits<std::streamoff>::max()))
            return false;
        // A previous short read sets fail/eof bits; clear them before repositioning for the next chain page.
        input.clear();
        input.seekg(static_cast<std::streamoff>(offset), std::ios::beg);
        if (!input)
            return false;
        input.read(reinterpret_cast<char*>(destination.data()), static_cast<std::streamsize>(destination.size()));
        return input.gcount() == static_cast<std::streamsize>(destination.size());
    }

    /// Decodes a big-endian 32-bit value from a checked four-byte range.
    /// @param bytes Four serialized bytes from a Ghidra node header or index entry.
    /// @return Unsigned bit pattern used for IDs, lengths, and flags.
    [[nodiscard]] static std::uint32_t read_u32(std::span<const std::uint8_t> bytes) noexcept {
        return (static_cast<std::uint32_t>(bytes[0]) << 24U) | (static_cast<std::uint32_t>(bytes[1]) << 16U) |
               (static_cast<std::uint32_t>(bytes[2]) << 8U) | static_cast<std::uint32_t>(bytes[3]);
    }

    /// Preserves a Ghidra signed buffer ID while reading its big-endian bit pattern.
    /// @param bytes Four-byte serialized signed ID.
    /// @return Signed ID including the -1 sparse/terminal sentinel.
    [[nodiscard]] static std::int32_t read_i32(std::span<const std::uint8_t> bytes) noexcept {
        return std::bit_cast<std::int32_t>(read_u32(bytes));
    }

    /// Creates a storage diagnostic for malformed buffer chains.
    /// @param message Bounded description of the failed invariant.
    /// @return Structured invalid-source error with compatible-source remediation.
    [[nodiscard]] static core::Error invalid_database(std::string message) {
        return core::Error::make(
            core::DiagnosticCode::resource_mismatch, std::move(message),
            "Open and save the source Program in a compatible Ghidra release, then retry migration.");
    }

    /// Creates a storage diagnostic for file-open and range-read failures.
    /// @param message Short I/O failure description.
    /// @return Structured I/O error suitable for the migration RPC response.
    [[nodiscard]] static core::Error io_error(std::string message) {
        return core::Error::make(core::DiagnosticCode::io_failure, std::move(message));
    }

    /// Maximum data length of one Ghidra ChainedBuffer as declared by DBBuffer's signed int size.
    static constexpr std::uint32_t maximum_buffer_size{0x7fffffffU};
    /// Physical LocalBufferFile prefix containing allocation state and buffer ID.
    static constexpr std::size_t buffer_file_prefix_size{5U};
    /// ChainedBuffer node value used for a buffer-index page.
    static constexpr std::uint8_t index_node_type{8U};
    /// ChainedBuffer node value used for a data page.
    static constexpr std::uint8_t data_node_type{9U};
    /// First field offset after a Ghidra data-node type and length field.
    static constexpr std::size_t unindexed_data_offset{5U};
    /// First field offset after a Ghidra indexed data-node type.
    static constexpr std::size_t indexed_data_offset{1U};
    /// First chained index ID field follows type, encoded length, and successor ID.
    static constexpr std::size_t index_entries_offset{9U};
    /// Next-index buffer ID offset in an index-node payload.
    static constexpr std::size_t index_next_id_offset{5U};
    /// The high length bit indicates per-buffer XOR encoding; the remaining bits carry byte count.
    static constexpr std::uint32_t xor_flag{0x80000000U};
    /// Mask leaving only the ChainedBuffer logical size after removing the XOR flag.
    static constexpr std::uint32_t size_mask{0x7fffffffU};
    /// Ghidra's fixed ChainedBuffer XOR mask, indexed from each data-node-local offset.
    static constexpr std::array<std::uint8_t, 128U> xor_mask{
        0x59,0xea,0x67,0x23,0xda,0xb8,0x00,0xb8,0xc3,0x48,0xdd,0x8b,0x21,0xd6,0x94,0x78,
        0x35,0xab,0x2b,0x7e,0xb2,0x4f,0x82,0x4e,0x0e,0x16,0xc4,0x57,0x12,0x8e,0x7e,0xe6,
        0xb6,0xbd,0x56,0x91,0x57,0x72,0xe6,0x91,0xdc,0x52,0x2e,0xf2,0x1a,0xb7,0xd6,0x6f,
        0xda,0xde,0xe8,0x48,0xb1,0xbb,0x50,0x6f,0xf4,0xdd,0x11,0xee,0xf2,0x67,0xfe,0x48,
        0x8d,0xae,0x69,0x1a,0xe0,0x26,0x8c,0x24,0x8e,0x17,0x76,0x51,0xe2,0x60,0xd7,0xe6,
        0x83,0x65,0xd5,0xf0,0x7f,0xf2,0xa0,0xd6,0x4b,0xbd,0x24,0xd8,0xab,0xea,0x9e,0xa6,
        0x48,0x94,0x3e,0x7b,0x2c,0xf4,0xce,0xdc,0x69,0x11,0xf8,0x3c,0xa7,0x3f,0x5d,0x77,
        0x94,0x3f,0xe4,0x8e,0x48,0x20,0xdb,0x56,0x32,0xc1,0x87,0x01,0x2e,0xe3,0x7f,0x40};
};

} // namespace recode::services::migrators::ghidra::gzf
