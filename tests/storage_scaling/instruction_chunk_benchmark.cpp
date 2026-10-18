// Module purpose: Measures compact instruction-record layouts and raw/LZ4/Zstandard object-pack behavior against
// deterministic synthetic boundaries and instructions decoded from this benchmark's own PE image.
import std;
import recode.core;
import recode.runtime.storage.listing.instruction_chunk;
import recode.runtime.storage.objects.store;
import recode.tests.storage_scaling.windows_metrics;
import pe_loader;
import sleigh_runtime;

namespace {

namespace core = recode::core;
namespace listing = recode::runtime::storage::listing;
namespace objects = recode::runtime::storage::objects;
namespace pe = ::pe;
namespace windows_metrics = recode::tests::storage_scaling::windows_metrics;

/// Holds one aligned test workload and its already canonical serialized instruction chunk.
struct BenchmarkDataset final {
    /// Stable output label and isolated object-store directory component.
    std::string name;
    /// Address-scope base used to compare relative-offset record layouts.
    std::uint64_t scope_start{};
    /// Canonical instruction boundaries passed to the layout microbenchmarks.
    std::vector<listing::InstructionChunkRecord> records;
    /// Exact version-two listing bytes used by the object-store codec measurements.
    std::vector<std::byte> canonical_bytes;
};

/// Reports an encoded representation's size and encode/decode timing.
struct LayoutMeasurement final {
    /// Stable label for the wire-layout dimensions compared by this measurement.
    std::string name;
    /// Number of instruction starts and lengths scanned in this layout.
    std::size_t instruction_count{};
    /// Number of bytes used for relative starts and lengths without metadata or compression.
    std::size_t encoded_bytes{};
    /// Wall time spent producing the candidate row representation.
    double encode_milliseconds{};
    /// Wall time spent sequentially decoding and checking every candidate row.
    double scan_milliseconds{};
    /// Deterministic folded value that makes a complete successful scan observable.
    std::uint64_t decoded_checksum{};
};

/// Reports one independently compressed object-pack measurement for one dataset and codec.
struct CodecMeasurement final {
    /// Stable dataset label used in the JSON output.
    std::string dataset;
    /// Raw, LZ4, or Zstandard codec label.
    std::string codec;
    /// Number of compact logical instruction records encoded in the chunk.
    std::size_t instruction_count{};
    /// Uncompressed canonical instruction-chunk bytes.
    std::size_t plain_bytes{};
    /// Object pack bytes including the versioned header, indexes, checksums, and encoded segments.
    std::uint64_t stored_bytes{};
    /// NTFS or target-volume allocated file bytes for the published pack.
    std::uint64_t allocated_bytes{};
    /// Independently decodable physical object-store segment count.
    std::uint64_t segment_count{};
    /// Wall time from streamed source open through verified atomic object publication.
    double write_milliseconds{};
    /// Wall time to read, replace one record, serialize, and publish a changed immutable scope.
    double update_milliseconds{};
    /// Stored bytes in the separately published replacement scope object.
    std::uint64_t updated_pack_bytes{};
    /// Wall time to verify all segment checksums and the whole-object digest.
    double verify_milliseconds{};
    /// Median and 95th percentile latency for deterministic 64-byte random range reads.
    double random_read_p50_microseconds{};
    double random_read_p95_microseconds{};
    /// Wall time for one complete sequential range read and byte-for-byte comparison.
    double sequential_read_milliseconds{};
    /// Process resident memory sample after the current codec workload.
    std::uint64_t working_set_bytes{};
    /// Process peak resident memory since benchmark launch, as reported by PSAPI.
    std::uint64_t peak_working_set_bytes{};
};

/// Holds one candidate row's scope-relative start and variable architecture length.
struct LayoutRow final {
    /// Unsigned byte offset relative to the fixed logical scope start.
    std::uint32_t offset{};
    /// Exact encoded length; the fixture deliberately includes values greater than one byte.
    std::uint32_t length{};
    /// Allows each layout scan to prove it reconstructed the exact source offset/length sequence.
    friend bool operator==(const LayoutRow&, const LayoutRow&) = default;
};

/// Appends a canonical unsigned LEB128 value for the delta-layout candidates.
/// @param output Destination bytes for the minimal variable-width encoding.
/// @param value Unsigned value to append in shortest form.
void append_varuint(std::vector<std::byte>& output, std::uint64_t value) {
    do {
        auto byte = static_cast<std::uint8_t>(value & 0x7fU);
        value >>= 7U;
        if (value != 0U)
            byte |= 0x80U;
        output.push_back(static_cast<std::byte>(byte));
    } while (value != 0U);
}

/// Appends a fixed-width little-endian 32-bit value for the bounded-offset candidates.
/// @param output Destination bytes for the fixed-width field.
/// @param value Unsigned scope-relative offset or instruction length.
void append_u32(std::vector<std::byte>& output, std::uint32_t value) {
    for (std::size_t byte{}; byte < sizeof(value); ++byte)
        output.push_back(static_cast<std::byte>((value >> (byte * 8U)) & 0xffU));
}

/// Reads one bounded little-endian 32-bit field from a benchmark-owned layout buffer.
/// @param bytes Complete candidate layout.
/// @param offset Cursor advanced only when four bytes remain.
/// @param value Destination field populated on success.
/// @return True when all four bytes were available.
[[nodiscard]] bool read_u32(std::span<const std::byte> bytes, std::size_t& offset, std::uint32_t& value) {
    if (offset > bytes.size() || sizeof(value) > bytes.size() - offset)
        return false;
    value = 0U;
    for (std::size_t byte{}; byte < sizeof(value); ++byte)
        value |= static_cast<std::uint32_t>(std::to_integer<std::uint8_t>(bytes[offset + byte])) << (byte * 8U);
    offset += sizeof(value);
    return true;
}

/// Reads a minimal unsigned LEB128 value from a benchmark-owned layout buffer.
/// @param bytes Complete candidate layout.
/// @param offset Cursor advanced across one complete value only.
/// @param value Destination for the decoded nonnegative number.
/// @return True when the value is complete and fits in 64 bits.
[[nodiscard]] bool read_varuint(std::span<const std::byte> bytes, std::size_t& offset, std::uint64_t& value) {
    value = 0U;
    std::uint32_t shift{};
    for (std::size_t count{}; count < 10U; ++count) {
        if (offset >= bytes.size())
            return false;
        const auto byte = std::to_integer<std::uint8_t>(bytes[offset++]);
        const auto payload = static_cast<std::uint64_t>(byte & 0x7fU);
        if (shift >= 64U || payload > (std::numeric_limits<std::uint64_t>::max() >> shift))
            return false;
        value |= payload << shift;
        if ((byte & 0x80U) == 0U)
            return count == 0U || payload != 0U;
        shift += 7U;
    }
    return false;
}

/// Encodes scope-relative starts and lengths as delta/fixed-width AoS/SoA candidates.
/// @param rows Sorted instruction boundaries with starts relative to one 16 KiB scope.
/// @param name Candidate layout name whose prefix determines record and column organization.
/// @return Candidate bytes in deterministic little-endian or minimal-varint order.
[[nodiscard]] std::vector<std::byte> encode_layout(std::span<const LayoutRow> rows, std::string_view name) {
    const bool delta = name.starts_with("delta-");
    const bool structure_of_arrays = name.ends_with("-soa");
    std::vector<std::byte> bytes;
    bytes.reserve(rows.size() * (delta ? 4U : 8U));
    std::uint32_t previous_offset{};
    if (structure_of_arrays) {
        for (const auto& row : rows) {
            if (delta)
                append_varuint(bytes, row.offset - previous_offset);
            else
                append_u32(bytes, row.offset);
            previous_offset = row.offset;
        }
        for (const auto& row : rows) {
            if (delta)
                append_varuint(bytes, row.length);
            else
                append_u32(bytes, row.length);
        }
        return bytes;
    }
    for (const auto& row : rows) {
        if (delta)
            append_varuint(bytes, row.offset - previous_offset);
        else
            append_u32(bytes, row.offset);
        if (delta)
            append_varuint(bytes, row.length);
        else
            append_u32(bytes, row.length);
        previous_offset = row.offset;
    }
    return bytes;
}

/// Decodes one benchmark candidate layout while checking fixed field bounds and complete consumption.
/// @param bytes Candidate bytes returned by `encode_layout`.
/// @param row_count Expected number of starts and lengths.
/// @param name Layout label that selects delta/fixed-width AoS/SoA parsing.
/// @return Reconstructed rows, or a diagnostic string for malformed benchmark bytes.
[[nodiscard]] std::expected<std::vector<LayoutRow>, std::string>
decode_layout(std::span<const std::byte> bytes, std::size_t row_count, std::string_view name) {
    const bool delta = name.starts_with("delta-");
    const bool structure_of_arrays = name.ends_with("-soa");
    std::vector<LayoutRow> rows(row_count);
    std::size_t cursor{};
    std::uint64_t previous_offset{};
    /// Keeps fixed and variable-width reads on one bounded cursor while retaining 64-bit overflow checks.
    /// @param value Decoded unsigned field; callers narrow it only after applying the field's own bound.
    /// @param is_delta True for minimal LEB128, false for the fixed little-endian 32-bit candidate.
    const auto read_field = [&](std::uint64_t& value, bool is_delta) -> bool {
        if (is_delta)
            return read_varuint(bytes, cursor, value);
        std::uint32_t fixed{};
        if (!read_u32(bytes, cursor, fixed))
            return false;
        value = fixed;
        return true;
    };
    if (structure_of_arrays) {
        for (auto& row : rows) {
            std::uint64_t encoded{};
            if (!read_field(encoded, delta))
                return std::unexpected("Candidate offset column is truncated");
            if (delta) {
                previous_offset += encoded;
                if (previous_offset > std::numeric_limits<std::uint32_t>::max())
                    return std::unexpected("Candidate delta offset exceeds its scope-relative width");
                row.offset = static_cast<std::uint32_t>(previous_offset);
            } else {
                if (encoded > std::numeric_limits<std::uint32_t>::max())
                    return std::unexpected("Candidate fixed offset exceeds its scope-relative width");
                row.offset = static_cast<std::uint32_t>(encoded);
            }
        }
        for (auto& row : rows) {
            std::uint64_t length{};
            if (!read_field(length, delta) || length > std::numeric_limits<std::uint32_t>::max())
                return std::unexpected("Candidate length column is truncated");
            row.length = static_cast<std::uint32_t>(length);
        }
    } else {
        for (auto& row : rows) {
            std::uint64_t encoded{};
            if (!read_field(encoded, delta))
                return std::unexpected("Candidate row offset is truncated");
            if (delta) {
                previous_offset += encoded;
                if (previous_offset > std::numeric_limits<std::uint32_t>::max())
                    return std::unexpected("Candidate delta offset exceeds its scope-relative width");
                row.offset = static_cast<std::uint32_t>(previous_offset);
            } else {
                if (encoded > std::numeric_limits<std::uint32_t>::max())
                    return std::unexpected("Candidate fixed offset exceeds its scope-relative width");
                row.offset = static_cast<std::uint32_t>(encoded);
            }
            std::uint64_t length{};
            if (!read_field(length, delta) || length > std::numeric_limits<std::uint32_t>::max())
                return std::unexpected("Candidate row length is truncated");
            row.length = static_cast<std::uint32_t>(length);
        }
    }
    if (cursor != bytes.size())
        return std::unexpected("Candidate layout has trailing bytes after all rows were decoded");
    return rows;
}

/// Folds reconstructed offsets and lengths so optimized scans still consume and validate every row.
/// @param rows Fully decoded scope-relative instruction rows.
/// @return Stable 64-bit checksum for the observed row sequence.
[[nodiscard]] std::uint64_t row_checksum(std::span<const LayoutRow> rows) noexcept {
    std::uint64_t value{14695981039346656037ULL};
    for (const auto& row : rows) {
        value = (value ^ row.offset) * 1099511628211ULL;
        value = (value ^ row.length) * 1099511628211ULL;
    }
    return value;
}

/// Converts a timer interval into a millisecond value suitable for the emitted report.
/// @param start First steady-clock tick in the measured stage.
/// @param finish Final steady-clock tick in the measured stage.
/// @return Elapsed milliseconds without formatting or rounding.
[[nodiscard]] double elapsed_milliseconds(std::chrono::steady_clock::time_point start,
                                          std::chrono::steady_clock::time_point finish) {
    return std::chrono::duration<double, std::milli>(finish - start).count();
}

/// Converts a timer interval into a microsecond value for random range-read samples.
/// @param start First steady-clock tick in the measured read.
/// @param finish Final steady-clock tick in the measured read.
/// @return Elapsed microseconds without formatting or rounding.
[[nodiscard]] double elapsed_microseconds(std::chrono::steady_clock::time_point start,
                                          std::chrono::steady_clock::time_point finish) {
    return std::chrono::duration<double, std::micro>(finish - start).count();
}

/// Returns a deterministic percentile from sorted timer samples.
/// @param sorted_samples Nonempty ascending sample values.
/// @param percentile Percentile in the inclusive range from zero to one hundred.
/// @return Nearest-rank sample, or zero when the workload intentionally has no samples.
[[nodiscard]] double percentile(std::span<const double> sorted_samples, double percentile) {
    if (sorted_samples.empty())
        return 0.0;
    const auto rank = static_cast<std::size_t>(std::ceil(percentile / 100.0 * sorted_samples.size()));
    return sorted_samples[std::min(sorted_samples.size() - 1U, rank == 0U ? 0U : rank - 1U)];
}

/// Escapes text for deterministic UTF-8 JSON output without exposing machine-local path values.
/// @param value Arbitrary bounded benchmark label or output category.
/// @return JSON string contents without surrounding quote characters.
[[nodiscard]] std::string json_escape(std::string_view value) {
    std::string escaped;
    escaped.reserve(value.size());
    for (const auto character : value) {
        if (character == '"' || character == '\\') {
            escaped.push_back('\\');
            escaped.push_back(character);
        } else if (character == '\n')
            escaped += "\\n";
        else if (character == '\r')
            escaped += "\\r";
        else if (character == '\t')
            escaped += "\\t";
        else if (static_cast<unsigned char>(character) >= 0x20U)
            escaped.push_back(character);
    }
    return escaped;
}

/// Pins the compiled SLA content together with the adapter contract for reproducible PE re-decoding.
/// @param decoder Loaded x86-64 Sleigh runtime selected by this benchmark.
/// @return Versioned token whose SHA-256 suffix identifies the exact compiled specification.
[[nodiscard]] std::string instruction_chunk_decoder_fingerprint(const sleigh_runtime::Decoder& decoder) {
    return "recode-pe-map-v1-recode-sleigh-adapter-v1-sla-sha256-" + decoder.specification_fingerprint();
}

/// Builds a maximum-capacity synthetic scope with sparse non-default facts.
/// @return Deterministic dataset whose serialized form exercises the active chunk record-count limit.
[[nodiscard]] std::expected<BenchmarkDataset, std::string> make_synthetic_dataset() {
    constexpr std::uint64_t scope_start{0x300000000ULL};
    constexpr std::size_t instruction_count{listing::instruction_chunk_maximum_record_count};
    std::string input_identity{"synthetic-instruction-chunk-source-v1"};
    const auto input_digest = core::sha256_digest_hex(std::span<const std::uint8_t>{
        reinterpret_cast<const std::uint8_t*>(input_identity.data()), input_identity.size()});
    std::vector<listing::InstructionChunkContextInterval> contexts{
        {scope_start, scope_start + instruction_count / 2U - 1U, "primary", core::ProcessorContext{{{"mode", 1U}}}},
        {scope_start + instruction_count / 2U, scope_start + listing::instruction_chunk_scope_size - 1U, "primary",
         core::ProcessorContext{{{"mode", 2U}}}},
    };
    std::vector<listing::InstructionChunkRecord> records;
    records.reserve(instruction_count);
    for (std::size_t index{}; index < instruction_count; ++index) {
        listing::InstructionChunkRecord record;
        record.address_offset = scope_start + static_cast<std::uint64_t>(index);
        record.length = static_cast<std::uint32_t>(1U + (index % 4U));
        record.provenance = "synthetic:decode";
        record.context_interval_index = index < instruction_count / 2U ? 0U : 1U;
        if (index % 31U == 0U) {
            record.instruction_mask_override.assign(record.length, 0xffU);
            record.instruction_mask_override.back() = 0x7fU;
        }
        if (index % 1024U == 0U) {
            const auto tag = std::to_underlying(listing::InstructionChunkExtensionKind::unusual_flow_metadata);
            record.extensions.emplace_back(tag, std::vector<std::byte>{std::byte{0x01}, std::byte{0x02}});
            record.required_extension_tags.push_back(tag);
            record.flags = std::to_underlying(listing::InstructionChunkRecordFlag::unusual_flow);
        }
        records.push_back(std::move(record));
    }
    auto chunk = listing::InstructionChunk::create(
        {core::AddressSpaceId{"ram"}, "synthetic.image", scope_start,
         scope_start + listing::instruction_chunk_scope_size - 1U, "synthetic", "primary", input_digest,
         std::string(64U, 'b')},
        std::move(contexts), records);
    if (!chunk)
        return std::unexpected("Synthetic instruction chunk creation failed: " + chunk.error().message);
    const auto bytes = chunk->serialize();
    if (!bytes)
        return std::unexpected("Synthetic instruction chunk serialization failed: " + bytes.error().message);
    return BenchmarkDataset{"synthetic_16384", scope_start, std::move(records), std::move(*bytes)};
}

/// Loads and decodes an executable slice from this benchmark's own PE image as a real listing workload.
/// @return Real x86-64 instruction boundaries and canonical chunk bytes, or a load/decode diagnostic.
[[nodiscard]] std::expected<BenchmarkDataset, std::string> make_real_pe_dataset() {
    const auto image = pe::PeLoader::load_file(std::filesystem::path{RECODE_INSTRUCTION_CHUNK_BENCH_SELF_PATH});
    if (!image)
        return std::unexpected("Could not load the benchmark PE image: " + image.error().message);
    sleigh_runtime::Decoder decoder{sleigh_runtime::resolve_sla_path("x86-64.sla")};
    const auto input_digest = core::sha256_digest_hex(image->file_bytes());
    std::vector<listing::InstructionChunkRecord> records;
    std::uint64_t scope_start{};
    std::uint64_t slice_end{};
    bool found_executable_slice{};
    for (const auto& region : image->memory_regions()) {
        if (!region.executable || region.size < 2U)
            continue;
        scope_start = region.start - region.start % listing::instruction_chunk_scope_size;
        const auto scope_end = scope_start + listing::instruction_chunk_scope_size - 1U;
        slice_end = std::min(region.start + region.size - 1U, scope_end);
        const auto slice_size = slice_end - region.start + 1U;
        if (slice_size < 2U)
            continue;
        found_executable_slice = true;
        for (std::uint64_t offset{}; offset < slice_size;) {
            const auto available = std::min<std::uint64_t>(16U, slice_size - offset);
            const auto bytes = image->read_memory(region.start + offset, available);
            if (!bytes)
                return std::unexpected("Could not read the benchmark executable slice: " + bytes.error().message);
            const auto decoded = decoder.decode(region.start + offset, std::span<const std::uint8_t>{*bytes});
            if (!decoded || decoded->length == 0U || decoded->length > available) {
                ++offset;
                continue;
            }
            listing::InstructionChunkRecord record;
            record.address_offset = region.start + offset;
            record.length = static_cast<std::uint32_t>(decoded->length);
            record.provenance = "sleigh";
            if (!decoded->instruction_mask.empty() &&
                !std::ranges::all_of(decoded->instruction_mask, [](std::uint8_t value) { return value == 0xffU; }))
                record.instruction_mask_override = decoded->instruction_mask;
            records.push_back(std::move(record));
            offset += decoded->length;
        }
        if (!records.empty())
            break;
    }
    if (!found_executable_slice || records.empty())
        return std::unexpected("The benchmark executable contains no decodable x86-64 instructions in an aligned scope");
    auto chunk = listing::InstructionChunk::create(
        {core::AddressSpaceId{"ram"}, "benchmark.self", scope_start,
         scope_start + listing::instruction_chunk_scope_size - 1U, "sleigh", "primary", input_digest,
         instruction_chunk_decoder_fingerprint(decoder)},
        {}, records);
    if (!chunk)
        return std::unexpected("Real PE instruction chunk creation failed: " + chunk.error().message);
    const auto bytes = chunk->serialize();
    if (!bytes)
        return std::unexpected("Real PE instruction chunk serialization failed: " + bytes.error().message);
    return BenchmarkDataset{"real_pe_slice", scope_start, std::move(records), std::move(*bytes)};
}

/// Compares delta/fixed-width starts and array/column organization on one deterministic record sequence.
/// @param dataset Synthetic or decoder-produced scope used by this layout sweep.
/// @return Four validated layout measurements, or a consistency error if any row changes.
[[nodiscard]] std::expected<std::vector<LayoutMeasurement>, std::string>
measure_layouts(const BenchmarkDataset& dataset) {
    std::vector<LayoutRow> rows;
    rows.reserve(dataset.records.size());
    for (const auto& record : dataset.records) {
        if (record.address_offset < dataset.scope_start ||
            record.address_offset - dataset.scope_start > std::numeric_limits<std::uint32_t>::max())
            return std::unexpected("Instruction address does not fit the bounded fixed-width layout comparison");
        rows.push_back(LayoutRow{static_cast<std::uint32_t>(record.address_offset - dataset.scope_start),
                                 record.length});
    }
    constexpr std::array<std::string_view, 4U> names{"delta-aos", "fixed-aos", "delta-soa", "fixed-soa"};
    std::vector<LayoutMeasurement> result;
    result.reserve(names.size());
    for (const auto name : names) {
        const auto encode_start = std::chrono::steady_clock::now();
        const auto encoded = encode_layout(rows, name);
        const auto encode_finish = std::chrono::steady_clock::now();
        const auto scan_start = std::chrono::steady_clock::now();
        const auto decoded = decode_layout(encoded, rows.size(), name);
        const auto scan_finish = std::chrono::steady_clock::now();
        if (!decoded || *decoded != rows)
            return std::unexpected("Candidate layout failed its complete reconstruction check");
        result.push_back(LayoutMeasurement{std::string{name}, rows.size(), encoded.size(),
                                           elapsed_milliseconds(encode_start, encode_finish),
                                           elapsed_milliseconds(scan_start, scan_finish), row_checksum(*decoded)});
    }
    return result;
}

/// Returns a stable name for each object-store codec supported by the runtime.
/// @param codec Codec identifier selected for this immutable pack.
/// @return Lowercase JSON and output-directory label.
[[nodiscard]] std::string_view codec_name(objects::ObjectCodec codec) noexcept {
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

/// Measures full object publication, integrity verification, random range reads, and sequential reconstruction.
/// @param dataset Canonical synthetic or real-PE instruction chunk.
/// @param codec Independently compressed object-store codec under test.
/// @param run_directory Isolated build-tree directory dedicated to this dataset/codec pair.
/// @return Validated disk, timing, and memory metrics, or a clear I/O/integrity diagnostic.
[[nodiscard]] std::expected<CodecMeasurement, std::string>
measure_codec(const BenchmarkDataset& dataset, objects::ObjectCodec codec,
              const std::filesystem::path& run_directory) {
    objects::ObjectStoreOptions options;
    options.codec = codec;
    options.segment_size_bytes = 64U * 1024U;
    options.maximum_object_bytes = listing::instruction_chunk_maximum_serialized_bytes;
    options.maximum_read_range_bytes = listing::instruction_chunk_maximum_serialized_bytes;
    const auto store_root = run_directory / dataset.name / std::string{codec_name(codec)};
    const auto store = objects::ObjectStore::open(store_root, options);
    if (!store)
        return std::unexpected("Could not open the " + std::string{codec_name(codec)} + " pack store: " +
                               store.error().message);
    const std::string payload{reinterpret_cast<const char*>(dataset.canonical_bytes.data()),
                              dataset.canonical_bytes.size()};
    std::istringstream input{payload, std::ios::in | std::ios::binary};
    const auto write_start = std::chrono::steady_clock::now();
    const auto written = (*store)->write_stream("instruction-chunk", 2U, input);
    const auto write_finish = std::chrono::steady_clock::now();
    if (!written)
        return std::unexpected("Instruction object write failed: " + written.error().message);
    const auto verify_start = std::chrono::steady_clock::now();
    const auto verified = (*store)->verify(written->reference);
    const auto verify_finish = std::chrono::steady_clock::now();
    if (!verified)
        return std::unexpected("Instruction object verification failed: " + verified.error().message);

    const auto update_start = std::chrono::steady_clock::now();
    const auto prior_bytes = (*store)->read_range(written->reference, 0U, dataset.canonical_bytes.size());
    if (!prior_bytes)
        return std::unexpected("Could not read a chunk before its replacement benchmark: " +
                               prior_bytes.error().message);
    const auto prior_chunk = listing::InstructionChunk::deserialize(std::span<const std::byte>{
        reinterpret_cast<const std::byte*>(prior_bytes->data()), prior_bytes->size()});
    if (!prior_chunk || prior_chunk->records().empty())
        return std::unexpected("Could not reconstruct the chunk before its replacement benchmark");
    auto updated_records = prior_chunk->records();
    updated_records.front().provenance = "benchmark:update";
    updated_records.front().flags |= std::to_underlying(listing::InstructionChunkRecordFlag::user_defined);
    const auto updated_chunk = prior_chunk->replace_scope(std::move(updated_records));
    if (!updated_chunk)
        return std::unexpected("Logical scope replacement failed: " + updated_chunk.error().message);
    const auto updated_bytes = updated_chunk->serialize();
    if (!updated_bytes)
        return std::unexpected("Updated scope serialization failed: " + updated_bytes.error().message);
    const std::string updated_payload{reinterpret_cast<const char*>(updated_bytes->data()), updated_bytes->size()};
    std::istringstream updated_input{updated_payload, std::ios::in | std::ios::binary};
    const auto updated = (*store)->write_stream("instruction-chunk", 2U, updated_input);
    const auto update_finish = std::chrono::steady_clock::now();
    if (!updated || updated->reference.object_id == written->reference.object_id)
        return std::unexpected("Updated scope did not publish as a distinct immutable object");

    constexpr std::size_t random_sample_count{64U};
    const auto read_length = std::min<std::uint64_t>(64U, dataset.canonical_bytes.size());
    const auto maximum_offset = dataset.canonical_bytes.size() - static_cast<std::size_t>(read_length);
    std::mt19937_64 random{0x5ca1eULL + dataset.canonical_bytes.size()};
    std::vector<double> random_latencies;
    random_latencies.reserve(random_sample_count);
    for (std::size_t sample{}; sample < random_sample_count; ++sample) {
        const auto offset = maximum_offset == 0U ? 0U : random() % (maximum_offset + 1U);
        const auto read_start = std::chrono::steady_clock::now();
        const auto range = (*store)->read_range(written->reference, offset, read_length);
        const auto read_finish = std::chrono::steady_clock::now();
        if (!range || *range != payload.substr(static_cast<std::size_t>(offset),
                                               static_cast<std::size_t>(read_length)))
            return std::unexpected("Instruction object random range failed byte-for-byte reconstruction");
        random_latencies.push_back(elapsed_microseconds(read_start, read_finish));
    }
    std::ranges::sort(random_latencies);
    const auto sequential_start = std::chrono::steady_clock::now();
    const auto sequential = (*store)->read_range(written->reference, 0U, dataset.canonical_bytes.size());
    const auto sequential_finish = std::chrono::steady_clock::now();
    if (!sequential || *sequential != payload)
        return std::unexpected("Instruction object sequential scan failed byte-for-byte reconstruction");

    const auto digest = written->reference.object_id.value();
    const auto object_path = store_root / "instruction-chunk" / "v1" / digest.substr(0U, 2U) /
                             digest.substr(2U, 2U) / (digest + ".objpack");
    std::error_code size_error;
    const auto file_bytes = std::filesystem::file_size(object_path, size_error);
    if (size_error)
        return std::unexpected("Could not inspect the published instruction pack file size");
    const auto allocated = windows_metrics::allocated_file_bytes(object_path);
    if (!allocated)
        return std::unexpected("Could not measure the instruction pack allocation: " + allocated.error());
    const auto memory = windows_metrics::current_process_working_set();
    if (!memory)
        return std::unexpected("Could not sample process memory: " + memory.error());
    if (file_bytes != written->stored_byte_length)
        return std::unexpected("Object metadata does not match the published instruction pack file size");

    return CodecMeasurement{dataset.name,
                            std::string{codec_name(codec)},
                            dataset.records.size(),
                            dataset.canonical_bytes.size(),
                            written->stored_byte_length,
                            *allocated,
                            written->segment_count,
                            elapsed_milliseconds(write_start, write_finish),
                            elapsed_milliseconds(update_start, update_finish),
                            updated->stored_byte_length,
                            elapsed_milliseconds(verify_start, verify_finish),
                            percentile(random_latencies, 50.0),
                            percentile(random_latencies, 95.0),
                            elapsed_milliseconds(sequential_start, sequential_finish),
                            memory->current_bytes,
                            memory->peak_bytes};
}

/// Emits a reviewable JSON document with all layout and codec comparisons beneath the build tree.
/// @param output_path Destination JSON file selected by the current benchmark run.
/// @param layouts Four candidate row-layout results for each dataset.
/// @param codecs Raw/LZ4/Zstandard results for each dataset.
/// @param configuration CMake build configuration recorded for reproducibility.
/// @return True when the complete report was written and closed successfully.
[[nodiscard]] bool write_report(const std::filesystem::path& output_path,
                                const std::vector<std::pair<std::string, std::vector<LayoutMeasurement>>>& layouts,
                                const std::vector<CodecMeasurement>& codecs, std::string_view configuration) {
    std::ofstream output{output_path, std::ios::binary | std::ios::trunc};
    if (!output)
        return false;
    output << "{\n  \"format\": \"recode-instruction-chunk-benchmark-v1\",\n"
           << "  \"build_configuration\": \"" << json_escape(configuration) << "\",\n"
           << "  \"layout_comparison_scope\": \"record starts and lengths only; logical chunk metadata measured separately\",\n"
           << "  \"layouts\": [\n";
    bool first{true};
    for (const auto& [dataset, measurements] : layouts) {
        for (const auto& item : measurements) {
            if (!first)
                output << ",\n";
            first = false;
            output << "    {\"dataset\": \"" << json_escape(dataset) << "\", \"layout\": \""
                   << json_escape(item.name) << "\", \"instructions\": " << item.instruction_count
                   << ", \"encoded_bytes\": "
                   << item.encoded_bytes << ", \"encode_ms\": " << item.encode_milliseconds
                   << ", \"sequential_scan_ms\": " << item.scan_milliseconds
                   << ", \"decoded_checksum\": " << item.decoded_checksum << "}";
        }
    }
    output << "\n  ],\n  \"codecs\": [\n";
    for (std::size_t index{}; index < codecs.size(); ++index) {
        const auto& item = codecs[index];
        output << "    {\"dataset\": \"" << json_escape(item.dataset) << "\", \"codec\": \""
               << json_escape(item.codec) << "\", \"instructions\": " << item.instruction_count
               << ", \"plain_bytes\": " << item.plain_bytes << ", \"stored_bytes\": " << item.stored_bytes
               << ", \"allocated_bytes\": " << item.allocated_bytes << ", \"segments\": " << item.segment_count
               << ", \"write_ms\": " << item.write_milliseconds << ", \"update_ms\": "
               << item.update_milliseconds << ", \"updated_pack_bytes\": " << item.updated_pack_bytes
               << ", \"verify_ms\": "
               << item.verify_milliseconds << ", \"random_64b_reads\": 64, \"random_p50_us\": "
               << item.random_read_p50_microseconds << ", \"random_p95_us\": "
               << item.random_read_p95_microseconds << ", \"sequential_read_ms\": "
               << item.sequential_read_milliseconds << ", \"working_set_bytes\": " << item.working_set_bytes
               << ", \"peak_working_set_bytes\": " << item.peak_working_set_bytes << "}"
               << (index + 1U == codecs.size() ? "\n" : ",\n");
    }
    output << "  ]\n}\n";
    output.flush();
    return output.good();
}

/// Builds both workload families, measures four record layouts and three physical codecs, and writes one report.
/// @return Zero when every candidate reconstructs the same bytes, or non-zero after any validation or storage error.
[[nodiscard]] int run_benchmark() {
    auto synthetic = make_synthetic_dataset();
    if (!synthetic) {
        std::cerr << synthetic.error() << '\n';
        return 1;
    }
    auto real_pe = make_real_pe_dataset();
    if (!real_pe) {
        std::cerr << real_pe.error() << '\n';
        return 1;
    }
    std::vector<BenchmarkDataset> datasets;
    datasets.push_back(std::move(*synthetic));
    datasets.push_back(std::move(*real_pe));

    const std::filesystem::path output_root{RECODE_STORAGE_SCALE_OUTPUT_DIR};
    const auto run_id = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto run_directory = output_root / ("instruction-chunks-" + std::to_string(run_id));
    std::error_code directory_error;
    std::filesystem::create_directories(run_directory, directory_error);
    if (directory_error) {
        std::cerr << "Could not create the instruction chunk benchmark output directory\n";
        return 1;
    }

    std::vector<std::pair<std::string, std::vector<LayoutMeasurement>>> layout_results;
    std::vector<CodecMeasurement> codec_results;
    constexpr std::array codecs{objects::ObjectCodec::raw, objects::ObjectCodec::lz4_block,
                                objects::ObjectCodec::zstd_frame};
    for (const auto& dataset : datasets) {
        const auto layouts = measure_layouts(dataset);
        if (!layouts) {
            std::cerr << dataset.name << " layout benchmark failed: " << layouts.error() << '\n';
            return 1;
        }
        layout_results.emplace_back(dataset.name, std::move(*layouts));
        for (const auto codec : codecs) {
            const auto measured = measure_codec(dataset, codec, run_directory);
            if (!measured) {
                std::cerr << dataset.name << '/' << codec_name(codec) << " codec benchmark failed: "
                          << measured.error() << '\n';
                return 1;
            }
            codec_results.push_back(*measured);
        }
    }
    const auto report_path = run_directory / "instruction-chunk-benchmark.json";
    if (!write_report(report_path, layout_results, codec_results, RECODE_STORAGE_SCALE_BUILD_CONFIG)) {
        std::cerr << "Could not write the complete instruction chunk benchmark report\n";
        return 1;
    }
    for (const auto& dataset : datasets)
        std::cout << dataset.name << ": " << dataset.records.size() << " instructions, "
                  << dataset.canonical_bytes.size() << " canonical bytes\n";
    std::cout << "Instruction chunk benchmark report: " << report_path.generic_string() << '\n';
    return 0;
}

} // namespace

/// Runs the bounded standalone instruction-chunk comparison without changing production codec defaults.
/// @param argc Number of native process arguments; currently accepted for conventional executable entry points.
/// @param argv Native process argument vector, reserved for future explicit benchmark filters.
/// @return The benchmark result code; failures print one actionable English diagnostic to stderr.
int main(int argc, char** argv) {
    static_cast<void>(argc);
    static_cast<void>(argv);
    try {
        return run_benchmark();
    } catch (const std::exception& error) {
        std::cerr << "Instruction chunk benchmark stopped: " << error.what() << '\n';
        return 1;
    }
}
