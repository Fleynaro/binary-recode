// Module purpose: This module defines ABI-scoped virtual-table metadata evidence and its compact row-backed owner.
// It keeps bounded image-read provenance and CALLIND support attached to a candidate without turning metadata into
// proof of a source class, while allowing the semantic model to avoid per-record strings and nested vectors.
export module recode.core.contracts.semantic_virtual_table_metadata;

import std;
import recode.core.address;
import recode.core.contracts.global_dfg;
import recode.core.contracts.semantic_table;

export namespace recode::core::contracts {

/// States how an exact machine-image read was resolved for semantic analysis.
enum class SemanticMachineDataReadResolution : std::uint8_t {
    /// Mapping, permissions, byte order, or relocation formula prevented pointer interpretation.
    unresolved,
    /// Exact bytes from a read-only non-executable mapping supplied the scalar value.
    read_only_bytes,
    /// A fully covering absolute relocation supplied the target address.
    absolute_relocation,
    /// A fully covering place-relative relocation supplied an encoded displacement.
    relative_to_place_relocation,
};

/// Identifies an optional ABI layout used to interpret the metadata slot before a virtual table address point.
enum class SemanticVirtualTableMetadataSchema : std::uint8_t {
    /// No supported ABI schema matched the observed bytes and relocation records.
    unknown,
    /// Itanium ABI type_info object reached through the address point's preceding RTTI pointer.
    itanium_type_info,
    /// MSVC x64 Complete Object Locator reached through the vftable's preceding pointer slot.
    msvc_complete_object_locator,
};

/// Reports whether one table[-1] record passed a supported machine-format validation.
enum class SemanticVirtualTableMetadataResolution : std::uint8_t {
    /// The available bytes do not establish a supported metadata schema; RTTI presence remains unknown.
    unresolved,
    /// Exact mapped bytes, permissions, and relocation/RVA relationships satisfy one optional ABI schema.
    schema_validated,
};

/// Retains digest-only provenance for one bounded read performed by an ABI metadata probe.
struct SemanticVirtualTableMetadataRead final {
    /// Address of the requested table slot or metadata record bytes.
    Address address;
    /// Maximum requested byte count for this read.
    std::uint32_t width_bytes{};
    /// Number of returned bytes that came from an unambiguous mapped image chunk.
    std::uint32_t mapped_byte_count{};
    /// Whether all represented bytes are in a read-only mapped region.
    bool read_only{};
    /// Whether any represented byte is mapped executable.
    bool executable{};
    /// Relocation formula that overlaps the range, if present.
    std::optional<GlobalDfgRelocationKind> relocation_kind;
    /// Interpretation of the exact read, independent of its use in a type hypothesis.
    SemanticMachineDataReadResolution resolution{SemanticMachineDataReadResolution::unresolved};
    /// Content digest of returned bytes and relocation metadata; raw bytes are never persisted.
    std::optional<std::string> image_content_id;

    /// Compares exact digest-only provenance when two CALLINDs reach the same inferred address point.
    friend bool operator==(const SemanticVirtualTableMetadataRead&,
                           const SemanticVirtualTableMetadataRead&) = default;
};

/// Retains one conservative table[-1] candidate and the machine evidence used to interpret it.
struct SemanticVirtualTableMetadataFact final {
    /// CALLIND operations whose exact image-backed function slot led to this address point.
    std::vector<std::uint32_t> call_occurrences;
    /// First function-slot address after the optional ABI metadata prefix.
    Address table_address_point;
    /// Exact address of the preceding pointer slot inspected as table[-1].
    Address metadata_slot;
    /// Resolved metadata-record address, absent when the pointer or schema is unavailable.
    std::optional<Address> metadata_record;
    /// Optional format that passed all checks; unknown never means that RTTI is absent.
    SemanticVirtualTableMetadataSchema schema{SemanticVirtualTableMetadataSchema::unknown};
    /// Whether one supported ABI schema was validated from exact machine evidence.
    SemanticVirtualTableMetadataResolution resolution{SemanticVirtualTableMetadataResolution::unresolved};
    /// Itanium offset-to-top or MSVC Complete Object Locator subobject offset, when schema-validated.
    std::optional<std::int64_t> object_offset;
    /// Bounded ABI-encoded type name extracted from schema-validated metadata, when available.
    std::optional<std::string> encoded_type_name;
    /// MSVC hierarchy attributes, retained only for the Complete Object Locator schema.
    std::optional<std::uint32_t> hierarchy_attributes;
    /// MSVC base-class descriptor count, retained only after validating its bounded RVA array.
    std::optional<std::uint32_t> base_class_count;
    /// Stable explanation for an unresolved probe; empty only after successful validation.
    std::string unresolved_reason;
    /// Exact metadata reads and their provenance; every row is digest-only and bounded.
    std::vector<SemanticVirtualTableMetadataRead> reads;

    /// Compares the full optional ABI interpretation and bounded evidence used to validate it.
    friend bool operator==(const SemanticVirtualTableMetadataFact&,
                           const SemanticVirtualTableMetadataFact&) = default;
};

/// Stores ABI metadata facts in fixed rows and flat support/read/text arrays.
///
/// This table removes the independently allocated occurrence/read vectors and strings from every candidate. The
/// stable model keeps the existing owning fact as its public interchange shape; reads materialize it only at a query
/// or serialization boundary. A spill transaction can bind each fixed segment independently, including the shared
/// text arena; materialized facts always own their selected strings so page eviction cannot invalidate them.
export class SemanticVirtualTableMetadataFactTable final {
private:
    /// Address represented by an offset and a shared-text slice in the fact arena.
    struct AddressRow final {
        /// Address-space name offset in the text arena.
        std::uint32_t space_offset{};
        /// Address-space name byte count.
        std::uint32_t space_size{};
        /// Numeric offset within the named address space.
        std::uint64_t address_offset{};
    };

    /// One digest-only ABI metadata image read.
    struct ReadRow final {
        /// Read address stored by numeric offset plus shared address-space text.
        AddressRow address;
        /// Requested and returned mapped widths.
        std::uint32_t width_bytes{};
        std::uint32_t mapped_byte_count{};
        /// Optional digest string in the shared text arena.
        std::uint32_t content_id_offset{};
        std::uint32_t content_id_size{};
        /// Bit 0: read-only; bit 1: executable; bit 2: relocation present; bit 3: digest present.
        std::uint8_t flags{};
        /// Stored enum ordinals are validated before an owning record is materialized.
        std::uint8_t relocation_kind{};
        std::uint8_t resolution{};
    };

    /// One immutable candidate with contiguous support and read slices.
    struct FactRow final {
        /// CALLIND support slice in call_occurrences_.
        std::uint32_t call_offset{};
        std::uint32_t call_count{};
        /// Metadata-read slice in reads_.
        std::uint32_t read_offset{};
        std::uint32_t read_count{};
        /// Address-point and metadata-slot coordinates.
        AddressRow table_address_point;
        AddressRow metadata_slot;
        AddressRow metadata_record;
        /// Type-name and unresolved-reason slices in the text arena.
        std::uint32_t type_name_offset{};
        std::uint32_t type_name_size{};
        std::uint32_t reason_offset{};
        std::uint32_t reason_size{};
        /// Optional numeric ABI interpretations.
        std::int64_t object_offset{};
        std::uint32_t hierarchy_attributes{};
        std::uint32_t base_class_count{};
        /// Bits 0-3: optional record/offset/name/attributes/base count are present.
        std::uint8_t flags{};
        std::uint8_t schema{};
        std::uint8_t resolution{};
    };

    static_assert(std::is_trivially_copyable_v<AddressRow>);
    static_assert(std::is_trivially_copyable_v<ReadRow>);
    static_assert(std::is_trivially_copyable_v<FactRow>);

public:
    /// Iterator that materializes one owning ABI metadata fact at a time for compatibility range algorithms.
    class const_iterator final {
    public:
        /// Satisfies the C++ input-iterator value contract for range-based serialization and tests.
        using iterator_concept = std::input_iterator_tag;
        using iterator_category = std::input_iterator_tag;
        using value_type = SemanticVirtualTableMetadataFact;
        using difference_type = std::ptrdiff_t;
        using reference = const value_type&;

        /// Creates a singular iterator for default-initializable C++20 input-iterator compatibility.
        const_iterator() = default;

        /// Constructs an iterator over one table index.
        /// @param owner Table whose row will be materialized by dereference.
        /// @param index Dense fact ordinal represented by this iterator.
        const_iterator(const SemanticVirtualTableMetadataFactTable* owner, std::size_t index) noexcept
            : owner_{owner}, index_{index} {}

        /// Materializes the selected metadata fact without exposing the table's flat arena layout.
        /// @return Reference valid until this iterator advances or is assigned another position.
        [[nodiscard]] reference operator*() const {
            if (!materialized_)
                materialized_ = owner_->get(index_);
            return *materialized_;
        }

        /// Materializes and caches the current fact for legacy iterator-arrow query call sites.
        /// @return Pointer valid until this iterator advances or is assigned another position.
        [[nodiscard]] const value_type* operator->() const { return std::addressof(operator*()); }

        /// Advances to the next dense fact ordinal.
        /// @return This iterator after the increment.
        const_iterator& operator++() noexcept {
            ++index_;
            materialized_.reset();
            return *this;
        }

        /// Advances to the next dense fact ordinal for single-pass algorithms.
        /// @return No value; the iterator is advanced in place.
        void operator++(int) noexcept { ++*this; }

        /// Compares the owning table and dense ordinal, independent of any arrow cache.
        /// @param right Other iterator to compare.
        /// @return True when both iterators designate the same table position.
        friend bool operator==(const const_iterator& left, const const_iterator& right) noexcept {
            return left.owner_ == right.owner_ && left.index_ == right.index_;
        }

    private:
        /// Table backing the current ordinal; it must outlive this iterator.
        const SemanticVirtualTableMetadataFactTable* owner_{};
        /// Dense fact ordinal in owner_.
        std::size_t index_{};
        /// Optional arrow proxy; its value is independent from the row-backed table storage.
        mutable std::optional<value_type> materialized_;
    };

    /// Returns the number of metadata facts in the table.
    /// @return Dense fact count.
    [[nodiscard]] std::size_t size() const noexcept { return rows_.size(); }

    /// Reports whether the table contains no metadata facts.
    /// @return True when no candidate rows are stored.
    [[nodiscard]] bool empty() const noexcept { return rows_.empty(); }

    /// Reports whether every nonempty physical segment is supplied by immutable backing storage.
    /// @return True when all candidate, call, read, and text payload segments are backed or empty.
    [[nodiscard]] bool is_backed() const noexcept {
        return (rows_.empty() || rows_.is_backed()) &&
               (call_occurrences_.empty() || call_occurrences_.is_backed()) &&
               (reads_.empty() || reads_.is_backed()) &&
               (text_bytes_.empty() || text_bytes_.is_backed());
    }

    /// Returns the owning value at a checked dense index.
    /// @param index Dense fact ordinal.
    /// @return Independent metadata fact with its support and read provenance.
    /// @errors Throws std::out_of_range for an absent fact and std::logic_error for malformed flat slices.
    [[nodiscard]] SemanticVirtualTableMetadataFact operator[](std::size_t index) const { return get(index); }

    /// Materializes one candidate and all of its bounded provenance rows.
    /// @param index Dense fact ordinal.
    /// @return Independent owning candidate.
    /// @errors Throws std::out_of_range for an absent fact, std::logic_error for malformed flat slices, and
    /// std::runtime_error when a page-backed row or numeric provenance range cannot be read.
    [[nodiscard]] SemanticVirtualTableMetadataFact get(std::size_t index) const {
        const auto row_result = rows_.read(index);
        if (!row_result)
            throw std::runtime_error{"A semantic virtual-table metadata row could not be read: " +
                                     row_result.error().message};
        const auto& row = *row_result;
        validate_fact_row(row);
        SemanticVirtualTableMetadataFact fact;
        validate_slice(call_occurrences_, row.call_offset, row.call_count);
        auto calls = call_occurrences_.read_range(row.call_offset, row.call_count);
        if (!calls)
            throw std::runtime_error{"Semantic virtual-table metadata CALLIND support could not be read: " +
                                     calls.error().message};
        fact.call_occurrences = std::move(*calls);
        fact.table_address_point = decode_address(row.table_address_point);
        fact.metadata_slot = decode_address(row.metadata_slot);
        if ((row.flags & has_metadata_record) != 0U)
            fact.metadata_record = decode_address(row.metadata_record);
        fact.schema = static_cast<SemanticVirtualTableMetadataSchema>(row.schema);
        fact.resolution = static_cast<SemanticVirtualTableMetadataResolution>(row.resolution);
        if ((row.flags & has_object_offset) != 0U)
            fact.object_offset = row.object_offset;
        if ((row.flags & has_type_name) != 0U)
            fact.encoded_type_name = std::string{text_range(row.type_name_offset, row.type_name_size)};
        if ((row.flags & has_hierarchy_attributes) != 0U)
            fact.hierarchy_attributes = row.hierarchy_attributes;
        if ((row.flags & has_base_class_count) != 0U)
            fact.base_class_count = row.base_class_count;
        fact.unresolved_reason = std::string{text_range(row.reason_offset, row.reason_size)};
        validate_slice(reads_, row.read_offset, row.read_count);
        auto read_rows = reads_.read_range(row.read_offset, row.read_count);
        if (!read_rows)
            throw std::runtime_error{"Semantic virtual-table metadata image-read provenance could not be read: " +
                                     read_rows.error().message};
        fact.reads.reserve(read_rows->size());
        for (const auto& read : *read_rows)
            fact.reads.push_back(decode_read(read));
        return fact;
    }

    /// Provides vector-compatible single-pass iteration that materializes one row per dereference.
    /// @return Begin iterator positioned at fact zero.
    [[nodiscard]] const_iterator begin() const noexcept { return {this, 0U}; }

    /// Provides the one-past-end iterator for the fact range.
    /// @return End iterator positioned at the current fact count.
    [[nodiscard]] const_iterator end() const noexcept { return {this, size()}; }

    /// Appends one fact and its provenance to fixed rows and flat payload arenas.
    /// @param fact Owning ABI candidate to copy into the compact table.
    /// @return Dense index assigned to the new fact.
    /// @errors Throws std::length_error when any persisted offset/count exceeds 32 bits and propagates allocation errors.
    std::size_t push_back(const SemanticVirtualTableMetadataFact& fact) {
        rows_.push_back(build_row(fact));
        return rows_.size() - 1U;
    }

    /// Replaces a fact while retaining the dense fact index and appending new flat payload slices.
    /// @param index Existing dense fact ordinal.
    /// @param fact Replacement owning fact.
    /// @return No value; old payload rows become unreachable and can be reclaimed by compact().
    /// @errors Throws std::out_of_range for a missing row and the same range/allocation errors as push_back.
    void replace(std::size_t index, const SemanticVirtualTableMetadataFact& fact) {
        if (index >= size())
            throw std::out_of_range{"Semantic virtual-table metadata fact index is out of range"};
        const auto replacement = build_row(fact);
        rows_.replace_at(index, replacement);
    }

    /// Rebuilds all flat payloads and removes unreachable slices left by fact replacement.
    /// @return No value; fact order and owning semantics remain unchanged.
    void compact() {
        SemanticVirtualTableMetadataFactTable replacement;
        replacement.reserve(size());
        for (std::size_t index = 0U; index < size(); ++index)
            replacement.push_back(get(index));
        *this = std::move(replacement);
    }

    /// Appends all facts from a bounded decode batch while preserving their stable row order.
    /// @param source Independent table containing exactly one decoded model batch.
    /// @return No value; source rows are materialized and appended to this generation.
    void append_from(const SemanticVirtualTableMetadataFactTable& source) {
        if (source.size() > std::numeric_limits<std::size_t>::max() - size())
            throw std::length_error{"Semantic virtual-table metadata batch count overflows host storage"};
        reserve(size() + source.size());
        for (std::size_t index = 0U; index < source.size(); ++index)
            push_back(source.get(index));
    }

    /// Reserves the expected candidate count before appending.
    /// @param count Expected number of fact rows.
    /// @return No value; support/read/text arenas still grow according to actual payloads.
    void reserve(std::size_t count) { rows_.reserve(count); }

    /// Reports logical compact bytes across fixed rows and flat payloads.
    /// @return Used payload bytes, excluding spare capacity and allocator metadata.
    [[nodiscard]] std::uint64_t payload_bytes() const noexcept {
        return saturated_add(saturated_add(bytes(rows_.size(), sizeof(FactRow)),
                                            bytes(call_occurrences_.size(), sizeof(std::uint32_t))),
                             saturated_add(bytes(reads_.size(), sizeof(ReadRow)), text_bytes_.size()));
    }

    /// Reports the bytes currently supplied by immutable backing across all four physical segments.
    /// @return Total backed bytes belonging to candidate rows and their flat payloads.
    [[nodiscard]] std::uint64_t backed_bytes() const noexcept {
        return saturated_add(saturated_add(rows_.backed_bytes(), call_occurrences_.backed_bytes()),
                             saturated_add(reads_.backed_bytes(), text_bytes_.backed_bytes()));
    }

    /// Reports resident heap capacity across all four physical segments.
    /// @return Estimated allocated row and text capacity, excluding allocator metadata.
    [[nodiscard]] std::uint64_t resident_capacity_bytes() const noexcept {
        return saturated_add(saturated_add(bytes(rows_.capacity(), sizeof(FactRow)),
                                            bytes(call_occurrences_.capacity(), sizeof(std::uint32_t))),
                             saturated_add(bytes(reads_.capacity(), sizeof(ReadRow)), text_bytes_.capacity()));
    }

    /// Clears all facts and releases every flat payload arena.
    /// @return No value; the table becomes empty.
    void clear() noexcept {
        rows_.clear(); call_occurrences_.clear(); reads_.clear(); text_bytes_.clear();
    }

    /// Releases unused resident capacity on empty segments.
    /// @return No value; nonempty segments are unchanged.
    void release_empty_resident_capacity() noexcept {
        rows_.release_empty_resident_capacity();
        call_occurrences_.release_empty_resident_capacity();
        reads_.release_empty_resident_capacity();
        text_bytes_.release_empty_resident_capacity();
    }

    /// Accesses the fixed candidate rows for spill, snapshot, or immutable backing integration.
    /// @return Mutable builder segment containing fixed fact rows.
    [[nodiscard]] SemanticRowTable<FactRow>& fact_rows_segment() noexcept { return rows_; }

    /// Accesses the flat CALLIND support rows for spill or immutable backing integration.
    /// @return Mutable builder segment containing dense call-occurrence ordinals.
    [[nodiscard]] SemanticRowTable<std::uint32_t>& call_occurrences_segment() noexcept { return call_occurrences_; }

    /// Accesses the flat digest-only image-read rows for spill or immutable backing integration.
    /// @return Mutable builder segment containing fixed read rows.
    [[nodiscard]] SemanticRowTable<ReadRow>& reads_segment() noexcept { return reads_; }

    /// Accesses shared text bytes for spill or immutable backing integration.
    /// @return Mutable builder segment containing address-space names and optional explanations/digests.
    [[nodiscard]] SemanticRowTable<char>& text_segment() noexcept { return text_bytes_; }

    /// Compares all materialized facts and provenance in order.
    /// @param left First candidate table.
    /// @param right Second candidate table.
    /// @return True when counts and every owning fact are equal.
    friend bool operator==(const SemanticVirtualTableMetadataFactTable& left,
                           const SemanticVirtualTableMetadataFactTable& right) {
        if (left.size() != right.size())
            return false;
        for (std::size_t index = 0U; index < left.size(); ++index)
            if (!(left.get(index) == right.get(index)))
                return false;
        return true;
    }

private:
    /// Presence bits for optional candidate values and read metadata.
    static constexpr std::uint8_t has_metadata_record{1U << 0U};
    static constexpr std::uint8_t has_object_offset{1U << 1U};
    static constexpr std::uint8_t has_type_name{1U << 2U};
    static constexpr std::uint8_t has_hierarchy_attributes{1U << 3U};
    static constexpr std::uint8_t has_base_class_count{1U << 4U};
    static constexpr std::uint8_t read_only_flag{1U << 0U};
    static constexpr std::uint8_t executable_flag{1U << 1U};
    static constexpr std::uint8_t has_relocation{1U << 2U};
    static constexpr std::uint8_t has_content_id{1U << 3U};

    /// Builds a replacement row and appends its owned payload ranges.
    /// @param fact Fully formed candidate to encode.
    /// @return Fixed row referencing newly appended payload slices.
    FactRow build_row(const SemanticVirtualTableMetadataFact& fact) {
        validate_fact(fact);
        FactRow row;
        row.call_offset = checked_count(call_occurrences_.size());
        row.call_count = checked_count(fact.call_occurrences.size());
        row.read_offset = checked_count(reads_.size());
        row.read_count = checked_count(fact.reads.size());
        ensure_range(row.call_offset, fact.call_occurrences.size());
        ensure_range(row.read_offset, fact.reads.size());
        call_occurrences_.append_range(fact.call_occurrences.begin(), fact.call_occurrences.end());
        row.table_address_point = encode_address(fact.table_address_point);
        row.metadata_slot = encode_address(fact.metadata_slot);
        if (fact.metadata_record) { row.flags |= has_metadata_record; row.metadata_record = encode_address(*fact.metadata_record); }
        row.schema = std::to_underlying(fact.schema);
        row.resolution = std::to_underlying(fact.resolution);
        if (fact.object_offset) { row.flags |= has_object_offset; row.object_offset = *fact.object_offset; }
        if (fact.encoded_type_name) {
            row.flags |= has_type_name;
            row.type_name_offset = append_text(*fact.encoded_type_name);
            row.type_name_size = checked_count(fact.encoded_type_name->size());
        }
        if (fact.hierarchy_attributes) { row.flags |= has_hierarchy_attributes; row.hierarchy_attributes = *fact.hierarchy_attributes; }
        if (fact.base_class_count) { row.flags |= has_base_class_count; row.base_class_count = *fact.base_class_count; }
        row.reason_offset = append_text(fact.unresolved_reason);
        row.reason_size = checked_count(fact.unresolved_reason.size());
        for (const auto& read : fact.reads)
            reads_.push_back(encode_read(read));
        return row;
    }

    /// Encodes one address-space label into the shared text arena.
    /// @param address Address whose numeric coordinate remains in its fixed row.
    /// @return Fixed address row referencing the appended space name.
    AddressRow encode_address(const Address& address) {
        return AddressRow{append_text(address.space.name()), checked_count(address.space.name().size()), address.offset};
    }

    /// Encodes one read and its optional digest string.
    /// @param read Digest-only provenance supplied by the checked ABI metadata probe.
    /// @return Fixed read row with address, certainty, permissions, and digest coordinates.
    ReadRow encode_read(const SemanticVirtualTableMetadataRead& read) {
        ReadRow row;
        row.address = encode_address(read.address);
        row.width_bytes = read.width_bytes;
        row.mapped_byte_count = read.mapped_byte_count;
        if (read.read_only) row.flags |= read_only_flag;
        if (read.executable) row.flags |= executable_flag;
        if (read.relocation_kind) {
            row.flags |= has_relocation;
            row.relocation_kind = std::to_underlying(*read.relocation_kind);
        }
        row.resolution = std::to_underlying(read.resolution);
        if (read.image_content_id) {
            row.flags |= has_content_id;
            row.content_id_offset = append_text(*read.image_content_id);
            row.content_id_size = checked_count(read.image_content_id->size());
        }
        return row;
    }

    /// Reconstructs one address from its validated fixed coordinates.
    /// @param row Stored address-space text slice and numeric offset.
    /// @return Owning domain address.
    [[nodiscard]] Address decode_address(const AddressRow& row) const {
        return Address{AddressSpaceId{std::string{text_range(row.space_offset, row.space_size)}}, row.address_offset};
    }

    /// Reconstructs one image-read provenance row after validating enum and flag domains.
    /// @param row Fixed digest-only read record.
    /// @return Owning public read record.
    /// @errors Throws std::logic_error for unknown flags, enum values, or invalid text slices.
    [[nodiscard]] SemanticVirtualTableMetadataRead decode_read(const ReadRow& row) const {
        constexpr std::uint8_t valid_flags = read_only_flag | executable_flag | has_relocation | has_content_id;
        if ((row.flags & ~valid_flags) != 0U ||
            row.resolution > std::to_underlying(SemanticMachineDataReadResolution::relative_to_place_relocation) ||
            ((row.flags & has_relocation) != 0U && row.relocation_kind > std::to_underlying(GlobalDfgRelocationKind::unknown)))
            throw std::logic_error{"Semantic virtual-table metadata read has invalid flags or enum ordinals"};
        SemanticVirtualTableMetadataRead read;
        read.address = decode_address(row.address);
        read.width_bytes = row.width_bytes;
        read.mapped_byte_count = row.mapped_byte_count;
        read.read_only = (row.flags & read_only_flag) != 0U;
        read.executable = (row.flags & executable_flag) != 0U;
        if ((row.flags & has_relocation) != 0U)
            read.relocation_kind = static_cast<GlobalDfgRelocationKind>(row.relocation_kind);
        read.resolution = static_cast<SemanticMachineDataReadResolution>(row.resolution);
        if ((row.flags & has_content_id) != 0U)
            read.image_content_id = std::string{text_range(row.content_id_offset, row.content_id_size)};
        return read;
    }

    /// Validates one candidate's public enum and persisted coordinate limits before mutation.
    /// @param fact Candidate whose support, optional strings, and nested image reads will be stored.
    /// @errors Throws std::invalid_argument for invalid enum values and std::length_error for oversized segments.
    static void validate_fact(const SemanticVirtualTableMetadataFact& fact) {
        if (std::to_underlying(fact.schema) > std::to_underlying(SemanticVirtualTableMetadataSchema::msvc_complete_object_locator) ||
            std::to_underlying(fact.resolution) > std::to_underlying(SemanticVirtualTableMetadataResolution::schema_validated))
            throw std::invalid_argument{"Semantic virtual-table metadata fact has an unknown enum value"};
        static_cast<void>(checked_count(fact.call_occurrences.size()));
        static_cast<void>(checked_count(fact.reads.size()));
        for (const auto& read : fact.reads) {
            if (std::to_underlying(read.resolution) >
                    std::to_underlying(SemanticMachineDataReadResolution::relative_to_place_relocation) ||
                (read.relocation_kind && std::to_underlying(*read.relocation_kind) > std::to_underlying(GlobalDfgRelocationKind::unknown)))
                throw std::invalid_argument{"Semantic virtual-table metadata read has an unknown enum value"};
            static_cast<void>(checked_count(read.address.space.name().size()));
            if (read.image_content_id)
                static_cast<void>(checked_count(read.image_content_id->size()));
        }
        static_cast<void>(checked_count(fact.table_address_point.space.name().size()));
        static_cast<void>(checked_count(fact.metadata_slot.space.name().size()));
        if (fact.metadata_record)
            static_cast<void>(checked_count(fact.metadata_record->space.name().size()));
        if (fact.encoded_type_name)
            static_cast<void>(checked_count(fact.encoded_type_name->size()));
        static_cast<void>(checked_count(fact.unresolved_reason.size()));
    }

    /// Checks stored candidate flag and enum domains before following flat slices.
    /// @param row Candidate fixed record.
    /// @errors Throws std::logic_error for malformed immutable backing data.
    static void validate_fact_row(const FactRow& row) {
        constexpr std::uint8_t valid_flags = has_metadata_record | has_object_offset | has_type_name |
                                              has_hierarchy_attributes | has_base_class_count;
        if ((row.flags & ~valid_flags) != 0U ||
            row.schema > std::to_underlying(SemanticVirtualTableMetadataSchema::msvc_complete_object_locator) ||
            row.resolution > std::to_underlying(SemanticVirtualTableMetadataResolution::schema_validated))
            throw std::logic_error{"Semantic virtual-table metadata fact has invalid flags or enum ordinals"};
    }

    /// Appends UTF-8 bytes and returns their checked 32-bit starting coordinate.
    /// @param text Text whose lifetime transfers into this table's shared arena.
    /// @return Offset of the first appended byte.
    /// @errors Throws std::length_error if the arena exceeds the persisted 32-bit coordinate limit.
    std::uint32_t append_text(std::string_view text) {
        const auto offset = checked_count(text_bytes_.size());
        ensure_range(offset, text.size());
        text_bytes_.append_range(text.begin(), text.end());
        return offset;
    }

    /// Copies one checked shared-text slice into an owning string.
    /// @param offset First text byte.
    /// @param count Number of bytes in the text slice.
    /// @return Independent string that remains valid after backing-page eviction.
    /// @errors Throws std::logic_error if the slice escapes the arena and std::runtime_error if its backing row range
    /// cannot be read.
    [[nodiscard]] std::string text_range(std::uint32_t offset, std::uint32_t count) const {
        if (offset > text_bytes_.size() || count > text_bytes_.size() - offset)
            throw std::logic_error{"Semantic virtual-table metadata text slice escapes its arena"};
        if (count == 0U)
            return {};
        auto bytes = text_bytes_.read_range(offset, count);
        if (!bytes)
            throw std::runtime_error{"Semantic virtual-table metadata text slice could not be read: " +
                                     bytes.error().message};
        return {bytes->begin(), bytes->end()};
    }

    /// Creates a checked span over one flat row slice.
    /// @tparam Row Stored row type.
    /// @param rows Flat owner containing the referenced rows.
    /// @param offset First row in the slice.
    /// @param count Number of rows in the slice.
    /// @return Read-only span over exactly the selected rows.
    /// @errors Throws std::logic_error if the slice escapes its flat owner.
    template <typename Row>
    static void validate_slice(const SemanticRowTable<Row>& rows, std::uint32_t offset, std::uint32_t count) {
        if (offset > rows.size() || count > rows.size() - offset)
            throw std::logic_error{"Semantic virtual-table metadata slice escapes its flat table"};
    }

    /// Converts a host count into the 32-bit persisted table coordinate.
    /// @param count Count to validate before narrowing.
    /// @return Exact 32-bit coordinate.
    /// @errors Throws std::length_error when the count exceeds the schema limit.
    [[nodiscard]] static std::uint32_t checked_count(std::size_t count) {
        if (count > std::numeric_limits<std::uint32_t>::max())
            throw std::length_error{"Semantic virtual-table metadata exceeds 32-bit table coordinates"};
        return static_cast<std::uint32_t>(count);
    }

    /// Checks a flat payload append against the final 32-bit coordinate.
    /// @param offset Current checked segment size.
    /// @param count Number of rows or bytes to append.
    /// @errors Throws std::length_error when the resulting segment would overflow.
    static void ensure_range(std::uint32_t offset, std::size_t count) {
        if (count > std::numeric_limits<std::uint32_t>::max() - offset)
            throw std::length_error{"Semantic virtual-table metadata payload exceeds 32-bit coordinates"};
    }

    /// Computes a saturating byte estimate for one segment.
    /// @param count Number of rows in the segment.
    /// @param row_size Bytes per row.
    /// @return Saturated 64-bit byte count.
    [[nodiscard]] static std::uint64_t bytes(std::size_t count, std::size_t row_size) noexcept {
        constexpr auto maximum = std::numeric_limits<std::uint64_t>::max();
        if (count > maximum / row_size)
            return maximum;
        return static_cast<std::uint64_t>(count) * row_size;
    }

    /// Adds two byte estimates while preventing wraparound in telemetry and admission checks.
    /// @param left First already bounded estimate.
    /// @param right Second already bounded estimate.
    /// @return Exact sum or the largest representable value when addition would overflow.
    [[nodiscard]] static std::uint64_t saturated_add(std::uint64_t left, std::uint64_t right) noexcept {
        return right > std::numeric_limits<std::uint64_t>::max() - left
                   ? std::numeric_limits<std::uint64_t>::max()
                   : left + right;
    }

    /// Fixed candidate rows.
    SemanticRowTable<FactRow> rows_;
    /// Flat candidate-to-CALLIND support references.
    SemanticRowTable<std::uint32_t> call_occurrences_;
    /// Flat image-read provenance rows.
    SemanticRowTable<ReadRow> reads_;
    /// Shared address-space names, digests, and unresolved explanations.
    SemanticRowTable<char> text_bytes_;
};

} // namespace recode::core::contracts
