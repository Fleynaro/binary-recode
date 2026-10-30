// Module purpose: This module defines a deterministic, address-scoped instruction listing format that stores only
// facts the pinned input and decoder cannot reproduce. Immutable object-store pages provide physical compression and
// random reads, while this logical format preserves exact instruction boundaries, candidate identity, and overrides.
export module recode.runtime.storage.listing.instruction_chunk;

import std;
import recode.core;
import recode.observability.telemetry;
import recode.runtime.storage.format_versions;

export namespace recode::runtime::storage::listing {

namespace core = recode::core;
namespace telemetry = recode::observability::telemetry;
namespace format_versions = recode::runtime::storage::format_versions;

/// Keeps independently replaceable listing scopes small enough for bounded cache admission on dense binaries.
inline constexpr std::uint32_t instruction_chunk_scope_size{16U * 1024U};
/// Bounds one record per byte-addressed start across the complete 16 KiB logical scope.
inline constexpr std::uint32_t instruction_chunk_maximum_record_count{instruction_chunk_scope_size};
/// Bounds the total number of processor context values copied from one untrusted chunk.
inline constexpr std::uint32_t instruction_chunk_maximum_context_value_count{100'000U};
/// Bounds a single encoded instruction while leaving room for architectures whose length exceeds one byte.
inline constexpr std::uint32_t instruction_chunk_maximum_instruction_length{1024U * 1024U};
/// Bounds the complete canonical chunk, including headers, context intervals, and sparse overrides.
inline constexpr std::uint64_t instruction_chunk_maximum_serialized_bytes{64ULL * 1024ULL * 1024ULL};
/// Bounds distinct dictionary text before fixed-width references are decoded or serialized.
inline constexpr std::uint64_t instruction_chunk_maximum_dictionary_bytes{16ULL * 1024ULL * 1024ULL};
/// Bounds expanded owned text so repeated dictionary values cannot multiply into unbounded memory.
inline constexpr std::uint64_t instruction_chunk_maximum_owned_text_bytes{16ULL * 1024ULL * 1024ULL};
/// Marks a record whose address context is represented by no interval in this chunk.
inline constexpr std::uint32_t instruction_chunk_no_context{std::numeric_limits<std::uint32_t>::max()};
/// Indicates that absent direct-flow extensions in this chunk mean the instruction has no projected direct edge.
inline constexpr std::uint16_t instruction_chunk_feature_compact_flow_projection{0x0001U};
/// Header feature bits understood by this reader; unknown bits fail closed instead of changing reducer behavior.
inline constexpr std::uint16_t instruction_chunk_supported_features{
    instruction_chunk_feature_compact_flow_projection};

/// Names stable facts that must be retained beside the instruction boundary record.
enum class InstructionChunkExtensionKind : std::uint16_t {
    operand_decode_override = 1U, ///< Decoder-specific operand facts that cannot be derived from pinned bytes.
    unusual_flow_metadata = 2U,   ///< Indirect or architecture-specific flow facts outside the normal decoder result.
    flow_override = 3U,           ///< Explicit project or analysis correction to decoded control flow.
    user_override = 4U,           ///< User-authored listing fact that must survive re-decoding.
    listing_projection_snapshot = 5U, ///< Exact typed listing fields used by current bounded query readers.
    listing_flow_projection_snapshot = 6U, ///< Compact flow facts used by the SQLite reference reducer.
};

/// Identifies a required semantic record property stored in the compact flags word.
enum class InstructionChunkRecordFlag : std::uint16_t {
    none = 0U,           ///< No caller-defined record flag is set.
    user_defined = 1U,   ///< The record boundary or a listing fact was created or changed by a user.
    disassembly_only = 2U, ///< The boundary is retained although the active decoder cannot recreate its meaning.
    ambiguous = 4U,      ///< This record belongs to an explicitly identified alternative decode group.
    unusual_flow = 8U,   ///< The record carries a non-standard flow extension that must be preserved.
};

/// Carries the logical identity and stable aligned address scope for one immutable chunk.
struct InstructionChunkHeader final {
    /// Address space that gives every 64-bit start offset its program meaning.
    core::AddressSpaceId address_space;
    /// Loaded module or image identity within that address space.
    std::string module_id;
    /// Inclusive aligned scope start; the complete scope remains representable at the end of uint64 address space.
    std::uint64_t scope_start{};
    /// Inclusive scope end, required to equal `scope_start + scope_size - 1` after checked arithmetic.
    std::uint64_t scope_end_inclusive{};
    /// Decoder or analysis producer identity used when the chunk was formed.
    std::string producer_id;
    /// Candidate identity shared by records that do not specify an alternative identity of their own.
    std::string candidate_identity;
    /// SHA-256 of the exact immutable input revision from which ordinary decoder output can be regenerated.
    std::string input_digest;
    /// Versioned fingerprint of the exact decoder rules and adapter semantics used for regeneration.
    std::string decoder_fingerprint;
    /// Optional chunk-level reader capabilities stored in the version-two header's feature word.
    std::uint16_t feature_flags{};
};

/// Stores processor-context state over one inclusive interval in the chunk's address scope.
struct InstructionChunkContextInterval final {
    /// First address whose decoder interpretation uses `context`.
    std::uint64_t start_offset{};
    /// Last address whose decoder interpretation uses `context`.
    std::uint64_t end_offset_inclusive{};
    /// Candidate identity for an alternative decode; empty applies to the header's candidate identity.
    std::string candidate_identity;
    /// Named processor values required to reproduce decoder output over this interval.
    core::ProcessorContext context;
};

/// Stores sparse non-derivable listing facts for one established instruction boundary.
struct InstructionChunkRecord final {
    /// Full unsigned program offset; serialization delta-codes it without truncating the containing 64-bit scope.
    std::uint64_t address_offset{};
    /// Exact encoded byte length, represented as a bounded variable-width integer rather than an assumed uint8.
    std::uint32_t length{};
    /// Meaningful record flags, with all currently reserved bits required to remain zero.
    std::uint16_t flags{};
    /// Processor-context interval used by this candidate, or `instruction_chunk_no_context` for default state.
    std::uint32_t context_interval_index{instruction_chunk_no_context};
    /// Candidate identity for this alternative decode; empty inherits the chunk header's candidate identity.
    std::string candidate_identity;
    /// Stable ambiguity group identity shared by overlapping alternative decodes; empty means unambiguous.
    std::string ambiguity_group_identity;
    /// Analysis or user provenance that cannot be recovered from an ordinary decoder result.
    std::string provenance;
    /// Exact non-default instruction bit mask; empty means the pinned input and decoder fingerprint can regenerate it.
    std::vector<std::uint8_t> instruction_mask_override;
    /// Ordered typed extension facts whose payload format is defined by its tag and owning producer.
    std::vector<std::pair<std::uint16_t, std::vector<std::byte>>> extensions;
    /// Tags whose semantics are mandatory; unknown required tags fail closed during version-two decoding.
    std::vector<std::uint16_t> required_extension_tags;
};

namespace detail {

/// Reads little-endian bytes from a bounded view without advancing after a truncated value.
class ChunkReader final {
public:
    /// Binds the reader to one immutable prefix, body, or extension payload.
    /// @param bytes Complete bounded byte view to inspect.
    explicit ChunkReader(std::span<const std::byte> bytes) : bytes_(bytes) {}

    /// Reads an unsigned integer in canonical little-endian wire order.
    /// @tparam Integer Unsigned integer type whose width is fixed by version two.
    /// @param value Destination populated only when the complete value is available.
    /// @return True when the value was read and the cursor advanced.
    template <typename Integer> [[nodiscard]] bool integer(Integer& value) {
        static_assert(std::is_unsigned_v<Integer>);
        if (position_ > bytes_.size() || sizeof(Integer) > bytes_.size() - position_)
            return false;
        value = 0U;
        for (std::size_t index{}; index < sizeof(Integer); ++index)
            value |= static_cast<Integer>(std::to_integer<unsigned char>(bytes_[position_ + index])) << (index * 8U);
        position_ += sizeof(Integer);
        return true;
    }

    /// Reads a canonical unsigned LEB128 value with an explicit width bound.
    /// @param value Destination receiving the decoded value.
    /// @param maximum Maximum representable value allowed by the current field contract.
    /// @return True for a complete minimal encoding no greater than `maximum`.
    [[nodiscard]] bool varuint(std::uint64_t& value, std::uint64_t maximum) {
        value = 0U;
        std::uint32_t shift{};
        std::size_t count{};
        std::uint8_t byte{};
        do {
            if (!integer(byte) || count == 10U || shift >= 64U)
                return false;
            const auto payload = static_cast<std::uint64_t>(byte & 0x7fU);
            if (payload > (std::numeric_limits<std::uint64_t>::max() >> shift))
                return false;
            value |= payload << shift;
            ++count;
            if ((byte & 0x80U) == 0U)
                break;
            shift += 7U;
        } while (true);
        if (count > 1U && (byte & 0x7fU) == 0U)
            return false;
        return value <= maximum;
    }

    /// Reads an exact text field after its checked length has been decoded.
    /// @param value Destination receiving the bytes without locale conversion.
    /// @param maximum Maximum accepted field length in bytes.
    /// @return True when the full field is available and within its bound.
    [[nodiscard]] bool text(std::string& value, std::size_t maximum) {
        std::uint16_t length{};
        if (!integer(length) || length > maximum || length > remaining())
            return false;
        value.assign(reinterpret_cast<const char*>(bytes_.data() + position_), length);
        position_ += length;
        return true;
    }

    /// Reads exactly `length` bytes as an owned bounded extension or mask payload.
    /// @param length Number of bytes to copy after applying the caller's bound.
    /// @param maximum Maximum accepted payload length.
    /// @param value Destination receiving the owned byte range.
    /// @return True when the complete range is available and within its bound.
    [[nodiscard]] bool blob(std::uint64_t length, std::uint64_t maximum, std::vector<std::byte>& value) {
        if (length > maximum || length > remaining())
            return false;
        value.assign(bytes_.begin() + static_cast<std::ptrdiff_t>(position_),
                     bytes_.begin() + static_cast<std::ptrdiff_t>(position_ + static_cast<std::size_t>(length)));
        position_ += static_cast<std::size_t>(length);
        return true;
    }

    /// Returns a bounded subview and advances only when the complete requested range is present.
    /// @param length Number of bytes requested from the current position.
    /// @param value Destination receiving a borrowed view into the original reader bytes.
    /// @return True when the complete subview was available.
    [[nodiscard]] bool view(std::size_t length, std::span<const std::byte>& value) {
        if (length > remaining())
            return false;
        value = bytes_.subspan(position_, length);
        position_ += length;
        return true;
    }

    /// Returns the number of bytes not yet consumed by checked reads.
    /// @return Remaining bytes in this immutable reader view.
    [[nodiscard]] std::size_t remaining() const noexcept {
        return bytes_.size() - position_;
    }

    /// Returns the current byte cursor for stable checksum and range calculations.
    /// @return Offset of the next unread byte.
    [[nodiscard]] std::size_t position() const noexcept {
        return position_;
    }

private:
    /// Complete immutable range being parsed.
    std::span<const std::byte> bytes_;
    /// Offset of the next byte to consume.
    std::size_t position_{};
};

/// Appends a fixed-width unsigned integer in the format's canonical little-endian byte order.
/// @tparam Integer Unsigned integer type with a stable version-two width.
/// @param output Byte vector receiving the encoded value.
/// @param value Numeric field to encode without relying on host byte order.
template <typename Integer> void append_integer(std::vector<std::byte>& output, Integer value) {
    static_assert(std::is_unsigned_v<Integer>);
    for (std::size_t index{}; index < sizeof(Integer); ++index)
        output.push_back(static_cast<std::byte>((value >> (index * 8U)) & static_cast<Integer>(0xffU)));
}

/// Appends a minimal unsigned LEB128 value used for bounded starts and variable-width lengths.
/// @param output Byte vector receiving the encoded value.
/// @param value Nonnegative value to encode in the shortest representation.
void append_varuint(std::vector<std::byte>& output, std::uint64_t value) {
    do {
        auto byte = static_cast<std::uint8_t>(value & 0x7fU);
        value >>= 7U;
        if (value != 0U)
            byte |= 0x80U;
        output.push_back(static_cast<std::byte>(byte));
    } while (value != 0U);
}

/// Returns the exact byte width of the minimal unsigned LEB128 encoding used for preflight sizing.
/// @param value Nonnegative number encoded by `append_varuint`.
/// @return Number of bytes that encoding will append.
[[nodiscard]] std::size_t varuint_size(std::uint64_t value) noexcept {
    std::size_t size{1U};
    while (value >= 0x80U) {
        value >>= 7U;
        ++size;
    }
    return size;
}

/// Appends bounded text bytes with a little-endian 16-bit length prefix.
/// @param output Byte vector receiving the text field.
/// @param value Text that must remain below the manifest format's field bound.
/// @return True when the field was encoded; false when it exceeds the format's 16-bit length.
[[nodiscard]] bool append_text(std::vector<std::byte>& output, std::string_view value) {
    constexpr auto payload_limit = static_cast<std::size_t>(instruction_chunk_maximum_serialized_bytes - 64U);
    if (value.size() > std::numeric_limits<std::uint16_t>::max() || output.size() > payload_limit ||
        sizeof(std::uint16_t) + value.size() > payload_limit - output.size())
        return false;
    append_integer(output, static_cast<std::uint16_t>(value.size()));
    const auto* first = reinterpret_cast<const std::byte*>(value.data());
    output.insert(output.end(), first, first + value.size());
    return true;
}

/// Returns true when a content fingerprint contains exactly 64 lowercase hexadecimal characters.
/// @param digest Candidate source or decoder SHA-256 identity.
/// @return True for a canonical version-two SHA-256 text form.
[[nodiscard]] bool valid_sha256(std::string_view digest) noexcept {
    return digest.size() == 64U && std::ranges::all_of(digest, [](char value) {
               return (value >= '0' && value <= '9') || (value >= 'a' && value <= 'f');
           });
}

/// Accepts plain SHA-256 or the existing versioned adapter token whose suffix is a SHA-256 digest.
/// @param fingerprint Decoder identity recorded by the chunk producer.
/// @return True when the fingerprint is bounded and its content identity is a canonical lowercase digest.
[[nodiscard]] bool valid_decoder_fingerprint(std::string_view fingerprint) noexcept {
    if (valid_sha256(fingerprint))
        return true;
    constexpr std::size_t digest_bytes{64U};
    return fingerprint.size() > digest_bytes && fingerprint.size() <= 256U &&
           valid_sha256(fingerprint.substr(fingerprint.size() - digest_bytes));
}

/// Adds one owned text field to a cumulative checked-allocation budget.
/// @param bytes Current expanded text byte count.
/// @param value Text copied into one header, interval, or record value.
/// @return True when the addition remains within the version-two owned-text bound.
[[nodiscard]] bool add_owned_text_bytes(std::uint64_t& bytes, std::string_view value) noexcept {
    if (value.size() > instruction_chunk_maximum_owned_text_bytes ||
        bytes > instruction_chunk_maximum_owned_text_bytes - value.size())
        return false;
    bytes += value.size();
    return true;
}

/// Hashes an exact immutable byte span without materializing a second text buffer.
/// @param bytes Complete prefix or serialized object bytes to fingerprint.
/// @return Canonical lowercase SHA-256 text.
[[nodiscard]] std::string digest(std::span<const std::byte> bytes) {
    return core::sha256_digest_hex(std::span<const std::uint8_t>{
        reinterpret_cast<const std::uint8_t*>(bytes.data()), bytes.size()});
}

/// Orders records canonically so equal starts keep alternatives deterministic across producer iteration order.
/// @param left First candidate record.
/// @param right Second candidate record.
/// @return True when `left` precedes `right` in the version-two record order.
[[nodiscard]] bool record_less(const InstructionChunkRecord& left, const InstructionChunkRecord& right) {
    return std::tie(left.address_offset, left.candidate_identity, left.ambiguity_group_identity, left.provenance,
                    left.flags, left.context_interval_index, left.instruction_mask_override, left.extensions,
                    left.required_extension_tags) <
           std::tie(right.address_offset, right.candidate_identity, right.ambiguity_group_identity, right.provenance,
                    right.flags, right.context_interval_index, right.instruction_mask_override, right.extensions,
                    right.required_extension_tags);
}

/// Checks stable identity, scope arithmetic, and bounded field sizes before serialization or lookup.
/// @param header Candidate chunk identity supplied by the producer.
/// @return Success when all active-format header invariants hold.
[[nodiscard]] core::Result<void> validate_header(const InstructionChunkHeader& header) {
    constexpr auto maximum_string_bytes = 4096U;
    const auto expected_end = header.scope_start + static_cast<std::uint64_t>(instruction_chunk_scope_size - 1U);
    if (header.address_space.empty() || header.address_space.name().size() > maximum_string_bytes ||
        header.module_id.empty() || header.producer_id.empty() ||
        header.candidate_identity.empty() || header.module_id.size() > maximum_string_bytes ||
        header.producer_id.size() > maximum_string_bytes || header.candidate_identity.size() > maximum_string_bytes ||
        !valid_sha256(header.input_digest) || !valid_decoder_fingerprint(header.decoder_fingerprint) ||
        (header.feature_flags & static_cast<std::uint16_t>(~instruction_chunk_supported_features)) != 0U ||
        header.scope_start % instruction_chunk_scope_size != 0U ||
        header.scope_start > std::numeric_limits<std::uint64_t>::max() - (instruction_chunk_scope_size - 1U) ||
        header.scope_end_inclusive != expected_end)
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Instruction chunk identity or aligned scope is malformed"));
    return {};
}

/// Validates exact context interval ordering and values after canonicalization.
/// @param header Scope identity that bounds every interval.
/// @param intervals Context intervals supplied for this chunk.
/// @return Success when intervals are bounded, ordered, and unambiguous for each candidate.
[[nodiscard]] core::Result<void> validate_contexts(
    const InstructionChunkHeader& header, const std::vector<InstructionChunkContextInterval>& intervals) {
    if (intervals.size() > instruction_chunk_scope_size)
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Instruction chunk has too many processor-context intervals"));
    std::map<std::string_view, std::uint64_t, std::less<>> last_end_by_candidate;
    std::uint64_t total_context_values{};
    for (std::size_t index{}; index < intervals.size(); ++index) {
        const auto& interval = intervals[index];
        if (interval.start_offset < header.scope_start || interval.end_offset_inclusive > header.scope_end_inclusive ||
            interval.start_offset > interval.end_offset_inclusive || interval.context.values.size() > 4096U ||
            interval.candidate_identity.size() > 4096U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Instruction context interval exceeds its aligned scope"));
        if (index != 0U) {
            const auto& previous = intervals[index - 1U];
            if (std::tie(previous.start_offset, previous.end_offset_inclusive, previous.candidate_identity) >=
                std::tie(interval.start_offset, interval.end_offset_inclusive, interval.candidate_identity))
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Instruction context intervals are not uniquely sorted"));
        }
        const std::string_view candidate = interval.candidate_identity.empty() ? header.candidate_identity
                                                                                : interval.candidate_identity;
        const auto prior = last_end_by_candidate.find(candidate);
        if (prior != last_end_by_candidate.end() && interval.start_offset <= prior->second)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Context intervals overlap for the same decode candidate"));
        last_end_by_candidate.insert_or_assign(candidate, interval.end_offset_inclusive);
        if (interval.context.values.size() > instruction_chunk_maximum_context_value_count - total_context_values)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Instruction chunk exceeds its total processor-context value limit"));
        total_context_values += interval.context.values.size();
        for (std::size_t value_index{}; value_index < interval.context.values.size(); ++value_index) {
            const auto& [name, value] = interval.context.values[value_index];
            static_cast<void>(value);
            if (name.empty() || name.size() > 4096U ||
                (value_index != 0U && interval.context.values[value_index - 1U].first >= name))
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Processor context values are not canonical"));
        }
    }
    return {};
}

/// Bounds expanded text copied into one in-memory chunk independently from its dictionary wire size.
/// @param header Shared address, producer, source, and decoder identity strings.
/// @param contexts Candidate-specific processor intervals and register names.
/// @param records Per-boundary candidate identities, provenance, and ambiguity labels.
/// @return Success when all owned text remains within the 16 MiB version-two expansion budget.
[[nodiscard]] core::Result<void> validate_owned_text_budget(
    const InstructionChunkHeader& header, const std::vector<InstructionChunkContextInterval>& contexts,
    const std::vector<InstructionChunkRecord>& records) {
    std::uint64_t owned_text_bytes{};
    const std::array<std::string_view, 6U> header_text{
        header.address_space.name(), header.module_id, header.producer_id, header.candidate_identity,
        header.input_digest, header.decoder_fingerprint};
    for (const auto value : header_text)
        if (!add_owned_text_bytes(owned_text_bytes, value))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Instruction chunk owned text exceeds its 16 MiB bound"));
    for (const auto& context : contexts) {
        if (!add_owned_text_bytes(owned_text_bytes, context.candidate_identity))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Instruction chunk owned text exceeds its 16 MiB bound"));
        for (const auto& [name, value] : context.context.values) {
            static_cast<void>(value);
            if (!add_owned_text_bytes(owned_text_bytes, name))
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Instruction chunk owned text exceeds its 16 MiB bound"));
        }
    }
    for (const auto& record : records)
        if (!add_owned_text_bytes(owned_text_bytes, record.candidate_identity) ||
            !add_owned_text_bytes(owned_text_bytes, record.ambiguity_group_identity) ||
            !add_owned_text_bytes(owned_text_bytes, record.provenance))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Instruction chunk owned text exceeds its 16 MiB bound"));
    return {};
}

/// Validates the compact non-derivable fields attached to one decoded boundary.
/// @param header Chunk identity and scope contract.
/// @param context_count Number of canonical context intervals available to records.
/// @param record Candidate record being checked.
/// @return Success when lengths, indices, flags, masks, and extension tags are valid.
[[nodiscard]] core::Result<void> validate_record(const InstructionChunkHeader& header, std::size_t context_count,
                                                 const InstructionChunkRecord& record) {
    constexpr std::uint16_t allowed_flags{0x0fU};
    if (record.address_offset < header.scope_start || record.address_offset > header.scope_end_inclusive ||
        record.length == 0U || record.length > instruction_chunk_maximum_instruction_length ||
        static_cast<std::uint64_t>(record.length - 1U) > std::numeric_limits<std::uint64_t>::max() - record.address_offset ||
        (record.context_interval_index != instruction_chunk_no_context &&
         record.context_interval_index >= context_count) ||
        record.candidate_identity.size() > 4096U || record.ambiguity_group_identity.size() > 4096U ||
        record.provenance.empty() || record.provenance.size() > 4096U || (record.flags & ~allowed_flags) != 0U ||
        record.extensions.size() > 16U || record.required_extension_tags.size() > record.extensions.size())
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Instruction chunk record exceeds its format bounds"));
    if (!record.instruction_mask_override.empty()) {
        if (record.instruction_mask_override.size() != record.length ||
            std::ranges::all_of(record.instruction_mask_override, [](std::uint8_t byte) { return byte == 0xffU; }))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Instruction mask override must be exact and non-default"));
    }
    std::uint16_t previous_tag{};
    for (const auto& [tag, payload] : record.extensions) {
        if (tag == 0U || tag <= previous_tag || payload.size() > 1024U * 1024U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Instruction chunk extension tags or lengths are invalid"));
        previous_tag = tag;
    }
    if (!std::ranges::is_sorted(record.required_extension_tags) ||
        std::ranges::adjacent_find(record.required_extension_tags) != record.required_extension_tags.end())
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Required instruction extension tags are not uniquely sorted"));
    for (const auto required : record.required_extension_tags)
        if (std::ranges::none_of(record.extensions, [required](const auto& extension) {
                return extension.first == required;
            }))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Required instruction extension is absent from its record"));
    if (!record.ambiguity_group_identity.empty() &&
        (record.flags & std::to_underlying(InstructionChunkRecordFlag::ambiguous)) == 0U)
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Alternative decode identity requires the ambiguous-record flag"));
    if ((record.flags & std::to_underlying(InstructionChunkRecordFlag::ambiguous)) != 0U &&
        record.ambiguity_group_identity.empty())
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Ambiguous instruction records require a stable group identity"));
    return {};
}

} // namespace detail

/// Owns one immutable compact listing scope with checked lookup, overlap, range, and deterministic wire operations.
class InstructionChunk final {
public:
    /// Canonicalizes and validates one scope while remapping context indices and sorting candidate records.
    /// @param header Full address-space, module, input, decoder, producer, candidate, and aligned-scope identity.
    /// @param contexts Processor-context intervals used to reproduce candidate-specific decodes.
    /// @param records Established boundaries plus only non-derivable provenance, masks, and tagged overrides.
    /// @return Immutable queryable chunk, or a bound/order/identity diagnostic with no partial output.
    [[nodiscard]] static core::Result<InstructionChunk>
    create(InstructionChunkHeader header, std::vector<InstructionChunkContextInterval> contexts,
           std::vector<InstructionChunkRecord> records) {
        telemetry::Span span{"storage.instruction_chunk.create", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.storage.listing.record_count", static_cast<std::int64_t>(records.size()));
        if (const auto valid = detail::validate_header(header); !valid) {
            span.fail(valid.error(), "validate_header");
            return std::unexpected(valid.error());
        }
        if (records.size() > instruction_chunk_maximum_record_count) {
            auto error = core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Instruction chunk record count exceeds the 16 KiB scope capacity of 16,384 entries");
            span.fail(error, "validate_record_count");
            return std::unexpected(std::move(error));
        }
        std::vector<std::uint32_t> context_remap(contexts.size());
        for (auto& context : contexts) {
            std::ranges::sort(context.context.values, {}, &std::pair<std::string, std::uint64_t>::first);
            if (std::ranges::adjacent_find(context.context.values, {}, &std::pair<std::string, std::uint64_t>::first) !=
                context.context.values.end()) {
                auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                               "Processor context repeats a context-register name");
                span.fail(error, "canonicalize_context");
                return std::unexpected(std::move(error));
            }
        }
        std::vector<std::size_t> context_order(contexts.size());
        std::iota(context_order.begin(), context_order.end(), std::size_t{});
        std::ranges::sort(context_order, [&](std::size_t left, std::size_t right) {
            const auto& first = contexts[left];
            const auto& second = contexts[right];
            return std::tie(first.start_offset, first.end_offset_inclusive, first.candidate_identity) <
                   std::tie(second.start_offset, second.end_offset_inclusive, second.candidate_identity);
        });
        std::vector<InstructionChunkContextInterval> sorted_contexts;
        sorted_contexts.reserve(contexts.size());
        for (std::size_t new_index{}; new_index < context_order.size(); ++new_index) {
            context_remap[context_order[new_index]] = static_cast<std::uint32_t>(new_index);
            sorted_contexts.push_back(std::move(contexts[context_order[new_index]]));
        }
        for (auto& record : records) {
            if (record.context_interval_index != instruction_chunk_no_context) {
                if (record.context_interval_index >= context_remap.size()) {
                    auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                   "Instruction record refers to an absent context interval");
                    span.fail(error, "remap_context");
                    return std::unexpected(std::move(error));
                }
                record.context_interval_index = context_remap[record.context_interval_index];
            }
            std::ranges::sort(record.required_extension_tags);
        }
        std::ranges::sort(records, detail::record_less);
        if (const auto valid = detail::validate_contexts(header, sorted_contexts); !valid) {
            span.fail(valid.error(), "validate_contexts");
            return std::unexpected(valid.error());
        }
        for (std::size_t index{}; index < records.size(); ++index) {
            if (const auto valid = detail::validate_record(header, sorted_contexts.size(), records[index]); !valid) {
                span.fail(valid.error(), "validate_record");
                return std::unexpected(valid.error());
            }
            if (index != 0U && !detail::record_less(records[index - 1U], records[index])) {
                auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                               "Instruction chunk contains duplicate candidate records");
                span.fail(error, "validate_record_order");
                return std::unexpected(std::move(error));
            }
            const auto& record = records[index];
            if (record.context_interval_index != instruction_chunk_no_context) {
                const auto& interval = sorted_contexts[record.context_interval_index];
                const auto& candidate = record.candidate_identity.empty() ? header.candidate_identity
                                                                           : record.candidate_identity;
                if (record.address_offset < interval.start_offset || record.address_offset > interval.end_offset_inclusive ||
                    (!interval.candidate_identity.empty() && interval.candidate_identity != candidate)) {
                    auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                   "Instruction record is outside its selected processor-context interval");
                    span.fail(error, "validate_record_context");
                    return std::unexpected(std::move(error));
                }
            }
        }
        if (const auto valid = detail::validate_owned_text_budget(header, sorted_contexts, records); !valid) {
            span.fail(valid.error(), "validate_owned_text_budget");
            return std::unexpected(valid.error());
        }
        span.attribute("recode.storage.listing.context_interval_count",
                       static_cast<std::int64_t>(sorted_contexts.size()));
        span.result("created");
        return InstructionChunk{std::move(header), std::move(sorted_contexts), std::move(records)};
    }

    /// Serializes the immutable scope as canonical version-two little-endian bytes with a SHA-256 trailer.
    /// @return Deterministic bytes independent of input record or context ordering, or a size/allocation diagnostic.
    [[nodiscard]] core::Result<std::vector<std::byte>> serialize() const {
        telemetry::Span span{"storage.instruction_chunk.serialize", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.storage.listing.record_count", static_cast<std::int64_t>(records_.size()));
        try {
            std::set<std::string> dictionary_values;
            for (const auto& context : contexts_) {
                if (!context.candidate_identity.empty())
                    dictionary_values.insert(context.candidate_identity);
                for (const auto& [name, value] : context.context.values) {
                    static_cast<void>(value);
                    dictionary_values.insert(name);
                }
            }
            for (const auto& record : records_) {
                if (!record.candidate_identity.empty())
                    dictionary_values.insert(record.candidate_identity);
                if (!record.ambiguity_group_identity.empty())
                    dictionary_values.insert(record.ambiguity_group_identity);
                dictionary_values.insert(record.provenance);
            }
            if (dictionary_values.size() > 1'000'000U) {
                auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                               "Instruction chunk dictionary exceeds its entry bound");
                span.fail(error, "dictionary_bound");
                return std::unexpected(std::move(error));
            }
            std::uint64_t dictionary_wire_bytes{};
            for (const auto& value : dictionary_values) {
                const auto entry_bytes = sizeof(std::uint16_t) + value.size();
                if (value.size() > std::numeric_limits<std::uint16_t>::max() ||
                    entry_bytes > instruction_chunk_maximum_dictionary_bytes - dictionary_wire_bytes) {
                    auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                   "Instruction chunk dictionary exceeds its 16 MiB wire bound");
                    span.fail(error, "dictionary_bytes");
                    return std::unexpected(std::move(error));
                }
                dictionary_wire_bytes += entry_bytes;
            }
            std::vector<std::string> dictionary{dictionary_values.begin(), dictionary_values.end()};
            std::map<std::string, std::uint32_t, std::less<>> dictionary_index;
            for (std::size_t index{}; index < dictionary.size(); ++index)
                dictionary_index.emplace(dictionary[index], static_cast<std::uint32_t>(index));
            const auto string_index = [&dictionary_index](std::string_view value) -> std::uint32_t {
                if (value.empty())
                    return 0U;
                const auto found = dictionary_index.find(value);
                if (found == dictionary_index.end())
                    throw std::out_of_range("Instruction chunk string is missing from its canonical dictionary");
                return found->second + 1U;
            };

            std::vector<std::byte> output;
            output.reserve(std::min<std::size_t>(static_cast<std::size_t>(instruction_chunk_maximum_serialized_bytes),
                                                 128U + records_.size() * 24U));
            for (const char value : format_versions::instruction_chunk_magic)
                output.push_back(static_cast<std::byte>(static_cast<unsigned char>(value)));
            detail::append_integer(output, format_versions::instruction_chunk_binary_major);
            detail::append_integer(output, format_versions::instruction_chunk_binary_minor);
            detail::append_integer(output, static_cast<std::uint8_t>(1U));
            detail::append_integer(output, static_cast<std::uint8_t>(1U));
            detail::append_integer(output, header_.feature_flags);
            detail::append_integer(output, instruction_chunk_scope_size);
            detail::append_integer(output, header_.scope_start);
            detail::append_integer(output, header_.scope_end_inclusive);
            detail::append_integer(output, static_cast<std::uint32_t>(records_.size()));
            detail::append_integer(output, static_cast<std::uint32_t>(contexts_.size()));
            detail::append_integer(output, static_cast<std::uint32_t>(dictionary.size()));
            const auto body_length_offset = output.size();
            detail::append_integer(output, std::uint64_t{});
            if (!detail::append_text(output, header_.address_space.name()) ||
                !detail::append_text(output, header_.module_id) || !detail::append_text(output, header_.producer_id) ||
                !detail::append_text(output, header_.candidate_identity) || !detail::append_text(output, header_.input_digest) ||
                !detail::append_text(output, header_.decoder_fingerprint)) {
                auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                               "Instruction chunk header text exceeds its wire bound");
                span.fail(error, "header_text");
                return std::unexpected(std::move(error));
            }
            const auto body_offset = output.size();
            for (const auto& value : dictionary)
                if (!detail::append_text(output, value)) {
                    auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                   "Instruction chunk dictionary entry exceeds its wire bound");
                    span.fail(error, "dictionary_text");
                    return std::unexpected(std::move(error));
                }
            for (const auto& context : contexts_) {
                constexpr auto payload_limit = instruction_chunk_maximum_serialized_bytes - 64U;
                const auto context_bytes = 22U + context.context.values.size() * 12U;
                if (output.size() > payload_limit || context_bytes > payload_limit - output.size()) {
                    auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                   "Instruction chunk context intervals exceed the 64 MiB format limit");
                    span.fail(error, "context_bytes");
                    return std::unexpected(std::move(error));
                }
                detail::append_integer(output, context.start_offset);
                detail::append_integer(output, context.end_offset_inclusive);
                detail::append_integer(output, string_index(context.candidate_identity));
                detail::append_integer(output, static_cast<std::uint16_t>(context.context.values.size()));
                for (const auto& [name, value] : context.context.values) {
                    detail::append_integer(output, string_index(name));
                    detail::append_integer(output, value);
                }
            }
            std::uint64_t previous_address = header_.scope_start;
            for (const auto& record : records_) {
                constexpr auto payload_limit = instruction_chunk_maximum_serialized_bytes - 64U;
                const auto address_delta = record.address_offset - previous_address;
                const auto encoded_context_index = record.context_interval_index == instruction_chunk_no_context
                                                       ? 0U
                                                       : static_cast<std::uint64_t>(record.context_interval_index) + 1U;
                std::uint64_t encoded_record_bytes =
                    detail::varuint_size(address_delta) + detail::varuint_size(record.length) + sizeof(std::uint16_t) +
                    detail::varuint_size(encoded_context_index) +
                    detail::varuint_size(string_index(record.candidate_identity)) +
                    detail::varuint_size(string_index(record.ambiguity_group_identity)) +
                    detail::varuint_size(string_index(record.provenance)) +
                    detail::varuint_size(record.instruction_mask_override.size()) +
                    record.instruction_mask_override.size() + detail::varuint_size(record.extensions.size());
                for (const auto& [tag, payload] : record.extensions) {
                    static_cast<void>(tag);
                    encoded_record_bytes += sizeof(std::uint16_t) + sizeof(std::uint8_t) +
                                            detail::varuint_size(payload.size()) + payload.size();
                }
                if (output.size() > payload_limit || encoded_record_bytes > payload_limit - output.size()) {
                    auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                   "Instruction chunk records exceed the 64 MiB format limit");
                    span.fail(error, "record_bytes");
                    return std::unexpected(std::move(error));
                }
                detail::append_varuint(output, record.address_offset - previous_address);
                previous_address = record.address_offset;
                detail::append_varuint(output, record.length);
                detail::append_integer(output, record.flags);
                detail::append_varuint(output, encoded_context_index);
                detail::append_varuint(output, string_index(record.candidate_identity));
                detail::append_varuint(output, string_index(record.ambiguity_group_identity));
                detail::append_varuint(output, string_index(record.provenance));
                detail::append_varuint(output, record.instruction_mask_override.size());
                for (const auto byte : record.instruction_mask_override)
                    output.push_back(static_cast<std::byte>(byte));
                detail::append_varuint(output, record.extensions.size());
                for (const auto& [tag, payload] : record.extensions) {
                    detail::append_integer(output, tag);
                    detail::append_integer(output, static_cast<std::uint8_t>(
                        std::ranges::binary_search(record.required_extension_tags, tag) ? 1U : 0U));
                    detail::append_varuint(output, payload.size());
                    output.insert(output.end(), payload.begin(), payload.end());
                }
            }
            const auto body_length = output.size() - body_offset;
            for (std::size_t index{}; index < sizeof(std::uint64_t); ++index)
                output[body_length_offset + index] = static_cast<std::byte>((body_length >> (index * 8U)) & 0xffU);
            if (output.size() > instruction_chunk_maximum_serialized_bytes - 64U) {
                auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                               "Instruction chunk exceeds the 64 MiB canonical size limit");
                span.fail(error, "serialized_size");
                return std::unexpected(std::move(error));
            }
            const auto checksum = detail::digest(output);
            for (const char value : checksum)
                output.push_back(static_cast<std::byte>(static_cast<unsigned char>(value)));
            span.attribute("recode.storage.listing.byte_length", static_cast<std::int64_t>(output.size()));
            span.result("serialized");
            return output;
        } catch (const std::bad_alloc&) {
            auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                           "Instruction chunk serialization exceeded available memory");
            span.fail(error, "allocation");
            return std::unexpected(std::move(error));
        } catch (const std::exception&) {
            auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                           "Instruction chunk serialization failed its canonical value checks");
            span.fail(error, "canonical_value");
            return std::unexpected(std::move(error));
        }
    }

    /// Parses a bounded version-two chunk and rejects malformed, non-canonical, or integrity-failed input.
    /// @param bytes Complete canonical bytes returned by `serialize`; the view may contain untrusted file content.
    /// @return Validated immutable chunk, or a corruption, unsupported-version, size, or allocation diagnostic.
    [[nodiscard]] static core::Result<InstructionChunk> deserialize(std::span<const std::byte> bytes) {
        telemetry::Span span{"storage.instruction_chunk.deserialize", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.storage.listing.byte_length", static_cast<std::int64_t>(bytes.size()));
        const auto fail = [&span](std::string message, core::DiagnosticCode code = core::DiagnosticCode::event_corrupt)
            -> core::Result<InstructionChunk> {
            auto error = core::Error::make(code, std::move(message));
            span.fail(error, "validate_wire_format");
            return std::unexpected(std::move(error));
        };
        constexpr std::size_t minimum_size{8U + 2U + 2U + 1U + 1U + 2U + 4U + 8U + 8U + 4U + 4U + 4U + 8U + 12U};
        if (bytes.size() < minimum_size + 64U || bytes.size() > instruction_chunk_maximum_serialized_bytes)
            return fail("Instruction chunk is truncated or exceeds its 64 MiB format limit");
        try {
            detail::ChunkReader reader{bytes};
            std::span<const std::byte> magic;
            if (!reader.view(8U, magic))
                return fail("Instruction chunk magic is invalid");
            for (std::size_t index{}; index < format_versions::instruction_chunk_magic.size(); ++index)
                if (std::to_integer<unsigned char>(magic[index]) !=
                    static_cast<unsigned char>(format_versions::instruction_chunk_magic[index]))
                    return fail("Instruction chunk magic is invalid");
            std::uint16_t major{};
            std::uint16_t minor{};
            std::uint8_t endian{};
            std::uint8_t layout{};
            std::uint16_t reserved{};
            std::uint32_t scope_size{};
            InstructionChunkHeader header;
            std::uint32_t record_count{};
            std::uint32_t context_count{};
            std::uint32_t dictionary_count{};
            std::uint64_t body_size{};
            if (!reader.integer(major) || !reader.integer(minor) || !reader.integer(endian) || !reader.integer(layout) ||
                !reader.integer(reserved) || !reader.integer(scope_size) || !reader.integer(header.scope_start) ||
                !reader.integer(header.scope_end_inclusive) || !reader.integer(record_count) ||
                !reader.integer(context_count) || !reader.integer(dictionary_count) || !reader.integer(body_size))
                return fail("Instruction chunk fixed header is truncated");
            if (major != format_versions::instruction_chunk_binary_major ||
                minor > format_versions::instruction_chunk_binary_minor || endian != 1U || layout != 1U ||
                (minor == 0U && reserved != 0U) ||
                (reserved & static_cast<std::uint16_t>(~instruction_chunk_supported_features)) != 0U) {
                auto error = core::Error::make(
                    core::DiagnosticCode::unsupported,
                    "Instruction chunk version, byte order, or record layout is unsupported",
                    "Recreate the project from its primary inputs with the current runtime.");
                span.fail(error, "validate_wire_format");
                return std::unexpected(std::move(error));
            }
            if (scope_size != instruction_chunk_scope_size || record_count > instruction_chunk_maximum_record_count ||
                context_count > instruction_chunk_scope_size || dictionary_count > 1'000'000U ||
                body_size > instruction_chunk_maximum_serialized_bytes)
                return fail("Instruction chunk declares counts or bounds outside its version-two limits");
            std::string address_space;
            if (!reader.text(address_space, 4096U) || !reader.text(header.module_id, 4096U) ||
                !reader.text(header.producer_id, 4096U) || !reader.text(header.candidate_identity, 4096U) ||
                !reader.text(header.input_digest, 4096U) || !reader.text(header.decoder_fingerprint, 4096U))
                return fail("Instruction chunk identity fields are truncated or exceed their string bounds");
            header.address_space = core::AddressSpaceId{std::move(address_space)};
            header.feature_flags = reserved;
            std::uint64_t parsed_owned_text_bytes{};
            const std::array<std::string_view, 6U> parsed_header_text{
                header.address_space.name(), header.module_id, header.producer_id, header.candidate_identity,
                header.input_digest, header.decoder_fingerprint};
            for (const auto value : parsed_header_text)
                if (!detail::add_owned_text_bytes(parsed_owned_text_bytes, value))
                    return fail("Instruction chunk header text exceeds its expanded allocation bound");
            if (body_size > reader.remaining() || body_size + 64U != reader.remaining())
                return fail("Instruction chunk body length does not match its complete byte extent");
            std::span<const std::byte> body;
            std::span<const std::byte> checksum_bytes;
            if (!reader.view(static_cast<std::size_t>(body_size), body) || !reader.view(64U, checksum_bytes) ||
                reader.remaining() != 0U)
                return fail("Instruction chunk body or checksum is truncated");
            std::string checksum;
            checksum.reserve(64U);
            for (const auto value : checksum_bytes)
                checksum.push_back(static_cast<char>(std::to_integer<unsigned char>(value)));
            if (!detail::valid_sha256(checksum) || detail::digest(bytes.first(bytes.size() - 64U)) != checksum)
                return fail("Instruction chunk failed its complete SHA-256 checksum");

            detail::ChunkReader body_reader{body};
            std::vector<std::string> dictionary;
            dictionary.reserve(dictionary_count);
            std::uint64_t parsed_dictionary_wire_bytes{};
            for (std::uint32_t index{}; index < dictionary_count; ++index) {
                std::string value;
                if (!body_reader.text(value, 4096U) || value.empty() ||
                    (index != 0U && dictionary.back() >= value))
                    return fail("Instruction chunk string dictionary is truncated or not canonical");
                const auto entry_bytes = sizeof(std::uint16_t) + value.size();
                if (entry_bytes > instruction_chunk_maximum_dictionary_bytes - parsed_dictionary_wire_bytes)
                    return fail("Instruction chunk dictionary exceeds its 16 MiB wire bound");
                parsed_dictionary_wire_bytes += entry_bytes;
                dictionary.push_back(std::move(value));
            }
            std::vector<bool> dictionary_used(dictionary_count, false);
            const auto indexed_string = [&dictionary, &dictionary_used](std::uint32_t encoded_index,
                                                                        std::string& output) -> bool {
                if (encoded_index == 0U) {
                    output.clear();
                    return true;
                }
                const auto index = static_cast<std::size_t>(encoded_index - 1U);
                if (index >= dictionary.size())
                    return false;
                dictionary_used[index] = true;
                output = dictionary[index];
                return true;
            };
            std::vector<InstructionChunkContextInterval> contexts;
            contexts.reserve(context_count);
            std::uint64_t parsed_context_value_count{};
            for (std::uint32_t index{}; index < context_count; ++index) {
                InstructionChunkContextInterval interval;
                std::uint32_t candidate_index{};
                std::uint16_t value_count{};
                if (!body_reader.integer(interval.start_offset) || !body_reader.integer(interval.end_offset_inclusive) ||
                    !body_reader.integer(candidate_index) || !indexed_string(candidate_index, interval.candidate_identity) ||
                    !body_reader.integer(value_count))
                    return fail("Instruction chunk context interval is malformed");
                if (!detail::add_owned_text_bytes(parsed_owned_text_bytes, interval.candidate_identity) ||
                    value_count > 4096U ||
                    value_count > instruction_chunk_maximum_context_value_count - parsed_context_value_count)
                    return fail("Instruction chunk context values exceed their expanded allocation bound");
                parsed_context_value_count += value_count;
                interval.context.values.reserve(value_count);
                for (std::uint16_t value_index{}; value_index < value_count; ++value_index) {
                    std::uint32_t name_index{};
                    std::string name;
                    std::uint64_t value{};
                    if (!body_reader.integer(name_index) || !indexed_string(name_index, name) || name.empty() ||
                        !body_reader.integer(value))
                        return fail("Instruction chunk processor context value is malformed");
                    if (!detail::add_owned_text_bytes(parsed_owned_text_bytes, name))
                        return fail("Instruction chunk context names exceed their expanded allocation bound");
                    interval.context.values.emplace_back(std::move(name), value);
                }
                contexts.push_back(std::move(interval));
            }
            std::vector<InstructionChunkRecord> records;
            records.reserve(record_count);
            std::uint64_t previous_address = header.scope_start;
            for (std::uint32_t index{}; index < record_count; ++index) {
                InstructionChunkRecord record;
                std::uint64_t address_delta{};
                std::uint64_t length{};
                std::uint64_t context_index{};
                std::uint64_t candidate_index{};
                std::uint64_t ambiguity_index{};
                std::uint64_t provenance_index{};
                std::uint64_t mask_length{};
                std::uint64_t extension_count{};
                if (!body_reader.varuint(address_delta, instruction_chunk_scope_size - 1U) ||
                    address_delta > header.scope_end_inclusive - previous_address ||
                    !body_reader.varuint(length, instruction_chunk_maximum_instruction_length) ||
                    !body_reader.integer(record.flags) ||
                    !body_reader.varuint(context_index, static_cast<std::uint64_t>(context_count) + 1U) ||
                    !body_reader.varuint(candidate_index, dictionary_count) ||
                    !body_reader.varuint(ambiguity_index, dictionary_count) ||
                    !body_reader.varuint(provenance_index, dictionary_count) ||
                    !body_reader.varuint(mask_length, instruction_chunk_maximum_instruction_length))
                    return fail("Instruction chunk record header or address delta is malformed");
                record.address_offset = previous_address + address_delta;
                previous_address = record.address_offset;
                if (length == 0U || length > instruction_chunk_maximum_instruction_length ||
                    static_cast<std::uint64_t>(length - 1U) >
                        std::numeric_limits<std::uint64_t>::max() - record.address_offset ||
                    !indexed_string(static_cast<std::uint32_t>(candidate_index), record.candidate_identity) ||
                    !indexed_string(static_cast<std::uint32_t>(ambiguity_index), record.ambiguity_group_identity) ||
                    provenance_index == 0U || provenance_index > dictionary_count)
                    return fail("Instruction chunk record identity or length is invalid");
                std::string provenance;
                if (!indexed_string(static_cast<std::uint32_t>(provenance_index), provenance) || provenance.empty())
                    return fail("Instruction chunk record provenance is missing");
                if (!detail::add_owned_text_bytes(parsed_owned_text_bytes, record.candidate_identity) ||
                    !detail::add_owned_text_bytes(parsed_owned_text_bytes, record.ambiguity_group_identity) ||
                    !detail::add_owned_text_bytes(parsed_owned_text_bytes, provenance))
                    return fail("Instruction chunk record text exceeds its expanded allocation bound");
                record.provenance = std::move(provenance);
                record.length = static_cast<std::uint32_t>(length);
                record.context_interval_index = context_index == 0U
                                                    ? instruction_chunk_no_context
                                                    : static_cast<std::uint32_t>(context_index - 1U);
                std::vector<std::byte> mask_bytes;
                if (!body_reader.blob(mask_length, instruction_chunk_maximum_instruction_length, mask_bytes))
                    return fail("Instruction chunk record mask is truncated");
                record.instruction_mask_override.reserve(mask_bytes.size());
                for (const auto byte : mask_bytes)
                    record.instruction_mask_override.push_back(std::to_integer<std::uint8_t>(byte));
                if (!body_reader.varuint(extension_count, 16U))
                    return fail("Instruction chunk extension count exceeds its bound");
                std::uint16_t previous_tag{};
                for (std::uint64_t extension_index{}; extension_index < extension_count; ++extension_index) {
                    std::uint16_t tag{};
                    std::uint8_t required{};
                    std::uint64_t payload_size{};
                    std::vector<std::byte> payload;
                    if (!body_reader.integer(tag) || !body_reader.integer(required) || required > 1U || tag == 0U ||
                        tag <= previous_tag || !body_reader.varuint(payload_size, 1024U * 1024U) ||
                        !body_reader.blob(payload_size, 1024U * 1024U, payload))
                        return fail("Instruction chunk extension is malformed or exceeds its bound");
                    previous_tag = tag;
                    if (required != 0U && tag > std::to_underlying(InstructionChunkExtensionKind::user_override))
                        return fail("Instruction chunk contains an unknown required extension",
                                    core::DiagnosticCode::unsupported);
                    record.extensions.emplace_back(tag, std::move(payload));
                    if (required != 0U)
                        record.required_extension_tags.push_back(tag);
                }
                records.push_back(std::move(record));
            }
            if (body_reader.remaining() != 0U || std::ranges::any_of(dictionary_used, [](bool used) { return !used; }))
                return fail("Instruction chunk has trailing bytes or unused dictionary entries");
            for (std::size_t index{}; index < records.size(); ++index)
                if (index != 0U && !detail::record_less(records[index - 1U], records[index]))
                    return fail("Instruction chunk records are not unique canonical address/candidate values");
            const auto header_valid = detail::validate_header(header);
            if (!header_valid)
                return fail(header_valid.error().message);
            const auto contexts_valid = detail::validate_contexts(header, contexts);
            if (!contexts_valid)
                return fail(contexts_valid.error().message);
            if (const auto text_valid = detail::validate_owned_text_budget(header, contexts, records); !text_valid)
                return fail(text_valid.error().message);
            for (const auto& record : records) {
                const auto valid = detail::validate_record(header, contexts.size(), record);
                if (!valid)
                    return fail(valid.error().message);
                if (record.context_interval_index != instruction_chunk_no_context) {
                    const auto& interval = contexts[record.context_interval_index];
                    const auto& candidate = record.candidate_identity.empty() ? header.candidate_identity
                                                                               : record.candidate_identity;
                    if (record.address_offset < interval.start_offset || record.address_offset > interval.end_offset_inclusive ||
                        (!interval.candidate_identity.empty() && interval.candidate_identity != candidate))
                        return fail("Instruction chunk record is outside its selected processor context");
                }
            }
            span.attribute("recode.storage.listing.record_count", static_cast<std::int64_t>(records.size()));
            span.result("verified");
            return InstructionChunk{std::move(header), std::move(contexts), std::move(records)};
        } catch (const std::bad_alloc&) {
            return fail("Instruction chunk validation exceeded available memory", core::DiagnosticCode::resource_unavailable);
        } catch (const std::exception&) {
            return fail("Instruction chunk parsing failed its bounded value checks");
        }
    }

    /// Returns the immutable identity and stable scope associated with this chunk.
    /// @return Borrowed header value valid for this chunk's lifetime.
    [[nodiscard]] const InstructionChunkHeader& header() const noexcept {
        return header_;
    }

    /// Returns the canonical context intervals used to reproduce address-specific decoding.
    /// @return Borrowed ordered context interval sequence.
    [[nodiscard]] const std::vector<InstructionChunkContextInterval>& contexts() const noexcept {
        return contexts_;
    }

    /// Returns all candidate boundaries in deterministic address order.
    /// @return Borrowed immutable record sequence.
    [[nodiscard]] const std::vector<InstructionChunkRecord>& records() const noexcept {
        return records_;
    }

    /// Finds all alternative records beginning at one offset without collapsing duplicate-start candidates.
    /// @param address_offset Full address-space offset to search.
    /// @return Contiguous candidates at that start, or an empty span when no boundary exists.
    [[nodiscard]] std::span<const InstructionChunkRecord> lookup_exact(std::uint64_t address_offset) const noexcept {
        const auto first = std::ranges::lower_bound(records_, address_offset, {}, &InstructionChunkRecord::address_offset);
        const auto last = std::ranges::upper_bound(first, records_.end(), address_offset, {},
                                                   &InstructionChunkRecord::address_offset);
        return {first, last};
    }

    /// Returns every instruction start in a closed address interval while preserving candidate alternatives.
    /// @param start_offset Lowest address offset included.
    /// @param end_offset_inclusive Highest address offset included.
    /// @return Ordered record pointers; malformed or reversed query intervals return an empty result.
    [[nodiscard]] std::vector<const InstructionChunkRecord*> iterate_range(std::uint64_t start_offset,
                                                                           std::uint64_t end_offset_inclusive) const {
        std::vector<const InstructionChunkRecord*> result;
        if (start_offset > end_offset_inclusive)
            return result;
        auto iterator = std::ranges::lower_bound(records_, start_offset, {}, &InstructionChunkRecord::address_offset);
        for (; iterator != records_.end() && iterator->address_offset <= end_offset_inclusive; ++iterator)
            result.push_back(&*iterator);
        return result;
    }

    /// Returns all records whose instruction-byte interval intersects a closed query interval.
    /// @param start_offset Lowest byte address included in the query.
    /// @param end_offset_inclusive Highest byte address included in the query.
    /// @return Ordered overlapping record pointers, including alternative decodes and boundary-crossing instructions.
    [[nodiscard]] std::vector<const InstructionChunkRecord*> lookup_overlaps(std::uint64_t start_offset,
                                                                            std::uint64_t end_offset_inclusive) const {
        std::vector<const InstructionChunkRecord*> result;
        if (start_offset > end_offset_inclusive)
            return result;
        // Starts earlier than this bound cannot reach the query because every encoded instruction has a checked
        // maximum length. The lower bound avoids rescanning every listing record for a small overlap request.
        constexpr auto maximum_lookback = static_cast<std::uint64_t>(instruction_chunk_maximum_instruction_length - 1U);
        const auto earliest_start = start_offset > maximum_lookback ? start_offset - maximum_lookback : 0U;
        auto iterator = std::ranges::lower_bound(records_, earliest_start, {}, &InstructionChunkRecord::address_offset);
        for (; iterator != records_.end() && iterator->address_offset <= end_offset_inclusive; ++iterator) {
            const auto& record = *iterator;
            const auto record_end = record.address_offset + static_cast<std::uint64_t>(record.length - 1U);
            if (record.address_offset <= end_offset_inclusive && record_end >= start_offset)
                result.push_back(&record);
        }
        return result;
    }

    /// Replaces only this immutable scope's record set and retains its pinned identity and context contract.
    /// @param replacement Complete replacement boundaries for this same scope; an empty set is a valid cleared scope.
    /// @return New checked chunk with the original value untouched, or a validation error.
    [[nodiscard]] core::Result<InstructionChunk>
    replace_scope(std::vector<InstructionChunkRecord> replacement) const {
        return create(header_, contexts_, std::move(replacement));
    }

private:
    /// Takes ownership of a completely validated immutable scope.
    /// @param header Stable source, decoder, module, producer, and aligned range identity.
    /// @param contexts Canonically ordered processor-state intervals.
    /// @param records Canonically ordered instruction boundary and override facts.
    InstructionChunk(InstructionChunkHeader header, std::vector<InstructionChunkContextInterval> contexts,
                     std::vector<InstructionChunkRecord> records)
        : header_(std::move(header)), contexts_(std::move(contexts)), records_(std::move(records)) {}

    /// Versioned identity and aligned range shared by every record in this scope.
    InstructionChunkHeader header_;
    /// Canonical context intervals referenced by each record's small index.
    std::vector<InstructionChunkContextInterval> contexts_;
    /// Sorted immutable starts; multiple entries at one start remain distinct candidates.
    std::vector<InstructionChunkRecord> records_;
};

} // namespace recode::runtime::storage::listing
